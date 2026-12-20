// SmartDesk - LCD sayfalari
#pragma once
#include "DurumMakinesi.h"

// ------------------------------------------------------------------
//  LCD ekrani
// ------------------------------------------------------------------
uint8_t bilgiSirasi = 0;
unsigned long sonBilgiDegisim = 0;

void ekranGuncelle() {
  char s1[17], s2[17];

  // Elektrik kesintisinden sonra: "Devam?" sorusu
  if (kurtarmaBekliyor) {
    long kalan = (long)(kurtarmaBitis - millis()) / 1000 + 1;
    if (kalan < 0) kalan = 0;
    snprintf(s1, sizeof(s1), "Yarim oturum%3lud", (unsigned long)(bekleyenKurtarma.oturumSn / 60));
    snprintf(s2, sizeof(s2), "Devam? Dokun %2ld", kalan);
    satirYaz(0, s1);
    satirYaz(1, s2);
    return;
  }

  // 1. satir: mod + sure
  if (millis() < geciciUstBitis) {
    snprintf(s1, sizeof(s1), "%s", geciciUst);
  } else if (d.mod == BEKLEME) {
    snprintf(s1, sizeof(s1), "%s", d.masada ? "HAZIR - Basla?" : "BEKLENIYOR");
  } else {
    snprintf(s1, sizeof(s1), "%-10s %02lu:%02lu", MOD_LCD[d.mod],
             (unsigned long)(d.kalanSn / 60), (unsigned long)(d.kalanSn % 60));
  }

  // 2. satir: once gecici mesaj, sonra sirayla bilgi/uyarilar
  if (millis() < geciciBitis) {
    snprintf(s2, sizeof(s2), "%s", geciciMesaj);
  } else {
    const int ADET = 6;
    if (millis() - sonBilgiDegisim > 3000) { sonBilgiDegisim = millis(); bilgiSirasi++; }
    bool calisiyor = (d.mod == CALISMA);
    for (int deneme = 0; deneme < ADET; deneme++) {
      uint8_t i = (bilgiSirasi + deneme) % ADET;
      bool gosterildi = true;
      switch (i) {
        case 0: snprintf(s2, sizeof(s2), "Bugun: %lusa %02lud",
                         (unsigned long)(d.bugunCalismaSn / 3600),
                         (unsigned long)((d.bugunCalismaSn % 3600) / 60)); break;
        case 1: if (isnan(d.sicaklik)) gosterildi = false;
                else snprintf(s2, sizeof(s2), "%.1f%cC  Nem %%%.0f", d.sicaklik, (char)223, d.nem); break;
        case 2: snprintf(s2, sizeof(s2), "Isik %%%d Mola:%u", d.isikYuzde, d.bugunMola); break;
        case 3: if (calisiyor && d.isikYuzde < ISIK_ESIK_YUZDE) snprintf(s2, sizeof(s2), "! Isik yetersiz");
                else gosterildi = false; break;
        case 4: if (d.gurultu >= GURULTU_ESIK) snprintf(s2, sizeof(s2), "! Ortam gurultu");
                else if (!isnan(d.sicaklik) && d.sicaklik > SICAK_ESIK_C) snprintf(s2, sizeof(s2), "! Ortam sicak");
                else gosterildi = false; break;
        case 5: snprintf(s2, sizeof(s2), "%s", bulutTamam ? "Bulut: bagli" : (wifiBagli ? "WiFi: bagli" : "WiFi: yok"));
                break;
      }
      if (gosterildi) { if (deneme) bilgiSirasi = i; break; }
    }
  }

  satirYaz(0, s1);
  satirYaz(1, s2);
}
