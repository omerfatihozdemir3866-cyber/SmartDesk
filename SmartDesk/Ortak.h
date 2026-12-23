// SmartDesk - Pinler, sabitler, tipler ve iki cekirdegin paylastigi veriler
#pragma once
#include "KartPinleri.h"   // Deneyap Kart v2 ya da baska ESP32-S3: pinler otomatik
#include <Wire.h>
#include "AutoLcdI2C.h"
#include "DhtEdge.h"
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
#include "SenkYardimci.h"

// LCD dili calisirken degisebilir: uygulamadan (Ayarlar > LCD dili) secilir, kartin
// hafizasinda saklanir. SmartDesk.ino'daki LCD_ENGLISH yalniz ilk acilistaki varsayilandir.
#ifndef LCD_ENGLISH
#define LCD_ENGLISH 0
#endif
volatile bool lcdIngilizce = LCD_ENGLISH;
#define METIN(tr, en) (lcdIngilizce ? (en) : (tr))

// ------------------------------------------------------------------
//  Pinler
// ------------------------------------------------------------------
#define SES_PIN       D0
#define ISIK_PIN      D1
#define PIR_PIN       D4
#define DHT_PIN       D5
#define DHT_TIPI      DhtModel::DHT22   // beyaz modul (AM2302). Mavi DHT11'e donulurse: DhtModel::DHT11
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
#define DHT_KAYIP_MS         30000  // DHT22 bu kadar ms okunamazsa deger "yok" sayilir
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
const char *MOD_LCD_TR[] = { "BEKLENIYOR", "CALISMA", "DURAKLADI", "MOLA" };
const char *MOD_LCD_EN[] = { "WAITING", "WORKING", "PAUSED", "BREAK" };
inline const char *modLcd(Mod m) { return lcdIngilizce ? MOD_LCD_EN[m] : MOD_LCD_TR[m]; }

struct Ayarlar {
  int  calismaDk = 25;
  int  molaDk    = 5;
  int  mesafeCm  = 60;
  bool buzzer    = true;
  bool otoBaslat = true;
  int8_t lcdDil  = -1;     // -1 = bulutta yok (degistirme), 0 = Turkce, 1 = English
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

// OturumKaydi: SenkYardimci.h (bilgisayarda da test edilir)

// ------------------------------------------------------------------
//  Nesneler ve paylasilan veriler
// ------------------------------------------------------------------
AutoLcdI2C lcd(16, 2);
DhtEdge dht(DHT_PIN, DHT_TIPI);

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
char    uzakTarih[11] = "";           // asagidaki degerler hangi gunun
uint32_t uzakCalismaSn = 0;
uint16_t uzakMola = 0, uzakOturum = 0;
volatile bool wifiBagli = false;
volatile bool bulutTamam = false;
volatile bool sistemKapali = false;   // 7 sn basili tutunca ya da "kapat" komutuyla true olur
volatile bool agKapandi = false;      // ag gorevi son durumu buluta gonderdi
volatile bool acKomutuGeldi = false;  // kapaliyken uygulamadan "ac" komutu geldi
volatile unsigned long kapanmaZamani = 0;
