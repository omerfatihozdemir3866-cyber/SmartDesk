# Donanım

## Malzeme listesi

Fiyatlar **tek adet, perakende** alım için yaklaşık **ABD doları** aralığıdır (Aralık 2026). Satıcıya, kura ve
kargoya göre değişir; kargo dahil değildir.

### Elektronik

| # | Parça | Adet | Görevi | Yaklaşık fiyat (USD) |
|---|---|---|---|---|
| 1 | Deneyap Kart v2 (ESP32-S3) | 1 | Sistemin beyni; Wi-Fi ile buluta bağlanır, microSD yuvası üstünde | 20 – 25 ¹ |
| 2 | HC-SR04 ultrasonik mesafe sensörü | 1 | Öğrencinin masada olup olmadığını ölçer | 1 – 3 |
| 3 | PIR hareket sensörü (HC-SR501) | 1 | Ultrasonik okuyamadığında yedek varlık algılama | 1 – 3 |
| 4 | Işık seviyesi ölçer (LDR modülü) | 1 | Ortam ışığını ölçer | 0,5 – 1,5 |
| 5 | DHT22 (AM2302) | 1 | Sıcaklık ve nem (VCC 3.3V) | 3 – 6 |
| 6 | KY-038 ses sensörü (3 pinli, dijital çıkış) | 1 | Ortam gürültüsü | 0,5 – 1,5 |
| 7 | TTP223B kapasitif dokunmatik buton | 1 | Başlat / duraklat / sıfırla | 0,3 – 1 |
| 8 | Aktif buzzer (altı kapalı tip) | 1 | Mola ve uyarı sesleri | 0,3 – 1 |
| 9 | 16x2 LCD + I2C modülü (adres 0x27) | 1 | Bilgi ekranı | 3 – 6 |
| 10 | 1 kΩ + 2 kΩ direnç | 1 + 1 | HC-SR04 Echo hattı için gerilim bölücü | 0,1 – 0,3 |
| 11 | DS1302 saat modülü + CR2032 pil | 1 | İnternet yokken de doğru tarih/saat | 1,5 – 3 |
| | **Ara toplam** | | | **≈ 31 – 51** |

¹ Resmî Deneyap mağazasında 950 TL. ESP32-S3-DevKitC-1 ile yapılırsa kart 8 – 15 $ tutar
([başka ESP32-S3 kartı](#deneyap-kart-yerine-başka-bir-esp32-s3-kartı-ör-esp32-s3-devkitc-1)).

### Bağlantı ve güç

| # | Parça | Adet | Görevi | Yaklaşık fiyat (USD) |
|---|---|---|---|---|
| 12 | Yarım boy breadboard (400 delik) | 1 | Kart ve bağlantılar (kutudaki yuvaya oturur) | 1 – 3 |
| 13 | Jumper kablo takımı (erkek-erkek, erkek-dişi) | 1 | Sensör bağlantıları | 2 – 4 |
| 14 | microSD kart (8 – 32 GB, FAT32) | 1 | İsteğe bağlı: CSV kayıtları, internetsizken veri saklama, `wifi.txt` | 4 – 7 |
| 15 | USB-C kablo + 5V USB adaptör | 1 | Güç ve yükleme (çoğu evde vardır) | 3 – 6 |
| | **Ara toplam** | | | **≈ 10 – 20** |

### Kutu (isteğe bağlı, 3D baskı)

| # | Parça | Adet | Görevi | Yaklaşık fiyat (USD) |
|---|---|---|---|---|
| 16 | PETG ya da PLA filament | ~180 g | Gövde + kapak ([baskı ayrıntıları](../Enclosure/design/README.md)) | 3 – 5 |
| 17 | Vida (M3×10, M2.5×6, M2×5), köpük bant, kauçuk ayak | takım | Montaj | 1 – 3 |
| | **Ara toplam** | | | **≈ 4 – 8** |

### Yaklaşık üretim maliyeti

| Yapılış | Yaklaşık toplam (USD) |
|---|---|
| Yalnız elektronik (kutusuz, evde USB kablo/adaptör var, SD kartsız) | **≈ 34 – 58** |
| Tam set: elektronik + bağlantı + microSD + 3D baskı kutu | **≈ 45 – 80** |
| Tam set, Deneyap yerine ESP32-S3-DevKitC-1 (+ microSD modülü ≈ 1 $) | **≈ 35 – 70** |

- **Yazılım ve bulut ücretsiz:** Arduino IDE, Android uygulaması ve Firebase Realtime Database'in ücretsiz
  (Spark) planı tek masa için yeterlidir.
- Toplu alımda (ör. 10 masa) sensörler ve kablolar belirgin şekilde ucuzlar; en büyük kalem karttır.
- Kendi 3D yazıcın yoksa baskı hizmeti filamentten pahalıdır (yaklaşık 10 – 20 $).
- Elektrik tüketimi düşüktür (≈ 0,5 – 1 W); yıllık maliyeti ihmal edilebilir.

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
