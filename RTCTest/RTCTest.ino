// =============================================================
//  SmartDesk - DS1302 saat modulu testi
// -------------------------------------------------------------
//  Baglanti:  VCC -> 3.3V   GND -> GND
//             CLK -> D13    DAT -> D14    RST -> D15
//
//  Seri Monitor: 115200 baud, satir sonu "Yeni Satir" (Newline)
//
//  Komutlar:
//    d                       -> saati bu kodun derlendigi ana ayarla
//    s 2026-12-13 15:30:00   -> saati elle ayarla
//    r                       -> baglanti testini tekrarla
//    ?                       -> yardim
//
//  Ek kutuphane gerekmez.
// =============================================================

#include <Arduino.h>
#include "KartPinleri.h"   // Deneyap Kart v2 ya da baska ESP32-S3: pinler otomatik

const int PIN_CLK = D13;
const int PIN_DAT = D14;
const int PIN_RST = D15;

const char* GUNLER[] = {"?", "Pazartesi", "Sali", "Carsamba", "Persembe",
                        "Cuma", "Cumartesi", "Pazar"};

struct Zaman {
  int yil, ay, gun, saat, dk, sn, haftaGunu;
  bool durmus;   // CH biti: 1 ise saat islemiyor
  bool mod12;    // 12 saat modunda mi
};

uint8_t bcd2dec(uint8_t b) { return (b >> 4) * 10 + (b & 0x0F); }
uint8_t dec2bcd(uint8_t d) { return ((d / 10) << 4) | (d % 10); }

// ---------- DS1302 3 telli haberlesme ----------
void baytYaz(uint8_t b) {
  pinMode(PIN_DAT, OUTPUT);
  for (int i = 0; i < 8; i++) {
    digitalWrite(PIN_DAT, b & 1);
    b >>= 1;
    delayMicroseconds(2);
    digitalWrite(PIN_CLK, HIGH); delayMicroseconds(2);
    digitalWrite(PIN_CLK, LOW);  delayMicroseconds(2);
  }
}

uint8_t baytOku() {
  pinMode(PIN_DAT, INPUT_PULLDOWN);   // kablo kopuksa 0 okunur
  uint8_t b = 0;
  for (int i = 0; i < 8; i++) {
    if (digitalRead(PIN_DAT)) b |= (1 << i);
    digitalWrite(PIN_CLK, HIGH); delayMicroseconds(2);
    digitalWrite(PIN_CLK, LOW);  delayMicroseconds(2);
  }
  return b;
}

void basla() { digitalWrite(PIN_CLK, LOW); digitalWrite(PIN_RST, HIGH); delayMicroseconds(4); }
void bitir() { digitalWrite(PIN_RST, LOW); delayMicroseconds(4); }

void kayitYaz(uint8_t adres, uint8_t deger) {
  basla(); baytYaz(adres); baytYaz(deger); bitir();
}

uint8_t kayitOku(uint8_t adres) {
  basla(); baytYaz(adres | 1); uint8_t v = baytOku(); bitir();
  return v;
}

// ---------- Saat okuma / yazma ----------
Zaman zamanOku() {
  uint8_t r[7];
  basla();
  baytYaz(0xBF);                       // toplu (burst) okuma
  for (int i = 0; i < 7; i++) r[i] = baytOku();
  bitir();

  Zaman z;
  z.durmus    = r[0] & 0x80;
  z.sn        = bcd2dec(r[0] & 0x7F);
  z.dk        = bcd2dec(r[1] & 0x7F);
  z.mod12     = r[2] & 0x80;
  z.saat      = bcd2dec(r[2] & 0x3F);
  z.gun       = bcd2dec(r[3] & 0x3F);
  z.ay        = bcd2dec(r[4] & 0x1F);
  z.haftaGunu = r[5] & 0x07;
  z.yil       = 2000 + bcd2dec(r[6]);
  return z;
}

bool gecerli(const Zaman& z) {
  return !z.durmus && !z.mod12 &&
         z.yil >= 2024 && z.yil <= 2099 &&
         z.ay >= 1 && z.ay <= 12 && z.gun >= 1 && z.gun <= 31 &&
         z.saat < 24 && z.dk < 60 && z.sn < 60;
}

// 1 = Pazartesi ... 7 = Pazar
int haftaninGunu(int y, int m, int d) {
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y--;
  int w = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;  // 0 = Pazar
  return w == 0 ? 7 : w;
}

bool zamanYaz(int y, int mo, int d, int h, int mi, int s) {
  if (y < 2024 || y > 2099 || mo < 1 || mo > 12 || d < 1 || d > 31 ||
      h < 0 || h > 23 || mi < 0 || mi > 59 || s < 0 || s > 59) {
    Serial.println("  Gecersiz tarih/saat, yazilmadi.");
    return false;
  }
  kayitYaz(0x8E, 0x00);                 // yazma korumasi kapali
  kayitYaz(0x80, 0x80);                 // ayarlarken saati durdur
  kayitYaz(0x8C, dec2bcd(y - 2000));
  kayitYaz(0x88, dec2bcd(mo));
  kayitYaz(0x86, dec2bcd(d));
  kayitYaz(0x8A, haftaninGunu(y, mo, d));
  kayitYaz(0x84, dec2bcd(h));           // 24 saat modu
  kayitYaz(0x82, dec2bcd(mi));
  kayitYaz(0x80, dec2bcd(s));           // CH = 0 -> saat calismaya baslar
  return true;
}

void derlemeSaatineAyarla() {
  const char* aylar = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char ay[4] = {0};
  int gun = 0, yil = 0, h = 0, m = 0, s = 0;
  sscanf(__DATE__, "%3s %d %d", ay, &gun, &yil);
  sscanf(__TIME__, "%d:%d:%d", &h, &m, &s);
  const char* p = strstr(aylar, ay);
  int mo = p ? (p - aylar) / 3 + 1 : 1;
  if (zamanYaz(yil, mo, gun, h, m, s)) {
    Serial.println("  Saat derleme anina ayarlandi.");
    Serial.println("  (Yukleme suresi kadar, ~30-60 sn geride olabilir.)");
  }
}

// ---------- Testler ----------
bool baglantiTesti() {
  kayitYaz(0x8E, 0x00);                 // yazma korumasi kapali
  const uint8_t desen[] = {0xA5, 0x5A, 0xFF, 0x00};
  for (uint8_t d : desen) {
    kayitYaz(0xC0, d);                  // modulun RAM'inin 1. baytina yaz
    uint8_t g = kayitOku(0xC0);
    if (g != d) {
      Serial.printf("BASARISIZ (yazilan 0x%02X, okunan 0x%02X)\n", d, g);
      return false;
    }
  }
  Serial.println("TAMAM");
  return true;
}

void zamanYazdir(const Zaman& z) {
  Serial.printf("%04d-%02d-%02d %-9s %02d:%02d:%02d",
                z.yil, z.ay, z.gun,
                (z.haftaGunu >= 1 && z.haftaGunu <= 7) ? GUNLER[z.haftaGunu] : "?",
                z.saat, z.dk, z.sn);
  if (z.durmus) Serial.print("  [SAAT DURMUS]");
  if (z.mod12)  Serial.print("  [12 SAAT MODU]");
  Serial.println();
}

void kontrolEt() {
  Serial.print("1) Baglanti testi (modulun RAM'ine yaz-oku): ");
  if (!baglantiTesti()) {
    Serial.println("   -> Kablolari kontrol et: CLK->D13, DAT->D14, RST->D15,");
    Serial.println("      VCC->3.3V, GND->GND. Gevsek jumper olabilir.");
  }

  kayitYaz(0x90, 0x00);                 // pil sarj devresi kapali
  Serial.println("2) Pil sarj devresi kapatildi (CR2032 sarj edilmez).");

  Zaman z = zamanOku();
  Serial.print("3) Modulun saati: ");
  zamanYazdir(z);
  if (gecerli(z)) Serial.println("   -> Saat gecerli gorunuyor.");
  else            Serial.println("   -> Saat ayarli degil. 'd' yazip Enter'a bas.");
}

void yardim() {
  Serial.println();
  Serial.println("Komutlar:");
  Serial.println("  d                      -> saati derleme anina ayarla");
  Serial.println("  s 2026-12-13 15:30:00  -> saati elle ayarla");
  Serial.println("  r                      -> baglanti testini tekrarla");
  Serial.println("  ?                      -> bu yardim");
  Serial.println("Pil testi: saati ayarla, USB'yi cikar, 1-2 dk bekle, tak.");
  Serial.println("Saat kaldigi yerden dogru devam ediyorsa pil calisiyor.");
  Serial.println();
}

void komutIsle(String satir) {
  satir.trim();
  if (satir.length() == 0) return;
  char c = satir.charAt(0);
  if (c == 'd' || c == 'D') {
    derlemeSaatineAyarla();
  } else if (c == 's' || c == 'S') {
    int y, mo, d, h, mi, s;
    if (sscanf(satir.c_str() + 1, " %d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &s) == 6) {
      if (zamanYaz(y, mo, d, h, mi, s)) Serial.println("  Saat ayarlandi.");
    } else {
      Serial.println("  Bicim: s 2026-12-13 15:30:00");
    }
  } else if (c == 'r' || c == 'R') {
    kontrolEt();
  } else {
    yardim();
  }
}

// ---------- Ana program ----------
int sonSn = -1;
int ayniSnSayac = 0;
unsigned long sonOkuma = 0;

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(PIN_RST, OUTPUT); digitalWrite(PIN_RST, LOW);
  pinMode(PIN_CLK, OUTPUT); digitalWrite(PIN_CLK, LOW);
  pinMode(PIN_DAT, INPUT_PULLDOWN);

  Serial.println();
  Serial.println("=== DS1302 saat modulu testi ===");
  Serial.println("Baglanti: CLK->D13  DAT->D14  RST->D15  VCC->3.3V");
  kontrolEt();
  yardim();
}

void loop() {
  if (Serial.available()) komutIsle(Serial.readStringUntil('\n'));

  if (millis() - sonOkuma >= 1000) {
    sonOkuma = millis();
    Zaman z = zamanOku();
    zamanYazdir(z);

    // Saniye ilerlemiyorsa uyar
    if (z.sn == sonSn) {
      if (++ayniSnSayac == 3)
        Serial.println("  !! Saat ilerlemiyor. 'd' ile ayarla ya da kablolari kontrol et.");
    } else {
      ayniSnSayac = 0;
    }
    sonSn = z.sn;
  }
}
