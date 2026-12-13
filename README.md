# SmartDesk – Akıllı Çalışma Masası

**Takım:** Nebula · **Kategori:** Eğitim Teknolojileri · **Program:** Deneyap Takımlar Dönemi 2026

SmartDesk, öğrencilerin daha düzenli ve verimli ders çalışmasına yardım eden akıllı bir masa sistemidir.
Masa, öğrencinin oturup oturmadığını kendisi algılar, çalışma süresini sayar, zamanı gelince sesli
uyarıyla mola verdirir ve ortamın çalışmaya uygun olup olmadığını (ışık, sıcaklık, nem, gürültü) ölçer.
Bütün veriler buluta (Firebase) kaydedilir ve Android uygulamasından canlı izlenir.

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
| **Ortam analizi** | Işık sensörü, DHT11 (sıcaklık/nem), KY-038 (gürültü) |
| **Ekran** | 16x2 LCD'de kalan süre, günlük toplam ve ortam uyarıları |
| **Dokunmatik kontrol** | TTP223B: kısa dokunuş başlat/duraklat, 3 sn basılı tutup bırakma sıfırla, 7 sn basılı tutma kapat, kapalıyken 2 sn basılı tutma aç |
| **Uzaktan aç/kapat** | Uygulamadan "Masayı kapat" (Ayarlar) ve "Masayı aç" (Panel) |
| **Ortam kaydı** | Dakikada bir ölçüm SD karta CSV olarak (Excel'de açılır) ve Firebase'e; uygulamada Geçmiş → Ortam grafikleri. İnternet kopsa da SD'deki kayıtlar sonradan buluta yüklenir |
| **Analiz** | Uygulamada haftalık karşılaştırma, gürültü–dikkat ilişkisi, en verimli ışık ve sıcaklık aralığı |
| **Kesinti kurtarma** | Elektrik kesilirse yarım oturum hafızada kalır; açılışta "Devam? Dokun" |
| **Saat modülü** | DS1302 + pil: internet yokken de kayıtlar doğru tarih/saatle tutulur |
| **Bulut kaydı** | Firebase Realtime Database: anlık durum, günlük özetler, tüm oturumlar |
| **Android uygulaması** | Canlı zamanlayıcı, uzaktan kontrol, haftalık grafik, oturum geçmişi, ayarlar |
| **İnternetsiz çalışma** | Wi-Fi yoksa masa tek başına tüm özellikleriyle çalışmaya devam eder |

## Uygulamadan görüntüler

| Panel | Geçmiş | Ayarlar |
|---|---|---|
| ![Panel](docs/ekran_goruntuleri/1_panel.png) | ![Geçmiş](docs/ekran_goruntuleri/2_gecmis.png) | ![Ayarlar](docs/ekran_goruntuleri/3_ayarlar.png) |

## Sistem mimarisi

```
 ┌───────────────── SmartDesk Masası ─────────────────┐
 │  HC-SR04  PIR  Işık  DHT11  KY-038  TTP223B         │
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
| [`SmartDesk/`](SmartDesk/) | Asıl kart yazılımı (`SmartDesk.ino`) ve Wi-Fi bilgileri (`gizli.h`) |
| [`DeneyapProje/`](DeneyapProje/) | Sensör test sketch'i: tüm sensörleri tek tek denemek için |
| [`SmartDeskApp/`](SmartDeskApp/) | Android uygulamasının kaynak kodu (Kotlin + Jetpack Compose) |
| [`SmartDesk.apk`](SmartDesk.apk) | Telefona kurulabilir hazır uygulama |
| [`SmartDesk_Tanitim.mp4`](SmartDesk_Tanitim.mp4) | 70 sn'lik dikey tanıtım videosu (uygulama, deneme verisiyle) |
| [`docs/DONANIM.md`](docs/DONANIM.md) | Malzeme listesi, bağlantı şeması, montaj notları |
| [`docs/KART_YAZILIMI.md`](docs/KART_YAZILIMI.md) | Kart yazılımının çalışma mantığı ve yükleme adımları |
| [`docs/FIREBASE.md`](docs/FIREBASE.md) | Veritabanı yapısı ve güvenlik kuralları |
| [`docs/ANDROID.md`](docs/ANDROID.md) | Uygulamanın ekranları, derleme ve kurulum |
| [`KAYIT_GUNLUGU.md`](KAYIT_GUNLUGU.md) | Projenin geliştirme günlüğü |

## Hızlı başlangıç

1. Devreyi [docs/DONANIM.md](docs/DONANIM.md)'deki tabloya göre kur.
2. Önce `DeneyapProje/DeneyapProje.ino` ile bütün sensörleri test et.
3. `SmartDesk/gizli.h` dosyasına Wi-Fi adını ve şifresini yaz.
4. Arduino IDE'de kart olarak **Deneyap Kart v2**'yi seç, `SmartDesk/SmartDesk.ino`'yu yükle.
5. `SmartDesk.apk`'yı telefona kur ve aç. Üstte **"Canlı"** yazıyorsa masa ile telefon haberleşiyordur.

## Kullanılan teknolojiler

- **Donanım:** Deneyap Kart v2 (ESP32-S3), HC-SR04, HC-SR501 tipi PIR, LDR ışık modülü, DHT11, KY-038, TTP223B, aktif buzzer, 16x2 I2C LCD
- **Kart yazılımı:** Arduino (C++), FreeRTOS görevleri, HTTPS REST istemcisi, NTP saat eşitleme
- **Bulut:** Google Firebase Realtime Database (ücretsiz Spark planı)
- **Mobil:** Kotlin, Jetpack Compose, Material 3, Server-Sent Events ile canlı veri

## Geliştirme fikirleri

- Yapay zekâ ile kişisel çalışma önerileri (hangi saatlerde daha verimli çalışıyor?)
- Hedef ve rozet sistemi (ör. "7 gün üst üste 2 saat")
- Birden çok masa / sınıf için öğretmen paneli
- Masa lambasını ışık seviyesine göre otomatik açan röle
