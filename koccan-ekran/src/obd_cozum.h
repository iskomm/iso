// ELM327 yanit cozumu (donanimdan bagimsiz, bilgisayarda test edilebilir).
#pragma once
#include <stdint.h>
#include <string.h>

namespace obd {

static inline int onalti(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

// Yanitta "41 <pid>" ile baslayan satirlari arar, ilk n veri baytini okur.
// atla: kacinci eslesen satir (birden cok beyin yanit verebilir).
static bool baytlar(const char *yanit, uint8_t pid, uint8_t *cikis, int n, int atla = 0) {
  const char *p = yanit;
  while (*p) {
    uint8_t b[16];
    int adet = 0, yarim = -1;
    bool temiz = true;
    for (; *p && *p != '\r' && *p != '\n' && *p != '>'; p++) {
      if (*p == ' ') continue;
      const int v = onalti(*p);
      if (v < 0) { temiz = false; continue; }
      if (yarim < 0) yarim = v;
      else { if (adet < 16) b[adet++] = (uint8_t)(yarim << 4 | v); yarim = -1; }
    }
    if (*p) p++;
    if (temiz && yarim < 0 && adet >= 2 + n && b[0] == 0x41 && b[1] == pid && atla-- == 0) {
      memcpy(cikis, b + 2, n);
      return true;
    }
  }
  return false;
}

// 0x20, 0x40 gibi destek sorgularinin yaniti "pid" destekleniyor diyor mu?
static bool destekli(const char *yanit, uint8_t taban, uint8_t pid) {
  uint8_t b[4];
  const int k = pid - taban - 1;
  for (int i = 0; i < 4 && baytlar(yanit, taban, b, 4, i); i++)
    if (b[k / 8] & (0x80 >> (k % 8))) return true;
  return false;
}

// PID 0x24 / 0x34 (olculen) ve 0x44 (hedef): ilk iki bayt lambda * 32768
static bool lambda(const char *yanit, uint8_t pid, float *cikis) {
  uint8_t b[2];
  if (!baytlar(yanit, pid, b, 2)) return false;
  *cikis = (b[0] * 256 + b[1]) / 32768.0f;
  return *cikis > 0.3f;  // 0 = sensor henuz hazir degil
}

// PID 0x0B (manifold mutlak basinci) ve 0x33 (atmosfer): tek bayt, kPa
static bool kpa(const char *yanit, uint8_t pid, float *cikis) {
  uint8_t b;
  if (!baytlar(yanit, pid, &b, 1)) return false;
  *cikis = b;
  return true;
}

}  // namespace obd
