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

// --- Ariza kodlari ---
static const int KOD_MAX = 24;
struct Kodlar { char kod[KOD_MAX][6]; int adet; };

static void kodEkle(Kodlar *k, uint8_t a, uint8_t b) {
  if ((!a && !b) || k->adet >= KOD_MAX) return;
  static const char H[] = "0123456789ABCDEF";
  char s[6] = {"PCBU"[a >> 6], H[(a >> 4) & 3], H[a & 15], H[b >> 4], H[b & 15], 0};
  for (int i = 0; i < k->adet; i++)
    if (!strcmp(k->kod[i], s)) return;
  memcpy(k->kod[k->adet++], s, 6);
}

// Mod 03 (kayitli) / 07 (bekleyen) yaniti; bas = 0x43 / 0x47. Kodlari listeye ekler.
// CAN'de kod sayisi bayti ve cok parcali yanit ("0:", "1:" satirlari) vardir.
// Yanit yoksa ya da parcalar eksik/karisiksa false: yanlis kod gostermektense hata ver.
static bool arizalar(const char *yanit, uint8_t bas, bool can, Kodlar *k) {
  uint8_t b[2 + 2 * 64];
  int n = 0, sira = -1;
  bool bulundu = false, hata = false;
  auto bitir = [&]() {
    if (n >= 1 && b[0] == bas) {
      if (can) {
        if (n < 2 || n < 2 + b[1] * 2) hata = true;
        else {
          for (int i = 0; i < b[1]; i++) kodEkle(k, b[2 + i * 2], b[3 + i * 2]);
          bulundu = true;
        }
      } else {
        for (int i = 1; i + 1 < n; i += 2) kodEkle(k, b[i], b[i + 1]);
        bulundu = true;
      }
    }
    n = 0;
    sira = -1;
  };
  const char *p = yanit;
  while (*p) {
    char s[64];
    int m = 0;
    for (; *p && *p != '\r' && *p != '\n' && *p != '>'; p++)
      if (*p != ' ' && m < 63) s[m++] = *p;
    s[m] = 0;
    if (*p) p++;
    const char *v = s;
    bool parca = m > 2 && s[1] == ':';
    if (parca) {
      const int no = onalti(s[0]);
      v = s + 2;
      if (no == 0 && sira < 0) { bitir(); sira = 0; }
      else if (sira >= 0 && no == ((sira + 1) & 15)) sira++;
      else return false;
    }
    const int u = (int)strlen(v);
    if (u < 2 || u % 2) continue;  // "00A" uzunluk satiri vb.
    bool temiz = true;
    for (int i = 0; i < u; i++) temiz = temiz && onalti(v[i]) >= 0;
    if (!temiz) { if (parca) return false; continue; }
    if (!parca) bitir();
    for (int i = 0; i < u && n < (int)sizeof b; i += 2) b[n++] = (uint8_t)(onalti(v[i]) << 4 | onalti(v[i + 1]));
  }
  bitir();
  return bulundu && !hata;
}

// ATDPN yaniti ("A6", "6", "A3"...): 6 ve ustu CAN
static bool canMi(const char *yanit) {
  while (*yanit == '\r' || *yanit == '\n' || *yanit == ' ') yanit++;
  if (*yanit == 'A' && onalti(yanit[1]) >= 0) yanit++;
  return onalti(*yanit) >= 6;
}

}  // namespace obd
