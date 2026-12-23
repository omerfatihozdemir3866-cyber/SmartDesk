# Kayıt Günlüğü

SmartDesk projesinin geliştirme süreci. En yeni kayıt en üstte.

---

## 23 Aralık 2026 – Kendi LCD ve DHT22 sürücülerimiz (henüz yayınlanmadı)

- **Dış kütüphane kalmadı:** `LiquidCrystal I2C`, `DHT sensor library` ve `Adafruit Unified Sensor` yerine
  kendi kütüphanelerimiz yazıldı: `AutoLcdI2C` ve `DhtEdge` (kopyaları projede). Arduino IDE'ye yalnız `esp32` kart paketi kuruluyor.
- **LCD:** adres kendiliğinden bulunuyor (0x27 ya da 0x3F); kablo çıkıp takılınca ekran yeniden başlıyor.
- **DHT22:** bitler kesmeyle zamanlanıyor, okurken kesmeler kapatılmıyor; hatanın nedeni seri monitöre yazılıyor.
- İkisi de ayrı depoda ve testli: [AutoLCD-I2C](https://github.com/omerfatihozdemir3866-cyber/AutoLCD-I2C), [DHT-Edge](https://github.com/omerfatihozdemir3866-cyber/DHT-Edge).

---

## 23 Aralık 2026 – Proje taraması: hata düzeltmeleri (henüz yayınlanmadı)

- **Günlük toplam:** kartın kalıcı hafızasında da saklanıyor. İnternet yokken gün biterse ya da kart yeniden
  başlarsa kaybolmuyor, bağlantı gelince buluta yazılıyor. Hesaplar `tests/senk_test.cpp` ile test ediliyor.
- **DHT22:** 30 sn okunamazsa sıcaklık ve nem boş sayılıyor; eski değer kaydedilmiyor.
- **Elektrik kesintisi:** devam edilmeyen oturumun bitişi, kesintiden önceki son kayıt anı oluyor.
- **Uygulama, "Bugün":** kapalı masanın dünkü süresi artık bugüne yazılmıyor.
- **Uygulama, ayarlar:** ayarlar okunamadıysa düzenlenemiyor; varsayılanlar gerçek ayarların üstüne yazılmıyor.
  Mola kaydırıcısı 16 ve 22 dakikayı doğru gösteriyor.
- **Uygulama, güncelleme:** telefon döndürülse de indirme sürüyor, pencere takılmıyor.
- **Uygulama, bağlantı:** telefonun saati yanlışsa masa çevrimdışı görünmüyor. Geçmiş alınamazsa eski liste
  ekranda kalıyor ve uyarı çıkıyor.

---

## 21 Aralık 2026 – Sürüm 1.5.0: uygulama içinden güncelleme, LCD dili, iki dilli CSV

- **Güncelleme:** uygulama açılışta GitHub Releases'i denetliyor; yeni sürüm varsa genel APK'yı indirip
  Android'in kurulum ekranını açıyor. İndirilen dosyanın paket adı, sürümü ve imzası kurulumdan önce denetleniyor.
  Ayarlar → Hakkında'da sürüm numarası ve "Güncellemeleri denetle" var.
- **LCD dili:** artık uygulamadan seçiliyor (Ayarlar → LCD dili) ve kartın hafızasında saklanıyor; internet
  yokken yeniden açılışta da aynı dil kalıyor. `LCD_ENGLISH` yalnız ilk açılıştaki varsayılan (İngilizce).
  Firebase kurallarına isteğe bağlı `lcdDil` ("tr" / "en") eklendi.
- **İki dilli CSV:** SD karttaki ölçüm ve oturum dosyalarının başlıkları (`tarih/date;saat/time;…`) ve
  değerleri (`CALISMA/WORKING`, `evet/yes`) Türkçe/English. Buluta yükleme eski ve yeni biçimi okuyor.
  Var olan dosyalar eski başlıklarıyla kalır; yeni günlerin dosyaları yeni başlıkla açılır.

---

## 21 Aralık 2026 – Sürüm 1.4.2: veri kaybı ve imza düzeltmeleri

- **SD okuma hatası:** bir günün dosyası açılamazsa o gün artık atlanmıyor. Dosya gerçekten yoksa
  sonraki güne geçiliyor; okuma hatasıysa sonra yeniden deneniyor.
- **SD yazma:** satırın tam yazıldığı (yazılan bayt ve dosya boyutu) kontrol ediliyor. Kart doluysa kayıt
  yapılmış sayılmıyor; dakikalık ölçüm RAM kuyruğunda bekliyor.
- **Oturum kuyruğu:** biten oturumlar SD'deki `/log/oturum_kuyruk.csv`'ye yazılıyor ve buradan buluta
  gönderiliyor. Sınır yok, kart yeniden başlasa da kaybolmuyor. SD yoksa RAM kuyruğu (20) kullanılıyor;
  dolarsa bu Seri Monitör'de yazıyor.
- **Bitiş zamanı:** oturumun gerçek bitiş anı saklanıyor. İnternet saatler sonra gelse de geçmiş doğru sıralanıyor.
- **Kapanış:** Firebase son durumu kabul etmezse "gönderildi" yazılmıyor; 3 sn'de bir, en fazla 15 sn yeniden deneniyor.
- **APK imzası:** 1.4.0 ve 1.4.1 GitHub'da her derlemede farklı bir anahtarla imzalanmıştı. Gradle artık anahtar
  dosyasını açıkça kullanıyor, GitHub Actions da parmak izini kontrol ediyor (`docs/ANDROID.md`).

---

## 21 Aralık 2026 – Sürüm 1.4.1: düzeltmeler

- **SD → bulut senkronu:** sayı denetimi sıkılaştırıldı (`26..3`, `1.`, `05` gibi değerler artık geçersiz).
  Firebase bir paketi 400 ile reddederse kayıtlar tek tek denenir; yalnız bozuk kayıt atlanır, sağlam
  ölçümler yine yüklenir. Ağ koparsa senk işareti yalnız yüklenen kayıtlar kadar ilerler.
  Bu mantık `SenkYardimci.h`'ta; `tests/senk_test.cpp` ile bilgisayarda test ediliyor.
- **Wi-Fi:** öncelikli ağ görünse de şifresi yanlışsa masa ona takılmıyor, 20 sn sonra sıradaki ağa geçiyor.
  Hiç ağ tanımlı değilse (boş `wifi.txt` ve `gizli.h`) sıfıra bölme yok; masa internetsiz çalışıyor.
- **Sensör testi (`SensorTest`):** dokunmatik pin D3'ten ana yazılımdaki gibi D12'ye (GPIO11) alındı,
  açıklama düzeltildi. Otomatik kart seçimine katıldı, otomatik derlemeye eklendi.

---

## 21 Aralık 2026 – Sürüm 1.4.0: başka ESP32-S3 kartları ve İngilizce LCD

- **Otomatik kart seçimi:** `KartPinleri.h` kartı derlemede tanır. "Deneyap Kart v2" seçiliyse hiçbir şey değişmez.
  Başka bir ESP32-S3 kartı (ör. DevKitC-1 için "ESP32S3 Dev Module") seçilirse D'li adlar ve SD pinleri aynı
  GPIO'lara eşlenir. ESP32-S3 olmayan kartta derleme açık bir hatayla durur.
- **LCD:** `Wire.begin()` artık GPIO47 / GPIO21'i açıkça kullanıyor. Önceden ESP32S3 Dev Module'de I2C 8/9'a
  gidip DS1302 pinleriyle çakışıyordu.
- **Seri Monitör:** derleme çıktısı DevKitC'de hangi USB girişinin (UART / USB) kullanılacağını yazıyor; kart açılışta adını yazdırıyor.
- **LCD dili:** `SmartDesk.ino`'nun başındaki `LCD_ENGLISH` ile LCD yazıları İngilizce olabiliyor.
- Otomatik derleme her kodu ESP32S3 Dev Module için de deniyor.

---

## 20 Aralık 2026 – Kutu, DHT22 ve uygulamada güç tuşu

- **Kutu:** OpenSCAD ile 3D baskı kutusu tasarlandı (`Enclosure/`): gövde, kapak, STL dosyaları, kâğıt şablon ve
  montaj kılavuzu. Gövde PETG ile basıldı.
- **DHT11 → DHT22:** sıcaklık/nem sensörü beyaz DHT22 (AM2302) modülüyle değiştirildi; pin aynı (D5), VCC 3.3V.
- **Mesafe ölçümü:** yankı gelmeyen (-1) ölçümler medyana katılmıyor; en az 2 geçerli ölçüm yoksa -1 dönüyor.
- **Uygulama:** masa canlıyken her sekmede üstte kırmızı güç tuşu var, kapatmadan önce onay soruyor.
- **İngilizce:** uygulama (sürüm 1.1.0) telefonun diline göre Türkçe ya da İngilizce açılıyor; `README.en.md` eklendi (şimdi `README.md`).
- **STL:** depodaki gövde, 14 Aralık 2026'da basılan sürüm. Breadboard kullanmayanlar için düz tabanlı gövde eklendi (henüz basılmadı).
- **Güvenlik:** Firebase girişi (masa ve uygulama için ayrı hesap), alan denetimli kurallar, kartta sertifika doğrulaması.
- **Herkes için APK:** adres içermeyen genel APK ilk açılışta kullanıcının kendi Firebase projesini sorar; sıfırdan Firebase rehberi yazıldı.
- **Mimari:** kart kodu tek dosyadan 14 modüle bölündü; uygulamaya ve Firebase kurallarına otomatik testler eklendi.
- **Paket adı:** uygulamanın paket adı `com.smartdesk.app` oldu; telefondaki eski uygulama elle silinmeli.
- **APK imzası:** GitHub derlemesi artık hep aynı anahtarla imzalıyor.
- Ekran görüntüleri ve belgeler yenilendi.

---

## 13 Aralık 2026 – Bölme ayarı: Minimal SPIFFS

- Kod, 1,25 MB'lık kod bölmesinin %88'ini dolduruyordu. Bölme ayarı **Minimal SPIFFS** yapıldı:
  kod bölmesi 1,9 MB oldu (SmartDesk ≈ %58). SPIFFS 190 KB'a indi; veriler SD karta yazıldığı için kayıp yok.
- Otomatik derleme de bu ayarla bin üretiyor. Arduino IDE'den yüklerken aynı ayar seçilmeli.

---

## 13 Aralık 2026 – GitHub deposu ve otomatik derleme

- Proje herkese açık GitHub deposuna taşındı: `omerfatihozdemir3866-cyber/SmartDesk`.
  (Önce denenen Colab derleme not defteri kaldırıldı.)
- **Gizli bilgiler depoda yok:** Wi-Fi (`wifi.txt`, `gizli.h`), imza anahtarı, APK ve video `.gitignore`'da.
  Firebase adresi koddan çıkarıldı: kartta `gizli.h`'deki `FIREBASE_URL`, uygulamada
  `local.properties`'teki `firebase.url` (derlemede `BuildConfig.FIREBASE_URL`). Örnek dosyalar:
  `gizli.h.ornek`, `wifi.txt.ornek`. Göndermeden önce sır taraması yapıldı.
- **GitHub Actions (`derle.yml`):** her gönderimde 4 Arduino kodu ve APK derleniyor. Firebase adresi
  GitHub Secrets'tan geliyor; içinde adres bulunan `SmartDesk.bin` ve APK, `CIKTI_SIFRE` ile şifreli zip.
- **Depo güvenliği:** sır taraması ve push protection, Dependabot uyarıları ve güncellemeleri açık;
  Actions jetonu salt okunur; dışarıdan gelen katkıların derlemesi onay istiyor. Ayrıntı: `SECURITY.md`.
- Uygulama yeni ayarla derlenip emülatörde denendi: Firebase'e bağlanıyor ("Canlı").

## 13 Aralık 2026 – DS1302 saat modülü

- **Bağlantı:** VCC → 3.3V (5V değil), GND → GND, CLK → D13, DAT → D14, RST → D15.
  I2C değil (SDA/SCL'ye bağlanmaz). Varta CR2032 pil (ölçülen 3,3 V); modülde şarj devresi
  kodla kapatılıyor.
- `RTCTest/RTCTest.ino`: bağlantı (RAM yaz-oku) testi, saati gösterme, elle / derleme anına ayarlama.
- `RTCSetup/RTCSetup.ino`: SD'deki `wifi.txt` ile internete bağlanıp NTP saatini tam saniye
  anında modüle yazıyor, sonra farkı ms olarak ölçüyor. Sonuç: modül gerçek saatten **−160 ms**
  (saat ayarlanırken kristalin yeniden başlama süresi), 10 sn arayla değişmiyor.
- **Ana koda eklendi:** açılışta saat modülden okunup kartın saati yapılıyor; internet yokken de
  ölçümler doğru tarihli dosyaya yazılıyor ve sonradan buluta yükleniyor (`saatsiz.csv` artık
  yalnız modül ayarsızsa kullanılıyor). NTP saati gelince modül düzeltiliyor (açılıştan sonraki ilk
  senkronda, sonra en fazla 6 saatte bir). Modül takılı değilse kod bunu anlayıp eskisi gibi çalışıyor.

## 13 Aralık 2026 – Kesinti kurtarma, SD senkronizasyonu, Analiz

- **Elektrik kesintisi kurtarma:** çalışma/duraklama sırasında oturum (kalan süre, geçen süre,
  ışık/sıcaklık/gürültü toplamları, başlangıç) 15 sn'de bir kartın kalıcı hafızasına (NVS) yazılıyor;
  SD kart gerekmiyor. Oturum bitince (mola, sıfırla, zaman aşımı, kapatma) kayıt siliniyor.
  Açılışta kayıt varsa LCD "Yarim oturum NNd / Devam? Dokun" diyor:
  kısa dokunma → kalınan yerden devam (masaya oturunca sayaç işler), 3 sn basılı tutma ya da
  30 sn dokunmama → oturum "yarıda kaldı" olarak geçmişe yazılıyor. Uygulamadan "Başlat" da devam ettirir.
  1 dakikadan kısa oturumlar için soru sorulmuyor.
- **SD → Firebase senkronizasyonu:** SD varken ölçümler artık doğrudan SD'den buluta yükleniyor.
  `/log/senk.txt` hangi günün dosyasında nereye kadar yüklendiğini tutuyor; ağ görevi 20 sn'de bir
  yeni satırları 30'arlı paketlerle (tek PATCH) gönderiyor. İnternet saatlerce/günlerce koparsa
  bağlantı gelince aradaki günler sırayla tamamlanıyor, kart yeniden başlasa da kaldığı yerden devam ediyor.
  SD yoksa eski 30 dk'lık RAM kuyruğu kullanılıyor. SD'ye ana döngü ile ağ görevi aynı anda
  erişmesin diye `sdKilit` eklendi. Saatsiz kayıtlar (`saatsiz.csv`) yüklenmiyor.
- **Uygulama – Analiz bölümü** (Geçmiş ekranı): son 7 günün dakikalık ölçümlerinden
  bu hafta / geçen hafta çalışma karşılaştırması; gürültülü (≥3 ses/dk) ve sessiz dakikalarda masada
  kalma oranı; ışık (loş/orta/aydınlık) ve sıcaklık (serin/ılık/sıcak) aralıklarına göre masada kalma
  oranı ve "en iyi" aralık; tamamlanan ve yarıda kalan oturumların ortalama ortamı. Her grup için en az
  10 dk, toplamda en az 30 dk veri yoksa "az veri" yazıyor. Geçmiş günler telefonda önbelleğe alınıyor.
- Ortam grafiklerinde tek kalan ölçümler artık nokta olarak çiziliyor.
- **Wi-Fi yedek ağa geçmiyordu:** ağ gidince otomatik yeniden bağlanma eski ağı denemeye devam ediyor,
  bu sırada yapılan tarama başarısız oluyordu; kod da "hiçbiri görünmüyor" deyip yine 1. ağa dönüyordu.
  Düzeltme: taramadan önce otomatik bağlanma kapatılıp bağlantı bırakılıyor, tarama olmazsa 2 kez
  tekrarlanıyor, yine olmazsa ağlar sırayla deneniyor (hep birincide takılmıyor). Geçiş süresi 30 → 20 sn.
- Hata düzeltmesi: ViewModel'de önbellek `init`'ten sonra tanımlandığı için uygulama açılışta çöküyordu.
- Analiz bölümü emülatörde gerçek (4 dk'lık) veriyle "az veri" hâlinde denendi; dolu hâli kart açık
  olduğu için deneme verisiyle denenmedi.

## 13 Aralık 2026 – SD kart kaydı ve ortam grafikleri

- Kartın üstündeki microSD yuvası test edildi (`SDCardTest/SDCardTest.ino`). Kioxia Exceria 32 GB:
  SDHC, 29,1 GB, yazma 3,4 MB/sn, okuma 3,7 MB/sn (1-bit SDMMC, GPIO12/13/14, kablo yok).
  İlk denemede "bağlanamadı" hatası kartın yuvaya tam oturmamasındandı.
- **Kart yazılımı:** dakikada bir o dakikanın özeti çıkarılıyor: masada geçen saniye, ortalama ışık,
  sıcaklık, nem, ses olayı sayısı, mesafe.
  - SD'ye `/log/YYYY-MM-DD.csv` olarak yazılıyor (saat yoksa `/log/saatsiz.csv`).
  - Her biten oturum `/oturumlar.csv` dosyasına da ekleniyor (Firebase'e gidemese bile kalır).
  - CSV'ler `;` ile ayrılıyor ve ondalık virgül kullanıyor: Türkçe Excel çift tıklayınca doğru açıyor.
  - Aynı özet Firebase'e `olcumler/<tarih>/<SS:DD>` olarak gidiyor (30 dk'lık kuyruk).
  - SD kart yoksa ya da çıkarılırsa masa normal çalışıyor; kart sonradan takılırsa dakika başında yakalanıyor.
  - Seri monitör satırına `sd:` eklendi; açılışta LCD'de "SD kart hazir" yazıyor.
- **Uygulama:** Geçmiş ekranına "Ortam" bölümü eklendi: gün seçici, özet (masada süre, ortalama
  sıcaklık ve ışık), sıcaklık / nem / ışık çizgi grafikleri (sıcak ve yetersiz ışık eşikleri kesikli çizgi),
  gürültü ve masada geçen süre çubuk grafikleri. Grafiğe dokunup kaydırınca o dakikanın değerleri
  tüm grafiklerde birlikte görünüyor. Masa kapalıyken oluşan boşluklarda çizgi kesiliyor.
- Emülatörde geçici deneme verisiyle (12 Aralık) denendi, sonra deneme verisi silindi.
- **Wi-Fi listesi SD'de:** kart açılışta SD kökündeki `wifi.txt` dosyasını okuyor (`ag=` / `sifre=`
  satırları, en fazla 6 ağ). Çevreyi tarayıp listedeki sıraya göre görünen ilk ağa bağlanıyor;
  `gizli.h`'deki ağ her zaman en sonda yedek. Bağlantı 30 sn koparsa yeniden tarıyor.
  Ağ değiştirmek için kodu yüklemek gerekmiyor: SD kartı bilgisayarda açıp `wifi.txt`'yi düzenlemek yeterli.
  Hazır dosya: `SDCardContents/wifi.txt` (şifre içerir, paylaşılmamalı).

## 13 Aralık 2026 – Kapat / aç özelliği

- Dokunmatik tuşun yeni süreleri:
  - 3 saniyeden kısa: Başlat / Duraklat / Devam / Molayı atla.
  - 3–7 saniye basılı tutup bırakma: Sıfırla. 3. saniyede kısa bir bip duyulur ve LCD'de "Birak: Sifirla" ile kapanmaya kalan süre görünür.
  - 7 saniye basılı tutma: Sistem kapanır. Bu süre ilk tasarımda 10 saniyeydi, aşağıdaki ölçüme göre 7'ye indirildi.
  - Kapalıyken 2 saniye basılı tutma: Sistem açılır.
- Kapanma, yazılımsal bir uyku hâli. Devam eden oturum ve günün toplamı buluta kaydedilir. LCD ışığı, buzzer, sensörler ve sayaç durur.
  Wi-Fi açık kalır: Kart 3 saniyede bir "aç" komutu var mı diye bakar, 20 saniyede bir de bulutta
  "buradayım" kaydı günceller. Açılış, kartı yeniden başlatarak yapılır.
- Uygulama: Ayarlar sekmesinde "Masayı kapat", Panel'de "Masa kapatıldı" kartı ve "Masayı aç"
  düğmesi var. Üst çubukta "Kapatıldı" yazar. Komut adları: `kapat`, `ac`.
- Uygulamada "Sıfırla" düğmesine onay penceresi eklendi ("Oturum sıfırlansın mı?" / Vazgeç).
  Oturum 1 dakikayı geçtiyse pencerede kaç dakikanın yarıda kalmış oturum olarak kaydedileceği yazar.
- Proje köküne `Emulator_SmartDesk.cmd` eklendi: emülatörü açar, en yeni `SmartDesk.apk`'yı kurar, uygulamayı başlatır.
- **Dokunmatik D6'dan D3'e taşındı.** Modül 5V ile beslendiği için dokunulunca D6'ya 5V veriyordu. Bu yüzden modül ısındı ve
  dokunuş algılanmadı. Artık VCC 3.3V'a, I/O D3'e (GPIO44) bağlanıyor. Durum satırında `dokunma:0/1` görünüyor.
- D3'te 10 sn ile kapanma denendi ve çalıştı. Ama kart geri açılmadı. Sebebi: 2 saniyelik açma süresi
  sensörün anlık kopmalarıyla sürekli baştan başlıyordu. Bu yüzden `dokunmaOku()` eklendi: 200 ms'den kısa kopmalar
  "bırakıldı" sayılmıyor. Kapalıyken yapılan dokunmalar da Seri Monitör'e yazılıyor.
- Dokunmatik D12'ye (GPIO11) taşındı ve `INPUT_PULLDOWN` yapıldı. Sebebi: D3 aynı zamanda UART RX ucu, pin boştayken de "sürekli basılı" okunuyordu.
- Ölçüm: TTP223B ~9,3 sn basılı kalınca kendini yeniden ayarlayıp "bırakıldı" veriyor (Seri Monitör'de hep ~9457 ms).
  Bu yüzden kapanma süresi **10 sn → 7 sn** yapıldı. Sıfırlama artık 3–7 sn arasında bırakınca oluyor.
- Seri Monitör'e dokunma kayıtları eklendi (`[Dokunma] basildi`, `birakildi (… ms)`). Modülde
  LED olmadığı için dokunmanın algılandığı buradan görülebilir.
- Kod dosyasına yanlışlıkla yazılmış bir metin ("güzel bir") temizlendi. Bu metin derlemeyi bozuyordu.

---

## 12 Aralık 2026 – İlk gerçek bağlantı ve tanıtım videosu

- Kart, `gizli.h`'deki 2.4 GHz ağa bağlandı ve Firebase'e veri göndermeye başladı. Uygulamadan
  gönderilen komutlar (duraklat, mola) gerçek kartta çalıştı. Yani masa–bulut–telefon zinciri gerçek
  donanımla doğrulandı.
- Gerçek odadaki ilk ölçümler: ışık %25 (gece), sıcaklık 26,2 °C, nem %52.
- Ders: Taklit kart ile gerçek kart aynı veritabanı yolunu kullandığı için çakıştılar. Deneme
  verisi yazmadan önce gerçek kart kapatılmalı.
- `SmartDesk_Tanitim.mp4` hazırlandı: 70 sn, 1080x1920. Açılış, problem, çözüm, uygulamanın yedi
  özelliği ve kapanış sahnelerinden oluşuyor. Uygulama görüntüleri emülatörden, kart kapalıyken
  deneme verisiyle kaydedildi; deneme verisi sonra silindi.

---

## 12 Aralık 2026 – v1.0: Asıl sistem, bulut ve Android uygulaması

### Kart yazılımı (`SmartDesk/SmartDesk.ino`)
- Durum makinesi yazıldı: **BEKLEME → ÇALIŞMA → MOLA**, ayrıca **DURAKLADI**.
- Masada olma algılama: HC-SR04 medyan filtresi + PIR yedeği + kararlılık gecikmesi.
- Otomatik başlatma (oturunca 5 sn), otomatik duraklatma (kalkınca 20 sn).
- Dokunmatik buton: kısa dokunuş / 2 sn basılı tutma (sıfırla).
- Bloklamayan buzzer melodileri (mola, başlangıç, bitiş, hatırlatma).
- LCD'de kalan süre ve sırayla değişen bilgi/uyarı satırı.
- Işık, sıcaklık/nem ve gürültü ölçümü; oturum başına ortalamalar.
- Firebase'e REST ile bağlantı, ESP32-S3'ün ikinci çekirdeğinde ayrı görev olarak.
- NTP ile Türkiye saati; günlük özetler ve gece yarısı sıfırlama.
- İnternet kesilirse oturumlar kuyrukta bekletilip sonra gönderiliyor.
- Deneyap Kart v2 için derlendi: program alanının %82'si, RAM'in %14'ü kullanılıyor.

### Bulut (Firebase)
- Firebase projesi, Realtime Database (Belçika) oluşturuldu.
- Veritabanı "kilitli" modda kurulmuştu; yalnızca `smartdesk/` düğümünü 11 Ocak 2027'ye kadar açan
  kurallar yazıldı. Bilgisayardan yazma-okuma ve kök erişiminin reddedildiği test edildi.
- Veri yapısı belirlendi: `durum`, `kontrol/ayarlar`, `kontrol/komut`, `gunluk`, `oturumlar`.

### Android uygulaması (`SmartDeskApp/`, `SmartDesk.apk`)
- Kotlin + Jetpack Compose + Material 3, koyu ve modern tasarım.
- Panel: gradyanlı halka zamanlayıcı, uzaktan kontrol, bugün özeti, ortam kartları, öneri.
- Geçmiş: haftalık çubuk grafik, özet kutuları, son oturumlar listesi.
- Ayarlar: süre kaydırıcıları, hazır seçenekler, mesafe eşiği, buzzer ve otomatik başlat.
- Firebase SDK'sı olmadan REST + canlı akış (SSE) ile bağlantı.
- Emülatörde (Pixel 3a, Android 12), kartı taklit eden bir betikle test edildi: canlı veri, Duraklat /
  Mola komutları ve ayar kaydetme çalıştı. Testte bulunan tasarım kusurları (taşan düğme yazısı, kesilen
  özet kutuları, bitişik etiket, açık renkli bildirim, dolu halkadaki çentik) düzeltildi.
  Deneme verileri testten sonra veritabanından silindi.
- APK boyutu: ~1 MB (R8 ile küçültülmüş).

### Belgeler
- `README.md`, `docs/DONANIM.md`, `docs/KART_YAZILIMI.md`, `docs/FIREBASE.md`, `docs/ANDROID.md`.

### Teknoloji kararları
| Karar | Seçilen | Alternatifler | Neden |
|---|---|---|---|
| Bulut | Firebase Realtime DB | Firestore, Cloudflare, ThingSpeak, Blynk | Canlı akış, okuma sınırı yok, ESP32'den kolay |
| Uygulama | Kotlin + Compose | MIT App Inventor | Bilgisayarda Android araçları hazır; daha modern arayüz |
| DB bölgesi | Belçika | ABD | Daha düşük gecikme, veri Avrupa'da |

---

## 12 Aralık 2026 – Sensör testleri ve proje analizi

- Tüm sensörleri okuyup LCD'de sayfa sayfa gösteren test sketch'i yazıldı (`SensorTest/`).
- Aktif buzzer D9'a eklendi.
- TTP223B'nin havadayken algılamadığı görüldü; düz bir yüzeye sabitlenip kart yeniden başlatılınca
  sorun çözüldü.
- Ön Değerlendirme Raporu (ÖDR) analiz edildi. Tespitler:
  - Metinde "SmartDesk", görselde "FocusGen" adı geçiyor → tek isme karar verilmeli.
  - Görseldeki LCD metni 16 karakteri aşıyor ve Türkçe karakter içeriyor.
  - DHT11, KY-038, PIR ve dokunmatik buton raporda yok → projeye eklendi.
  - Özgünlük bölümü güçlendirilmeli (telefonsuz, otomatik algılama, ortam analizi).

---

## Yapılacaklar

- [x] `gizli.h` dosyasına Wi-Fi bilgilerini yazıp kartı yüklemek
- [ ] Gerçek masada oturarak tam bir çalışma–mola döngüsünü denemek
- [x] Işık sensörünün yönü: D1 analog okuyor (0–4095), karanlıkta değer artıyor → `ISIK_TERS 1` doğru
- [ ] Mesafe eşiğini gerçek masada ayarlamak
- [ ] SD kayıtlı yeni kart kodunu yükleyip `/log` CSV'lerini ve uygulamadaki Ortam grafiklerini gerçek veriyle görmek
- [ ] 11 Ocak 2027'den önce kalıcı Firebase güvenlik kurallarını yazmak
- [ ] ÖDR'deki isim ve görsel tutarsızlıklarını düzeltmek
- [ ] Masa prototipine sensörleri yerleştirmek (ultrasonik öğrenciye bakacak)
