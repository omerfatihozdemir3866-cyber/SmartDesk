// SmartDesk - Calisma / mola / duraklatma mantigi, kesinti kurtarma, komutlar
#pragma once
#include "WifiListesi.h"

// ------------------------------------------------------------------
//  Durum makinesi
// ------------------------------------------------------------------
unsigned long masadaDegisim = 0;    // ham deger degismeye basladigi an
unsigned long masadaOldugundan = 0; // masaya oturdugu an
unsigned long masadanKalkti = 0;    // masadan kalktigi an
unsigned long duraklamaBasi = 0;
unsigned long sonPir = 0;
unsigned long sonMolaHatirlatma = 0;
bool otoKilit = false;              // sifirlamadan sonra kalkip oturana kadar oto-baslatma yok

// Oturum istatistikleri
uint32_t isikToplam = 0, isikSayac = 0;
float    sicakToplam = 0; uint32_t sicakSayac = 0;
int      oturumGurultu = 0;
time_t   oturumBaslangic = 0;

void oturumIstatistikSifirla() {
  isikToplam = isikSayac = 0;
  sicakToplam = 0; sicakSayac = 0;
  oturumGurultu = 0;
  time_t simdi; time(&simdi);
  oturumBaslangic = (simdi > 1700000000) ? simdi : 0;
}

// ------------------------------------------------------------------
//  Elektrik kesintisi kurtarma: calisirken oturum her 15 sn'de kartin
//  kalici hafizasina (NVS, SD gerekmez) yazilir, oturum bitince silinir.
// ------------------------------------------------------------------
#define KURTARMA_SIHIR   0x5D0E5D01
#define KURTARMA_YAZ_SN  15
#define KURTARMA_SORU_MS 30000UL
struct KurtarmaKaydi {
  uint32_t sihir;
  uint8_t  mod;
  bool     manuel;
  uint32_t kalanSn, hedefSn, oturumSn;
  uint32_t isikToplam, isikSayac;
  float    sicakToplam;
  uint32_t sicakSayac;
  int32_t  oturumGurultu;
  int64_t  oturumBaslangic;
};
Preferences hafiza;
KurtarmaKaydi bekleyenKurtarma;
bool kurtarmaBekliyor = false;     // acilista "Devam?" sorusu ekranda
unsigned long kurtarmaBitis = 0;
bool kurtarmaKayitli = false;      // hafizada kayit var
uint8_t kurtarmaSayac = 0;
uint8_t kurtarmaSonMod = 255;

void kurtarmaYaz() {
  KurtarmaKaydi k = { KURTARMA_SIHIR, (uint8_t)d.mod, d.manuelDuraklatma,
                      d.kalanSn, d.hedefSn, d.oturumSn, isikToplam, isikSayac,
                      sicakToplam, sicakSayac, oturumGurultu, (int64_t)oturumBaslangic };
  hafiza.putBytes("oturum", &k, sizeof(k));
  kurtarmaKayitli = true;
  kurtarmaSonMod = d.mod;
  kurtarmaSayac = 0;
}

void kurtarmaSil() {
  if (!kurtarmaKayitli) return;
  hafiza.remove("oturum");
  kurtarmaKayitli = false;
  kurtarmaSonMod = 255;
}

// Kurulumda: hafizada yarim oturum var mi?
void kurtarmaOku() {
  KurtarmaKaydi k;
  if (hafiza.getBytesLength("oturum") != sizeof(k)) return;
  hafiza.getBytes("oturum", &k, sizeof(k));
  kurtarmaKayitli = true;
  if (k.sihir != KURTARMA_SIHIR || k.oturumSn < 60) { kurtarmaSil(); return; }   // bozuk ya da cok kisa
  bekleyenKurtarma = k;
  kurtarmaBekliyor = true;
  kurtarmaBitis = millis() + KURTARMA_SORU_MS;
  Serial.printf("[Kurtarma] Yarim kalan oturum bulundu: %lu dk. Devam icin dokun.\n",
                (unsigned long)(k.oturumSn / 60));
}

void oturumKaydet(bool tamamlandi) {
  kurtarmaSil();                 // oturum bitti, kesinti kaydina gerek yok
  if (d.oturumSn < 60) return;   // 1 dk'dan kisa denemeleri kaydetme
  OturumKaydi k;
  k.sureSn = d.oturumSn;
  k.tamamlandi = tamamlandi;
  k.ortIsik = isikSayac ? isikToplam / isikSayac : 0;
  k.ortSicaklik = sicakSayac ? sicakToplam / sicakSayac : NAN;
  k.gurultuOlay = oturumGurultu;
  k.baslangic = oturumBaslangic;
  xQueueSend(oturumKuyrugu, &k, 0);
  oturumuSdyeYaz(k.sureSn, k.tamamlandi, k.ortIsik, k.ortSicaklik, k.gurultuOlay, k.baslangic);
  d.bugunOturum++;
}

void calismaBaslat() {
  d.mod = CALISMA;
  d.hedefSn = ayar.calismaDk * 60;
  d.kalanSn = d.hedefSn;
  d.oturumSn = 0;
  d.manuelDuraklatma = false;
  oturumIstatistikSifirla();
  bipCal(BIP_CIFT);
  mesajGoster("Iyi calismalar!");
}

void duraklat(bool manuel) {
  d.mod = DURAKLADI;
  d.manuelDuraklatma = manuel;
  duraklamaBasi = millis();
  bipCal(BIP_KISA);
  mesajGoster(manuel ? "Duraklatildi" : "Masada yoksun");
}

void devamEt() {
  d.mod = CALISMA;
  d.manuelDuraklatma = false;
  bipCal(BIP_KISA);
  mesajGoster("Devam ediliyor");
}

void molaBaslat(bool tamamlandi) {
  oturumKaydet(tamamlandi);
  d.mod = MOLA;
  d.hedefSn = ayar.molaDk * 60;
  d.kalanSn = d.hedefSn;
  d.oturumSn = 0;
  d.bugunMola++;
  sonMolaHatirlatma = millis();
  bipCal(BIP_MOLA);
  mesajGoster("MOLA ZAMANI!", 6000);
}

void beklemeyeDon() {
  d.mod = BEKLEME;
  d.hedefSn = ayar.calismaDk * 60;
  d.kalanSn = d.hedefSn;
  d.oturumSn = 0;
  d.manuelDuraklatma = false;
}

void sifirla() {
  if (d.mod == CALISMA || d.mod == DURAKLADI) oturumKaydet(false);
  beklemeyeDon();
  otoKilit = true;
  bipCal(BIP_BITTI);
  mesajGoster("Sifirlandi");
}

void kisaDokunma() {
  switch (d.mod) {
    case BEKLEME:   calismaBaslat(); break;
    case CALISMA:   duraklat(true);  break;
    case DURAKLADI: devamEt();       break;
    case MOLA:      beklemeyeDon(); otoKilit = d.masada; bipCal(BIP_KISA); mesajGoster("Mola atlandi"); break;
  }
}

// Kurtarilan oturumu geri yukle: masaya oturunca kendiliginden devam eder
void kurtarmaDevam() {
  KurtarmaKaydi &k = bekleyenKurtarma;
  kurtarmaBekliyor = false;
  d.mod = DURAKLADI;
  d.manuelDuraklatma = false;
  d.kalanSn = k.kalanSn; d.hedefSn = k.hedefSn; d.oturumSn = k.oturumSn;
  isikToplam = k.isikToplam; isikSayac = k.isikSayac;
  sicakToplam = k.sicakToplam; sicakSayac = k.sicakSayac;
  oturumGurultu = k.oturumGurultu;
  oturumBaslangic = (time_t)k.oturumBaslangic;
  duraklamaBasi = millis();
  kurtarmaYaz();
  bipCal(BIP_CIFT, true);
  mesajGoster("Kaldigin yerden", 5000);
  Serial.println("[Kurtarma] Oturum geri yuklendi");
}

// Devam edilmezse yarim oturum kaybolmasin: gecmise "yarida kaldi" yaz
void kurtarmaVazgec() {
  KurtarmaKaydi &k = bekleyenKurtarma;
  kurtarmaBekliyor = false;
  d.oturumSn = k.oturumSn;
  isikToplam = k.isikToplam; isikSayac = k.isikSayac;
  sicakToplam = k.sicakToplam; sicakSayac = k.sicakSayac;
  oturumGurultu = k.oturumGurultu;
  oturumBaslangic = (time_t)k.oturumBaslangic;
  oturumKaydet(false);           // hafizadaki kaydi da siler
  beklemeyeDon();
  mesajGoster("Oturum kaydedildi");
  Serial.println("[Kurtarma] Devam edilmedi, oturum gecmise yazildi");
}

// Her saniye: calisirken hafizadaki kaydi taze tut, soru suresi dolduysa vazgec
void kurtarmaGuncelle() {
  if (kurtarmaBekliyor) {
    if ((long)(millis() - kurtarmaBitis) >= 0) kurtarmaVazgec();
    return;
  }
  if (d.mod == CALISMA || d.mod == DURAKLADI) {
    if (!kurtarmaKayitli || d.mod != kurtarmaSonMod || ++kurtarmaSayac >= KURTARMA_YAZ_SN) kurtarmaYaz();
  } else {
    kurtarmaSil();
  }
}

void sistemiKapat(unsigned long simdi);   // asagida tanimli

void komutUygula(const char *k) {
  Serial.printf("[Komut] %s\n", k);
  if (kurtarmaBekliyor) {
    // Ekranda "Devam?" sorusu varken: baslat/devam -> devam et, diger komutlar -> vazgec
    if (!strcmp(k, "baslat") || !strcmp(k, "devam")) { kurtarmaDevam(); return; }
    kurtarmaVazgec();
    if (!strcmp(k, "sifirla")) return;
  }
  if      (!strcmp(k, "baslat"))   { if (d.mod == BEKLEME) calismaBaslat(); else if (d.mod == DURAKLADI) devamEt(); }
  else if (!strcmp(k, "duraklat")) { if (d.mod == CALISMA) duraklat(true); }
  else if (!strcmp(k, "devam"))    { if (d.mod == DURAKLADI) devamEt(); }
  else if (!strcmp(k, "mola"))     { if (d.mod != MOLA) molaBaslat(false); }
  else if (!strcmp(k, "atla"))     { if (d.mod == MOLA) { beklemeyeDon(); otoKilit = d.masada; mesajGoster("Mola atlandi"); } }
  else if (!strcmp(k, "sifirla"))  { sifirla(); }
  else if (!strcmp(k, "bip"))      { bipCal(BIP_CIFT, true); mesajGoster("Merhaba :)"); }
  else if (!strcmp(k, "kapat"))    { sistemiKapat(millis()); }
}

// Her saniye cagrilir
void saniyeTik() {
  unsigned long simdi = millis();

  switch (d.mod) {
    case BEKLEME:
      if (ayar.otoBaslat && !otoKilit && !kurtarmaBekliyor && d.masada &&
          simdi - masadaOldugundan >= OTO_BASLAT_SN * 1000UL) {
        calismaBaslat();
      }
      break;

    case CALISMA:
      if (d.masada) {
        if (d.kalanSn > 0) d.kalanSn--;
        d.oturumSn++;
        d.bugunCalismaSn++;
        isikToplam += d.isikYuzde; isikSayac++;
        if (!isnan(d.sicaklik)) { sicakToplam += d.sicaklik; sicakSayac++; }
        if (d.kalanSn == 0) molaBaslat(true);
      } else if (simdi - masadanKalkti >= UZAKLASMA_SN * 1000UL) {
        duraklat(false);
      }
      break;

    case DURAKLADI:
      if (!d.manuelDuraklatma && d.masada) devamEt();
      else if (simdi - duraklamaBasi >= DURAKLAMA_ZAMAN_ASIMI_DK * 60000UL) {
        oturumKaydet(false);
        beklemeyeDon();
        mesajGoster("Oturum bitti");
      }
      break;

    case MOLA:
      if (d.kalanSn > 0) d.kalanSn--;
      if (d.kalanSn == 0) {
        beklemeyeDon();
        otoKilit = false;
        bipCal(BIP_BITTI);
        mesajGoster("Mola bitti!", 5000);
      } else if (d.masada && simdi - sonMolaHatirlatma >= 60000UL) {
        sonMolaHatirlatma = simdi;
        bipCal(BIP_HATIR);
        mesajGoster("Kalk, esnes :)");
      }
      break;
  }

  // Tarih / gun degisimi (NTP saati geldiyse)
  struct tm t;
  if (getLocalTime(&t, 0)) {
    char bugun[11];
    strftime(bugun, sizeof(bugun), "%Y-%m-%d", &t);
    if (d.tarih[0] && strcmp(bugun, d.tarih) != 0) {   // gece yarisi gecti
      d.bugunCalismaSn = 0; d.bugunMola = 0; d.bugunOturum = 0;
      d.gunYuklendi = false;
    }
    strcpy(d.tarih, bugun);
  }

  kurtarmaGuncelle();

  // Dakikalik ozet (SD + Firebase grafikleri)
  if (d.masada) dkMasadaSn++;
  dkIsikToplam += d.isikYuzde;
  if (++dkSaniye >= 60) {
    dakikaOzeti();
    dkSaniye = 0; dkMasadaSn = 0; dkIsikToplam = 0; dkGurultu = 0;
  }
}
