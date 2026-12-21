# Kurulum rehberi

**Türkçe** | [English](SETUP.md)

Bu rehber, SmartDesk'i sıfırdan kuracak kişi içindir. Sırayla git; her bölümün sonunda ne görmen gerektiği yazar.

| Bölüm | Ne yapacaksın |
|---|---|
| [1. Hazırlık](#1-hazırlık) | Malzeme, programlar, dosyaları indirme |
| [2. Devre](#2-devre) | Kabloları bağlama, sensörleri deneme |
| [3. Firebase](#3-firebase) | Kendi ücretsiz veritabanını açma |
| [4. Kart](#4-kart) | Bilgilerini yazma, kodu yükleme |
| [5. Uygulama](#5-uygulama) | Telefona kurma, giriş yapma |
| [6. Son kontrol](#6-son-kontrol) | Her şeyin çalıştığını ve kapalı olduğunu görme |

Ortak bir sunucu yoktur. Veriler yalnızca **senin** Firebase projende durur; projenin yazarı dahil başka kimse göremez.

## 1. Hazırlık

1. Malzemeleri topla: [malzeme listesi](DONANIM.md#malzeme-listesi). Kutu istersen: [3D baskı kutusu](../Enclosure/README.md).
2. GitHub'da **Code → Download ZIP** ile projeyi indir ve zip'ten çıkar.
3. Arduino IDE'yi kur. **Kart Yöneticisi**'nden `esp32` (Espressif) paketini kur; proje 3.3.6 sürümüyle derleniyor.
4. **Kütüphane Yöneticisi**'nden şunları kur: `LiquidCrystal I2C` (Frank de Brabander),
   `DHT sensor library` (Adafruit), `Adafruit Unified Sensor`.

## 2. Devre

1. Kart kapalıyken kabloları [bağlantı tablosuna](DONANIM.md#bağlantı-tablosu) göre bağla.
2. Aynı sayfadaki [Dikkat edilecekler](DONANIM.md#dikkat-edilecekler)'i oku. En önemlisi: HC-SR04'ün **Echo** ucu 5 V verir,
   karta **dirençsiz bağlanmaz**.
3. `SensorTest/SensorTest.ino`'yu yükle ve sensörleri tek tek dene. Seri Monitör hızı: **115200**.

✅ Seri Monitör'de sensör değerleri görünmeli. Görünmeyen sensörün kablosuna bak.

## 3. Firebase

Ücretsiz Spark planı yeter, kredi kartı gerekmez. Menü adları konsolun İngilizce hâline göredir; konsol zamanla değişebilir.

### 3.1 Projeyi ve veritabanını aç
1. [Firebase konsolu](https://console.firebase.google.com)'na Google hesabınla gir, **Create a project** de, bir ad yaz.
   Google Analytics gerekmez, kapatabilirsin.
2. **Build → Realtime Database → Create Database** de (Firestore değil). Konum olarak Türkiye için
   **Belgium (europe-west1)**, başlangıç için **locked mode** seç.
3. **Data** sekmesinin üstündeki `https://...firebasedatabase.app` adresini not al. Bu senin **veritabanı adresin**.

### 3.2 Kuralları yayınla
**Realtime Database → Rules** sekmesindeki her şeyi sil, [`firebase/database.rules.json`](../firebase/database.rules.json)
dosyasının içeriğini yapıştır ve **Publish** de.

### 3.3 İki hesap aç
1. **Build → Authentication → Get started → Sign-in method → Email/Password**'ü aç (Enable), kaydet.
2. **Users → Add user** ile iki hesap ekle: biri masa, biri telefon için. Adreslerin gerçek olması gerekmez
   (ör. `demo-desk@example.com`, `demo-phone@example.com`). Gerçek e-posta şifreni **kullanma**; uzun, birbirinden
   farklı iki yeni şifre belirle. Şifrede `"` ve `\` olmasın.
3. **Settings → User actions**'ta **Enable create (sign-up)** seçeneğini kapat: kimse kendi kendine hesap açamasın.

### 3.4 Hesaplara yetki ver
**Users** listesinde her hesabın **User UID**'si yazar. **Realtime Database → Data**'da kökün yanındaki **+** ile şunu ekle:

```
yetkiler/
  <masa hesabının UID'si>:      "masa"
  <telefon hesabının UID'si>:   "uygulama"
```

### 3.5 API anahtarını al
1. **Project settings (dişli) → General → Your apps** altında **`</>`** (Web) simgesine bas, ad olarak `SmartDesk` yaz,
   Hosting kutusunu boş bırak ve **Register app** de. Bu yalnızca bir kayıttır; web sitesi açmaz, ücretsizdir.
2. Açılan kodda `apiKey: "..."` satırındaki değeri not al. Sonradan yine aynı sayfada, **Your apps** altında görünür.

✅ Elinde şunlar olmalı: veritabanı adresi, Web API anahtarı, masa hesabı, telefon hesabı.

## 4. Kart

1. `SmartDesk/gizli.h.ornek` dosyasını aynı klasöre `gizli.h` adıyla kopyala ve doldur:

   | Satır | Ne yazılacak |
   |---|---|
   | `WIFI_ADI`, `WIFI_SIFRE` | Wi-Fi adın ve şifren (yalnızca 2,4 GHz) |
   | `FIREBASE_URL` | Veritabanı adresi, sonunda `/` olmadan |
   | `FIREBASE_API_KEY` | Web API anahtarı |
   | `MASA_EPOSTA`, `MASA_SIFRE` | **Masa** hesabı |

   `gizli.h`'yi kimseyle paylaşma. Git bu dosyayı depoya göndermez.
2. Birden çok Wi-Fi kullanacaksan (isteğe bağlı): `SDCardContents/wifi.txt.ornek`'i doldurup SD kartın köküne `wifi.txt` adıyla koy.
   Kart listedeki sıraya göre görünen ilk ağa bağlanır; 20 sn içinde bağlanamazsa (ör. şifre yanlış) sıradaki ağa geçer.
3. `SmartDesk/SmartDesk.ino`'yu aç. **Araçlar** menüsünde kartı **Deneyap Kart v2**, **Partition Scheme**'i
   **Minimal SPIFFS** yap, portu seç ve **Yükle**.
   ESP32-S3-DevKitC-1 gibi başka bir ESP32-S3 kartı kullanıyorsan kartı **ESP32S3 Dev Module** seç; pinler
   otomatik eşlenir. Seri Monitör için kartın **UART** girişini kullan ([ayrıntı](DONANIM.md#deneyap-kart-yerine-başka-bir-esp32-s3-kartı-ör-esp32-s3-devkitc-1)).
4. Seri Monitör'ü **115200** hızında aç.

✅ `[Kimlik] Firebase girisi tamam` yazmalı ve LCD'de ekran görünmeli.

## 5. Uygulama

1. Bu sayfayı **telefonunda** aç ve şuna dokun: **[SmartDesk-genel.apk'yı indir](https://github.com/omerfatihozdemir3866-cyber/SmartDesk/releases/latest/download/SmartDesk-genel.apk)**.
   Android 8 veya üstü gerekir.
   Elle bulmak istersen: proje sayfası → **Releases** → en üstteki sürüm → **Assets** → `SmartDesk-genel.apk`.
2. İnen dosyaya dokun (bildirimden ya da **Dosyalar → İndirilenler**). "Bilinmeyen uygulamaları yükleme" izni istenirse ver,
   geri dön ve **Yükle**'ye bas. Eski bir SmartDesk sürümü kurulumu engellerse önce onu kaldır.
3. İlk açılışta **veritabanı adresini** ve **Web API anahtarını** yaz.
4. **Telefon** hesabının e-postası ve şifresiyle giriş yap (masa hesabıyla değil).

✅ Masa açıksa üstte **Canlı** yazmalı.

## 6. Son kontrol

1. Uygulamada **Ayarlar → Masayı test et**'e bas: masa bip sesi çıkarmalı.
2. Masanın önüne otur: yaklaşık 5 saniye sonra çalışma sayacı başlamalı.
3. Tarayıcıda `<veritabanı adresin>/smartdesk/durum.json` sayfasını aç: `Permission denied` yazmalı.
   Veri görünüyorsa veritabanın herkese açıktır; [3.2](#32-kuralları-yayınla)'ye dön.

## Sorun olursa

| Belirti | Bak |
|---|---|
| LCD'de yazı yok | I2C modülünün arkasındaki kontrast vidasını çevir |
| Kod yüklenirken "Sketch too big" | Partition Scheme **Minimal SPIFFS** seçili değil |
| Kartta `Giris yapilamadi (400)` | Masa e-postası, şifresi ya da API anahtarı yanlış; Email/Password açık değil |
| Kartta `Kurallar reddetti` | `yetkiler` altındaki masa UID'si ya da `"masa"` yazısı yanlış |
| Uygulama giriş yapıyor ama **Canlı** olmuyor | Telefon hesabının UID'si `"uygulama"` olarak eklenmemiş |
| Uygulama "veritabanı bulunamadı" diyor | Adres eksik kopyalanmış ya da Realtime Database yerine Firestore açılmış |
| Uygulama "masa çevrimdışı" diyor | Kart kapalı ya da Wi-Fi'ye bağlanamamış; Seri Monitör'e bak |

Ayrıntılar: [donanım](DONANIM.md) · [kart yazılımı](KART_YAZILIMI.md) · [veritabanı](FIREBASE.md) · [uygulama](ANDROID.md)
