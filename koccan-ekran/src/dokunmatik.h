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

// Yeni bir dokunusta bir kez true doner.
static bool basildi(int *x, int *y, bool cevrik) {
  static bool onceki = false;
  if (digitalRead(IRQ) == HIGH) { onceki = false; return false; }
  if (onceki) return false;
  digitalWrite(CS, LOW);
  oku(0x90);
  const int hx = ortanca(oku(0x90), oku(0x90), oku(0x90));
  oku(0xD0);
  const int hy = ortanca(oku(0xD0), oku(0xD0), oku(0xD0));
  digitalWrite(CS, HIGH);
  if (digitalRead(IRQ) == HIGH) return false;  // okurken parmak kalkti
  onceki = true;
  *x = constrain((hx - HX0) * 320 / (HX1 - HX0), 0, 319);
  *y = constrain((hy - HY0) * 240 / (HY1 - HY0), 0, 239);
  if (cevrik) { *x = 319 - *x; *y = 239 - *y; }
  Serial.printf("dokunma ham %d,%d ekran %d,%d\n", hx, hy, *x, *y);
  return true;
}
}  // namespace dokunmatik
