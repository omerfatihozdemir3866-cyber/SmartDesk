// SmartDesk - Gunun toplamini kalici hafizada saklama
#pragma once
#include "WifiListesi.h"

// ------------------------------------------------------------------
//  Gunun toplami dakikada bir kartin kalici hafizasina (NVS) yazilir. Internet yokken kart
//  yeniden baslarsa kaldigi yerden devam eder. Gun degisince biten gun bekleyenler listesine
//  girer; ag gorevi listeyi buluta yukler (Senkron.h: gecmisGunuGonder).
//  Hesaplar SenkYardimci.h'de, bilgisayarda test edilir: tests/senk_test.cpp
// ------------------------------------------------------------------
#define GUN_YAZ_SN 60
Preferences hafiza;
SemaphoreHandle_t gunKilit;            // kuyruga iki cekirdek de erisir
GunKuyrugu gunKuyrugu = {};
volatile bool gunBekliyor = false;     // buluta gidecek gecmis gun var
GunKaydi gunTaban = {};                // bulut okunana kadar bugunun taban degerleri
GunKaydi gunKayitli = {};              // hafizadaki son kayit

// gunKilit alinmisken cagrilir
void gunKuyrugunuYaz() {
  hafiza.putBytes("gunler", &gunKuyrugu, sizeof(gunKuyrugu));
  gunBekliyor = gunKuyrugu.adet > 0;
}

// Kurulumda bir kez
void gunHafizadanOku() {
  if (hafiza.getBytesLength("gun") != sizeof(gunKayitli) ||
      hafiza.getBytes("gun", &gunKayitli, sizeof(gunKayitli)) != sizeof(gunKayitli)) gunKayitli = {};
  if (hafiza.getBytesLength("gunler") != sizeof(gunKuyrugu) ||
      hafiza.getBytes("gunler", &gunKuyrugu, sizeof(gunKuyrugu)) != sizeof(gunKuyrugu) ||
      gunKuyrugu.adet > GUN_KUYRUK) gunKuyrugu = {};
  gunBekliyor = gunKuyrugu.adet > 0;
}

GunKaydi gunSimdiki() {
  GunKaydi k = {};
  strcpy(k.tarih, d.tarih);
  k.calismaSn = d.bugunCalismaSn; k.mola = d.bugunMola; k.oturum = d.bugunOturum;
  if (d.gunYuklendi) { k.tabanSn = k.calismaSn; k.tabanMola = k.mola; k.tabanOturum = k.oturum; }
  else { k.tabanSn = gunTaban.tabanSn; k.tabanMola = gunTaban.tabanMola; k.tabanOturum = gunTaban.tabanOturum; }
  return k;
}

void gunKaydet() {
  if (!d.tarih[0]) return;             // tarih bilinmiyor: hangi gune ait oldugu belli degil
  GunKaydi k = gunSimdiki();
  if (!memcmp(&k, &gunKayitli, sizeof(k))) return;
  hafiza.putBytes("gun", &k, sizeof(k));
  gunKayitli = k;
}

// Her saniye: calisma suresi dakikada bir, mola/oturum sayisi degisince hemen yazilir
void gunGuncelle() {
  if (!d.tarih[0]) return;
  if (d.bugunMola != gunKayitli.mola || d.bugunOturum != gunKayitli.oturum ||
      d.bugunCalismaSn >= gunKayitli.calismaSn + GUN_YAZ_SN) gunKaydet();
}

// Tarih ilk kez ogrenilince ya da gun degisince
void gunDegisti(const char *yeniTarih) {
  GunKaydi k = {};
  xSemaphoreTake(gunKilit, portMAX_DELAY);
  if (d.tarih[0]) {                    // gun bitti: listeye al, sayaclari sifirla
    gunEkle(gunKuyrugu, gunSimdiki());
    d.bugunCalismaSn = 0; d.bugunMola = 0; d.bugunOturum = 0;
  } else {                             // kart yeni acildi: onceki acilistan kalan kayit
    gunEkle(gunKuyrugu, gunKayitli);
  }
  gunCikar(gunKuyrugu, yeniTarih, &k); // bugune ait kayit varsa ustune devam et
  gunKuyrugunuYaz();
  xSemaphoreGive(gunKilit);

  d.bugunCalismaSn += k.calismaSn; d.bugunMola += k.mola; d.bugunOturum += k.oturum;
  gunTaban = k;
  d.gunYuklendi = false;
  strcpy(d.tarih, yeniTarih);
  gunKaydet();
}

// Bugunun buluttaki degeri geldi. Once hafizaya yazilir, sonra buluta gonderilir:
// arada elektrik kesilse de ayni sure iki kez eklenmez.
void gunBulutGeldi(uint32_t calismaSn, uint16_t mola, uint16_t oturum) {
  GunKaydi k = gunSimdiki();
  gunBulutlaBirlestir(k, calismaSn, mola, oturum);
  d.bugunCalismaSn = k.calismaSn; d.bugunMola = k.mola; d.bugunOturum = k.oturum;
  d.gunYuklendi = true;
  gunKaydet();
}

// Biten oturum baska bir gune aitse (elektrik kesintisinden kalan) sayisini o gune ekle
void oturumuGuneEkle(time_t bitis) {
  if (bitis && d.tarih[0]) {
    GunKaydi k = {};
    struct tm t;
    localtime_r(&bitis, &t);
    strftime(k.tarih, sizeof(k.tarih), "%Y-%m-%d", &t);
    if (strcmp(k.tarih, d.tarih) != 0) {
      k.oturum = 1;
      xSemaphoreTake(gunKilit, portMAX_DELAY);
      gunEkle(gunKuyrugu, k);
      gunKuyrugunuYaz();
      xSemaphoreGive(gunKilit);
      return;
    }
  }
  d.bugunOturum++;
}
