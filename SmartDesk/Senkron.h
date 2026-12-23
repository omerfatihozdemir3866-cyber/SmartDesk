// SmartDesk - SD kayitlarini buluta yukleme
#pragma once
#include "Bulut.h"
#include "SenkYardimci.h"

// ------------------------------------------------------------------
//  SD -> Firebase senkronizasyonu (ag gorevinde)
//  /log/senk.txt = "YYYY-MM-DD;bayt" : o gunun dosyasinda nereye kadar yuklendi.
//  Baglanti varken 20 sn'de bir yeni satirlari 30'arli paketler halinde yukler;
//  internet uzun sure kopmussa gelince aradaki gunleri de sirayla tamamlar.
//  Ayni dakika iki kez yuklense de sorun olmaz (ayni anahtarin ustune yazilir).
//  Bozuk satirlar JSON'a hic konmaz; Firebase yine de bir paketi reddederse kayitlar
//  tek tek denenir ve isaret yalniz islenen kayitlar kadar ilerler (SenkYardimci.h).
// ------------------------------------------------------------------
#define SENK_PAKET 30
char     senkTarih[11] = "";
uint32_t senkKonum = 0;
bool     senkYuklendi = false;

void gunIleri(char *tarih) {
  struct tm t = {};
  t.tm_year = atoi(tarih) - 1900;
  t.tm_mon  = atoi(tarih + 5) - 1;
  t.tm_mday = atoi(tarih + 8) + 1;
  t.tm_hour = 12;
  mktime(&t);
  strftime(tarih, 11, "%Y-%m-%d", &t);
}

// Bozuk bir satir butun paketi engellemesin: alanlar Firebase'in kabul edecegi bicimde mi?
bool desenUygun(const String &s, const char *desen) { return desenMetniUygun(s.c_str(), desen); }
bool sayiUygun(const String &s) { return sayiMetniUygun(s.c_str()); }
bool modUygun(const String &s) {
  for (const char *m : MOD_ADI) if (s == m) return true;
  return false;
}

// CSV satiri -> "2026-12-13/14:32":{...}  (baslik ya da bozuk satirsa bos)
String olcumSatiriJson(const String &s) {
  String p[10];
  int n = 0, bas = 0;
  for (int i = 0; i <= (int)s.length() && n < 10; i++) {
    if (i == (int)s.length() || s[i] == ';') { p[n++] = s.substring(bas, i); bas = i + 1; }
  }
  int bolu = p[2].indexOf('/');                       // "CALISMA/WORKING" -> "CALISMA" (eski dosyalarda yalniz "CALISMA")
  if (bolu > 0) p[2] = p[2].substring(0, bolu);
  if (n < 9 || !desenUygun(p[0], "0000-00-00") || !desenUygun(p[1], "00:00") || !modUygun(p[2])) return "";
  for (int i = 3; i <= 8; i++) {
    p[i].trim();
    p[i].replace(',', '.');
    if (!p[i].length()) p[i] = "null";
    if (!sayiUygun(p[i])) return "";
  }
  return String("\"") + p[0] + "/" + p[1] + "\":{\"mod\":\"" + p[2] + "\",\"masadaSn\":" + p[3] +
         ",\"isik\":" + p[4] + ",\"sicaklik\":" + p[5] + ",\"nem\":" + p[6] +
         ",\"gurultu\":" + p[7] + ",\"mesafe\":" + p[8] + "}";
}

void senkIsaretiYaz() {
  File f = SD_MMC.open("/log/senk.txt", FILE_WRITE);
  if (f) { f.printf("%s;%lu\n", senkTarih, (unsigned long)senkKonum); f.close(); }
}

// Bir paket yukler. Hemen devam edilecek is varsa true doner.
bool sdSenkronAdim() {
  struct tm t;
  if (!sdVar || !getLocalTime(&t, 0)) return false;
  char bugun[11];
  strftime(bugun, sizeof(bugun), "%Y-%m-%d", &t);

  String   kayit[SENK_PAKET];      // her gecerli satirin JSON'u
  uint32_t kayitSonu[SENK_PAKET];  // o satirdan sonraki dosya konumu
  int adet = 0;
  bool dosyaBitti = true;
  uint32_t baslangic = senkKonum;
  uint32_t yeniKonum = senkKonum;

  xSemaphoreTake(sdKilit, portMAX_DELAY);
  if (!sdVar) { xSemaphoreGive(sdKilit); return false; }
  if (!senkYuklendi) {
    File m = SD_MMC.open("/log/senk.txt", FILE_READ);
    if (m) {
      String s = m.readStringUntil('\n');
      m.close();
      int ayr = s.indexOf(';');
      if (ayr == 10) { strncpy(senkTarih, s.c_str(), 10); senkTarih[10] = 0; senkKonum = s.substring(11).toInt(); }
    }
    if (!senkTarih[0] || strcmp(senkTarih, bugun) > 0) { strcpy(senkTarih, bugun); senkKonum = 0; }
    senkYuklendi = true;
    yeniKonum = baslangic = senkKonum;
    Serial.printf("[Senk] %s tarihinden itibaren kontrol ediliyor\n", senkTarih);
  }
  char yol[32];
  snprintf(yol, sizeof(yol), "/log/%s.csv", senkTarih);
  File f = SD_MMC.open(yol, FILE_READ);
  if (!f) {
    // Dosya gercekten yok mu (o gun olcum yok: sonraki gune gecilebilir), yoksa SD gecici
    // olarak okunamadi mi? Ikincisinde o gun atlanmaz, sonra yeniden denenir.
    // /log kartin acilisinda olusturulur; o da gorunmuyorsa okuma hatasi vardir.
    bool gercektenYok = SD_MMC.exists("/log") && !SD_MMC.exists(yol);
    if (!gercektenYok) {
      xSemaphoreGive(sdKilit);
      Serial.printf("[Senk] %s okunamadi, sonra tekrar denenecek\n", yol);
      return false;
    }
  }
  if (f) {
    if (yeniKonum > f.size()) yeniKonum = baslangic = 0;   // dosya degismis
    f.seek(yeniKonum);
    while (adet < SENK_PAKET && f.available()) {
      String s = f.readStringUntil('\n');
      yeniKonum = f.position();
      s.trim();
      String j = olcumSatiriJson(s);
      if (j.length()) { kayit[adet] = j; kayitSonu[adet] = yeniKonum; adet++; }
      else if (s.length() && !s.startsWith("tarih")) Serial.printf("[Senk] bozuk satir atlandi: %s\n", s.c_str());
    }
    dosyaBitti = !f.available();
    f.close();
  }
  xSemaphoreGive(sdKilit);

  if (adet > 0) {
    int reddedilen = 0;
    int islenen = paketiYukle(adet,
      [&]() {
        String govde = "{";
        for (int i = 0; i < adet; i++) { if (i) govde += ","; govde += kayit[i]; }
        govde += "}";
        return fbIstek("PATCH", "/smartdesk/olcumler", govde, nullptr);
      },
      [&](int i) {
        int kod = fbIstek("PATCH", "/smartdesk/olcumler", "{" + kayit[i] + "}", nullptr);
        if (kod == 400) Serial.printf("[Senk] Firebase kaydi reddetti, atlandi: %s\n", kayit[i].c_str());
        return kod;
      },
      reddedilen);
    if (islenen < adet) {
      // Ag koptu: yalniz islenen kayitlara kadar ilerle, kalanlar sonra yeniden denenir
      uint32_t konum = islenen ? kayitSonu[islenen - 1] : baslangic;
      if (islenen) Serial.printf("[Senk] %s: %d olcum yuklendi, kalani sonra\n", senkTarih, islenen - reddedilen);
      else         Serial.println("[Senk] yuklenemedi, sonra tekrar denenecek");
      if (konum != senkKonum) {
        senkKonum = konum;
        xSemaphoreTake(sdKilit, portMAX_DELAY);
        if (sdVar) senkIsaretiYaz();
        xSemaphoreGive(sdKilit);
      }
      return false;
    }
    if (reddedilen) Serial.printf("[Senk] %s: %d kayit reddedildi\n", senkTarih, reddedilen);
    adet -= reddedilen;
  }

  bool gunGecti = dosyaBitti && strcmp(senkTarih, bugun) < 0;
  bool degisti = (yeniKonum != senkKonum) || gunGecti;
  if (adet) Serial.printf("[Senk] %s: %d olcum buluta yuklendi\n", senkTarih, adet);
  senkKonum = yeniKonum;
  if (gunGecti) { gunIleri(senkTarih); senkKonum = 0; }
  if (degisti) {
    xSemaphoreTake(sdKilit, portMAX_DELAY);
    if (sdVar) senkIsaretiYaz();
    xSemaphoreGive(sdKilit);
  }
  return gunGecti || !dosyaBitti;   // dosyada okunmamis satir kaldiysa hemen devam
}

// ------------------------------------------------------------------
//  SD'deki oturum kuyrugu -> Firebase (her cagrida en fazla bir oturum)
//  /log/oturum_senk.txt = kuyruk dosyasinda nereye kadar gonderildi (bayt).
//  Hepsi gonderilince iki dosya da silinir.
//  Doner: 1 = bir oturum islendi, 0 = bekleyen yok, -1 = hata (sonra yeniden denenir).
// ------------------------------------------------------------------
uint32_t oturumSenkKonum = 0;
bool     oturumSenkYuklendi = false;

int sdOturumAdim() {
  if (!sdVar || !sdOturumBekliyor) return 0;
  String satir;
  uint32_t sonraki = 0;
  bool bulundu = false;

  xSemaphoreTake(sdKilit, portMAX_DELAY);
  if (!sdVar) { xSemaphoreGive(sdKilit); return 0; }
  if (!oturumSenkYuklendi) {
    File m = SD_MMC.open(OTURUM_SENK_DOSYASI, FILE_READ);
    if (m) { oturumSenkKonum = m.readStringUntil('\n').toInt(); m.close(); }
    oturumSenkYuklendi = true;
  }
  File f = SD_MMC.open(OTURUM_KUYRUK_DOSYASI, FILE_READ);
  if (!f) {
    // Dosya yoksa gonderilecek oturum yok. Varsa ama acilamadiysa sonra yine bakilir.
    bool yok = SD_MMC.exists("/log") && !SD_MMC.exists(OTURUM_KUYRUK_DOSYASI);
    if (yok) { sdOturumBekliyor = false; oturumSenkKonum = 0; }
    xSemaphoreGive(sdKilit);
    return yok ? 0 : -1;
  }
  if (oturumSenkKonum > f.size()) oturumSenkKonum = 0;   // dosya degismis
  f.seek(oturumSenkKonum);
  while (f.available()) {
    satir = f.readStringUntil('\n');
    sonraki = f.position();
    satir.trim();
    if (satir.length()) { bulundu = true; break; }
    oturumSenkKonum = sonraki;          // bos satir
  }
  bool hepsiBitti = !bulundu && !f.available();
  f.close();
  if (hepsiBitti) {
    // Kilit hala bizde: ana dongu bu arada yeni oturum ekleyemez, silmek guvenli
    SD_MMC.remove(OTURUM_KUYRUK_DOSYASI);
    SD_MMC.remove(OTURUM_SENK_DOSYASI);
    oturumSenkKonum = 0;
    sdOturumBekliyor = false;
  }
  xSemaphoreGive(sdKilit);
  if (!bulundu) return 0;

  OturumKaydi k;
  bool ilerle = true;
  if (!oturumSatiriniCoz(satir.c_str(), k)) {
    Serial.printf("[Senk] bozuk oturum satiri atlandi: %s\n", satir.c_str());
  } else {
    int kod = oturumGonderKod(k);
    if (kod == 400) Serial.printf("[Senk] Firebase oturumu reddetti, atlandi: %s\n", satir.c_str());
    else if (kod != 200) ilerle = false;
    else Serial.println("[Senk] SD'deki bir oturum buluta yuklendi");
  }
  if (!ilerle) return -1;
  oturumSenkKonum = sonraki;
  xSemaphoreTake(sdKilit, portMAX_DELAY);
  if (sdVar) {
    File m = SD_MMC.open(OTURUM_SENK_DOSYASI, FILE_WRITE);
    if (m) { m.printf("%lu\n", (unsigned long)oturumSenkKonum); m.close(); }
  }
  xSemaphoreGive(sdKilit);
  return 1;
}

// Bekleyen oturumlari gonderir (once RAM, sonra SD). En fazla 'enFazla' oturum.
// Bir hata olunca 10 sn beklenir ki her turda ag/SD'ye yuklenilmesin (kapanista bekleme yok).
unsigned long oturumBeklemeBasi = 0;
void oturumlariGonder(int enFazla, bool beklemeyi_atla = false) {
  if (!beklemeyi_atla && oturumBeklemeBasi && millis() - oturumBeklemeBasi < 10000) return;
  oturumBeklemeBasi = 0;
  OturumKaydi k;
  for (int i = 0; i < enFazla; i++) {
    if (xQueuePeek(oturumKuyrugu, &k, 0) == pdTRUE) {
      int kod = oturumGonderKod(k);
      if (kod == 200 || kod == 400) xQueueReceive(oturumKuyrugu, &k, 0);   // 400: bozuk, tekrar denenmez
      else { oturumBeklemeBasi = millis(); return; }
    } else {
      int r = sdOturumAdim();
      if (r < 0) oturumBeklemeBasi = millis();
      if (r <= 0) return;
    }
  }
}

// ------------------------------------------------------------------
//  Internetsizken biten gunlerin toplami -> gunluk/<tarih> (her cagrida en fazla bir gun)
//  Birlesmis deger once hafizaya, sonra buluta yazilir: arada kesinti olursa tekrar eklenmez.
// ------------------------------------------------------------------
unsigned long gunBeklemeBasi = 0;
void gecmisGunuGonder() {
  if (!gunBekliyor || (gunBeklemeBasi && millis() - gunBeklemeBasi < 10000)) return;
  gunBeklemeBasi = 0;
  GunKaydi k = {};
  xSemaphoreTake(gunKilit, portMAX_DELAY);
  if (gunKuyrugu.adet) k = gunKuyrugu.gun[0];
  else gunBekliyor = false;
  xSemaphoreGive(gunKilit);
  if (!k.tarih[0]) return;

  String yol = String("/smartdesk/gunluk/") + k.tarih, j;
  if (fbIstek("GET", yol, "", &j) != 200) { gunBeklemeBasi = millis(); return; }
  float c = 0, m = 0, o = 0;
  jsonSayi(j, "calismaSn", c); jsonSayi(j, "molaSayisi", m); jsonSayi(j, "oturumSayisi", o);

  xSemaphoreTake(gunKilit, portMAX_DELAY);
  int i = gunBul(gunKuyrugu, k.tarih);          // saat duzeldiyse ana dongu gunu geri almis olabilir
  if (i >= 0) {
    gunBulutlaBirlestir(gunKuyrugu.gun[i], (uint32_t)c, (uint16_t)m, (uint16_t)o);
    k = gunKuyrugu.gun[i];
    gunKuyrugunuYaz();
  }
  xSemaphoreGive(gunKilit);
  if (i < 0) return;

  if (k.calismaSn != (uint32_t)c || k.mola != (uint16_t)m || k.oturum != (uint16_t)o) {
    String g = "{\"calismaSn\":" + String(k.calismaSn) + ",\"molaSayisi\":" + String(k.mola) +
               ",\"oturumSayisi\":" + String(k.oturum) + "}";
    int kod = fbIstek("PUT", yol, g, nullptr);
    if (kod != 200 && kod != 400) { gunBeklemeBasi = millis(); return; }   // 400: bozuk, tekrar denenmez
    if (kod == 200) Serial.printf("[Senk] %s gununun toplami buluta yazildi: %lu dk\n", k.tarih, (unsigned long)(k.calismaSn / 60));
  }
  xSemaphoreTake(gunKilit, portMAX_DELAY);
  i = gunBul(gunKuyrugu, k.tarih);
  if (i >= 0 && !memcmp(&gunKuyrugu.gun[i], &k, sizeof(k))) {   // gonderirken eklenen olduysa kalsin
    gunCikar(gunKuyrugu, k.tarih);
    gunKuyrugunuYaz();
  }
  xSemaphoreGive(gunKilit);
}
