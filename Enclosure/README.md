# SmartDesk Kutusu – Parça Ölçüleri ve 3D Modeller

Kutu tasarımı (3D yazıcı) için kullanılan tüm parçaların ölçüleri, 3D modelleri ve kaynakları.

> **Önemli:** Jenerik modüllerin (HC-SR04, DHT11 vb.) üreticisi çoktur; ölçüler ±1–2 mm değişebilir.
> Tasarımdan önce **elimizdeki parçaları kumpas/cetvelle ölçüp** aşağıdaki "Ölçülen" sütununu doldurun.

> **Kutunun tasarımı, STL dosyaları ve montaj kılavuzu:** [design/README.md](design/README.md)
>
> **Modüllerin 3D modelleri (STL):** [modules/README.md](modules/README.md)

## Klasör yapısı

```
Enclosure/
├── README.md               ← bu dosya: ölçü tablosu ve kaynaklar
├── parcalar/
│   └── NN_parca-adi/
│       ├── model/          ← 3D model (.step / .stl)   [depoya gönderilmez]
│       └── cizim/          ← teknik resim, datasheet    [depoya gönderilmez]
├── modules/               ← modüllerin sunumdaki 3D modelleri (STL)
└── design/                ← kutunun kendi tasarım dosyaları (OpenSCAD, STL)
```

`model/` ve `cizim/` klasörleri `.gitignore`'da: içlerindeki dosyalar başka kişilere/firmalara ait
ve lisansları yeniden yayınlamaya izin vermeyebilir. Herkes aşağıdaki bağlantılardan kendisi indirebilir.

## Ölçü tablosu (mm)

| # | Parça | Kart (U × G) | En yüksek nokta | Montaj deliği | Kaynak | Ölçülen |
|---|---|---|---|---|---|---|
| 01 | Deneyap Kart v2 | 63,50 × 25,40 (PCB 1,6) | 15,65 (pinlerle) | 4 × Ø2,4 | Resmî teknik resim ✔ | |
| 02 | HC-SR04 | 45 × 20 | 15 (sensör gözleri) | ? (ölçülecek) | Elecfreaks + AccuDIY datasheet, Adafruit 3942 (45,5 × 20 × 15,5); göz Ø16 (satıcı tutucusu) | |
| 03 | HC-SR501 PIR | 32,34 × 24,03 | 24,66 (kubbe dahil) | Ø2, aralık 28 | Adafruit 189 | |
| 04 | Işık (LDR) modülü | 32 × 14 (4 pinli LM393) | ~8 | 1 × M3 | SparkFun OKY3105 belgesi, robu.in (33 × 14 × 8); 3 pinli KY-018 ise farklı | |
| 05 | DHT22 (AM2302) modül | sensör 15,1 × 25 × 7,7; kart ~16 × 37–40 | – | – | AZ-Delivery / Protos / Waveshare (üreticiye göre değişir) | DHT11'den değiştirildi, kart ölçülecek |
| 06 | KY-038 ses | ~35 × 15 | ~13 | 1 × M3 (tipik) | Satıcı değerleri 35–38 × 15–16 × 13–14; mikrofon kapsülü Ø9,7 × 6,5–7 (standart elektret) | |
| 07 | TTP223B dokunmatik (mavi, büyük) | 24 × 24 | ~3 | 4 × Ø2,2 (köşe) | AZ-Delivery (24 × 24, ped 11 × 11) ✔ takım ölçümüyle doğrulandı | 24 × 24 |
| 08 | Aktif buzzer | Ø12 | 9,7 (pinsiz) | pin aralığı 7,62 | Adafruit 1536 | |
| 09 | LCD 16x2 + I2C | 80 × 36 | 14 maks (ekran); I2C kartıyla takım ölçümü **13** – tasarımda 25 pay | 4 × Ø2,7, aralık **75 × 31** (köşeden 2,5) | Waveshare LCD1602 resmî çizimi ✔ (s.18); görüş alanı 64,5 × 14,5, çerçeve 72,2 × 24,1 | 13 (I2C dahil); I2C pinleri önden bakınca **solda** (GND-VCC-SDA-SCL) |
| 10 | DS1302 modülü | 44 × 23 (PCB 1,6) | pil yuvası (ölçülecek) | Ø3,1 (satıcı) | SunFounder, satıcı listeleri (43–44 × 23) | |
| 11 | Yarım boy breadboard (400 delik) | 82,5 × 54,5 | 8,5 (markaya göre –10) | yok (alttaki yapışkan) | Standart BB400 ölçüsü; 30 sütun, 2,54 mm aralık | yarım boy |

✔ = üretici kaynaklı kesin ölçü. Diğerleri satıcı/datasheet değeri; ölçümle doğrulanmalı.

## Kaynaklar

### 01 Deneyap Kart v2 (resmî – T3 Vakfı)
- Belgeler sayfası: https://docs.deneyapkart.org/tr/Cards/Deneyap-Kart-v2/Documentation
- Teknik resim: `DK_v2_teknik_resim.PDF`, 3D: `3B Model (.step).STEP`, `DK_v2_3BModel(.stl).STL`
  – https://github.com/deneyapkart/deneyapkart-arduino-core
- Not: Modül ESP32-S3-WROOM-1-**N8R8** (8 MB flash, 8 MB PSRAM).

### 02 HC-SR04
- Elecfreaks datasheet: https://cdn.sparkfun.com/datasheets/Sensors/Proximity/HCSR04.pdf
- Adafruit: https://www.adafruit.com/product/3942
- 3D (GrabCAD): https://grabcad.com/library/ultrasonic-sensor-hc-sr04-3

### 03 HC-SR501 PIR
- Adafruit: https://www.adafruit.com/product/189
- 3D (GrabCAD): https://grabcad.com/library/hc-sr501-1

### 04 Işık modülü (LDR)
- 3D (GrabCAD, KY-018 3 pinli): https://grabcad.com/library/photoresistor-s-module-ky-018-1
  – bizim modülün tipi doğrulanmalı (3 pinli KY-018 mi, 4 pinli LM393'lü mü?)

### 05 DHT22 (AM2302) – önceden DHT11
- Protos (modül, 37 × 16 mm kart): https://protosupplies.com/product/dht22-humidity-and-temp-sensor-module/
- Waveshare modül (40 × 15 × 10): https://botland.com.pl/en/temperature-sensors/4920-temperature-and-humidity-sensor-dht22-am2302-waveshare-module-cables.html
- Eski DHT11: https://www.adafruit.com/product/386

### 06 KY-038 ses sensörü
- 3D (GrabCAD): https://grabcad.com/library/analog-sound-sensor-microphone-module-1

### 07 TTP223B
- 3D (GrabCAD): https://grabcad.com/library/touch-button-ttp223-1

### 08 Aktif buzzer
- Adafruit: https://www.adafruit.com/product/1536
- 3D (GrabCAD): https://grabcad.com/library/piezo-buzzer-for-arduino_active-passive-1

### 09 LCD 16x2 + I2C
- Adafruit: https://www.adafruit.com/product/181
- Datasheet (TC1602A): https://cdn-shop.adafruit.com/product-files/181/p181.pdf
- 3D (GrabCAD): https://grabcad.com/library/16-x-2-lcd-display-screen-with-backlight-and-an-i2c-interface-1

### 10 DS1302
- SunFounder: https://docs.sunfounder.com/projects/umsk/en/latest/01_components_basic/16-component_rtc_ds1302.html
- 3D (GrabCAD): https://grabcad.com/library/ds1302-real-time-clock-module-with-battery-cr2032-1

### İndirilen ek belgeler (`cizim/` klasörlerinde)
- LCD1602 resmî ölçü çizimi (Waveshare, s.18): https://static.pcfactory.cl/pdf/lcd1600.pdf
- LCD1602 I2C modülü (Waveshare): https://files.waveshare.com/upload/4/4d/LCD1602_I2C_Module.pdf
- TTP223B küçük kart (Handsontec): https://handsontec.com/dataspecs/sensor/TTP223B-Red.pdf
- TTP223B 24 × 24 kart (AZ-Delivery): https://cdn.shopify.com/s/files/1/1509/1638/files/TTP223B_Touch_Sensor_Modul_Datenblatt_AZ-Delivery_Vertriebs_GmbH.pdf
- LDR modülü (SparkFun CDN): https://cdn.sparkfun.com/assets/0/4/0/2/6/OKY3105.pdf
- HC-SR04 kılavuzu (AccuDIY): https://www-users.cs.york.ac.uk/~mjf/roach/Datasheets/HCSR04_Manual.pdf
