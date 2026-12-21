# Donanım

## Malzeme listesi

| # | Parça | Görevi |
|---|---|---|
| 1 | Deneyap Kart v2 (ESP32-S3) | Sistemin beyni; Wi-Fi ile buluta bağlanır |
| 2 | HC-SR04 ultrasonik mesafe sensörü | Öğrencinin masada olup olmadığını ölçer |
| 3 | PIR hareket sensörü | Ultrasonik okuyamadığında yedek varlık algılama |
| 4 | Işık seviyesi ölçer (LDR modülü) | Ortam ışığını ölçer |
| 5 | DHT22 (AM2302) | Sıcaklık ve nem (VCC 3.3V) |
| 6 | KY-038 ses sensörü (3 pinli, dijital çıkış) | Ortam gürültüsü |
| 7 | TTP223B kapasitif dokunmatik buton | Başlat / duraklat / sıfırla |
| 8 | Aktif buzzer (altı kapalı tip) | Mola ve uyarı sesleri |
| 9 | 16x2 LCD + I2C modülü (adres 0x27) | Bilgi ekranı |
| 10 | 1 kΩ + 2 kΩ direnç | HC-SR04 Echo hattı için gerilim bölücü |
| 11 | DS1302 saat modülü + CR2032 pil | İnternet yokken de doğru tarih/saat |

## Bağlantı tablosu

| Parça | Parça pini | Deneyap Kart v2 | (ESP32-S3 GPIO) |
|---|---|---|---|
| KY-038 | D0 (dijital çıkış) | **D0** | GPIO1 |
| Işık sensörü | AO (analog çıkış) | **D1** | GPIO2 (ADC, A12) |
| PIR | OUT | **D4** | GPIO42 |
| DHT22 | DATA | **D5** | GPIO41 |
| TTP223B | SIG / I/O | **D12** | GPIO11 (eskiden D6; VCC mutlaka 3.3V) |
| HC-SR04 | Echo | **D7** (gerilim bölücü ile) | GPIO39 |
| HC-SR04 | Trig | **D8** | GPIO38 |
| Aktif buzzer | + (uzun bacak) | **D9** | GPIO48 |
| LCD I2C | SDA / SCL | **SDA / SCL** | GPIO47 / GPIO21 |
| DS1302 | CLK | **D13** | GPIO10 |
| DS1302 | DAT | **D14** | GPIO9 |
| DS1302 | RST | **D15** | GPIO8 |
| DS1302 | VCC | **3V3** (5V değil) | – |
| Tümü | VCC / GND | 3V3 veya 5V / GND | – |

> **D1 neden analog okuyabiliyor?** Deneyap Kart v2'de D1 pini ESP32-S3'ün GPIO2'sine bağlıdır ve
> bu pin aynı zamanda **A12** analog girişidir. Bu yüzden `analogRead(D1)` 0–4095 arası değer verir.
> Işık modülünün **AO** çıkışı D1'e bağlanmalıdır. Modülde yalnızca dijital çıkış varsa ölçüm sadece
> "aydınlık/karanlık" olur.

### Deneyap Kart yerine başka bir ESP32-S3 kartı (ör. ESP32-S3-DevKitC-1)

Kod kartı kendisi tanır (`SmartDesk/KartPinleri.h`). Kablolar yukarıdaki tablonun **GPIO** sütununa göre bağlanır.

- **Kart seçimi:** Arduino IDE'de **ESP32S3 Dev Module**'ü seç. Koddaki D'li adlar bu durumda aynı GPIO'lara
  otomatik eşlenir, LCD de GPIO47 / GPIO21'den başlatılır. Elle pin çevirmeye gerek yok.
  "Deneyap Kart v2" seçiliyse hiçbir şey değişmez.
- **Seri Monitör:** DevKitC'de iki USB girişi var. **USB CDC On Boot** kapalıysa (varsayılan) Seri Monitör
  **UART** girişinden, açıksa **USB** girişinden çalışır. Derleme çıktısındaki `SmartDesk:` notu hangisi olduğunu söyler.
- **SD kart:** Deneyap'ta kartın üstünde. DevKitC'de isteğe bağlı bir microSD modülü GPIO13 (CLK), GPIO12 (CMD),
  GPIO14 (DATA0) pinlerine bağlanır. SD kart yoksa masa çalışır, yalnızca CSV kaydı atlanır.
- **RGB LED:** DevKitC-1 v1.1'de GPIO38 kartın RGB LED'ini de sürer; HC-SR04 tetiklenirken LED yanıp sönebilir. Zararsızdır.
- ESP32-S3 olmayan bir kart (ör. klasik ESP32) seçilirse kod derlenmez ve bunu açıkça söyler.

## Dikkat edilecekler

- **DS1302 I2C değildir:** DAT/CLK pinleri SDA/SCL'ye bağlanmaz. VCC 3,3 V'a bağlanmalı.
  CR2032 şarj edilemez; koddaki şarj kapatma satırı silinmemeli.

- **HC-SR04 5 V ile çalışır, Echo pini 5 V verir.** Deneyap Kart'ın pinleri 3,3 V'tur. Echo ile D7
  arasına gerilim bölücü koy: Echo → 1 kΩ → D7, D7 → 2 kΩ → GND.
- **Ultrasonik sensör öğrenciye bakmalı.** Masanın arka panosuna, oturan öğrencinin göğüs hizasına
  gelecek şekilde yerleştir. Varsayılan eşik 60 cm'dir; uygulamadan değiştirilebilir.
- **TTP223B** düz ve metal olmayan bir yüzeye (ahşap, plastik, ince karton) sabitlenmeli, kart açılırken
  sensöre dokunulmamalı (sensör açılışta kendini ayarlar). Masa yüzeyinin altına yapıştırılırsa
  1–3 mm'lik malzemenin içinden algılar.
- **KY-038** üzerindeki trimpot ile ses eşiği ayarlanır.
- **LCD'de yazı görünmüyorsa** I2C modülünün arkasındaki kontrast trimpotunu çevir.
- **Işık sensörü yönü:** Kodda `ISIK_TERS` ayarı var. Sensörü elinle kapatınca ham değer artıyorsa `1`
  (varsayılan), azalıyorsa `0` yap.
