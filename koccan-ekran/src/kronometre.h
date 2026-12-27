// 0-100 km/h olcumu. OBD hizi tam sayi ve seyrek geldigi icin kalkis ve gecis anlari
// iki okuma arasinda oranlanarak bulunur.
#pragma once
#include <stdint.h>

namespace krono {

enum Durum { DURMALI, HAZIR, KOSU, BITTI };

struct Kronometre {
  Durum durum;
  float baslangic;        // ms
  float sure50, sure100;  // sn, 0: yok
  float ornekHizi;        // saniyedeki okuma
  float oncekiV, oncekiT, sifirT, tepe;
  bool oncekiVar, kalkisKesin;

  // Yeni hiz okumasi (km/h, ms). 0-100 tamamlaninca true doner.
  bool ekle(float v, float t) {
    const float dt = oncekiVar ? t - oncekiT : 0;
    const bool kopuk = !oncekiVar || dt <= 0 || dt > 1000;
    bool tamam = false;
    if (!kopuk) ornekHizi = ornekHizi > 0 ? ornekHizi * 0.9f + 100.0f / dt : 1000.0f / dt;
    if (v <= 0) {
      durum = durum == BITTI && oncekiV > 0 ? BITTI : HAZIR;
      sifirT = t;
    } else if (durum == HAZIR && kopuk) {
      durum = DURMALI;  // kalkis ani kacti
    } else if (durum == HAZIR) {
      durum = KOSU;
      tepe = v;
      sure50 = sure100 = 0;
      baslangic = (sifirT + t) / 2;
      kalkisKesin = false;
    } else if (durum == KOSU) {
      if (kopuk || v < tepe - 5 || t - baslangic > 60000) {
        durum = DURMALI;  // veri koptu, gaz kesildi ya da cok uzadi
      } else {
        if (!kalkisKesin && v > oncekiV) {  // ilk ivmeden geriye giderek kalkis anini bul
          const float b = oncekiT - oncekiV * dt / (v - oncekiV);
          baslangic = b < sifirT ? sifirT : b;
          kalkisKesin = true;
        }
        if (v > tepe) tepe = v;
        if (!sure50 && v >= 50) sure50 = gecis(50, v, t);
        if (v >= 100) {
          sure100 = gecis(100, v, t);
          durum = BITTI;
          tamam = true;
        }
      }
    }
    oncekiV = v;
    oncekiT = t;
    oncekiVar = true;
    return tamam;
  }

  // Olcum birakildi (sayfa degisti, baglanti koptu); son sonuc ekranda kalir
  void birak() {
    if (durum != BITTI) durum = DURMALI;
    oncekiVar = false;
    ornekHizi = 0;
  }

  float gecis(float hedef, float v, float t) const {
    const float an = v > oncekiV ? oncekiT + (hedef - oncekiV) / (v - oncekiV) * (t - oncekiT) : t;
    return (an - baslangic) / 1000.0f;
  }
};

}  // namespace krono
