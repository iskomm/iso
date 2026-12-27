// Koccan ekran: ESP32-2432S028 acilis animasyonu
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "acilis_animasyon.h"

TFT_eSPI tft;

static void satirBas(int x, int y, int w, const uint16_t *renkler) {
  tft.pushImage(x, y, w, 1, (uint16_t *)renkler);
}

void setup() {
  Serial.begin(115200);
  tft.init();
  tft.setRotation(1);  // yatay; ters duruyorsa 3 yap
  tft.setSwapBytes(true);
  tft.fillScreen(TFT_BLACK);

  acilis::oynat(tft.width(), tft.height(), satirBas);
  Serial.println("Acilis bitti");
  // Gosterge ekrani buradan sonra gelecek.
}

void loop() {
  // Simdilik: BOOT tusuna basinca animasyon tekrar oynar.
  static bool hazir = false;
  if (!hazir) { pinMode(0, INPUT_PULLUP); hazir = true; }
  if (digitalRead(0) == LOW) acilis::oynat(tft.width(), tft.height(), satirBas);
  delay(20);
}
