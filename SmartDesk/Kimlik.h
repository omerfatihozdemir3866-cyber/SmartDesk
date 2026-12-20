// SmartDesk - Firebase girisi (masanin kendi hesabi) ve guvenli baglanti
#pragma once
#include "Ekran.h"

// ------------------------------------------------------------------
//  gizli.h'de FIREBASE_API_KEY, MASA_EPOSTA ve MASA_SIFRE doluysa kart
//  Firebase Authentication'a girer ve her istege kimligini ekler.
//  Bos birakilirsa eskisi gibi kimliksiz baglanir (kurallar aciksa calisir).
//
//  Kimlik 1 saat gecerlidir; bitmeden 5 dk once yenilenir. Hicbir kimlik
//  bilgisi Seri Monitor'e yazilmaz, kartin hafizasina kaydedilmez.
//  Yalnizca ag gorevinden cagrilir.
// ------------------------------------------------------------------
#ifndef FIREBASE_API_KEY
#define FIREBASE_API_KEY ""
#endif
#ifndef MASA_EPOSTA
#define MASA_EPOSTA ""
#endif
#ifndef MASA_SIFRE
#define MASA_SIFRE ""
#endif

// ESP32 paketiyle gelen kok sertifika listesi (tarayicilarin kullandigi Mozilla listesi)
extern const uint8_t kokSertifikaBas[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t kokSertifikaSon[] asm("_binary_x509_crt_bundle_end");

// Kutuphane stop() icinde sertifika listesi ayarini da siler; geri yuklenmezse sonraki
// baglantilar -1 ile basarisiz olur. Bu yuzden her kapanistan sonra yeniden verilir.
class GuvenliIstemci : public WiFiClientSecure {
public:
  void sertifikalariYukle() { setCACertBundle(kokSertifikaBas, kokSertifikaSon - kokSertifikaBas); }
  void stop() override { WiFiClientSecure::stop(); sertifikalariYukle(); }
};
GuvenliIstemci tlsIstemci;

String kimlikJeton;                  // istege eklenen kimlik (1 saatlik)
String yenilemeJetonu;               // yenisini almak icin
unsigned long jetonZamani = 0, jetonOmruMs = 0;
unsigned long sonGirisDenemesi = 0;
unsigned long girisBeklemeMs = 0;    // basarisiz giriste artar: 30 sn, 60 sn ... en fazla 10 dk

void tlsBaslat() {
  // Sunucunun sertifikasi dogrulanir: araya giren sahte bir sunucuya veri gitmez.
  tlsIstemci.sertifikalariYukle();
}

bool girisGerekli() { return FIREBASE_API_KEY[0] != 0; }

// "anahtar" : "deger" (iki noktanin cevresindeki bosluklara izin verir)
String jsonAlan(const String &j, const char *anahtar) {
  int i = j.indexOf(String("\"") + anahtar + "\"");
  if (i < 0) return "";
  i = j.indexOf(':', i);
  if (i < 0) return "";
  int bas = j.indexOf('"', i + 1);
  if (bas < 0) return "";
  int son = j.indexOf('"', bas + 1);
  return son < 0 ? String("") : j.substring(bas + 1, son);
}

String jsonKacis(const char *s) {
  String r;
  for (; *s; s++) {
    if (*s == '"' || *s == '\\') r += '\\';
    r += *s;
  }
  return r;
}

void jetonuUnut() { kimlikJeton = ""; }

int kimlikIstek(const String &url, const char *tur, const String &govde, String &cevap) {
  // Ayni TLS istemcisi Firebase'e acik kalmis olabilir; baska sunucuya gecmeden kapat.
  tlsIstemci.stop();
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(8000);
  if (!http.begin(tlsIstemci, url)) return -1;
  http.addHeader("Content-Type", tur);
  int kod = http.sendRequest("POST", govde);
  if (kod > 0) cevap = http.getString();
  http.end();
  tlsIstemci.stop();
  return kod;
}

bool jetonKaydet(const String &cevap, const char *kimlikAdi, const char *yenilemeAdi, const char *sureAdi) {
  String k = jsonAlan(cevap, kimlikAdi), y = jsonAlan(cevap, yenilemeAdi);
  long sn = jsonAlan(cevap, sureAdi).toInt();
  if (!k.length() || !y.length() || sn < 600) return false;
  kimlikJeton = k;
  yenilemeJetonu = y;
  jetonZamani = millis();
  jetonOmruMs = (unsigned long)(sn - 300) * 1000UL;
  return true;
}

// Gecerli bir kimlik varsa true. Yoksa yeniler ya da giris yapar.
bool kimlikHazir() {
  if (!girisGerekli()) return true;
  if (kimlikJeton.length() && millis() - jetonZamani < jetonOmruMs) return true;
  if (girisBeklemeMs && millis() - sonGirisDenemesi < girisBeklemeMs) return false;
  sonGirisDenemesi = millis();

  String c;
  int kod = 0;
  bool ok = false;
  if (yenilemeJetonu.length()) {
    kod = kimlikIstek("https://securetoken.googleapis.com/v1/token?key=" FIREBASE_API_KEY,
                      "application/x-www-form-urlencoded",
                      "grant_type=refresh_token&refresh_token=" + yenilemeJetonu, c);
    ok = (kod == 200) && jetonKaydet(c, "id_token", "refresh_token", "expires_in");
    if (!ok && kod >= 400 && kod < 500) yenilemeJetonu = "";   // gecersiz: yeniden giris yap
  }
  if (!ok && !yenilemeJetonu.length()) {
    c = "";
    kod = kimlikIstek("https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=" FIREBASE_API_KEY,
                      "application/json",
                      "{\"email\":\"" + jsonKacis(MASA_EPOSTA) + "\",\"password\":\"" + jsonKacis(MASA_SIFRE) +
                      "\",\"returnSecureToken\":true}", c);
    ok = (kod == 200) && jetonKaydet(c, "idToken", "refreshToken", "expiresIn");
  }
  if (ok) {
    girisBeklemeMs = 0;
    Serial.println("[Kimlik] Firebase girisi tamam");
    return true;
  }
  jetonuUnut();
  girisBeklemeMs = girisBeklemeMs ? min(girisBeklemeMs * 2, 600000UL) : 30000UL;
  Serial.printf("[Kimlik] Giris yapilamadi (%d), %lu sn sonra yeniden denenecek\n", kod, girisBeklemeMs / 1000);
  if (kod < 0) {
    char neden[80] = "";
    int tls = tlsIstemci.lastError(neden, sizeof(neden));
    Serial.printf("[Kimlik] Sunucuya baglanilamadi (TLS %d) %s\n", tls, neden);
  }
  return false;
}
