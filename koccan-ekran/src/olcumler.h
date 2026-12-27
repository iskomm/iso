// Gosterge kutularina secilebilen OBD degerleri
#pragma once
#include <stdint.h>

namespace olcum {

// deger = (A veya A*256+B) * carpan + ek
struct Tanim {
  const char *ad, *birim;
  uint8_t pid;       // 0: adaptorden okunan aku voltaji (ATRV), 0xFF: ayri hesaplanir
  uint8_t bayt;
  float carpan, ek;
  uint8_t ondalik;
  bool hizli;        // sik okunmali mi
  float alt, ust;    // disina cikinca kirmizi
  float az, cok;     // buyuk kadranin araligi
  float adim;        // kadrandaki sayilarin araligi
};

enum { DEVIR, SU, AKU, EMME, HIZ, YUK, GAZ, AVANS, YAG, KISA_TRIM, UZUN_TRIM, MAF, DIS, DEPO, RAMPA, AFR, TURBO, GUC, TUKETIM, SAYI };
static const float YOK_ALT = -1e9f, YOK_UST = 1e9f;

static const Tanim LISTE[SAYI] = {
    {"Devir", "d/d", 0x0C, 2, 0.25f, 0, 0, true, YOK_ALT, YOK_UST, 0, 7000, 1000},
    {"Su", "°C", 0x05, 1, 1, -40, 0, false, YOK_ALT, 108, 40, 130, 10},
    {"Akü", "V", 0x00, 0, 1, 0, 1, false, 11.8f, 15.2f, 10, 16, 1},
    {"Emme", "°C", 0x0F, 1, 1, -40, 0, false, YOK_ALT, 65, -20, 80, 10},
    {"Hız", "km/h", 0x0D, 1, 1, 0, 0, true, YOK_ALT, YOK_UST, 0, 280, 40},
    {"Yük", "%", 0x04, 1, 100 / 255.0f, 0, 0, true, YOK_ALT, YOK_UST, 0, 100, 10},
    {"Gaz", "%", 0x11, 1, 100 / 255.0f, 0, 0, true, YOK_ALT, YOK_UST, 0, 100, 10},
    {"Avans", "°", 0x0E, 1, 0.5f, -64, 1, true, YOK_ALT, YOK_UST, -20, 50, 10},
    {"Yağ", "°C", 0x5C, 1, 1, -40, 0, false, YOK_ALT, 130, 40, 150, 10},
    {"K. trim", "%", 0x06, 1, 100 / 128.0f, -100, 1, true, -20, 20, -25, 25, 5},
    {"U. trim", "%", 0x07, 1, 100 / 128.0f, -100, 1, false, -20, 20, -25, 25, 5},
    {"MAF", "g/s", 0x10, 2, 0.01f, 0, 1, true, YOK_ALT, YOK_UST, 0, 300, 50},
    {"Dış", "°C", 0x46, 1, 1, -40, 0, false, YOK_ALT, YOK_UST, -20, 50, 10},
    {"Depo", "%", 0x2F, 1, 100 / 255.0f, 0, 0, false, 8, YOK_UST, 0, 100, 10},
    {"Rampa", "bar", 0x23, 2, 0.1f, 0, 0, true, YOK_ALT, YOK_UST, 0, 250, 50},
    {"AFR", "", 0xFF, 0, 1, 0, 1, true, YOK_ALT, YOK_UST, 10, 20, 1},
    {"Turbo", "bar", 0xFF, 0, 1, 0, 2, true, YOK_ALT, YOK_UST, -1, 1.5f, 0.5f},
    {"Güç", "hp", 0xFF, 0, 1, 0, 0, true, YOK_ALT, YOK_UST, 0, 400, 50},  // hava debisinden tahmin
    {"Yakıt", "L/100", 0xFF, 0, 1, 0, 1, true, YOK_ALT, YOK_UST, 0, 30, 5},
};

static inline float coz(const Tanim &t, const uint8_t *b) {
  return (t.bayt == 2 ? b[0] * 256 + b[1] : b[0]) * t.carpan + t.ek;
}

}  // namespace olcum
