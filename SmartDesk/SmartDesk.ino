// LCD dili, ilk acilis icin / LCD language on first start: 0 = Turkce, 1 = English
// Sonra uygulamadan degistirilir (Ayarlar > LCD dili) / later changed from the app (Settings > LCD language)
#define LCD_ENGLISH 1

/*
  ===================================================================
   SmartDesk - Akilli Calisma Masasi
  ===================================================================
   Kart   : Deneyap Kart v2 (ESP32-S3). Baska ESP32-S3 kartlari (or. DevKitC-1,
            "ESP32S3 Dev Module") da olur: pinler KartPinleri.h'de otomatik eslenir.
   Bulut  : Firebase Realtime Database (REST API, ek kutuphane yok)

   Ne yapar?
   - HC-SR04 (+PIR destekli) ile ogrencinin masada olup olmadigini algilar.
   - Ogrenci oturunca calisma sayacini (varsayilan 25 dk) otomatik baslatir,
     masadan kalkinca sayaci duraklatir.
   - Sure dolunca buzzer ile mola zamanini bildirir, mola sayacini baslatir.
   - Isik, sicaklik/nem ve gurultuyu olcer; calismaya uygun degilse uyarir.
   - Her seyi 16x2 LCD'de gosterir ve Firebase'e gonderir.
   - Android uygulamasindan gelen komutlari (baslat/duraklat/mola/sifirla)
     ve ayarlari (calisma/mola suresi, mesafe esigi, buzzer) uygular.
   - Internet yoksa masa tek basina calismaya devam eder.
   - Kartin microSD yuvasina takili SD karta dakikada bir ortam olcumu
     (/log/YYYY-MM-DD.csv) ve her biten oturumu (/oturumlar.csv) yazar.
     SD kart yoksa bu kisim atlanir, masa normal calisir.
     CSV'ler ';' ile ayrilir, Turkce Excel cift tiklayinca dogru acar.
     Ayni dakikalik ozet Firebase'e de gider: uygulamada Gecmis > Ortam grafikleri.
     Internet kopsa bile SD'deki kayitlar baglanti gelince buluta yuklenir
     (/log/senk.txt nereye kadar yuklendigini tutar).
   - Elektrik kesilirse yarim kalan calisma oturumu SD kartta kalir
     (SD yoksa kartin kendi hafizasinda);
     acilista LCD "Devam? Dokun" der. Dokunursan kaldigin yerden devam eder,
     30 sn dokunmazsan oturum "yarida kaldi" olarak gecmise yazilir.

   Baglantilar:
     KY-038 Ses (D0 cikisi) -> D0      PIR Hareket  -> D4
     Isik Seviyesi Olcer    -> D1      DHT22 (AM2302) -> D5 (VCC 3.3V)
     TTP223B Dokunmatik     -> D12 (VCC mutlaka 3.3V!)   Aktif Buzzer -> D9
     HC-SR04  Echo -> D7 (gerilim bolucu ile!)  Trig -> D8
     LCD 16x2 I2C (0x27)    -> SDA / SCL
     microSD (kart uzerinde) -> GPIO12/13/14, kablo gerekmez (FAT32)
     DS1302 saat modulu     -> CLK D13, DAT D14, RST D15, VCC 3.3V (5V DEGIL!)
                               (CR2032 pil; modul yoksa saat yalniz internetten)

   Dokunmatik buton:
     Kisa dokunma (< 3 sn): Baslat / Duraklat / Devam / Molayi atla
     3-7 sn basili tutup birak: Oturumu sifirla
     7 sn basili tut      : Sistemi kapat (LCD, buzzer, sensorler, sayac durur;
                            Wi-Fi acik kalir, uygulamadan acilabilsin diye)
     Kapaliyken 2 sn tut  : Sistemi yeniden ac (uygulamadan "Masayi ac" da olur)

   Ek kutuphane gerekmez: LCD ve DHT suruculeri bu klasorde (AutoLcdI2C.h, DhtEdge.h)
   Wi-Fi bilgileri: SD kartin kokundeki wifi.txt (oncelik sirasina gore birden
   fazla ag), yoksa gizli.h. Ornek dosya: SDCardContents/wifi.txt.ornek
  ===================================================================

   Dosyalar (her biri bir oncekini kullanir):
     Ortak.h         pinler, sabitler, tipler, paylasilan veriler
     Buzzer.h        bip melodileri
     AutoLcdI2C.h    kendi LCD kutuphanemiz
     DhtEdge.h       kendi DHT22 kutuphanemiz
     Lcd.h           satir yazma, gecici mesaj
     Sensorler.h     ultrasonik mesafe
     SdKart.h        CSV kayitlari
     Saat.h          DS1302 ve NTP
     WifiListesi.h   wifi.txt, ag secimi
     GunToplami.h    gunun toplamini kalici hafizada saklama
     DurumMakinesi.h calisma / mola mantigi, kesinti kurtarma, komutlar
     Ekran.h         LCD sayfalari
     Kimlik.h        Firebase girisi, sertifika dogrulamasi
     Bulut.h         Firebase istekleri
     Senkron.h       SD -> Firebase
     AgGorevi.h      cekirdek 0 dongusu
     Guc.h           kapatma / acma
   ===================================================================
*/

#include "Guc.h"

// ------------------------------------------------------------------
//  Kurulum
// ------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Serial.printf("SmartDesk - kart: %s\n", KART_ADI);
  hafiza.begin("smartdesk", false);
  gunKilit = xSemaphoreCreateMutex();
  gunHafizadanOku();              // internetsizken kalan gun toplamlari
  lcdIngilizce = hafiza.getBool("lcdEn", LCD_ENGLISH);   // uygulamadan secilen son dil

  pinMode(SES_PIN, INPUT);
  pinMode(ISIK_PIN, INPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(DOKUNMA_PIN, INPUT_PULLDOWN);   // kablo cikarsa pin bosta kalip "basili" okumasin
  pinMode(ECHO_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);   // LCD; bos birakilirsa DevKitC'de DS1302 pinlerine gider
  if (!lcd.begin()) Serial.println("[LCD] Ekran bulunamadi (0x27 / 0x3F), kablosunu kontrol et");
  satirYaz(0, "   SmartDesk");
  satirYaz(1, METIN("  Akilli Masa", "  Smart Desk"));

  dht.begin();
  kilit = xSemaphoreCreateMutex();
  oturumKuyrugu = xQueueCreate(20, sizeof(OturumKaydi));   // yalniz SD yokken kullanilir
  olcumKuyrugu  = xQueueCreate(30, sizeof(OlcumKaydi));   // SD yokken: internet kopunca 30 dk bekletir
  sdKilit       = xSemaphoreCreateMutex();

  rtcVar = rtcBaslat();
  if (rtcVar) rtcdenSaatAl();
  else Serial.println("[Saat] DS1302 modulu bulunamadi, saat internetten alinacak");

  sdVar = sdBaslat();
  satirYaz(1, sdVar ? METIN("  SD kart hazir", "  SD card ready") : METIN("  Akilli Masa", "  Smart Desk"));
  if (!sdVar) Serial.println("[SD] Kart yok ya da okunamadi, kayit tutulmayacak");

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  wifiListesiOku();               // baglanti ag gorevinde (tarama birkac sn surer)

  beklemeyeDon();
  bipCal(BIP_CIFT, true);
  delay(1500);
  lcd.clear();
  lcdOnceki[0][0] = lcdOnceki[1][0] = 0;

  kurtarmaOku();                  // elektrik kesintisinden kalan oturum var mi?
  if (kurtarmaBekliyor) bipCal(BIP_HATIR, true);

  xTaskCreatePinnedToCore(agGorevi, "ag", 16384, nullptr, 1, nullptr, 0);
}

// ------------------------------------------------------------------
//  Ana dongu
// ------------------------------------------------------------------
unsigned long sonSaniye = 0, sonMesafe = 0, sonDht = 0, sonDhtOkundu = 0, sonEkran = 0, sonPaylasim = 0;
unsigned long sonGurultuPencere = 0, sonLog = 0;
int gurultuSayac = 0;
bool oncekiSes = false;
bool uzunUyariVerildi = false;

void loop() {
  unsigned long simdi = millis();
  if (sistemKapali) { kapaliDongu(simdi); return; }
  buzzerGuncelle();

  // ---- Dokunmatik buton ----
  //  < 3 sn birak  : kisa dokunma
  //  3-7 sn birak  : sifirla
  //  7 sn tut      : sistemi kapat
  bool dokunma = dokunmaOku(simdi);
  if (dokunma && !oncekiDokunma) {
    dokunmaBasi = simdi;
    uzunUyariVerildi = false;
    Serial.println("[Dokunma] basildi");
  }
  if (dokunma) {
    unsigned long sure = simdi - dokunmaBasi;
    if (sure >= KAPANMA_MS) {
      Serial.println("[Dokunma] 7 sn -> kapat");
      sistemiKapat(simdi);
      oncekiDokunma = true;
      return;
    }
    if (sure >= UZUN_BASMA_MS) {
      if (!uzunUyariVerildi) { uzunUyariVerildi = true; bipCal(BIP_KISA, true); }
      char m[17];
      snprintf(m, sizeof(m), METIN("Kapanis: %lu sn", "Off in: %lu s"), (KAPANMA_MS - sure) / 1000 + 1);
      snprintf(geciciUst, sizeof(geciciUst), METIN("Birak: Sifirla", "Release: Reset"));
      geciciUstBitis = simdi + 300;
      mesajGoster(m, 300);
    }
  }
  if (!dokunma && oncekiDokunma) {
    unsigned long sure = simdi - dokunmaBasi;
    Serial.printf("[Dokunma] birakildi (%lu ms)\n", sure);
    geciciUstBitis = geciciBitis = 0;
    if (kurtarmaBekliyor) {                      // "Devam?" sorusu: kisa = devam, uzun = vazgec
      if (sure >= UZUN_BASMA_MS) kurtarmaVazgec();
      else if (sure > 30)        kurtarmaDevam();
    }
    else if (sure >= UZUN_BASMA_MS) sifirla();
    else if (sure > 30)        kisaDokunma();
  }
  oncekiDokunma = dokunma;

  // ---- Ses (KY-038): 10 sn'lik pencerede olay say ----
  bool ses = digitalRead(SES_PIN) == HIGH;
  if (ses && !oncekiSes) { gurultuSayac++; dkGurultu++; if (d.mod == CALISMA) oturumGurultu++; }
  oncekiSes = ses;
  if (simdi - sonGurultuPencere >= 10000) {
    sonGurultuPencere = simdi;
    d.gurultu = gurultuSayac;
    gurultuSayac = 0;
  }

  // ---- PIR ----
  d.hareket = digitalRead(PIR_PIN) == HIGH;
  if (d.hareket) sonPir = simdi;

  // ---- Mesafe ve masada olma ----
  if (simdi - sonMesafe >= 150) {
    sonMesafe = simdi;
    mesafeTampon[mesafeIndex] = mesafeOlcTek();
    mesafeIndex = (mesafeIndex + 1) % 5;
    d.mesafe = medyanMesafe();

    bool ham;
    if (d.mesafe > 0) ham = d.mesafe < ayar.mesafeCm;
    else              ham = (simdi - sonPir < 10000);   // ultrasonik okuyamazsa PIR'e guven

    if (ham != d.masada) {
      if (!masadaDegisim) masadaDegisim = simdi;
      if (simdi - masadaDegisim >= (ham ? 1500UL : 3000UL)) {
        d.masada = ham;
        masadaDegisim = 0;
        if (ham) masadaOldugundan = simdi;
        else   { masadanKalkti = simdi; otoKilit = false; }
      }
    } else masadaDegisim = 0;
  }

  // ---- Isik ----
  d.isikHam = analogRead(ISIK_PIN);
  int yuzde = map(d.isikHam, 0, 4095, 0, 100);
  d.isikYuzde = ISIK_TERS ? 100 - yuzde : yuzde;

  // ---- DHT22 (en az 2 sn arayla okunmali) ----
  if (simdi - sonDht >= 2500) {
    sonDht = simdi;
    DhtReading o;
    DhtStatus durum = dht.read(o);
    if (durum == DhtStatus::Ok) { d.sicaklik = o.temperature; d.nem = o.humidity; sonDhtOkundu = simdi; }
    else if (!isnan(d.sicaklik) && simdi - sonDhtOkundu >= DHT_KAYIP_MS) {
      d.sicaklik = d.nem = NAN;        // eski deger yeniymis gibi gosterilmesin, kaydedilmesin
      Serial.printf("[DHT] Sensor okunamiyor (%s), kablosunu kontrol et\n", dhtStatusText(durum));
    }
  }

  // ---- Buluttan gelenler ----
  char komut[16] = "";
  bool gunGeldi = false;
  xSemaphoreTake(kilit, portMAX_DELAY);
  if (yeniAyarVar) {
    bool degisti = gelenAyar.calismaDk != ayar.calismaDk || gelenAyar.molaDk != ayar.molaDk;
    ayar = gelenAyar; yeniAyarVar = false;
    if (degisti && d.mod == BEKLEME) beklemeyeDon();   // yeni sure ekrana yansisin
    if (ayar.lcdDil >= 0 && (bool)ayar.lcdDil != lcdIngilizce) {
      lcdIngilizce = ayar.lcdDil;
      hafiza.putBool("lcdEn", lcdIngilizce);           // internetsiz yeniden acilista da ayni dil
      Serial.printf("[LCD] Dil: %s\n", lcdIngilizce ? "English" : "Turkce");
      lcdOnceki[0][0] = lcdOnceki[1][0] = 0;           // ekrani hemen yeni dille ciz
      mesajGoster(METIN("Dil: Turkce", "Language: EN"));
    }
  }
  if (gelenKomut[0]) { strcpy(komut, gelenKomut); gelenKomut[0] = 0; }
  if (uzakGunlukHazir) {
    uzakGunlukHazir = false;
    gunGeldi = !d.gunYuklendi && !strcmp(uzakTarih, d.tarih);   // arada gun degistiyse kullanma
  }
  xSemaphoreGive(kilit);
  if (gunGeldi) gunBulutGeldi(uzakCalismaSn, uzakMola, uzakOturum);
  if (komut[0]) komutUygula(komut);

  // ---- Saniye sayaci ----
  if (simdi - sonSaniye >= 1000) {
    sonSaniye += 1000;
    if (simdi - sonSaniye > 3000) sonSaniye = simdi;   // uzun gecikmeden sonra yakalama
    saniyeTik();
  }

  // ---- Ekran ----
  if (simdi - sonEkran >= 250) { sonEkran = simdi; ekranGuncelle(); }

  // ---- Ag gorevine anlik goruntu ----
  if (simdi - sonPaylasim >= 500) {
    sonPaylasim = simdi;
    xSemaphoreTake(kilit, portMAX_DELAY);
    paylasilan = d;
    xSemaphoreGive(kilit);
  }

  // ---- Seri monitor ----
  if (simdi - sonLog >= 2000) {
    sonLog = simdi;
    Serial.printf("[%s] kalan:%lus masada:%d mesafe:%.0fcm isik:%d%%(%d) T:%.1f H:%.0f gurultu:%d dokunma:%d wifi:%d bulut:%d sd:%d\n",
                  MOD_ADI[d.mod], (unsigned long)d.kalanSn, d.masada, d.mesafe, d.isikYuzde, d.isikHam,
                  d.sicaklik, d.nem, d.gurultu, digitalRead(DOKUNMA_PIN), wifiBagli, bulutTamam, sdVar);
  }

  delay(5);
}
