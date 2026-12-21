// SmartDesk - wifi.txt okuma ve ag secimi
#pragma once
#include "Saat.h"

// ------------------------------------------------------------------
//  Wi-Fi listesi: SD kartin kokundeki /wifi.txt
//    ag=Birinci_Ag        <- en oncelikli
//    sifre=...
//    ag=Ikinci_Ag
//    sifre=...
//  Kart acilista cevrede hangisi varsa listedeki SIRAYA gore ilkine baglanir.
//  gizli.h'deki ag her zaman listenin sonunda yedek olarak durur.
// ------------------------------------------------------------------
struct WifiAg { char ad[33]; char sifre[65]; };
#define WIFI_EN_FAZLA 6
WifiAg aglar[WIFI_EN_FAZLA];
int agSayisi = 0;

void agEkle(const char *ad, const char *sifre) {
  if (!ad[0] || agSayisi >= WIFI_EN_FAZLA) return;
  for (int i = 0; i < agSayisi; i++) if (!strcmp(aglar[i].ad, ad)) return;   // ayni ag iki kez olmasin
  strncpy(aglar[agSayisi].ad, ad, 32);       aglar[agSayisi].ad[32] = 0;
  strncpy(aglar[agSayisi].sifre, sifre, 64); aglar[agSayisi].sifre[64] = 0;
  agSayisi++;
}

void wifiListesiOku() {
  agSayisi = 0;
  if (sdVar) {
    File f = SD_MMC.open("/wifi.txt", FILE_READ);
    if (f) {
      String ad = "";
      while (f.available()) {
        String s = f.readStringUntil('\n');
        s.replace("\xEF\xBB\xBF", "");   // Not Defteri'nin UTF-8 imzasi
        s.trim();                         // \r ve bosluklar
        if (s.startsWith("ag="))         { if (ad.length()) agEkle(ad.c_str(), ""); ad = s.substring(3); ad.trim(); }
        else if (s.startsWith("sifre=") && ad.length()) {
          String p = s.substring(6); p.trim();
          agEkle(ad.c_str(), p.c_str());
          ad = "";
        }
      }
      if (ad.length()) agEkle(ad.c_str(), "");   // sifresiz ag
      f.close();
      Serial.printf("[WiFi] SD'deki wifi.txt'ten %d ag okundu\n", agSayisi);
    } else {
      Serial.println("[WiFi] SD'de wifi.txt yok, gizli.h kullaniliyor");
    }
  }
  agEkle(WIFI_ADI, WIFI_SIFRE);   // yedek
}

// Cevreyi tara, listedeki siraya gore gorunen ilk aga baglan (ag gorevinden cagrilir).
// Bir ag 20 sn icinde baglanmazsa (yanlis sifre, zayif sinyal) "basarisiz" sayilir ve
// sonraki taramada gorunen bir sonraki aga gecilir; boylece oncelikli ag gorunse de
// sifresi yanlissa masa ona takilip kalmaz. Bir aga baglaninca isaretler silinir.
int  sonAgIndeks = -1;                 // en son denenen ag
bool agBasarisiz[WIFI_EN_FAZLA] = {};

void wifiBaglandi() {
  for (int i = 0; i < WIFI_EN_FAZLA; i++) agBasarisiz[i] = false;
}

void wifiSecVeBaglan() {
  if (agSayisi == 0) {
    static bool soylendi = false;
    if (!soylendi) {
      Serial.println("[WiFi] Tanimli ag yok (wifi.txt / gizli.h): masa internetsiz calisiyor");
      soylendi = true;
    }
    return;
  }
  // Bir onceki deneme baglanamadiysa o agi bu tur atla
  if (sonAgIndeks >= 0 && WiFi.status() != WL_CONNECTED) {
    agBasarisiz[sonAgIndeks] = true;
    Serial.printf("[WiFi] %s agina baglanilamadi, siradaki ag denenecek\n", aglar[sonAgIndeks].ad);
  }

  // Otomatik yeniden baglanma acikken ESP32 eski aga durmadan baglanmaya calisir ve
  // tarama basarisiz olur (-1/-2). Taramadan once kapat, baglantiyi tamamen birak.
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, true);           // radyo acik kalsin, eski ag bilgisini unut
  vTaskDelay(pdMS_TO_TICKS(300));
  int n = WiFi.scanNetworks();
  for (int deneme = 0; n < 0 && deneme < 2; deneme++) {   // yine olmadiysa biraz bekleyip tekrar
    vTaskDelay(pdMS_TO_TICKS(700));
    n = WiFi.scanNetworks();
  }

  bool gorunuyor[WIFI_EN_FAZLA] = {};
  int gorunenSayisi = 0;
  for (int i = 0; i < agSayisi; i++)
    for (int j = 0; j < n; j++)
      if (WiFi.SSID(j) == aglar[i].ad) { gorunuyor[i] = true; gorunenSayisi++; break; }
  WiFi.scanDelete();

  // 1) Gorunen ve bu tur basarisiz olmamis ilk ag (oncelik sirasiyla)
  int secilen = -1;
  for (int i = 0; i < agSayisi && secilen < 0; i++)
    if (gorunuyor[i] && !agBasarisiz[i]) secilen = i;

  // 2) Gorunenlerin hepsi denendiyse isaretleri sil, sonuncudan sonraki gorunen agdan yeniden basla
  if (secilen < 0 && gorunenSayisi > 0) {
    wifiBaglandi();
    for (int k = 1; k <= agSayisi && secilen < 0; k++) {
      int i = (sonAgIndeks + k) % agSayisi;
      if (gorunuyor[i]) secilen = i;
    }
    Serial.println("[WiFi] Gorunen aglarin hepsi denendi, bastan deneniyor");
  }

  // 3) Hicbiri gorunmuyor ya da tarama olmadi: hep ayni agda takilmamak icin SIRAYLA dene
  if (secilen < 0) {
    secilen = (sonAgIndeks + 1) % agSayisi;
    if (n < 0) Serial.println("[WiFi] Tarama basarisiz, aglar sirayla deneniyor");
    else       Serial.printf("[WiFi] Listedeki aglarin hicbiri gorunmuyor (%d ag tarandi)\n", n);
  }
  sonAgIndeks = secilen;
  Serial.printf("[WiFi] Baglaniliyor: %s (%d. sirada)\n", aglar[secilen].ad, secilen + 1);
  WiFi.begin(aglar[secilen].ad, aglar[secilen].sifre);
  WiFi.setAutoReconnect(true);
}
