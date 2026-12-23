# Kart yazılımı (`SmartDesk/SmartDesk.ino`)

## Yükleme

1. Arduino IDE'de **Kart Yöneticisi**'nden `esp32` (Espressif) paketini kur. Deneyap kartları bu pakette.
2. Ek kütüphane kurmana gerek yok: LCD ve DHT22 sürücüleri projenin içinde (`AutoLcdI2C.h`, `DhtEdge.h`).
3. `SmartDesk/gizli.h` dosyasını aç, `WIFI_ADI` ve `WIFI_SIFRE` alanlarını doldur; Firebase girişi için [kurulum rehberi](KURULUM.md#3-firebase).
   Yarışmada salonun Wi-Fi'si yoksa telefonun **mobil erişim noktasının** bilgilerini yaz.
4. **Araçlar → Kart → Deneyap Kart v2**'yi seç, portu seç, **Yükle**.
   Başka bir ESP32-S3 kartı (ör. DevKitC-1) için **ESP32S3 Dev Module**'ü seç; pinler otomatik eşlenir ([ayrıntı](DONANIM.md#deneyap-kart-yerine-başka-bir-esp32-s3-kartı-ör-esp32-s3-devkitc-1)).
5. Seri Monitör'ü 115200 baud ile aç; her 2 saniyede bir durum satırı görünür.

Kart, ek bir Firebase kütüphanesi kullanmaz; ESP32 paketiyle gelen `WiFi`, `WiFiClientSecure` ve
`HTTPClient` ile Firebase'in REST API'sine bağlanır.

## Dosyalar

| Dosya | Görevi |
|---|---|
| `SmartDesk.ino` | `setup()` ve `loop()` |
| `KartPinleri.h` | Kart tanıma: Deneyap dışındaki ESP32-S3 kartlarında D'li adları GPIO'lara eşler |
| `Ortak.h` | Pinler, sabitler, tipler, iki çekirdeğin paylaştığı veriler |
| `AutoLcdI2C.h` | Kendi LCD kütüphanemiz [AutoLCD-I2C](https://github.com/omerfatihozdemir3866-cyber/AutoLCD-I2C) v0.1.0 (adresi kendisi bulur: 0x27 ya da 0x3F) |
| `DhtEdge.h` | Kendi DHT22 / DHT11 kütüphanemiz [DHT-Edge](https://github.com/omerfatihozdemir3866-cyber/DHT-Edge) v0.1.0 |
| `Buzzer.h`, `Lcd.h`, `Sensorler.h` | Melodiler, satır yazma, mesafe ölçümü |
| `SdKart.h`, `Saat.h`, `WifiListesi.h` | CSV kayıtları, DS1302 + NTP, ağ seçimi |
| `GunToplami.h` | Günün toplamını kalıcı hafızada saklama, internetsiz biten günleri bekletme |
| `DurumMakinesi.h`, `Ekran.h` | Çalışma/mola mantığı, LCD sayfaları |
| `Kimlik.h` | Firebase girişi, sertifika doğrulaması |
| `Bulut.h`, `Senkron.h`, `AgGorevi.h` | Firebase istekleri, SD → bulut, çekirdek 0 döngüsü |
| `SenkYardimci.h` | SD → bulut için sayı denetimi, paket yükleme ve gün toplamı hesapları; bilgisayarda test edilir (`tests/senk_test.cpp`) |
| `Guc.h` | Dokunmatik okuma, kapatma/açma |

Arduino IDE'de hepsi sekme olarak açılır; yükleme eskisi gibidir.

## Durum makinesi

```
              oturdu (5 sn) / dokunma / uygulama
   ┌──────────┐ ─────────────────────────────► ┌──────────┐
   │ BEKLEME  │                                │ CALISMA  │──── süre doldu ───┐
   └──────────┘ ◄── sıfırla (3 sn basılı) ──── └──────────┘                   ▼
        ▲                                    kalktı (20 sn) │ ▲ geri döndü ┌──────┐
        │                                     / dokunma     ▼ │ / dokunma  │ MOLA │
        │                                         ┌───────────────┐        └──────┘
        └──── 10 dk duraklatılırsa ───────────────│  DURAKLADI    │            │
        └──────────────────────── mola bitti / molayı atla ─────────────────────┘
```

- **BEKLEME:** Öğrenci oturup 5 sn kalınca (otomatik başlat açıksa) çalışma başlar.
- **CALISMA:** Sayaç sadece öğrenci **masadayken** azalır. 20 sn masada olmazsa otomatik duraklar.
- **DURAKLADI:** Otomatik duraklamada öğrenci dönünce kendiliğinden devam eder; dokunmayla
  duraklatıldıysa yeniden dokunmak gerekir. 10 dk duraklatılırsa oturum kaydedilip kapanır.
- **MOLA:** Mola sayacı öğrenci masada olsa da olmasa da azalır. Molada masada oturuluyorsa
  dakikada bir hatırlatma bipi çalar. Bitince BEKLEME'ye dönülür.

## Masada olma algılama

- HC-SR04 her 150 ms'de ölçülür, son 5 ölçümün **medyanı** alınır (tek tük hatalı ölçümleri eler).
- Mesafe < eşik (varsayılan 60 cm) ise "masada".
- Ultrasonik hiçbir şey okuyamazsa (ör. çok yakın/yansıma yok) son 10 sn'deki PIR hareketine bakılır.
- Titremeyi önlemek için değişiklik ancak kararlı kalırsa kabul edilir: oturma 1,5 sn, kalkma 3 sn.

## LCD ekran

```
┌────────────────┐
│CALISMA    24:13│   1. satır: mod + kalan süre
│Bugun: 1sa 25d  │   2. satır: 3 sn'de bir değişen bilgi / uyarı
└────────────────┘
```

2. satırda sırayla: günlük toplam, sıcaklık-nem, ışık ve mola sayısı, uyarılar
(`! Isik yetersiz`, `! Ortam gurultu`, `! Ortam sicak`) ve bağlantı durumu.
Olaylar (mola zamanı, duraklatıldı vb.) birkaç saniye öncelikli gösterilir.

## Buzzer sesleri

| Ses | Anlamı |
|---|---|
| İki kısa bip | Çalışma başladı / açılış |
| Tek kısa bip | Duraklatıldı / devam / dokunma |
| Uzun-uzun-çok uzun | **Mola zamanı** |
| Üç hızlı bip | Mola bitti / sıfırlandı |
| Tek orta bip (dakikada bir) | Molada hâlâ masadasın |

Uygulamadan "Sesli uyarı" kapatılırsa buzzer susar.

## Çift çekirdek yapısı

ESP32-S3'ün iki çekirdeği ayrı işlere bakar:
- **Çekirdek 1 (`loop`)**: sensörler, durum makinesi, LCD, buzzer. Hiç beklemez, bu yüzden ekran ve
  dokunmatik her zaman anında tepki verir.
- **Çekirdek 0 (`agGorevi`)**: Wi-Fi, NTP saati, Firebase istekleri. Bir HTTPS isteği 1 sn sürse
  bile masa takılmaz.

İki görev, veriyi bir **mutex** (kilit) ile paylaşır; biten oturumlar bir **kuyruk** ile gönderilir.
İnternet kesilirse oturumlar SD kartta sınırsız bekler, bağlantı gelince gönderilir. SD kart yoksa en fazla
20 oturum RAM'de bekler. Günün toplamı da kartın kalıcı hafızasında saklanır.

## Buluta gönderilenler

Her 3 sn'de `/smartdesk/durum` ve günün özeti (`/smartdesk/gunluk/YYYY-MM-DD`) tek bir istekle
güncellenir. Her 2,5 sn'de `/smartdesk/kontrol` okunur (ayarlar ve uygulamadan gelen komutlar).
Ayrıntılar: [FIREBASE.md](FIREBASE.md).

## Ayarlanabilir sabitler (kodun başında)

| Sabit | Varsayılan | Anlamı |
|---|---|---|
| `ISIK_TERS` | 1 | Işık modülünün yönü |
| `ISIK_ESIK_YUZDE` | 30 | Bunun altı "ışık yetersiz" |
| `SICAK_ESIK_C` | 28 | Bunun üstü "ortam sıcak" |
| `GURULTU_ESIK` | 4 | 10 sn'deki ses olayı sayısı |
| `UZAKLASMA_SN` | 20 | Masadan kalkınca duraklatma gecikmesi |
| `OTO_BASLAT_SN` | 5 | Oturunca başlatma gecikmesi |
| `DURAKLAMA_ZAMAN_ASIMI_DK` | 10 | Duraklatılmış oturumun kapanma süresi |

Çalışma/mola süresi, mesafe eşiği, buzzer ve otomatik başlatma ise Android uygulamasından değiştirilir.
