// Koccan ekran: ESP32-2432S028, acilis animasyonu + AFR ve turbo gostergesi
#include <Arduino.h>
#include <BluetoothSerial.h>
#include <TFT_eSPI.h>
#include "acilis_animasyon.h"
#include "gosterge.h"
#include "obd_cozum.h"

static const char *ADAPTOR = "OBDII";       // Bluetooth OBD2 adaptorunun adi
static const char *ADAPTOR_PIN = "1234";
static const float STOKIYO = 14.7f;         // benzin

TFT_eSPI tft;
BluetoothSerial bt;

enum Durum { BAGLANIYOR, ARAC_BEKLENIYOR, OKUNUYOR };
static volatile Durum durum = BAGLANIYOR;
static volatile uint8_t afrPid = 0;  // 0x24/0x34 olculen, 0x44 hedef, 0 yok
static volatile float sonLambda = 0, sonBar = 0;
static volatile uint32_t lambdaZamani = 0, barZamani = 0;

static void satirBas(int x, int y, int w, const uint16_t *renkler) {
  tft.pushImage(x, y, w, 1, (uint16_t *)renkler);
}

// Komutu yollar, '>' gelene kadar okur.
static bool sor(const char *komut, char *yanit, size_t boy, uint32_t sure) {
  while (bt.available()) bt.read();
  bt.print(komut);
  bt.print('\r');
  size_t n = 0;
  const uint32_t bas = millis();
  while (millis() - bas < sure && bt.connected()) {
    while (bt.available()) {
      const char c = (char)bt.read();
      if (c == '>') { yanit[n] = 0; return true; }
      if (c && n + 1 < boy) yanit[n++] = c;
    }
    delay(2);
  }
  yanit[n] = 0;
  return false;
}

// Aracin verdigi PID'leri bulur. Kontak kapaliysa false doner.
static bool aracTani(char *y, size_t boy, bool *mapVar, float *atmosfer) {
  uint8_t b[4];
  if (!sor("0100", y, boy, 12000) || !obd::baytlar(y, 0x00, b, 4)) return false;
  *mapVar = obd::destekli(y, 0x00, 0x0B);
  afrPid = 0;
  *atmosfer = 101.3f;
  if (sor("0120", y, boy, 3000)) {
    // Once genis bant sensor (olculen)
    if (obd::destekli(y, 0x20, 0x24)) afrPid = 0x24;
    else if (obd::destekli(y, 0x20, 0x34)) afrPid = 0x34;
    if (obd::destekli(y, 0x20, 0x33) && sor("0133", y, boy, 1500)) obd::kpa(y, 0x33, atmosfer);
  }
  // Sensor okunamiyorsa beynin hedef degeri
  if (!afrPid && sor("0140", y, boy, 3000) && obd::destekli(y, 0x40, 0x44)) afrPid = 0x44;
  return true;
}

static void obdGorevi(void *) {
  static char y[256];
  static const char *const KURULUM[] = {"ATE0", "ATL0", "ATS0", "ATH0", "ATSP0"};
  bt.begin("Koccan-Ekran", true);
  bt.setPin(ADAPTOR_PIN);
  for (;;) {
    durum = BAGLANIYOR;
    if (!bt.connect(String(ADAPTOR))) { delay(2000); continue; }
    sor("ATZ", y, sizeof y, 3000);
    for (const char *k : KURULUM) sor(k, y, sizeof y, 1000);
    durum = ARAC_BEKLENIYOR;
    bool mapVar = false, hazir = false;
    float atmosfer = 101.3f;
    while (bt.connected() && !(hazir = aracTani(y, sizeof y, &mapVar, &atmosfer))) delay(1500);
    if (!hazir) continue;
    Serial.printf("AFR PID: 0x%02X, MAP: %s, atmosfer: %.0f kPa\n", afrPid, mapVar ? "var" : "yok", atmosfer);
    durum = OKUNUYOR;
    char komut[5];
    snprintf(komut, sizeof komut, "01%02X", afrPid);
    int hata = 0;
    while (bt.connected() && hata < 20) {  // uzun sure yanit yoksa araci yeniden tani
      float v;
      bool geldi = false;
      if (afrPid && sor(komut, y, sizeof y, 1500) && obd::lambda(y, afrPid, &v)) {
        sonLambda = v;
        lambdaZamani = millis();
        geldi = true;
      }
      if (mapVar && sor("010B", y, sizeof y, 1500) && obd::kpa(y, 0x0B, &v)) {
        sonBar = (v - atmosfer) / 100.0f;
        barZamani = millis();
        geldi = true;
      }
      if (geldi) hata = 0;
      else { hata++; delay(200); }
    }
    bt.disconnect();
  }
}

static const char *altYazi() {
  if (durum == BAGLANIYOR) return "OBD ARANIYOR";
  if (durum == ARAC_BEKLENIYOR) return "KONTAK YOK";
  if (afrPid == 0) return "AFR YOK";
  return afrPid == 0x44 ? "HEDEF" : "\4L\1\6LEN";
}

static bool taze(uint32_t zaman) { return zaman && millis() - zaman < 2000; }

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  tft.init();
  tft.setRotation(1);  // yatay; ters duruyorsa 3 yap
  tft.setSwapBytes(true);
  tft.fillScreen(TFT_BLACK);
  acilis::oynat(tft.width(), tft.height(), satirBas);
  Serial.println("Acilis bitti");
  xTaskCreatePinnedToCore(obdGorevi, "obd", 8192, nullptr, 1, nullptr, 0);
}

void loop() {
  if (digitalRead(0) == LOW) {  // BOOT: animasyonu tekrar oynat
    tft.fillScreen(TFT_BLACK);
    acilis::oynat(tft.width(), tft.height(), satirBas);
  }
  static float afr = 0, bar = 0;  // yumusatilmis degerler
  const bool afrVar = taze(lambdaZamani), barVar = taze(barZamani);
  const float yeniAfr = sonLambda * STOKIYO, yeniBar = sonBar;
  static bool afrOnce = false, barOnce = false;
  afr = afrOnce ? afr + (yeniAfr - afr) * 0.5f : yeniAfr;
  bar = barOnce ? bar + (yeniBar - bar) * 0.5f : yeniBar;
  afrOnce = afrVar;
  barOnce = barVar;
  gosterge::ciz(afr, afrVar, bar, barVar, altYazi(), satirBas);
  delay(20);
}
