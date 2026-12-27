// Sik gorulen genel (SAE J2012) ariza kodlarinin kisa aciklamalari
#pragma once
#include <string.h>

struct ArizaMetin { const char *kod, *metin; };
static const ArizaMetin ARIZALAR[] = {
    {"P0010", "Emme kam ayar valfi devresi"}, {"P0011", "Emme kamı fazla avansta"},
    {"P0016", "Krank-kam uyumsuz (sıra 1)"}, {"P0030", "Lambda 1 ısıtıcı devresi"},
    {"P0036", "Lambda 2 ısıtıcı devresi"}, {"P0068", "MAP/MAF ile gaz uyumsuz"},
    {"P0087", "Yakıt basıncı çok düşük"}, {"P0088", "Yakıt basıncı çok yüksek"},
    {"P0100", "Hava debimetre devresi"}, {"P0101", "Hava debimetre değer aralığı"},
    {"P0102", "Hava debimetre sinyali düşük"}, {"P0103", "Hava debimetre sinyali yüksek"},
    {"P0106", "MAP sensörü değer aralığı"}, {"P0107", "MAP sensörü sinyali düşük"},
    {"P0108", "MAP sensörü sinyali yüksek"}, {"P0112", "Emme ısı sinyali düşük"},
    {"P0113", "Emme ısı sinyali yüksek"}, {"P0116", "Su sıcaklığı değer aralığı"},
    {"P0117", "Su sıcaklığı sinyali düşük"}, {"P0118", "Su sıcaklığı sinyali yüksek"},
    {"P0121", "Gaz kelebeği konumu aralığı"}, {"P0122", "Gaz kelebeği sinyali düşük"},
    {"P0123", "Gaz kelebeği sinyali yüksek"}, {"P0128", "Termostat: motor ısınmıyor"},
    {"P0130", "Lambda 1 sensör devresi"}, {"P0131", "Lambda 1 voltajı düşük"},
    {"P0132", "Lambda 1 voltajı yüksek"}, {"P0133", "Lambda 1 yavaş tepki"},
    {"P0134", "Lambda 1 sinyal yok"}, {"P0135", "Lambda 1 ısıtıcı arızası"},
    {"P0136", "Lambda 2 sensör devresi"}, {"P0137", "Lambda 2 voltajı düşük"},
    {"P0138", "Lambda 2 voltajı yüksek"}, {"P0140", "Lambda 2 sinyal yok"},
    {"P0141", "Lambda 2 ısıtıcı arızası"}, {"P0171", "Karışım fakir (sıra 1)"},
    {"P0172", "Karışım zengin (sıra 1)"}, {"P0174", "Karışım fakir (sıra 2)"},
    {"P0175", "Karışım zengin (sıra 2)"}, {"P0201", "Enjektör 1 devresi"},
    {"P0202", "Enjektör 2 devresi"}, {"P0203", "Enjektör 3 devresi"},
    {"P0204", "Enjektör 4 devresi"}, {"P0234", "Turbo aşırı basınç"},
    {"P0236", "Turbo basınç sensörü aralığı"}, {"P0243", "Wastegate valfi A devresi"},
    {"P0299", "Turbo basıncı düşük"}, {"P0300", "Rastgele ateşleme hatası"},
    {"P0301", "Silindir 1 ateşleme hatası"}, {"P0302", "Silindir 2 ateşleme hatası"},
    {"P0303", "Silindir 3 ateşleme hatası"}, {"P0304", "Silindir 4 ateşleme hatası"},
    {"P0305", "Silindir 5 ateşleme hatası"}, {"P0306", "Silindir 6 ateşleme hatası"},
    {"P0325", "Vuruntu sensörü 1 devresi"}, {"P0335", "Krank sensörü devresi"},
    {"P0336", "Krank sensörü değer aralığı"}, {"P0340", "Kam sensörü devresi"},
    {"P0341", "Kam sensörü değer aralığı"}, {"P0351", "Bobin A devresi"},
    {"P0352", "Bobin B devresi"}, {"P0353", "Bobin C devresi"}, {"P0354", "Bobin D devresi"},
    {"P0380", "Kızdırma bujisi devresi A"}, {"P0400", "EGR akış arızası"},
    {"P0401", "EGR akışı yetersiz"}, {"P0402", "EGR akışı fazla"},
    {"P0403", "EGR kontrol devresi"}, {"P0411", "İkincil hava akışı hatalı"},
    {"P0420", "Katalizör verimi düşük"}, {"P0430", "Katalizör 2 verimi düşük"},
    {"P0440", "Yakıt buharı sistemi arızası"}, {"P0441", "Buhar tahliye akışı hatalı"},
    {"P0442", "Buhar sistemi küçük kaçak"}, {"P0443", "Buhar tahliye valfi devresi"},
    {"P0455", "Buhar sistemi büyük kaçak"}, {"P0500", "Hız sensörü arızası"},
    {"P0505", "Rölanti kontrol sistemi"}, {"P0506", "Rölanti devri düşük"},
    {"P0507", "Rölanti devri yüksek"}, {"P0560", "Sistem voltajı arızası"},
    {"P0562", "Sistem voltajı düşük"}, {"P0563", "Sistem voltajı yüksek"},
    {"P0601", "Motor beyni bellek hatası"}, {"P0606", "Motor beyni işlemci hatası"},
    {"P0700", "Şanzıman sistemi arızası"}, {"P2002", "Partikül filtresi verimi düşük"},
    {"P2015", "Emme klape konum aralığı"}, {"P2187", "Rölantide karışım fakir"},
    {"P2188", "Rölantide karışım zengin"}, {"P2263", "Turbo performans arızası"},
    {"U0100", "Motor beyniyle iletişim yok"}, {"U0101", "Şanzımanla iletişim yok"},
    {"U0121", "ABS ile iletişim yok"},
};
static const int ARIZA_SAYI = sizeof ARIZALAR / sizeof ARIZALAR[0];

static const char *arizaMetni(const char *kod) {
  for (int i = 0; i < ARIZA_SAYI; i++)
    if (!strcmp(ARIZALAR[i].kod, kod)) return ARIZALAR[i].metin;
  if (kod[1] == '1') return "Üreticiye özel kod";
  return "Açıklaması listede yok";
}
