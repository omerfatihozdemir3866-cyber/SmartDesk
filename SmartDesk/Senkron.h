// SmartDesk - SD kayitlarini buluta yukleme
#pragma once
#include "Bulut.h"

// ------------------------------------------------------------------
//  SD -> Firebase senkronizasyonu (ag gorevinde)
//  /log/senk.txt = "YYYY-MM-DD;bayt" : o gunun dosyasinda nereye kadar yuklendi.
//  Baglanti varken 20 sn'de bir yeni satirlari 30'arli paketler halinde yukler;
//  internet uzun sure kopmussa gelince aradaki gunleri de sirayla tamamlar.
//  Ayni dakika iki kez yuklense de sorun olmaz (ayni anahtarin ustune yazilir).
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

// Yalnizca rakamlardan (ve belirtilen ayractan) mi olusuyor? Bozuk bir satir butun paketi engellemesin.
bool desenUygun(const String &s, const char *desen) {   // desende '0' = rakam, digerleri aynen
  if (s.length() != strlen(desen)) return false;
  for (size_t i = 0; i < s.length(); i++)
    if (desen[i] == '0' ? !isDigit(s[i]) : s[i] != desen[i]) return false;
  return true;
}
bool sayiUygun(const String &s) {
  if (s == "null") return true;
  bool rakam = false;
  for (size_t i = 0; i < s.length(); i++) {
    if (isDigit(s[i])) rakam = true;
    else if (s[i] != '.' && !(s[i] == '-' && i == 0)) return false;
  }
  return rakam;
}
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

  String govde = "{";
  int adet = 0;
  bool dosyaBitti = true;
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
    yeniKonum = senkKonum;
    Serial.printf("[Senk] %s tarihinden itibaren kontrol ediliyor\n", senkTarih);
  }
  char yol[32];
  snprintf(yol, sizeof(yol), "/log/%s.csv", senkTarih);
  File f = SD_MMC.open(yol, FILE_READ);
  if (f) {
    if (yeniKonum > f.size()) yeniKonum = 0;   // dosya degismis
    f.seek(yeniKonum);
    while (adet < SENK_PAKET && f.available()) {
      String s = f.readStringUntil('\n');
      yeniKonum = f.position();
      s.trim();
      String j = olcumSatiriJson(s);
      if (j.length()) { if (adet) govde += ","; govde += j; adet++; }
    }
    dosyaBitti = !f.available();
    f.close();
  }
  xSemaphoreGive(sdKilit);

  if (adet > 0) {
    govde += "}";
    int kod = fbIstek("PATCH", "/smartdesk/olcumler", govde, nullptr);
    if (kod == 400) Serial.printf("[Senk] %s: bozuk satirlar atlandi\n", senkTarih);
    else if (kod != 200) { Serial.printf("[Senk] yuklenemedi: %d\n", kod); return false; }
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
  return gunGecti || adet == SENK_PAKET;
}
