// REFLEKS MAKINESI - MEGA + 10 Role (miknatislar NC bacakta)
// Roleler D22-D31 | BASLAT: D50-D51 | ZOR: D32-D33 | DURDUR: D34-GND | Buzzer: D35
// Seri (9600): r1..r10 ac/kapat, t test, h hepsini kapat, d durum, b baslat, x durdur

#define ROLE_AKTIF_LOW true

const int ROLE_SAYISI = 10;
const int rolePin[ROLE_SAYISI] = {22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
const int BASLAT_CIKIS = 50;
const int BASLAT_PIN   = 51;
const int ZOR_CIKIS    = 32;
const int ZOR_PIN      = 33;
const int DURDUR_PIN   = 34;
const int BUZZER       = 35;

const unsigned long BIRAKMA_MS = 150;
const unsigned long TEST_MS    = 500;
const unsigned long BASLAMA_BOSLUK_MS = 2000;
const unsigned long araMin[2] = {1500, 300};
const unsigned long araMax[2] = {3000, 1200};
const char* zorlukAdi[2] = {"KOLAY", "ZOR"};

bool cekili[ROLE_SAYISI];
int oncekiSira[ROLE_SAYISI];
bool ilkOyun = true;

void roleCek(int i, bool cek) {
  cekili[i] = cek;
  bool seviye = ROLE_AKTIF_LOW ? !cek : cek;
  digitalWrite(rolePin[i], seviye ? HIGH : LOW);
}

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

// Bos analog pinlerden gurultu toplayarak rastgele tohum
unsigned long rastgeleTohum() {
  unsigned long t = micros();
  for (int i = 0; i < 32; i++) {
    t = (t << 1) ^ analogRead(A0 + (i % 8)) ^ micros();
  }
  return t;
}

// Yeni rastgele sira: onceki oyunla AYNI YERDE hicbir role olmaz
void yeniSira(int sira[]) {
  for (int deneme = 0; deneme < 1000; deneme++) {
    for (int i = 0; i < ROLE_SAYISI; i++) sira[i] = i;
    for (int i = ROLE_SAYISI - 1; i > 0; i--) {
      int j = random(i + 1);
      int g = sira[i]; sira[i] = sira[j]; sira[j] = g;
    }
    if (ilkOyun) break;
    bool farkli = true;
    for (int i = 0; i < ROLE_SAYISI; i++) {
      if (sira[i] == oncekiSira[i]) { farkli = false; break; }
    }
    if (farkli) break;
  }
  for (int i = 0; i < ROLE_SAYISI; i++) oncekiSira[i] = sira[i];
  ilkOyun = false;
}

String komutOku() {
  if (!Serial.available()) return "";
  String s = Serial.readStringUntil('\n');
  s.trim();
  s.toLowerCase();
  return s;
}

bool bekleVeKontrol(unsigned long ms) {
  unsigned long t0 = millis();
  while (millis() - t0 < ms) {
    if (kararliBasili(DURDUR_PIN)) return true;
    if (Serial.available() && komutOku() == "x") return true;
  }
  return false;
}

void oyna() {
  tumMiknatislar(true);
  randomSeed(rastgeleTohum());
  int z = basili(ZOR_PIN) ? 1 : 0;
  Serial.print(F("Basladi. Zorluk: ")); Serial.println(zorlukAdi[z]);

  int sira[ROLE_SAYISI];
  yeniSira(sira);
  Serial.print(F("Sira: "));
  for (int i = 0; i < ROLE_SAYISI; i++) { Serial.print('R'); Serial.print(sira[i] + 1); Serial.print(' '); }
  Serial.println();

  bip(2000, 200);
  if (bekleVeKontrol(BASLAMA_BOSLUK_MS)) {
    Serial.println(F("Durduruldu."));
    tumMiknatislar(true);
    return;
  }
  for (int k = 0; k < ROLE_SAYISI; k++) {
    z = basili(ZOR_PIN) ? 1 : 0;          // oyun sirasinda da degistirilebilir
    if (bekleVeKontrol(random(araMin[z], araMax[z] + 1))) {
      Serial.println(F("Durduruldu."));
      break;
    }
    int m = sira[k];
    miknatis(m, false);
    Serial.print(F("Birakildi: R")); Serial.println(m + 1);
    delay(BIRAKMA_MS);
    miknatis(m, true);
  }

  tumMiknatislar(true);
  bip(1000, 300);
  Serial.println(F("Bitti."));
}

void yardim() {
  Serial.println(F("r1..r10=ac/kapat (ornek r4) t=test h=hepsini kapat d=durum b=baslat x=durdur"));
}

void durum() {
  Serial.print(F("Cekili: "));
  bool hic = true;
  for (int i = 0; i < ROLE_SAYISI; i++) {
    if (cekili[i]) { Serial.print('R'); Serial.print(i + 1); Serial.print(' '); hic = false; }
  }
  if (hic) Serial.print(F("yok"));
  Serial.println();
}

void roleYaz(int i) {
  Serial.print('R'); Serial.print(i + 1);
  Serial.print(F(" (D")); Serial.print(rolePin[i]); Serial.print(F(")"));
  if (cekili[i]) Serial.println(F(" CEKTI"));
  else           Serial.println(F(" BIRAKTI"));
}

void siraliTest() {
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
  String sayi = (k.charAt(0) == 'r') ? k.substring(1) : k;
  int n = sayi.toInt();
  if (n >= 1 && n <= ROLE_SAYISI) {
    roleCek(n - 1, !cekili[n - 1]);
    roleYaz(n - 1);
    return;
  }
  if (k == "t") { siraliTest(); return; }
  if (k == "h") { tumMiknatislar(true); Serial.println(F("Hepsi kapali.")); return; }
  if (k == "d") { durum(); return; }
  if (k == "b") { oyna(); return; }
  yardim();
}

void setup() {
  tumMiknatislar(true);
  for (int i = 0; i < ROLE_SAYISI; i++) pinMode(rolePin[i], OUTPUT);
  tumMiknatislar(true);

  pinMode(BASLAT_CIKIS, OUTPUT);
  digitalWrite(BASLAT_CIKIS, LOW);
  pinMode(BASLAT_PIN, INPUT_PULLUP);
  pinMode(ZOR_CIKIS, OUTPUT);
  digitalWrite(ZOR_CIKIS, LOW);
  pinMode(ZOR_PIN, INPUT_PULLUP);
  pinMode(DURDUR_PIN, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  Serial.begin(9600);
  Serial.setTimeout(50);
  Serial.println(F("Hazir."));
  yardim();
}

bool serbest = true;
int sonZorluk = -1;

// D32-D33 kisa devre olunca / ayrilinca ekrana yaz ve bip
void zorlukKontrol() {
  int z = basili(ZOR_PIN) ? 1 : 0;
  if (z != sonZorluk) {
    delay(30);
    z = basili(ZOR_PIN) ? 1 : 0;
    if (z != sonZorluk) {
      sonZorluk = z;
      Serial.print(F("Zorluk: ")); Serial.println(zorlukAdi[z]);
      if (z == 1) { bip(2500, 100); delay(150); bip(2500, 100); }
      else        { bip(1200, 150); }
    }
  }
}

void loop() {
  komutIsle(komutOku());
  zorlukKontrol();
  if (!basili(BASLAT_PIN)) serbest = true;
  if (serbest && kararliBasili(BASLAT_PIN)) {
    serbest = false;
    oyna();
  }
}
