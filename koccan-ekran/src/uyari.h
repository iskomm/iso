// Anormal degerde tam ekran yanip sonen uyari. Hangi sayfa acik olursa olsun cikar.
#pragma once
#include "arayuz.h"

namespace uyari {
using namespace arayuz;

enum { KARISIM, SU_SICAK, YAG_SICAK, AKU_DUSUK, AKU_YUKSEK, UYARI_SAYI };  // once en acili
struct Tanim { const char *ad; uint8_t olcum; uint16_t bekle; };  // bekle: ms, bu kadar surerse uyar
static const Tanim LISTE[UYARI_SAYI] = {{"KARIŞIM FAKİR", olcum::AFR, 800},
                                        {"SU ÇOK SICAK", olcum::SU, 1000},
                                        {"YAĞ ÇOK SICAK", olcum::YAG, 1000},
                                        {"AKÜ DÜŞÜK", olcum::AKU, 5000},  // mars sirasindaki dusus sayilmaz
                                        {"AKÜ YÜKSEK", olcum::AKU, 3000}};
static const float FAKIR_AFR = 15.5f, FAKIR_BAR = 0.3f;
static const uint32_t EN_AZ = 3000, YARIM = 400;  // en az gorunme suresi; saniyede ~1 yanip sonme

struct Durum { bool suruyor, etkin, sustu; uint32_t bas, ilkOkuma, acildi; };
static Durum durum[UYARI_SAYI];

// etkin uyari, sinirin biraz icine donunce biter ki sinirda gidip gelmesin
static bool anormal(int i, const Veri &v, bool etkin) {
  const int o = LISTE[i].olcum;
  if (!v.olcumVar[o]) return false;
  const float d = v.olcum[o], p = etkin ? 1 : 0;
  switch (i) {
    case KARISIM:  // hedef deger (0x44) olcum degildir, onunla uyarilmaz
      return v.afrPid != 0x44 && v.olcumVar[olcum::TURBO] && v.olcum[olcum::TURBO] > FAKIR_BAR - 0.1f * p &&
             d > FAKIR_AFR - 0.5f * p;
    case AKU_DUSUK: return d < olcum::LISTE[o].alt + 0.2f * p;
    case AKU_YUKSEK: return d > olcum::LISTE[o].ust - 0.2f * p;
    default: return d > olcum::LISTE[o].ust - 3 * p;
  }
}

// z: degerlerin okunma zamanlari. Tek hatali okumayla uyarilmaz, ikinci okuma beklenir.
static void guncelle(const Veri &v, const uint32_t *z, uint32_t t) {
  for (int i = 0; i < UYARI_SAYI; i++) {
    Durum &d = durum[i];
    const uint32_t okuma = z[LISTE[i].olcum];
    if (anormal(i, v, d.etkin)) {
      if (!d.suruyor) { d.suruyor = true; d.bas = t; d.ilkOkuma = okuma; }
      if (!d.etkin && okuma != d.ilkOkuma && t - d.bas >= LISTE[i].bekle) {
        d.etkin = true;
        d.sustu = false;
        d.acildi = t;
      }
    } else {
      d.suruyor = false;
      if (d.etkin && (d.sustu || t - d.acildi >= EN_AZ)) d.etkin = false;
    }
  }
}

static int gosterilen() {
  for (int i = 0; i < UYARI_SAYI; i++) if (durum[i].etkin && !durum[i].sustu) return i;
  return -1;
}

static bool susturulmusVar() {
  for (const Durum &d : durum) if (d.etkin && d.sustu) return true;
  return false;
}

// Uyari varken ekrana yeni dokunus yalnizca onu susturur, alttaki sayfaya gecmez.
static bool dokunus(bool basili) {
  static bool onceki = false, yut = false;
  if (basili && !onceki) {
    const int i = gosterilen();
    yut = i >= 0;
    if (yut) durum[i].sustu = true;
  }
  onceki = basili;
  if (!basili) yut = false;
  return basili && !yut;
}

static void ciz(int i, const Veri &v, uint32_t t, SatirBas bas) {
  const bool yan = (t - durum[i].acildi) / YARIM % 2 == 0;
  const Renk zemin = yan ? Renk{0.90f, 0.02f, 0.03f} : Renk{0, 0, 0};
  const Renk yaziR = yan ? BEYAZ : KIRMIZI;
  const olcum::Tanim &o = olcum::LISTE[LISTE[i].olcum];
  char s[32];
  if (i == KARISIM)
    snprintf(s, sizeof s, "AFR %.1f   %+.2f bar", (double)v.olcum[olcum::AFR], (double)v.olcum[olcum::TURBO]);
  else
    snprintf(s, sizeof s, "%.*f %s", o.ondalik, (double)v.olcum[LISTE[i].olcum], o.birim);
  for (S.y = 0; S.y < BOY; S.y++) {
    kutu(0, 0, EN, BOY, 0, zemin);
    const int j = S.y - 28;  // unlem ucgeni
    if (j >= 0 && j < 64) {
      const float w = j * 0.58f;
      for (int x = (int)(160 - w); x < 160 + w; x++) nokta(x, yaziR, kis(w - fabsf(x + 0.5f - 160) + 0.5f));
    }
    kutu(157, 50, 6, 24, 3, zemin);
    kutu(157, 78, 6, 6, 3, zemin);
    yazi(160, 108, LISTE[i].ad, BASLIK, yaziR, ORTALA);
    yazi(160, 150, s, BASLIK, yaziR, ORTALA);
    yazi(160, 206, "Susturmak için dokun", KUCUK, yaziR, ORTALA);
    bas(0, S.y, EN, S.px);
  }
}

}  // namespace uyari
