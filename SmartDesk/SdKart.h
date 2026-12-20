// SmartDesk - SD karta CSV kaydi (dakikalik olcum, biten oturum)
#pragma once
#include "Sensorler.h"

// ------------------------------------------------------------------
//  SD kart: CSV kayitlari (ana dongude calisir, ag gorevine dokunmaz)
// ------------------------------------------------------------------
volatile bool sdVar = false;
SemaphoreHandle_t sdKilit;     // SD'ye ana dongu yazar, ag gorevi okur: ayni anda erismesinler
const char *ORTAM_BASLIK  = "tarih;saat;mod;masada_sn;isik_yuzde;sicaklik_c;nem_yuzde;gurultu;mesafe_cm;bugun_calisma_dk";
const char *OTURUM_BASLIK = "tarih;baslangic;bitis;sure_dk;tamamlandi;ort_isik;ort_sicaklik;gurultu";

// Dakikalik ozet icin biriktirilenler (saniyeTik ve loop doldurur)
uint8_t  dkSaniye = 0;
uint8_t  dkMasadaSn = 0;
uint32_t dkIsikToplam = 0;
uint16_t dkGurultu = 0;

bool sdBaslatKilitsiz() {
  SD_MMC.end();
  if (!SD_MMC.setPins(SDCK, SDCM, SDDA)) return false;
  if (!SD_MMC.begin("/sdcard", true)) return false;      // true = 1-bit mod
  if (SD_MMC.cardType() == CARD_NONE) { SD_MMC.end(); return false; }
  if (!SD_MMC.exists("/log")) SD_MMC.mkdir("/log");
  Serial.printf("[SD] Kart hazir: %.1f GB, %.1f MB dolu\n",
                SD_MMC.totalBytes() / 1073741824.0, SD_MMC.usedBytes() / 1048576.0);
  return true;
}

bool sdBaslat() {
  xSemaphoreTake(sdKilit, portMAX_DELAY);
  bool ok = sdBaslatKilitsiz();
  xSemaphoreGive(sdKilit);
  return ok;
}

// Excel (Turkce) ondalik ayraci olarak virgul bekler: 24.5 -> "24,5". NAN -> bos hucre.
void ondalikYaz(char *hedef, size_t boy, float f, int ondalik) {
  if (isnan(f)) { hedef[0] = 0; return; }
  snprintf(hedef, boy, "%.*f", ondalik, f);
  char *p = strchr(hedef, '.');
  if (p) *p = ',';
}

bool sdSatirEkle(const char *yol, const char *baslik, const char *satir) {
  if (!sdVar) return false;
  xSemaphoreTake(sdKilit, portMAX_DELAY);
  bool yeni = !SD_MMC.exists(yol);
  File f = SD_MMC.open(yol, FILE_APPEND);
  bool ok = (bool)f;
  if (ok) {
    if (yeni) f.println(baslik);
    f.println(satir);
    f.close();
  } else {
    Serial.printf("[SD] %s yazilamadi (kart cikarilmis olabilir)\n", yol);
    sdVar = false;
    SD_MMC.end();
  }
  xSemaphoreGive(sdKilit);
  return ok;
}

// Dakikada bir: o dakikanin ozeti. SD'ye yazilir, saat biliniyorsa
// ag gorevi uzerinden Firebase'e de gider (uygulamadaki grafikler icin).
struct OlcumKaydi {
  char     tarih[11];   // YYYY-MM-DD, saat yoksa "-"
  char     saat[7];     // HH:MM, saat yoksa +SS:DD (acilistan beri)
  uint8_t  mod;
  uint8_t  masadaSn;    // o dakikada masada gecen saniye (0-60)
  uint8_t  isik;        // dakikalik ortalama %
  float    sicaklik;
  float    nem;
  uint16_t gurultu;     // o dakikadaki ses olayi sayisi
  float    mesafe;      // cm, okunamadiysa NAN
  uint32_t bugunCalismaDk;
};
QueueHandle_t olcumKuyrugu;
bool sdOlcumYaz(const OlcumKaydi &k, bool saatVar);   // asagida

void dakikaOzeti() {
  OlcumKaydi k;
  struct tm t;
  bool saatVar = getLocalTime(&t, 0);
  if (saatVar) {
    strftime(k.tarih, sizeof(k.tarih), "%Y-%m-%d", &t);
    strftime(k.saat, sizeof(k.saat), "%H:%M", &t);
  } else {
    unsigned long dk = millis() / 60000;
    strcpy(k.tarih, "-");
    snprintf(k.saat, sizeof(k.saat), "+%02lu:%02lu", (dk / 60) % 100, dk % 60);
  }
  k.mod = d.mod;
  k.masadaSn = dkMasadaSn;
  k.isik = dkSaniye ? dkIsikToplam / dkSaniye : d.isikYuzde;
  k.sicaklik = d.sicaklik;
  k.nem = d.nem;
  k.gurultu = dkGurultu;
  k.mesafe = d.mesafe < 0 ? NAN : d.mesafe;
  k.bugunCalismaDk = d.bugunCalismaSn / 60;

  // SD'ye yazilan olcumu ag gorevi SD'den okuyup buluta yukler (internet kopsa da kaybolmaz).
  // SD yoksa ya da yazilamazsa RAM kuyruguna koy (en fazla 30 dk bekler).
  if (!sdOlcumYaz(k, saatVar) && saatVar) xQueueSend(olcumKuyrugu, &k, 0);
}

bool sdOlcumYaz(const OlcumKaydi &k, bool saatVar) {
  if (!sdVar) sdVar = sdBaslat();      // kart sonradan takildiysa yakala
  if (!sdVar) return false;
  char yol[32];
  if (saatVar) snprintf(yol, sizeof(yol), "/log/%s.csv", k.tarih);
  else         strcpy(yol, "/log/saatsiz.csv");

  char sicak[8], nem[8], mesafe[8];
  ondalikYaz(sicak, sizeof(sicak), k.sicaklik, 1);
  ondalikYaz(nem, sizeof(nem), k.nem, 0);
  ondalikYaz(mesafe, sizeof(mesafe), k.mesafe, 0);
  char satir[128];
  snprintf(satir, sizeof(satir), "%s;%s;%s;%u;%u;%s;%s;%u;%s;%lu",
           k.tarih, k.saat, MOD_ADI[k.mod], k.masadaSn, k.isik, sicak, nem,
           k.gurultu, mesafe, (unsigned long)k.bugunCalismaDk);
  if (!sdSatirEkle(yol, ORTAM_BASLIK, satir)) return false;
  Serial.printf("[SD] %s <- %s\n", yol, satir);
  return true;
}

// Biten her oturum (Firebase'e gitmese bile SD'de kalir)
void oturumuSdyeYaz(uint32_t sureSn, bool tamamlandi, int ortIsik, float ortSicaklik,
                    int gurultu, time_t baslangic) {
  if (!sdVar) return;
  char tarih[11] = "-", bas[6] = "", bit[6] = "";
  time_t simdi; time(&simdi);
  if (simdi > 1700000000) {
    struct tm t;
    localtime_r(&simdi, &t);
    strftime(tarih, sizeof(tarih), "%Y-%m-%d", &t);
    strftime(bit, sizeof(bit), "%H:%M", &t);
    if (baslangic) { localtime_r(&baslangic, &t); strftime(bas, sizeof(bas), "%H:%M", &t); }
  }
  char sure[10], sicak[8];
  ondalikYaz(sure, sizeof(sure), sureSn / 60.0f, 1);
  ondalikYaz(sicak, sizeof(sicak), ortSicaklik, 1);
  char satir[96];
  snprintf(satir, sizeof(satir), "%s;%s;%s;%s;%s;%d;%s;%d",
           tarih, bas, bit, sure, tamamlandi ? "evet" : "hayir", ortIsik, sicak, gurultu);
  if (sdSatirEkle("/oturumlar.csv", OTURUM_BASLIK, satir))
    Serial.printf("[SD] /oturumlar.csv <- %s\n", satir);
}
