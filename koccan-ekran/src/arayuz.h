// Koccan arayuzu: Gosterge / Ariza / Bluetooth / Ayarlar sayfalari (320x240, dokunmatik)
#pragma once
#include <stdio.h>
#include "acilis_amg.h"
#include "ariza_metin.h"
#include "cizim.h"
#include "kronometre.h"
#include "obd_cozum.h"
#include "olcumler.h"

namespace arayuz {
using namespace cizim;

enum Baglanti { BAGLANIYOR, TARANIYOR, SECIM_BEKLIYOR, KONTAK_YOK, HAZIR };
enum ArizaDurum { OKUNMADI, OKUNUYOR, OKUNDU, OKUNAMADI, SILINIYOR, SILINEMEDI };
enum IstekTur { YOK, TARA, BAGLAN, ARIZA_OKU, ARIZA_SIL, AYAR_DEGISTI, KUTU_DEGISTI, REKOR_SIL };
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

enum Sayfa { GOSTERGE, HIZLANMA, ARIZA, BLUETOOTH, AYARLAR, SAYFA_SAYI };
static int sayfa = GOSTERGE, listeBas = 0;
static bool silOnay = false, rekorOnay = false;
static int kutuNo = -1;  // secimi acik olan gosterge kutusu
static uint8_t kutular[4] = {olcum::AFR, olcum::DEVIR, olcum::SU, olcum::AKU};  // ilki buyuk kadran

static const Renk ZEMIN = {0.05f, 0.05f, 0.055f}, KART = {0.055f, 0.055f, 0.065f}, KART2 = {0.17f, 0.17f, 0.19f};
static const Renk BEYAZ = {1, 1, 1}, SOLUK = {0.62f, 0.63f, 0.66f}, GUMUS = {0.42f, 0.43f, 0.46f};
static const Renk VURGU = {0.88f, 0.04f, 0.10f}, KIRMIZI = {0.95f, 0.15f, 0.12f};  // AMG kirmizisi
static const Renk MAVI = {0.10f, 0.50f, 1.0f}, YESIL = {0.15f, 0.85f, 0.45f}, TURUNCU = {1.0f, 0.60f, 0.10f};

static const int UST = 24, ALT = 204;      // ust cubuk ve alt sekme sinirlari
static const int LISTE_Y = 52, SATIR_H = 29, LISTE_N = 4;
static const int DUG_Y = 172, DUG_H = 28;  // sayfa dugmeleri

static void sayfaDegis(int s) { sayfa = s; listeBas = 0; silOnay = rekorOnay = false; kutuNo = -1; }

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

static void bilgiKarti(int y, const char *ad, const char *deger, const char *birim, Renk c) {
  panel(226, y, 88, 54);
  egik(231, y + 24, 26, 2, 1, VURGU);
  yazi(234, y + 5, ad, KUCUK, SOLUK);
  yazi(306, y + 5, birim, KUCUK, SOLUK, SAG);
  yazi(269, y + 30, deger, ORTA, c, ORTALA);
}

// --- Buyuk kadran (AMG gosterge saati duzeni) ---
static const float CX = 113, CY = 115, ACI = 2.2689280f;  // -130..+130 derece
static const float RD = 82, RI = 70;                      // cizgi bandinin dis/ic yaricapi
struct HalkaNokta { uint8_t x, bant, serit, bos; uint16_t oran, r; };  // saydamliklar 0-255
static const int HALKA_MAX = 3200, HALKA_Y0 = 32, HALKA_N = 140;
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
      p.r = (uint16_t)(r * 256);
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
      const float yar = 67 - genislik(e.s, OLCEK) * 0.5f * fabsf(sinf(a)) - OLCEK.h * 0.5f * fabsf(cosf(a));
      e.x = (int16_t)lroundf(CX + yar * sinf(a));
      e.y = (int16_t)lroundf(CY - yar * cosf(a) - OLCEK.h * 0.5f);
    }
  }
  // Gumus cerceve ve siyah zemin
  const float g = kis((S.y - 27) / 176.0f);
  kutu(113 - 88, 115 - 88, 176, 176, 88, karis({0.85f, 0.86f, 0.88f}, {0.22f, 0.22f, 0.24f}, g));
  kutu(113 - 86, 115 - 86, 172, 172, 86, {0.10f, 0.10f, 0.11f});
  kutu(113 - 84, 115 - 84, 168, 168, 84, {0.012f, 0.012f, 0.015f});

  const int j = S.y - HALKA_Y0;
  if (j >= 0 && j < HALKA_N)
    for (int k = halkaSatir[j]; k < halkaSatir[j + 1]; k++) {
      const HalkaNokta &p = halkaNokta[k];
      const float r = p.r / 256.0f, yay = 2 * ACI * r / bolme;  // iki sayi arasi, piksel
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
  if (S.y >= 172 && S.y < 172 + AMGK_H)  // alttaki AMG logosu
    for (int i = 0; i < AMGK_W; i++) nokta(113 - AMGK_W / 2 + i, {0.9f, 0.9f, 0.92f}, AMGK[(S.y - 172) * AMGK_W + i] / 255.0f);
  if (oran >= 0) {  // kisa kirmizi ibre
    const float a = -ACI + 2 * ACI * oran, si = sinf(a), co = -cosf(a);
    cizgi(CX + 63 * si, CY + 63 * co, CX + 84 * si, CY + 84 * co, 5, {0.45f, 0, 0.02f});
    cizgi(CX + 64 * si, CY + 64 * co, CX + 84 * si, CY + 84 * co, 3, {1.0f, 0.12f, 0.08f});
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
  yazi(113, 68, ad, KUCUK, SOLUK, ORTALA);
  degerYaz(s, sizeof s, v, no);
  yazi(111, 87, s, BUYUK, var && (d < o.alt || d > o.ust) ? KIRMIZI : BEYAZ, ORTALA);
  yazi(113, 111, birim, KUCUK, br, ORTALA);
  kutu(75, 129, 76, 1, 0, SOLUK);
  // Alt satir: turbo; kadranda zaten turbo varsa devir
  const int alt = no == olcum::TURBO ? (int)olcum::DEVIR : (int)olcum::TURBO;
  degerYaz(s, sizeof s, v, alt);
  strcat(s, alt == olcum::TURBO ? " bar" : " d/d");
  yazi(113, 132, s, KUCUK, v.olcumVar[alt] ? BEYAZ : SOLUK, ORTALA);

  for (int i = 0; i < 3; i++) {
    const int k = kutular[i + 1];
    const olcum::Tanim &o = olcum::LISTE[k];
    const float d = v.olcum[k];
    degerYaz(s, sizeof s, v, k);
    const bool uyari = v.olcumVar[k] && (d < o.alt || d > o.ust);
    const bool soguk = v.olcumVar[k] && (k == olcum::SU || k == olcum::YAG) && d < 60;
    bilgiKarti(28 + i * 59, o.ad, s, o.birim, uyari ? KIRMIZI : soguk ? MAVI : BEYAZ);
  }
}

// Buyuk kadranda ya da kutuda ne gorunecegini secme ekrani: 3 sutun, 6 satir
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
  yazi(113, 68, durum, KUCUK, c, ORTALA);
  snprintf(s, sizeof s, "%.2f", (double)fminf(sure, 99.99f));
  yazi(111, 87, s, BUYUK, BEYAZ, ORTALA);
  yazi(113, 111, "sn", KUCUK, SOLUK, ORTALA);
  kutu(75, 129, 76, 1, 0, SOLUK);
  if (hizVar) snprintf(s, sizeof s, "%.0f km/h", (double)hiz);
  else strcpy(s, "-- km/h");
  yazi(113, 132, s, KUCUK, BEYAZ, ORTALA);

  static const char *const AD[] = {"0-50", "0-100", "Rekor"};
  const float d[] = {k.sure50, k.sure100, v.rekor};
  for (int i = 0; i < 3; i++) {
    if (d[i] > 0) snprintf(s, sizeof s, "%.2f", (double)d[i]);
    else strcpy(s, "--");
    if (i == 2 && rekorOnay) s[0] = 0;
    bilgiKarti(28 + i * 59, AD[i], s, "sn", i == 2 ? YESIL : BEYAZ);
  }
  if (rekorOnay) yazi(270, 176, "Silinsin mi?", KUCUK, KIRMIZI, ORTALA);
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
    panel(16, 40, 288, 124, 8);
    yazi(160, 56, "Arıza kodları silinsin mi?", KUCUK, BEYAZ, ORTALA);
    yazi(160, 88, "Kontak açık, motor kapalı olsun.", KUCUK, SOLUK, ORTALA);
    yazi(160, 110, "Arıza giderilmediyse kod geri gelir.", KUCUK, SOLUK, ORTALA);
    yazi(160, 132, "Silmeden önce kodları not al.", KUCUK, SOLUK, ORTALA);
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
      halka(160, 86, 18 + f * 38, 2, VURGU, (1 - f) * 0.9f);
    }
    halka(160, 86, 8.5f, 18, VURGU, 1);
    bluetooth(160, 86, 10, BEYAZ);
    char s[64];
    if (tarama) strcpy(s, "Cihazlar aranıyor");
    else snprintf(s, sizeof s, "%s aranıyor", v.adaptor);
    yazi(160, 148, s, KUCUK, BEYAZ, ORTALA);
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
    halka(160, 80, 12.5f, 25, v.baglanti == HAZIR ? YESIL : TURUNCU, 1);
    bluetooth(160, 80, 13, BEYAZ);
    yazi(160, 120, v.adaptor, KUCUK, BEYAZ, ORTALA);
    yazi(160, 142, v.baglanti == HAZIR ? "Araca bağlı" : "Adaptör bağlı, kontak bekleniyor", KUCUK, SOLUK, ORTALA);
  }
  if (v.cihazSayi > LISTE_N && v.baglanti == SECIM_BEKLIYOR) {
    dugme(6, 152, "Yeniden ara", VURGU);
    dugme(162, 152, "Sonraki", KART2);
  } else {
    dugme(6, 308, tarama ? "Aranıyor..." : "Cihaz ara", tarama ? KART2 : VURGU);
  }
}

static const int AYAR_Y = 28, AYAR_H = 47, CUBUK_X = 56, CUBUK_W = 208;

static void ayarCiz() {
  for (int i = 0; i < 3; i++) {
    const AyarTanim &a = AYAR[i];
    const int y = AYAR_Y + i * AYAR_H, d = ayarlar.deger[i];
    const int uc = CUBUK_W * (d - a.az) / (a.cok - a.az);
    char s[8];
    if (i == 1) snprintf(s, sizeof s, "%d.%d", d / 100, d / 10 % 10);
    else snprintf(s, sizeof s, "%%%d", d);
    panel(6, y, 308, AYAR_H - 4);
    yazi(CUBUK_X, y + 4, a.ad, KUCUK, SOLUK);
    yazi(CUBUK_X + CUBUK_W, y + 4, s, KUCUK, BEYAZ, SAG);
    kutu(CUBUK_X, y + 28, CUBUK_W, 6, 3, KART2);
    kutu(CUBUK_X, y + 28, uc, 6, 3, VURGU);
    halka(CUBUK_X + uc, y + 31, 3.5f, 7, BEYAZ, 1);
    kutu(11, y + 6, 32, 31, 8, KART2);
    kutu(277, y + 6, 32, 31, 8, KART2);
    kutu(21, y + 20, 12, 3, 0, BEYAZ);
    kutu(287, y + 20, 12, 3, 0, BEYAZ);
    kutu(291, y + 16, 3, 11, 0, BEYAZ);
  }
  dugme(6, 100, "Ekranı çevir", ayarlar.cevir ? VURGU : KART2);
  dugme(110, 100, "Renk tersle", ayarlar.ters ? VURGU : KART2);
  dugme(214, 100, "Sıfırla", KART2);
}

static Istek ayarDokun(int x, int y) {
  const Istek degisti = {AYAR_DEGISTI, 0};
  if (y >= DUG_Y) {
    if (x < 108) ayarlar.cevir = !ayarlar.cevir;
    else if (x < 212) ayarlar.ters = !ayarlar.ters;
    else ayarlar = ILK_AYAR;
    return degisti;
  }
  const int i = (y - AYAR_Y) / AYAR_H;
  if (y < AYAR_Y || i > 2) return {YOK, 0};
  const AyarTanim &a = AYAR[i];
  int d = ayarlar.deger[i];
  if (x < 48) d -= a.adim;
  else if (x >= 272) d += a.adim;
  else {  // cubuga dokun: en yakin adim
    const int adimSayi = (a.cok - a.az) / a.adim;
    d = a.az + a.adim * (int)(kis((x - CUBUK_X) / (float)CUBUK_W) * adimSayi + 0.5f);
  }
  ayarlar.deger[i] = d < a.az ? a.az : (d > a.cok ? a.cok : d);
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

// Alt sekmelerin sol kenarlari (sonuncusu bitis)
static const int SEKME[SAYFA_SAYI + 1] = {4, 80, 138, 202, 248, 320};

typedef void (*SatirBas)(int x, int y, int w, const uint16_t *renkler);

static void ciz(const Veri &v, uint32_t t, SatirBas bas) {
  static const char *const AD[] = {"Gösterge", "0-100", "Arıza", "BT", "Ayarlar"};
  static const char *const DURUM[] = {"Bağlanıyor", "Aranıyor", "Cihaz seç", "Kontak yok", "Bağlı"};
  const int top = v.kayitli.adet + v.bekleyen.adet;
  if (listeBas >= (sayfa == ARIZA ? top : v.cihazSayi)) listeBas = 0;
  const Renk dr = v.baglanti == HAZIR ? YESIL : v.baglanti == KONTAK_YOK ? TURUNCU : SOLUK;
  const float nabiz = v.baglanti == HAZIR ? 1 : 0.6f + 0.4f * sinf(t / 200.0f);
  char s[8];
  snprintf(s, sizeof s, "%d", top);
  for (S.y = 0; S.y < BOY; S.y++) {
    karbon();
    if (S.y < UST) {
      kutu(0, 0, EN, UST - 1, 0, karis({0.10f, 0.10f, 0.11f}, {0.02f, 0.02f, 0.025f}, S.y / (float)UST));
      kutu(0, UST - 1, EN, 1, 0, VURGU);
      for (int i = 0; i < 3; i++) egik(6 + i * 6, 5, 3, 13, 4, i == 2 ? VURGU : GUMUS);
      yazi(30, 5, "KOÇCAN", MARKA, BEYAZ);
      for (int i = 0; i < 10; i++) {  // devir isiklari: 1000-6400 d/d
        const Renk c = i < 5 ? YESIL : i < 8 ? TURUNCU : KIRMIZI;
        const bool yan = v.olcumVar[olcum::DEVIR] && v.olcum[olcum::DEVIR] >= 1000 + i * 600;
        egik(112 + i * 9, 8, 6, 7, 2, yan ? c : KART2);
      }
      yazi(294, 4, DURUM[v.baglanti], KUCUK, SOLUK, SAG);
      bluetooth(306, 12, 8, karis(ZEMIN, dr, nabiz));
    } else if (S.y < ALT) {
      if (sayfa == GOSTERGE && kutuNo >= 0) secimCiz(v);
      else if (sayfa == GOSTERGE) gostergeCiz(v);
      else if (sayfa == HIZLANMA) hizlanmaCiz(v, t);
      else if (sayfa == ARIZA) arizaCiz(v, t);
      else if (sayfa == BLUETOOTH) bluetoothCiz(v, t);
      else ayarCiz();
    } else {
      for (int i = 0; i < SAYFA_SAYI; i++) {
        const int x = SEKME[i], w = SEKME[i + 1] - x - 8;
        const bool sec = i == sayfa;
        const float k = kis((S.y - ALT) / 34.0f);
        egik(x, ALT + 2, w, 32, 6, sec ? karis(VURGU, {0.35f, 0, 0.03f}, k) : karis(KART2, KART, k));
        egik(x, ALT + 2, w, 1, 0, sec ? BEYAZ : GUMUS);
        yazi(x + w / 2 + 3, ALT + 9, AD[i], KUCUK, i == sayfa ? BEYAZ : SOLUK, ORTALA);
      }
      if (top) {  // Ariza sekmesinde kod sayisi
        halka(195, ALT + 12, 4.5f, 9, BEYAZ, 1);
        yazi(195, ALT + 4, s, KUCUK, VURGU, ORTALA);
      }
    }
    bas(0, S.y, EN, S.px);
  }
}

static Istek dokun(int x, int y, const Veri &v) {
  const Istek yok = {YOK, 0};
  if (y >= ALT) {
    int s = SAYFA_SAYI - 1;
    while (s > 0 && x < SEKME[s]) s--;
    sayfaDegis(s);
    return yok;
  }
  const bool dug = y >= DUG_Y - 3 && y < ALT, sol = x < 160;
  const bool liste = y >= LISTE_Y && y < LISTE_Y + LISTE_N * SATIR_H;
  if (sayfa == GOSTERGE) {
    if (kutuNo < 0) {
      if (y >= 26 && y < 203) kutuNo = x < 222 ? 0 : 1 + (y - 26) / 59;
      return yok;
    }
    const int sutun = (x - 6) / SEC_W, no = (y - SEC_Y) / SEC_H * 3 + (sutun > 2 ? 2 : sutun);
    if (y < SEC_Y || no >= olcum::SAYI) { kutuNo = -1; return yok; }
    kutular[kutuNo] = (uint8_t)no;
    kutuNo = -1;
    return {KUTU_DEGISTI, 0};
  }
  if (sayfa == HIZLANMA) {  // rekor kutusuna iki kez dokun: sil
    const bool rekorda = x >= 222 && y >= 144 && y < 203;
    const bool sil = rekorda && rekorOnay;
    rekorOnay = rekorda && !rekorOnay && v.rekor > 0;
    if (sil) return {REKOR_SIL, 0};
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
  if (sayfa == AYARLAR) return ayarDokun(x, y);
  return yok;
}

}  // namespace arayuz
