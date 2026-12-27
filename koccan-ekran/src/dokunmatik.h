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

static int ortanca(int a, int b, int c) {
  return a > b ? (b > c ? b : (a > c ? c : a)) : (a > c ? a : (b > c ? c : b));
}

static bool tekOku(int *hx, int *hy) {
  if (digitalRead(IRQ) == HIGH) return false;
  digitalWrite(CS, LOW);
  oku(0xB1);
  const int z = oku(0xB1) + 4095 - oku(0xC1);  // basinc: hafif temasta konum guvenilmez
  oku(0x91);
  *hx = ortanca(oku(0x91), oku(0x91), oku(0x91));
  oku(0xD1);
  *hy = ortanca(oku(0xD1), oku(0xD1), oku(0xD1));
  oku(0xD0);  // cevirici kapali, IRQ acik
  digitalWrite(CS, HIGH);
  return z > 300;
}

// Parmak ekrandayken true ve konum doner.
static bool basili(int *x, int *y, bool cevrik) {
  static bool onceki = false;
  int hx, hy;
  bool var = tekOku(&hx, &hy);
  for (int i = 0; i < 2 && !var && onceki; i++) {  // anlik kopmayi birakma sayma
    delay(3);
    var = tekOku(&hx, &hy);
  }
  if (var) {
    *x = constrain((hx - HX0) * 320 / (HX1 - HX0), 0, 319);
    *y = constrain((hy - HY0) * 240 / (HY1 - HY0), 0, 239);
    if (cevrik) { *x = 319 - *x; *y = 239 - *y; }
    if (!onceki) Serial.printf("dokunma ham %d,%d ekran %d,%d\n", hx, hy, *x, *y);
  }
  onceki = var;
  return var;
}
}  // namespace dokunmatik
