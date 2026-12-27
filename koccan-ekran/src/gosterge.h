// AFR ve turbo basinci gostergesi (320x240). Ekran kutuphanesinden bagimsiz, satir satir cizer.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "gosterge_font.h"

namespace gosterge {

typedef void (*Satir)(int x, int y, int w, const uint16_t *renkler);

static const float AFR_MIN = 10.0f, AFR_MAX = 20.0f;
static const float ZENGIN_SINIR = 12.5f, FAKIR_SINIR = 15.5f;  // renk bolgeleri
static const float BAR_MIN = -1.0f, BAR_MAX = 1.5f;         // turbo cubugu (bar)

struct Renk { float r, g, b; };
static inline Renk bolgeRengi(float afr) {
  if (afr < ZENGIN_SINIR) return {0.15f, 0.55f, 1.0f};  // zengin: mavi
  if (afr <= FAKIR_SINIR) return {0.15f, 0.85f, 0.35f}; // normal: yesil
  return {1.0f, 0.25f, 0.15f};                          // fakir: kirmizi
}
static inline float kis(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static inline uint16_t renk565(Renk c) {
  return ((uint16_t)(kis(c.r) * 31 + 0.5f) << 11) | ((uint16_t)(kis(c.g) * 63 + 0.5f) << 5) |
         (uint16_t)(kis(c.b) * 31 + 0.5f);
}

// Turkce harfler 1..6 kodlu: 1=C, 2=G, 3=I(noktali), 4=O, 5=S, 6=U
static inline int kucukSira(char c) {
  if (c >= 1 && c <= 6) return c - 1;
  if (c >= 32 && c <= 90) return c - 32 + 6;
  return 6;  // bilinmeyen: bosluk
}
static inline int rakamSira(char c) {
  return c == '.' ? 10 : (c == '-' ? 11 : (c == '+' ? 12 : c - '0'));
}

struct Font { const uint8_t *veri; const uint16_t *yer; const uint8_t *en; int h; int (*sira)(char); };
static const Font BUYUK = {BUYUK_VERI, BUYUK_YER, BUYUK_EN, BUYUK_H, rakamSira};  // 0-9 . -
static const Font ORTA = {ORTA_VERI, ORTA_YER, ORTA_EN, ORTA_H, rakamSira};       // 0-9 . - +
static const Font KUCUK = {KUCUK_VERI, KUCUK_YER, KUCUK_EN, KUCUK_H, kucukSira};

// Yazinin y satirina dusen kismini buf'a, yatayda ortaX'e ortalayarak ekler.
static void yazi(uint16_t *buf, int y, int ustY, const char *s, const Font &f, Renk renk, int ortaX) {
  if (y < ustY || y >= ustY + f.h) return;
  int top = 0;
  for (const char *p = s; *p; p++) top += f.en[f.sira(*p)];
  int x = ortaX - top / 2;
  for (const char *p = s; *p; p++) {
    const int k = f.sira(*p);
    const uint8_t *g = f.veri + f.yer[k] + (y - ustY) * f.en[k];
    for (int i = 0; i < f.en[k]; i++, x++)
      if (g[i] && x >= 0 && x < 320) {
        const float a = g[i] / 255.0f;
        buf[x] = renk565({renk.r * a, renk.g * a, renk.b * a});
      }
  }
}

// gecerli / barGecerli false ise deger yerine cizgi gosterir. altYazi: kaynak ya da durum.
static void ciz(float afr, bool gecerli, float bar, bool barGecerli, const char *altYazi,
                Satir satir) {
  static uint16_t buf[320];
  const float CX = 160, CY = 118, R1 = 114, R0 = 92, ACI = 2.0943951f;  // -120..+120 derece
  char deger[8] = "--.-";
  if (gecerli) snprintf(deger, sizeof deger, "%.1f", (double)(afr > 99.9f ? 99.9f : afr));
  char barYazi[8] = "-.--";
  if (barGecerli) {
    if (fabsf(bar) < 0.005f) bar = 0;
    snprintf(barYazi, sizeof barYazi, bar > 0 ? "+%.2f" : "%.2f", (double)bar);
  }
  // Turbo cubugu: sifir cizgisinden saga basinc, sola vakum
  const int BX0 = 72, BX1 = 214, BY0 = 208, BY1 = 228;
  const int sifirX = BX0 + (int)((BX1 - BX0) * (0 - BAR_MIN) / (BAR_MAX - BAR_MIN));
  const int barX = BX0 + (int)((BX1 - BX0) * kis((bar - BAR_MIN) / (BAR_MAX - BAR_MIN)));
  const float oran = gecerli ? kis((afr - AFR_MIN) / (AFR_MAX - AFR_MIN)) : -1;
  const Renk beyaz = {1, 1, 1}, soluk = {0.6f, 0.62f, 0.66f};
  const Renk vurgu = gecerli ? bolgeRengi(afr) : soluk;
  const char *durum = !gecerli ? "" : afr < ZENGIN_SINIR ? "ZENG\3N" : afr <= FAKIR_SINIR ? "NORMAL" : "FAK\3R";

  for (int y = 0; y < 240; y++) {
    memset(buf, 0, sizeof buf);
    const float dy = y + 0.5f - CY;
    for (int x = 0; x < 320; x++) {
      const float dx = x + 0.5f - CX, r2 = dx * dx + dy * dy;
      if (r2 > (R1 + 1) * (R1 + 1) || r2 < (R0 - 1) * (R0 - 1)) continue;
      const float r = sqrtf(r2), aci = atan2f(dx, -dy);
      if (fabsf(aci) > ACI) continue;
      const float a = kis(R1 - r + 0.5f) * kis(r - R0 + 0.5f);
      const float o = (aci + ACI) / (2 * ACI);
      Renk c = bolgeRengi(AFR_MIN + o * (AFR_MAX - AFR_MIN));
      float p = o <= oran ? 1.0f : 0.22f;
      if (oran >= 0 && fabsf(o - oran) * 2 * ACI * r < 2.5f) { c = beyaz; p = 1; }  // ibre
      p *= a;
      buf[x] = renk565({c.r * p, c.g * p, c.b * p});
    }
    if (y >= BY0 && y < BY1) {
      for (int x = BX0; x < BX1; x++) {
        const bool dolu = barGecerli && (bar >= 0 ? (x >= sifirX && x < barX) : (x >= barX && x < sifirX));
        Renk c = x >= sifirX ? Renk{1.0f, 0.55f, 0.1f} : Renk{0.35f, 0.5f, 0.75f};
        const float p = dolu ? 1.0f : 0.2f;
        buf[x] = renk565({c.r * p, c.g * p, c.b * p});
      }
    }
    if (y >= BY0 - 3 && y < BY1 + 3) buf[sifirX] = buf[sifirX - 1] = 0xFFFF;
    yazi(buf, y, 50, "AFR", KUCUK, soluk, 160);
    yazi(buf, y, 78, deger, BUYUK, beyaz, 160);
    yazi(buf, y, 136, durum, KUCUK, vurgu, 160);
    yazi(buf, y, 176, "10", KUCUK, soluk, 66);
    yazi(buf, y, 176, "20", KUCUK, soluk, 254);
    yazi(buf, y, 176, altYazi, KUCUK, soluk, 160);
    yazi(buf, y, 208, "TURBO", KUCUK, soluk, 35);
    yazi(buf, y, 206, barYazi, ORTA, beyaz, 266);
    satir(0, y, 320, buf);
  }
}

}  // namespace gosterge
