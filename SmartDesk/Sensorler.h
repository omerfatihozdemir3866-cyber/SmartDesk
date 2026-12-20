// SmartDesk - Ultrasonik mesafe ve medyan suzgeci
#pragma once
#include "Lcd.h"

// ------------------------------------------------------------------
//  Sensorler
// ------------------------------------------------------------------
float mesafeOlcTek() {
  digitalWrite(TRIG_PIN, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long sure = pulseIn(ECHO_PIN, HIGH, 25000UL);
  if (sure == 0) return -1;
  return sure * 0.0343f / 2.0f;
}

float mesafeTampon[5] = { -1, -1, -1, -1, -1 };
uint8_t mesafeIndex = 0;

// Son 5 olcumden yalnizca GECERLI olanlarin (yanki gelenlerin) medyani.
// Yanki kacirilan (-1) olcumler artik sonucu -1'e cekmez; en az 2 gecerli olcum yoksa -1 doner.
float medyanMesafe() {
  float s[5];
  int n = 0;
  for (int i = 0; i < 5; i++)
    if (mesafeTampon[i] > 0) s[n++] = mesafeTampon[i];
  if (n < 2) return -1;
  for (int i = 0; i < n - 1; i++)
    for (int j = i + 1; j < n; j++)
      if (s[j] < s[i]) { float t = s[i]; s[i] = s[j]; s[j] = t; }
  return s[n / 2];
}
