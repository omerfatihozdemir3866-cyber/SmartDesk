# Firebase Realtime Database

- **Plan:** ücretsiz Spark planı
- **Konum:** Belçika (europe-west1), Türkiye'ye en yakın bölge
- **Adres:** depoda yazmaz (güvenlik). Kartta `SmartDesk/gizli.h` içindeki `FIREBASE_URL`,
  uygulamada `SmartDeskApp/local.properties` içindeki `firebase.url`, GitHub'da derlerken
  `FIREBASE_URL` adlı gizli anahtar (Secrets) kullanılır.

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
└── oturumlar/
    └── -Nx8a.../              ← her biten çalışma oturumu (kart POST eder)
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

## Güvenlik kuralları

Şu an geçerli olan (geliştirme dönemi) kurallar:

```json
{
  "rules": {
    "smartdesk": {
      ".read":  "now < 1799625600000",
      ".write": "now < 1799625600000"
    }
  }
}
```

- Yalnızca `smartdesk/` düğümü açık, veritabanının geri kalanı kapalı.
- `1799625600000` = **11 Ocak 2027**. O tarihten sonra erişim kendiliğinden kapanır.

### Süre dolmadan yapılacak

Kalıcı kurallar yazılmalı. Öneri:
- Kart ve uygulama için **Firebase Authentication (anonim giriş veya e-posta)** eklemek ve
  `auth != null` koşulu koymak,
- ya da en azından alanları doğrulamak (`.validate`) ve `durum/` yazmasını sadece karta bırakmak.

Kurallar konsolda **Realtime Database → Rules** sekmesinden düzenlenir.
