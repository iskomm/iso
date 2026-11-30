/*
  REFLEKS MAKINESI - Arduino MEGA + 10 Role + 10 Elektromiknatis

  Mantik:
   - Beklerken 10 miknatisin hepsi surekli ACIK (cubuklari tutar).
   - D50 ile D51 kisa devre edilince oyun baslar.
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
    D50 <-> D51 kisa devre -> BASLAT (GND gerekmez, iki pin birbirine)
    D33 -> ZORLUK: GND'ye kisa devre = ZOR, bos = KOLAY
    D34 -> DURDUR butonu (hepsi tekrar acik)
  D35 -> buzzer (istege bagli)
  Butonlarin bir bacagi pine, diger bacagi GND'ye.
*/

// ---- Ayarlar ----
#define ROLE_AKTIF_LOW true   // Cogu role modulu LOW ile ceker. Ters calisirsa false yap.
// Miknatislar rolenin NC (normalde kapali) kontagina bagli:
//   role CEKMEZ -> miknatis ACIK (bekleme, akim harcamaz)
//   role CEKER  -> miknatis BIRAKIR

const int ROLE_SAYISI = 10;
const int rolePin[ROLE_SAYISI] = {22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
const int BASLAT_CIKIS = 50;   // surekli LOW verir
const int BASLAT_PIN   = 51;   // 50 ile kisa devre olunca LOW okur
const int ZOR_PIN    = 33;
const int DURDUR_PIN = 34;
const int BUZZER     = 35;

const unsigned long BIRAKMA_MS = 150;   // miknatisin kapali kaldigi sure (cubuk dussun diye)

// Iki birakma arasindaki rastgele bekleme (ms)    KOLAY  ZOR
const unsigned long araMin[2] =                   {1500,  300};
const unsigned long araMax[2] =                   {3000,  1200};
const char* zorlukAdi[2] = {"KOLAY", "ZOR"};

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
  int z = basili(ZOR_PIN) ? 1 : 0;            // kisa devre = ZOR, bos = KOLAY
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
  Serial.println(F("Bitti. Cubuklari yerine tak, tekrar baslatmak icin D50-D51 kisa devre."));
}

void setup() {
  tumMiknatislar(true);                        // once seviyeyi yaz: acilista role cekmesin
  for (int i = 0; i < ROLE_SAYISI; i++) pinMode(rolePin[i], OUTPUT);
  tumMiknatislar(true);                        // acilista hepsi ACIK

  pinMode(BASLAT_CIKIS, OUTPUT);
  digitalWrite(BASLAT_CIKIS, LOW);
  pinMode(BASLAT_PIN, INPUT_PULLUP);
  pinMode(ZOR_PIN,    INPUT_PULLUP);
  pinMode(DURDUR_PIN, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  Serial.begin(9600);
  randomSeed(micros());
  Serial.println(F("REFLEKS MAKINESI hazir. Baslatmak icin D50-D51 kisa devre"));
}

bool serbest = true;   // onceki oyundan beri D50-D51 ayrildi mi

void loop() {
  tumMiknatislar(true);                        // bekleme: hepsi surekli acik
  if (!basili(BASLAT_PIN)) serbest = true;
  if (serbest && kararliBasili(BASLAT_PIN)) {  // degdigi an basla
    serbest = false;                           // ayrilmadan tekrar baslamasin
    randomSeed(micros());                      // her oyun farkli sira
    oyna();
  }
}
