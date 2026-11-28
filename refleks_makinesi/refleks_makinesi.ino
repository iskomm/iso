/*
  REFLEKS MAKINESI - Arduino Nano + 8 Kanal Role

  Mantik:
   - Rastgele bir role acilir (lamba yanar).
   - Oyuncu o roleye ait "vurus" pinini GND'ye kisa devre eder (buton / temas).
   - Dogru pin -> puan, yanlis pin ya da sure dolarsa -> kacirma.
   - Zorluk arttikca role acik kalma suresi kisalir.

  BAGLANTILAR
  -----------------------------------------------
  Role modulu:   VCC -> 5V,  GND -> GND
    IN1 -> D2    IN5 -> D6
    IN2 -> D3    IN6 -> D7
    IN3 -> D4    IN7 -> D8
    IN4 -> D5    IN8 -> D9

  Vurus pinleri (pin ile GND kisa devre = basildi, direnc gerekmez):
    Vurus 1 -> D10   Vurus 5 -> A1
    Vurus 2 -> D11   Vurus 6 -> A2
    Vurus 3 -> D12   Vurus 7 -> A3
    Vurus 4 -> A0    Vurus 8 -> A4

  Kontrol:
    A5  -> GND kisa devre = oyunu durdur / ana menuye don
    D13 -> (istege bagli) buzzer + , buzzer - -> GND

  OYUNU BASLATMA:
    Bekleme modunda tum roleler sabit ACIK kalir, hicbir sey degismez.
    Sadece D10 -> GND kisa devre edilince oyun baslar.
    Zorluk asagidaki ZORLUK ayarindan secilir.

  Skor Seri Monitor'de (9600 baud) yazilir; oyun sonunda roleler
  puan kadar (en fazla 8 role) yanarak skoru da gosterir.
*/

// ---- Ayarlar ----
#define ROLE_AKTIF_LOW   true    // Cogu role modulu LOW ile cekir. Ters calisirsa false yap.
const unsigned long OYUN_SURESI_MS = 30000;   // Bir oyun 30 saniye
const int ZORLUK = 0;    // 0=KOLAY  1=ORTA  2=ZOR  3=COK ZOR  (degistirip tekrar yukle)
const int BUZZER = 13;

const int rolePin[8]  = {2, 3, 4, 5, 6, 7, 8, 9};
const int vurusPin[8] = {10, 11, 12, A0, A1, A2, A3, A4};
const int DURDUR_PIN  = A5;

// Zorluk: role acik kalma suresi (ms) ve iki hedef arasi bekleme (ms)
const char* zorlukAdi[4]       = {"KOLAY", "ORTA", "ZOR", "COK ZOR"};
const unsigned long hedefSure[4] = {2000, 1200, 750, 900};
const unsigned long araMin[4]    = {400, 250, 150, 100};
const unsigned long araMax[4]    = {1200, 800, 500, 300};

// ---- Yardimci fonksiyonlar ----
void roleYaz(int i, bool acik) {
  bool seviye = ROLE_AKTIF_LOW ? !acik : acik;
  digitalWrite(rolePin[i], seviye ? HIGH : LOW);
}

void tumRoleler(bool acik) {
  for (int i = 0; i < 8; i++) roleYaz(i, acik);
}

bool basili(int pin) { return digitalRead(pin) == LOW; }

// Basili olan vurus pinini dondurur, yoksa -1
int hangiVurus() {
  for (int i = 0; i < 8; i++) {
    if (basili(vurusPin[i])) {
      delay(15);                       // parazit / ark icin kisa dogrulama
      if (basili(vurusPin[i])) return i;
    }
  }
  return -1;
}

void hepsiBirakilanaKadarBekle() {
  unsigned long t = millis();
  while (millis() - t < 50) {          // 50 ms boyunca hic temas olmamali
    if (hangiVurus() != -1) t = millis();
  }
}

void bip(int frekans, int sure) {
  tone(BUZZER, frekans, sure);
}

bool durduruldu() { return basili(DURDUR_PIN); }

// ---- Oyun ----
// Bekleme modu: tum roleler sabit ACIK kalir, sadece D10 -> GND oyunu baslatir.
int zorlukSec() {
  Serial.println(F("\nBekleniyor: baslatmak icin D10'u GND'ye cek"));
  hepsiBirakilanaKadarBekle();        // oyun bitince temas varsa yanlislikla baslamasin
  tumRoleler(true);
  while (true) {
    if (basili(vurusPin[0])) {
      delay(30);
      if (basili(vurusPin[0])) {
        tumRoleler(false);
        hepsiBirakilanaKadarBekle();
        return ZORLUK;
      }
    }
  }
}

void geriSayim() {
  for (int k = 3; k > 0; k--) {
    Serial.println(k);
    tumRoleler(true);  bip(1000, 150); delay(300);
    tumRoleler(false); delay(700);
  }
  bip(2000, 300);
  Serial.println(F("BASLA!"));
}

void skorGoster(int puan, int kacan) {
  Serial.print(F("\n=== OYUN BITTI ===  Puan: "));
  Serial.print(puan);
  Serial.print(F("   Kacan/Yanlis: "));
  Serial.println(kacan);

  for (int k = 0; k < 3; k++) {        // bitis flasi
    tumRoleler(true);  delay(200);
    tumRoleler(false); delay(200);
  }
  // Puani roleyle goster: her 5 puan = 1 role (en fazla 8)
  int adet = min(8, (puan + 4) / 5);
  for (int i = 0; i < adet; i++) { roleYaz(i, true); bip(1500, 80); delay(250); }
  delay(3000);
  tumRoleler(false);
}

void oyna(int z) {
  Serial.print(F("Zorluk: ")); Serial.println(zorlukAdi[z]);
  geriSayim();

  int puan = 0, kacan = 0, onceki = -1;
  unsigned long sure = hedefSure[z];
  unsigned long oyunBasi = millis();

  while (millis() - oyunBasi < OYUN_SURESI_MS) {
    if (durduruldu()) { Serial.println(F("Durduruldu.")); break; }

    // Hedefler arasi rastgele bekleme (bu sirada erken basmak = ceza)
    unsigned long bekle = random(araMin[z], araMax[z]);
    unsigned long t0 = millis();
    bool erken = false;
    while (millis() - t0 < bekle) {
      if (hangiVurus() != -1) { erken = true; break; }
    }
    if (erken) {
      kacan++; bip(200, 200);
      Serial.println(F("Erken basti! -1"));
      hepsiBirakilanaKadarBekle();
      continue;
    }

    // Ayni role ust uste gelmesin
    int hedef;
    do { hedef = random(8); } while (hedef == onceki);
    onceki = hedef;

    roleYaz(hedef, true);
    unsigned long acilis = millis();
    int vurulan = -1;
    while (millis() - acilis < sure) {
      vurulan = hangiVurus();
      if (vurulan != -1) break;
    }
    unsigned long tepki = millis() - acilis;
    roleYaz(hedef, false);

    if (vurulan == hedef) {
      puan++;
      bip(1800, 60);
      Serial.print(F("Isabet! Role ")); Serial.print(hedef + 1);
      Serial.print(F("  tepki: ")); Serial.print(tepki);
      Serial.print(F(" ms  Puan: ")); Serial.println(puan);
      if (z == 3 && sure > 350) sure -= 30;        // COK ZOR: giderek hizlanir
    } else if (vurulan == -1) {
      kacan++; bip(300, 150);
      Serial.print(F("Kacti! Role ")); Serial.println(hedef + 1);
    } else {
      kacan++; bip(200, 250);
      Serial.print(F("Yanlis! Hedef ")); Serial.print(hedef + 1);
      Serial.print(F(", basilan ")); Serial.println(vurulan + 1);
    }
    hepsiBirakilanaKadarBekle();
  }
  skorGoster(puan, kacan);
}

void setup() {
  for (int i = 0; i < 8; i++) {
    pinMode(rolePin[i], OUTPUT);
    roleYaz(i, false);                 // acilista tum roleler KAPALI
    pinMode(vurusPin[i], INPUT_PULLUP);
  }
  pinMode(DURDUR_PIN, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  Serial.begin(9600);
  randomSeed(analogRead(A6) ^ (analogRead(A7) << 3) ^ micros());  // A6/A7 bos birak
  Serial.println(F("REFLEKS MAKINESI hazir."));
}

void loop() {
  int z = zorlukSec();
  oyna(z);
}
