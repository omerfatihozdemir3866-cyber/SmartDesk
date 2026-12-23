// SmartDesk - Dokunmatik okuma, kapatma ve yeniden acma
#pragma once
#include "AgGorevi.h"

bool oncekiDokunma = false;
unsigned long dokunmaBasi = 0;
unsigned long sonDokunmaYuksek = 0;
#define DOKUNMA_KESINTI_MS 200   // bu kadardan kisa kopmalar "birakildi" sayilmaz

// TTP223B bazen bir anligina dokunmayi kaybediyor; kisa kopmalari yut
bool dokunmaOku(unsigned long simdi) {
  if (digitalRead(DOKUNMA_PIN) == HIGH) { sonDokunmaYuksek = simdi; return true; }
  return oncekiDokunma && (simdi - sonDokunmaYuksek < DOKUNMA_KESINTI_MS);
}
unsigned long kapanmaBasi = 0;
bool lcdKapandi = false;
bool kapaliyken_birakildi = false;

// 7 sn basili tutulunca: oturumu kaydet, buluta son durumu gonder, her seyi kapat
void sistemiKapat(unsigned long simdi) {
  Serial.println("[Sistem] Kapatiliyor...");
  if (d.mod == CALISMA || d.mod == DURAKLADI) oturumKaydet(false);
  if (d.mod != BEKLEME) beklemeyeDon();
  gunKaydet();                    // internet yoksa gunun toplami hafizada kalsin
  xSemaphoreTake(kilit, portMAX_DELAY);
  paylasilan = d;                 // ag gorevi gunun son toplamini bununla gonderir
  xSemaphoreGive(kilit);
  agKapandi = false;
  acKomutuGeldi = false;
  kapanmaZamani = simdi;
  sistemKapali = true;
  kapanmaBasi = simdi;
  lcdKapandi = false;
  kapaliyken_birakildi = false;
  geciciUstBitis = geciciBitis = 0;
  satirYaz(0, METIN("  Kapaniyor...", "Shutting down..."));
  satirYaz(1, METIN("Kaydediliyor...", "Saving..."));
  bipCal(BIP_KAPAN, true);
}

void yenidenAc(const char *neden) {
  Serial.printf("[Sistem] Aciliyor (%s)...\n", neden);
  lcd.backlight(true);
  satirYaz(0, METIN("   Aciliyor...", "  Starting up..."));
  bipCal(BIP_ACIL, true);
  unsigned long t = millis();
  while (millis() - t < 700) { buzzerGuncelle(); delay(5); }
  digitalWrite(BUZZER_PIN, LOW);
  ESP.restart();                // her seyi temiz baslat (sensorler, sayac, gunluk)
}

// Kapaliyken: dokunmatigi ve uygulamadan gelen "ac" komutunu dinle
void kapaliDongu(unsigned long simdi) {
  if (acKomutuGeldi) yenidenAc("uygulama");
  buzzerGuncelle();
  if (!lcdKapandi && !calanMelodi && (agKapandi || simdi - kapanmaBasi > 12000)) {
    lcd.clear();
    lcd.backlight(false);
    lcdOnceki[0][0] = lcdOnceki[1][0] = 0;
    digitalWrite(BUZZER_PIN, LOW);
    lcdKapandi = true;
    Serial.println("[Sistem] Kapali. Acmak icin dokunmatige 2 sn basili tut.");
  }
  bool dokunma = dokunmaOku(simdi);
  if (!dokunma) kapaliyken_birakildi = true;     // 7 sn'lik basistan parmak cekilmeli
  if (dokunma && !oncekiDokunma) {
    dokunmaBasi = simdi;
    Serial.printf("[Dokunma] kapaliyken basildi (ekran %s)\n", lcdKapandi ? "kapali" : "henuz kapanmadi");
  }
  if (!dokunma && oncekiDokunma)
    Serial.printf("[Dokunma] kapaliyken birakildi (%lu ms, acmak icin %d ms gerek)\n", simdi - dokunmaBasi, ACILMA_MS);
  if (lcdKapandi && kapaliyken_birakildi && dokunma && simdi - dokunmaBasi >= ACILMA_MS)
    yenidenAc("dokunmatik");
  oncekiDokunma = dokunma;
  delay(20);
}
