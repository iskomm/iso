# KOÇ ELEKTRONİK — ESP32 24-bit Multimetre (v2)

Dükkan için 2 problu, Fluke düzeninde çalışan hassas bir multimetre. Kırmızı probu **VΩ** soketine
tak, modu seç; aynı problar voltmetre, ohmmetre, süreklilik, diyot test ve kapasitemetre olur.
Akım ölçerken kırmızı prob **A** soketine geçer.

> ⚠️ **GÜVENLİK:** Yalnızca düşük gerilimli DC devreler için (en fazla 30 V).
> **Şebekeye (220 V) kesinlikle bağlamayın.** Bu cihazın Fluke gibi CAT III/IV güvenlik sınıfı yoktur.
> Direnç, diyot ve kapasite ölçmeden önce devrenin enerjisini kesin, kondansatörleri boşaltın.

## Klasör

| Dosya | Ne işe yarar |
|---|---|
| `multimetre.ino` | ESP32 yazılımı (Arduino IDE) |
| `sema/multimetre_easyeda.zip` | **EasyEDA'ya içe aktarılacak şema projesi** |
| `sema/multimetre_sema.pdf` | Şemanın PDF hâli (yazdırmak için) |
| `sema/malzeme_listesi.csv` | Malzeme listesi |
| `sema/sema_uret.py` | Şemayı yeniden üreten betik (`python3 sema_uret.py`) |

## Şemayı EasyEDA'da açmak

1. **EasyEDA Pro**'yu aç (masaüstü ya da pro.easyeda.com).
2. **Dosya → İçe Aktar → KiCad** menüsüne gir ve `sema/multimetre_easyeda.zip` dosyasını seç.
3. Şema tek sayfadır. Tüm bağlantılar **net etiketleriyle** yapıldığı için parçaları taşıyabilirsin, bağlantı bozulmaz.
4. PCB'ye geçmeden önce her parçaya kılıf (footprint) ata. Kılıflar boş bırakıldı, LCSC'den istediğin kılıfı seçebilirsin.

> EasyEDA **Standart** sürümü yeni KiCad formatını açmayabilir. O durumda EasyEDA Pro'yu kullan (ücretsiz).

## Ölçüm özellikleri (hedef değerler, kalibrasyondan sonra)

| Mod | Aralık | Not |
|---|---|---|
| DC Gerilim | 0 – 30 V | 10.5 MΩ giriş, 24-bit ADC, 50/60 Hz bastırma (Hassas modda) |
| Direnç | ~0.1 Ω – 20 MΩ | 4 kademe otomatik (1k/10k/100k/1M referans), oransal ölçüm |
| Süreklilik | eşik 30 Ω (ayarlanır) | ~1 ms tepki, sesli |
| Diyot | 0 – ~3 V | ~2.5 mA test akımı, LED'ler de yanar |
| Kapasite | ~100 pF – ~2000 µF | RC zamanlama, mikrosaniye zamanlayıcı |
| Akım (A soketi) | 0 – 800 mA | INA226, 1 A sigorta |

Gerçekçi hassasiyet DC gerilimde yaklaşık **±%0.05–0.1**, dirençte **±%0.1–0.2** ve kapasitede **±%1–2** civarında.
Bu değerler kullandığın direnç toleransına ve kalibrasyon referansının kalitesine bağlıdır. Fluke 87V DC'de ±%0.05 verir.

**Hızlı / Hassas:** MOD butonuna uzun bas.
- **Hızlı:** 2000 SPS ölçüm, ekran saniyede 14 kez güncellenir.
- **Hassas:** 20 SPS ölçüm ve 50/60 Hz şebeke paraziti bastırma.

## Bağlantı özeti (ESP32 DevKit V1)

| ESP32 | Bağlantı |
|---|---|
| D21 / D22 | I2C SDA / SCL → INA226, OLED |
| D18 / D19 / D23 / D5 | SPI SCK / MISO / MOSI / CS → ADS1220 |
| D35 | ADS1220 DRDY |
| D34 | TLV3201 çıkışı (kapasite zamanlama) |
| D26 | Röle sürücü (Q2 üzerinden K1) |
| D25 | Buzzer sürücü (Q1 üzerinden) |
| D32 / D33 | MOD / TUT butonları (GND'ye) |
| D13 / RX2(16) / TX2(17) / D27 | Rref 1k / 10k / 100k / 1M |

Çalışma prensibi:

- **Gerilim:** VΩ → 10M/510k bölücü → OPA2333 tampon → ADS1220 AIN0. Bu modda röle açıktır ve ölçüm kaynağı girişten tamamen ayrılır.
- **Direnç, diyot ve kapasite:** Röle VΩ'yü R_NODE'a bağlar. ESP32 bir referans direnci üzerinden 3.3 V uygular ve R_NODE gerilimi AVDD referansıyla ölçülür. Ölçüm oransal olduğu için besleme dalgalanması sonucu etkilemez. Girişe paralel 10.5 MΩ bölücünün etkisi yazılımda düzeltilir.
- **Dış gerilim koruması:** Röle kapanmadan önce ve ölçüm sırasında probdaki gerilim kontrol edilir. Gerilim varsa röle bırakılır, ekranda "GERILIM VAR!" yazar ve buzzer öter.
- **Kapasite:** Kondansatör önce boşaltılır, sonra Rref üzerinden şarj edilir. Gerilimin VDD/2'ye ulaşma süresi TLV3201 ve µs zamanlayıcıyla ölçülür.

## Yazılımı yüklemek

1. Arduino IDE'de **ESP32** kart paketini kur, kart olarak **ESP32 Dev Module** seç.
2. Kütüphane Yöneticisi'nden **Adafruit SSD1306** ve **Adafruit GFX Library** kütüphanelerini kur.
3. `multimetre.ino` dosyasını yükle.
4. Telefonla `KOC-Multimetre` Wi-Fi ağına bağlan (şifre `koc12345`) ve **http://192.168.4.1** adresini aç. Ölçüm ekranı telefonda da görünür, modu oradan da seçebilirsin.

**Butonlar**

| Buton | Kısa basış | Uzun basış |
|---|---|---|
| MOD | Sonraki mod | Hızlı / Hassas |
| TUT | Değeri dondur (HOLD) | Bağıl ölçüm (REL, prob direncini sıfırlar) |

## Kalibrasyon (Seri Monitör, 115200 baud)

İyi bir referansla (örneğin kalibre edilmiş bir multimetre ya da %0.01 direnç) bir kez yapılır. Değerler ESP32'nin hafızasına kaydedilir.

| Komut | Yapılacak |
|---|---|
| `sifirv` | Probları birbirine değdir |
| `kalv 10.000` | Problara bilinen 10 V uygula, gerçek değeri yaz |
| `kalr 0 1000.0` | 1k kademesi: bilinen ~1 kΩ direnç bağla, gerçek değerini yaz |
| `kalr 1 10000` / `kalr 2 100000` / `kalr 3 1000000` | Diğer kademeler için aynı işlem |
| `sifirc` | Problar açıkken kablo kapasitesini sıfırla |
| `kalc 1.000e-6` | Bilinen kondansatör (film, %1) ile kazanç kalibrasyonu |
| `sifiri` / `kali 0.5` | A soketi boşken akım sıfırı / bilinen akımla kazanç |
| `esik 30` | Süreklilik eşiğini ayarla (Ω) |
| `goster` / `fabrika` | Kalibrasyonu göster / sıfırla |
