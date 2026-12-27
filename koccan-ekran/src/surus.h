// Yolculuk bilgisi, hizdan ivme, ivme sensoru ekseni ve GPS cumleleri (donanimdan bagimsiz)
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace surus {

struct Yolculuk {
  float km, yakitKm, litre, sure;  // yakitKm: tuketimi bilinen yol; sure: motor calisirken, sn
  float enHiz, enTurbo, enSu;
};

// Benzin: hava kutlesi (g/s) ve karisimdan litre/saat. Gaz kesmede (cok fakir) yakit yoktur.
static float litreSaat(float maf, float afr) {
  if (afr > 25) return 0;
  return maf * 3600 / ((afr > 9 ? afr : 14.7f) * 745);
}

// Tam sayi km/h okumalarindan ivme (g): son ~1.2 saniyenin egimi
struct HizIvme {
  float v[16];
  uint32_t t[16];
  int n;
  float ekle(float hiz, uint32_t ms) {
    if (n && ms - t[n - 1] > 1500) n = 0;
    if (n == 16) { memmove(v, v + 1, sizeof v - sizeof *v); memmove(t, t + 1, sizeof t - sizeof *t); n--; }
    v[n] = hiz;
    t[n++] = ms;
    int b = 0;
    while (n - b > 3 && ms - t[b] > 1200) b++;
    if (n - b < 3) return 0;
    float ot = 0, ov = 0, a = 0, c = 0;
    for (int i = b; i < n; i++) { ot += (t[i] - t[b]) / 1000.0f; ov += v[i]; }
    ot /= n - b;
    ov /= n - b;
    for (int i = b; i < n; i++) {
      const float d = (t[i] - t[b]) / 1000.0f - ot;
      a += d * (v[i] - ov);
      c += d * d;
    }
    return c > 0 ? a / c / 3.6f / 9.81f : 0;
  }
};

// Ivme sensoru: arac dururken yercekimi yonu ogrenilir, boylece montaj acisi onemsizdir.
// Cipli yuz suruciye bakar: ileri yon -Z.
struct IvmeEksen {
  float g[3];
  bool hazir;
  void dur(const float *a, float k) {
    for (int i = 0; i < 3; i++) g[i] = hazir ? g[i] + (a[i] - g[i]) * k : a[i];
    hazir = true;
  }
  bool coz(const float *a, float *ileri, float *sag) const {
    const float b = sqrtf(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);
    if (!hazir || b < 0.5f) return false;
    const float u[3] = {g[0] / b, g[1] / b, g[2] / b};
    float f[3] = {0, 0, -1};
    if (fabsf(u[2]) > 0.95f) { f[1] = 1; f[2] = 0; }  // yatik montaj: ileri = Y oku
    const float iz = f[0] * u[0] + f[1] * u[1] + f[2] * u[2];
    float fb = 0;
    for (int i = 0; i < 3; i++) { f[i] -= iz * u[i]; fb += f[i] * f[i]; }
    fb = sqrtf(fb);
    for (int i = 0; i < 3; i++) f[i] /= fb;
    const float r[3] = {f[1] * u[2] - f[2] * u[1], f[2] * u[0] - f[0] * u[2], f[0] * u[1] - f[1] * u[0]};
    *ileri = *sag = 0;
    for (int i = 0; i < 3; i++) { *ileri += (a[i] - g[i]) * f[i]; *sag += (a[i] - g[i]) * r[i]; }
    return true;
  }
};

struct Gps {
  bool modul, konum;  // modul: gecerli cumle geldi, konum: uydu kilidi var
  float hiz, yon, rakim;
  int uydu, saat, dakika;  // saat UTC, bilinmiyorsa -1
  char satir[100];
  int n;

  // Bir karakter ekler; gecerli bir cumle tamamlaninca true doner.
  bool ekle(char c) {
    if (c == '$') n = 0;
    if (c != '\r' && c != '\n') {
      if (n < (int)sizeof satir - 1) satir[n++] = c;
      return false;
    }
    satir[n] = 0;
    n = 0;
    return coz();
  }

  bool coz() {
    char *y = strchr(satir, '*');
    if (satir[0] != '$' || !y || strlen(y) < 3 || strlen(satir) < 10) return false;
    uint8_t top = 0;
    for (char *p = satir + 1; p < y; p++) top ^= (uint8_t)*p;
    if (strtol(y + 1, nullptr, 16) != top) return false;
    *y = 0;
    char *a[16] = {};
    int k = 0;
    for (char *p = satir; p && k < 16; k++) {
      a[k] = p;
      p = strchr(p, ',');
      if (p) *p++ = 0;
    }
    if (!modul) saat = -1;
    modul = true;
    if (!strcmp(satir + 3, "RMC") && k >= 9) {
      if (strlen(a[1]) >= 6) {
        saat = (a[1][0] - '0') * 10 + a[1][1] - '0';
        dakika = (a[1][2] - '0') * 10 + a[1][3] - '0';
      }
      konum = a[2][0] == 'A';
      hiz = konum ? atof(a[7]) * 1.852f : 0;
      if (konum && a[8][0]) yon = atof(a[8]);
    } else if (!strcmp(satir + 3, "GGA") && k >= 10) {
      uydu = atoi(a[7]);
      if (a[6][0] > '0') rakim = atof(a[9]);
    }
    return true;
  }
};

static const char *yonAdi(float d) {
  static const char *const AD[] = {"Kuzey", "Kuzeydoğu", "Doğu", "Güneydoğu", "Güney", "Güneybatı", "Batı", "Kuzeybatı"};
  return AD[(int)((d + 22.5f) / 45) & 7];
}

}  // namespace surus
