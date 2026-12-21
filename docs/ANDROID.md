# SmartDesk Android uygulaması

- **Paket adı:** `com.smartdesk.app` · **Sürüm:** 1.5.0
- **En düşük Android:** 8.0 (API 26) · **Hedef:** Android 14 (API 34)
- **Teknoloji:** Kotlin, Jetpack Compose, Material 3, koyu tema
- **Kurulum dosyası:** **[SmartDesk-genel.apk'yı indir](https://github.com/omerfatihozdemir3866-cyber/SmartDesk/releases/latest/download/SmartDesk-genel.apk)** ([ayrıntı](#apk))
- **Dil:** telefon Türkçeyse Türkçe, başka bir dildeyse İngilizce açılır. Android 13 ve üstünde telefonun uygulama ayarlarından ayrıca seçilebilir. Metinler: `res/values-tr` (Türkçe), `res/values` (İngilizce).

## Ekranlar

| Panel | Geçmiş | Ayarlar |
|---|---|---|
| ![Panel](screenshots/1_panel.png) | ![Geçmiş](screenshots/2_gecmis.png) | ![Ayarlar](screenshots/3_ayarlar.png) |

*Ekran görüntüleri 20 Aralık 2026'da emülatörde, gerçek masa bağlıyken alınmıştır.*

### Üst çubuk (her sekmede)
- Bağlantı göstergesi: **Canlı / Kapatıldı / Masa kapalı / Bağlantı yok**.
- Masa canlıyken yanında kırmızı **güç tuşu** çıkar; "Masa kapatılsın mı?" onayından sonra masayı kapatır.

### Panel
- Mod rengine göre değişen **gradyanlı halka zamanlayıcı** (çalışma: mor-mavi, mola: turkuaz-yeşil,
  duraklatma: amber). Kart her 3 sn'de veri gönderir; uygulama aradaki saniyeleri kendisi sayar, bu
  yüzden geri sayım akıcıdır.
- "Masada / Masada değil" etiketi. Masa kapatıldıysa burada **Masayı aç** düğmesi çıkar.
- **Uzaktan kontrol:** Başlat · Duraklat · Devam · Molaya geç · Molayı atla · Sıfırla.
- **Bugün** kartı: toplam çalışma, oturum ve mola sayısı.
- **Ortam** kartları: ışık, sıcaklık, nem, gürültü, masaya uzaklık. Uygun olmayan değerler kırmızı
  noktayla işaretlenir.
- **SmartDesk önerisi:** ortama ve moda göre tek cümlelik tavsiye ("Ortam ışığı düşük, masa lambanı aç").

### Geçmiş
- Son 7 günün toplam, günlük ortalama ve mola sayısı.
- Animasyonlu **haftalık çubuk grafik** (bugün turuncu vurgulu).
- **Son oturumlar** listesi: süre, tamamlandı / yarıda kaldı, tarih-saat, ortalama ışık ve sıcaklık.

### Ayarlar
- Çalışma süresi (5–90 dk) ve mola süresi (1–30 dk) kaydırıcıları, hazır seçenekler
  (Pomodoro 25/5, Uzun 50/10, Kısa 15/3).
- Masada sayılma mesafesi (20–150 cm), otomatik başlat ve sesli uyarı anahtarları.
- **LCD dili:** masanın ekranındaki yazılar Türkçe ya da English. Kart son seçimi kendi hafızasında tutar.
  (Firebase'deki kuralların güncel olması gerekir: `firebase/database.rules.json`.)
- **Sürüm / Güncellemeleri denetle:** bkz. [Güncelleme](#güncelleme).
- **Kaydet ve masaya gönder:** ayarlar Firebase'e yazılır, kart birkaç saniye içinde uygular.
- **Masayı test et:** karttaki buzzer'ı çaldırır (bağlantıyı denemek için).
- **Masayı kapat:** üst çubuktaki güç tuşuyla aynı komutu gönderir.

## Firebase bağlantısı

Uygulama Firebase SDK'sı veya `google-services.json` kullanmaz. Doğrudan REST API'ye bağlanır:
- `durum` düğümü **Server-Sent Events** (`Accept: text/event-stream`) ile canlı dinlenir; bağlantı
  koparsa 3 sn sonra yeniden bağlanır.
- Komut ve ayarlar `PUT` ile yazılır; geçmiş `orderBy="$key"&limitToLast=N` sorgularıyla okunur.

Veritabanı adresi kodda yazmaz. Genel APK ilk açılışta kullanıcının kendi adresini ve Web API anahtarını sorar;
sonradan Ayarlar → Hakkında → **Firebase projesini değiştir** ile değiştirilebilir.

## APK

| APK | Adres | Nereden |
|---|---|---|
| **Genel** (`SmartDesk-genel.apk`) | İlk açılışta sorulur; herkes kullanabilir | [Releases](https://github.com/omerfatihozdemir3866-cyber/SmartDesk/releases/latest), ya da `gradle assembleRelease -Pgenel` |
| **Kişisel** | APK'nın içinde; yalnızca adres sahibi kullanmalı | `local.properties`'e `firebase.url=...` ve `firebase.apiKey=...` yazıp `gradle assembleRelease` |

## Kod yapısı

```
SmartDeskApp/app/src/main/java/com/smartdesk/app/
├── MainActivity.kt          ← üst bar, alt menü, sekmeler
├── data/
│   ├── Models.kt            ← Durum, Ayarlar, Gunluk, Oturum
│   ├── Sunucu.kt            ← hangi Firebase projesine bağlanılacağı
│   ├── Kimlik.kt            ← Firebase girişi
│   ├── SifreliDepo.kt       ← oturum anahtarını şifreli saklar
│   └── FirebaseRepo.kt      ← REST + canlı akış, JSON ağaç güncelleme
└── ui/
    ├── KurulumEkrani.kt     ← ilk açılış: adres ve API anahtarı
    ├── GirisEkrani.kt
    ├── MainViewModel.kt     ← ekran durumu (StateFlow)
    ├── PanelEkrani.kt
    ├── GecmisEkrani.kt
    ├── AyarlarEkrani.kt
    ├── Components.kt        ← kart, halka, düğme, ölçüm kartı bileşenleri
    └── theme/Theme.kt       ← renk paleti ve yazı tipleri
```

## Derleme (Android Studio olmadan)

Bu bilgisayardaki araçlar `%LOCALAPPDATA%\AndroidBuild` altında (JDK 17, Gradle 8.7, Android SDK 34):

```powershell
$env:JAVA_HOME = "$env:LOCALAPPDATA\AndroidBuild\jdk\jdk-17.0.20.1+1"
cd SmartDeskApp
& "$env:LOCALAPPDATA\AndroidBuild\gradle-8.7\bin\gradle.bat" assembleRelease
```

Çıktı: `SmartDeskApp/app/build/outputs/apk/release/app-release.apk`.
Release sürümü küçültülmüş (R8) ve debug anahtarıyla imzalıdır; telefona doğrudan kurulabilir.
Play Store'a yüklemek gerekirse ayrı bir imza anahtarı oluşturulmalıdır.

### İmza

Yeni bir sürüm telefondaki eskisinin üstüne ancak **aynı anahtarla** imzalıysa kurulur. Bu yüzden
bilgisayarda ve GitHub'da derlenen bütün APK'lar aynı anahtarı kullanır. Sertifikanın SHA-256 parmak izi:

```
6965be740c1d386410f82e3f7eb5fb5000e212c36dcd789ab189133d55aa4f8e
```

- Gradle anahtarı sırasıyla `IMZA_DOSYASI` ortam değişkeninden, `local.properties`'teki `imza.dosyasi`'ndan
  ya da `~/.android/debug.keystore`'dan alır.
- GitHub Actions anahtarı `DEBUG_KEYSTORE_B64` gizli anahtarından açar. APK bu parmak iziyle imzalı
  değilse derleme hata verir ve APK yayımlanmaz.
- Kontrol etmek için: `apksigner verify --print-certs SmartDesk-genel.apk`
- 1.4.0 ve 1.4.1 sürümleri yanlışlıkla farklı anahtarlarla imzalandı. Bunlardan birini kurduysan 1.4.2'yi
  kurmadan önce uygulamayı sil (ayarlar bir kez yeniden girilir). 1.3.0 ve öncesinden doğrudan güncellenir.

Android Studio ile açmak için `SmartDeskApp` klasörünü açmak yeterlidir.

## Güncelleme

Uygulama her açılışta GitHub'daki son sürümü sessizce denetler (internet yoksa bir şey göstermez).
Daha yeni bir sürüm varsa pencere açılır:

1. **İndir ve kur:** `SmartDesk-genel.apk` GitHub Releases'ten uygulamanın önbelleğine indirilir.
2. Uygulama, indirilen dosyanın SmartDesk olduğunu, daha yeni olduğunu ve **aynı anahtarla imzalandığını**
   denetler; değilse anlaşılır bir mesaj verir ve tarayıcıda sürüm sayfasını açmayı önerir.
3. Android'in kurulum ekranı açılır; kurulumu kullanıcı onaylar. İlk seferde Android "bu kaynaktan
   uygulama yükleme" izni ister: SmartDesk'e izin verip yeniden **Kur**'a basılır.

Elle denetlemek için: **Ayarlar → Hakkında → Güncellemeleri denetle**. Ayarlar ve giriş bilgileri silinmez.
Güncelleme her zaman **genel** APK'dır; kişisel APK kullanan biri Firebase bilgilerini bir kez girer.
Bu özellik 1.5.0 ile geldi: 1.4.x'ten 1.5.0'a geçiş elle yapılır, sonrası uygulamanın içinden.

## Telefona kurma

1. Telefondan **[SmartDesk-genel.apk'yı indir](https://github.com/omerfatihozdemir3866-cyber/SmartDesk/releases/latest/download/SmartDesk-genel.apk)**.
2. Dosyaya dokun; "bilinmeyen kaynaklardan yükleme" izni istenirse ver.
3. Uygulamayı aç; masa açıksa birkaç saniye içinde üstte **Canlı** yazar.
