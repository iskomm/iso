// Satir satir cizim araclari. Ekran kutuphanesinden bagimsiz; her sekil yalnizca
// o anki satira (S.y) dusen kismini boyar, bu yuzden goruntu titremez.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "gosterge_font.h"

namespace cizim {

static const int EN = 320, BOY = 240;
struct Renk { float r, g, b; };
struct Satir { int y; uint16_t px[EN]; };
static Satir S;

static inline float kis(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static inline uint16_t r565(Renk c) {
  return ((uint16_t)(kis(c.r) * 31 + 0.5f) << 11) | ((uint16_t)(kis(c.g) * 63 + 0.5f) << 5) |
         (uint16_t)(kis(c.b) * 31 + 0.5f);
}
static inline Renk karis(Renk a, Renk b, float t) {
  return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}
static inline void nokta(int x, Renk c, float a) {
  if (x < 0 || x >= EN || a <= 0.01f) return;
  if (a < 0.99f) {
    const uint16_t p = S.px[x];
    c = karis({(p >> 11) / 31.0f, ((p >> 5) & 63) / 63.0f, (p & 31) / 31.0f}, c, a);
  }
  S.px[x] = r565(c);
}

// Yuvarlak koseli dolu kutu
static void kutu(int x, int y, int w, int h, float r, Renk c) {
  const int j = S.y - y;
  if (j < 0 || j >= h || w <= 0) return;
  float ic = 0;
  const float d = j + 0.5f < r ? r - (j + 0.5f) : (j + 0.5f > h - r ? j + 0.5f - (h - r) : 0);
  if (d > 0) ic = r - sqrtf(r * r - d * d);
  const int t = (int)ic;
  const float kenar = 1.0f - (ic - t);
  nokta(x + t, c, kenar);
  nokta(x + w - 1 - t, c, kenar);
  const uint16_t p = r565(c);
  for (int i = x + t + 1; i < x + w - 1 - t; i++)
    if (i >= 0 && i < EN) S.px[i] = p;
}

// Yana yatik dolu kutu (paralelkenar): ust kenar "yat" piksel sagda
static void egik(int x, int y, int w, int h, float yat, Renk c) {
  const int j = S.y - y;
  if (j < 0 || j >= h || w <= 0) return;
  const float sol = x + yat * (h - 1 - j) / h, sag = sol + w;
  const int a = (int)sol, b = (int)sag;
  nokta(a, c, 1.0f - (sol - a));
  nokta(b, c, sag - b);
  const uint16_t p = r565(c);
  for (int i = a + 1; i < b; i++)
    if (i >= 0 && i < EN) S.px[i] = p;
}

// Karbon fiber dokulu zemin
static void karbon() {
  static uint16_t doku[16][16];
  static bool hazir = false;
  if (!hazir) {
    for (int y = 0; y < 16; y++)
      for (int x = 0; x < 16; x++) {
        const bool dik = (((x >> 2) + (y >> 2)) & 3) < 2;  // 2/2 dimi dokuma
        const float u = ((dik ? x : y) & 3) / 3.0f;
        const float g = (dik ? 0.085f : 0.035f) + 0.03f * (1 - fabsf(2 * u - 1));
        doku[y][x] = r565({g, g, g * 1.05f});
      }
    hazir = true;
  }
  const uint16_t *d = doku[S.y & 15];
  for (int i = 0; i < EN; i++) S.px[i] = d[i & 15];
}

static void halka(float cx, float cy, float r, float kal, Renk c, float a) {
  const float dy = S.y + 0.5f - cy;
  if (a <= 0.01f || fabsf(dy) > r + kal) return;
  for (int x = (int)(cx - r - kal); x <= (int)(cx + r + kal); x++) {
    const float dx = x + 0.5f - cx;
    nokta(x, c, a * kis(kal * 0.5f + 0.5f - fabsf(sqrtf(dx * dx + dy * dy) - r)));
  }
}

static void cizgi(float x0, float y0, float x1, float y1, float kal, Renk c) {
  const float py = S.y + 0.5f, alt = fminf(y0, y1) - kal, ust = fmaxf(y0, y1) + kal;
  if (py < alt || py > ust) return;
  const float ex = x1 - x0, ey = y1 - y0, l2 = ex * ex + ey * ey;
  for (int x = (int)(fminf(x0, x1) - kal); x <= (int)(fmaxf(x0, x1) + kal); x++) {
    const float px = x + 0.5f, t = kis(((px - x0) * ex + (py - y0) * ey) / l2);
    const float dx = px - x0 - t * ex, dy = py - y0 - t * ey;
    nokta(x, c, kis(kal * 0.5f + 0.5f - sqrtf(dx * dx + dy * dy)));
  }
}

static void bluetooth(float cx, float cy, float b, Renk c) {  // simge, b = yari yukseklik
  const float k = b * 0.5f, kal = b * 0.2f < 1.4f ? 1.4f : b * 0.2f;
  cizgi(cx, cy - b, cx, cy + b, kal, c);
  cizgi(cx, cy - b, cx + k, cy - k, kal, c);
  cizgi(cx + k, cy - k, cx - k, cy + k, kal, c);
  cizgi(cx, cy + b, cx + k, cy + k, kal, c);
  cizgi(cx + k, cy + k, cx - k, cy - k, kal, c);
}

// --- Yazi ---
static int rakamSira(const char *&p) {
  const char c = *p++;
  return c == '.' ? 10 : (c == '-' ? 11 : (c == '+' ? 12 : c - '0'));
}
static int kodSira(const char *&p) {
  const char c = *p++;
  if (c >= '0' && c <= '9') return c - '0';
  return c == 'P' ? 16 : (c == 'U' ? 17 : c - 'A' + 10);
}
static int markaSira(const char *&p) {  // yalnizca "KOCCAN" sirayla
  static const char H[] = "KO?CAN";
  const char c = *p++;
  if ((uint8_t)c >= 0x80) { p++; return 2; }
  return (int)(strchr(H, c) - H);
}
static int metinSira(const char *&p) {  // UTF-8, Turkce harfler dahil
  static const uint8_t TR[13][2] = {{0xC3, 0x87}, {0xC4, 0x9E}, {0xC4, 0xB0}, {0xC3, 0x96}, {0xC5, 0x9E},
                                    {0xC3, 0x9C}, {0xC3, 0xA7}, {0xC4, 0x9F}, {0xC4, 0xB1}, {0xC3, 0xB6},
                                    {0xC5, 0x9F}, {0xC3, 0xBC}, {0xC2, 0xB0}};
  const uint8_t c = (uint8_t)*p++;
  if (c >= 32 && c <= 126) return c - 32 + 13;
  if (c < 0x80) return 13;
  const uint8_t d = (uint8_t)*p;
  while (((uint8_t)*p & 0xC0) == 0x80) p++;
  for (int i = 0; i < 13; i++)
    if (TR[i][0] == c && TR[i][1] == d) return i;
  return '?' - 32 + 13;
}

struct Font { const uint8_t *veri; const uint16_t *yer; const uint8_t *en; int h; int (*sira)(const char *&); };
static const Font BUYUK = {BUYUK_VERI, BUYUK_YER, BUYUK_EN, BUYUK_H, rakamSira};
static const Font OLCEK = {OLCEK_VERI, OLCEK_YER, OLCEK_EN, OLCEK_H, rakamSira};  // kadran sayilari
static const Font ORTA = {ORTA_VERI, ORTA_YER, ORTA_EN, ORTA_H, rakamSira};
static const Font KOD = {KOD_VERI, KOD_YER, KOD_EN, KOD_H, kodSira};
static const Font MARKA = {MARKA_VERI, MARKA_YER, MARKA_EN, MARKA_H, markaSira};
static const Font BASLIK = {BASLIK_VERI, BASLIK_YER, BASLIK_EN, BASLIK_H, metinSira};  // uyari yazisi
static const Font KUCUK = {KUCUK_VERI, KUCUK_YER, KUCUK_EN, KUCUK_H, metinSira};

static int genislik(const char *s, const Font &f) {
  int t = 0;
  while (*s) t += f.en[f.sira(s)];
  return t;
}
enum Hiza { SOL, ORTALA, SAG };
static void yazi(int x, int y, const char *s, const Font &f, Renk c, Hiza hiza = SOL, int enFazla = EN) {
  if (S.y < y || S.y >= y + f.h) return;
  if (hiza != SOL) x -= hiza == ORTALA ? genislik(s, f) / 2 : genislik(s, f);
  const int son = x + enFazla;
  while (*s) {
    const int k = f.sira(s), w = f.en[k];
    if (x + w > son) return;
    const uint8_t *g = f.veri + f.yer[k] + (S.y - y) * w;
    for (int i = 0; i < w; i++) nokta(x + i, c, g[i] / 255.0f);
    x += w;
  }
}

}  // namespace cizim
