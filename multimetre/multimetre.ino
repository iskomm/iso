/*
  KOÇ ELEKTRONİK — ESP32 Hassas Multimetre (v2, 24-bit)
  ------------------------------------------------------
  2 prob, Fluke tarzı giriş düzeni:
     COM (siyah)  +  VΩ (kırmızı)  → Gerilim, Direnç, Süreklilik, Diyot, Kapasite
     COM (siyah)  +  A  (kırmızı)  → Akım (0–800 mA, sigortalı)
  Modu butonla (veya telefondan) seç, aynı problar o cihaz gibi davransın.

  Donanım : ESP32 DevKit V1, ADS1220 (24-bit ADC), OPA2333 tampon, TLV3201 karşılaştırıcı,
            sinyal rölesi, INA226 (akım, kart üzerinde çip), SSD1306 OLED, 2 buton, aktif buzzer.
  Şema    : multimetre/kicad/  (EasyEDA'ya KiCad olarak içe aktarılır)
  Kütüphane: Adafruit SSD1306 + Adafruit GFX (ADS1220/INA226 sürücüsü kodun içinde)

  UYARI: Düşük gerilimli DC devreler içindir (en fazla 30 V). ŞEBEKEYE (220 V) BAĞLAMAYIN.
         Direnç/diyot/kapasite ölçmeden önce devrenin enerjisini kesin, kondansatörü boşaltın.
*/

#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <esp_timer.h>
#include <math.h>

// ======================= PİNLER =======================
constexpr int PIN_SDA      = 21;   // I2C: INA226 + OLED
constexpr int PIN_SCL      = 22;
constexpr int PIN_ADS_CS   = 5;    // SPI (VSPI): SCK=18 MISO=19 MOSI=23
constexpr int PIN_ADS_DRDY = 35;
constexpr int PIN_CMP      = 34;   // TLV3201 çıkışı (kapasite zamanlama)
constexpr int PIN_RELAY    = 26;   // VΩ girişini ölçüm kaynağına bağlayan röle
constexpr int PIN_BUZZER   = 25;
constexpr int PIN_BTN_MODE = 32;
constexpr int PIN_BTN_HOLD = 33;
constexpr int PIN_RREF[4]  = {13, 16, 17, 27};   // 1k, 10k, 100k, 1M referans dirençleri

// ======================= DONANIM DEĞERLERİ =======================
constexpr float V_DIV_TOP  = 10.0e6f;   // giriş bölücü üst (10 MΩ %0.1)
constexpr float V_DIV_BOT  = 510.0e3f;  // giriş bölücü alt (510 kΩ %0.1)
constexpr float V_RATIO    = (V_DIV_TOP + V_DIV_BOT) / V_DIV_BOT;   // ≈ 20.6
constexpr float R_DIV      = V_DIV_TOP + V_DIV_BOT;                 // girişe paralel 10.51 MΩ
constexpr float V_MAX      = 30.0f;
constexpr float RREF_NOM[4] = {1000.0f, 10000.0f, 100000.0f, 1000000.0f};
constexpr float SHUNT_OHM  = 0.1f;      // kart üzerindeki şönt R13 (0.1 Ω 2512)
constexpr float CMP_K      = 0.5f;      // karşılaştırıcı eşiği = Vdd * 10k/(10k+10k)
constexpr float R_MAX      = 40e6f;

constexpr uint8_t INA_ADDR = 0x40, OLED_ADDR = 0x3C;
// ADS1220 MUX kodları (tek uçlu, AINx - AVSS)
constexpr uint8_t MUX_V = 0x8;     // AIN0: tamponlu gerilim bölücü
constexpr uint8_t MUX_R = 0x9;     // AIN1: tamponlu direnç/kapasite düğümü
constexpr uint8_t MUX_AVDD = 0xD;  // (AVDD-AVSS)/4 dahili izleme
constexpr uint8_t REF_INT = 0, REF_AVDD = 3;

constexpr bool  WIFI_ENABLE = true;
const char*     AP_SSID = "KOC-Multimetre";
const char*     AP_PASS = "koc12345";

// ======================= GLOBALLER =======================
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Preferences prefs;
WebServer server(80);
bool oledOk = false, inaOk = false, adsOk = false;

enum Mode : uint8_t { M_V, M_OHM, M_CONT, M_DIODE, M_CAP, M_A, M_COUNT };
const char* MODE_OLED[M_COUNT] = {"DC GERILIM", "DIRENC", "SUREKLILIK", "DIYOT", "KAPASITE", "AKIM (A)"};
const char* MODE_WEB[M_COUNT]  = {"DC Gerilim", "Direnç", "Süreklilik", "Diyot", "Kapasite", "Akım (A girişi)"};
enum Unit : uint8_t { U_V, U_A, U_OHM, U_F };

Mode mode = M_V;
bool fastMode = true;
bool holdOn = false, relOn = false;
float relVal = 0;
bool voltFault = false;        // Ω/diyot/kapasite modunda probda dış gerilim var

struct Cal {
  uint32_t ver;
  float vGain, vOff;
  float iGain, iOff;
  float rref[4];
  float contTh;
  float cGain, cOff;
} cal;
constexpr uint32_t CAL_VER = 0x4B4F4302;

void calDefaults() {
  cal.ver = CAL_VER;
  cal.vGain = 1; cal.vOff = 0;
  cal.iGain = 1; cal.iOff = 0;
  for (int i = 0; i < 4; i++) cal.rref[i] = RREF_NOM[i];
  cal.contTh = 30;
  cal.cGain = 1; cal.cOff = 0;
}
void calSave() { prefs.putBytes("cal", &cal, sizeof(cal)); }
void calLoad() {
  calDefaults();
  Cal t;
  if (prefs.getBytes("cal", &t, sizeof(t)) == sizeof(t) && t.ver == CAL_VER) cal = t;
}

// ======================= ADS1220 (SPI) =======================
SPISettings adsSpi(2000000, MSBFIRST, SPI_MODE1);
uint8_t adsRegCache[4] = {0xFF, 0xFF, 0xFF, 0xFF};

void adsCmd(uint8_t c) {
  SPI.beginTransaction(adsSpi);
  digitalWrite(PIN_ADS_CS, LOW);
  SPI.transfer(c);
  digitalWrite(PIN_ADS_CS, HIGH);
  SPI.endTransaction();
}
void adsWriteRegs(const uint8_t r[4]) {
  if (memcmp(r, adsRegCache, 4) == 0) return;
  SPI.beginTransaction(adsSpi);
  digitalWrite(PIN_ADS_CS, LOW);
  SPI.transfer(0x43);                         // WREG, reg0'dan başla, 4 register
  for (int i = 0; i < 4; i++) SPI.transfer(r[i]);
  digitalWrite(PIN_ADS_CS, HIGH);
  SPI.endTransaction();
  memcpy(adsRegCache, r, 4);
}
uint8_t adsReadReg(uint8_t reg) {
  SPI.beginTransaction(adsSpi);
  digitalWrite(PIN_ADS_CS, LOW);
  SPI.transfer(0x20 | (reg << 2));
  uint8_t v = SPI.transfer(0xFF);
  digitalWrite(PIN_ADS_CS, HIGH);
  SPI.endTransaction();
  return v;
}

// Tek dönüşüm. gainIdx: 0=x1 1=x2 2=x4 (PGA atlanır, tek uçlu ölçüm için).
// fast=true : 2000 SPS turbo (~0.6 ms)    fast=false: 20 SPS + 50/60 Hz bastırma (~51 ms)
bool adsConvert(uint8_t mux, uint8_t gainIdx, uint8_t vref, bool fast, int32_t &code) {
  uint8_t r[4];
  r[0] = (mux << 4) | (gainIdx << 1) | 0x01;
  r[1] = fast ? ((6 << 5) | (1 << 3)) : 0x00;
  r[2] = (vref << 6) | (fast ? 0 : (1 << 4));
  r[3] = 0x00;
  adsWriteRegs(r);
  adsCmd(0x08);                               // START/SYNC
  uint32_t t0 = micros(), lim = fast ? 5000 : 150000;
  while (digitalRead(PIN_ADS_DRDY) == HIGH) {
    if (micros() - t0 > lim) return false;
    if (!fast) delay(1);
  }
  SPI.beginTransaction(adsSpi);
  digitalWrite(PIN_ADS_CS, LOW);
  uint32_t b0 = SPI.transfer(0xFF), b1 = SPI.transfer(0xFF), b2 = SPI.transfer(0xFF);
  digitalWrite(PIN_ADS_CS, HIGH);
  SPI.endTransaction();
  int32_t v = (int32_t)((b0 << 16) | (b1 << 8) | b2);
  if (v & 0x800000) v -= 0x1000000;
  code = v;
  return true;
}
constexpr float FS_CODE = 8388608.0f;   // 2^23

float robustMean(int32_t *s, int n) {
  for (int i = 1; i < n; i++) { int32_t k = s[i]; int j = i - 1; while (j >= 0 && s[j] > k) { s[j + 1] = s[j]; j--; } s[j + 1] = k; }
  int trim = (n >= 8) ? n / 4 : 0;
  double sum = 0;
  for (int i = trim; i < n - trim; i++) sum += s[i];
  return (float)(sum / (n - 2 * trim));
}

// Dahili 2.048 V referansla, x1/x2/x4 otomatik kademe. Pin gerilimini döndürür.
bool adsVoltsAuto(uint8_t mux, uint8_t &g, int n, bool fast, float &volts, bool &clip) {
  int32_t c;
  for (int i = 0; i < 4; i++) {
    if (!adsConvert(mux, g, REF_INT, true, c)) return false;     // kademe seçimi hep hızlı
    float a = fabsf((float)c) / FS_CODE;
    if (a > 0.95f && g > 0) { g--; continue; }
    if (a < 0.45f && g < 2) { g++; continue; }
    break;
  }
  int32_t buf[16]; n = constrain(n, 1, 16);
  clip = false;
  for (int i = 0; i < n; i++) {
    if (!adsConvert(mux, g, REF_INT, fast, buf[i])) return false;
    if (abs(buf[i]) > 8380000) clip = true;
  }
  volts = robustMean(buf, n) / FS_CODE * 2.048f / (float)(1 << g);
  return true;
}
// AVDD referanslı oran (0..1): direnç ölçümü besleme değişiminden bağımsız
bool adsRatio(uint8_t mux, int n, bool fast, float &x) {
  int32_t buf[16]; n = constrain(n, 1, 16);
  for (int i = 0; i < n; i++) if (!adsConvert(mux, 0, REF_AVDD, fast, buf[i])) return false;
  x = robustMean(buf, n) / FS_CODE;
  return true;
}
bool adsAvdd(float &vdd) {
  int32_t c;
  if (!adsConvert(MUX_AVDD, 0, REF_INT, true, c)) return false;
  vdd = c / FS_CODE * 2.048f * 4.0f;
  return true;
}

// ======================= INA226 =======================
float inaShunt = 0;
bool i2cWrite16(uint8_t a, uint8_t reg, uint16_t v) {
  Wire.beginTransmission(a); Wire.write(reg); Wire.write((uint8_t)(v >> 8)); Wire.write((uint8_t)v);
  return Wire.endTransmission() == 0;
}
bool i2cRead16(uint8_t a, uint8_t reg, uint16_t &v) {
  Wire.beginTransmission(a); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)a, 2) != 2) return false;
  v = ((uint16_t)Wire.read() << 8); v |= (uint16_t)Wire.read();
  return true;
}
void inaConfig(bool fast) {
  uint16_t cfg = 0x4000 | ((uint16_t)(fast ? 1 : 3) << 9) | (4 << 6) | (4 << 3) | 7;
  i2cWrite16(INA_ADDR, 0x00, cfg);
}
bool inaRead() {
  uint16_t me, s;
  if (!i2cRead16(INA_ADDR, 0x06, me) || !(me & 0x0008)) return false;
  if (!i2cRead16(INA_ADDR, 0x01, s)) return false;
  inaShunt = (int16_t)s * 2.5e-6f;
  return true;
}

// ======================= RÖLE + REFERANS KAYNAĞI =======================
bool relayOn = false;
uint32_t relayT = 0;
int rrefSel = -1;
uint32_t rrefT = 0;

void rrefDrive(int r, int level) {     // level: HIGH/LOW ; r<0 → hepsi boşta
  for (int i = 0; i < 4; i++) if (i != r) pinMode(PIN_RREF[i], INPUT);
  if (r >= 0) { digitalWrite(PIN_RREF[r], level); pinMode(PIN_RREF[r], OUTPUT); digitalWrite(PIN_RREF[r], level); }
}
void rrefSelect(int r) {
  if (r == rrefSel) return;
  rrefDrive(r, HIGH);
  rrefSel = r; rrefT = millis();
}
void rrefSettle() {
  uint32_t need = (rrefSel == 3) ? 25 : 3;
  while (millis() - rrefT < need) delay(1);
}

float inputVolts() {   // VΩ girişindeki gerilim (bölücü üzerinden, hızlı)
  uint8_t g = 0; float v; bool c;
  if (!adsVoltsAuto(MUX_V, g, 1, true, v, c)) return 0;
  return (v - cal.vOff) * V_RATIO * cal.vGain;
}
// Röleyi aç/kapa. Kapatmadan önce probda dış gerilim var mı bakar.
bool relaySet(bool on) {
  if (on == relayOn) return true;
  if (on) {
    rrefSelect(-1);
    if (inputVolts() > 0.5f) { voltFault = true; return false; }
    digitalWrite(PIN_RELAY, HIGH);
  } else {
    rrefSelect(-1);
    digitalWrite(PIN_RELAY, LOW);
  }
  relayOn = on; relayT = millis();
  delay(8);                                   // röle kontak oturma süresi
  return true;
}
// Röle bağlıyken dış gerilim kontrolü (kaynak en fazla Vdd verebilir)
bool checkExternalVoltage() {
  float v = inputVolts();
  if (v > 3.8f) {
    relaySet(false);
    voltFault = true;
    return true;
  }
  return false;
}

// ======================= ÖLÇÜMLER =======================
struct Meas {
  bool ok = false, ol = false, resetFilter = false;
  float val = 0;
  Unit unit = U_V;
  float bar = 0;
  char sub[40] = "";
};
uint8_t gV = 0;
int nSamples() { return fastMode ? 4 : 2; }

Meas faultMeas() {
  Meas m; m.ok = true; m.ol = true;
  snprintf(m.sub, sizeof(m.sub), "GERILIM VAR! Probu cek");
  return m;
}
// Röle gerektiren modlar için ortak hazırlık
bool prepSource() {
  if (voltFault) {
    if (inputVolts() < 0.3f) voltFault = false;   // gerilim kalktıysa tekrar dene
    else return false;
  }
  if (!relaySet(true)) return false;
  return !checkExternalVoltage();
}

Meas measV() {
  Meas m; m.unit = U_V;
  relaySet(false);
  float vp; bool clip; uint8_t before = gV;
  if (!adsVoltsAuto(MUX_V, gV, nSamples(), fastMode, vp, clip)) { snprintf(m.sub, sizeof(m.sub), "ADC hatasi"); return m; }
  m.ok = true;
  m.resetFilter = (before != gV);
  m.val = (vp - cal.vOff) * V_RATIO * cal.vGain;
  m.ol = clip || m.val > V_MAX * 1.03f;
  m.bar = constrain(m.val / V_MAX, 0.0f, 1.0f);
  snprintf(m.sub, sizeof(m.sub), "Giris 10.5M  Kademe %.0fV", min(2.048f / (1 << gV) * V_RATIO, V_MAX));
  return m;
}

int ohmRange = 1;
// Paralel bölücü (10.51 MΩ) düzeltmeli direnç
bool ohmCompute(int r, float x, float &rx) {
  if (x >= 0.985f) return false;
  float rp = cal.rref[r] * x / (1.0f - x);
  if (rp >= R_DIV * 0.97f) return false;
  rx = 1.0f / (1.0f / fmaxf(rp, 1e-6f) - 1.0f / R_DIV);
  return true;
}

Meas measOhm() {
  Meas m; m.unit = U_OHM;
  if (!prepSource()) return faultMeas();
  rrefSelect(ohmRange);
  rrefSettle();
  float x;
  if (!adsRatio(MUX_R, nSamples(), fastMode, x)) { snprintf(m.sub, sizeof(m.sub), "ADC hatasi"); return m; }
  float rx = 0;
  bool open = !ohmCompute(ohmRange, x, rx);
  int nr = ohmRange;
  if (open) nr = 3;
  else if (rx > 3.0f * RREF_NOM[ohmRange] && ohmRange < 3) nr = ohmRange + 1;
  else if (rx < 0.3f * RREF_NOM[ohmRange] && ohmRange > 0) nr = ohmRange - 1;
  if (nr != ohmRange) { ohmRange = nr; m.resetFilter = true; return m; }
  m.ok = true;
  m.ol = open || rx > R_MAX;
  m.val = m.ol ? 0 : rx;
  m.bar = constrain(x, 0.0f, 1.0f);
  const char *rn[4] = {"1k", "10k", "100k", "1M"};
  snprintf(m.sub, sizeof(m.sub), "Ref %s", rn[ohmRange]);
  return m;
}

bool beepOn = false;
uint32_t contCheckT = 0;
Meas measCont() {
  Meas m; m.unit = U_OHM;
  if (millis() - contCheckT > 200 || !relayOn) {     // dış gerilim kontrolü seyrek (hız için)
    contCheckT = millis();
    if (!prepSource()) { beepOn = false; return faultMeas(); }
  }
  rrefSelect(0);
  rrefSettle();
  int32_t c;
  if (!adsConvert(MUX_R, 0, REF_AVDD, true, c)) { beepOn = false; return m; }   // ~0.6 ms
  m.ok = true;
  float x = c / FS_CODE, rx = 0;
  bool open = !ohmCompute(0, x, rx) || rx > 1000.0f;
  beepOn = !open && rx < cal.contTh;
  m.ol = open;
  m.val = open ? 0 : fmaxf(rx, 0.0f);
  m.bar = beepOn ? 1 : 0;
  snprintf(m.sub, sizeof(m.sub), "Esik < %.0f ohm", cal.contTh);
  return m;
}

Meas measDiode() {
  Meas m; m.unit = U_V;
  if (!prepSource()) return faultMeas();
  rrefSelect(0);
  rrefSettle();
  float x, vdd;
  if (!adsAvdd(vdd) || !adsRatio(MUX_R, nSamples(), fastMode, x)) { snprintf(m.sub, sizeof(m.sub), "ADC hatasi"); return m; }
  m.ok = true;
  float vx = x * vdd;
  m.ol = x > 0.95f;
  m.val = vx;
  m.bar = constrain(x, 0.0f, 1.0f);
  if (m.ol) snprintf(m.sub, sizeof(m.sub), "ACIK / ters yon");
  else if (vx < 0.03f) snprintf(m.sub, sizeof(m.sub), "KISA DEVRE");
  else snprintf(m.sub, sizeof(m.sub), "If = %.2f mA", (vdd - vx) / cal.rref[0] * 1000.0f);
  return m;
}

// ---- Kapasite: RC şarj süresi, karşılaştırıcı + µs zamanlayıcı ----
volatile int64_t capT1 = 0;
volatile bool capHit = false;
void IRAM_ATTR capIsr() { if (!capHit) { capT1 = esp_timer_get_time(); capHit = true; } }

// 0: tamam, 1: zaman aşımı, 2: boşaltılamadı (kaçak/gerilim)
int capCharge(int r, float &tUs, uint32_t timeoutMs) {
  rrefDrive(0, LOW); rrefSel = -2;                 // 1k üzerinden boşalt
  uint32_t t0 = millis();
  for (;;) {
    float x;
    if (!adsRatio(MUX_R, 1, true, x)) return 2;
    if (x < 0.0005f && digitalRead(PIN_CMP) == LOW) break;
    if (millis() - t0 > 5000) return 2;
    delay(1);
  }
  delay(2);
  capHit = false;
  attachInterrupt(digitalPinToInterrupt(PIN_CMP), capIsr, RISING);
  pinMode(PIN_RREF[0], INPUT);
  digitalWrite(PIN_RREF[r], HIGH);
  pinMode(PIN_RREF[r], OUTPUT);
  int64_t ts = esp_timer_get_time();
  while (!capHit && (esp_timer_get_time() - ts) < (int64_t)timeoutMs * 1000) {
    if (r == 0 || r == 1) delay(1); else yield();
  }
  detachInterrupt(digitalPinToInterrupt(PIN_CMP));
  bool hit = capHit;
  int64_t t1 = capT1;
  rrefDrive(-1, LOW); rrefSel = -1;
  if (!hit) return 1;
  tUs = (float)(t1 - ts);
  return 0;
}
float capFromTime(int r, float tUs) {
  float rr = cal.rref[r];
  float rth = rr * R_DIV / (rr + R_DIV);           // bölücü paralel etkisi (Thevenin)
  float kth = CMP_K * (rr + R_DIV) / R_DIV;        // eşik / Thevenin gerilimi
  if (kth >= 0.999f) return NAN;
  return (tUs * 1e-6f) / (rth * logf(1.0f / (1.0f - kth)));
}

int capRange = 0;
Meas measCap() {
  Meas m; m.unit = U_F;
  if (!prepSource()) return faultMeas();
  float t = 0;
  int res = 1;
  for (int tries = 0; tries < 5; tries++) {
    uint32_t tmo = (capRange == 0) ? 2500 : 700;
    res = capCharge(capRange, t, tmo);
    if (res == 2) break;
    if (res == 1) { if (capRange > 0) { capRange--; continue; } break; }
    if (t < 3000.0f && capRange < 3) { capRange++; continue; }     // çok hızlı → büyük Rref
    if (t > 400000.0f && capRange > 0) { capRange--; continue; }   // çok yavaş → küçük Rref
    break;
  }
  if (checkExternalVoltage()) return faultMeas();
  m.ok = true;
  m.resetFilter = true;
  if (res == 2) { m.ol = true; snprintf(m.sub, sizeof(m.sub), "Bosaltilamadi / kacak"); return m; }
  if (res == 1) { m.ol = true; snprintf(m.sub, sizeof(m.sub), "Cok buyuk (>2000uF)"); return m; }
  float c = capFromTime(capRange, t) * cal.cGain - cal.cOff;
  m.val = fmaxf(c, 0.0f);
  m.bar = constrain(t / 400000.0f, 0.0f, 1.0f);
  const char *rn[4] = {"1k", "10k", "100k", "1M"};
  snprintf(m.sub, sizeof(m.sub), "Ref %s  t=%.0fus", rn[capRange], t);
  return m;
}

Meas measA() {
  Meas m; m.unit = U_A;
  relaySet(false);
  if (!inaOk) { m.ok = true; m.ol = true; snprintf(m.sub, sizeof(m.sub), "INA226 yok"); return m; }
  if (!inaRead()) return m;
  m.ok = true;
  m.val = (inaShunt / SHUNT_OHM - cal.iOff) * cal.iGain;
  m.ol = fabsf(inaShunt) >= 0.0815f;
  m.bar = constrain(fabsf(m.val) / (0.08192f / SHUNT_OHM), 0.0f, 1.0f);
  snprintf(m.sub, sizeof(m.sub), "Prob A girisinde! max 0.8A");
  return m;
}

Meas measure() {
  if (mode != M_CONT) beepOn = false;
  switch (mode) {
    case M_V:     return measV();
    case M_OHM:   return measOhm();
    case M_CONT:  return measCont();
    case M_DIODE: return measDiode();
    case M_CAP:   return measCap();
    case M_A:     return measA();
    default:      return Meas();
  }
}

// ======================= FİLTRE =======================
float fState = 0; bool fInit = false;
float filterStep(float x, float relTol, float absTol) {
  float alpha = fastMode ? 0.5f : 0.3f;
  if (!fInit || fabsf(x - fState) > fmaxf(fabsf(fState) * relTol, absTol)) { fState = x; fInit = true; }
  else fState += alpha * (x - fState);
  return fState;
}

// ======================= GÖSTERİM =======================
struct Shown { bool valid = false, ol = false; float val = 0; Unit unit = U_V; float bar = 0; char sub[40] = ""; } shown;

void fmtValue(float v, Unit u, int sig, char *num, size_t nlen, char *unitO, char *unitW) {
  float a = fabsf(v), mul = 1;
  const char *po = "", *pw = "";
  int maxDec = 4;
  if (u == U_OHM) {
    if (a >= 1e6f)      { mul = 1e-6f; po = pw = "M"; }
    else if (a >= 1e3f) { mul = 1e-3f; po = pw = "k"; }
    else maxDec = 2;
  } else if (u == U_F) {
    if (a < 1e-9f)      { mul = 1e12f; po = pw = "p"; maxDec = 0; }
    else if (a < 1e-6f) { mul = 1e9f;  po = pw = "n"; maxDec = 2; }
    else if (a < 1e-3f) { mul = 1e6f;  po = "\xE6"; pw = "µ"; maxDec = 3; }
    else                { mul = 1e3f;  po = pw = "m"; maxDec = 3; }
    sig = min(sig, 4);
  } else if (a < 1.0f) { mul = 1e3f; po = pw = "m"; maxDec = (u == U_V) ? 3 : 2; }
  float s = v * mul, as = fabsf(s);
  int intDigits = (as >= 1.0f) ? (int)floorf(log10f(as)) + 1 : 1;
  int dec = constrain(sig - intDigits, 0, maxDec);
  snprintf(num, nlen, "%.*f", dec, s);
  const char *uo = (u == U_V) ? "V" : (u == U_A) ? "A" : (u == U_F) ? "F" : "\xEA";
  const char *uw = (u == U_V) ? "V" : (u == U_A) ? "A" : (u == U_F) ? "F" : "Ω";
  snprintf(unitO, 8, "%s%s", po, uo);
  snprintf(unitW, 8, "%s%s", pw, uw);
}

char webNum[16] = "----", webUnit[8] = "", webSub[48] = "";

void render() {
  char num[16], uo[8], uw[8];
  if (!shown.valid)  { strcpy(num, "----"); uo[0] = uw[0] = 0; }
  else if (shown.ol) { strcpy(num, "OL");   uo[0] = uw[0] = 0; }
  else fmtValue(shown.val, shown.unit, fastMode ? 5 : 6, num, sizeof(num), uo, uw);
  strlcpy(webNum, num, sizeof(webNum));
  strlcpy(webUnit, uw, sizeof(webUnit));
  strlcpy(webSub, shown.sub, sizeof(webSub));
  if (!oledOk) return;

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print(MODE_OLED[mode]);
  char tags[16];
  snprintf(tags, sizeof(tags), "%s%s%s", relOn ? "R " : "", holdOn ? "H " : "", fastMode ? "HIZ" : "HAS");
  oled.setCursor(128 - strlen(tags) * 6, 0);
  oled.print(tags);
  oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

  int len = strlen(num), ulen = strlen(uo);
  int sz = (len * 18 + ulen * 6 + 2 <= 128) ? 3 : 2;
  int usz = (len * 6 * sz + ulen * 12 + 2 <= 128) ? 2 : 1;
  int wNum = len * 6 * sz, wUnit = ulen * 6 * usz;
  int x = 128 - wNum - wUnit - (ulen ? 2 : 0);
  if (x < 0) x = 0;
  oled.setTextSize(sz);
  oled.setCursor(x, 16);
  oled.print(num);
  if (ulen) { oled.setTextSize(usz); oled.setCursor(128 - wUnit, 16 + 8 * sz - 8 * usz); oled.print(uo); }

  oled.drawRect(0, 44, 128, 6, SSD1306_WHITE);
  int bw = (int)(shown.bar * 124);
  if (bw > 0) oled.fillRect(2, 46, bw, 2, SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 55);
  oled.print(shown.sub);
  oled.display();
}

// ======================= KONTROL =======================
void setMode(Mode m) {
  mode = m;
  holdOn = false; relOn = false; relVal = 0;
  fInit = false; shown.valid = false;
  voltFault = false; beepOn = false;
  digitalWrite(PIN_BUZZER, LOW);
  if (m == M_V || m == M_A) relaySet(false);
  if (m == M_OHM) ohmRange = 1;
  if (m == M_CAP) capRange = 0;
}
void setSpeed(bool fast) {
  fastMode = fast;
  if (inaOk) inaConfig(fast);
  fInit = false;
}
void toggleRel() {
  if (mode == M_CONT || mode == M_DIODE) return;
  if (relOn) { relOn = false; relVal = 0; }
  else if (shown.valid && !shown.ol) { relOn = true; relVal = shown.val; }
  fInit = false;
}

struct Btn { int pin; bool state; uint32_t tChange, tDown; bool longFired; };
Btn bMode{PIN_BTN_MODE, false, 0, 0, false}, bHold{PIN_BTN_HOLD, false, 0, 0, false};
int btnPoll(Btn &b) {
  bool down = digitalRead(b.pin) == LOW;
  uint32_t now = millis();
  if (down != b.state && now - b.tChange > 25) {
    b.state = down; b.tChange = now;
    if (down) { b.tDown = now; b.longFired = false; }
    else if (!b.longFired) return 1;
  }
  if (b.state && !b.longFired && now - b.tDown > 700) { b.longFired = true; return 2; }
  return 0;
}
void handleButtons() {
  int e = btnPoll(bMode);
  if (e == 1) setMode((Mode)((mode + 1) % M_COUNT));
  else if (e == 2) setSpeed(!fastMode);
  e = btnPoll(bHold);
  if (e == 1) holdOn = !holdOn;
  else if (e == 2) toggleRel();
}

// ======================= SERİ KALİBRASYON =======================
void printCal() {
  Serial.printf("vGain=%.6f vOff=%.7f V\n", cal.vGain, cal.vOff);
  Serial.printf("iGain=%.6f iOff=%.6f A\n", cal.iGain, cal.iOff);
  for (int i = 0; i < 4; i++) Serial.printf("rref[%d]=%.3f ohm (nominal %.0f)\n", i, cal.rref[i], RREF_NOM[i]);
  Serial.printf("cGain=%.5f cOff=%.3g F\n", cal.cGain, cal.cOff);
  Serial.printf("sureklilik esigi=%.1f ohm\n", cal.contTh);
}
void printHelp() {
  Serial.println(F(
    "Komutlar (115200 baud):\n"
    "  sifirv           problar birbirine kisa devre: gerilim sifiri\n"
    "  kalv 10.000      bilinen gerilim uygulayip kazanc (V)\n"
    "  kalr 0 1000.0    kademe(0=1k 1=10k 2=100k 3=1M) icin bilinen direnc\n"
    "  sifirc           problar acik: kablo kapasitesi sifiri\n"
    "  kalc 1.000e-6    bilinen kondansator (F) ile kazanc\n"
    "  sifiri           A girisi bos: akim sifiri\n"
    "  kali 0.5000      bilinen akim (A) ile kazanc\n"
    "  esik 30          sureklilik esigi (ohm)\n"
    "  goster | fabrika"));
}
float precisePinV() {
  relaySet(false);
  uint8_t g = 0; float v = 0, acc = 0; bool clip;
  for (int k = 0; k < 4; k++) { adsVoltsAuto(MUX_V, g, 4, false, v, clip); acc += v; }
  return acc / 4;
}
float preciseIraw() {
  inaConfig(false);
  float acc = 0; int got = 0; uint32_t t0 = millis();
  while (got < 8 && millis() - t0 < 3000) { if (inaRead()) { acc += inaShunt / SHUNT_OHM; got++; } delay(5); }
  inaConfig(fastMode);
  return got ? acc / got : 0;
}
float preciseCapRaw() {
  Mode saved = mode; mode = M_CAP;
  float acc = 0; int got = 0;
  for (int k = 0; k < 4; k++) {
    cal.cGain = 1; float off = cal.cOff; cal.cOff = 0;
    Meas m = measCap();
    cal.cOff = off;
    if (m.ok && !m.ol) { acc += m.val; got++; }
  }
  mode = saved;
  return got ? acc / got : NAN;
}

void handleSerial() {
  static char line[64]; static int len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c != '\n') { if (len < 63) line[len++] = c; continue; }
    line[len] = 0; len = 0;
    char cmd[16] = ""; float a = 0, b = 0;
    int n = sscanf(line, "%15s %f %f", cmd, &a, &b);
    if (n < 1) continue;
    String s(cmd); s.toLowerCase();
    if (s == "sifirv") {
      float vp = precisePinV();
      if (fabsf(vp) > 0.002f) Serial.println(F("HATA: problar kisa devre degil gibi."));
      else { cal.vOff = vp; calSave(); Serial.printf("vOff=%.7f kaydedildi\n", vp); }
    } else if (s == "kalv" && n >= 2) {
      float vin = (precisePinV() - cal.vOff) * V_RATIO;
      if (vin < 1.0f) Serial.println(F("HATA: en az 1 V uygulayin (tercihen 10 V)."));
      else { cal.vGain = a / vin; calSave(); Serial.printf("vGain=%.6f kaydedildi\n", cal.vGain); }
    } else if (s == "kalr" && n >= 3) {
      int r = (int)a;
      if (r < 0 || r > 3) { Serial.println(F("HATA: kademe 0-3")); continue; }
      if (!relaySet(true)) { Serial.println(F("HATA: probda gerilim var")); continue; }
      rrefSelect(r); delay(40);
      float x = 0; adsRatio(MUX_R, 16, false, x);
      if (x < 0.05f || x > 0.95f) Serial.println(F("HATA: direnc bu kademeye uygun degil (Rref'in 0.1x-10x arasi)."));
      else {
        // Rx_bilinen || R_DIV = Rref * x/(1-x)  →  Rref
        float rp = 1.0f / (1.0f / b + 1.0f / R_DIV);
        cal.rref[r] = rp * (1.0f - x) / x; calSave();
        Serial.printf("rref[%d]=%.3f kaydedildi\n", r, cal.rref[r]);
      }
      rrefSelect(-1);
    } else if (s == "sifirc") {
      float c0 = preciseCapRaw();
      if (isnan(c0) || c0 > 2e-9f) Serial.println(F("HATA: problar acik olmali."));
      else { cal.cOff = c0; calSave(); Serial.printf("cOff=%.3g F kaydedildi\n", c0); }
    } else if (s == "kalc" && n >= 2) {
      float cr = preciseCapRaw();
      if (isnan(cr) || cr <= cal.cOff) Serial.println(F("HATA: olcum yapilamadi."));
      else { cal.cGain = a / (cr - cal.cOff); calSave(); Serial.printf("cGain=%.5f kaydedildi\n", cal.cGain); }
    } else if (s == "sifiri") {
      if (!inaOk) { Serial.println(F("HATA: INA226 yok")); continue; }
      cal.iOff = preciseIraw(); calSave(); Serial.printf("iOff=%.6f kaydedildi\n", cal.iOff);
    } else if (s == "kali" && n >= 2) {
      if (!inaOk) { Serial.println(F("HATA: INA226 yok")); continue; }
      float ir = preciseIraw() - cal.iOff;
      if (fabsf(ir) < 0.01f) Serial.println(F("HATA: en az 10 mA gerekli."));
      else { cal.iGain = a / ir; calSave(); Serial.printf("iGain=%.6f kaydedildi\n", cal.iGain); }
    } else if (s == "esik" && n >= 2) {
      cal.contTh = constrain(a, 1.0f, 200.0f); calSave(); Serial.printf("esik=%.1f\n", cal.contTh);
    } else if (s == "goster") printCal();
    else if (s == "fabrika") { calDefaults(); calSave(); Serial.println(F("Fabrika ayarlari.")); }
    else printHelp();
    fInit = false;
  }
}

// ======================= WEB ARAYÜZÜ =======================
const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="tr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>KOÇ Multimetre</title>
<style>
body{margin:0;font-family:system-ui,sans-serif;background:#0d1117;color:#e6edf3;display:flex;justify-content:center}
.c{width:min(94vw,520px);margin-top:16px;background:#161b22;border:1px solid #30363d;border-radius:14px;padding:16px}
.t{display:flex;justify-content:space-between;align-items:center;color:#8b949e}
.t b{color:#e6edf3;font-size:18px}
.g span{padding:2px 8px;border-radius:6px;background:#30363d;margin-left:6px;font-size:13px}
.g .on{background:#d29922;color:#000}
.v{font-family:ui-monospace,Consolas,monospace;font-size:clamp(46px,16vw,92px);text-align:right;line-height:1.15;margin:12px 0;font-variant-numeric:tabular-nums}
.u{font-size:.42em;color:#8b949e;margin-left:8px}
.ol{color:#f85149}
.b{height:8px;background:#30363d;border-radius:4px;overflow:hidden}.b i{display:block;height:100%;background:#2f81f7;width:0;transition:width .1s}
.s{margin-top:8px;color:#8b949e;min-height:1.3em}
.s.w{color:#f85149;font-weight:700}
.m{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin-top:16px}
.r{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin-top:6px}
button{padding:12px 4px;border-radius:10px;border:1px solid #30363d;background:#21262d;color:#e6edf3;font-size:14px}
button.a{background:#2f81f7;border-color:#2f81f7}
.e{color:#f85149;font-size:13px;margin-top:8px;min-height:1em}
</style></head><body><div class="c">
<div class="t"><b id="mo">KOÇ Multimetre</b><div class="g"><span id="sp">-</span><span id="ho">HOLD</span><span id="re">REL</span></div></div>
<div class="v"><span id="nu">----</span><span class="u" id="un"></span></div>
<div class="b"><i id="ba"></i></div>
<div class="s" id="su"></div>
<div class="m" id="ms"></div>
<div class="r"><button onclick="c('hold')">Tut</button><button onclick="c('rel')">Bağıl (REL)</button><button onclick="c('speed')">Hızlı / Hassas</button></div>
<div class="e" id="er"></div>
</div><script>
const L=["V ⎓","Ω Direnç","Süreklilik","Diyot","Kapasite","A Akım"],$=i=>document.getElementById(i);
L.forEach((t,i)=>{const b=document.createElement('button');b.textContent=t;b.onclick=()=>c('m'+i);$('ms').appendChild(b)});
function c(x){fetch('/cmd?c='+x)}
async function p(){try{const d=await(await fetch('/api')).json();
$('mo').textContent=d.mn;$('nu').textContent=d.n;$('nu').className=d.n=='OL'?'ol':'';$('un').textContent=d.u;
$('ba').style.width=(d.b*100)+'%';$('ba').style.background=d.bp?'#3fb950':'#2f81f7';
$('su').textContent=d.s;$('su').className=d.s.indexOf('GERILIM')>=0?'s w':'s';
$('sp').textContent=d.f?'HIZLI':'HASSAS';$('ho').className=d.h?'on':'';$('re').className=d.r?'on':'';
[...$('ms').children].forEach((b,i)=>b.className=i==d.m?'a':'');$('er').textContent='';setTimeout(p,120)}
catch(e){$('er').textContent='Bağlantı bekleniyor…';setTimeout(p,1000)}}p();
</script></body></html>)HTML";

void webSetup() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  server.on("/", []() { server.send(200, "text/html; charset=utf-8", String(PAGE)); });
  server.on("/api", []() {
    char sub[96]; size_t j = 0;
    for (const char *p = webSub; *p && j < sizeof(sub) - 2; p++) { if (*p == '"' || *p == '\\') sub[j++] = '\\'; sub[j++] = *p; }
    sub[j] = 0;
    char js[288];
    snprintf(js, sizeof(js),
      "{\"m\":%d,\"mn\":\"%s\",\"n\":\"%s\",\"u\":\"%s\",\"s\":\"%s\",\"b\":%.3f,\"bp\":%d,\"h\":%d,\"r\":%d,\"f\":%d}",
      (int)mode, MODE_WEB[mode], webNum, webUnit, sub, shown.bar, beepOn ? 1 : 0, holdOn ? 1 : 0, relOn ? 1 : 0, fastMode ? 1 : 0);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", js);
  });
  server.on("/cmd", []() {
    String c = server.arg("c");
    if (c == "hold") holdOn = !holdOn;
    else if (c == "rel") toggleRel();
    else if (c == "speed") setSpeed(!fastMode);
    else if (c.length() == 2 && c[0] == 'm' && c[1] >= '0' && c[1] < '0' + M_COUNT) setMode((Mode)(c[1] - '0'));
    server.send(200, "text/plain", "ok");
  });
  server.begin();
}

// ======================= KURULUM / DÖNGÜ =======================
void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAY, OUTPUT);  digitalWrite(PIN_RELAY, LOW);     // açılışta giriş ayrık
  pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_BTN_MODE, INPUT_PULLUP);
  pinMode(PIN_BTN_HOLD, INPUT_PULLUP);
  pinMode(PIN_CMP, INPUT);
  pinMode(PIN_ADS_DRDY, INPUT);
  pinMode(PIN_ADS_CS, OUTPUT); digitalWrite(PIN_ADS_CS, HIGH);
  rrefDrive(-1, LOW);

  SPI.begin(18, 19, 23, PIN_ADS_CS);
  adsCmd(0x06);                                  // RESET
  delay(2);
  uint8_t test[4] = {0x81, 0x00, 0x00, 0x00};
  adsWriteRegs(test);
  adsOk = (adsReadReg(0) == 0x81);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  prefs.begin("mm", false);
  calLoad();

  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (oledOk) { oled.cp437(true); oled.clearDisplay(); oled.display(); }
  uint16_t tmp;
  inaOk = i2cRead16(INA_ADDR, 0xFE, tmp);
  setSpeed(true);

  Serial.printf("\nKOC Multimetre v2 | ADS1220:%s INA226:%s OLED:%s\n",
                adsOk ? "OK" : "YOK", inaOk ? "OK" : "YOK", oledOk ? "OK" : "YOK");
  printHelp();
  if (WIFI_ENABLE) {
    webSetup();
    Serial.printf("Wi-Fi: %s  sifre: %s  adres: http://%s\n", AP_SSID, AP_PASS, WiFi.softAPIP().toString().c_str());
  }
  setMode(M_V);
}

uint32_t lastRender = 0;

void loop() {
  handleButtons();
  handleSerial();
  if (WIFI_ENABLE) server.handleClient();

  Meas m = measure();
  digitalWrite(PIN_BUZZER, (beepOn || voltFault) ? HIGH : LOW);   // dış gerilimde de uyarı sesi

  if (m.resetFilter || (m.ok && m.ol)) fInit = false;
  if (m.ok && !holdOn) {
    float v = m.val;
    if (!m.ol && mode != M_CONT && mode != M_CAP) {
      float absTol = (m.unit == U_A) ? 0.0005f : (m.unit == U_OHM) ? 0.2f : 0.002f;
      v = filterStep(v, 0.002f, absTol);
    }
    shown.valid = true;
    shown.ol = m.ol;
    shown.val = (relOn && !m.ol) ? v - relVal : v;
    shown.unit = m.unit;
    shown.bar = m.bar;
    strlcpy(shown.sub, m.sub, sizeof(shown.sub));
  }

  uint32_t now = millis();
  if (now - lastRender >= (fastMode ? 70u : 150u)) { lastRender = now; render(); }
  if (!m.ok) delay(1);
}
