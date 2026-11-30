/*
  REFLEKS MAKINESI - Arduino MEGA + 10 Role + 10 Elektromiknatis

  Mantik:
   - Beklerken 10 miknatisin hepsi surekli ACIK (cubuklari tutar).
   - D50 ile D51 birbirine degdigi an oyun baslar.
   - Miknatislar rastgele sirayla, her biri bir kez, ANLIK birakilir
     ve hemen tekrar ACIK konuma doner.
   - 10'u da birakilinca tekrar bekleme moduna doner (hepsi acik).

  BAGLANTILAR
  Role modulleri: VCC -> 5V,  GND -> GND
  Miknatislar:    rolenin COM ve NC bacaklarina (NO bos)
    IN1 -> D22   IN6  -> D27
    IN2 -> D23   IN7  -> D28
    IN3 -> D24   IN8  -> D29
    IN4 -> D25   IN9  -> D30
    IN5 -> D26   IN10 -> D31

  D50 <-> D51 kisa devre -> BASLAT (GND gerekmez, iki pin birbirine)
  D32 <-> D33 kisa devre -> ZOR,  bos = KOLAY
  D34 -> GND  : DURDUR
  D35         : buzzer (istege bagli)

  SERI PORT TEST (Seri Monitor 9600 baud):
    r1..r10 -> o roleyi ac/kapat (ornek: r4)
    t      -> tum roleleri sirayla tek tek test et
    h      -> hepsini kapat (normal bekleme, miknatislar tutar)
    d      -> durum: hangi role cekili
    b      -> oyunu baslat
    x      -> oyun sirasinda durdur
    ?      -> yardim
*/

// ---- Ayarlar ----
#define ROLE_AKTIF_LOW true   // Beklemede roleler cekili duruyorsa false yap.

const int ROLE_SAYISI = 10;
const int rolePin[ROLE_SAYISI] = {22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
const int BASLAT_CIKIS = 50;   // surekli LOW verir
const int BASLAT_PIN   = 51;   // 50 ile kisa devre olunca LOW okur
const int ZOR_CIKIS    = 32;   // surekli LOW verir
const int ZOR_PIN      = 33;   // 32 ile kisa devre olunca ZOR
const int DURDUR_PIN   = 34;
const int BUZZER       = 35;

const unsigned long BIRAKMA_MS = 150;   // miknatisin kapali kalma suresi
const unsigned long TEST_MS    = 500;
const unsigned long BASLAMA_BOSLUK_MS = 2000;   // baslattiktan sonra ilk birakmaya kadar bekleme   // 't' testinde her role cekili kalma suresi

// Iki birakma arasindaki rastgele bekleme (ms)  KOLAY  ZOR
const unsigned long araMin[2] =                 {1500,  300};
const unsigned long araMax[2] =                 {3000,  1200};
const char* zorlukAdi[2] = {"KOLAY", "ZOR"};

bool cekili[ROLE_SAYISI];   // role bobini cekili mi (cekili = miknatis birakti)

// ---- Yardimci ----
void roleCek(int i, bool cek) {
  cekili[i] = cek;
  bool seviye = ROLE_AKTIF_LOW ? !cek : cek;
  digitalWrite(rolePin[i], seviye ? HIGH : LOW);
}

// NC baglanti: miknatis acik = role cekmez
void miknatis(int i, bool acik) { roleCek(i, !acik); }

void tumMiknatislar(bool acik) {
  for (int i = 0; i < ROLE_SAYISI; i++) miknatis(i, acik);
}

bool basili(int pin) { return digitalRead(pin) == LOW; }

bool kararliBasili(int pin) {
  if (!basili(pin)) return false;
  delay(30);
  return basili(pin);
}

void bip(int f, int t) { tone(BUZZER, f, t); }

// Seri porttan bir satir okur (satir sonu olsa da olmasa da calisir)
String komutOku() {
  if (!Serial.available()) return "";
  String s = Serial.readStringUntil('\n');
  s.trim();
  s.toLowerCase();
  return s;
}

// Bekleme suresince durdur pinine ve seri 'x' komutuna bakar.
bool bekleVeKontrol(unsigned long ms) {
  unsigned long t0 = millis();
  while (millis() - t0 < ms) {
    if (kararliBasili(DURDUR_PIN)) return true;
    if (Serial.available() && komutOku() == "x") return true;
  }
  return false;
}

// ---- Oyun ----
void oyna() {
  tumMiknatislar(true);                   // testten kalan cekili role olmasin
  randomSeed(micros());                   // her oyun farkli sira
  int z = basili(ZOR_PIN) ? 1 : 0;        // D32-D33 kisa devre = ZOR, bos = KOLAY
  Serial.print(F("Basladi. Zorluk: ")); Serial.println(zorlukAdi[z]);

  // Tum miknatislari rastgele siraya diz (her biri bir kez)
  int sira[ROLE_SAYISI];
  for (int i = 0; i < ROLE_SAYISI; i++) sira[i] = i;
  for (int i = ROLE_SAYISI - 1; i > 0; i--) {
    int j = random(i + 1);
    int g = sira[i]; sira[i] = sira[j]; sira[j] = g;
  }

  bip(2000, 200);
  if (bekleVeKontrol(BASLAMA_BOSLUK_MS)) {     // 2 saniye bosluk
    Serial.println(F("Durduruldu."));
    tumMiknatislar(true);
    return;
  }
  for (int k = 0; k < ROLE_SAYISI; k++) {
    if (bekleVeKontrol(random(araMin[z], araMax[z] + 1))) {
      Serial.println(F("Durduruldu."));
      break;
    }
    int m = sira[k];
    miknatis(m, false);                   // anlik birak
    Serial.print(F("Birakildi: ")); Serial.println(m + 1);
    delay(BIRAKMA_MS);
    miknatis(m, true);                    // hemen tekrar tut
  }

  tumMiknatislar(true);
  bip(1000, 300);
  Serial.println(F("Bitti. Tekrar icin D50-D51 degdir ya da 'b' yaz."));
}

// ---- Seri test ----
void yardim() {
  Serial.println(F("\n--- KOMUTLAR ---"));
  Serial.println(F("r1..r10: o roleyi ac/kapat (ornek: r4)"));
  Serial.println(F("t     : tum roleleri sirayla test et"));
  Serial.println(F("h     : hepsini kapat (miknatislar tutar)"));
  Serial.println(F("d     : durum"));
  Serial.println(F("b     : oyunu baslat"));
  Serial.println(F("x     : oyunu durdur"));
}

void durum() {
  Serial.print(F("Cekili roleler: "));
  bool hic = true;
  for (int i = 0; i < ROLE_SAYISI; i++) {
    if (cekili[i]) { Serial.print(i + 1); Serial.print(' '); hic = false; }
  }
  if (hic) Serial.print(F("yok (hepsi bekleme konumunda)"));
  Serial.println();
}

// "R4 (D25) CEKTI" gibi yazar
void roleYaz(int i) {
  Serial.print('R'); Serial.print(i + 1);
  Serial.print(F(" (D")); Serial.print(rolePin[i]); Serial.print(F(")"));
  if (cekili[i]) Serial.println(F(" CEKTI (miknatis birakti)"));
  else           Serial.println(F(" BIRAKTI (miknatis tutuyor)"));
}

void siraliTest() {
  Serial.println(F("Sirali test basladi..."));
  tumMiknatislar(true);
  for (int i = 0; i < ROLE_SAYISI; i++) {
    roleCek(i, true);
    roleYaz(i);
    bip(1500, 80);
    delay(TEST_MS);
    roleCek(i, false);
    delay(200);
  }
  Serial.println(F("Test bitti."));
}

void komutIsle(const String& k) {
  if (k.length() == 0) return;

  // "r4" ya da "4" -> 4. roleyi ac/kapat
  String sayi = (k.charAt(0) == 'r') ? k.substring(1) : k;
  int n = sayi.toInt();
  if (n >= 1 && n <= ROLE_SAYISI) {
    roleCek(n - 1, !cekili[n - 1]);
    roleYaz(n - 1);
    return;
  }
  if (k == "t") { siraliTest(); return; }
  if (k == "h") { tumMiknatislar(true); Serial.println(F("Hepsi kapali, miknatislar tutuyor.")); return; }
  if (k == "d") { durum(); return; }
  if (k == "b") { oyna(); return; }
  if (k == "?") { yardim(); return; }
  Serial.print(F("Bilinmeyen komut: ")); Serial.println(k);
  yardim();
}

void setup() {
  tumMiknatislar(true);                   // acilista role cekmesin
  for (int i = 0; i < ROLE_SAYISI; i++) pinMode(rolePin[i], OUTPUT);
  tumMiknatislar(true);                   // hepsi ACIK

  pinMode(BASLAT_CIKIS, OUTPUT);
  digitalWrite(BASLAT_CIKIS, LOW);
  pinMode(BASLAT_PIN, INPUT_PULLUP);
  pinMode(ZOR_CIKIS, OUTPUT);
  digitalWrite(ZOR_CIKIS, LOW);
  pinMode(ZOR_PIN,    INPUT_PULLUP);
  pinMode(DURDUR_PIN, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  Serial.begin(9600);
  Serial.setTimeout(50);
  Serial.println(F("Hazir. Baslatmak icin D50-D51 degdir."));
  yardim();
}

bool serbest = true;   // onceki oyundan beri D50-D51 ayrildi mi

void loop() {
  // Seri port komutlari. Elle cekilen role, komutla kapatilana kadar kalir.
  komutIsle(komutOku());

  if (!basili(BASLAT_PIN)) serbest = true;
  if (serbest && kararliBasili(BASLAT_PIN)) {   // degdigi an basla
    serbest = false;                            // ayrilmadan tekrar baslamasin
    oyna();
  }
}
