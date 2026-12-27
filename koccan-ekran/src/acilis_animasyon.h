// Koccan acilis animasyonu: halka cizilir, yildiz acilir, parlama gecer, yazi belirir.
// Ekran kutuphanesinden bagimsiz: goruntuyu satir satir verilen fonksiyona yollar.
#pragma once
#include <math.h>
#include <stdint.h>
#include "acilis_amg.h"
#include "acilis_yazi.h"

#define YILDIZ_SURE_MS 3200
#define ACILIS_SURE_MS 5400
#define ACILIS_MAX_W 480

// Bir satir RGB565 piksel basar.
typedef void (*AcilisSatir)(int x, int y, int w, const uint16_t *renkler);

namespace acilis {

static inline float sinirla(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static inline float yumusak(float v) { v = sinirla(v); return v * v * (3 - 2 * v); }
// a..b ms araligini 0..1'e cevirir
static inline float ara(uint32_t t, float a, float b) { return sinirla(((float)t - a) / (b - a)); }

static inline uint16_t gri565(float g) {  // hafif soguk gumus tonu
  g = sinirla(g);
  return ((uint16_t)(g * 30.0f + 0.5f) << 11) | ((uint16_t)(g * 62.0f + 0.5f) << 5) |
         (uint16_t)(g * 31.0f + 0.5f);
}

// t anindaki kareyi cizer (ekranin yalnizca logo ve yazi bolgesi).
static void yildizKare(int W, int H, uint32_t t, AcilisSatir satir) {
  static uint16_t buf[ACILIS_MAX_W];
  const bool yazili = W >= YAZI_W && H >= 160;
  const int kisa = W < H ? W : H;
  int cap = kisa * (yazili ? 62 : 90) / 100;
  if (cap > 200) cap = 200;  // buyuk ekranda kare hizi dusmesin
  const int bosluk = yazili ? H / 20 : 0;
  const int ustY = (H - cap - (yazili ? bosluk + YAZI_H : 0)) / 2;
  const int solX = (W - cap) / 2;

  const float R = cap * 0.5f - 1.0f;
  const float icR = R * 0.915f;
  const float ortaR = (R + icR) * 0.5f, yariKal = (R - icR) * 0.5f;
  const float dipR = R * 0.125f;  // kollar arasindaki girintinin yaricapi
  const float PI2 = 6.2831853f;

  const float sonme = 1.0f - yumusak(ara(t, 2850, 3150));
  const float halka = yumusak(ara(t, 0, 1000)) * PI2;
  const bool halkaBitti = t >= 1000;
  float kol = 1.0f - ara(t, 750, 1450);
  kol = 1.0f - kol * kol * kol;
  const float parlaX = (-1.8f + 3.6f * ara(t, 1500, 2300)) * R;

  // Kol kenari: uc (tip,0) ile girinti (nx,ny) arasindaki dogru
  const float olcek = kol;
  const float tip = icR * 1.01f * olcek;
  const float nx = dipR * 0.5f * olcek, ny = dipR * 0.8660254f * olcek;
  const float ex = nx - tip, ey = ny;
  const float boy = sqrtf(ex * ex + ey * ey) + 1e-6f;

  for (int j = 0; j < cap; j++) {
    const float y = j + 0.5f - cap * 0.5f;
    for (int i = 0; i < cap; i++) {
      const float x = i + 0.5f - cap * 0.5f;
      const float r2 = x * x + y * y;
      if (r2 > (R + 1) * (R + 1)) { buf[i] = 0; continue; }
      const float r = sqrtf(r2);
      float g = 0;

      float a = sinirla(yariKal - fabsf(r - ortaR) + 0.5f);
      if (a > 0) {
        float bas = 0;
        if (!halkaBitti) {
          float aci = atan2f(x, -y);  // tepeden saat yonunde
          if (aci < 0) aci += PI2;
          const float fark = halka - aci;
          if (fark < 0) a = 0;
          else bas = sinirla(1.0f - fark * 2.5f);  // cizen ucun isigi
        }
        const float egim = (r - ortaR) / yariKal;  // boru gibi yuvarlak golge
        const float isik = 0.62f + 0.30f * (-x - y) / (r * 1.4142f) * egim;
        g = a * (isik + 0.5f * bas);
      }

      if (kol > 0.01f && r < icR + 1) {
        // Uc koldan en yakin olanin eksenine katla (yukari, sag alt, sol alt)
        const float d0 = -y, d1 = 0.8660254f * x + 0.5f * y, d2 = -0.8660254f * x + 0.5f * y;
        float u, v;
        if (d0 >= d1 && d0 >= d2) { u = d0; v = x; }
        else if (d1 >= d2) { u = d1; v = -0.5f * x + 0.8660254f * y; }
        else { u = d2; v = -0.5f * x - 0.8660254f * y; }
        const float av = fabsf(v);
        const float d = (ex * av - ey * (u - tip)) / boy;  // iceride negatif
        const float s = sinirla(0.5f + d);
        if (s > 0) {
          const float k = sinirla(v + 0.5f);  // sirtin iki yuzu: acik ve koyu
          const float yuz = 0.95f * (1 - k) + 0.42f * k;
          g = g * (1 - s) + yuz * s;
        }
      }

      if (g > 0) {
        const float p = 1.0f - fabsf(x + y * 0.5f - parlaX) / (R * 0.28f);
        if (p > 0) g += g * p * 0.9f;
      }
      buf[i] = gri565(g * sonme);
    }
    satir(solX, ustY + j, cap, buf);
  }

  if (yazili && t >= 1700) {
    const float yz = yumusak(ara(t, 1800, 2500)) * sonme * 0.92f / 255.0f;
    const int yx = (W - YAZI_W) / 2, yy = ustY + cap + bosluk;
    for (int j = 0; j < YAZI_H; j++) {
      for (int i = 0; i < YAZI_W; i++) buf[i] = gri565(YAZI[j * YAZI_W + i] * yz);
      satir(yx, yy + j, YAZI_W, buf);
    }
  }
}

// AMG sahnesi: cizgiler soldan girer, yazi acilir, parlama gecer, kirmizi cizgi uzar.
static void amgKare(int W, int H, uint32_t t, AcilisSatir satir) {
  static uint16_t buf[ACILIS_MAX_W];
  static const uint8_t SERIT[5][2] = {{0, 4}, {9, 6}, {20, 8}, {33, 10}, {48, 12}};  // yer, genislik
  const int GW = 74 + AMG_W, GH = AMG_H + 14;
  if (W < GW + 4 || H < GH) return;
  const int solX = (W - GW) / 2, ustY = (H - GH) / 2;
  const float sonme = 1.0f - yumusak(ara(t, 1850, 2150));
  const float acik = yumusak(ara(t, 350, 950)) * (AMG_W + 14);
  const float parla = -40 + (GW + 80) * ara(t, 950, 1500);
  const float cizgi = yumusak(ara(t, 500, 1200)) * GW;
  for (int j = 0; j < GH; j++) {
    const float yat = (AMG_H - 1 - j) * 0.21f;  // italik egimi
    for (int i = 0; i < GW; i++) {
      float g = 0, kir = 0;
      if (j < AMG_H) {
        for (int k = 0; k < 5; k++) {
          const float gir = 1 - yumusak(ara(t, k * 60.0f, 350 + k * 60.0f));
          const float x = i + 0.5f - (SERIT[k][0] + yat - gir * 90);
          const float a = sinirla(x + 0.5f) * sinirla(SERIT[k][1] - x + 0.5f);
          if (k == 4) kir = fmaxf(kir, a); else g = fmaxf(g, a * 0.8f);
        }
        if (i >= 74) g = fmaxf(g, AMG[j * AMG_W + i - 74] / 255.0f * sinirla((acik - (i - 74) + yat) / 6) * (0.98f - 0.35f * j / AMG_H));
        const float p = 1 - fabsf(i - yat - parla) / 16;
        if (p > 0) { g += g * p * 0.7f; }
      } else if (j >= GH - 3 && i < cizgi) {
        kir = 1;
      }
      g *= sonme;
      kir *= sonme;
      const float kr = g > kir * 0.88f ? g : kir * 0.88f, kb = g > kir * 0.08f ? g : kir * 0.08f;
      const float kg = g > kir * 0.04f ? g : kir * 0.04f;
      buf[i] = (gri565(kr) & 0xF800) | (gri565(kg) & 0x07E0) | (gri565(kb) & 0x001F);
    }
    satir(solX, ustY + j, GW, buf);
  }
}

static void kare(int W, int H, uint32_t t, AcilisSatir satir) {
  static bool yildizBitti = false;
  if (t < YILDIZ_SURE_MS) { yildizBitti = false; yildizKare(W, H, t, satir); return; }
  if (!yildizBitti) { yildizBitti = true; yildizKare(W, H, YILDIZ_SURE_MS, satir); }  // ekrani karart
  amgKare(W, H, t - YILDIZ_SURE_MS, satir);
}

#ifdef ARDUINO
// setup() icinde, ekran siyaha boyandiktan sonra bir kez cagir. gec() true donerse atlar.
static void oynat(int W, int H, AcilisSatir satir, bool (*gec)()) {
  const uint32_t bas = millis();
  uint32_t t;
  while ((t = millis() - bas) < ACILIS_SURE_MS && !gec()) {
    kare(W, H, t, satir);
    delay(1);  // diger gorevlere (Bluetooth, watchdog) nefes
  }
  kare(W, H, ACILIS_SURE_MS, satir);
}
#endif

}  // namespace acilis
