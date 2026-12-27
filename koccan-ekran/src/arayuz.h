// Koccan arayuzu: Gosterge / Ariza / Bluetooth sayfalari (320x240, dokunmatik)
#pragma once
#include <stdio.h>
#include "ariza_metin.h"
#include "cizim.h"
#include "obd_cozum.h"

// Ariza kodu silme (mod 04, onayli) hazir ama kapali. Acmak icin: -DKOCCAN_SILME=1
#ifndef KOCCAN_SILME
#define KOCCAN_SILME 0
#endif

namespace arayuz {
using namespace cizim;

enum Baglanti { BAGLANIYOR, TARANIYOR, SECIM_BEKLIYOR, KONTAK_YOK, HAZIR };
enum ArizaDurum { OKUNMADI, OKUNUYOR, OKUNDU, OKUNAMADI, SILINIYOR, SILINEMEDI };
enum IstekTur { YOK, TARA, BAGLAN, ARIZA_OKU, ARIZA_SIL };
struct Istek { IstekTur tur; int no; };

static const int CIHAZ_MAX = 12;
struct Cihaz { char ad[32]; uint8_t adres[6]; int8_t rssi; };

// OBD gorevinin doldurdugu, ekranin okudugu her sey
struct Veri {
  Baglanti baglanti;
  char adaptor[32];
  uint8_t afrPid;  // 0x24/0x34 olculen, 0x44 hedef, 0 yok
  bool afrVar, barVar, devirVar, suVar, akuVar;
  float afr, bar, devir, su, aku;
  ArizaDurum ariza;
  obd::Kodlar kayitli, bekleyen;
  int cihazSayi;
  Cihaz cihaz[CIHAZ_MAX];
};

enum Sayfa { GOSTERGE, ARIZA, BLUETOOTH, SAYFA_SAYI };
static int sayfa = GOSTERGE, listeBas = 0;
static bool silOnay = false;

static const Renk ZEMIN = {0.02f, 0.03f, 0.05f}, KART = {0.08f, 0.10f, 0.14f}, KART2 = {0.14f, 0.17f, 0.23f};
static const Renk BEYAZ = {1, 1, 1}, SOLUK = {0.55f, 0.60f, 0.68f}, MAVI = {0.10f, 0.50f, 1.0f};
static const Renk YESIL = {0.15f, 0.85f, 0.45f}, TURUNCU = {1.0f, 0.60f, 0.10f}, KIRMIZI = {0.95f, 0.22f, 0.20f};

static const int UST = 24, ALT = 204;      // ust cubuk ve alt sekme sinirlari
static const int LISTE_Y = 52, SATIR_H = 29, LISTE_N = 4;
static const int DUG_Y = 172, DUG_H = 28;  // sayfa dugmeleri

static void sayfaDegis(int s) { sayfa = s; listeBas = 0; silOnay = false; }

static void dugme(int x, int w, const char *s, Renk c) {
  kutu(x, DUG_Y, w, DUG_H, 8, c);
  yazi(x + w / 2, DUG_Y + (DUG_H - KUCUK.h) / 2, s, KUCUK, BEYAZ, ORTALA);
}

static Renk afrRengi(float afr) {
  if (afr < 12.5f) return karis(MAVI, {0.1f, 0.8f, 0.9f}, kis((afr - 10) / 2.5f));
  if (afr < 14.7f) return karis({0.1f, 0.8f, 0.9f}, YESIL, (afr - 12.5f) / 2.2f);
  if (afr < 16.5f) return karis(YESIL, TURUNCU, (afr - 14.7f) / 1.8f);
  return karis(TURUNCU, KIRMIZI, kis((afr - 16.5f) / 2));
}

static void bilgiKarti(int y, const char *ad, const char *deger, const char *birim, Renk c) {
  kutu(226, y, 88, 54, 8, KART);
  yazi(234, y + 5, ad, KUCUK, SOLUK);
  yazi(306, y + 5, birim, KUCUK, SOLUK, SAG);
  yazi(270, y + 28, deger, ORTA, c, ORTALA);
}

static void gostergeCiz(const Veri &v) {
  const float CX = 113, CY = 114, R1 = 84, R0 = 69, ACI = 2.0943951f;
  kutu(6, 28, 214, 172, 10, KART);
  const float oran = v.afrVar ? kis((v.afr - 10) / 10) : -1;
  const float dy = S.y + 0.5f - CY;
  if (fabsf(dy) < R1 + 1)
    for (int x = (int)(CX - R1 - 1); x <= (int)(CX + R1 + 1); x++) {
      const float dx = x + 0.5f - CX, r2 = dx * dx + dy * dy;
      if (r2 > (R1 + 1) * (R1 + 1) || r2 < (R0 - 1) * (R0 - 1)) continue;
      const float r = sqrtf(r2), aci = atan2f(dx, -dy);
      if (fabsf(aci) > ACI) continue;
      const float o = (aci + ACI) / (2 * ACI);
      Renk c = afrRengi(10 + o * 10);
      if (o > oran) c = karis(KART, c, 0.22f);
      if (oran >= 0 && fabsf(o - oran) * 2 * ACI * r < 2) c = BEYAZ;
      nokta(x, c, kis(R1 - r + 0.5f) * kis(r - R0 + 0.5f));
    }
  char s[16] = "--.-";
  if (v.afrVar) snprintf(s, sizeof s, "%.1f", (double)fminf(v.afr, 99.9f));
  const char *durum = !v.afrVar ? "" : v.afr < 12.5f ? "ZENGİN" : v.afr <= 15.5f ? "NORMAL" : "FAKİR";
  yazi(113, 68, "AFR", KUCUK, SOLUK, ORTALA);
  yazi(113, 90, s, BUYUK, BEYAZ, ORTALA);
  yazi(113, 134, durum, KUCUK, afrRengi(v.afr), ORTALA);
  const char *kaynak = v.baglanti != HAZIR ? "" : !v.afrPid ? "Araç vermiyor" : v.afrPid == 0x44 ? "Hedef" : "Ölçülen";
  yazi(113, 152, kaynak, KUCUK, SOLUK, ORTALA);

  // Turbo: sifir cizgisinden saga basinc, sola vakum (-1..+1.5 bar)
  const int X0 = 62, X1 = 142, sifir = X0 + (X1 - X0) * 2 / 5;
  const int uc = X0 + (int)((X1 - X0) * kis((v.bar + 1) / 2.5f));
  yazi(14, 177, "Turbo", KUCUK, SOLUK);
  kutu(X0, 178, X1 - X0, 14, 4, KART2);
  if (v.barVar && v.bar > 0) kutu(sifir, 178, uc - sifir, 14, 0, v.bar > 1.2f ? KIRMIZI : TURUNCU);
  if (v.barVar && v.bar < 0) kutu(uc, 178, sifir - uc, 14, 0, MAVI);
  kutu(sifir - 1, 175, 2, 20, 0, BEYAZ);
  strcpy(s, "-.--");
  const float bar = fabsf(v.bar) < 0.005f ? 0 : v.bar;
  if (v.barVar) snprintf(s, sizeof s, bar > 0 ? "+%.2f" : "%.2f", (double)bar);
  yazi(181, 176, s, ORTA, BEYAZ, ORTALA);

  strcpy(s, "----");
  if (v.devirVar) snprintf(s, sizeof s, "%.0f", (double)v.devir);
  bilgiKarti(28, "Devir", s, "d/d", BEYAZ);
  strcpy(s, "--");
  if (v.suVar) snprintf(s, sizeof s, "%.0f", (double)v.su);
  bilgiKarti(87, "Su", s, "°C", !v.suVar ? BEYAZ : v.su > 108 ? KIRMIZI : v.su < 60 ? MAVI : BEYAZ);
  strcpy(s, "--.-");
  if (v.akuVar) snprintf(s, sizeof s, "%.1f", (double)v.aku);
  bilgiKarti(146, "Akü", s, "V", v.akuVar && v.aku < 11.8f ? KIRMIZI : BEYAZ);
}

static bool arizaMesgul(const Veri &v) { return v.ariza == OKUNUYOR || v.ariza == SILINIYOR; }

static void donen(float cx, float cy, uint32_t t) {  // bekleme animasyonu
  for (int i = 0; i < 8; i++) {
    const float a = i * 0.7853982f, p = ((i + 8 - (t / 100) % 8) % 8) / 7.0f;
    halka(cx + 16 * cosf(a), cy + 16 * sinf(a), 1.5f, 3, karis(KART2, MAVI, p), 1);
  }
}

static void arizaCiz(const Veri &v, uint32_t t) {
  if (silOnay) {
    kutu(16, 40, 288, 124, 12, KART);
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
      kutu(6, y, 308, SATIR_H - 3, 6, KART);
      kutu(6, y, 5, SATIR_H - 3, 2, kayit ? KIRMIZI : TURUNCU);
      yazi(18, y + (SATIR_H - 3 - KOD.h) / 2, kod, KOD, BEYAZ);
      yazi(84, y + (SATIR_H - 3 - KUCUK.h) / 2, arizaMetni(kod), KUCUK, SOLUK, SOL, 228);
    }
  }
  const bool acik = v.baglanti == HAZIR && !arizaMesgul(v);
  dugme(6, KOCCAN_SILME ? 152 : 308, "Oku", acik ? MAVI : KART2);
  if (KOCCAN_SILME) dugme(162, 152, "Sil", acik && top ? KIRMIZI : KART2);
}

static void bluetoothCiz(const Veri &v, uint32_t t) {
  const bool tarama = v.baglanti == TARANIYOR;
  if ((tarama && !v.cihazSayi) || v.baglanti == BAGLANIYOR) {
    for (int i = 0; i < 3; i++) {  // disari yayilan dalgalar
      const float f = fmodf(t / 2100.0f + i / 3.0f, 1.0f);
      halka(160, 86, 18 + f * 38, 2, MAVI, (1 - f) * 0.9f);
    }
    halka(160, 86, 8.5f, 18, MAVI, 1);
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
      kutu(6, y, 308, SATIR_H - 3, 6, KART);
      bluetooth(20, y + 13, 8, MAVI);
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
    dugme(6, 152, "Yeniden ara", MAVI);
    dugme(162, 152, "Sonraki", KART2);
  } else {
    dugme(6, 308, tarama ? "Aranıyor..." : "Cihaz ara", tarama ? KART2 : MAVI);
  }
}

typedef void (*SatirBas)(int x, int y, int w, const uint16_t *renkler);

static void ciz(const Veri &v, uint32_t t, SatirBas bas) {
  static const char *const AD[] = {"Gösterge", "Arıza", "Bluetooth"};
  static const char *const DURUM[] = {"Bağlanıyor", "Aranıyor", "Cihaz seç", "Kontak yok", "Bağlı"};
  const int top = v.kayitli.adet + v.bekleyen.adet;
  if (listeBas >= (sayfa == ARIZA ? top : v.cihazSayi)) listeBas = 0;
  const Renk dr = v.baglanti == HAZIR ? YESIL : v.baglanti == KONTAK_YOK ? TURUNCU : MAVI;
  const float nabiz = v.baglanti == HAZIR ? 1 : 0.6f + 0.4f * sinf(t / 200.0f);
  char s[8];
  snprintf(s, sizeof s, "%d", top);
  for (S.y = 0; S.y < BOY; S.y++) {
    const uint16_t z = r565(ZEMIN);
    for (int i = 0; i < EN; i++) S.px[i] = z;
    if (S.y < UST) {
      yazi(10, 4, "KOÇCAN", KUCUK, BEYAZ);
      yazi(294, 4, DURUM[v.baglanti], KUCUK, SOLUK, SAG);
      bluetooth(306, 12, 8, karis(ZEMIN, dr, nabiz));
    } else if (S.y < ALT) {
      if (sayfa == GOSTERGE) gostergeCiz(v);
      else if (sayfa == ARIZA) arizaCiz(v, t);
      else bluetoothCiz(v, t);
    } else {
      for (int i = 0; i < SAYFA_SAYI; i++) {
        const int x = 6 + i * 104;
        kutu(x, ALT + 2, 100, 32, 8, i == sayfa ? KART2 : KART);
        if (i == sayfa) kutu(x + 30, ALT + 31, 40, 3, 1.5f, MAVI);
        yazi(x + 50, ALT + 9, AD[i], KUCUK, i == sayfa ? BEYAZ : SOLUK, ORTALA);
      }
      if (top) {  // Ariza sekmesinde kod sayisi
        halka(196, ALT + 17, 4.5f, 9, KIRMIZI, 1);
        yazi(196, ALT + 9, s, KUCUK, BEYAZ, ORTALA);
      }
    }
    bas(0, S.y, EN, S.px);
  }
}

static Istek dokun(int x, int y, const Veri &v) {
  const Istek yok = {YOK, 0};
  if (y >= ALT) { sayfaDegis(x * SAYFA_SAYI / EN); return yok; }
  const bool dug = y >= DUG_Y - 3 && y < ALT, sol = x < 160;
  const bool liste = y >= LISTE_Y && y < LISTE_Y + LISTE_N * SATIR_H;
  if (sayfa == ARIZA) {
    const int top = v.kayitli.adet + v.bekleyen.adet;
    if (silOnay) {
      if (!dug) return yok;
      silOnay = false;
      if (!sol && v.baglanti == HAZIR && !arizaMesgul(v)) return {ARIZA_SIL, 0};
      return yok;
    }
    if (v.baglanti != HAZIR || arizaMesgul(v)) return yok;
    if (dug && (sol || !KOCCAN_SILME)) { listeBas = 0; return {ARIZA_OKU, 0}; }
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
  return yok;
}

}  // namespace arayuz
