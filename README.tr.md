# SmartDesk – Akıllı Çalışma Masası

**Türkçe** | [English](README.md)

**Hazırlayan:** [omerfatihozdemir3866-cyber](https://github.com/omerfatihozdemir3866-cyber) · **Kategori:** Eğitim Teknolojileri · **Program:** Deneyap Takımlar Dönemi 2026

SmartDesk, öğrencilerin daha düzenli ve verimli ders çalışmasına yardım eden akıllı bir masa sistemidir.
Masa, öğrencinin oturup oturmadığını kendisi algılar, çalışma süresini sayar, zamanı gelince sesli
uyarıyla mola verdirir ve ortamın çalışmaya uygun olup olmadığını (ışık, sıcaklık, nem, gürültü) ölçer.
Bütün veriler buluta (Firebase) kaydedilir ve Android uygulamasından canlı izlenir.

> 🛠️ **Kendi SmartDesk'ini yapmak ister misin?** Baştan sona adım adım: **[Kurulum rehberi](docs/KURULUM.md)**
>
> **Android uygulaması:** **[APK'yı indir](https://github.com/omerfatihozdemir3866-cyber/SmartDesk/releases/latest/download/SmartDesk-genel.apk)** (Android 8+)

**Proje sitesi:** **[https://omerfatihozdemir3866-cyber.github.io/SmartDesk/](https://omerfatihozdemir3866-cyber.github.io/SmartDesk/)** · **Hackster'daki proje sayfası (İngilizce):** **[SmartDesk on Hackster.io](https://www.hackster.io/omerfatihozdemir3866/smartdesk-a-study-timer-that-knows-when-you-sit-down-8ff185)** · **3B baskı kutu:** **[Printables](https://www.printables.com/model/1969762-smartdesk-esp32-s3-study-timer-enclosure-with-lcd)** · **[Thingiverse](https://www.thingiverse.com/thing:7456776)**

## Video

Masanın ve Android uygulamasının 70 saniyelik tanıtımı. [Türkçe](https://youtu.be/aQfQR2kGGzE) · [English](https://youtu.be/PzjOwZGT9wM) · Telefon için dikey sürüm: [Türkçe](https://youtube.com/shorts/pzMehXC0nKU) · [English](https://youtube.com/shorts/6bzlOQZGe_4)

<a href="https://youtu.be/aQfQR2kGGzE"><img src="https://img.youtube.com/vi/aQfQR2kGGzE/maxresdefault.jpg" width="400" alt="SmartDesk tanıtım videosu (Türkçe)"></a> <a href="https://youtu.be/PzjOwZGT9wM"><img src="https://img.youtube.com/vi/PzjOwZGT9wM/maxresdefault.jpg" width="400" alt="SmartDesk demo video (English)"></a>

---

## Problem

Öğrenciler ders çalışırken:
- ne kadar süre çalıştıklarını takip edemiyor,
- ya hiç mola vermeden yoruluyor ya da molayı uzatıp dağılıyor,
- karanlık, gürültülü veya sıcak bir ortamda çalıştıklarının farkına varmıyor.

Telefon tabanlı zamanlayıcılar ise öğrenciyi telefonun başına çağırdığı için dikkat dağıtıcıdır.

## Çözüm

| Özellik | Nasıl? |
|---|---|
| **Masada mı?** | HC-SR04 ultrasonik sensör öğrenciye olan mesafeyi ölçer, PIR hareket sensörü destekler |
| **Otomatik sayaç** | Öğrenci oturunca 5 sn sonra çalışma sayacı kendiliğinden başlar, kalkınca 20 sn sonra duraklar |
| **Mola yönetimi** | Süre dolunca buzzer çalar, mola sayacı başlar; molada masaya dönülürse dakikada bir hatırlatır |
| **Ortam analizi** | Işık sensörü, DHT22 (sıcaklık/nem), KY-038 (gürültü) |
| **Ekran** | 16x2 LCD'de kalan süre, günlük toplam ve ortam uyarıları. LCD yazıları varsayılan olarak İngilizce; uygulamadan (**Ayarlar → LCD dili**) Türkçe yapılabilir |
| **Dokunmatik kontrol** | TTP223B: kısa dokunuş başlat/duraklat, 3 sn basılı tutup bırakma sıfırla, 7 sn basılı tutma kapat, kapalıyken 2 sn basılı tutma aç |
| **Uzaktan aç/kapat** | Uygulamada her sekmede üstte duran kırmızı güç tuşu (onay sorar) ve Panel'de "Masayı aç" |
| **Ortam kaydı** | Dakikada bir ölçüm SD karta CSV olarak (Excel'de açılır) ve Firebase'e; uygulamada Geçmiş → Ortam grafikleri. İnternet kopsa da SD'deki kayıtlar sonradan buluta yüklenir |
| **Analiz** | Uygulamada haftalık karşılaştırma, gürültü–dikkat ilişkisi, en verimli ışık ve sıcaklık aralığı |
| **Kesinti kurtarma** | Elektrik kesilirse yarım oturum SD kartta kalır (SD yoksa kartın hafızasında); açılışta "Devam? Dokun" |
| **Saat modülü** | DS1302 + pil: internet yokken de kayıtlar doğru tarih/saatle tutulur |
| **Bulut kaydı** | Firebase Realtime Database: anlık durum, günlük özetler, tüm oturumlar |
| **Android uygulaması** | Canlı zamanlayıcı, uzaktan kontrol, haftalık grafik, oturum geçmişi, ayarlar; telefonun diline göre Türkçe ya da İngilizce (uygulamadan değiştirilebilir) |
| **İnternetsiz çalışma** | Wi-Fi yoksa masa tek başına tüm özellikleriyle çalışmaya devam eder |

## Uygulamadan görüntüler

| Panel | Geçmiş | Ayarlar |
|---|---|---|
| ![Panel](docs/screenshots/1_panel.png) | ![Geçmiş](docs/screenshots/2_gecmis.png) | ![Ayarlar](docs/screenshots/3_ayarlar.png) |

## Kutu (3D baskı)

| Montaj | Kapak |
|---|---|
| ![Kutunun montaj görünümü](Enclosure/design/images/montaj_on.png) | ![Kapağın üstten görünümü](Enclosure/design/images/kapak_ust.png) |

Kutu OpenSCAD ile tasarlandı. STL dosyaları, baskı ayarları ve montaj adımları: [Enclosure/design/README.md](Enclosure/design/README.md)

## Sistem mimarisi

```
 ┌───────────────── SmartDesk Masası ─────────────────┐
 │  HC-SR04  PIR  Işık  DHT22  KY-038  TTP223B         │
 │       \    |    |     |      |      /               │
 │        ┌──────────────────────────┐   ┌──────────┐  │
 │        │   Deneyap Kart v2        │──►│ 16x2 LCD │  │
 │        │   (ESP32-S3)             │   └──────────┘  │
 │        │   Çekirdek 1: sensörler, │   ┌──────────┐  │
 │        │   sayaç, ekran, buzzer   │──►│  Buzzer  │  │
 │        │   Çekirdek 0: Wi-Fi/bulut│   └──────────┘  │
 │        └────────────┬─────────────┘                 │
 └─────────────────────┼───────────────────────────────┘
                       │ HTTPS (REST)
                       ▼
          ┌──────────────────────────────┐
          │ Firebase Realtime Database   │
          │ (Belçika, europe-west1)      │
          └──────────────┬───────────────┘
                         │ HTTPS + canlı akış (SSE)
                         ▼
               ┌───────────────────┐
               │ SmartDesk Android │
               │    uygulaması     │
               └───────────────────┘
```

## Klasör yapısı

| Yol | İçerik |
|---|---|
| [`SmartDesk/`](SmartDesk/) | Asıl kart yazılımı (`SmartDesk.ino`); gizli bilgiler `gizli.h`'de (depoda yok, örnek: `gizli.h.ornek`) |
| [`RTCTest/`](RTCTest/), [`RTCSetup/`](RTCSetup/), [`SDCardTest/`](SDCardTest/) | DS1302 saat modülü ve SD kart test kodları |
| [`SensorTest/`](SensorTest/) | Sensör test sketch'i: tüm sensörleri tek tek denemek için |
| [`firebase/`](firebase/) | Veritabanı güvenlik kuralları ve testleri |
| [`SmartDeskApp/`](SmartDeskApp/) | Android uygulamasının kaynak kodu (Kotlin + Jetpack Compose) |
| [`Enclosure/`](Enclosure/) | 3D baskı kutusu: OpenSCAD tasarımı, STL dosyaları, [modüllerin 3D modelleri](Enclosure/modules/), parça ölçüleri, montaj kılavuzu |
| `SmartDesk-genel.apk` | Herkesin kurabileceği uygulama ([indir](https://github.com/omerfatihozdemir3866-cyber/SmartDesk/releases/latest/download/SmartDesk-genel.apk)) |
| [`.github/workflows/derle.yml`](.github/workflows/derle.yml) | Otomatik derleme: her gönderimde kart kodları ve APK |
| [`SECURITY.md`](SECURITY.md) | Gizli bilgilerin nerede durduğu, güvenlik kuralları |
| [`SDCardContents/`](SDCardContents/) | microSD kart için örnek Wi-Fi yapılandırması |
| [`tests/`](tests/) | SD kart senkronizasyon testleri |
| [`docs/KURULUM.md`](docs/KURULUM.md) | **Sıfırdan kurulum rehberi** |
| [`docs/DONANIM.md`](docs/DONANIM.md) | Malzeme listesi ve yaklaşık maliyet, bağlantı şeması, montaj notları |
| [`docs/KART_YAZILIMI.md`](docs/KART_YAZILIMI.md) | Kart yazılımının çalışma mantığı ve yükleme adımları |
| [`docs/FIREBASE.md`](docs/FIREBASE.md) | Veritabanı yapısı ve güvenlik kuralları |
| [`docs/ANDROID.md`](docs/ANDROID.md) | Uygulamanın ekranları, derleme ve kurulum |
| [`KAYIT_GUNLUGU.md`](KAYIT_GUNLUGU.md) | Projenin geliştirme günlüğü |

## Kurulum

Bütün adımlar **[kurulum rehberinde](docs/KURULUM.md)**: devre, kendi ücretsiz Firebase projen, kartın ayarı, uygulama ve sık karşılaşılan sorunlar.

## Kullanılan teknolojiler

- **Donanım:** Deneyap Kart v2 (ESP32-S3), HC-SR04, HC-SR501 tipi PIR, LDR ışık modülü, DHT22 (AM2302), KY-038, TTP223B, aktif buzzer, 16x2 I2C LCD, DS1302
- **Maliyet:** tam set (3D baskı kutu ve microSD dahil) yaklaşık **45 – 80 $**; parça parça fiyatlar [malzeme listesinde](docs/DONANIM.md#malzeme-listesi)
- **Kart yazılımı:** Arduino (C++), FreeRTOS görevleri, HTTPS REST istemcisi, NTP saat eşitleme
- **Bulut:** Google Firebase Realtime Database (ücretsiz Spark planı)
- **Mobil:** Kotlin, Jetpack Compose, Material 3, Server-Sent Events ile canlı veri

## Geliştirme fikirleri

- Yapay zekâ ile kişisel çalışma önerileri (hangi saatlerde daha verimli çalışıyor?)
- Hedef ve rozet sistemi (ör. "7 gün üst üste 2 saat")
- Birden çok masa / sınıf için öğretmen paneli
- Masa lambasını ışık seviyesine göre otomatik açan röle

## Lisans

Telif hakkı © 2026 [omerfatihozdemir3866-cyber](https://github.com/omerfatihozdemir3866-cyber). **Tüm hakları saklıdır.** Yalnız [`Enclosure/design/stl`](Enclosure/design/stl) ve [`Enclosure/modules`](Enclosure/modules) klasörlerindeki STL dosyaları [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/) ile lisanslıdır (Deneyap Kart modeli: [LGPL-2.1](Enclosure/modules/LICENSE-LGPL-2.1.txt)). Ayrıntılar için [LICENSE](LICENSE).
