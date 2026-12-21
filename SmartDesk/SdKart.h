// SmartDesk - SD karta CSV kaydi (dakikalik olcum, biten oturum)
#pragma once
#include "Sensorler.h"

// ------------------------------------------------------------------
//  SD kart: CSV kayitlari (ana dongude calisir, ag gorevine dokunmaz)
// ------------------------------------------------------------------
volatile bool sdVar = false;
SemaphoreHandle_t sdKilit;     // SD'ye ana dongu yazar, ag gorevi okur: ayni anda erismesinler
// CSV'ler iki dilli (Turkce/English): dosyayi kim acarsa anlasin. LCD diline bagli degildir.
const char *ORTAM_BASLIK  = "tarih/date;saat/time;mod/mode;masada_sn/at_desk_s;isik_yuzde/light_pct;"
                            "sicaklik_c/temp_c;nem_yuzde/humidity_pct;gurultu/noise;mesafe_cm/distance_cm;"
                            "bugun_calisma_dk/today_work_min";
const char *OTURUM_BASLIK = "tarih/date;baslangic/start;bitis/end;sure_dk/duration_min;tamamlandi/completed;"
                            "ort_isik/avg_light;ort_sicaklik/avg_temp;gurultu/noise";
// Mod sutunu: "CALISMA/WORKING". Ilk kisim buluttaki adla ayni (Senkron.h onu okur).
const char *MOD_CSV[] = { "BEKLEME/WAITING", "CALISMA/WORKING", "DURAKLADI/PAUSED", "MOLA/BREAK" };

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
  bool yeni = baslik && baslik[0] && !SD_MMC.exists(yol);
  File f = SD_MMC.open(yol, FILE_APPEND);
  bool ok = (bool)f;
  if (ok) {
    // Yazilan bayt ve dosyanin gercekten buyudugu kontrol edilir: kart doluysa
    // println() hata vermeden az yazabilir, kayit yapilmis gibi gorunmesin.
    size_t once = f.size();
    size_t beklenen = strlen(satir) + 2 + (yeni ? strlen(baslik) + 2 : 0);
    size_t yazilan = 0;
    if (yeni) yazilan += f.println(baslik);
    yazilan += f.println(satir);
    f.flush();
    bool tamam = (yazilan == beklenen) && (f.size() == once + beklenen);
    f.close();
    if (!tamam) {
      Serial.printf("[SD] %s: satir tam yazilamadi (kart dolu olabilir)\n", yol);
      ok = false;
    }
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
           k.tarih, k.saat, MOD_CSV[k.mod], k.masadaSn, k.isik, sicak, nem,
           k.gurultu, mesafe, (unsigned long)k.bugunCalismaDk);
  if (!sdSatirEkle(yol, ORTAM_BASLIK, satir)) return false;
  Serial.printf("[SD] %s <- %s\n", yol, satir);
  return true;
}

// Biten her oturum, Excel icin (Firebase'e gitmese bile SD'de kalir)
void oturumuSdyeYaz(const OturumKaydi &k) {
  if (!sdVar) return;
  char tarih[11] = "-", bas[6] = "", bit[6] = "";
  if (k.bitis) {
    struct tm t;
    localtime_r(&k.bitis, &t);
    strftime(tarih, sizeof(tarih), "%Y-%m-%d", &t);
    strftime(bit, sizeof(bit), "%H:%M", &t);
    if (k.baslangic) { localtime_r(&k.baslangic, &t); strftime(bas, sizeof(bas), "%H:%M", &t); }
  }
  char sure[10], sicak[8];
  ondalikYaz(sure, sizeof(sure), k.sureSn / 60.0f, 1);
  ondalikYaz(sicak, sizeof(sicak), k.ortSicaklik, 1);
  char satir[96];
  snprintf(satir, sizeof(satir), "%s;%s;%s;%s;%s;%d;%s;%d",
           tarih, bas, bit, sure, k.tamamlandi ? "evet/yes" : "hayir/no", k.ortIsik, sicak, k.gurultuOlay);
  if (sdSatirEkle("/oturumlar.csv", OTURUM_BASLIK, satir))
    Serial.printf("[SD] /oturumlar.csv <- %s\n", satir);
}

// Buluta gidecek oturumlar: once SD'deki kuyruk dosyasi (kart yeniden baslasa da kaybolmaz,
// sinir yok), SD yoksa ya da yazilamazsa RAM kuyrugu. Ag gorevi ikisini de bosaltir.
#define OTURUM_KUYRUK_DOSYASI "/log/oturum_kuyruk.csv"
#define OTURUM_SENK_DOSYASI   "/log/oturum_senk.txt"
volatile bool sdOturumBekliyor = true;   // acilista bir kez bakilir; sonra yalniz yeni oturum gelince
void oturumuBulutKuyruguna(const OturumKaydi &k) {
  char satir[128];
  oturumSatiriYaz(satir, sizeof(satir), k);
  if (sdVar && sdSatirEkle(OTURUM_KUYRUK_DOSYASI, "", satir)) { sdOturumBekliyor = true; return; }
  if (xQueueSend(oturumKuyrugu, &k, 0) == pdTRUE) return;
  // RAM kuyrugu dolu (SD yok, internet uzun suredir yok): en eskisini birak, yenisini sakla
  OturumKaydi eski;
  xQueueReceive(oturumKuyrugu, &eski, 0);
  xQueueSend(oturumKuyrugu, &k, 0);
  Serial.println("[Oturum] Kuyruk dolu: en eski oturum buluta gidemeyecek");
}
