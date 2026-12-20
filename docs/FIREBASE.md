# Firebase Realtime Database

- **Plan:** ücretsiz Spark planı
- **Konum:** Belçika (europe-west1), Türkiye'ye en yakın bölge
- **Adres:** depoda yazmaz. Kartta `SmartDesk/gizli.h`'ye, uygulamada ilk açılış ekranına yazılır.
- **Kendi projeni açmak için:** [Kurulum rehberi, 3. bölüm](KURULUM.md#3-firebase)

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

## Açık kurallardan geçiş

Kuralları açık, çalışan eski bir kurulumu olanlar [kurulum rehberindeki](KURULUM.md#32-kuralları-yayınla) **kuralları yayınlama adımını en sona bırakmalı**. Kurallar önce yayınlanırsa eski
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
