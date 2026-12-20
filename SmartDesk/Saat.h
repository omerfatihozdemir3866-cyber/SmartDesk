// SmartDesk - DS1302 saat modulu ve NTP
#pragma once
#include "SdKart.h"

// ------------------------------------------------------------------
//  DS1302 saat modulu (CLK D13, DAT D14, RST D15, VCC 3.3V)
//  Acilista saat moduldan alinir -> internet yokken de kayitlar dogru
//  tarih/saatle tutulur. Internetten (NTP) saat gelince module yazilir
//  (acilistan sonraki ilk senkronda, sonra en fazla 6 saatte bir).
//  Modul takili degilse bu kisim kendini kapatir.
// ------------------------------------------------------------------
#define SAAT_DILIMI "<+03>-3"   // Turkiye, UTC+3
bool rtcVar = false;
volatile bool ntpGeldi = false;

uint8_t bcd2dec(uint8_t b) { return (b >> 4) * 10 + (b & 0x0F); }
uint8_t dec2bcd(uint8_t d) { return ((d / 10) << 4) | (d % 10); }

void rtcBaytYaz(uint8_t b) {
  pinMode(RTC_DAT_PIN, OUTPUT);
  for (int i = 0; i < 8; i++) {
    digitalWrite(RTC_DAT_PIN, b & 1);
    b >>= 1;
    delayMicroseconds(2);
    digitalWrite(RTC_CLK_PIN, HIGH); delayMicroseconds(2);
    digitalWrite(RTC_CLK_PIN, LOW);  delayMicroseconds(2);
  }
}

uint8_t rtcBaytOku() {
  pinMode(RTC_DAT_PIN, INPUT_PULLDOWN);   // modul yoksa 0 okunur
  uint8_t b = 0;
  for (int i = 0; i < 8; i++) {
    if (digitalRead(RTC_DAT_PIN)) b |= (1 << i);
    digitalWrite(RTC_CLK_PIN, HIGH); delayMicroseconds(2);
    digitalWrite(RTC_CLK_PIN, LOW);  delayMicroseconds(2);
  }
  return b;
}

void rtcBasla() { digitalWrite(RTC_CLK_PIN, LOW); digitalWrite(RTC_RST_PIN, HIGH); delayMicroseconds(4); }
void rtcBitir() { digitalWrite(RTC_RST_PIN, LOW); delayMicroseconds(4); }
void rtcKayitYaz(uint8_t adres, uint8_t deger) { rtcBasla(); rtcBaytYaz(adres); rtcBaytYaz(deger); rtcBitir(); }
uint8_t rtcKayitOku(uint8_t adres) { rtcBasla(); rtcBaytYaz(adres | 1); uint8_t v = rtcBaytOku(); rtcBitir(); return v; }

// Modul takili mi? RAM'ine yazip geri okuyarak anlar.
bool rtcBaslat() {
  pinMode(RTC_RST_PIN, OUTPUT); digitalWrite(RTC_RST_PIN, LOW);
  pinMode(RTC_CLK_PIN, OUTPUT); digitalWrite(RTC_CLK_PIN, LOW);
  pinMode(RTC_DAT_PIN, INPUT_PULLDOWN);
  rtcKayitYaz(0x8E, 0x00);                // yazma korumasi kapali
  const uint8_t desen[] = {0xA5, 0x5A};
  for (uint8_t d : desen) {
    rtcKayitYaz(0xC0, d);
    if (rtcKayitOku(0xC0) != d) return false;
  }
  rtcKayitYaz(0x90, 0x00);                // pil (CR2032) sarj devresi KAPALI
  return true;
}

// Modulun saatini oku. Saat durmussa ya da gecersizse false.
bool rtcOku(struct tm &t) {
  uint8_t r[7];
  rtcBasla();
  rtcBaytYaz(0xBF);                        // toplu okuma
  for (int i = 0; i < 7; i++) r[i] = rtcBaytOku();
  rtcBitir();
  if ((r[0] & 0x80) || (r[2] & 0x80)) return false;   // durmus / 12 saat modu
  memset(&t, 0, sizeof(t));
  t.tm_sec  = bcd2dec(r[0] & 0x7F);
  t.tm_min  = bcd2dec(r[1] & 0x7F);
  t.tm_hour = bcd2dec(r[2] & 0x3F);
  t.tm_mday = bcd2dec(r[3] & 0x3F);
  t.tm_mon  = bcd2dec(r[4] & 0x1F) - 1;
  t.tm_year = 100 + bcd2dec(r[6]);
  t.tm_isdst = 0;
  return t.tm_year >= 126 && t.tm_mon >= 0 && t.tm_mon < 12 &&
         t.tm_mday >= 1 && t.tm_mday <= 31 && t.tm_hour < 24 &&
         t.tm_min < 60 && t.tm_sec < 60;
}

// Acilista: modulun saatini kartin saati yap
void rtcdenSaatAl() {
  setenv("TZ", SAAT_DILIMI, 1);
  tzset();
  struct tm t;
  if (!rtcOku(t)) {
    Serial.println("[Saat] Modul saati ayarli degil, internet bekleniyor");
    return;
  }
  struct timeval tv = { mktime(&t), 0 };
  settimeofday(&tv, nullptr);
  Serial.printf("[Saat] Modulden alindi: %04d-%02d-%02d %02d:%02d:%02d\n",
                t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
}

// NTP saatini module tam saniye aninda yaz (ag gorevinde cagrilir, en fazla ~1 sn surer)
void rtcyeNtpYaz() {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  time_t hedef = tv.tv_sec + (tv.tv_usec > 900000 ? 2 : 1);
  struct tm t;
  localtime_r(&hedef, &t);

  rtcKayitYaz(0x8E, 0x00);                // yazma korumasi kapali
  rtcKayitYaz(0x80, 0x80);                // ayarlarken saati durdur
  rtcKayitYaz(0x8C, dec2bcd(t.tm_year - 100));
  rtcKayitYaz(0x88, dec2bcd(t.tm_mon + 1));
  rtcKayitYaz(0x86, dec2bcd(t.tm_mday));
  rtcKayitYaz(0x8A, t.tm_wday == 0 ? 7 : t.tm_wday);
  rtcKayitYaz(0x84, dec2bcd(t.tm_hour));  // 24 saat modu
  rtcKayitYaz(0x82, dec2bcd(t.tm_min));

  // Tam saniyeye kadar bekle (sonda kisa bir aktif bekleme)
  for (;;) {
    gettimeofday(&tv, nullptr);
    long long kalanUs = ((long long)hedef - tv.tv_sec) * 1000000LL - tv.tv_usec;
    if (kalanUs <= 0) break;
    if (kalanUs > 20000) vTaskDelay(pdMS_TO_TICKS((kalanUs - 15000) / 1000));
  }
  rtcKayitYaz(0x80, dec2bcd(t.tm_sec));   // saat bu anda yeniden baslar
  Serial.printf("[Saat] Internet saati module yazildi: %02d:%02d:%02d\n",
                t.tm_hour, t.tm_min, t.tm_sec);
}

void ntpGeldiBildirimi(struct timeval *) { ntpGeldi = true; }
