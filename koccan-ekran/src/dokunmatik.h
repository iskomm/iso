// ESP32-2432S028 dokunmatigi (XPT2046, ekrandan ayri pinlerde)
#pragma once
#include <Arduino.h>

namespace dokunmatik {
static const int CLK = 25, CS = 33, DIN = 32, DOUT = 39, IRQ = 36;
// Ham deger sinirlari; dokunulan yer kayiyorsa seri porttaki degerlere gore degistir.
static const int HX0 = 200, HX1 = 3700, HY0 = 240, HY1 = 3800;

static void basla() {
  pinMode(CLK, OUTPUT); pinMode(CS, OUTPUT); pinMode(DIN, OUTPUT);
  pinMode(DOUT, INPUT); pinMode(IRQ, INPUT);
  digitalWrite(CS, HIGH);
  digitalWrite(CLK, LOW);
}

static int oku(uint8_t komut) {
  int v = 0;
  for (int i = 7; i >= 0; i--) {
    digitalWrite(DIN, (komut >> i) & 1);
    digitalWrite(CLK, HIGH); delayMicroseconds(1);
    digitalWrite(CLK, LOW); delayMicroseconds(1);
  }
  for (int i = 0; i < 16; i++) {  // 1 mesgul biti + 12 veri + 3 bos
    digitalWrite(CLK, HIGH); delayMicroseconds(1);
    digitalWrite(CLK, LOW); delayMicroseconds(1);
    v = v << 1 | digitalRead(DOUT);
  }
  return (v >> 4) & 0xFFF;
}

// Bes olcumun ortancasi; olcumler birbirini tutmuyorsa -1 (parmak basarken/kalkarken)
static int kararli(uint8_t komut) {
  int d[5];
  oku(komut);  // kanal degisince ilk olcum atilir
  for (int i = 0; i < 5; i++) {
    const int v = oku(komut);
    int j = i;
    for (; j > 0 && d[j - 1] > v; j--) d[j] = d[j - 1];
    d[j] = v;
  }
  return d[3] - d[1] > 120 ? -1 : d[2];
}

static bool tekOku(int *hx, int *hy) {
  if (digitalRead(IRQ) == HIGH) return false;
  digitalWrite(CS, LOW);
  *hx = kararli(0x90);
  *hy = kararli(0xD0);
  digitalWrite(CS, HIGH);
  delayMicroseconds(5);
  return *hx >= 0 && *hy >= 0 && digitalRead(IRQ) == LOW;  // okurken parmak kalkmadi
}

// Dokunmatik ayri gorevde saniyede ~100 kez okunur: cizim surerken yapilan kisa
// dokunuslar da kacmaz. durum: 31. bit basili, 30. bit yeni dokunus, x << 8 | y
static volatile uint32_t durum = 0;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

static void gorev(void *) {
  int bos = 0, red = 0;
  bool basili = false;
  for (;;) {
    int hx = -1, hy = -1;
    if (tekOku(&hx, &hy)) {
      const int x = constrain((hx - HX0) * 320 / (HX1 - HX0), 0, 319);
      const int y = constrain((hy - HY0) * 240 / (HY1 - HY0), 0, 239);
      portENTER_CRITICAL(&mux);
      durum = (durum & 1u << 30) | (basili ? 0 : 1u << 30) | 1u << 31 | x << 8 | y;
      portEXIT_CRITICAL(&mux);
      if (!basili) Serial.printf("dokunma ham %d,%d ekran %d,%d\n", hx, hy, x, y);
      basili = true;
      bos = red = 0;
    } else {
      if (digitalRead(IRQ) == LOW && ++red == 50) Serial.printf("dokunma okunamiyor, ham %d,%d\n", hx, hy);
      if (basili && ++bos >= 3) {  // ~30 ms: anlik kopma birakma sayilmaz
        basili = false;
        portENTER_CRITICAL(&mux);
        durum = durum & ~(1u << 31);
        portEXIT_CRITICAL(&mux);
      }
    }
    delay(10);
  }
}

// Parmak ekrandayken (ya da son bakistan beri dokunup kalktiysa bir kez) true doner.
static bool basili(int *x, int *y, bool cevrik) {
  portENTER_CRITICAL(&mux);
  const uint32_t d = durum;
  durum = d & ~(1u << 30);
  portEXIT_CRITICAL(&mux);
  if (!(d >> 30)) return false;
  *x = d >> 8 & 0x1FF;
  *y = d & 0xFF;
  if (cevrik) { *x = 319 - *x; *y = 239 - *y; }
  return true;
}
}  // namespace dokunmatik
