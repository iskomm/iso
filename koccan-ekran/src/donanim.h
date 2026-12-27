// Karttaki hoparlor cikisi ve isik sensoru, sonradan takilan ivme sensoru ve GPS
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "surus.h"

namespace donanim {

// --- Hoparlor: kart ustundeki SPEAK soketi (GPIO26) ---
static const int SES_PIN = 26, SES_KANAL = 4;
static int sesKalan = 0, sesFrek, sesMs;
static uint32_t sesZ = 0;

static void bip(int frek, int ms, int tekrar) { sesFrek = frek; sesMs = ms; sesKalan = tekrar * 2; sesZ = millis(); }

static void sesGuncelle() {  // cift: calmaya basla, tek: sus
  if (!sesKalan || (int32_t)(millis() - sesZ) < 0) return;
  ledcWriteTone(SES_KANAL, sesKalan % 2 ? 0 : sesFrek);
  sesKalan--;
  sesZ = millis() + sesMs;
}

// --- Isik sensoru (GPIO34): karanlikta deger buyur ---
static const int ISIK_PIN = 34;
static const float AYDINLIK = 200, KARANLIK = 1200;  // ortama gore seri porttaki "isik ham" ile ayarla
static float isikHam = 0;
static float karanlik() {  // 0 gunduz, 1 gece
  static uint32_t z = 0;
  if (millis() - z > 100) {
    z = millis();
    isikHam += (analogRead(ISIK_PIN) - isikHam) * 0.05f;
  }
  return constrain((isikHam - AYDINLIK) / (KARANLIK - AYDINLIK), 0.0f, 1.0f);
}

// --- MPU6050/6500/9250 (CN1 soketi: SDA 27, SCL 22; ters takilirsa da bulunur) ---
static bool mpuVar = false;
static bool mpuYaz(uint8_t reg, uint8_t d) {
  Wire.beginTransmission(0x68);
  Wire.write(reg);
  Wire.write(d);
  return Wire.endTransmission() == 0;
}

static bool mpuOku(float *a) {
  Wire.beginTransmission(0x68);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(0x68, 6) != 6) return false;
  for (int i = 0; i < 3; i++) {
    const int h = Wire.read();
    a[i] = (int16_t)(h << 8 | Wire.read()) / 8192.0f;
  }
  return true;
}

static void basla() {
  ledcSetup(SES_KANAL, 2000, 10);
  ledcAttachPin(SES_PIN, SES_KANAL);
  ledcWriteTone(SES_KANAL, 0);
  analogSetPinAttenuation(ISIK_PIN, ADC_0db);
  isikHam = analogRead(ISIK_PIN);
  for (int i = 0; i < 2 && !mpuVar; i++) {
    Wire.begin(i ? 22 : 27, i ? 27 : 22, 400000);
    Wire.setTimeOut(5);
    // Uyandir, 10 Hz suzgec (titresim), +-4 g
    mpuVar = mpuYaz(0x6B, 1) && mpuYaz(0x1A, 5) && mpuYaz(0x1C, 0x08) && mpuYaz(0x1D, 5);
    if (!mpuVar) Wire.end();
  }
  Serial.printf("ivme sensoru: %s\n", mpuVar ? "var" : "yok");
  Serial1.setRxBufferSize(1024);
  Serial1.begin(9600, SERIAL_8N1, 35, -1);  // GPS TX -> P3 soketi IO35
}

static void gpsOku(surus::Gps *g) {
  static uint32_t son = 0;
  static bool acik = true;
  if (!acik) return;
  while (Serial1.available()) if (g->ekle((char)Serial1.read())) son = millis();
  if (millis() - son > 5000) g->konum = false;
  if (!g->modul && millis() > 30000) { Serial1.end(); acik = false; }  // modul yok
}

}  // namespace donanim
