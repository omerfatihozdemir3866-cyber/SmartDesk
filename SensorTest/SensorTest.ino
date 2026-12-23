/*
  Deneyap Kart v2 - Çoklu Sensör + 16x2 I2C LCD (0x27)

  Bağlantılar:
    KY-038 Ses Sensörü (3 pin, dijital çıkış) -> D0
    Işık Seviyesi Ölçer                       -> D1
    PIR Hareket Sensörü                       -> D4
    DHT22 (AM2302) Sıcaklık/Nem               -> D5
    TTP223B Dokunmatik Buton                  -> D12 (GPIO11, VCC mutlaka 3.3V)
    HC-SR04 Echo -> D7 , Trig -> D8
    Aktif Buzzer (altı kapalı)                -> D9
    LCD 16x2 I2C (0x27) -> SDA / SCL (kartın I2C pinleri, GPIO47 / GPIO21)

  Kart: "Deneyap Kart v2". Başka bir ESP32-S3 kartı (ör. DevKitC-1) için
  "ESP32S3 Dev Module" seç; pinler KartPinleri.h'de otomatik eşlenir.

  Gerekli kütüphaneler (Arduino IDE > Kütüphane Yöneticisi):
    - "LiquidCrystal I2C"   (Frank de Brabander)
    - "DHT sensor library"  (Adafruit)  + "Adafruit Unified Sensor"

  Kullanım:
    Dokunmatik butona her dokunuşta LCD bir sonraki sayfaya geçer:
      1) Sıcaklık / Nem   2) Mesafe   3) Işık / Ses   4) Hareket
*/

#include "KartPinleri.h"   // Deneyap Kart v2 ya da başka ESP32-S3: pinler otomatik
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// ---------------- Pinler ----------------
#define SES_PIN       D0
#define ISIK_PIN      D1
#define PIR_PIN       D4
#define DHT_PIN       D5
#define DOKUNMA_PIN   D12  // GPIO11, ana yazılımla (SmartDesk/Ortak.h) aynı
#define ECHO_PIN      D7
#define TRIG_PIN      D8
#define BUZZER_PIN    D9   // Aktif buzzer (+ bacak D9, - bacak GND)

#define DHT_TIPI      DHT22   // beyaz modul; mavi DHT11 icin: DHT11

// Işık modülünüz analog değer veriyorsa 1, sadece dijital (aydınlık/karanlık) veriyorsa 0
#define ISIK_ANALOG   1

// ---------------- Nesneler ----------------
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHT_PIN, DHT_TIPI);

// ---------------- Durum ----------------
float sicaklik = NAN, nem = NAN;
float mesafeCm = -1;
int   isikDegeri = 0;
bool  sesVar = false, hareketVar = false;

unsigned long sonSesZamani = 0;
unsigned long sonDhtOkuma = 0;
unsigned long sonDhtBasari = 0;
unsigned long sonMesafeOkuma = 0;
unsigned long sonEkran = 0;

int  sayfa = 0;
const int SAYFA_SAYISI = 4;
bool oncekiDokunma = false;

// ---------------- Yardımcılar ----------------
// Kısa bip (aktif buzzer: HIGH = ses, LOW = sessiz)
void bip(int sureMs) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(sureMs);
  digitalWrite(BUZZER_PIN, LOW);
}

float mesafeOlc() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long sure = pulseIn(ECHO_PIN, HIGH, 30000UL);  // ~5 m zaman aşımı
  if (sure == 0) return -1;                               // ölçüm yok
  return sure * 0.0343f / 2.0f;
}

// 16 karakterlik satırı temizleyerek yazar (titremeyi önler)
void satirYaz(uint8_t satir, const char *metin) {
  char tampon[17];
  snprintf(tampon, sizeof(tampon), "%-16s", metin);
  lcd.setCursor(0, satir);
  lcd.print(tampon);
}

void ekraniGuncelle() {
  char s1[17], s2[17];

  switch (sayfa) {
    case 0:  // Sıcaklık / Nem
      if (isnan(sicaklik)) {
        snprintf(s1, sizeof(s1), "Sicaklik: --");
        snprintf(s2, sizeof(s2), "Nem     : --");
      } else {
        snprintf(s1, sizeof(s1), "Sicaklik:%5.1f%cC", sicaklik, (char)223);
        snprintf(s2, sizeof(s2), "Nem     :%5.0f %%", nem);
      }
      break;

    case 1:  // Mesafe
      snprintf(s1, sizeof(s1), "Mesafe (HC-SR04)");
      if (mesafeCm < 0) snprintf(s2, sizeof(s2), "Olcum yok");
      else              snprintf(s2, sizeof(s2), "%.1f cm", mesafeCm);
      break;

    case 2:  // Işık / Ses
#if ISIK_ANALOG
      snprintf(s1, sizeof(s1), "Isik: %4d", isikDegeri);
#else
      snprintf(s1, sizeof(s1), "Isik: %s", isikDegeri ? "VAR" : "YOK");
#endif
      snprintf(s2, sizeof(s2), "Ses : %s", sesVar ? "ALGILANDI" : "sessiz");
      break;

    case 3:  // Hareket
      snprintf(s1, sizeof(s1), "Hareket Sensoru");
      snprintf(s2, sizeof(s2), "%s", hareketVar ? "HAREKET VAR!" : "Hareket yok");
      break;
  }

  satirYaz(0, s1);
  satirYaz(1, s2);
}

// ---------------- Kurulum ----------------
void setup() {
  Serial.begin(115200);

  pinMode(SES_PIN, INPUT);
  pinMode(ISIK_PIN, INPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(DOKUNMA_PIN, INPUT_PULLDOWN);   // kablo çıkarsa pin boşta kalıp "basılı" okumasın
  pinMode(ECHO_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);   // boş bırakılırsa DevKitC'de DS1302 pinlerine (8/9) gider
  lcd.init();
  lcd.backlight();
  satirYaz(0, "Deneyap Kart");
  satirYaz(1, "Sensorler hazir");

  dht.begin();
  bip(100); delay(100); bip(100);   // açılış testi: iki kısa bip
  delay(1300);  // DHT22 ve PIR'in ısınması için kısa bekleme
  lcd.clear();
}

// ---------------- Döngü ----------------
void loop() {
  unsigned long simdi = millis();

  // Dokunmatik buton: yükselen kenarda sayfa değiştir
  bool dokunma = digitalRead(DOKUNMA_PIN) == HIGH;
  if (dokunma && !oncekiDokunma) {
    sayfa = (sayfa + 1) % SAYFA_SAYISI;
    sonEkran = 0;  // hemen yenile
    bip(40);       // dokunma geri bildirimi
  }
  oncekiDokunma = dokunma;

  // Ses: kısa sesleri kaçırmamak için 1 sn boyunca "algılandı" tut
  if (digitalRead(SES_PIN) == HIGH) sonSesZamani = simdi;
  sesVar = (simdi - sonSesZamani) < 1000;

  // Hareket
  hareketVar = digitalRead(PIR_PIN) == HIGH;

  // Işık
#if ISIK_ANALOG
  isikDegeri = analogRead(ISIK_PIN);   // 0 - 4095
#else
  isikDegeri = digitalRead(ISIK_PIN);
#endif

  // DHT22 en fazla 2 sn'de bir okunmalı
  if (simdi - sonDhtOkuma >= 2000) {
    sonDhtOkuma = simdi;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) { sicaklik = t; nem = h; sonDhtBasari = simdi; }
    else if (simdi - sonDhtBasari >= 10000) sicaklik = nem = NAN;   // kablo çıktıysa eski değer kalmasın
  }

  // Mesafe
  if (simdi - sonMesafeOkuma >= 200) {
    sonMesafeOkuma = simdi;
    mesafeCm = mesafeOlc();
  }

  // Ekran + seri monitör
  if (simdi - sonEkran >= 300) {
    sonEkran = simdi;
    ekraniGuncelle();

    Serial.printf("T:%.1fC  H:%.0f%%  Mesafe:%.1fcm  Isik:%d  Ses:%d  Hareket:%d\n",
                  sicaklik, nem, mesafeCm, isikDegeri, sesVar, hareketVar);
  }
}
