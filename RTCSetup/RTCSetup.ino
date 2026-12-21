// =============================================================
//  SmartDesk - DS1302 saatini internetten hassas ayarlama
// -------------------------------------------------------------
//  Ne yapar?
//   1) SD karttaki /wifi.txt dosyasindan Wi-Fi aglarini okur,
//      sirayla dener ve baglanir.
//   2) Internet saat sunucusundan (NTP) Turkiye saatini alir.
//   3) Saati, tam saniyenin basladigi anda modüle yazar
//      (milisaniye hassasiyetinde).
//   4) Sonra her 10 saniyede modulun gercek saatten ne kadar
//      saptigini milisaniye olarak olcer. Uzun sure acik
//      birakirsan "gunde kac saniye kaydigini" da hesaplar.
//
//  Baglanti:  VCC -> 3.3V   GND -> GND
//             CLK -> D13    DAT -> D14    RST -> D15
//  SD kart takili olmali (icinde wifi.txt).
//
//  Seri Monitor: 115200 baud, satir sonu "Yeni Satir"
//  Komutlar:  a -> saati yeniden ayarla
//
//  Ek kutuphane gerekmez.
// =============================================================

#include <Arduino.h>
#include "KartPinleri.h"   // Deneyap Kart v2 ya da baska ESP32-S3: pinler otomatik
#include <WiFi.h>
#include <FS.h>
#include <SD_MMC.h>
#include <time.h>
#include <sys/time.h>
#include <esp_sntp.h>

const int PIN_CLK = D13;
const int PIN_DAT = D14;
const int PIN_RST = D15;

const char* SAAT_DILIMI = "<+03>-3";   // Turkiye, UTC+3

// ---------- DS1302 3 telli haberlesme ----------
uint8_t bcd2dec(uint8_t b) { return (b >> 4) * 10 + (b & 0x0F); }
uint8_t dec2bcd(uint8_t d) { return ((d / 10) << 4) | (d % 10); }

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
  pinMode(PIN_DAT, INPUT_PULLDOWN);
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

void kayitYaz(uint8_t adres, uint8_t deger) { basla(); baytYaz(adres); baytYaz(deger); bitir(); }
uint8_t kayitOku(uint8_t adres) { basla(); baytYaz(adres | 1); uint8_t v = baytOku(); bitir(); return v; }

// Modulun saatini oku -> struct tm. Saat durmussa/gecersizse false.
bool modulOku(struct tm& t) {
  uint8_t r[7];
  basla();
  baytYaz(0xBF);
  for (int i = 0; i < 7; i++) r[i] = baytOku();
  bitir();
  if ((r[0] & 0x80) || (r[2] & 0x80)) return false;   // durmus ya da 12 saat modu
  memset(&t, 0, sizeof(t));
  t.tm_sec  = bcd2dec(r[0] & 0x7F);
  t.tm_min  = bcd2dec(r[1] & 0x7F);
  t.tm_hour = bcd2dec(r[2] & 0x3F);
  t.tm_mday = bcd2dec(r[3] & 0x3F);
  t.tm_mon  = bcd2dec(r[4] & 0x1F) - 1;
  t.tm_year = 2000 + bcd2dec(r[6]) - 1900;
  t.tm_isdst = 0;
  return t.tm_year >= 124 && t.tm_mon >= 0 && t.tm_mon < 12 &&
         t.tm_mday >= 1 && t.tm_mday <= 31 && t.tm_hour < 24 &&
         t.tm_min < 60 && t.tm_sec < 60;
}

bool baglantiTesti() {
  kayitYaz(0x8E, 0x00);                 // yazma korumasi kapali
  const uint8_t desen[] = {0xA5, 0x5A, 0xFF, 0x00};
  for (uint8_t d : desen) {
    kayitYaz(0xC0, d);
    if (kayitOku(0xC0) != d) return false;
  }
  return true;
}

// ---------- Wi-Fi (SD karttaki wifi.txt) ----------
struct WifiAg { String ad, sifre; };
WifiAg aglar[6];
int agSayisi = 0;

void wifiListesiOku() {
  SD_MMC.setPins(SDCK, SDCM, SDDA);
  if (!SD_MMC.begin("/sdcard", true)) {
    Serial.println("  SD kart acilamadi. Kart takili mi?");
    return;
  }
  File f = SD_MMC.open("/wifi.txt");
  if (!f) {
    Serial.println("  /wifi.txt bulunamadi.");
    SD_MMC.end();
    return;
  }
  while (f.available() && agSayisi < 6) {
    String s = f.readStringUntil('\n');
    s.replace("\xEF\xBB\xBF", "");      // BOM
    s.trim();
    if (s.startsWith("ag=")) {
      aglar[agSayisi].ad = s.substring(3);
      aglar[agSayisi].ad.trim();
      aglar[agSayisi].sifre = "";
      if (aglar[agSayisi].ad.length()) agSayisi++;
    } else if (s.startsWith("sifre=") && agSayisi > 0) {
      aglar[agSayisi - 1].sifre = s.substring(6);
      aglar[agSayisi - 1].sifre.trim();
    }
  }
  f.close();
  SD_MMC.end();
  Serial.printf("  wifi.txt: %d ag bulundu.\n", agSayisi);
}

bool wifiBaglan() {
  WiFi.mode(WIFI_STA);
  for (int i = 0; i < agSayisi; i++) {
    Serial.printf("  Deneniyor: %s ", aglar[i].ad.c_str());
    WiFi.begin(aglar[i].ad.c_str(), aglar[i].sifre.c_str());
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) {
      delay(500);
      Serial.print(".");
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println(" BAGLANDI");
      return true;
    }
    Serial.println(" olmadi");
    WiFi.disconnect(true);
    delay(300);
  }
  return false;
}

// ---------- NTP ----------
bool ntpBekle() {
  configTzTime(SAAT_DILIMI, "pool.ntp.org", "time.google.com");
  unsigned long t0 = millis();
  while (millis() - t0 < 30000) {
    if (sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) return true;
    delay(50);
  }
  return false;
}

long long simdiMs() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (long long)tv.tv_sec * 1000LL + tv.tv_usec / 1000;
}

// ---------- Hassas ayar ----------
void hassasAyarla() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  // Bir sonraki tam saniyeyi hedefle (cok yakinsa bir sonrakini)
  time_t hedef = tv.tv_sec + (tv.tv_usec > 900000 ? 2 : 1);
  struct tm t;
  localtime_r(&hedef, &t);
  int haftaGunu = t.tm_wday == 0 ? 7 : t.tm_wday;   // 1=Pzt ... 7=Paz

  // Saniye disindaki her seyi onceden yaz (saat durdurulmus halde)
  kayitYaz(0x8E, 0x00);                 // yazma korumasi kapali
  kayitYaz(0x90, 0x00);                 // pil sarj devresi kapali
  kayitYaz(0x80, 0x80);                 // saati durdur
  kayitYaz(0x8C, dec2bcd(t.tm_year + 1900 - 2000));
  kayitYaz(0x88, dec2bcd(t.tm_mon + 1));
  kayitYaz(0x86, dec2bcd(t.tm_mday));
  kayitYaz(0x8A, haftaGunu);
  kayitYaz(0x84, dec2bcd(t.tm_hour));   // 24 saat modu
  kayitYaz(0x82, dec2bcd(t.tm_min));

  // Tam saniye anini bekle ve saniyeyi yaz -> saat o anda baslar
  do { gettimeofday(&tv, NULL); } while (tv.tv_sec < hedef);
  kayitYaz(0x80, dec2bcd(t.tm_sec));

  Serial.printf("  Modul ayarlandi: %04d-%02d-%02d %02d:%02d:%02d (gecikme %ld us)\n",
                t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                t.tm_hour, t.tm_min, t.tm_sec, (long)tv.tv_usec);
}

// Modulun saniyesinin degistigi ani yakalayip gercek saatle karsilastir.
// farkMs > 0 ise modul ileride, < 0 ise geride.
bool farkOlc(long long& farkMs, struct tm& modulT) {
  uint8_t ilk = kayitOku(0x80);
  unsigned long t0 = millis();
  while (millis() - t0 < 1500) {
    uint8_t s = kayitOku(0x80);
    if (s != ilk) {
      long long gercek = simdiMs();
      if (!modulOku(modulT)) return false;
      time_t modulSn = mktime(&modulT);     // yerel saat dilimiyle
      farkMs = (long long)modulSn * 1000LL - gercek;
      return true;
    }
  }
  return false;   // 1,5 sn icinde saniye degismedi: saat durmus
}

// ---------- Ana program ----------
bool hazir = false;
long long ilkFark = 0;
unsigned long ilkOlcumZamani = 0;
unsigned long sonOlcum = 0;

void ayarlaVeBaslat() {
  Serial.println("3) Saat module yaziliyor...");
  hassasAyarla();
  delay(200);
  long long f; struct tm mt;
  if (farkOlc(f, mt)) {
    Serial.printf("  Kontrol: modul ile gercek saat farki %+lld ms\n", f);
    ilkFark = f;
    ilkOlcumZamani = millis();
  } else {
    Serial.println("  !! Modul saati ilerlemiyor. Kablolari kontrol et.");
  }
  Serial.println();
  Serial.println("Simdi her 10 sn'de fark olculecek. Birkac saat acik");
  Serial.println("birakirsan modulun gunde ne kadar kaydigini gorursun.");
  Serial.println("Yeniden ayarlamak icin 'a' yaz.");
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  pinMode(PIN_RST, OUTPUT); digitalWrite(PIN_RST, LOW);
  pinMode(PIN_CLK, OUTPUT); digitalWrite(PIN_CLK, LOW);
  pinMode(PIN_DAT, INPUT_PULLDOWN);

  Serial.println();
  Serial.println("=== DS1302 hassas saat ayari (internetten) ===");

  Serial.print("0) Modul baglantisi: ");
  if (!baglantiTesti()) {
    Serial.println("BASARISIZ - kablolari kontrol et (CLK D13, DAT D14, RST D15).");
    return;
  }
  Serial.println("TAMAM");

  Serial.println("1) Wi-Fi'ye baglaniliyor...");
  wifiListesiOku();
  if (agSayisi == 0 || !wifiBaglan()) {
    Serial.println("  Wi-Fi baglantisi kurulamadi. Saat ayarlanmadi.");
    return;
  }

  Serial.println("2) Internetten saat aliniyor (NTP)...");
  if (!ntpBekle()) {
    Serial.println("  Saat sunucusuna ulasilamadi. Saat ayarlanmadi.");
    return;
  }
  Serial.println("  Saat alindi.");

  ayarlaVeBaslat();
  hazir = true;
}

void loop() {
  if (!hazir) { delay(1000); return; }

  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (s == "a" || s == "A") ayarlaVeBaslat();
  }

  if (millis() - sonOlcum >= 10000) {
    sonOlcum = millis();
    long long f; struct tm mt;
    if (!farkOlc(f, mt)) {
      Serial.println("!! Modul saati ilerlemiyor.");
      return;
    }
    Serial.printf("Modul: %04d-%02d-%02d %02d:%02d:%02d | fark: %+lld ms",
                  mt.tm_year + 1900, mt.tm_mon + 1, mt.tm_mday,
                  mt.tm_hour, mt.tm_min, mt.tm_sec, f);

    float gecenSaat = (millis() - ilkOlcumZamani) / 3600000.0f;
    if (gecenSaat >= 0.25f) {   // en az 15 dk sonra kayma tahmini
      float gundeSn = (f - ilkFark) / 1000.0f / gecenSaat * 24.0f;
      Serial.printf(" | kayma: gunde ~%+.1f sn (%.1f saattir olculuyor)",
                    gundeSn, gecenSaat);
    }
    Serial.println();
  }
}
