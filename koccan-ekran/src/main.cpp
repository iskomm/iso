// Koccan ekran: ESP32-2432S028. Acilis animasyonu, gosterge, ariza kodlari, Bluetooth.
#include <Arduino.h>
#include <BluetoothSerial.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include "acilis_animasyon.h"
#include "arayuz.h"
#include "dokunmatik.h"
#include "uyari.h"

using namespace arayuz;

static const char *VARSAYILAN_ADAPTOR = "OBDII";
static const char *ADAPTOR_PIN = "1234";
static const float STOKIYO = 14.7f;  // benzin

TFT_eSPI tft;
BluetoothSerial bt;
Preferences ayar;

static Veri veri;  // iki cekirdek paylasir, yalnizca kilit altinda erisilir
static uint32_t olcumZ[olcum::SAYI];
static uint8_t okunacak[4];  // ekranda secili degerler, ilki buyuk kadran
static volatile bool kronoModu = false;  // 0-100 sayfasi acik
static Istek istek = {YOK, 0};
static SemaphoreHandle_t kilitSem;
struct Kilit {
  Kilit() { xSemaphoreTake(kilitSem, portMAX_DELAY); }
  ~Kilit() { xSemaphoreGive(kilitSem); }
};

static void baglantiYaz(Baglanti b) { Kilit k; veri.baglanti = b; }
static void arizaYaz(ArizaDurum d) { Kilit k; veri.ariza = d; }
static bool istekVar() { Kilit k; return istek.tur != YOK; }
static Istek istekAl() { Kilit k; const Istek i = istek; istek = {YOK, 0}; return i; }
static void olcumYaz(int no, float deger) {
  Kilit k;
  veri.olcum[no] = deger;
  olcumZ[no] = millis();
}

// Komutu yollar, '>' gelene kadar okur.
static bool sor(const char *komut, char *yanit, size_t boy, uint32_t sure) {
  while (bt.available()) bt.read();
  char paket[16];  // tek Bluetooth paketi: ayri yollamak gecikme ekler
  bt.write((const uint8_t *)paket, snprintf(paket, sizeof paket, "%s\r", komut));
  size_t n = 0;
  const uint32_t bas = millis();
  while (millis() - bas < sure && bt.connected()) {
    while (bt.available()) {
      const char c = (char)bt.read();
      if (c == '>') { yanit[n] = 0; return true; }
      if (c && n + 1 < boy) yanit[n++] = c;
    }
    delay(1);
  }
  yanit[n] = 0;
  return false;
}

static char y[768];  // yalnizca OBD gorevi kullanir
static bool mapVar, canHat;
static const char *hizliEk = "";  // "1": adaptor ilk yanitta beklemeden doner
static float atmosfer;

// Aracin verdigi PID'leri bulur. Kontak kapaliysa false doner.
static bool aracTani() {
  uint8_t b[4], afr = 0;
  bool destek[olcum::SAYI] = {};
  auto destekBak = [&](uint8_t taban) {
    for (int i = 0; i < olcum::SAYI; i++) {
      const uint8_t p = olcum::LISTE[i].pid;
      if (p > taban && p <= taban + 0x20) destek[i] = obd::destekli(y, taban, p);
    }
  };
  if (!sor("0100", y, sizeof y, 12000) || !obd::baytlar(y, 0x00, b, 4)) return false;
  destek[olcum::AKU] = true;
  destekBak(0x00);
  mapVar = obd::destekli(y, 0x00, 0x0B);
  atmosfer = 101.3f;
  if (sor("0120", y, sizeof y, 3000)) {
    destekBak(0x20);
    if (obd::destekli(y, 0x20, 0x24)) afr = 0x24;  // once genis bant sensor (olculen)
    else if (obd::destekli(y, 0x20, 0x34)) afr = 0x34;
    if (obd::destekli(y, 0x20, 0x33) && sor("0133", y, sizeof y, 1500)) obd::kpa(y, 0x33, &atmosfer);
  }
  // Sensor okunamiyorsa beynin hedef degeri
  if (sor("0140", y, sizeof y, 3000)) {
    destekBak(0x40);
    if (!afr && obd::destekli(y, 0x40, 0x44)) afr = 0x44;
  }
  // Sondaki "1" bazi klon adaptorlerde calismaz, once dene
  hizliEk = sor("01001", y, sizeof y, 3000) && obd::baytlar(y, 0x00, b, 4) ? "1" : "";
  sor("ATDPN", y, sizeof y, 1000);
  canHat = obd::canMi(y);
  destek[olcum::AFR] = afr != 0;
  destek[olcum::TURBO] = mapVar;
  Kilit k;
  veri.afrPid = afr;
  memcpy(veri.destek, destek, sizeof destek);
  return true;
}

static bool pidSor(uint8_t pid) {
  char komut[8];
  snprintf(komut, sizeof komut, "01%02X%s", pid, hizliEk);
  return sor(komut, y, sizeof y, 1500);
}

static void arizaOku() {
  arizaYaz(OKUNUYOR);
  static obd::Kodlar kayitli, bekleyen;
  kayitli.adet = bekleyen.adet = 0;
  const bool tamam = sor("03", y, sizeof y, 6000) && obd::arizalar(y, 0x43, canHat, &kayitli);
  if (tamam && sor("07", y, sizeof y, 6000)) obd::arizalar(y, 0x47, canHat, &bekleyen);  // desteklenmeyebilir
  Kilit k;
  veri.kayitli = kayitli;
  veri.bekleyen = bekleyen;
  veri.ariza = tamam ? OKUNDU : OKUNAMADI;
}

static void arizaSil() {
  arizaYaz(SILINIYOR);
  const bool tamam = sor("04", y, sizeof y, 8000) && !strncmp(y + strspn(y, "\r\n "), "44", 2);
  if (!tamam) { arizaYaz(SILINEMEDI); return; }
  delay(1000);
  arizaOku();
}

static void cihazBulundu(BTAdvertisedDevice *d) {
  Kilit k;
  if (veri.cihazSayi >= CIHAZ_MAX) return;
  Cihaz &c = veri.cihaz[veri.cihazSayi];
  memset(&c, 0, sizeof c);
  if (d->haveName()) strncpy(c.ad, d->getName().c_str(), sizeof c.ad - 1);
  memcpy(c.adres, *d->getAddress().getNative(), 6);
  c.rssi = d->haveRSSI() ? d->getRSSI() : -90;
  veri.cihazSayi++;
}

static void tara() {
  if (bt.connected()) bt.disconnect();
  {
    Kilit k;
    veri.cihazSayi = 0;
    veri.baglanti = TARANIYOR;
  }
  if (bt.discoverAsync(cihazBulundu, 10240)) delay(10500);
  bt.discoverAsyncStop();
  baglantiYaz(SECIM_BEKLIYOR);
  for (int i = 0; i < 300 && !istekVar(); i++) delay(100);  // 30 sn secim bekle
}

static void adaptorSec(int no) {
  Cihaz c;
  {
    Kilit k;
    if (no >= veri.cihazSayi) return;
    c = veri.cihaz[no];
    if (c.ad[0]) strcpy(veri.adaptor, c.ad);
    else snprintf(veri.adaptor, sizeof veri.adaptor, "Adsız cihaz");
  }
  ayar.putString("ad", c.ad);
  ayar.putBytes("adres", c.adres, 6);
}

static bool baglan() {
  baglantiYaz(BAGLANIYOR);
  const String ad = ayar.getString("ad", VARSAYILAN_ADAPTOR);
  if (ad.length() && bt.connect(ad)) return true;
  uint8_t adres[6];
  if (istekVar() || ayar.getBytes("adres", adres, 6) != 6) return false;
  return bt.connect(adres);
}

// Tek bir degeri okur. Aractan yanit geldiyse true.
static bool degerOku(int no) {
  const olcum::Tanim &t = olcum::LISTE[no];
  float v;
  if (no == olcum::AFR) {
    uint8_t pid;
    { Kilit k; pid = veri.afrPid; }
    if (!pidSor(pid) || !obd::lambda(y, pid, &v)) return false;
    olcumYaz(no, v * STOKIYO);
  } else if (no == olcum::TURBO) {
    if (!pidSor(0x0B) || !obd::kpa(y, 0x0B, &v)) return false;
    olcumYaz(no, (v - atmosfer) / 100.0f);
  } else if (no == olcum::AKU) {
    if (!sor("ATRV", y, sizeof y, 1000)) return false;
    v = atof(y + strspn(y, "\r\n "));
    if (v > 5 && v < 20) olcumYaz(no, v);
    return false;  // adaptorden gelir, aracin yanit verdigini gostermez
  } else {
    uint8_t b[2];
    if (!pidSor(t.pid) || !obd::baytlar(y, t.pid, b, t.bayt)) return false;
    olcumYaz(no, olcum::coz(t, b));
  }
  return true;
}

// Her turda: buyuk kadran, turbo ve digerlerinden sirasi gelen bir deger.
// Hizli degisenler yavaslardan 10 kat sik okunur.
static bool turOku() {
  static uint32_t deneme[olcum::SAYI];
  int ana = -1, sec = -1;
  bool turbo;
  uint32_t enUzun = 0;
  {
    Kilit k;
    turbo = veri.destek[olcum::TURBO];
    if (veri.destek[okunacak[0]] && olcum::LISTE[okunacak[0]].hizli) ana = okunacak[0];
    // Ekranda olmasa da okunur: devir isiklari ve uyarilar icin
    static const uint8_t HEP[] = {olcum::DEVIR, olcum::SU, olcum::YAG, olcum::AKU, olcum::AFR};
    for (int i = 0; i < 9; i++) {
      const int o = i < 4 ? okunacak[i] : HEP[i - 4];
      if (i == 8 && (veri.afrPid == 0x44 || !turbo)) continue;  // karisim uyarisi olcum ve turbo ister
      if (!veri.destek[o] || o == ana || o == olcum::TURBO) continue;
      const uint32_t bekleme = (millis() - deneme[o]) * (olcum::LISTE[o].hizli ? 10 : 1);
      if (sec < 0 || bekleme > enUzun) { sec = o; enUzun = bekleme; }
    }
  }
  bool geldi = false;
  if (ana >= 0 && ana != olcum::TURBO) geldi |= degerOku(ana);
  if (turbo) geldi |= degerOku(olcum::TURBO);
  if (sec >= 0) {
    deneme[sec] = millis();
    geldi |= degerOku(sec);
  }
  return geldi;
}

// 0-100 sayfasinda yalnizca hiz okunur ki okuma olabildigince sik olsun.
static bool kronoOku() {
  uint8_t b;
  const uint32_t t0 = millis();
  if (!pidSor(0x0D) || !obd::baytlar(y, 0x0D, &b, 1)) return false;
  const uint32_t t1 = millis();
  olcumYaz(olcum::HIZ, b);
  float yeni = 0;
  {
    Kilit k;
    if (veri.krono.ekle(b, (t0 + t1) / 2.0f) && (veri.rekor <= 0 || veri.krono.sure100 < veri.rekor))
      yeni = veri.rekor = veri.krono.sure100;
  }
  if (yeni > 0) ayar.putFloat("rekor", yeni);
  return true;
}

// 0-100 sayfasinda uyarilar: olcum disinda her sey, kalkis beklerken yalnizca yavas
// degerler seyrek okunur. Kosu sirasinda hizdan baska bir sey okunmaz.
static void kronoIzle() {
  static uint32_t son = 0;
  static uint8_t sira = 0;
  static const uint8_t YAVAS[] = {olcum::SU, olcum::YAG, olcum::AKU};
  krono::Durum d;
  { Kilit k; d = veri.krono.durum; }
  if (d == krono::DURMALI || d == krono::BITTI) {
    turOku();
  } else if (d == krono::HAZIR && millis() - son > 3000) {
    son = millis();
    const int no = YAVAS[sira++ % 3];
    bool var;
    { Kilit k; var = veri.destek[no]; }
    if (var) degerOku(no);
  }
}

static void oku() {
  int hata = 0;
  while (bt.connected() && hata < 20) {  // uzun sure yanit yoksa yeniden tani
    if (istekVar()) {
      { Kilit k; if (istek.tur == TARA || istek.tur == BAGLAN) return; }
      const Istek i = istekAl();
      if (i.tur == ARIZA_OKU) arizaOku();
      if (i.tur == ARIZA_SIL) arizaSil();
    }
    bool geldi;
    { Kilit k; geldi = veri.destek[olcum::HIZ]; }
    if (kronoModu && geldi) {
      geldi = kronoOku();
      kronoIzle();
    } else {
      { Kilit k; veri.krono.birak(); }
      geldi = turOku();
    }
    if (geldi) hata = 0;
    else { hata++; delay(100); }
  }
}

static void obdGorevi(void *) {
  static const char *const KURULUM[] = {"ATE0", "ATL0", "ATS0", "ATH0", "ATAT2", "ATSP0"};
  bt.begin("Koccan-Ekran", true);
  bt.setPin(ADAPTOR_PIN);
  for (;;) {
    const Istek i = istekAl();
    if (i.tur == TARA) { tara(); continue; }
    if (i.tur == BAGLAN) { if (bt.connected()) bt.disconnect(); adaptorSec(i.no); }
    if (!bt.connected()) {
      if (!baglan()) { for (int k = 0; k < 20 && !istekVar(); k++) delay(100); continue; }
      sor("ATZ", y, sizeof y, 3000);
      for (const char *k : KURULUM) sor(k, y, sizeof y, 1000);
    }
    baglantiYaz(KONTAK_YOK);
    { Kilit k; veri.krono.birak(); veri.ariza = OKUNMADI; veri.kayitli.adet = veri.bekleyen.adet = 0; }
    bool hazir = false;
    while (bt.connected() && !istekVar() && !(hazir = aracTani())) delay(1500);
    if (!hazir) continue;
    baglantiYaz(HAZIR);
    arizaOku();
    oku();
  }
}

// Gama/kontrast uygulanmis satiri basar.
static void acilisSatir(int x, int sy, int w, const uint16_t *renkler) {
  static uint16_t satir[EN];
  for (int i = 0; i < w; i++) satir[i] = renkAyarla(renkler[i]);
  tft.pushImage(x, sy, w, 1, satir);
}

// Yalnizca degisen 64 piksellik parcalari ekrana yollar.
static const int PARCA = 64;
static uint32_t ozet[BOY][EN / PARCA];
static void satirBas(int x, int sy, int w, const uint16_t *renkler) {
  int bas = -1;
  for (int p = 0; p <= w / PARCA; p++) {
    bool degisti = false;
    if (p < w / PARCA) {
      uint32_t h = 2166136261u;
      for (int i = p * PARCA; i < (p + 1) * PARCA; i++) h = (h ^ renkler[i]) * 16777619u;
      degisti = ozet[sy][p] != h;
      ozet[sy][p] = h;
    }
    if (degisti && bas < 0) bas = p;
    if (!degisti && bas >= 0) {  // yan yana degisen parcalari tek seferde yolla
      acilisSatir(x + bas * PARCA, sy, (p - bas) * PARCA, renkler + bas * PARCA);
      bas = -1;
    }
  }
}

static const int ISIK_KANAL = 7;  // arka isik PWM kanali

static void ayarUygula() {
  tabloKur();
  tft.setRotation(ayarlar.cevir ? 3 : 1);  // yatay
  tft.invertDisplay(ayarlar.ters);
  ledcWrite(ISIK_KANAL, ayarlar.deger[0] * 255 / 100);
  memset(ozet, 0, sizeof ozet);  // tum ekrani yeniden ciz
}

static void ayarYukle() {
  Ayarlar a;
  if (ayar.getBytes("ekran", &a, sizeof a) != sizeof a) return;
  for (int i = 0; i < 3; i++)
    if (a.deger[i] < AYAR[i].az || a.deger[i] > AYAR[i].cok) return;
  ayarlar = a;
}

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  dokunmatik::basla();
  tft.init();
  tft.setSwapBytes(true);
  ledcSetup(ISIK_KANAL, 5000, 8);
  ledcAttachPin(TFT_BL, ISIK_KANAL);
  ayar.begin("koccan", false);
  ayarYukle();
  bool gecerli = ayar.getBytes("kutu4", okunacak, sizeof okunacak) == sizeof okunacak;
  for (uint8_t o : okunacak) gecerli = gecerli && o < olcum::SAYI;
  if (gecerli) memcpy(kutular, okunacak, sizeof kutular);
  else memcpy(okunacak, kutular, sizeof kutular);
  ayarUygula();
  tft.fillScreen(TFT_BLACK);
  kilitSem = xSemaphoreCreateMutex();
  const String ad = ayar.getString("ad", VARSAYILAN_ADAPTOR);
  strncpy(veri.adaptor, ad.length() ? ad.c_str() : "Adsız cihaz", sizeof veri.adaptor - 1);
  veri.rekor = ayar.getFloat("rekor", 0);
  xTaskCreatePinnedToCore(obdGorevi, "obd", 8192, nullptr, 1, nullptr, 0);

  // Bluetooth baglantisi arka planda kurulurken acilis oynar; ekrana dokununca atlanir.
  acilis::oynat(tft.width(), tft.height(), acilisSatir, [] { return digitalRead(dokunmatik::IRQ) == LOW; });
  for (int i = 0; i < 100 && digitalRead(dokunmatik::IRQ) == LOW; i++) delay(10);  // parmak kalksin
  tft.fillScreen(TFT_BLACK);
  Serial.println("Acilis bitti");
}

void loop() {
  static Veri v;
  static uint32_t z[olcum::SAYI];
  const uint32_t t = millis();
  {
    Kilit k;
    v = veri;
    memcpy(z, olcumZ, sizeof z);
    auto taze = [&](uint32_t z, uint32_t sure) { return v.baglanti == HAZIR && z && millis() - z < sure; };
    for (int i = 0; i < olcum::SAYI; i++) v.olcumVar[i] = taze(olcumZ[i], olcum::LISTE[i].hizli ? 4000 : 30000);
  }
  uyari::guncelle(v, z, t);
  // Ibreleri yumusat (buyuk kadran ve turbo cubugu), kare hizindan bagimsiz
  static uint32_t tOnce = 0;
  const float yum = 1 - expf(-(float)(t - tOnce) / 90.0f);
  tOnce = t;
  static int ibreNo[2] = {-1, -1};
  static float ibre[2];
  const int hedefNo[2] = {sayfa == HIZLANMA ? (int)olcum::HIZ : (int)kutular[0], olcum::TURBO};
  for (int i = 0; i < 2; i++) {
    const int no = hedefNo[i];
    const float yeni = v.olcum[no];
    ibre[i] = v.olcumVar[no] && ibreNo[i] == no ? ibre[i] + (yeni - ibre[i]) * yum : yeni;
    ibreNo[i] = v.olcumVar[no] ? no : -1;
  }
  v.olcum[hedefNo[0]] = ibre[0];
  v.olcum[olcum::TURBO] = ibre[1];

  int x = 0, dy = 0;
  const bool basili = uyari::dokunus(dokunmatik::basili(&x, &dy, ayarlar.cevir));
  {
    const Istek i = parmak(basili, x, dy, t, v);
    if (i.tur == AYAR_DEGISTI) {
      ayarUygula();
      ayar.putBytes("ekran", &ayarlar, sizeof ayarlar);
    } else if (i.tur == KUTU_DEGISTI) {
      ayar.putBytes("kutu4", kutular, sizeof kutular);
      Kilit k;
      memcpy(okunacak, kutular, sizeof kutular);
    } else if (i.tur == REKOR_SIL) {
      ayar.putFloat("rekor", 0);
      Kilit k;
      veri.rekor = 0;
    } else if (i.tur != YOK) {
      Kilit k;
      istek = i;
    }
  }
  static bool bootOnce = false;  // BOOT tusu: sonraki sayfa (dokunmatik calismazsa yedek)
  const bool boot = digitalRead(0) == LOW;
  if (boot && !bootOnce) {
    const int u = uyari::gosterilen();
    if (u >= 0) uyari::durum[u].sustu = true;
    else sayfaDegis((sayfa + 1) % SAYFA_SAYI);
  }
  bootOnce = boot;
  kronoModu = sayfa == HIZLANMA;

  uyariVar = uyari::susturulmusVar();
  const int u = uyari::gosterilen();
  if (u >= 0) uyari::ciz(u, v, t, satirBas);
  else ciz(v, t, satirBas);
  static uint32_t kareSayi = 0, sayacZ = 0;
  kareSayi++;
  if (t - sayacZ >= 5000) {
    Serial.printf("kare/sn: %.1f\n", kareSayi * 1000.0f / (t - sayacZ));
    kareSayi = 0;
    sayacZ = t;
  }
  delay(1);
}
