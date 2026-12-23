// SmartDesk - Cekirdek 0: Wi-Fi, komut okuma, durum gonderme
#pragma once
#include "Senkron.h"

double sonKomutId = -1;

// Kapaliyken: 3 sn'de bir "ac" komutu var mi bak, 20 sn'de bir "hala buradayim" de
void kapaliAgDongusu() {
  static unsigned long sonBakis = 0, sonNabiz = 0;
  if (WiFi.status() != WL_CONNECTED) {
    wifiBagli = false;
    if (millis() - kapanmaZamani > 10000) agKapandi = true;   // bulut yoksa bekleme
    return;
  }
  wifiBagli = true;
  if (!agKapandi) {
    // Once bekleyen oturumlar, sonra KAPALI durumu. Basarisizsa 3 sn'de bir yeniden dene;
    // 15 sn'de olmazsa vazgec (asagidaki 20 sn'lik "KAPALI" nabzi yine de gonderilir).
    static unsigned long hangiKapanis = 0, sonDeneme = 0;
    if (hangiKapanis != kapanmaZamani) { hangiKapanis = kapanmaZamani; sonDeneme = 0; }
    if (sonDeneme == 0 || millis() - sonDeneme >= 3000) {
      sonDeneme = millis();
      oturumlariGonder(10, true);
      if (kapanisiGonder()) agKapandi = true;
      else if (millis() - kapanmaZamani > 15000) {
        agKapandi = true;
        Serial.println("[Sistem] Son durum gonderilemedi, yine de kapaniliyor");
      }
    }
    sonNabiz = millis();
    return;
  }

  unsigned long simdi = millis();
  if (simdi - sonBakis >= 3000) {
    sonBakis = simdi;
    String j;
    if (fbIstek("GET", "/smartdesk/kontrol/komut", "", &j) == 200) {
      double id; char islem[16];
      if (jsonDouble(j, "komutId", id) && jsonMetin(j, "islem", islem, sizeof(islem)) && id != sonKomutId) {
        sonKomutId = id;
        if (!strcmp(islem, "ac")) { Serial.println("[Komut] ac"); acKomutuGeldi = true; }
      }
    }
  }
  if (simdi - sonNabiz >= 20000) {
    sonNabiz = simdi;
    fbIstek("PATCH", "/smartdesk/durum",
            "{\"mod\":\"KAPALI\",\"guncelleme\":{\".sv\":\"timestamp\"}}", nullptr);
  }
}

void agGorevi(void *) {
  tlsBaslat();
  if (!girisGerekli()) Serial.println("[Kimlik] gizli.h'de giris bilgisi yok: kimliksiz baglaniliyor (docs/KURULUM.md)");
  bool ilkKurulum = false;
  unsigned long sonGonderim = 0, sonKontrol = 0;
  unsigned long kopmaBasi = 0;
  unsigned long sonSenk = 0;
  unsigned long sonRtcYazma = 0;

  wifiSecVeBaglan();

  for (;;) {
    if (sistemKapali) {
      kapaliAgDongusu();
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    wifiBagli = (WiFi.status() == WL_CONNECTED);
    if (!wifiBagli) {
      bulutTamam = false;
      // 20 sn baglanamazsa yeniden tara: belki oncelikli ag geldi ya da baska aga gecmek gerek
      if (!kopmaBasi) {
        kopmaBasi = millis();
        Serial.println("[WiFi] Baglanti yok, 20 sn icinde gelmezse diger aglar denenecek");
      }
      else if (millis() - kopmaBasi > 20000) { wifiSecVeBaglan(); kopmaBasi = millis(); }
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }
    if (kopmaBasi) {
      kopmaBasi = 0;
      wifiBaglandi();
      Serial.printf("[WiFi] Baglandi: %s\n", WiFi.SSID().c_str());
    }

    if (!ilkKurulum) {
      sntp_set_time_sync_notification_cb(ntpGeldiBildirimi);
      configTzTime(SAAT_DILIMI, "pool.ntp.org", "time.google.com");
      ilkKurulum = true;
    }

    // Internet saati geldiyse saat modulunu duzelt (ilk seferde, sonra en fazla 6 saatte bir)
    if (ntpGeldi) {
      ntpGeldi = false;
      if (rtcVar && (sonRtcYazma == 0 || millis() - sonRtcYazma >= 6UL * 3600000UL)) {
        rtcyeNtpYaz();
        sonRtcYazma = millis();
      }
    }

    unsigned long simdi = millis();

    // ---- 1) Komut ve ayarlari oku ----
    if (simdi - sonKontrol >= 2500) {
      sonKontrol = simdi;
      String j;
      int kod = fbIstek("GET", "/smartdesk/kontrol", "", &j);
      bulutTamam = (kod == 200);
      if (kod == 200) {
        if (j.indexOf("\"calismaDk\"") < 0) {
          // Ayarlar hic yok -> varsayilanlari yaz
          fbIstek("PUT", "/smartdesk/kontrol/ayarlar",
                  "{\"calismaDk\":25,\"molaDk\":5,\"mesafeCm\":60,\"buzzer\":true,\"otoBaslat\":true}", nullptr);
        } else {
          Ayarlar a; float f; bool b;
          if (jsonSayi(j, "calismaDk", f)) a.calismaDk = constrain((int)f, 1, 180);
          if (jsonSayi(j, "molaDk", f))    a.molaDk    = constrain((int)f, 1, 60);
          if (jsonSayi(j, "mesafeCm", f))  a.mesafeCm  = constrain((int)f, 10, 300);
          if (jsonBool(j, "buzzer", b))    a.buzzer    = b;
          if (jsonBool(j, "otoBaslat", b)) a.otoBaslat = b;
          char dil[4];
          if (jsonMetin(j, "lcdDil", dil, sizeof(dil))) {
            if (!strcmp(dil, "en")) a.lcdDil = 1;
            else if (!strcmp(dil, "tr")) a.lcdDil = 0;
          }
          xSemaphoreTake(kilit, portMAX_DELAY);
          gelenAyar = a; yeniAyarVar = true;
          xSemaphoreGive(kilit);
        }
        double id;
        char islem[16];
        if (jsonDouble(j, "komutId", id) && jsonMetin(j, "islem", islem, sizeof(islem))) {
          if (sonKomutId < 0) sonKomutId = id;            // acilistaki eski komutu yok say
          else if (id != sonKomutId) {
            sonKomutId = id;
            xSemaphoreTake(kilit, portMAX_DELAY);
            strcpy(gelenKomut, islem);
            xSemaphoreGive(kilit);
          }
        } else if (sonKomutId < 0) sonKomutId = 0;
      }
    }

    // ---- 2) Durumu gonder ----
    if (simdi - sonGonderim >= 3000) {
      sonGonderim = simdi;
      Durum s;
      xSemaphoreTake(kilit, portMAX_DELAY);
      s = paylasilan;
      xSemaphoreGive(kilit);

      // Bugunun kaydi buluttan henuz alinmadiysa al (yeniden baslatmada kaybolmasin)
      if (s.tarih[0] && !s.gunYuklendi) {
        String j;
        int kod = fbIstek("GET", String("/smartdesk/gunluk/") + s.tarih, "", &j);
        if (kod == 200) {
          float c = 0, m = 0, o = 0;
          jsonSayi(j, "calismaSn", c); jsonSayi(j, "molaSayisi", m); jsonSayi(j, "oturumSayisi", o);
          xSemaphoreTake(kilit, portMAX_DELAY);
          uzakCalismaSn = c; uzakMola = m; uzakOturum = o;
          strcpy(uzakTarih, s.tarih);
          uzakGunlukHazir = true;
          xSemaphoreGive(kilit);
        }
      }

      String g = "{\"durum\":{";
      g += "\"mod\":\"" + String(MOD_ADI[s.mod]) + "\",";
      g += "\"masada\":" + String(s.masada ? "true" : "false") + ",";
      g += "\"hareket\":" + String(s.hareket ? "true" : "false") + ",";
      g += "\"kalanSn\":" + String(s.kalanSn) + ",";
      g += "\"hedefSn\":" + String(s.hedefSn) + ",";
      g += "\"oturumSn\":" + String(s.oturumSn) + ",";
      g += "\"bugunCalismaSn\":" + String(s.bugunCalismaSn) + ",";
      g += "\"bugunMola\":" + String(s.bugunMola) + ",";
      g += "\"bugunOturum\":" + String(s.bugunOturum) + ",";
      g += "\"isik\":" + String(s.isikYuzde) + ",";
      g += "\"isikHam\":" + String(s.isikHam) + ",";
      g += "\"sicaklik\":" + sayiVeyaNull(s.sicaklik) + ",";
      g += "\"nem\":" + sayiVeyaNull(s.nem, 0) + ",";
      g += "\"gurultu\":" + String(s.gurultu) + ",";
      g += "\"mesafe\":" + sayiVeyaNull(s.mesafe < 0 ? NAN : s.mesafe) + ",";
      g += "\"guncelleme\":{\".sv\":\"timestamp\"}}";
      if (s.tarih[0] && s.gunYuklendi) {
        g += ",\"gunluk/" + String(s.tarih) + "\":{";
        g += "\"calismaSn\":" + String(s.bugunCalismaSn) + ",";
        g += "\"molaSayisi\":" + String(s.bugunMola) + ",";
        g += "\"oturumSayisi\":" + String(s.bugunOturum) + "}";
      }
      g += "}";
      int kod = fbIstek("PATCH", "/smartdesk", g, nullptr);
      bulutTamam = (kod == 200);
      if (kod != 200) Serial.printf("[Firebase] durum gonderilemedi: %d\n", kod);
    }

    // ---- 3) Bitmis oturumlari gonder ----
    //  Once RAM kuyrugu (SD yokken), sonra SD'deki kuyruk dosyasi; her turda bir oturum.
    oturumlariGonder(1);

    //  Internetsiz biten gunlerin toplami (her turda bir gun)
    gecmisGunuGonder();

    // ---- 4) Dakikalik olcumleri gonder (uygulamadaki grafikler) ----
    //  /smartdesk/olcumler/YYYY-MM-DD/HH:MM
    OlcumKaydi o;
    if (xQueuePeek(olcumKuyrugu, &o, 0) == pdTRUE) {
      String g = "{";
      g += "\"mod\":\"" + String(MOD_ADI[o.mod]) + "\",";
      g += "\"masadaSn\":" + String(o.masadaSn) + ",";
      g += "\"isik\":" + String(o.isik) + ",";
      g += "\"sicaklik\":" + sayiVeyaNull(o.sicaklik) + ",";
      g += "\"nem\":" + sayiVeyaNull(o.nem, 0) + ",";
      g += "\"gurultu\":" + String(o.gurultu) + ",";
      g += "\"mesafe\":" + sayiVeyaNull(o.mesafe, 0) + "}";
      int kod = fbIstek("PUT", String("/smartdesk/olcumler/") + o.tarih + "/" + o.saat, g, nullptr);
      if (kod == 200) xQueueReceive(olcumKuyrugu, &o, 0);
      else Serial.printf("[Firebase] olcum gonderilemedi: %d\n", kod);
    }

    // ---- 5) SD'deki olcumleri buluta yukle (kopukluk sonrasi eksikler dahil) ----
    if (sdVar && millis() - sonSenk >= 20000) {
      if (!sdSenkronAdim()) sonSenk = millis();   // is kaldiysa bir sonraki turda hemen devam
    }

    vTaskDelay(pdMS_TO_TICKS(200));
  }
}
