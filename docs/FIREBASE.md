# Firebase Realtime Database

- **Plan:** ücretsiz Spark planı
- **Konum:** Belçika (europe-west1), Türkiye'ye en yakın bölge
- **Adres:** depoda yazmaz. Kartta `SmartDesk/gizli.h`'ye, uygulamada ilk açılış ekranına yazılır.
- **Kendi projeni açmak için:** [Sıfırdan kurulum](#sıfırdan-kurulum)

Neden Realtime Database? Kart yazdığı anda telefon canlı akışla (SSE) veriyi alır, ücretsiz planda okuma
sayısı sınırı yoktur ve ESP32'den ek kütüphane olmadan REST ile kullanılabilir. Firestore'un günlük
50.000 okuma sınırı, birkaç saniyede bir güncellenen sensör verisi için uygun değildir.

## Veri yapısı

```
smartdesk/
├── durum/                     ← kart her 3 sn'de yazar, uygulama canlı dinler
│     mod: "CALISMA" | "MOLA" | "DURAKLADI" | "BEKLEME"
│     masada: true            hareket: false
│     kalanSn: 1432           hedefSn: 1500         oturumSn: 68
│     bugunCalismaSn: 5120    bugunMola: 3          bugunOturum: 3
│     isik: 72  (%)           isikHam: 1146 (0-4095)
│     sicaklik: 22.5          nem: 41               gurultu: 1 (10 sn'deki ses olayı)
│     mesafe: 48.3 (cm)       guncelleme: 1797105713000 (sunucu zamanı, ms)
│
├── kontrol/
│   ├── ayarlar/               ← uygulama yazar, kart okur
│   │     calismaDk: 25   molaDk: 5   mesafeCm: 60   buzzer: true   otoBaslat: true
│   └── komut/                 ← uygulama yazar, kart uygular
│         komutId: 1797105713000   islem: "baslat"|"duraklat"|"devam"|"mola"|"atla"|"sifirla"|"bip"|"kapat"|"ac"
│
├── gunluk/
│   └── 2026-12-12/            ← kart günün toplamını yazar
│         calismaSn: 5120   molaSayisi: 3   oturumSayisi: 3
│
├── olcumler/
│   └── 2026-12-13/
│       └── 14:32/             ← kart dakikada bir yazar (uygulamadaki Ortam grafikleri)
│             mod: "CALISMA"  masadaSn: 58 (o dakikada)  isik: 64 (dk ort. %)
│             sicaklik: 24.5  nem: 45  gurultu: 3 (o dakikadaki ses olayı)  mesafe: 46
│
├── oturumlar/
│   └── -Nx8a.../              ← her biten çalışma oturumu (kart POST eder)
          sureSn: 1500   tamamlandi: true   ortIsik: 70   ortSicaklik: 22.4
          gurultu: 12    baslangic: 1797104213000   bitis: 1797105713000
```

**Komutlar nasıl çalışır?** Uygulama `komut` düğümüne yeni bir `komutId` (o anki zaman) ile yazar.
Kart son gördüğü `komutId`'yi hatırlar; farklı bir değer görünce komutu bir kez uygular. Kart açılırken
orada duran eski komutu yok sayar.

**Ölçümler:** günde en fazla 1440 kayıt (~150 KB). SD kart takılıysa kart ölçümleri SD'deki CSV'den
okuyup 30'arlı paketlerle (`PATCH /smartdesk/olcumler`) yükler; `/log/senk.txt` nereye kadar
yüklendiğini tutar, internet ne kadar uzun koparsa kopsun eksikler sonradan tamamlanır.
SD yoksa son 30 dakika RAM'de bekletilir.

**Kart yeniden başlarsa** günün toplamı kaybolmaz: açılışta `gunluk/<bugün>` okunup sayaçlara eklenir.

## Sıfırdan kurulum

Bu proje ortak bir sunucu kullanmaz. Masayı yapan herkes **kendi ücretsiz Firebase projesini** açar; veriler
yalnızca o projede durur, projenin yazarı dahil başka kimse göremez. Kredi kartı gerekmez.

Menü adları Firebase konsolunun İngilizce hâline göredir; konsol zamanla değişebilir.

### 1. Projeyi ve veritabanını aç
1. [Firebase konsolu](https://console.firebase.google.com)'na Google hesabınla gir, **Create a project** de, bir ad yaz.
   Google Analytics gerekmez, kapatabilirsin.
2. **Build → Realtime Database → Create Database** de (Firestore değil). Konum olarak Türkiye için
   **Belgium (europe-west1)**, başlangıç için **locked mode** seç.
3. **Data** sekmesinin üstündeki `https://...firebasedatabase.app` adresini kopyala. Bu senin **veritabanı adresin**.

### 2. Kuralları yayınla
**Realtime Database → Rules** sekmesindeki her şeyi sil, [`firebase/database.rules.json`](../firebase/database.rules.json)
dosyasının içeriğini yapıştır ve **Publish** de.

### 3. İki hesap aç
1. **Build → Authentication → Get started → Sign-in method → Email/Password**'ü aç (Enable), kaydet.
2. **Users → Add user** ile iki hesap ekle: biri masa, biri telefon için. Adreslerin gerçek olması gerekmez
   (ör. `masa@smartdesk.local`, `telefon@smartdesk.local`). Gerçek e-posta şifreni **kullanma**; uzun, birbirinden
   farklı iki yeni şifre belirle. Şifrede `"` ve `\` olmasın.
3. **Settings → User actions**'ta **Enable create (sign-up)** seçeneğini kapat: kimse kendi kendine hesap açamasın.

### 4. Hesaplara yetki ver
**Users** listesinde her hesabın **User UID**'si yazar. **Realtime Database → Data**'da kökün yanındaki **+** ile şunu ekle:

```
yetkiler/
  <masa hesabının UID'si>:      "masa"
  <telefon hesabının UID'si>:   "uygulama"
```

### 5. Kartı ayarla
1. **Project settings (dişli) → General → Web API key** değerini kopyala. Anahtar, Authentication açıldıktan sonra görünür.
2. `SmartDesk/gizli.h.ornek` dosyasını `gizli.h` adıyla kopyala ve doldur: `FIREBASE_URL`, `FIREBASE_API_KEY`,
   `MASA_EPOSTA`, `MASA_SIFRE`. Bu dosya depoya gönderilmez; kimseyle paylaşma.
3. Kodu karta yükle. Seri Monitör'de `[Kimlik] Firebase girisi tamam` yazmalı.

### 6. Uygulamayı ayarla
1. **Genel APK**'yı kur ([nereden alınır](ANDROID.md#apk)). İlk açılışta veritabanı adresini ve Web API anahtarını yaz.
2. **Telefon** hesabının e-postası ve şifresiyle giriş yap. Masa açıksa üstte **Canlı** yazar.

### 7. Kapalı olduğunu dene
Tarayıcıda `<veritabanı adresi>/smartdesk/durum.json` sayfasını aç: `Permission denied` yazmalı.

### Sorun olursa

| Belirti | Bak |
|---|---|
| Kartta `Giris yapilamadi (400)` | E-posta, şifre ya da API anahtarı yanlış; Email/Password açık değil |
| Kartta `Kurallar reddetti` | `yetkiler` altındaki UID ya da `"masa"` yazısı yanlış |
| Uygulama giriş yapıyor ama **Canlı** olmuyor | Telefon hesabının UID'si `"uygulama"` olarak eklenmemiş |
| Uygulama "veritabanı bulunamadı" diyor | Adres eksik kopyalanmış ya da Firestore açılmış, Realtime Database açılmamış |

## Açık kurallardan geçiş

Kuralları açık, çalışan eski bir kurulumu olanlar yukarıdaki **2. adımı en sona bırakmalı**. Kurallar önce yayınlanırsa eski
kart yazılımı ve eski uygulama bağlanamaz. Giriş bilgileri boş bırakılan kart kimliksiz bağlanır; bu yalnızca kurallar
açıkken çalışır. Geliştirme dönemindeki veritabanının açık kuralları **11 Ocak 2027**'de sona erer.

## Güvenlik

Kart ve uygulama kendi hesabıyla giriş yapar (Firebase Authentication, e-posta + şifre). Kurallar
[`firebase/database.rules.json`](../firebase/database.rules.json) dosyasındadır:

| Kim | Okur | Yazar |
|---|---|---|
| **masa** (kart) | `smartdesk/` | `durum`, `gunluk`, `olcumler`, yeni `oturumlar`; `ayarlar` yalnızca hiç yoksa |
| **uygulama** (telefon) | `smartdesk/` | `kontrol/komut`, `kontrol/ayarlar` |
| Giriş yapmayan ya da yetki verilmemiş hesap | hiçbir şey | hiçbir şey |

- Geçmiş kayıtları kimse silemez; biten bir oturum sonradan değiştirilemez.
- Her alanın türü ve sınırı denetlenir (ör. çalışma süresi 1–180 dk, bilinmeyen komut reddedilir).
- Rol, `yetkiler/<kullanıcı UID>` düğümünden okunur. Bu düğüm yalnızca Firebase konsolundan değiştirilebilir.
- Kart, sunucunun sertifikasını ESP32 paketindeki kök sertifika listesiyle doğrular.
- Uygulama şifreyi saklamaz; yenileme anahtarını Android Keystore ile şifreleyip saklar.

Kurallar her gönderimde GitHub Actions'ta emülatörle denenir (`firebase/test/kurallar.test.mjs`).

### Bilinen sınırlar

- Kartı eline geçiren biri, içindeki masa hesabı bilgisini okuyabilir (flash şifrelemesi açık değil). Kart kaybolursa
  konsoldan masa hesabının şifresini değiştir ya da hesabı kapat.
- İnternet yokken biten oturumlardan en fazla 10'u sırada bekler ve elektrik kesilirse buluta gitmez; SD karttaki
  `oturumlar.csv`'de kalır. Dakikalık ölçümlerde bu sınır yoktur, SD'den sonradan yüklenir.
