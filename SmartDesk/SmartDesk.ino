/*
  ===================================================================
   SmartDesk - Akilli Calisma Masasi        (Nebula Takimi - Deneyap)
  ===================================================================
   Kart   : Deneyap Kart v2 (ESP32-S3)
   Bulut  : Firebase Realtime Database (REST API, ek kutuphane yok)

   Ne yapar?
   - HC-SR04 (+PIR destekli) ile ogrencinin masada olup olmadigini algilar.
   - Ogrenci oturunca calisma sayacini (varsayilan 25 dk) otomatik baslatir,
     masadan kalkinca sayaci duraklatir.
   - Sure dolunca buzzer ile mola zamanini bildirir, mola sayacini baslatir.
   - Isik, sicaklik/nem ve gurultuyu olcer; calismaya uygun degilse uyarir.
   - Her seyi 16x2 LCD'de gosterir ve Firebase'e gonderir.
   - Android uygulamasindan gelen komutlari (baslat/duraklat/mola/sifirla)
     ve ayarlari (calisma/mola suresi, mesafe esigi, buzzer) uygular.
   - Internet yoksa masa tek basina calismaya devam eder.
   - Kartin microSD yuvasina takili SD karta dakikada bir ortam olcumu
     (/log/YYYY-MM-DD.csv) ve her biten oturumu (/oturumlar.csv) yazar.
     SD kart yoksa bu kisim atlanir, masa normal calisir.
     CSV'ler ';' ile ayrilir, Turkce Excel cift tiklayinca dogru acar.
     Ayni dakikalik ozet Firebase'e de gider: uygulamada Gecmis > Ortam grafikleri.
     Internet kopsa bile SD'deki kayitlar baglanti gelince buluta yuklenir
     (/log/senk.txt nereye kadar yuklendigini tutar).
   - Elektrik kesilirse yarim kalan calisma oturumu kartin hafizasinda kalir;
     acilista LCD "Devam? Dokun" der. Dokunursan kaldigin yerden devam eder,
     30 sn dokunmazsan oturum "yarida kaldi" olarak gecmise yazilir.

   Baglantilar:
     KY-038 Ses (D0 cikisi) -> D0      PIR Hareket  -> D4
     Isik Seviyesi Olcer    -> D1      DHT22 (AM2302) -> D5 (VCC 3.3V)
     TTP223B Dokunmatik     -> D12 (VCC mutlaka 3.3V!)   Aktif Buzzer -> D9
     HC-SR04  Echo -> D7 (gerilim bolucu ile!)  Trig -> D8
     LCD 16x2 I2C (0x27)    -> SDA / SCL
     microSD (kart uzerinde) -> GPIO12/13/14, kablo gerekmez (FAT32)
     DS1302 saat modulu     -> CLK D13, DAT D14, RST D15, VCC 3.3V (5V DEGIL!)
                               (CR2032 pil; modul yoksa saat yalniz internetten)

   Dokunmatik buton:
     Kisa dokunma (< 3 sn): Baslat / Duraklat / Devam / Molayi atla
     3-7 sn basili tutup birak: Oturumu sifirla
     7 sn basili tut      : Sistemi kapat (LCD, buzzer, sensorler, sayac durur;
                            Wi-Fi acik kalir, uygulamadan acilabilsin diye)
     Kapaliyken 2 sn tut  : Sistemi yeniden ac (uygulamadan "Masayi ac" da olur)

   Gerekli kutuphaneler: LiquidCrystal I2C, DHT sensor library (Adafruit)
   Wi-Fi bilgileri: SD kartin kokundeki wifi.txt (oncelik sirasina gore birden
   fazla ag), yoksa gizli.h. Ornek dosya: SD_Kart_Icerigi/wifi.txt
  ===================================================================
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
#include <sys/time.h>
#include <esp_sntp.h>
#include <FS.h>
#include <SD_MMC.h>
#include <Preferences.h>
#include "gizli.h"

// ------------------------------------------------------------------
//  Pinler
// ------------------------------------------------------------------
#define SES_PIN       D0
#define ISIK_PIN      D1
#define PIR_PIN       D4
#define DHT_PIN       D5
#define DHT_TIPI      DHT22   // beyaz modul (AM2302). Mavi DHT11'e donulurse: DHT11
#define DOKUNMA_PIN   D12   // GPIO11. D6 (GPIO40), sensor 5V ile beslenirken zarar gormus olabilir.
                           // D3 (UART0 RX) yerine baska isi olmayan D12 secildi.
#define ECHO_PIN      D7
#define TRIG_PIN      D8
#define BUZZER_PIN    D9
#define RTC_CLK_PIN   D13   // DS1302 saat modulu (GPIO10)
#define RTC_DAT_PIN   D14   // (GPIO9)
#define RTC_RST_PIN   D15   // (GPIO8)

// ------------------------------------------------------------------
//  Ayarlanabilir sabitler
// ------------------------------------------------------------------
// Isik modulu karanlikta BUYUK deger veriyorsa 1, aydinlikta buyuk veriyorsa 0.
// (Test edildi: bu modulde karanlikta deger artiyor -> 1)
#define ISIK_TERS            1
#define ISIK_ESIK_YUZDE      30     // bu yuzdenin altinda "isik yetersiz"
#define SICAK_ESIK_C         28.0   // bunun ustunde "ortam sicak"
#define GURULTU_ESIK         4      // 10 sn'de bu kadar ses olayi -> "gurultulu"
#define UZAKLASMA_SN         20     // calisirken bu kadar sn masada yoksa duraklat
#define OTO_BASLAT_SN        5      // masaya oturduktan bu kadar sn sonra basla
#define DURAKLAMA_ZAMAN_ASIMI_DK 10 // bu kadar dk duraklatilirsa oturumu bitir
#define UZUN_BASMA_MS        3000   // bunu gecip birakirsan: sifirla
#define KAPANMA_MS           7000   // bu kadar basili tutarsan: sistemi kapat
                                    // (TTP223B ~9,3 sn sonra kendini sifirlayip birakiyor; 10 sn olamaz)
#define ACILMA_MS            2000   // kapaliyken bu kadar basili tutarsan: ac

// Firebase Realtime Database adresi (sonunda / yok)
// Adres depoya konmaz, gizli.h'deki FIREBASE_URL kullanilir (ornek: gizli.h.ornek)
const char *FB_URL = FIREBASE_URL;

// ------------------------------------------------------------------
//  Tipler
// ------------------------------------------------------------------
enum Mod { BEKLEME, CALISMA, DURAKLADI, MOLA };
const char *MOD_ADI[]  = { "BEKLEME", "CALISMA", "DURAKLADI", "MOLA" };
const char *MOD_LCD[]  = { "BEKLENIYOR", "CALISMA", "DURAKLADI", "MOLA" };

struct Ayarlar {
  int  calismaDk = 25;
  int  molaDk    = 5;
  int  mesafeCm  = 60;
  bool buzzer    = true;
  bool otoBaslat = true;
};

// Ana dongunun ag gorevine verdigi anlik goruntu
struct Durum {
  Mod      mod = BEKLEME;
  bool     masada = false;
  bool     hareket = false;
  bool     manuelDuraklatma = false;
  uint32_t kalanSn = 0;
  uint32_t hedefSn = 0;
  uint32_t oturumSn = 0;
  uint32_t bugunCalismaSn = 0;
  uint16_t bugunMola = 0;
  uint16_t bugunOturum = 0;
  int      isikYuzde = 0;
  int      isikHam = 0;
  float    sicaklik = NAN;
  float    nem = NAN;
  int      gurultu = 0;
  float    mesafe = -1;
  char     tarih[11] = "";     // YYYY-MM-DD (NTP gelince)
  bool     gunYuklendi = false;
};

struct OturumKaydi {
  uint32_t sureSn;
  bool     tamamlandi;
  int      ortIsik;
  float    ortSicaklik;
  int      gurultuOlay;
  time_t   baslangic;   // 0 = bilinmiyor
};

// ------------------------------------------------------------------
//  Nesneler ve paylasilan veriler
// ------------------------------------------------------------------
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHT_PIN, DHT_TIPI);

SemaphoreHandle_t kilit;
QueueHandle_t     oturumKuyrugu;

Ayarlar ayar;                 // ana donguye ait
Durum   d;                    // ana donguye ait calisma kopyasi
Durum   paylasilan;           // kilitle korunur (ana -> ag)

// ag -> ana (kilitle korunur)
Ayarlar gelenAyar;
bool    yeniAyarVar = false;
char    gelenKomut[16] = "";
bool    uzakGunlukHazir = false;
uint32_t uzakCalismaSn = 0;
uint16_t uzakMola = 0, uzakOturum = 0;
volatile bool wifiBagli = false;
volatile bool bulutTamam = false;
volatile bool sistemKapali = false;   // 7 sn basili tutunca ya da "kapat" komutuyla true olur
volatile bool agKapandi = false;      // ag gorevi son durumu buluta gonderdi
volatile bool acKomutuGeldi = false;  // kapaliyken uygulamadan "ac" komutu geldi
volatile unsigned long kapanmaZamani = 0;

// ------------------------------------------------------------------
//  Buzzer: bloklamayan melodi oynatici
// ------------------------------------------------------------------
const uint16_t BIP_KISA[]  = { 60, 0 };
const uint16_t BIP_CIFT[]  = { 80, 80, 80, 0 };
const uint16_t BIP_MOLA[]  = { 300, 150, 300, 150, 700, 0 };
const uint16_t BIP_BITTI[] = { 120, 100, 120, 100, 120, 0 };
const uint16_t BIP_HATIR[] = { 150, 0 };
const uint16_t BIP_KAPAN[] = { 500, 150, 250, 150, 120, 0 };   // azalan: kapaniyor
const uint16_t BIP_ACIL[]  = { 120, 120, 250, 0 };             // artan: aciliyor
const uint16_t *calanMelodi = nullptr;
uint8_t  melodiAdim = 0;
unsigned long melodiZaman = 0;

void bipCal(const uint16_t *melodi, bool zorunlu = false) {
  if (!ayar.buzzer && !zorunlu) return;
  calanMelodi = melodi;
  melodiAdim = 0;
  melodiZaman = millis();
  digitalWrite(BUZZER_PIN, HIGH);
}

void buzzerGuncelle() {
  if (!calanMelodi) return;
  if (millis() - melodiZaman < calanMelodi[melodiAdim]) return;
  melodiAdim++;
  melodiZaman = millis();
  if (calanMelodi[melodiAdim] == 0) {           // melodi bitti
    digitalWrite(BUZZER_PIN, LOW);
    calanMelodi = nullptr;
    return;
  }
  digitalWrite(BUZZER_PIN, (melodiAdim % 2 == 0) ? HIGH : LOW);
}

// ------------------------------------------------------------------
//  LCD yardimcilari
// ------------------------------------------------------------------
char lcdOnceki[2][17] = { "", "" };
char geciciMesaj[17] = "";
unsigned long geciciBitis = 0;
char geciciUst[17] = "";          // 1. satir icin gecici mesaj (basili tutma rehberi)
unsigned long geciciUstBitis = 0;

void satirYaz(uint8_t satir, const char *metin) {
  char t[17];
  snprintf(t, sizeof(t), "%-16s", metin);
  if (strcmp(t, lcdOnceki[satir]) == 0) return;   // degismediyse yazma (titreme yok)
  strcpy(lcdOnceki[satir], t);
  lcd.setCursor(0, satir);
  lcd.print(t);
}

void mesajGoster(const char *m, unsigned long sureMs = 4000) {
  strncpy(geciciMesaj, m, 16);
  geciciMesaj[16] = 0;
  geciciBitis = millis() + sureMs;
}

// ------------------------------------------------------------------
//  Sensorler
// ------------------------------------------------------------------
float mesafeOlcTek() {
  digitalWrite(TRIG_PIN, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long sure = pulseIn(ECHO_PIN, HIGH, 25000UL);
  if (sure == 0) return -1;
  return sure * 0.0343f / 2.0f;
}

float mesafeTampon[5] = { -1, -1, -1, -1, -1 };
uint8_t mesafeIndex = 0;

// Son 5 olcumden yalnizca GECERLI olanlarin (yanki gelenlerin) medyani.
// Yanki kacirilan (-1) olcumler artik sonucu -1'e cekmez; en az 2 gecerli olcum yoksa -1 doner.
float medyanMesafe() {
  float s[5];
  int n = 0;
  for (int i = 0; i < 5; i++)
    if (mesafeTampon[i] > 0) s[n++] = mesafeTampon[i];
  if (n < 2) return -1;
  for (int i = 0; i < n - 1; i++)
    for (int j = i + 1; j < n; j++)
      if (s[j] < s[i]) { float t = s[i]; s[i] = s[j]; s[j] = t; }
  return s[n / 2];
}

// ------------------------------------------------------------------
//  SD kart: CSV kayitlari (ana dongude calisir, ag gorevine dokunmaz)
// ------------------------------------------------------------------
volatile bool sdVar = false;
SemaphoreHandle_t sdKilit;     // SD'ye ana dongu yazar, ag gorevi okur: ayni anda erismesinler
const char *ORTAM_BASLIK  = "tarih;saat;mod;masada_sn;isik_yuzde;sicaklik_c;nem_yuzde;gurultu;mesafe_cm;bugun_calisma_dk";
const char *OTURUM_BASLIK = "tarih;baslangic;bitis;sure_dk;tamamlandi;ort_isik;ort_sicaklik;gurultu";

// Dakikalik ozet icin biriktirilenler (saniyeTik ve loop doldurur)
uint8_t  dkSaniye = 0;
uint8_t  dkMasadaSn = 0;
uint32_t dkIsikToplam = 0;
uint16_t dkGurultu = 0;

bool sdBaslatKilitsiz() {
  SD_MMC.end();
  if (!SD_MMC.setPins(SDCK, SDCM, SDDA)) return false;
  if (!SD_MMC.begin("/sdcard", true)) return false;      // true = 1-bit mod
  if (SD_MMC.cardType() == CARD_NONE) { SD_MMC.end(); return false; }
  if (!SD_MMC.exists("/log")) SD_MMC.mkdir("/log");
  Serial.printf("[SD] Kart hazir: %.1f GB, %.1f MB dolu\n",
                SD_MMC.totalBytes() / 1073741824.0, SD_MMC.usedBytes() / 1048576.0);
  return true;
}

bool sdBaslat() {
  xSemaphoreTake(sdKilit, portMAX_DELAY);
  bool ok = sdBaslatKilitsiz();
  xSemaphoreGive(sdKilit);
  return ok;
}

// Excel (Turkce) ondalik ayraci olarak virgul bekler: 24.5 -> "24,5". NAN -> bos hucre.
void ondalikYaz(char *hedef, size_t boy, float f, int ondalik) {
  if (isnan(f)) { hedef[0] = 0; return; }
  snprintf(hedef, boy, "%.*f", ondalik, f);
  char *p = strchr(hedef, '.');
  if (p) *p = ',';
}

bool sdSatirEkle(const char *yol, const char *baslik, const char *satir) {
  if (!sdVar) return false;
  xSemaphoreTake(sdKilit, portMAX_DELAY);
  bool yeni = !SD_MMC.exists(yol);
  File f = SD_MMC.open(yol, FILE_APPEND);
  bool ok = (bool)f;
  if (ok) {
    if (yeni) f.println(baslik);
    f.println(satir);
    f.close();
  } else {
    Serial.printf("[SD] %s yazilamadi (kart cikarilmis olabilir)\n", yol);
    sdVar = false;
    SD_MMC.end();
  }
  xSemaphoreGive(sdKilit);
  return ok;
}

// Dakikada bir: o dakikanin ozeti. SD'ye yazilir, saat biliniyorsa
// ag gorevi uzerinden Firebase'e de gider (uygulamadaki grafikler icin).
struct OlcumKaydi {
  char     tarih[11];   // YYYY-MM-DD, saat yoksa "-"
  char     saat[7];     // HH:MM, saat yoksa +SS:DD (acilistan beri)
  uint8_t  mod;
  uint8_t  masadaSn;    // o dakikada masada gecen saniye (0-60)
  uint8_t  isik;        // dakikalik ortalama %
  float    sicaklik;
  float    nem;
  uint16_t gurultu;     // o dakikadaki ses olayi sayisi
  float    mesafe;      // cm, okunamadiysa NAN
  uint32_t bugunCalismaDk;
};
QueueHandle_t olcumKuyrugu;
bool sdOlcumYaz(const OlcumKaydi &k, bool saatVar);   // asagida

void dakikaOzeti() {
  OlcumKaydi k;
  struct tm t;
  bool saatVar = getLocalTime(&t, 0);
  if (saatVar) {
    strftime(k.tarih, sizeof(k.tarih), "%Y-%m-%d", &t);
    strftime(k.saat, sizeof(k.saat), "%H:%M", &t);
  } else {
    unsigned long dk = millis() / 60000;
    strcpy(k.tarih, "-");
    snprintf(k.saat, sizeof(k.saat), "+%02lu:%02lu", (dk / 60) % 100, dk % 60);
  }
  k.mod = d.mod;
  k.masadaSn = dkMasadaSn;
  k.isik = dkSaniye ? dkIsikToplam / dkSaniye : d.isikYuzde;
  k.sicaklik = d.sicaklik;
  k.nem = d.nem;
  k.gurultu = dkGurultu;
  k.mesafe = d.mesafe < 0 ? NAN : d.mesafe;
  k.bugunCalismaDk = d.bugunCalismaSn / 60;

  // SD'ye yazilan olcumu ag gorevi SD'den okuyup buluta yukler (internet kopsa da kaybolmaz).
  // SD yoksa ya da yazilamazsa RAM kuyruguna koy (en fazla 30 dk bekler).
  if (!sdOlcumYaz(k, saatVar) && saatVar) xQueueSend(olcumKuyrugu, &k, 0);
}

bool sdOlcumYaz(const OlcumKaydi &k, bool saatVar) {
  if (!sdVar) sdVar = sdBaslat();      // kart sonradan takildiysa yakala
  if (!sdVar) return false;
  char yol[32];
  if (saatVar) snprintf(yol, sizeof(yol), "/log/%s.csv", k.tarih);
  else         strcpy(yol, "/log/saatsiz.csv");

  char sicak[8], nem[8], mesafe[8];
  ondalikYaz(sicak, sizeof(sicak), k.sicaklik, 1);
  ondalikYaz(nem, sizeof(nem), k.nem, 0);
  ondalikYaz(mesafe, sizeof(mesafe), k.mesafe, 0);
  char satir[128];
  snprintf(satir, sizeof(satir), "%s;%s;%s;%u;%u;%s;%s;%u;%s;%lu",
           k.tarih, k.saat, MOD_ADI[k.mod], k.masadaSn, k.isik, sicak, nem,
           k.gurultu, mesafe, (unsigned long)k.bugunCalismaDk);
  if (!sdSatirEkle(yol, ORTAM_BASLIK, satir)) return false;
  Serial.printf("[SD] %s <- %s\n", yol, satir);
  return true;
}

// Biten her oturum (Firebase'e gitmese bile SD'de kalir)
void oturumuSdyeYaz(uint32_t sureSn, bool tamamlandi, int ortIsik, float ortSicaklik,
                    int gurultu, time_t baslangic) {
  if (!sdVar) return;
  char tarih[11] = "-", bas[6] = "", bit[6] = "";
  time_t simdi; time(&simdi);
  if (simdi > 1700000000) {
    struct tm t;
    localtime_r(&simdi, &t);
    strftime(tarih, sizeof(tarih), "%Y-%m-%d", &t);
    strftime(bit, sizeof(bit), "%H:%M", &t);
    if (baslangic) { localtime_r(&baslangic, &t); strftime(bas, sizeof(bas), "%H:%M", &t); }
  }
  char sure[10], sicak[8];
  ondalikYaz(sure, sizeof(sure), sureSn / 60.0f, 1);
  ondalikYaz(sicak, sizeof(sicak), ortSicaklik, 1);
  char satir[96];
  snprintf(satir, sizeof(satir), "%s;%s;%s;%s;%s;%d;%s;%d",
           tarih, bas, bit, sure, tamamlandi ? "evet" : "hayir", ortIsik, sicak, gurultu);
  if (sdSatirEkle("/oturumlar.csv", OTURUM_BASLIK, satir))
    Serial.printf("[SD] /oturumlar.csv <- %s\n", satir);
}

// ------------------------------------------------------------------
//  DS1302 saat modulu (CLK D13, DAT D14, RST D15, VCC 3.3V)
//  Acilista saat moduldan alinir -> internet yokken de kayitlar dogru
//  tarih/saatle tutulur. Internetten (NTP) saat gelince module yazilir
//  (acilistan sonraki ilk senkronda, sonra en fazla 6 saatte bir).
//  Modul takili degilse bu kisim kendini kapatir.
// ------------------------------------------------------------------
#define SAAT_DILIMI "<+03>-3"   // Turkiye, UTC+3
bool rtcVar = false;
volatile bool ntpGeldi = false;

uint8_t bcd2dec(uint8_t b) { return (b >> 4) * 10 + (b & 0x0F); }
uint8_t dec2bcd(uint8_t d) { return ((d / 10) << 4) | (d % 10); }

void rtcBaytYaz(uint8_t b) {
  pinMode(RTC_DAT_PIN, OUTPUT);
  for (int i = 0; i < 8; i++) {
    digitalWrite(RTC_DAT_PIN, b & 1);
    b >>= 1;
    delayMicroseconds(2);
    digitalWrite(RTC_CLK_PIN, HIGH); delayMicroseconds(2);
    digitalWrite(RTC_CLK_PIN, LOW);  delayMicroseconds(2);
  }
}

uint8_t rtcBaytOku() {
  pinMode(RTC_DAT_PIN, INPUT_PULLDOWN);   // modul yoksa 0 okunur
  uint8_t b = 0;
  for (int i = 0; i < 8; i++) {
    if (digitalRead(RTC_DAT_PIN)) b |= (1 << i);
    digitalWrite(RTC_CLK_PIN, HIGH); delayMicroseconds(2);
    digitalWrite(RTC_CLK_PIN, LOW);  delayMicroseconds(2);
  }
  return b;
}

void rtcBasla() { digitalWrite(RTC_CLK_PIN, LOW); digitalWrite(RTC_RST_PIN, HIGH); delayMicroseconds(4); }
void rtcBitir() { digitalWrite(RTC_RST_PIN, LOW); delayMicroseconds(4); }
void rtcKayitYaz(uint8_t adres, uint8_t deger) { rtcBasla(); rtcBaytYaz(adres); rtcBaytYaz(deger); rtcBitir(); }
uint8_t rtcKayitOku(uint8_t adres) { rtcBasla(); rtcBaytYaz(adres | 1); uint8_t v = rtcBaytOku(); rtcBitir(); return v; }

// Modul takili mi? RAM'ine yazip geri okuyarak anlar.
bool rtcBaslat() {
  pinMode(RTC_RST_PIN, OUTPUT); digitalWrite(RTC_RST_PIN, LOW);
  pinMode(RTC_CLK_PIN, OUTPUT); digitalWrite(RTC_CLK_PIN, LOW);
  pinMode(RTC_DAT_PIN, INPUT_PULLDOWN);
  rtcKayitYaz(0x8E, 0x00);                // yazma korumasi kapali
  const uint8_t desen[] = {0xA5, 0x5A};
  for (uint8_t d : desen) {
    rtcKayitYaz(0xC0, d);
    if (rtcKayitOku(0xC0) != d) return false;
  }
  rtcKayitYaz(0x90, 0x00);                // pil (CR2032) sarj devresi KAPALI
  return true;
}

// Modulun saatini oku. Saat durmussa ya da gecersizse false.
bool rtcOku(struct tm &t) {
  uint8_t r[7];
  rtcBasla();
  rtcBaytYaz(0xBF);                        // toplu okuma
  for (int i = 0; i < 7; i++) r[i] = rtcBaytOku();
  rtcBitir();
  if ((r[0] & 0x80) || (r[2] & 0x80)) return false;   // durmus / 12 saat modu
  memset(&t, 0, sizeof(t));
  t.tm_sec  = bcd2dec(r[0] & 0x7F);
  t.tm_min  = bcd2dec(r[1] & 0x7F);
  t.tm_hour = bcd2dec(r[2] & 0x3F);
  t.tm_mday = bcd2dec(r[3] & 0x3F);
  t.tm_mon  = bcd2dec(r[4] & 0x1F) - 1;
  t.tm_year = 100 + bcd2dec(r[6]);
  t.tm_isdst = 0;
  return t.tm_year >= 126 && t.tm_mon >= 0 && t.tm_mon < 12 &&
         t.tm_mday >= 1 && t.tm_mday <= 31 && t.tm_hour < 24 &&
         t.tm_min < 60 && t.tm_sec < 60;
}

// Acilista: modulun saatini kartin saati yap
void rtcdenSaatAl() {
  setenv("TZ", SAAT_DILIMI, 1);
  tzset();
  struct tm t;
  if (!rtcOku(t)) {
    Serial.println("[Saat] Modul saati ayarli degil, internet bekleniyor");
    return;
  }
  struct timeval tv = { mktime(&t), 0 };
  settimeofday(&tv, nullptr);
  Serial.printf("[Saat] Modulden alindi: %04d-%02d-%02d %02d:%02d:%02d\n",
                t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
}

// NTP saatini module tam saniye aninda yaz (ag gorevinde cagrilir, en fazla ~1 sn surer)
void rtcyeNtpYaz() {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  time_t hedef = tv.tv_sec + (tv.tv_usec > 900000 ? 2 : 1);
  struct tm t;
  localtime_r(&hedef, &t);

  rtcKayitYaz(0x8E, 0x00);                // yazma korumasi kapali
  rtcKayitYaz(0x80, 0x80);                // ayarlarken saati durdur
  rtcKayitYaz(0x8C, dec2bcd(t.tm_year - 100));
  rtcKayitYaz(0x88, dec2bcd(t.tm_mon + 1));
  rtcKayitYaz(0x86, dec2bcd(t.tm_mday));
  rtcKayitYaz(0x8A, t.tm_wday == 0 ? 7 : t.tm_wday);
  rtcKayitYaz(0x84, dec2bcd(t.tm_hour));  // 24 saat modu
  rtcKayitYaz(0x82, dec2bcd(t.tm_min));

  // Tam saniyeye kadar bekle (sonda kisa bir aktif bekleme)
  for (;;) {
    gettimeofday(&tv, nullptr);
    long long kalanUs = ((long long)hedef - tv.tv_sec) * 1000000LL - tv.tv_usec;
    if (kalanUs <= 0) break;
    if (kalanUs > 20000) vTaskDelay(pdMS_TO_TICKS((kalanUs - 15000) / 1000));
  }
  rtcKayitYaz(0x80, dec2bcd(t.tm_sec));   // saat bu anda yeniden baslar
  Serial.printf("[Saat] Internet saati module yazildi: %02d:%02d:%02d\n",
                t.tm_hour, t.tm_min, t.tm_sec);
}

void ntpGeldiBildirimi(struct timeval *) { ntpGeldi = true; }

// ------------------------------------------------------------------
//  Wi-Fi listesi: SD kartin kokundeki /wifi.txt
//    ag=Birinci_Ag        <- en oncelikli
//    sifre=...
//    ag=Ikinci_Ag
//    sifre=...
//  Kart acilista cevrede hangisi varsa listedeki SIRAYA gore ilkine baglanir.
//  gizli.h'deki ag her zaman listenin sonunda yedek olarak durur.
// ------------------------------------------------------------------
struct WifiAg { char ad[33]; char sifre[65]; };
#define WIFI_EN_FAZLA 6
WifiAg aglar[WIFI_EN_FAZLA];
int agSayisi = 0;

void agEkle(const char *ad, const char *sifre) {
  if (!ad[0] || agSayisi >= WIFI_EN_FAZLA) return;
  for (int i = 0; i < agSayisi; i++) if (!strcmp(aglar[i].ad, ad)) return;   // ayni ag iki kez olmasin
  strncpy(aglar[agSayisi].ad, ad, 32);       aglar[agSayisi].ad[32] = 0;
  strncpy(aglar[agSayisi].sifre, sifre, 64); aglar[agSayisi].sifre[64] = 0;
  agSayisi++;
}

void wifiListesiOku() {
  agSayisi = 0;
  if (sdVar) {
    File f = SD_MMC.open("/wifi.txt", FILE_READ);
    if (f) {
      String ad = "";
      while (f.available()) {
        String s = f.readStringUntil('\n');
        s.replace("\xEF\xBB\xBF", "");   // Not Defteri'nin UTF-8 imzasi
        s.trim();                         // \r ve bosluklar
        if (s.startsWith("ag="))         { if (ad.length()) agEkle(ad.c_str(), ""); ad = s.substring(3); ad.trim(); }
        else if (s.startsWith("sifre=") && ad.length()) {
          String p = s.substring(6); p.trim();
          agEkle(ad.c_str(), p.c_str());
          ad = "";
        }
      }
      if (ad.length()) agEkle(ad.c_str(), "");   // sifresiz ag
      f.close();
      Serial.printf("[WiFi] SD'deki wifi.txt'ten %d ag okundu\n", agSayisi);
    } else {
      Serial.println("[WiFi] SD'de wifi.txt yok, gizli.h kullaniliyor");
    }
  }
  agEkle(WIFI_ADI, WIFI_SIFRE);   // yedek
}

// Cevreyi tara, listedeki siraya gore gorunen ilk aga baglan (ag gorevinden cagrilir)
int sonAgIndeks = -1;   // en son denenen ag

void wifiSecVeBaglan() {
  // Otomatik yeniden baglanma acikken ESP32 eski aga durmadan baglanmaya calisir ve
  // tarama basarisiz olur (-1/-2). Taramadan once kapat, baglantiyi tamamen birak.
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, true);           // radyo acik kalsin, eski ag bilgisini unut
  vTaskDelay(pdMS_TO_TICKS(300));
  int n = WiFi.scanNetworks();
  for (int deneme = 0; n < 0 && deneme < 2; deneme++) {   // yine olmadiysa biraz bekleyip tekrar
    vTaskDelay(pdMS_TO_TICKS(700));
    n = WiFi.scanNetworks();
  }

  int secilen = -1;
  for (int i = 0; i < agSayisi && secilen < 0; i++)
    for (int j = 0; j < n; j++)
      if (WiFi.SSID(j) == aglar[i].ad) { secilen = i; break; }
  WiFi.scanDelete();

  if (secilen < 0) {
    // Hicbiri gorunmuyor ya da tarama olmadi: hep ayni agda takilmamak icin SIRAYLA dene
    secilen = (sonAgIndeks + 1) % agSayisi;
    if (n < 0) Serial.println("[WiFi] Tarama basarisiz, aglar sirayla deneniyor");
    else       Serial.printf("[WiFi] Listedeki aglarin hicbiri gorunmuyor (%d ag tarandi)\n", n);
  }
  sonAgIndeks = secilen;
  Serial.printf("[WiFi] Baglaniliyor: %s (%d. sirada)\n", aglar[secilen].ad, secilen + 1);
  WiFi.begin(aglar[secilen].ad, aglar[secilen].sifre);
  WiFi.setAutoReconnect(true);
}

// ------------------------------------------------------------------
//  Durum makinesi
// ------------------------------------------------------------------
unsigned long masadaDegisim = 0;    // ham deger degismeye basladigi an
unsigned long masadaOldugundan = 0; // masaya oturdugu an
unsigned long masadanKalkti = 0;    // masadan kalktigi an
unsigned long duraklamaBasi = 0;
unsigned long sonPir = 0;
unsigned long sonMolaHatirlatma = 0;
bool otoKilit = false;              // sifirlamadan sonra kalkip oturana kadar oto-baslatma yok

// Oturum istatistikleri
uint32_t isikToplam = 0, isikSayac = 0;
float    sicakToplam = 0; uint32_t sicakSayac = 0;
int      oturumGurultu = 0;
time_t   oturumBaslangic = 0;

void oturumIstatistikSifirla() {
  isikToplam = isikSayac = 0;
  sicakToplam = 0; sicakSayac = 0;
  oturumGurultu = 0;
  time_t simdi; time(&simdi);
  oturumBaslangic = (simdi > 1700000000) ? simdi : 0;
}

// ------------------------------------------------------------------
//  Elektrik kesintisi kurtarma: calisirken oturum her 15 sn'de kartin
//  kalici hafizasina (NVS, SD gerekmez) yazilir, oturum bitince silinir.
// ------------------------------------------------------------------
#define KURTARMA_SIHIR   0x5D0E5D01
#define KURTARMA_YAZ_SN  15
#define KURTARMA_SORU_MS 30000UL
struct KurtarmaKaydi {
  uint32_t sihir;
  uint8_t  mod;
  bool     manuel;
  uint32_t kalanSn, hedefSn, oturumSn;
  uint32_t isikToplam, isikSayac;
  float    sicakToplam;
  uint32_t sicakSayac;
  int32_t  oturumGurultu;
  int64_t  oturumBaslangic;
};
Preferences hafiza;
KurtarmaKaydi bekleyenKurtarma;
bool kurtarmaBekliyor = false;     // acilista "Devam?" sorusu ekranda
unsigned long kurtarmaBitis = 0;
bool kurtarmaKayitli = false;      // hafizada kayit var
uint8_t kurtarmaSayac = 0;
uint8_t kurtarmaSonMod = 255;

void kurtarmaYaz() {
  KurtarmaKaydi k = { KURTARMA_SIHIR, (uint8_t)d.mod, d.manuelDuraklatma,
                      d.kalanSn, d.hedefSn, d.oturumSn, isikToplam, isikSayac,
                      sicakToplam, sicakSayac, oturumGurultu, (int64_t)oturumBaslangic };
  hafiza.putBytes("oturum", &k, sizeof(k));
  kurtarmaKayitli = true;
  kurtarmaSonMod = d.mod;
  kurtarmaSayac = 0;
}

void kurtarmaSil() {
  if (!kurtarmaKayitli) return;
  hafiza.remove("oturum");
  kurtarmaKayitli = false;
  kurtarmaSonMod = 255;
}

// Kurulumda: hafizada yarim oturum var mi?
void kurtarmaOku() {
  KurtarmaKaydi k;
  if (hafiza.getBytesLength("oturum") != sizeof(k)) return;
  hafiza.getBytes("oturum", &k, sizeof(k));
  kurtarmaKayitli = true;
  if (k.sihir != KURTARMA_SIHIR || k.oturumSn < 60) { kurtarmaSil(); return; }   // bozuk ya da cok kisa
  bekleyenKurtarma = k;
  kurtarmaBekliyor = true;
  kurtarmaBitis = millis() + KURTARMA_SORU_MS;
  Serial.printf("[Kurtarma] Yarim kalan oturum bulundu: %lu dk. Devam icin dokun.\n",
                (unsigned long)(k.oturumSn / 60));
}

void oturumKaydet(bool tamamlandi) {
  kurtarmaSil();                 // oturum bitti, kesinti kaydina gerek yok
  if (d.oturumSn < 60) return;   // 1 dk'dan kisa denemeleri kaydetme
  OturumKaydi k;
  k.sureSn = d.oturumSn;
  k.tamamlandi = tamamlandi;
  k.ortIsik = isikSayac ? isikToplam / isikSayac : 0;
  k.ortSicaklik = sicakSayac ? sicakToplam / sicakSayac : NAN;
  k.gurultuOlay = oturumGurultu;
  k.baslangic = oturumBaslangic;
  xQueueSend(oturumKuyrugu, &k, 0);
  oturumuSdyeYaz(k.sureSn, k.tamamlandi, k.ortIsik, k.ortSicaklik, k.gurultuOlay, k.baslangic);
  d.bugunOturum++;
}

void calismaBaslat() {
  d.mod = CALISMA;
  d.hedefSn = ayar.calismaDk * 60;
  d.kalanSn = d.hedefSn;
  d.oturumSn = 0;
  d.manuelDuraklatma = false;
  oturumIstatistikSifirla();
  bipCal(BIP_CIFT);
  mesajGoster("Iyi calismalar!");
}

void duraklat(bool manuel) {
  d.mod = DURAKLADI;
  d.manuelDuraklatma = manuel;
  duraklamaBasi = millis();
  bipCal(BIP_KISA);
  mesajGoster(manuel ? "Duraklatildi" : "Masada yoksun");
}

void devamEt() {
  d.mod = CALISMA;
  d.manuelDuraklatma = false;
  bipCal(BIP_KISA);
  mesajGoster("Devam ediliyor");
}

void molaBaslat(bool tamamlandi) {
  oturumKaydet(tamamlandi);
  d.mod = MOLA;
  d.hedefSn = ayar.molaDk * 60;
  d.kalanSn = d.hedefSn;
  d.oturumSn = 0;
  d.bugunMola++;
  sonMolaHatirlatma = millis();
  bipCal(BIP_MOLA);
  mesajGoster("MOLA ZAMANI!", 6000);
}

void beklemeyeDon() {
  d.mod = BEKLEME;
  d.hedefSn = ayar.calismaDk * 60;
  d.kalanSn = d.hedefSn;
  d.oturumSn = 0;
  d.manuelDuraklatma = false;
}

void sifirla() {
  if (d.mod == CALISMA || d.mod == DURAKLADI) oturumKaydet(false);
  beklemeyeDon();
  otoKilit = true;
  bipCal(BIP_BITTI);
  mesajGoster("Sifirlandi");
}

void kisaDokunma() {
  switch (d.mod) {
    case BEKLEME:   calismaBaslat(); break;
    case CALISMA:   duraklat(true);  break;
    case DURAKLADI: devamEt();       break;
    case MOLA:      beklemeyeDon(); otoKilit = d.masada; bipCal(BIP_KISA); mesajGoster("Mola atlandi"); break;
  }
}

// Kurtarilan oturumu geri yukle: masaya oturunca kendiliginden devam eder
void kurtarmaDevam() {
  KurtarmaKaydi &k = bekleyenKurtarma;
  kurtarmaBekliyor = false;
  d.mod = DURAKLADI;
  d.manuelDuraklatma = false;
  d.kalanSn = k.kalanSn; d.hedefSn = k.hedefSn; d.oturumSn = k.oturumSn;
  isikToplam = k.isikToplam; isikSayac = k.isikSayac;
  sicakToplam = k.sicakToplam; sicakSayac = k.sicakSayac;
  oturumGurultu = k.oturumGurultu;
  oturumBaslangic = (time_t)k.oturumBaslangic;
  duraklamaBasi = millis();
  kurtarmaYaz();
  bipCal(BIP_CIFT, true);
  mesajGoster("Kaldigin yerden", 5000);
  Serial.println("[Kurtarma] Oturum geri yuklendi");
}

// Devam edilmezse yarim oturum kaybolmasin: gecmise "yarida kaldi" yaz
void kurtarmaVazgec() {
  KurtarmaKaydi &k = bekleyenKurtarma;
  kurtarmaBekliyor = false;
  d.oturumSn = k.oturumSn;
  isikToplam = k.isikToplam; isikSayac = k.isikSayac;
  sicakToplam = k.sicakToplam; sicakSayac = k.sicakSayac;
  oturumGurultu = k.oturumGurultu;
  oturumBaslangic = (time_t)k.oturumBaslangic;
  oturumKaydet(false);           // hafizadaki kaydi da siler
  beklemeyeDon();
  mesajGoster("Oturum kaydedildi");
  Serial.println("[Kurtarma] Devam edilmedi, oturum gecmise yazildi");
}

// Her saniye: calisirken hafizadaki kaydi taze tut, soru suresi dolduysa vazgec
void kurtarmaGuncelle() {
  if (kurtarmaBekliyor) {
    if ((long)(millis() - kurtarmaBitis) >= 0) kurtarmaVazgec();
    return;
  }
  if (d.mod == CALISMA || d.mod == DURAKLADI) {
    if (!kurtarmaKayitli || d.mod != kurtarmaSonMod || ++kurtarmaSayac >= KURTARMA_YAZ_SN) kurtarmaYaz();
  } else {
    kurtarmaSil();
  }
}

void sistemiKapat(unsigned long simdi);   // asagida tanimli

void komutUygula(const char *k) {
  Serial.printf("[Komut] %s\n", k);
  if (kurtarmaBekliyor) {
    // Ekranda "Devam?" sorusu varken: baslat/devam -> devam et, diger komutlar -> vazgec
    if (!strcmp(k, "baslat") || !strcmp(k, "devam")) { kurtarmaDevam(); return; }
    kurtarmaVazgec();
    if (!strcmp(k, "sifirla")) return;
  }
  if      (!strcmp(k, "baslat"))   { if (d.mod == BEKLEME) calismaBaslat(); else if (d.mod == DURAKLADI) devamEt(); }
  else if (!strcmp(k, "duraklat")) { if (d.mod == CALISMA) duraklat(true); }
  else if (!strcmp(k, "devam"))    { if (d.mod == DURAKLADI) devamEt(); }
  else if (!strcmp(k, "mola"))     { if (d.mod != MOLA) molaBaslat(false); }
  else if (!strcmp(k, "atla"))     { if (d.mod == MOLA) { beklemeyeDon(); otoKilit = d.masada; mesajGoster("Mola atlandi"); } }
  else if (!strcmp(k, "sifirla"))  { sifirla(); }
  else if (!strcmp(k, "bip"))      { bipCal(BIP_CIFT, true); mesajGoster("Merhaba :)"); }
  else if (!strcmp(k, "kapat"))    { sistemiKapat(millis()); }
}

// Her saniye cagrilir
void saniyeTik() {
  unsigned long simdi = millis();

  switch (d.mod) {
    case BEKLEME:
      if (ayar.otoBaslat && !otoKilit && !kurtarmaBekliyor && d.masada &&
          simdi - masadaOldugundan >= OTO_BASLAT_SN * 1000UL) {
        calismaBaslat();
      }
      break;

    case CALISMA:
      if (d.masada) {
        if (d.kalanSn > 0) d.kalanSn--;
        d.oturumSn++;
        d.bugunCalismaSn++;
        isikToplam += d.isikYuzde; isikSayac++;
        if (!isnan(d.sicaklik)) { sicakToplam += d.sicaklik; sicakSayac++; }
        if (d.kalanSn == 0) molaBaslat(true);
      } else if (simdi - masadanKalkti >= UZAKLASMA_SN * 1000UL) {
        duraklat(false);
      }
      break;

    case DURAKLADI:
      if (!d.manuelDuraklatma && d.masada) devamEt();
      else if (simdi - duraklamaBasi >= DURAKLAMA_ZAMAN_ASIMI_DK * 60000UL) {
        oturumKaydet(false);
        beklemeyeDon();
        mesajGoster("Oturum bitti");
      }
      break;

    case MOLA:
      if (d.kalanSn > 0) d.kalanSn--;
      if (d.kalanSn == 0) {
        beklemeyeDon();
        otoKilit = false;
        bipCal(BIP_BITTI);
        mesajGoster("Mola bitti!", 5000);
      } else if (d.masada && simdi - sonMolaHatirlatma >= 60000UL) {
        sonMolaHatirlatma = simdi;
        bipCal(BIP_HATIR);
        mesajGoster("Kalk, esnes :)");
      }
      break;
  }

  // Tarih / gun degisimi (NTP saati geldiyse)
  struct tm t;
  if (getLocalTime(&t, 0)) {
    char bugun[11];
    strftime(bugun, sizeof(bugun), "%Y-%m-%d", &t);
    if (d.tarih[0] && strcmp(bugun, d.tarih) != 0) {   // gece yarisi gecti
      d.bugunCalismaSn = 0; d.bugunMola = 0; d.bugunOturum = 0;
      d.gunYuklendi = false;
    }
    strcpy(d.tarih, bugun);
  }

  kurtarmaGuncelle();

  // Dakikalik ozet (SD + Firebase grafikleri)
  if (d.masada) dkMasadaSn++;
  dkIsikToplam += d.isikYuzde;
  if (++dkSaniye >= 60) {
    dakikaOzeti();
    dkSaniye = 0; dkMasadaSn = 0; dkIsikToplam = 0; dkGurultu = 0;
  }
}

// ------------------------------------------------------------------
//  LCD ekrani
// ------------------------------------------------------------------
uint8_t bilgiSirasi = 0;
unsigned long sonBilgiDegisim = 0;

void ekranGuncelle() {
  char s1[17], s2[17];

  // Elektrik kesintisinden sonra: "Devam?" sorusu
  if (kurtarmaBekliyor) {
    long kalan = (long)(kurtarmaBitis - millis()) / 1000 + 1;
    if (kalan < 0) kalan = 0;
    snprintf(s1, sizeof(s1), "Yarim oturum%3lud", (unsigned long)(bekleyenKurtarma.oturumSn / 60));
    snprintf(s2, sizeof(s2), "Devam? Dokun %2ld", kalan);
    satirYaz(0, s1);
    satirYaz(1, s2);
    return;
  }

  // 1. satir: mod + sure
  if (millis() < geciciUstBitis) {
    snprintf(s1, sizeof(s1), "%s", geciciUst);
  } else if (d.mod == BEKLEME) {
    snprintf(s1, sizeof(s1), "%s", d.masada ? "HAZIR - Basla?" : "BEKLENIYOR");
  } else {
    snprintf(s1, sizeof(s1), "%-10s %02lu:%02lu", MOD_LCD[d.mod],
             (unsigned long)(d.kalanSn / 60), (unsigned long)(d.kalanSn % 60));
  }

  // 2. satir: once gecici mesaj, sonra sirayla bilgi/uyarilar
  if (millis() < geciciBitis) {
    snprintf(s2, sizeof(s2), "%s", geciciMesaj);
  } else {
    const int ADET = 6;
    if (millis() - sonBilgiDegisim > 3000) { sonBilgiDegisim = millis(); bilgiSirasi++; }
    bool calisiyor = (d.mod == CALISMA);
    for (int deneme = 0; deneme < ADET; deneme++) {
      uint8_t i = (bilgiSirasi + deneme) % ADET;
      bool gosterildi = true;
      switch (i) {
        case 0: snprintf(s2, sizeof(s2), "Bugun: %lusa %02lud",
                         (unsigned long)(d.bugunCalismaSn / 3600),
                         (unsigned long)((d.bugunCalismaSn % 3600) / 60)); break;
        case 1: if (isnan(d.sicaklik)) gosterildi = false;
                else snprintf(s2, sizeof(s2), "%.1f%cC  Nem %%%.0f", d.sicaklik, (char)223, d.nem); break;
        case 2: snprintf(s2, sizeof(s2), "Isik %%%d Mola:%u", d.isikYuzde, d.bugunMola); break;
        case 3: if (calisiyor && d.isikYuzde < ISIK_ESIK_YUZDE) snprintf(s2, sizeof(s2), "! Isik yetersiz");
                else gosterildi = false; break;
        case 4: if (d.gurultu >= GURULTU_ESIK) snprintf(s2, sizeof(s2), "! Ortam gurultu");
                else if (!isnan(d.sicaklik) && d.sicaklik > SICAK_ESIK_C) snprintf(s2, sizeof(s2), "! Ortam sicak");
                else gosterildi = false; break;
        case 5: snprintf(s2, sizeof(s2), "%s", bulutTamam ? "Bulut: bagli" : (wifiBagli ? "WiFi: bagli" : "WiFi: yok"));
                break;
      }
      if (gosterildi) { if (deneme) bilgiSirasi = i; break; }
    }
  }

  satirYaz(0, s1);
  satirYaz(1, s2);
}

// ------------------------------------------------------------------
//  Firebase (ag gorevi, cekirdek 0'da calisir)
// ------------------------------------------------------------------
WiFiClientSecure tlsIstemci;

int fbIstek(const char *yontem, const String &yol, const String &govde, String *cevap) {
  HTTPClient http;
  String url = String(FB_URL) + yol + ".json";
  if (!http.begin(tlsIstemci, url)) return -1;
  http.setTimeout(6000);
  http.addHeader("Content-Type", "application/json");
  int kod = http.sendRequest(yontem, govde);
  if (cevap && kod > 0) *cevap = http.getString();
  http.end();
  return kod;
}

// Basit JSON okuyucular (anahtar adlari benzersiz oldugu icin yeterli)
bool jsonSayi(const String &j, const char *anahtar, float &deger) {
  String a = String("\"") + anahtar + "\":";
  int i = j.indexOf(a);
  if (i < 0) return false;
  deger = j.substring(i + a.length()).toFloat();
  return true;
}
// Buyuk sayilar (komutId = zaman damgasi ms) icin double
bool jsonDouble(const String &j, const char *anahtar, double &deger) {
  String a = String("\"") + anahtar + "\":";
  int i = j.indexOf(a);
  if (i < 0) return false;
  deger = j.substring(i + a.length()).toDouble();
  return true;
}
bool jsonBool(const String &j, const char *anahtar, bool &deger) {
  String a = String("\"") + anahtar + "\":";
  int i = j.indexOf(a);
  if (i < 0) return false;
  deger = j.substring(i + a.length()).startsWith("true");
  return true;
}
bool jsonMetin(const String &j, const char *anahtar, char *hedef, size_t boy) {
  String a = String("\"") + anahtar + "\":\"";
  int i = j.indexOf(a);
  if (i < 0) return false;
  int bas = i + a.length();
  int son = j.indexOf('"', bas);
  if (son < 0) return false;
  strncpy(hedef, j.substring(bas, son).c_str(), boy - 1);
  hedef[boy - 1] = 0;
  return true;
}

String sayiVeyaNull(float f, int ondalik = 1) {
  return isnan(f) ? String("null") : String(f, ondalik);
}

bool oturumGonder(const OturumKaydi &k) {
  String g = "{";
  g += "\"sureSn\":" + String(k.sureSn) + ",";
  g += "\"tamamlandi\":" + String(k.tamamlandi ? "true" : "false") + ",";
  g += "\"ortIsik\":" + String(k.ortIsik) + ",";
  g += "\"ortSicaklik\":" + sayiVeyaNull(k.ortSicaklik) + ",";
  g += "\"gurultu\":" + String(k.gurultuOlay) + ",";
  if (k.baslangic) g += "\"baslangic\":" + String((uint64_t)k.baslangic * 1000ULL) + ",";
  g += "\"bitis\":{\".sv\":\"timestamp\"}}";
  return fbIstek("POST", "/smartdesk/oturumlar", g, nullptr) == 200;
}

// Sistem kapatilirken: bekleyen oturumlari ve "KAPALI" durumunu gonder.
// Wi-Fi acik kalir ki uygulamadan "ac" komutu gelebilsin.
void kapanisiGonder() {
  {
    OturumKaydi k;
    for (int i = 0; i < 10 && xQueuePeek(oturumKuyrugu, &k, 0) == pdTRUE; i++) {
      if (!oturumGonder(k)) break;
      xQueueReceive(oturumKuyrugu, &k, 0);
    }
    // Son durum + gunun son toplami (coklu yol PATCH)
    Durum s;
    xSemaphoreTake(kilit, portMAX_DELAY);
    s = paylasilan;
    xSemaphoreGive(kilit);
    String g = "{\"durum/mod\":\"KAPALI\",\"durum/masada\":false,\"durum/kalanSn\":0,"
               "\"durum/guncelleme\":{\".sv\":\"timestamp\"}";
    if (s.tarih[0] && s.gunYuklendi) {
      g += ",\"gunluk/" + String(s.tarih) + "\":{";
      g += "\"calismaSn\":" + String(s.bugunCalismaSn) + ",";
      g += "\"molaSayisi\":" + String(s.bugunMola) + ",";
      g += "\"oturumSayisi\":" + String(s.bugunOturum) + "}";
    }
    g += "}";
    fbIstek("PATCH", "/smartdesk", g, nullptr);
  }
  agKapandi = true;
  Serial.println("[Sistem] Son durum buluta gonderildi");
}

// ------------------------------------------------------------------
//  SD -> Firebase senkronizasyonu (ag gorevinde)
//  /log/senk.txt = "YYYY-MM-DD;bayt" : o gunun dosyasinda nereye kadar yuklendi.
//  Baglanti varken 20 sn'de bir yeni satirlari 30'arli paketler halinde yukler;
//  internet uzun sure kopmussa gelince aradaki gunleri de sirayla tamamlar.
//  Ayni dakika iki kez yuklense de sorun olmaz (ayni anahtarin ustune yazilir).
// ------------------------------------------------------------------
#define SENK_PAKET 30
char     senkTarih[11] = "";
uint32_t senkKonum = 0;
bool     senkYuklendi = false;

void gunIleri(char *tarih) {
  struct tm t = {};
  t.tm_year = atoi(tarih) - 1900;
  t.tm_mon  = atoi(tarih + 5) - 1;
  t.tm_mday = atoi(tarih + 8) + 1;
  t.tm_hour = 12;
  mktime(&t);
  strftime(tarih, 11, "%Y-%m-%d", &t);
}

// CSV satiri -> "2026-12-13/14:32":{...}  (baslik ya da bozuk satirsa bos)
String olcumSatiriJson(const String &s) {
  String p[10];
  int n = 0, bas = 0;
  for (int i = 0; i <= (int)s.length() && n < 10; i++) {
    if (i == (int)s.length() || s[i] == ';') { p[n++] = s.substring(bas, i); bas = i + 1; }
  }
  if (n < 9 || p[0].length() != 10 || p[1].length() != 5 || p[1][2] != ':') return "";
  for (int i = 3; i <= 8; i++) {
    p[i].trim();
    p[i].replace(',', '.');
    if (!p[i].length()) p[i] = "null";
  }
  return String("\"") + p[0] + "/" + p[1] + "\":{\"mod\":\"" + p[2] + "\",\"masadaSn\":" + p[3] +
         ",\"isik\":" + p[4] + ",\"sicaklik\":" + p[5] + ",\"nem\":" + p[6] +
         ",\"gurultu\":" + p[7] + ",\"mesafe\":" + p[8] + "}";
}

void senkIsaretiYaz() {
  File f = SD_MMC.open("/log/senk.txt", FILE_WRITE);
  if (f) { f.printf("%s;%lu\n", senkTarih, (unsigned long)senkKonum); f.close(); }
}

// Bir paket yukler. Hemen devam edilecek is varsa true doner.
bool sdSenkronAdim() {
  struct tm t;
  if (!sdVar || !getLocalTime(&t, 0)) return false;
  char bugun[11];
  strftime(bugun, sizeof(bugun), "%Y-%m-%d", &t);

  String govde = "{";
  int adet = 0;
  bool dosyaBitti = true;
  uint32_t yeniKonum = senkKonum;

  xSemaphoreTake(sdKilit, portMAX_DELAY);
  if (!sdVar) { xSemaphoreGive(sdKilit); return false; }
  if (!senkYuklendi) {
    File m = SD_MMC.open("/log/senk.txt", FILE_READ);
    if (m) {
      String s = m.readStringUntil('\n');
      m.close();
      int ayr = s.indexOf(';');
      if (ayr == 10) { strncpy(senkTarih, s.c_str(), 10); senkTarih[10] = 0; senkKonum = s.substring(11).toInt(); }
    }
    if (!senkTarih[0] || strcmp(senkTarih, bugun) > 0) { strcpy(senkTarih, bugun); senkKonum = 0; }
    senkYuklendi = true;
    yeniKonum = senkKonum;
    Serial.printf("[Senk] %s tarihinden itibaren kontrol ediliyor\n", senkTarih);
  }
  char yol[32];
  snprintf(yol, sizeof(yol), "/log/%s.csv", senkTarih);
  File f = SD_MMC.open(yol, FILE_READ);
  if (f) {
    if (yeniKonum > f.size()) yeniKonum = 0;   // dosya degismis
    f.seek(yeniKonum);
    while (adet < SENK_PAKET && f.available()) {
      String s = f.readStringUntil('\n');
      yeniKonum = f.position();
      s.trim();
      String j = olcumSatiriJson(s);
      if (j.length()) { if (adet) govde += ","; govde += j; adet++; }
    }
    dosyaBitti = !f.available();
    f.close();
  }
  xSemaphoreGive(sdKilit);

  if (adet > 0) {
    govde += "}";
    int kod = fbIstek("PATCH", "/smartdesk/olcumler", govde, nullptr);
    if (kod == 400) Serial.printf("[Senk] %s: bozuk satirlar atlandi\n", senkTarih);
    else if (kod != 200) { Serial.printf("[Senk] yuklenemedi: %d\n", kod); return false; }
  }

  bool gunGecti = dosyaBitti && strcmp(senkTarih, bugun) < 0;
  bool degisti = (yeniKonum != senkKonum) || gunGecti;
  if (adet) Serial.printf("[Senk] %s: %d olcum buluta yuklendi\n", senkTarih, adet);
  senkKonum = yeniKonum;
  if (gunGecti) { gunIleri(senkTarih); senkKonum = 0; }
  if (degisti) {
    xSemaphoreTake(sdKilit, portMAX_DELAY);
    if (sdVar) senkIsaretiYaz();
    xSemaphoreGive(sdKilit);
  }
  return gunGecti || adet == SENK_PAKET;
}

double sonKomutId = -1;

// Kapaliyken: 3 sn'de bir "ac" komutu var mi bak, 20 sn'de bir "hala buradayim" de
void kapaliAgDongusu() {
  static unsigned long sonBakis = 0, sonNabiz = 0;
  if (WiFi.status() != WL_CONNECTED) {
    wifiBagli = false;
    if (millis() - kapanmaZamani > 10000) agKapandi = true;   // bulut yoksa bekleme
    return;
  }
  wifiBagli = true;
  if (!agKapandi) { kapanisiGonder(); sonNabiz = millis(); return; }

  unsigned long simdi = millis();
  if (simdi - sonBakis >= 3000) {
    sonBakis = simdi;
    String j;
    if (fbIstek("GET", "/smartdesk/kontrol/komut", "", &j) == 200) {
      double id; char islem[16];
      if (jsonDouble(j, "komutId", id) && jsonMetin(j, "islem", islem, sizeof(islem)) && id != sonKomutId) {
        sonKomutId = id;
        if (!strcmp(islem, "ac")) { Serial.println("[Komut] ac"); acKomutuGeldi = true; }
      }
    }
  }
  if (simdi - sonNabiz >= 20000) {
    sonNabiz = simdi;
    fbIstek("PATCH", "/smartdesk/durum",
            "{\"mod\":\"KAPALI\",\"guncelleme\":{\".sv\":\"timestamp\"}}", nullptr);
  }
}

void agGorevi(void *) {
  tlsIstemci.setInsecure();   // sertifika dogrulamasi yok (ogrenci projesi icin yeterli)
  bool ilkKurulum = false;
  char yuklenenTarih[11] = "";
  unsigned long sonGonderim = 0, sonKontrol = 0;
  unsigned long kopmaBasi = 0;
  unsigned long sonSenk = 0;
  unsigned long sonRtcYazma = 0;

  wifiSecVeBaglan();

  for (;;) {
    if (sistemKapali) {
      kapaliAgDongusu();
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    wifiBagli = (WiFi.status() == WL_CONNECTED);
    if (!wifiBagli) {
      bulutTamam = false;
      // 20 sn baglanamazsa yeniden tara: belki oncelikli ag geldi ya da baska aga gecmek gerek
      if (!kopmaBasi) {
        kopmaBasi = millis();
        Serial.println("[WiFi] Baglanti yok, 20 sn icinde gelmezse diger aglar denenecek");
      }
      else if (millis() - kopmaBasi > 20000) { wifiSecVeBaglan(); kopmaBasi = millis(); }
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }
    if (kopmaBasi) {
      kopmaBasi = 0;
      Serial.printf("[WiFi] Baglandi: %s\n", WiFi.SSID().c_str());
    }

    if (!ilkKurulum) {
      sntp_set_time_sync_notification_cb(ntpGeldiBildirimi);
      configTzTime(SAAT_DILIMI, "pool.ntp.org", "time.google.com");
      ilkKurulum = true;
    }

    // Internet saati geldiyse saat modulunu duzelt (ilk seferde, sonra en fazla 6 saatte bir)
    if (ntpGeldi) {
      ntpGeldi = false;
      if (rtcVar && (sonRtcYazma == 0 || millis() - sonRtcYazma >= 6UL * 3600000UL)) {
        rtcyeNtpYaz();
        sonRtcYazma = millis();
      }
    }

    unsigned long simdi = millis();

    // ---- 1) Komut ve ayarlari oku ----
    if (simdi - sonKontrol >= 2500) {
      sonKontrol = simdi;
      String j;
      int kod = fbIstek("GET", "/smartdesk/kontrol", "", &j);
      bulutTamam = (kod == 200);
      if (kod == 200) {
        if (j.indexOf("\"calismaDk\"") < 0) {
          // Ayarlar hic yok -> varsayilanlari yaz
          fbIstek("PUT", "/smartdesk/kontrol/ayarlar",
                  "{\"calismaDk\":25,\"molaDk\":5,\"mesafeCm\":60,\"buzzer\":true,\"otoBaslat\":true}", nullptr);
        } else {
          Ayarlar a; float f; bool b;
          if (jsonSayi(j, "calismaDk", f)) a.calismaDk = constrain((int)f, 1, 180);
          if (jsonSayi(j, "molaDk", f))    a.molaDk    = constrain((int)f, 1, 60);
          if (jsonSayi(j, "mesafeCm", f))  a.mesafeCm  = constrain((int)f, 10, 300);
          if (jsonBool(j, "buzzer", b))    a.buzzer    = b;
          if (jsonBool(j, "otoBaslat", b)) a.otoBaslat = b;
          xSemaphoreTake(kilit, portMAX_DELAY);
          gelenAyar = a; yeniAyarVar = true;
          xSemaphoreGive(kilit);
        }
        double id;
        char islem[16];
        if (jsonDouble(j, "komutId", id) && jsonMetin(j, "islem", islem, sizeof(islem))) {
          if (sonKomutId < 0) sonKomutId = id;            // acilistaki eski komutu yok say
          else if (id != sonKomutId) {
            sonKomutId = id;
            xSemaphoreTake(kilit, portMAX_DELAY);
            strcpy(gelenKomut, islem);
            xSemaphoreGive(kilit);
          }
        } else if (sonKomutId < 0) sonKomutId = 0;
      }
    }

    // ---- 2) Durumu gonder ----
    if (simdi - sonGonderim >= 3000) {
      sonGonderim = simdi;
      Durum s;
      xSemaphoreTake(kilit, portMAX_DELAY);
      s = paylasilan;
      xSemaphoreGive(kilit);

      // Bugunun kaydi buluttan henuz alinmadiysa al (yeniden baslatmada kaybolmasin)
      if (s.tarih[0] && strcmp(s.tarih, yuklenenTarih) != 0) {
        String j;
        int kod = fbIstek("GET", String("/smartdesk/gunluk/") + s.tarih, "", &j);
        if (kod == 200) {
          float c = 0, m = 0, o = 0;
          jsonSayi(j, "calismaSn", c); jsonSayi(j, "molaSayisi", m); jsonSayi(j, "oturumSayisi", o);
          xSemaphoreTake(kilit, portMAX_DELAY);
          uzakCalismaSn = c; uzakMola = m; uzakOturum = o; uzakGunlukHazir = true;
          xSemaphoreGive(kilit);
          strcpy(yuklenenTarih, s.tarih);
        }
      }

      String g = "{\"durum\":{";
      g += "\"mod\":\"" + String(MOD_ADI[s.mod]) + "\",";
      g += "\"masada\":" + String(s.masada ? "true" : "false") + ",";
      g += "\"hareket\":" + String(s.hareket ? "true" : "false") + ",";
      g += "\"kalanSn\":" + String(s.kalanSn) + ",";
      g += "\"hedefSn\":" + String(s.hedefSn) + ",";
      g += "\"oturumSn\":" + String(s.oturumSn) + ",";
      g += "\"bugunCalismaSn\":" + String(s.bugunCalismaSn) + ",";
      g += "\"bugunMola\":" + String(s.bugunMola) + ",";
      g += "\"bugunOturum\":" + String(s.bugunOturum) + ",";
      g += "\"isik\":" + String(s.isikYuzde) + ",";
      g += "\"isikHam\":" + String(s.isikHam) + ",";
      g += "\"sicaklik\":" + sayiVeyaNull(s.sicaklik) + ",";
      g += "\"nem\":" + sayiVeyaNull(s.nem, 0) + ",";
      g += "\"gurultu\":" + String(s.gurultu) + ",";
      g += "\"mesafe\":" + sayiVeyaNull(s.mesafe < 0 ? NAN : s.mesafe) + ",";
      g += "\"guncelleme\":{\".sv\":\"timestamp\"}}";
      if (s.tarih[0] && s.gunYuklendi) {
        g += ",\"gunluk/" + String(s.tarih) + "\":{";
        g += "\"calismaSn\":" + String(s.bugunCalismaSn) + ",";
        g += "\"molaSayisi\":" + String(s.bugunMola) + ",";
        g += "\"oturumSayisi\":" + String(s.bugunOturum) + "}";
      }
      g += "}";
      int kod = fbIstek("PATCH", "/smartdesk", g, nullptr);
      bulutTamam = (kod == 200);
      if (kod != 200) Serial.printf("[Firebase] durum gonderilemedi: %d\n", kod);
    }

    // ---- 3) Bitmis oturumlari gonder ----
    OturumKaydi k;
    if (xQueuePeek(oturumKuyrugu, &k, 0) == pdTRUE && oturumGonder(k))
      xQueueReceive(oturumKuyrugu, &k, 0);   // basariliysa kuyruktan cikar

    // ---- 4) Dakikalik olcumleri gonder (uygulamadaki grafikler) ----
    //  /smartdesk/olcumler/YYYY-MM-DD/HH:MM
    OlcumKaydi o;
    if (xQueuePeek(olcumKuyrugu, &o, 0) == pdTRUE) {
      String g = "{";
      g += "\"mod\":\"" + String(MOD_ADI[o.mod]) + "\",";
      g += "\"masadaSn\":" + String(o.masadaSn) + ",";
      g += "\"isik\":" + String(o.isik) + ",";
      g += "\"sicaklik\":" + sayiVeyaNull(o.sicaklik) + ",";
      g += "\"nem\":" + sayiVeyaNull(o.nem, 0) + ",";
      g += "\"gurultu\":" + String(o.gurultu) + ",";
      g += "\"mesafe\":" + sayiVeyaNull(o.mesafe, 0) + "}";
      int kod = fbIstek("PUT", String("/smartdesk/olcumler/") + o.tarih + "/" + o.saat, g, nullptr);
      if (kod == 200) xQueueReceive(olcumKuyrugu, &o, 0);
      else Serial.printf("[Firebase] olcum gonderilemedi: %d\n", kod);
    }

    // ---- 5) SD'deki olcumleri buluta yukle (kopukluk sonrasi eksikler dahil) ----
    if (sdVar && millis() - sonSenk >= 20000) {
      if (!sdSenkronAdim()) sonSenk = millis();   // is kaldiysa bir sonraki turda hemen devam
    }

    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

// ------------------------------------------------------------------
//  Kurulum
// ------------------------------------------------------------------
void setup() {
  Serial.begin(115200);

  pinMode(SES_PIN, INPUT);
  pinMode(ISIK_PIN, INPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(DOKUNMA_PIN, INPUT_PULLDOWN);   // kablo cikarsa pin bosta kalip "basili" okumasin
  pinMode(ECHO_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin();
  lcd.init();
  lcd.backlight();
  satirYaz(0, "   SmartDesk");
  satirYaz(1, " Nebula Takimi");

  dht.begin();
  kilit = xSemaphoreCreateMutex();
  oturumKuyrugu = xQueueCreate(10, sizeof(OturumKaydi));
  olcumKuyrugu  = xQueueCreate(30, sizeof(OlcumKaydi));   // SD yokken: internet kopunca 30 dk bekletir
  sdKilit       = xSemaphoreCreateMutex();

  rtcVar = rtcBaslat();
  if (rtcVar) rtcdenSaatAl();
  else Serial.println("[Saat] DS1302 modulu bulunamadi, saat internetten alinacak");

  sdVar = sdBaslat();
  satirYaz(1, sdVar ? "  SD kart hazir" : " Nebula Takimi");
  if (!sdVar) Serial.println("[SD] Kart yok ya da okunamadi, kayit tutulmayacak");

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  wifiListesiOku();               // baglanti ag gorevinde (tarama birkac sn surer)

  beklemeyeDon();
  bipCal(BIP_CIFT, true);
  delay(1500);
  lcd.clear();
  lcdOnceki[0][0] = lcdOnceki[1][0] = 0;

  hafiza.begin("smartdesk", false);
  kurtarmaOku();                  // elektrik kesintisinden kalan oturum var mi?
  if (kurtarmaBekliyor) bipCal(BIP_HATIR, true);

  xTaskCreatePinnedToCore(agGorevi, "ag", 16384, nullptr, 1, nullptr, 0);
}

// ------------------------------------------------------------------
//  Ana dongu
// ------------------------------------------------------------------
unsigned long sonSaniye = 0, sonMesafe = 0, sonDht = 0, sonEkran = 0, sonPaylasim = 0;
unsigned long sonGurultuPencere = 0, sonLog = 0;
int gurultuSayac = 0;
bool oncekiSes = false;
bool oncekiDokunma = false;
unsigned long dokunmaBasi = 0;
unsigned long sonDokunmaYuksek = 0;
#define DOKUNMA_KESINTI_MS 200   // bu kadardan kisa kopmalar "birakildi" sayilmaz

// TTP223B bazen bir anligina dokunmayi kaybediyor; kisa kopmalari yut
bool dokunmaOku(unsigned long simdi) {
  if (digitalRead(DOKUNMA_PIN) == HIGH) { sonDokunmaYuksek = simdi; return true; }
  return oncekiDokunma && (simdi - sonDokunmaYuksek < DOKUNMA_KESINTI_MS);
}
bool uzunUyariVerildi = false;
unsigned long kapanmaBasi = 0;
bool lcdKapandi = false;
bool kapaliyken_birakildi = false;

// 7 sn basili tutulunca: oturumu kaydet, buluta son durumu gonder, her seyi kapat
void sistemiKapat(unsigned long simdi) {
  Serial.println("[Sistem] Kapatiliyor...");
  if (d.mod == CALISMA || d.mod == DURAKLADI) oturumKaydet(false);
  if (d.mod != BEKLEME) beklemeyeDon();
  xSemaphoreTake(kilit, portMAX_DELAY);
  paylasilan = d;                 // ag gorevi gunun son toplamini bununla gonderir
  xSemaphoreGive(kilit);
  agKapandi = false;
  acKomutuGeldi = false;
  kapanmaZamani = simdi;
  sistemKapali = true;
  kapanmaBasi = simdi;
  lcdKapandi = false;
  kapaliyken_birakildi = false;
  geciciUstBitis = geciciBitis = 0;
  satirYaz(0, "  Kapaniyor...");
  satirYaz(1, "Kaydediliyor...");
  bipCal(BIP_KAPAN, true);
}

void yenidenAc(const char *neden) {
  Serial.printf("[Sistem] Aciliyor (%s)...\n", neden);
  lcd.backlight();
  satirYaz(0, "   Aciliyor...");
  bipCal(BIP_ACIL, true);
  unsigned long t = millis();
  while (millis() - t < 700) { buzzerGuncelle(); delay(5); }
  digitalWrite(BUZZER_PIN, LOW);
  ESP.restart();                // her seyi temiz baslat (sensorler, sayac, gunluk)
}

// Kapaliyken: dokunmatigi ve uygulamadan gelen "ac" komutunu dinle
void kapaliDongu(unsigned long simdi) {
  if (acKomutuGeldi) yenidenAc("uygulama");
  buzzerGuncelle();
  if (!lcdKapandi && !calanMelodi && (agKapandi || simdi - kapanmaBasi > 12000)) {
    lcd.clear();
    lcd.noBacklight();
    lcdOnceki[0][0] = lcdOnceki[1][0] = 0;
    digitalWrite(BUZZER_PIN, LOW);
    lcdKapandi = true;
    Serial.println("[Sistem] Kapali. Acmak icin dokunmatige 2 sn basili tut.");
  }
  bool dokunma = dokunmaOku(simdi);
  if (!dokunma) kapaliyken_birakildi = true;     // 7 sn'lik basistan parmak cekilmeli
  if (dokunma && !oncekiDokunma) {
    dokunmaBasi = simdi;
    Serial.printf("[Dokunma] kapaliyken basildi (ekran %s)\n", lcdKapandi ? "kapali" : "henuz kapanmadi");
  }
  if (!dokunma && oncekiDokunma)
    Serial.printf("[Dokunma] kapaliyken birakildi (%lu ms, acmak icin %d ms gerek)\n", simdi - dokunmaBasi, ACILMA_MS);
  if (lcdKapandi && kapaliyken_birakildi && dokunma && simdi - dokunmaBasi >= ACILMA_MS)
    yenidenAc("dokunmatik");
  oncekiDokunma = dokunma;
  delay(20);
}

void loop() {
  unsigned long simdi = millis();
  if (sistemKapali) { kapaliDongu(simdi); return; }
  buzzerGuncelle();

  // ---- Dokunmatik buton ----
  //  < 3 sn birak  : kisa dokunma
  //  3-7 sn birak  : sifirla
  //  7 sn tut      : sistemi kapat
  bool dokunma = dokunmaOku(simdi);
  if (dokunma && !oncekiDokunma) {
    dokunmaBasi = simdi;
    uzunUyariVerildi = false;
    Serial.println("[Dokunma] basildi");
  }
  if (dokunma) {
    unsigned long sure = simdi - dokunmaBasi;
    if (sure >= KAPANMA_MS) {
      Serial.println("[Dokunma] 7 sn -> kapat");
      sistemiKapat(simdi);
      oncekiDokunma = true;
      return;
    }
    if (sure >= UZUN_BASMA_MS) {
      if (!uzunUyariVerildi) { uzunUyariVerildi = true; bipCal(BIP_KISA, true); }
      char m[17];
      snprintf(m, sizeof(m), "Kapanis: %lu sn", (KAPANMA_MS - sure) / 1000 + 1);
      snprintf(geciciUst, sizeof(geciciUst), "Birak: Sifirla");
      geciciUstBitis = simdi + 300;
      mesajGoster(m, 300);
    }
  }
  if (!dokunma && oncekiDokunma) {
    unsigned long sure = simdi - dokunmaBasi;
    Serial.printf("[Dokunma] birakildi (%lu ms)\n", sure);
    geciciUstBitis = geciciBitis = 0;
    if (kurtarmaBekliyor) {                      // "Devam?" sorusu: kisa = devam, uzun = vazgec
      if (sure >= UZUN_BASMA_MS) kurtarmaVazgec();
      else if (sure > 30)        kurtarmaDevam();
    }
    else if (sure >= UZUN_BASMA_MS) sifirla();
    else if (sure > 30)        kisaDokunma();
  }
  oncekiDokunma = dokunma;

  // ---- Ses (KY-038): 10 sn'lik pencerede olay say ----
  bool ses = digitalRead(SES_PIN) == HIGH;
  if (ses && !oncekiSes) { gurultuSayac++; dkGurultu++; if (d.mod == CALISMA) oturumGurultu++; }
  oncekiSes = ses;
  if (simdi - sonGurultuPencere >= 10000) {
    sonGurultuPencere = simdi;
    d.gurultu = gurultuSayac;
    gurultuSayac = 0;
  }

  // ---- PIR ----
  d.hareket = digitalRead(PIR_PIN) == HIGH;
  if (d.hareket) sonPir = simdi;

  // ---- Mesafe ve masada olma ----
  if (simdi - sonMesafe >= 150) {
    sonMesafe = simdi;
    mesafeTampon[mesafeIndex] = mesafeOlcTek();
    mesafeIndex = (mesafeIndex + 1) % 5;
    d.mesafe = medyanMesafe();

    bool ham;
    if (d.mesafe > 0) ham = d.mesafe < ayar.mesafeCm;
    else              ham = (simdi - sonPir < 10000);   // ultrasonik okuyamazsa PIR'e guven

    if (ham != d.masada) {
      if (!masadaDegisim) masadaDegisim = simdi;
      if (simdi - masadaDegisim >= (ham ? 1500UL : 3000UL)) {
        d.masada = ham;
        masadaDegisim = 0;
        if (ham) masadaOldugundan = simdi;
        else   { masadanKalkti = simdi; otoKilit = false; }
      }
    } else masadaDegisim = 0;
  }

  // ---- Isik ----
  d.isikHam = analogRead(ISIK_PIN);
  int yuzde = map(d.isikHam, 0, 4095, 0, 100);
  d.isikYuzde = ISIK_TERS ? 100 - yuzde : yuzde;

  // ---- DHT22 (en az 2 sn arayla okunmali) ----
  if (simdi - sonDht >= 2500) {
    sonDht = simdi;
    float t = dht.readTemperature(), h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) { d.sicaklik = t; d.nem = h; }
  }

  // ---- Buluttan gelenler ----
  char komut[16] = "";
  xSemaphoreTake(kilit, portMAX_DELAY);
  if (yeniAyarVar) {
    bool degisti = gelenAyar.calismaDk != ayar.calismaDk || gelenAyar.molaDk != ayar.molaDk;
    ayar = gelenAyar; yeniAyarVar = false;
    if (degisti && d.mod == BEKLEME) beklemeyeDon();   // yeni sure ekrana yansisin
  }
  if (gelenKomut[0]) { strcpy(komut, gelenKomut); gelenKomut[0] = 0; }
  if (uzakGunlukHazir) {
    uzakGunlukHazir = false;
    d.bugunCalismaSn += uzakCalismaSn;
    d.bugunMola      += uzakMola;
    d.bugunOturum    += uzakOturum;
    d.gunYuklendi = true;
  }
  xSemaphoreGive(kilit);
  if (komut[0]) komutUygula(komut);

  // ---- Saniye sayaci ----
  if (simdi - sonSaniye >= 1000) {
    sonSaniye += 1000;
    if (simdi - sonSaniye > 3000) sonSaniye = simdi;   // uzun gecikmeden sonra yakalama
    saniyeTik();
  }

  // ---- Ekran ----
  if (simdi - sonEkran >= 250) { sonEkran = simdi; ekranGuncelle(); }

  // ---- Ag gorevine anlik goruntu ----
  if (simdi - sonPaylasim >= 500) {
    sonPaylasim = simdi;
    xSemaphoreTake(kilit, portMAX_DELAY);
    paylasilan = d;
    xSemaphoreGive(kilit);
  }

  // ---- Seri monitor ----
  if (simdi - sonLog >= 2000) {
    sonLog = simdi;
    Serial.printf("[%s] kalan:%lus masada:%d mesafe:%.0fcm isik:%d%%(%d) T:%.1f H:%.0f gurultu:%d dokunma:%d wifi:%d bulut:%d sd:%d\n",
                  MOD_ADI[d.mod], (unsigned long)d.kalanSn, d.masada, d.mesafe, d.isikYuzde, d.isikHam,
                  d.sicaklik, d.nem, d.gurultu, digitalRead(DOKUNMA_PIN), wifiBagli, bulutTamam, sdVar);
  }

  delay(5);
}
