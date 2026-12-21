// SmartDesk - Otomatik kart secimi / automatic board selection
//
// Arduino IDE'de "Deneyap Kart v2" seciliyse bu dosya pinlere dokunmaz:
// D'li adlar ve SD pinleri kartin kendi tanimlarindan gelir.
// Baska bir ESP32-S3 karti seciliyse (or. ESP32-S3-DevKitC-1 icin
// "ESP32S3 Dev Module"), ayni GPIO'lar burada atanir. Kablolama ayni kalir.
//
// If "Deneyap Kart v2" is selected this file changes nothing. With any other
// ESP32-S3 board (e.g. "ESP32S3 Dev Module" for the DevKitC-1) the D-names
// and SD pins get the same GPIO numbers here, so the wiring stays the same.
//
// Bu dosyanin ayni kopyasi SmartDesk, SaatTest, SaatAyarla, SDKartTest ve DeneyapProje
// klasorlerinde var; birini degistirirsen digerlerini de degistir.
#pragma once
#include <Arduino.h>

#if defined(ARDUINO_DYDKV2)
  #define KART_ADI "Deneyap Kart v2"

#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define KART_ADI "ESP32-S3 (Deneyap Kart v2 pin esleme)"

  // Deneyap Kart v2 adi -> ESP32-S3 GPIO (Deneyap'in pins_arduino.h'i ile ayni)
  // Kartin kendi D'li tanimlari varsa (or. XIAO) bu esleme onlari ezer.
  #undef D0
  #undef D1
  #undef D4
  #undef D5
  #undef D7
  #undef D8
  #undef D9
  #undef D12
  #undef D13
  #undef D14
  #undef D15
  #define D0   1
  #define D1   2
  #define D4  42
  #define D5  41
  #define D7  39
  #define D8  38
  #define D9  48
  #define D12 11
  #define D13 10
  #define D14  9
  #define D15  8

  // Deneyap'in microSD yuvasi (SDMMC 1-bit). DevKitC'de istege bagli SD modulu.
  #ifndef SDCK
    #define SDCK 13
  #endif
  #ifndef SDCM
    #define SDCM 12
  #endif
  #ifndef SDDA
    #define SDDA 14
  #endif

  // Seri Monitor hangi USB girisinden calisir? Derleme ciktisinda gorunur.
  #if ARDUINO_USB_CDC_ON_BOOT
    #pragma message "SmartDesk: USB CDC On Boot = Enabled -> Seri Monitor icin kartin 'USB' girisini kullan."
  #else
    #pragma message "SmartDesk: USB CDC On Boot = Disabled -> Seri Monitor icin kartin 'UART' (COM) girisini kullan."
  #endif

#else
  #error "SmartDesk bir ESP32-S3 karti ister. Araclar > Kart > 'Deneyap Kart v2' ya da 'ESP32S3 Dev Module' sec."
#endif

// LCD (I2C). Bos Wire.begin() kartin varsayilanini kullanir; ESP32S3 Dev
// Module'de bu 8/9 olur ve DS1302 pinleriyle cakisir. Bu yuzden hep acik yazilir.
#define I2C_SDA_PIN 47   // Deneyap D10
#define I2C_SCL_PIN 21   // Deneyap D11
