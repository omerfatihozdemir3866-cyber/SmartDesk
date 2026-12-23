// SmartDesk - LCD yardimcilari: satir yazma ve gecici mesaj
#pragma once
#include "Buzzer.h"

// ------------------------------------------------------------------
//  LCD yardimcilari
// ------------------------------------------------------------------
char lcdOnceki[2][17] = { "", "" };
char geciciMesaj[17] = "";
unsigned long geciciBitis = 0;
char geciciUst[17] = "";          // 1. satir icin gecici mesaj (basili tutma rehberi)
unsigned long geciciUstBitis = 0;

// Ekranin kablosu cikip takildiysa yeniden baslatir (3 sn'de bir dener)
bool lcdHazir() {
  static unsigned long sonDeneme = 0;
  if (lcd.ok()) return true;
  if (millis() - sonDeneme < 3000) return false;
  sonDeneme = millis();
  if (!lcd.begin()) return false;
  lcdOnceki[0][0] = lcdOnceki[1][0] = 0;          // iki satir da yeniden yazilsin
  return true;
}

void satirYaz(uint8_t satir, const char *metin) {
  if (!lcdHazir()) return;
  char t[17];
  snprintf(t, sizeof(t), "%-16s", metin);
  if (strcmp(t, lcdOnceki[satir]) == 0) return;   // degismediyse yazma (titreme yok)
  strcpy(lcdOnceki[satir], t);
  lcd.setCursor(0, satir);
  lcd.print(t);
}

void mesajGoster(const char *m, unsigned long sureMs = 4000) {
  strncpy(geciciMesaj, m, 16);
  geciciMesaj[16] = 0;
  geciciBitis = millis() + sureMs;
}
