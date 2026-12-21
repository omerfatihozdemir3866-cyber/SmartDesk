// SmartDesk - Firebase REST istekleri ve basit JSON okuyucular
#pragma once
#include "Kimlik.h"

// ------------------------------------------------------------------
//  Firebase (ag gorevi, cekirdek 0'da calisir)
// ------------------------------------------------------------------
int fbIstek(const char *yontem, const String &yol, const String &govde, String *cevap) {
  if (!kimlikHazir()) return 401;
  HTTPClient http;
  String url = String(FB_URL) + yol + ".json";
  if (girisGerekli()) url += "?auth=" + kimlikJeton;
  if (!http.begin(tlsIstemci, url)) return -1;
  http.setTimeout(6000);
  http.addHeader("Content-Type", "application/json");
  int kod = http.sendRequest(yontem, govde);
  if (kod == 401 && girisGerekli()) {
    // Jeton suresi dolmussa yenisi alinir. Kural reddi de 401'dir; ikisini govde ayirir.
    if (http.getString().indexOf("Permission denied") < 0) jetonuUnut();
    else Serial.printf("[Firebase] Kurallar reddetti: %s %s\n", yontem, yol.c_str());
  }
  else if (cevap && kod > 0) *cevap = http.getString();
  http.end();
  return kod;
}

// Basit JSON okuyucular (anahtar adlari benzersiz oldugu icin yeterli)
bool jsonSayi(const String &j, const char *anahtar, float &deger) {
  String a = String("\"") + anahtar + "\":";
  int i = j.indexOf(a);
  if (i < 0) return false;
  deger = j.substring(i + a.length()).toFloat();
  return true;
}
// Buyuk sayilar (komutId = zaman damgasi ms) icin double
bool jsonDouble(const String &j, const char *anahtar, double &deger) {
  String a = String("\"") + anahtar + "\":";
  int i = j.indexOf(a);
  if (i < 0) return false;
  deger = j.substring(i + a.length()).toDouble();
  return true;
}
bool jsonBool(const String &j, const char *anahtar, bool &deger) {
  String a = String("\"") + anahtar + "\":";
  int i = j.indexOf(a);
  if (i < 0) return false;
  deger = j.substring(i + a.length()).startsWith("true");
  return true;
}
bool jsonMetin(const String &j, const char *anahtar, char *hedef, size_t boy) {
  String a = String("\"") + anahtar + "\":\"";
  int i = j.indexOf(a);
  if (i < 0) return false;
  int bas = i + a.length();
  int son = j.indexOf('"', bas);
  if (son < 0) return false;
  strncpy(hedef, j.substring(bas, son).c_str(), boy - 1);
  hedef[boy - 1] = 0;
  return true;
}

String sayiVeyaNull(float f, int ondalik = 1) {
  return isnan(f) ? String("null") : String(f, ondalik);
}

int oturumGonderKod(const OturumKaydi &k) {
  String g = "{";
  g += "\"sureSn\":" + String(k.sureSn) + ",";
  g += "\"tamamlandi\":" + String(k.tamamlandi ? "true" : "false") + ",";
  g += "\"ortIsik\":" + String(k.ortIsik) + ",";
  g += "\"ortSicaklik\":" + sayiVeyaNull(k.ortSicaklik) + ",";
  g += "\"gurultu\":" + String(k.gurultuOlay) + ",";
  if (k.baslangic) g += "\"baslangic\":" + String((uint64_t)k.baslangic * 1000ULL) + ",";
  // Bitis: oturumun gercekten bittigi an. Internet saatler sonra gelse de gecmis dogru siralanir.
  // Yalniz o an saat hic bilinmiyorsa ve kart o arada yeniden basladiysa sunucu saati kullanilir.
  time_t bitis = bitisZamani(k, time(nullptr), millis());
  if (bitis) g += "\"bitis\":" + String((uint64_t)bitis * 1000ULL) + "}";
  else       g += "\"bitis\":{\".sv\":\"timestamp\"}}";
  int kod = fbIstek("POST", "/smartdesk/oturumlar", g, nullptr);
  if (kod != 200) Serial.printf("[Firebase] oturum gonderilemedi: %d\n", kod);
  return kod;
}

// Sistem kapatilirken "KAPALI" durumunu gonder (bekleyen oturumlari ag gorevi once gonderir).
// Wi-Fi acik kalir ki uygulamadan "ac" komutu gelebilsin. Doner: Firebase kabul etti mi.
bool kapanisiGonder() {
  {
    // Son durum + gunun son toplami (coklu yol PATCH)
    Durum s;
    xSemaphoreTake(kilit, portMAX_DELAY);
    s = paylasilan;
    xSemaphoreGive(kilit);
    String g = "{\"durum/mod\":\"KAPALI\",\"durum/masada\":false,\"durum/kalanSn\":0,"
               "\"durum/guncelleme\":{\".sv\":\"timestamp\"}";
    if (s.tarih[0] && s.gunYuklendi) {
      g += ",\"gunluk/" + String(s.tarih) + "\":{";
      g += "\"calismaSn\":" + String(s.bugunCalismaSn) + ",";
      g += "\"molaSayisi\":" + String(s.bugunMola) + ",";
      g += "\"oturumSayisi\":" + String(s.bugunOturum) + "}";
    }
    g += "}";
    int kod = fbIstek("PATCH", "/smartdesk", g, nullptr);
    if (kod == 200) { Serial.println("[Sistem] Son durum buluta gonderildi"); return true; }
    Serial.printf("[Sistem] Son durum gonderilemedi: %d\n", kod);
    return false;
  }
}
