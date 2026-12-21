/*
  SmartDesk - SD Kart Testi (Deneyap Kart v2)
  ------------------------------------------
  Kartin uzerindeki microSD yuvasini test eder. Kablo baglamaya gerek yok:
  yuva kartin icinde SDMMC (1-bit) ile su pinlere bagli:
    CLK -> GPIO13 (SDCK), CMD -> GPIO12 (SDCM), DATA0 -> GPIO14 (SDDA)
  Bu pinler SmartDesk sensorlerinin hicbiriyle cakismaz.

  Kart FAT32 bicimli olmali (32 GB kartlar genelde fabrikadan FAT32 gelir).
  exFAT ise bilgisayarda FAT32 olarak bicimlendir.

  Serial Monitor: 115200 baud. Test bitince 'r' gonderirsen tekrarlar.
  Bu test yalnizca SD kart icindir; masanin asil kodu SmartDesk/SmartDesk.ino.
*/

#include "KartPinleri.h"   // Deneyap Kart v2 ya da baska ESP32-S3: pinler otomatik
#include "FS.h"
#include "SD_MMC.h"

const char *TEST_DOSYASI = "/smartdesk_test.txt";

void satir() { Serial.println(F("----------------------------------------")); }

const char *kartTuru(uint8_t t) {
  switch (t) {
    case CARD_MMC:  return "MMC";
    case CARD_SD:   return "SDSC (2 GB'a kadar)";
    case CARD_SDHC: return "SDHC/SDXC";
    default:        return "Bilinmiyor";
  }
}

void klasorListele(fs::FS &fs, const char *yol, uint8_t derinlik) {
  File kok = fs.open(yol);
  if (!kok || !kok.isDirectory()) { Serial.println(F("  Klasor acilamadi")); return; }
  File f = kok.openNextFile();
  int sayi = 0;
  while (f) {
    if (f.isDirectory()) {
      Serial.printf("  [KLASOR] %s\n", f.path());
      if (derinlik > 0) klasorListele(fs, f.path(), derinlik - 1);
    } else {
      Serial.printf("  %-30s %10u bayt\n", f.path(), (unsigned)f.size());
    }
    sayi++;
    f = kok.openNextFile();
  }
  if (sayi == 0 && derinlik == 1) Serial.println(F("  (bos)"));
}

bool yazmaOkumaTesti() {
  // 1) Yaz
  File f = SD_MMC.open(TEST_DOSYASI, FILE_WRITE);
  if (!f) { Serial.println(F("HATA: Dosya yazmak icin acilamadi")); return false; }
  f.printf("SmartDesk SD testi - millis=%lu\n", millis());
  f.close();

  // 2) Ekle
  f = SD_MMC.open(TEST_DOSYASI, FILE_APPEND);
  if (!f) { Serial.println(F("HATA: Dosyaya eklenemedi")); return false; }
  f.println("Ikinci satir: ekleme calisiyor");
  f.close();

  // 3) Oku
  f = SD_MMC.open(TEST_DOSYASI, FILE_READ);
  if (!f) { Serial.println(F("HATA: Dosya okumak icin acilamadi")); return false; }
  Serial.println(F("Dosya icerigi:"));
  while (f.available()) Serial.write(f.read());
  f.close();
  return true;
}

void hizTesti() {
  const size_t BLOK = 4096;
  const int ADET = 256;   // 256 x 4 KB = 1 MB
  static uint8_t tampon[BLOK];
  for (size_t i = 0; i < BLOK; i++) tampon[i] = i & 0xFF;

  File f = SD_MMC.open("/hiz_test.bin", FILE_WRITE);
  if (!f) { Serial.println(F("HATA: Hiz testi dosyasi acilamadi")); return; }
  unsigned long t0 = millis();
  for (int i = 0; i < ADET; i++) f.write(tampon, BLOK);
  f.close();
  unsigned long yazSure = millis() - t0;

  f = SD_MMC.open("/hiz_test.bin", FILE_READ);
  t0 = millis();
  size_t toplam = 0;
  while (f.available()) toplam += f.read(tampon, BLOK);
  f.close();
  unsigned long okuSure = millis() - t0;

  float mb = (BLOK * ADET) / 1048576.0;
  Serial.printf("Yazma: 1 MB / %lu ms = %.2f MB/sn\n", yazSure, mb * 1000.0 / max(yazSure, 1UL));
  Serial.printf("Okuma: %u bayt / %lu ms = %.2f MB/sn\n", (unsigned)toplam, okuSure, mb * 1000.0 / max(okuSure, 1UL));
  SD_MMC.remove("/hiz_test.bin");
}

void testEt() {
  satir();
  Serial.println(F("SD kart testi basliyor..."));

  SD_MMC.end();
  if (!SD_MMC.setPins(SDCK, SDCM, SDDA)) {
    Serial.println(F("HATA: SD pinleri ayarlanamadi"));
    return;
  }
  // true = 1-bit mod (Deneyap Kart v2 yuvasi tek veri hatli)
  // Once yuksek hiz, olmazsa yavas hizlarla dener.
  const int hizlar[] = {SDMMC_FREQ_DEFAULT, 10000, 4000, SDMMC_FREQ_PROBING};  // kHz
  bool baglandi = false;
  for (int h : hizlar) {
    Serial.printf("Deneniyor: %d kHz ... ", h);
    if (SD_MMC.begin("/sdcard", true, false, h)) {
      Serial.println(F("BAGLANDI"));
      baglandi = true;
      break;
    }
    Serial.println(F("olmadi"));
    SD_MMC.end();
    delay(200);
  }
  if (!baglandi) {
    Serial.println(F("HATA: SD kart baglanamadi!"));
    Serial.println(F("  - Araclar > Core Debug Level > Verbose yapip tekrar yukle,"));
    Serial.println(F("    'sdmmc' / 'ESP_ERR' ile baslayan satirlar sebebi soyler."));
    Serial.println(F("  - Kart yuvaya tam oturdu mu? (klik sesi)"));
    Serial.println(F("  - Kart FAT32 mi? exFAT/NTFS okunmaz."));
    Serial.println(F("  - Baska bir kartla dene."));
    return;
  }

  uint8_t tur = SD_MMC.cardType();
  if (tur == CARD_NONE) { Serial.println(F("HATA: Kart takili degil")); return; }

  Serial.printf("Kart turu   : %s\n", kartTuru(tur));
  Serial.printf("Kart boyutu : %.2f GB\n", SD_MMC.cardSize() / 1073741824.0);
  Serial.printf("Bolum       : %.2f GB toplam, %.2f MB dolu\n",
                SD_MMC.totalBytes() / 1073741824.0, SD_MMC.usedBytes() / 1048576.0);
  satir();

  Serial.println(F("Kok klasor:"));
  klasorListele(SD_MMC, "/", 1);
  satir();

  bool ok = yazmaOkumaTesti();
  satir();
  if (ok) hizTesti();
  satir();
  Serial.println(ok ? F("SONUC: SD kart CALISIYOR") : F("SONUC: SD kart testi BASARISIZ"));
  Serial.println(F("Tekrar test icin 'r' gonder."));
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // USB seri baglanti otursun
  testEt();
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'r' || c == 'R') testEt();
  }
}
