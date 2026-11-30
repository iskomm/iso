/*
  REFLEKS MAKINESI - Arduino MEGA + 10 Role + 10 Elektromiknatis

  Mantik:
   - Beklerken 10 miknatisin hepsi surekli ACIK (cubuklari tutar).
   - D10 -> GND kisa devre edilince oyun baslar.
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

  Kisa devre pinleri (pin -> GND):
    D10 -> BASLAT
    D11 -> ORTA zorluk   (baslatirken GND'de ise)
    D12 -> ZOR zorluk    (baslatirken GND'de ise)
    D11 ve D12 bos       -> KOLAY
    A5  -> oyunu durdur, hepsi tekrar acik
  D13 -> buzzer (istege bagli)
*/

// ---- Ayarlar ----
#define ROLE_AKTIF_LOW true   // Cogu role modulu LOW ile ceker. Ters calisirsa false yap.
// Miknatislar rolenin NC (normalde kapali) kontagina bagli:
//   role CEKMEZ -> miknatis ACIK (bekleme, akim harcamaz)
//   role CEKER  -> miknatis BIRAKIR

const int ROLE_SAYISI = 10;
const int rolePin[ROLE_SAYISI] = {22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
const int BASLAT_PIN = 10;
const int ORTA_PIN   = 11;
const int ZOR_PIN    = 12;
const int DURDUR_PIN = A5;
const int BUZZER     = 13;

const unsigned long BIRAKMA_MS = 150;   // miknatisin kapali kaldigi sure (cubuk dussun diye)

// Iki birakma arasindaki rastgele bekleme (ms)    KOLAY  ORTA   ZOR
const unsigned long araMin[3] =                   {1500,  800,   300};
const unsigned long araMax[3] =                   {3000,  2000,  1200};
const char* zorlukAdi[3] = {"KOLAY", "ORTA", "ZOR"};

// ---- Yardimci ----
void miknatis(int i, bool acik) {
  bool bobin = !acik;                          // NC: miknatis acik = role bobini kapali
  bool seviye = ROLE_AKTIF_LOW ? !bobin : bobin;
  digitalWrite(rolePin[i], seviye ? HIGH : LOW);
}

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

// Bekleme suresince durdur pinine bakar. Durdurulursa true doner.
bool bekleVeKontrol(unsigned long ms) {
  unsigned long t0 = millis();
  while (millis() - t0 < ms) {
    if (kararliBasili(DURDUR_PIN)) return true;
  }
  return false;
}

// ---- Oyun ----
void oyna() {
  int z = 0;                                   // KOLAY
  if (basili(ORTA_PIN)) z = 1;
  if (basili(ZOR_PIN))  z = 2;
  Serial.print(F("Basladi. Zorluk: ")); Serial.println(zorlukAdi[z]);

  // Tum miknatislari rastgele siraya diz (her biri bir kez)
  int sira[ROLE_SAYISI];
  for (int i = 0; i < ROLE_SAYISI; i++) sira[i] = i;
  for (int i = ROLE_SAYISI - 1; i > 0; i--) {
    int j = random(i + 1);
    int g = sira[i]; sira[i] = sira[j]; sira[j] = g;
  }

  bip(2000, 200);
  for (int k = 0; k < ROLE_SAYISI; k++) {
    if (bekleVeKontrol(random(araMin[z], araMax[z] + 1))) {
      Serial.println(F("Durduruldu."));
      break;
    }
    int m = sira[k];
    miknatis(m, false);                        // anlik birak
    Serial.print(F("Birakildi: ")); Serial.println(m + 1);
    delay(BIRAKMA_MS);
    miknatis(m, true);                         // hemen eski konuma (acik)
  }

  tumMiknatislar(true);
  bip(1000, 300);
  Serial.println(F("Bitti. Cubuklari yerine tak, tekrar baslatmak icin D10."));
}

void setup() {
  tumMiknatislar(true);                        // once seviyeyi yaz: acilista role cekmesin
  for (int i = 0; i < ROLE_SAYISI; i++) pinMode(rolePin[i], OUTPUT);
  tumMiknatislar(true);                        // acilista hepsi ACIK

  pinMode(BASLAT_PIN, INPUT_PULLUP);
  pinMode(ORTA_PIN,   INPUT_PULLUP);
  pinMode(ZOR_PIN,    INPUT_PULLUP);
  pinMode(DURDUR_PIN, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  Serial.begin(9600);
  randomSeed(analogRead(A8) ^ (analogRead(A9) << 3) ^ micros());  // A8/A9 bos kalsin
  Serial.println(F("REFLEKS MAKINESI hazir. Baslatmak icin D10 -> GND"));
}

void loop() {
  tumMiknatislar(true);                        // bekleme: hepsi surekli acik
  if (kararliBasili(BASLAT_PIN)) {
    while (basili(BASLAT_PIN)) {}              // D10 birakilana kadar bekle
    randomSeed(micros());                      // her oyun farkli sira
    oyna();
  }
}
