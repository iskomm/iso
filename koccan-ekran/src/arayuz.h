// Koccan arayuzu: Gosterge / 0-100 / Ariza / Bluetooth / Ayarlar.
// Sayfalar parmakla saga sola kaydirilir (320x240).
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include "acilis_amg.h"
#include "ariza_metin.h"
#include "cizim.h"
#include "kronometre.h"
#include "obd_cozum.h"
#include "olcumler.h"
#include "surus.h"

namespace arayuz {
using namespace cizim;

enum Baglanti { BAGLANIYOR, TARANIYOR, SECIM_BEKLIYOR, KONTAK_YOK, HAZIR };
enum ArizaDurum { OKUNMADI, OKUNUYOR, OKUNDU, OKUNAMADI, SILINIYOR, SILINEMEDI };
enum IstekTur { YOK, TARA, BAGLAN, ARIZA_OKU, ARIZA_SIL, AYAR_DEGISTI, KUTU_DEGISTI, REKOR_SIL, YOL_SIFIRLA };
struct Istek { IstekTur tur; int no; };

static const int CIHAZ_MAX = 12;
struct Cihaz { char ad[32]; uint8_t adres[6]; int8_t rssi; };

// OBD gorevinin doldurdugu, ekranin okudugu her sey
struct Veri {
  Baglanti baglanti;
  char adaptor[32];
  uint8_t afrPid;  // 0x24/0x34 olculen, 0x44 hedef, 0 yok
  bool olcumVar[olcum::SAYI], destek[olcum::SAYI];
  float olcum[olcum::SAYI];
  ArizaDurum ariza;
  obd::Kodlar kayitli, bekleyen;
  krono::Kronometre krono;
  float rekor;  // en iyi 0-100, sn; 0: yok
  surus::Yolculuk yol;
  float litreSaat;  // anlik yakit, <0: bilinmiyor
  float gHiz;       // hizdan hesaplanan ivme, g
  int cihazSayi;
  Cihaz cihaz[CIHAZ_MAX];
};

// Ekran ayarlari (yalnizca ekran dongusu kullanir)
struct Ayarlar { uint8_t deger[3]; bool cevir, ters; };  // parlaklik %, gama x100, kontrast %
struct AyarTanim { const char *ad; uint8_t az, cok, adim, ilk; };
static const AyarTanim AYAR[3] = {
    {"Parlaklık", 10, 100, 10, 100}, {"Gama", 50, 200, 10, 100}, {"Kontrast", 70, 130, 5, 100}};
static const Ayarlar ILK_AYAR = {{100, 100, 100}, false, false};
static Ayarlar ayarlar = ILK_AYAR;

// Arac ayarlari: vites isigi (x100 d/d), hiz uyarisi (0 kapali), gece parlakligi
struct AracAyar { uint8_t deger[3]; bool ses, otoIsik; };
static const AyarTanim ARAC_AYAR[3] = {
    {"Vites ışığı", 30, 70, 1, 60}, {"Hız uyarısı", 0, 200, 10, 0}, {"Gece parlaklığı", 5, 50, 5, 20}};
static const AracAyar ILK_ARAC = {{60, 0, 20}, true, false};
static AracAyar arac = ILK_ARAC;

// Yalnizca ekran dongusunun doldurdugu surus bilgileri
static surus::Gps gps;
static const int SAAT_FARKI = 3;  // Turkiye
static float gIleri = 0, gSag = 0, gEn[3] = {0, 0, 0};  // en yuksek: gaz, fren, viraj
static bool gModul = false;
static const char *serit = nullptr;  // ust cubukta vites/hiz seridi
static bool seritVites = false;

enum Sayfa { GOSTERGE, HIZLANMA, GMETRE, YOLCULUK, GPS, ARIZA, BLUETOOTH, AYARLAR, ARAC, SAYFA_SAYI };
static bool sayfaVar(int s) { return s != GPS || gps.modul; }
static int sayfa = GOSTERGE, listeBas = 0;
static bool silOnay = false, rekorOnay = false, yolOnay = false;
static bool uyariVar = false;  // susturulmus ama suren uyari: ust cubuk kirmizi kalir
static int kutuNo = -1;  // secimi acik olan gosterge kutusu
static uint8_t kutular[4] = {olcum::AFR, olcum::DEVIR, olcum::SU, olcum::AKU};  // ilki buyuk kadran

static const Renk ZEMIN = {0.05f, 0.05f, 0.055f}, KART = {0.055f, 0.055f, 0.065f}, KART2 = {0.17f, 0.17f, 0.19f};
static const Renk BEYAZ = {1, 1, 1}, SOLUK = {0.62f, 0.63f, 0.66f}, GUMUS = {0.42f, 0.43f, 0.46f};
static const Renk VURGU = {0.88f, 0.04f, 0.10f}, KIRMIZI = {0.95f, 0.15f, 0.12f};  // AMG kirmizisi
static const Renk MAVI = {0.10f, 0.50f, 1.0f}, YESIL = {0.15f, 0.85f, 0.45f}, TURUNCU = {1.0f, 0.60f, 0.10f};

static const int UST = 24, ALT = 228;      // ust cubuk ve alttaki sayfa noktalari
static const int LISTE_Y = 52, SATIR_H = 29, LISTE_N = 5;
static const int DUG_Y = 198, DUG_H = 28;  // sayfa dugmeleri

static void sayfaDegis(int s) { sayfa = s; listeBas = 0; silOnay = rekorOnay = yolOnay = false; kutuNo = -1; }

// Gumus cerceveli koyu panel
static void panel(int x, int y, int w, int h, float r = 6) {
  const float k = kis(1 - (S.y - y) / (float)h);  // cerceve yukaridan asagi soner
  kutu(x, y, w, h, r, karis(KART2, GUMUS, k));
  kutu(x + 1, y + 1, w - 2, h - 2, r - 1, KART);
}

static void dugme(int x, int w, const char *s, Renk c) {
  const Renk ust = karis(c, BEYAZ, 0.14f), alt = karis(c, {0, 0, 0}, 0.28f);
  egik(x, DUG_Y, w - 8, DUG_H, 7, karis(ust, alt, kis((S.y - DUG_Y) / (float)DUG_H)));
  yazi(x + w / 2, DUG_Y + (DUG_H - KUCUK.h) / 2, s, KUCUK, BEYAZ, ORTALA);
}

static Renk afrRengi(float afr) {
  if (afr < 12.5f) return karis(MAVI, {0.1f, 0.8f, 0.9f}, kis((afr - 10) / 2.5f));
  if (afr < 14.7f) return karis({0.1f, 0.8f, 0.9f}, YESIL, (afr - 12.5f) / 2.2f);
  if (afr < 16.5f) return karis(YESIL, TURUNCU, (afr - 14.7f) / 1.8f);
  return karis(TURUNCU, KIRMIZI, kis((afr - 16.5f) / 2));
}

static const int KUTU_X = 211, KUTU_Y = 28, KUTU_H = 67;  // sagdaki uc kutu

static void bilgiKarti(int y, const char *ad, const char *deger, const char *birim, Renk c) {
  panel(KUTU_X, y, 104, KUTU_H - 5);
  egik(KUTU_X + 5, y + 25, 30, 2, 1, VURGU);
  yazi(KUTU_X + 9, y + 6, ad, KUCUK, SOLUK);
  yazi(KUTU_X + 95, y + 6, birim, KUCUK, SOLUK, SAG);
  yazi(KUTU_X + 51, y + 33, deger, ORTA, c, ORTALA);
}

// --- Buyuk kadran (AMG gosterge saati duzeni) ---
static const float CX = 106, CY = 127, ACI = 2.2689280f;  // -130..+130 derece
static const float RD = 92, RI = 79;                      // cizgi bandinin dis/ic yaricapi
struct HalkaNokta { uint8_t x, bant, serit, r; uint16_t oran; };  // bant/serit: saydamlik, r: RI-1'den uzaklik x16
static const int HALKA_MAX = 3200, HALKA_Y0 = 33, HALKA_N = 158;
static HalkaNokta halkaNokta[HALKA_MAX];
static uint16_t halkaSatir[HALKA_N + 1];

// Bandin sol yarisi bir kez hesaplanir (sag yarisi aynasi): karekok/atan2 tekrarlanmaz.
static void halkaKur() {
  int n = 0;
  for (int j = 0; j < HALKA_N; j++) {
    halkaSatir[j] = n;
    const float dy = HALKA_Y0 + j + 0.5f - CY;
    for (int x = (int)(CX - RD - 1); x < (int)CX; x++) {
      const float dx = x + 0.5f - CX, r = sqrtf(dx * dx + dy * dy);
      if (r > RD + 1 || r < RI - 1) continue;
      const float aci = atan2f(dx, -dy);
      if (aci < -ACI - 0.05f || n >= HALKA_MAX) continue;
      HalkaNokta &p = halkaNokta[n++];
      p.x = x;
      p.oran = (uint16_t)(kis((aci + ACI) / (2 * ACI)) * 65535);
      p.r = (uint8_t)((r - RI + 1) * 16);
      p.bant = (uint8_t)(255 * kis(RD - r + 0.5f) * kis(r - RI + 0.5f));
      p.serit = (uint8_t)(255 * kis(RI + 2 - r + 0.5f));  // ic kenardaki renkli serit
    }
  }
  halkaSatir[HALKA_N] = n;
}

// AFR'de karisim bolgeleri, sinirli degerlerde kirmizi, soguk motorda mavi
static bool bolgeRengi(int no, float d, Renk *c) {
  const olcum::Tanim &t = olcum::LISTE[no];
  if (no == olcum::AFR) *c = afrRengi(d);
  else if (d < t.alt || d > t.ust) *c = KIRMIZI;
  else if ((no == olcum::SU || no == olcum::YAG) && d < 60) *c = MAVI;
  else return false;
  return true;
}

// Gumus cerceve ve siyah zemin
static void cerceveCiz() {
  const float g = kis((S.y - 28) / 198.0f);
  kutu(106 - 99, 127 - 99, 198, 198, 99, karis({0.85f, 0.86f, 0.88f}, {0.22f, 0.22f, 0.24f}, g));
  kutu(106 - 97, 127 - 97, 194, 194, 97, {0.10f, 0.10f, 0.11f});
  kutu(106 - 94, 127 - 94, 188, 188, 94, {0.012f, 0.012f, 0.015f});
}

static void kadranCiz(int no, float oran) {  // oran 0-1, veri yoksa -1
  const olcum::Tanim &t = olcum::LISTE[no];
  static int kurulu = -1;
  static Renk serit[64];
  static bool seritVar[64];
  static struct { char s[6]; int16_t x, y; } sayi[16];
  static int sayiN = 0;
  const float aralik = t.cok - t.az, bolme = aralik / t.adim;  // buyuk bolme sayisi
  if (kurulu != no) {
    if (kurulu < 0) halkaKur();
    kurulu = no;
    for (int i = 0; i < 64; i++) seritVar[i] = bolgeRengi(no, t.az + (i + 0.5f) / 64 * aralik, &serit[i]);
    sayiN = 0;
    for (int i = 0; i <= (int)(bolme + 0.01f) && sayiN < 16; i++) {
      const float d = t.az + i * t.adim, a = -ACI + 2 * ACI * i / bolme;
      auto &e = sayi[sayiN++];
      snprintf(e.s, sizeof e.s, "%.*f", t.adim < 1 ? 1 : 0, (double)(no == olcum::DEVIR ? d / 1000 : d));
      const float yar = 76 - genislik(e.s, OLCEK) * 0.5f * fabsf(sinf(a)) - OLCEK.h * 0.5f * fabsf(cosf(a));
      e.x = (int16_t)lroundf(CX + yar * sinf(a));
      e.y = (int16_t)lroundf(CY - yar * cosf(a) - OLCEK.h * 0.5f);
    }
  }
  cerceveCiz();

  const int j = S.y - HALKA_Y0;
  if (j >= 0 && j < HALKA_N)
    for (int k = halkaSatir[j]; k < halkaSatir[j + 1]; k++) {
      const HalkaNokta &p = halkaNokta[k];
      const float r = p.r / 16.0f + RI - 1, yay = 2 * ACI * r / bolme;  // iki sayi arasi, piksel
      for (int yan = 0; yan < 2; yan++) {
        const float o = yan ? 1 - p.oran / 65535.0f : p.oran / 65535.0f;
        const int x = yan ? 2 * (int)CX - 1 - p.x : p.x;
        Renk c = {0.17f, 0.17f, 0.18f};
        const int si = o >= 1 ? 63 : (int)(o * 64);
        if (seritVar[si]) c = karis(c, serit[si], p.serit / 255.0f);
        // Sayilarda cift cizgi, aralarda tek kisa cizgi
        const float b = o * bolme, bu = fabsf(b - floorf(b + 0.5f)) * yay;
        const float ara = fabsf(b - floorf(b) - 0.5f) * yay;
        float a = kis(1.2f - fabsf(bu - 1.6f)) * kis(r - RI - 2.5f);
        a = fmaxf(a, kis(1.1f - ara) * kis(r - RI - 5) * kis(RD - 2 - r));
        nokta(x, karis(c, BEYAZ, a), p.bant / 255.0f);
      }
    }
  for (int i = 0; i < sayiN; i++) yazi(sayi[i].x, sayi[i].y, sayi[i].s, OLCEK, BEYAZ, ORTALA);
  if (S.y >= 192 && S.y < 192 + AMGK_H)  // alttaki AMG logosu
    for (int i = 0; i < AMGK_W; i++) nokta(106 - AMGK_W / 2 + i, {0.9f, 0.9f, 0.92f}, AMGK[(S.y - 192) * AMGK_W + i] / 255.0f);
  if (oran >= 0) {  // kisa kirmizi ibre
    const float a = -ACI + 2 * ACI * oran, si = sinf(a), co = -cosf(a);
    cizgi(CX + 71 * si, CY + 71 * co, CX + 94 * si, CY + 94 * co, 5, {0.45f, 0, 0.02f});
    cizgi(CX + 72 * si, CY + 72 * co, CX + 94 * si, CY + 94 * co, 3, {1.0f, 0.12f, 0.08f});
  }
}

static void degerYaz(char *s, size_t boy, const Veri &v, int no) {
  float d = v.olcum[no];
  const int n = olcum::LISTE[no].ondalik;
  if (!v.olcumVar[no]) { strcpy(s, "--"); return; }
  if (fabsf(d) < (n == 2 ? 0.005f : n ? 0.05f : 0.5f)) d = 0;  // "-0.0" yazmasin
  snprintf(s, boy, no == olcum::TURBO && d > 0 ? "+%.*f" : "%.*f", n, (double)d);
}

static void gostergeCiz(const Veri &v) {
  const int no = kutular[0];
  const olcum::Tanim &o = olcum::LISTE[no];
  const bool var = v.olcumVar[no];
  const float d = v.olcum[no];
  kadranCiz(no, var ? kis((d - o.az) / (o.cok - o.az)) : -1);

  char s[24];
  const char *ad = o.ad, *birim = o.birim;
  Renk br = SOLUK;
  if (no == olcum::AFR) {
    if (v.afrPid == 0x44) ad = "AFR hedef";
    birim = !var ? "" : d < 12.5f ? "ZENGİN" : d <= 15.5f ? "NORMAL" : "FAKİR";
    br = afrRengi(d);
  }
  if (v.baglanti == HAZIR && !v.destek[no]) { birim = "Araçta yok"; br = SOLUK; }
  yazi(106, 74, ad, KUCUK, SOLUK, ORTALA);
  degerYaz(s, sizeof s, v, no);
  yazi(104, 97, s, BUYUK, var && (d < o.alt || d > o.ust) ? KIRMIZI : BEYAZ, ORTALA);
  yazi(106, 128, birim, KUCUK, br, ORTALA);
  kutu(62, 148, 88, 1, 0, SOLUK);
  // Alt satir: turbo; kadranda zaten turbo varsa devir
  const int alt = no == olcum::TURBO ? (int)olcum::DEVIR : (int)olcum::TURBO;
  degerYaz(s, sizeof s, v, alt);
  strcat(s, alt == olcum::TURBO ? " bar" : " d/d");
  yazi(106, 152, s, KUCUK, v.olcumVar[alt] ? BEYAZ : SOLUK, ORTALA);

  for (int i = 0; i < 3; i++) {
    const int k = kutular[i + 1];
    const olcum::Tanim &o = olcum::LISTE[k];
    const float d = v.olcum[k];
    degerYaz(s, sizeof s, v, k);
    const bool uyari = v.olcumVar[k] && (d < o.alt || d > o.ust);
    const bool soguk = v.olcumVar[k] && (k == olcum::SU || k == olcum::YAG) && d < 60;
    bilgiKarti(KUTU_Y + i * KUTU_H, o.ad, s, o.birim, uyari ? KIRMIZI : soguk ? MAVI : BEYAZ);
  }
}

// Buyuk kadranda ya da kutuda ne gorunecegini secme ekrani: 3 sutun, 7 satir
static const int SEC_Y = 50, SEC_H = 25, SEC_W = 103;
static void secimCiz(const Veri &v) {
  char s[48] = "Büyük göstergede ne görünsün?";
  if (kutuNo) snprintf(s, sizeof s, "%d. kutuda ne görünsün?", kutuNo);
  yazi(10, 30, s, KUCUK, BEYAZ);
  for (int i = 0; i < olcum::SAYI; i++) {
    const int x = 6 + i % 3 * SEC_W, y = SEC_Y + i / 3 * SEC_H;
    const olcum::Tanim &o = olcum::LISTE[i];
    const bool yok = v.baglanti == HAZIR && !v.destek[i], sec = kutular[kutuNo] == i;
    panel(x, y, SEC_W - 4, SEC_H - 2, 5);
    if (sec) kutu(x + 1, y + 1, SEC_W - 6, SEC_H - 4, 4, VURGU);
    yazi(x + 8, y + 3, o.ad, KUCUK, yok && !sec ? GUMUS : BEYAZ);
    yazi(x + SEC_W - 11, y + 3, yok ? "yok" : o.birim, KUCUK, sec ? BEYAZ : yok ? GUMUS : SOLUK, SAG);
  }
}

// 0-100 sayfasi: ayni kadran, ortada kronometre
static void hizlanmaCiz(const Veri &v, uint32_t t) {
  const krono::Kronometre &k = v.krono;
  const bool hizVar = v.olcumVar[olcum::HIZ], bagli = v.baglanti == HAZIR;
  const float hiz = v.olcum[olcum::HIZ];
  kadranCiz(olcum::HIZ, hizVar ? kis(hiz / olcum::LISTE[olcum::HIZ].cok) : -1);
  const char *durum = "HAZIR";
  Renk c = YESIL;
  float sure = 0;
  if (!bagli) { durum = "Bağlı değil"; c = SOLUK; }
  else if (!v.destek[olcum::HIZ]) { durum = "Araçta yok"; c = SOLUK; }
  else if (k.durum == krono::DURMALI) { durum = "Aracı durdur"; c = TURUNCU; }
  else if (k.durum == krono::KOSU) {
    durum = "0-100";
    c = KIRMIZI;
    sure = fmaxf(0, (t - k.baslangic) / 1000.0f);
  } else if (k.durum == krono::BITTI) {
    durum = v.rekor > 0 && k.sure100 <= v.rekor ? "REKOR" : "BİTTİ";
    sure = k.sure100;
  }
  char s[16];
  yazi(106, 74, durum, KUCUK, c, ORTALA);
  snprintf(s, sizeof s, "%.2f", (double)fminf(sure, 99.99f));
  yazi(104, 97, s, BUYUK, BEYAZ, ORTALA);
  yazi(106, 128, "sn", KUCUK, SOLUK, ORTALA);
  kutu(62, 148, 88, 1, 0, SOLUK);
  if (hizVar) snprintf(s, sizeof s, "%.0f km/h", (double)hiz);
  else strcpy(s, "-- km/h");
  yazi(106, 152, s, KUCUK, BEYAZ, ORTALA);

  static const char *const AD[] = {"0-50", "0-100", "Rekor"};
  const float d[] = {k.sure50, k.sure100, v.rekor};
  for (int i = 0; i < 3; i++) {
    if (d[i] > 0) snprintf(s, sizeof s, "%.2f", (double)d[i]);
    else strcpy(s, "--");
    if (i == 2 && rekorOnay) s[0] = 0;
    bilgiKarti(KUTU_Y + i * KUTU_H, AD[i], s, "sn", i == 2 ? YESIL : BEYAZ);
  }
  if (rekorOnay) yazi(KUTU_X + 52, 196, "Silinsin mi?", KUCUK, KIRMIZI, ORTALA);
}

// G metre: nokta aracin ivme yonunu gosterir (yukari gaz, asagi fren)
static void gCiz(const Veri &v) {
  cerceveCiz();
  const float OLCEK_G = 78;  // 1 g, piksel
  halka(CX, CY, OLCEK_G, 1, GUMUS, 1);
  halka(CX, CY, OLCEK_G / 2, 1, GUMUS, 0.7f);
  kutu(106 - 84, 127, 168, 1, 0, KART2);
  if (S.y > 43 && S.y < 211) nokta(106, KART2, 1);
  yazi(106 + 6, 91, "0.5", OLCEK, SOLUK);
  yazi(106 + 6, 52, "1.0", OLCEK, SOLUK);
  const bool var = gModul || v.olcumVar[olcum::HIZ];
  if (var) {
    float x = gSag * OLCEK_G, y = -gIleri * OLCEK_G;
    const float b = sqrtf(x * x + y * y);
    if (b > 84) { x *= 84 / b; y *= 84 / b; }
    cizgi(CX, CY, CX + x, CY + y, 3, {0.45f, 0, 0.02f});
    halka(CX + x, CY + y, 4.5f, 9, KIRMIZI, 1);
    halka(CX + x, CY + y, 9, 1.5f, BEYAZ, 1);
  } else {
    yazi(106, 150, "Bağlı değil", KUCUK, SOLUK, ORTALA);
  }
  if (!gModul) yazi(106, 180, "Viraj sensörü yok", KUCUK, SOLUK, ORTALA, 160);
  static const char *const AD[] = {"Gaz", "Fren", "Viraj"};
  char s[8];
  for (int i = 0; i < 3; i++) {
    if (i == 2 && !gModul) strcpy(s, "--");
    else snprintf(s, sizeof s, "%.2f", (double)gEn[i]);
    bilgiKarti(KUTU_Y + i * KUTU_H, AD[i], s, "g", BEYAZ);
  }
}

static void yolculukCiz(const Veri &v) {
  const surus::Yolculuk &y = v.yol;
  const bool yakit = v.destek[olcum::TUKETIM] || y.yakitKm > 0, duruyor = !(v.olcum[olcum::HIZ] >= 5);
  const int dk = (int)(y.sure / 60);
  char d[6][12] = {"--", "--", "--", "--", "--", "--"};
  snprintf(d[0], 12, y.km < 100 ? "%.1f" : "%.0f", (double)y.km);
  snprintf(d[1], 12, dk < 100 ? "%d" : "%d.%d", dk < 100 ? dk : dk / 60, dk % 60 / 6);
  if (y.sure > 60) snprintf(d[2], 12, "%.0f", (double)(y.km / y.sure * 3600));
  if (yakit && y.yakitKm > 0.5f) snprintf(d[3], 12, "%.1f", (double)fminf(y.litre / y.yakitKm * 100, 99.9f));
  if (v.baglanti == HAZIR && v.litreSaat >= 0) {
    if (duruyor) snprintf(d[4], 12, "%.1f", (double)v.litreSaat);
    else if (v.olcumVar[olcum::TUKETIM]) snprintf(d[4], 12, "%.1f", (double)v.olcum[olcum::TUKETIM]);
  }
  if (yakit) snprintf(d[5], 12, "%.1f", (double)y.litre);
  const char *const AD[] = {"Yol", "Süre", "Ort.", "Ort.", "Anlık", "Yakıt"};
  const char *const BIRIM[] = {"km", dk < 100 ? "dk" : "sa", "km/h", "L/100", duruyor ? "L/sa" : "L/100", "L"};
  for (int i = 0; i < 6; i++) {
    const int x = 6 + i % 3 * 103, yy = 28 + i / 3 * 66;
    panel(x, yy, 101, 62);
    egik(x + 5, yy + 25, 30, 2, 1, VURGU);
    yazi(x + 8, yy + 6, AD[i], KUCUK, SOLUK);
    yazi(x + 94, yy + 6, BIRIM[i], KUCUK, SOLUK, SAG);
    yazi(x + 49, yy + 33, d[i], ORTA, BEYAZ, ORTALA);
  }
  char s[64];
  snprintf(s, sizeof s, "En yüksek: %.0f km/h   %.2f bar   %.0f °C", (double)y.enHiz, (double)y.enTurbo, (double)y.enSu);
  yazi(160, 170, s, KUCUK, BEYAZ, ORTALA);
  dugme(6, 308, yolOnay ? "Emin misin? Bir daha dokun" : "Sıfırla", yolOnay ? KIRMIZI : KART2);
}

static void gpsCiz() {
  kadranCiz(olcum::HIZ, gps.konum ? kis(gps.hiz / olcum::LISTE[olcum::HIZ].cok) : -1);
  char s[16] = "--";
  yazi(106, 74, "GPS hız", KUCUK, SOLUK, ORTALA);
  if (gps.konum) snprintf(s, sizeof s, "%.0f", (double)gps.hiz);
  yazi(104, 97, s, BUYUK, BEYAZ, ORTALA);
  yazi(106, 128, gps.konum ? "km/h" : "Uydu aranıyor", KUCUK, gps.konum ? SOLUK : TURUNCU, ORTALA);
  kutu(62, 148, 88, 1, 0, SOLUK);
  if (gps.konum) yazi(106, 152, gps.hiz > 5 ? surus::yonAdi(gps.yon) : "Duruyor", KUCUK, BEYAZ, ORTALA);
  if (gps.saat >= 0) {
    panel(KUTU_X, KUTU_Y, 104, KUTU_H - 5);
    egik(KUTU_X + 5, KUTU_Y + 25, 30, 2, 1, VURGU);
    yazi(KUTU_X + 9, KUTU_Y + 6, "Saat", KUCUK, SOLUK);
    snprintf(s, sizeof s, "%02d:%02d", (gps.saat + SAAT_FARKI) % 24, gps.dakika);
    yazi(KUTU_X + 52, KUTU_Y + 29, s, BASLIK, BEYAZ, ORTALA);
  } else {
    bilgiKarti(KUTU_Y, "Saat", "--", "", BEYAZ);
  }
  if (gps.konum) snprintf(s, sizeof s, "%.0f", (double)gps.rakim);
  else strcpy(s, "--");
  bilgiKarti(KUTU_Y + KUTU_H, "Rakım", s, "m", BEYAZ);
  snprintf(s, sizeof s, "%d", gps.uydu);
  bilgiKarti(KUTU_Y + 2 * KUTU_H, "Uydu", s, "", gps.konum ? YESIL : TURUNCU);
}

static bool arizaMesgul(const Veri &v) { return v.ariza == OKUNUYOR || v.ariza == SILINIYOR; }

static void donen(float cx, float cy, uint32_t t) {  // bekleme animasyonu
  for (int i = 0; i < 8; i++) {
    const float a = i * 0.7853982f, p = ((i + 8 - (t / 100) % 8) % 8) / 7.0f;
    halka(cx + 16 * cosf(a), cy + 16 * sinf(a), 1.5f, 3, karis(KART2, VURGU, p), 1);
  }
}

static void arizaCiz(const Veri &v, uint32_t t) {
  if (silOnay) {
    panel(16, 44, 288, 136, 8);
    yazi(160, 68, "Arıza kodları silinsin mi?", KUCUK, BEYAZ, ORTALA);
    yazi(160, 100, "Kontak açık, motor kapalı olsun.", KUCUK, SOLUK, ORTALA);
    yazi(160, 122, "Arıza giderilmediyse kod geri gelir.", KUCUK, SOLUK, ORTALA);
    yazi(160, 144, "Silmeden önce kodları not al.", KUCUK, SOLUK, ORTALA);
    dugme(16, 140, "Vazgeç", KART2);
    dugme(164, 140, "Sil", KIRMIZI);
    return;
  }
  const int n = v.kayitli.adet, top = n + v.bekleyen.adet;
  yazi(10, 30, "Arıza kodları", KUCUK, BEYAZ);
  const char *mesaj = nullptr, *alt = "";
  if (v.baglanti != HAZIR) { mesaj = "Araç bağlı değil"; alt = "Adaptör ve kontak açık olmalı"; }
  else if (v.ariza == OKUNMADI) { mesaj = "Henüz okunmadı"; alt = "Oku düğmesine bas"; }
  else if (v.ariza == OKUNAMADI) { mesaj = "Kodlar okunamadı"; alt = "Araçtan geçerli yanıt gelmedi"; }
  else if (v.ariza == SILINEMEDI) { mesaj = "Kodlar silinemedi"; alt = "Motoru kapat, kontağı aç, tekrar dene"; }
  else if (v.ariza == OKUNDU && !top) mesaj = "Kayıtlı arıza kodu yok";
  if (arizaMesgul(v) && v.baglanti == HAZIR) {
    donen(160, 100, t);
    yazi(160, 134, v.ariza == OKUNUYOR ? "Okunuyor" : "Siliniyor", KUCUK, SOLUK, ORTALA);
  } else if (mesaj) {
    const bool iyi = v.baglanti == HAZIR && v.ariza == OKUNDU;
    yazi(160, 94, mesaj, KUCUK, iyi ? YESIL : BEYAZ, ORTALA);
    yazi(160, 118, alt, KUCUK, SOLUK, ORTALA);
  } else {
    char s[64];
    if (top > LISTE_N) snprintf(s, sizeof s, "%d kod, %d/%d (dokun)", top, listeBas / LISTE_N + 1, (top - 1) / LISTE_N + 1);
    else snprintf(s, sizeof s, "%d kod", top);
    yazi(310, 30, s, KUCUK, SOLUK, SAG);
    for (int i = 0; i < LISTE_N && listeBas + i < top; i++) {
      const int k = listeBas + i, y = LISTE_Y + i * SATIR_H;
      const bool kayit = k < n;
      const char *kod = kayit ? v.kayitli.kod[k] : v.bekleyen.kod[k - n];
      panel(6, y, 308, SATIR_H - 3, 4);
      kutu(6, y, 5, SATIR_H - 3, 2, kayit ? KIRMIZI : TURUNCU);
      yazi(18, y + (SATIR_H - 3 - KOD.h) / 2, kod, KOD, BEYAZ);
      yazi(84, y + (SATIR_H - 3 - KUCUK.h) / 2, arizaMetni(kod), KUCUK, SOLUK, SOL, 228);
    }
  }
  const bool acik = v.baglanti == HAZIR && !arizaMesgul(v);
  dugme(6, 152, "Oku", acik ? GUMUS : KART2);
  dugme(162, 152, "Sil", acik && top ? KIRMIZI : KART2);
}

static void bluetoothCiz(const Veri &v, uint32_t t) {
  const bool tarama = v.baglanti == TARANIYOR;
  if ((tarama && !v.cihazSayi) || v.baglanti == BAGLANIYOR) {
    for (int i = 0; i < 3; i++) {  // disari yayilan dalgalar
      const float f = fmodf(t / 2100.0f + i / 3.0f, 1.0f);
      halka(160, 98, 18 + f * 38, 2, VURGU, (1 - f) * 0.9f);
    }
    halka(160, 98, 8.5f, 18, VURGU, 1);
    bluetooth(160, 98, 10, BEYAZ);
    char s[64];
    if (tarama) strcpy(s, "Cihazlar aranıyor");
    else snprintf(s, sizeof s, "%s aranıyor", v.adaptor);
    yazi(160, 164, s, KUCUK, BEYAZ, ORTALA);
  } else if (v.cihazSayi && (tarama || v.baglanti == SECIM_BEKLIYOR)) {
    char s[48];
    if (v.cihazSayi > LISTE_N) snprintf(s, sizeof s, "%d/%d", listeBas / LISTE_N + 1, (v.cihazSayi - 1) / LISTE_N + 1);
    else s[0] = 0;
    yazi(10, 30, tarama ? "Aranıyor..." : "Bağlanmak için dokun", KUCUK, BEYAZ);
    yazi(310, 30, s, KUCUK, SOLUK, SAG);
    for (int i = 0; i < LISTE_N && listeBas + i < v.cihazSayi; i++) {
      const Cihaz &c = v.cihaz[listeBas + i];
      const int y = LISTE_Y + i * SATIR_H;
      panel(6, y, 308, SATIR_H - 3, 4);
      bluetooth(20, y + 13, 8, VURGU);
      char a[20];
      snprintf(a, sizeof a, "%02X:%02X:%02X:%02X:%02X:%02X", c.adres[0], c.adres[1], c.adres[2], c.adres[3], c.adres[4], c.adres[5]);
      yazi(36, y + 4, c.ad[0] ? c.ad : a, KUCUK, BEYAZ, SOL, 230);
      const int guc = c.rssi > -60 ? 4 : c.rssi > -70 ? 3 : c.rssi > -80 ? 2 : 1;
      for (int k = 0; k < 4; k++) kutu(284 + k * 6, y + 18 - k * 4, 4, 4 + k * 4, 0, k < guc ? YESIL : KART2);
    }
  } else if (v.baglanti == SECIM_BEKLIYOR) {
    yazi(160, 94, "Cihaz bulunamadı", KUCUK, BEYAZ, ORTALA);
    yazi(160, 118, "Telefonun adaptöre bağlı olmasın", KUCUK, SOLUK, ORTALA);
  } else {
    halka(160, 92, 12.5f, 25, v.baglanti == HAZIR ? YESIL : TURUNCU, 1);
    bluetooth(160, 92, 13, BEYAZ);
    yazi(160, 134, v.adaptor, KUCUK, BEYAZ, ORTALA);
    yazi(160, 156, v.baglanti == HAZIR ? "Araca bağlı" : "Adaptör bağlı, kontak bekleniyor", KUCUK, SOLUK, ORTALA);
  }
  if (v.cihazSayi > LISTE_N && v.baglanti == SECIM_BEKLIYOR) {
    dugme(6, 152, "Yeniden ara", VURGU);
    dugme(162, 152, "Sonraki", KART2);
  } else {
    dugme(6, 308, tarama ? "Aranıyor..." : "Cihaz ara", tarama ? KART2 : VURGU);
  }
}

static const int AYAR_Y = 28, AYAR_H = 55, CUBUK_X = 56, CUBUK_W = 208;

static void ayarCiz(bool aracta) {
  for (int i = 0; i < 3; i++) {
    const AyarTanim &a = aracta ? ARAC_AYAR[i] : AYAR[i];
    const int y = AYAR_Y + i * AYAR_H, d = aracta ? arac.deger[i] : ayarlar.deger[i];
    const int uc = CUBUK_W * (d - a.az) / (a.cok - a.az);
    char s[16];
    if (aracta && i == 0) snprintf(s, sizeof s, "%d d/d", d * 100);
    else if (aracta && i == 1) snprintf(s, sizeof s, d ? "%d km/h" : "Kapalı", d);
    else if (!aracta && i == 1) snprintf(s, sizeof s, "%d.%d", d / 100, d / 10 % 10);
    else snprintf(s, sizeof s, "%%%d", d);
    panel(6, y, 308, AYAR_H - 4);
    yazi(CUBUK_X, y + 7, a.ad, KUCUK, SOLUK);
    yazi(CUBUK_X + CUBUK_W, y + 7, s, KUCUK, BEYAZ, SAG);
    kutu(CUBUK_X, y + 33, CUBUK_W, 6, 3, KART2);
    kutu(CUBUK_X, y + 33, uc, 6, 3, VURGU);
    halka(CUBUK_X + uc, y + 36, 3.5f, 7, BEYAZ, 1);
    kutu(11, y + 10, 32, 31, 8, KART2);
    kutu(277, y + 10, 32, 31, 8, KART2);
    kutu(21, y + 24, 12, 3, 0, BEYAZ);
    kutu(287, y + 24, 12, 3, 0, BEYAZ);
    kutu(291, y + 20, 3, 11, 0, BEYAZ);
  }
  if (aracta) {
    dugme(6, 100, "Ses", arac.ses ? VURGU : KART2);
    dugme(110, 100, "Oto ışık", arac.otoIsik ? VURGU : KART2);
    dugme(214, 100, "Sıfırla", KART2);
    return;
  }
  dugme(6, 100, "Ekranı çevir", ayarlar.cevir ? VURGU : KART2);
  dugme(110, 100, "Renk tersle", ayarlar.ters ? VURGU : KART2);
  dugme(214, 100, "Sıfırla", KART2);
}

static Istek ayarDokun(int x, int y, bool aracta) {
  const Istek degisti = {AYAR_DEGISTI, 0};
  if (y >= DUG_Y) {
    if (aracta) {
      if (x < 108) arac.ses = !arac.ses;
      else if (x < 212) arac.otoIsik = !arac.otoIsik;
      else arac = ILK_ARAC;
    } else if (x < 108) ayarlar.cevir = !ayarlar.cevir;
    else if (x < 212) ayarlar.ters = !ayarlar.ters;
    else ayarlar = ILK_AYAR;
    return degisti;
  }
  const int i = (y - AYAR_Y) / AYAR_H;
  if (y < AYAR_Y || i > 2) return {YOK, 0};
  const AyarTanim &a = aracta ? ARAC_AYAR[i] : AYAR[i];
  uint8_t &hedef = aracta ? arac.deger[i] : ayarlar.deger[i];
  int d = hedef;
  if (x < 48) d -= a.adim;
  else if (x >= 272) d += a.adim;
  else {  // cubuga dokun: en yakin adim
    const int adimSayi = (a.cok - a.az) / a.adim;
    d = a.az + a.adim * (int)(kis((x - CUBUK_X) / (float)CUBUK_W) * adimSayi + 0.5f);
  }
  hedef = d < a.az ? a.az : (d > a.cok ? a.cok : d);
  return degisti;
}

// Gama ve kontrast: her renk kanali icin tablo
static uint8_t tablo5[32], tablo6[64];
static void tabloKur() {
  const float us = 100.0f / ayarlar.deger[1], k = ayarlar.deger[2] / 100.0f;
  for (int i = 0; i < 64; i++) {
    tablo6[i] = (uint8_t)(kis(0.5f + (powf(i / 63.0f, us) - 0.5f) * k) * 63 + 0.5f);
    if (i < 32) tablo5[i] = (uint8_t)(kis(0.5f + (powf(i / 31.0f, us) - 0.5f) * k) * 31 + 0.5f);
  }
}
static inline uint16_t renkAyarla(uint16_t p) {
  return (uint16_t)(tablo5[p >> 11] << 11 | tablo6[(p >> 5) & 63] << 5 | tablo5[p & 31]);
}

typedef void (*SatirBas)(int x, int y, int w, const uint16_t *renkler);

// Kaydirma: 0'dan kucukse sagdaki (sonraki), buyukse soldaki (onceki) sayfa gorunur
static float kayma = 0;
static int komsu(int yon) {
  int s = sayfa;
  do s = (s + yon + SAYFA_SAYI) % SAYFA_SAYI; while (!sayfaVar(s));
  return s;
}

static void sayfaCiz(int no, const Veri &v, uint32_t t) {
  karbon();
  if (no == GOSTERGE && kutuNo >= 0) secimCiz(v);
  else if (no == GOSTERGE) gostergeCiz(v);
  else if (no == HIZLANMA) hizlanmaCiz(v, t);
  else if (no == ARIZA) arizaCiz(v, t);
  else if (no == BLUETOOTH) bluetoothCiz(v, t);
  else if (no == GMETRE) gCiz(v);
  else if (no == YOLCULUK) yolculukCiz(v);
  else if (no == GPS) gpsCiz();
  else ayarCiz(no == ARAC);
}

static void ciz(const Veri &v, uint32_t t, SatirBas bas) {
  static const char *const DURUM[] = {"Bağlanıyor", "Aranıyor", "Cihaz seç", "Kontak yok", "Bağlı"};
  const int top = v.kayitli.adet + v.bekleyen.adet;
  if (listeBas >= (sayfa == ARIZA ? top : v.cihazSayi)) listeBas = 0;
  const Renk dr = v.baglanti == HAZIR ? YESIL : v.baglanti == KONTAK_YOK ? TURUNCU : SOLUK;
  const float nabiz = v.baglanti == HAZIR ? 1 : 0.6f + 0.4f * sinf(t / 200.0f);
  const int kay = (int)lroundf(kayma);
  static uint16_t sag[EN];
  char s[8];
  snprintf(s, sizeof s, "%d", top);
  for (S.y = 0; S.y < BOY; S.y++) {
    if (S.y < UST && serit) {
      kutu(0, 0, EN, UST, 0, seritVites ? MAVI : TURUNCU);
      yazi(160, 4, serit, KUCUK, seritVites ? BEYAZ : Renk{0, 0, 0}, ORTALA);
    } else if (S.y < UST) {
      kutu(0, 0, EN, UST - 1, 0, uyariVar ? Renk{0.55f, 0.0f, 0.03f} : karis({0.10f, 0.10f, 0.11f}, {0.02f, 0.02f, 0.025f}, S.y / (float)UST));
      if (S.y == UST - 1) for (int i = 0; i < EN; i++) S.px[i] = r565(VURGU);
      for (int i = 0; i < 3; i++) egik(6 + i * 6, 5, 3, 13, 4, i == 2 ? VURGU : GUMUS);
      yazi(30, 5, "KOÇCAN", MARKA, BEYAZ);
      for (int i = 0; i < 10; i++) {  // devir isiklari: 1000-6400 d/d
        const Renk c = i < 5 ? YESIL : i < 8 ? TURUNCU : KIRMIZI;
        const bool yan = v.olcumVar[olcum::DEVIR] && v.olcum[olcum::DEVIR] >= 1000 + i * 600;
        egik(112 + i * 9, 8, 6, 7, 2, yan ? c : KART2);
      }
      yazi(294, 4, DURUM[v.baglanti], KUCUK, SOLUK, SAG);
      bluetooth(306, 12, 8, karis(ZEMIN, dr, nabiz));
      if (top && v.baglanti == HAZIR) {  // ariza kodu sayisi
        halka(236, 11.5f, 4.5f, 9, VURGU, 1);
        yazi(236, 4, s, KUCUK, BEYAZ, ORTALA);
      }
    } else if (S.y < ALT) {
      if (kay) {  // iki sayfa yan yana
        sayfaCiz(kay < 0 ? sayfa : komsu(-1), v, t);
        memcpy(sag, S.px, sizeof sag);
        sayfaCiz(kay < 0 ? komsu(1) : sayfa, v, t);
        const int sol = kay < 0 ? EN + kay : kay;  // soldaki sayfadan gorunen genislik
        memmove(S.px + sol, S.px, (EN - sol) * sizeof(uint16_t));
        memcpy(S.px, sag + EN - sol, sol * sizeof(uint16_t));
      } else {
        sayfaCiz(sayfa, v, t);
      }
    } else {
      karbon();
      int say = 0, sira = 0;
      for (int i = 0; i < SAYFA_SAYI; i++) say += sayfaVar(i);
      for (int i = 0; i < SAYFA_SAYI; i++) {  // sayfa noktalari
        if (!sayfaVar(i)) continue;
        const bool sec = i == sayfa;
        kutu(160 + (2 * sira++ - say + 1) * 9 - (sec ? 7 : 3), 231, sec ? 14 : 6, 6, 3, sec ? VURGU : GUMUS);
      }
    }
    bas(0, S.y, EN, S.px);
  }
}

static Istek dokun(int x, int y, const Veri &v) {
  const Istek yok = {YOK, 0};
  if (y < UST || y >= ALT) return yok;
  const bool dug = y >= DUG_Y - 3 && y < ALT, sol = x < 160;
  const bool liste = y >= LISTE_Y && y < LISTE_Y + LISTE_N * SATIR_H;
  if (sayfa == GOSTERGE) {
    if (kutuNo < 0) {
      if (y >= KUTU_Y) kutuNo = x < KUTU_X - 3 ? 0 : 1 + (y - KUTU_Y) / KUTU_H;
      return yok;
    }
    const int sutun = (x - 6) / SEC_W, no = (y - SEC_Y) / SEC_H * 3 + (sutun > 2 ? 2 : sutun);
    if (y < SEC_Y || no >= olcum::SAYI) { kutuNo = -1; return yok; }
    kutular[kutuNo] = (uint8_t)no;
    kutuNo = -1;
    return {KUTU_DEGISTI, 0};
  }
  if (sayfa == HIZLANMA) {  // rekor kutusuna iki kez dokun: sil
    const bool rekorda = x >= KUTU_X - 3 && y >= KUTU_Y + 2 * KUTU_H;
    const bool sil = rekorda && rekorOnay;
    rekorOnay = rekorda && !rekorOnay && v.rekor > 0;
    if (sil) return {REKOR_SIL, 0};
    return yok;
  }
  if (sayfa == GMETRE && x >= KUTU_X - 3) gEn[0] = gEn[1] = gEn[2] = 0;  // kutulara dokun: sifirla
  if (sayfa == YOLCULUK) {
    const bool sil = dug && yolOnay;
    yolOnay = dug && !yolOnay;
    if (sil) return {YOL_SIFIRLA, 0};
    return yok;
  }
  if (sayfa == ARIZA) {
    const int top = v.kayitli.adet + v.bekleyen.adet;
    if (silOnay) {
      if (!dug) return yok;
      silOnay = false;
      if (!sol && v.baglanti == HAZIR && !arizaMesgul(v)) return {ARIZA_SIL, 0};
      return yok;
    }
    if (v.baglanti != HAZIR || arizaMesgul(v)) return yok;
    if (dug && sol) { listeBas = 0; return {ARIZA_OKU, 0}; }
    if (dug && top) silOnay = true;
    else if (liste && top > LISTE_N) listeBas = listeBas + LISTE_N < top ? listeBas + LISTE_N : 0;
  } else if (sayfa == BLUETOOTH) {
    if (v.baglanti == TARANIYOR) return yok;
    const bool cok = v.cihazSayi > LISTE_N && v.baglanti == SECIM_BEKLIYOR;
    if (dug && cok && !sol) { listeBas = listeBas + LISTE_N < v.cihazSayi ? listeBas + LISTE_N : 0; return yok; }
    if (dug) { listeBas = 0; return {TARA, 0}; }
    const int k = listeBas + (y - LISTE_Y) / SATIR_H;
    if (liste && v.baglanti == SECIM_BEKLIYOR && k < v.cihazSayi) return {BAGLAN, k};
  }
  if (sayfa == AYARLAR || sayfa == ARAC) return ayarDokun(x, y, sayfa == ARAC);
  return yok;
}

// Her karede cagrilir. Parmak kaydirilirsa sayfa parmagi izler ve birakinca yerine
// oturur; kaydirmadan kaldirilirsa dokunma sayilir.
static Istek parmak(bool basili, int x, int y, uint32_t t, const Veri &v) {
  static bool onceki = false, surukle = false;
  static int x0, y0, sonX;
  static uint32_t t0, tOnce = 0;
  static int hedef = 0;  // birakinca: -1 sonraki, 1 onceki sayfa, 0 geri don
  const float dt = (float)(t - tOnce);
  tOnce = t;
  auto otur = [&]() {
    if (hedef) sayfaDegis(komsu(-hedef));
    hedef = 0;
    kayma = 0;
  };
  Istek i = {YOK, 0};
  if (basili && !onceki) {
    otur();
    x0 = sonX = x;
    y0 = y;
    t0 = t;
    surukle = false;
  } else if (basili) {
    sonX = x;
    const int dx = x - x0;
    if (!surukle && (dx > 24 || dx < -24) && abs(dx) > abs(y - y0)) surukle = true;
    if (surukle) kayma = dx > 319 ? 319 : (dx < -319 ? -319 : dx);
  } else if (onceki) {
    const int dx = sonX - x0;
    if (!surukle) i = dokun(x0, y0, v);
    else if (abs(dx) > 90 || (abs(dx) > 30 && t - t0 < 350)) hedef = dx < 0 ? -1 : 1;
  } else if (kayma != 0) {
    const float son = hedef * (float)EN;
    kayma += (son - kayma) * (1 - expf(-dt / 55.0f));
    if (fabsf(son - kayma) < 2) otur();
  }
  onceki = basili;
  return i;
}

}  // namespace arayuz
