// SmartDesk - Bloklamayan melodi oynatici
#pragma once
#include "Ortak.h"

// ------------------------------------------------------------------
//  Buzzer: bloklamayan melodi oynatici
// ------------------------------------------------------------------
const uint16_t BIP_KISA[]  = { 60, 0 };
const uint16_t BIP_CIFT[]  = { 80, 80, 80, 0 };
const uint16_t BIP_MOLA[]  = { 300, 150, 300, 150, 700, 0 };
const uint16_t BIP_BITTI[] = { 120, 100, 120, 100, 120, 0 };
const uint16_t BIP_HATIR[] = { 150, 0 };
const uint16_t BIP_KAPAN[] = { 500, 150, 250, 150, 120, 0 };   // azalan: kapaniyor
const uint16_t BIP_ACIL[]  = { 120, 120, 250, 0 };             // artan: aciliyor
const uint16_t *calanMelodi = nullptr;
uint8_t  melodiAdim = 0;
unsigned long melodiZaman = 0;

void bipCal(const uint16_t *melodi, bool zorunlu = false) {
  if (!ayar.buzzer && !zorunlu) return;
  calanMelodi = melodi;
  melodiAdim = 0;
  melodiZaman = millis();
  digitalWrite(BUZZER_PIN, HIGH);
}

void buzzerGuncelle() {
  if (!calanMelodi) return;
  if (millis() - melodiZaman < calanMelodi[melodiAdim]) return;
  melodiAdim++;
  melodiZaman = millis();
  if (calanMelodi[melodiAdim] == 0) {           // melodi bitti
    digitalWrite(BUZZER_PIN, LOW);
    calanMelodi = nullptr;
    return;
  }
  digitalWrite(BUZZER_PIN, (melodiAdim % 2 == 0) ? HIGH : LOW);
}
