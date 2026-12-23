// SmartDesk - Calisma / mola / duraklatma mantigi, kesinti kurtarma, komutlar
#pragma once
#include "GunToplami.h"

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
//  Elektrik kesintisi kurtarma: calisirken oturum her 15 sn'de SD karta
//  yazilir, oturum bitince silinir. Iki dosya sirayla kullanilir: elektrik
//  tam yazarken kesilirse o dosya bozulur, bir onceki kayit saglam kalir.
//  SD kart yoksa ya da yazilamazsa kartin kalici hafizasi (NVS) kullanilir.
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
  int64_t  yazilma;    // bu kaydin yazildigi an (0 = saat bilinmiyordu): kesintinin zamani
  uint32_t sira;       // her yazmada artar: en buyuk olan en yeni kayit
  uint32_t kontrol;    // yarim yazilmis kaydi ayirt etmek icin
};
const char *KURTARMA_DOSYA[2] = { "/log/kesinti_a.bin", "/log/kesinti_b.bin" };
KurtarmaKaydi bekleyenKurtarma;
bool kurtarmaBekliyor = false;     // acilista "Devam?" sorusu ekranda
unsigned long kurtarmaBitis = 0;
bool kurtarmaKayitli = false;      // bu oturumun kaydi var
bool kurtarmaSdde = false;         // SD kartta silinecek kayit var
bool kurtarmaNvsde = false;        // kalici hafizada silinecek kayit var
uint32_t kurtarmaSira = 0;
uint8_t kurtarmaSayac = 0;
uint8_t kurtarmaSonMod = 255;

uint32_t kurtarmaKontrol(const KurtarmaKaydi &k) {
  uint32_t h = 2166136261UL;       // FNV-1a
  const uint8_t *b = (const uint8_t *)&k;
  for (size_t i = 0; i < offsetof(KurtarmaKaydi, kontrol); i++) h = (h ^ b[i]) * 16777619UL;
  return h;
}

bool kurtarmaGecerli(const KurtarmaKaydi &k) {
  return k.sihir == KURTARMA_SIHIR && k.kontrol == kurtarmaKontrol(k);
}

bool kurtarmaSdyeYaz(const KurtarmaKaydi &k) {
  if (!sdVar) return false;
  xSemaphoreTake(sdKilit, portMAX_DELAY);
  File f = SD_MMC.open(KURTARMA_DOSYA[k.sira % 2], FILE_WRITE);
  bool ok = (bool)f;
  if (ok) {
    ok = f.write((const uint8_t *)&k, sizeof(k)) == sizeof(k);
    f.close();
  }
  if (!ok) {
    Serial.println("[Kurtarma] SD'ye yazilamadi, kartin hafizasi kullanilacak");
    sdVar = false;
    SD_MMC.end();
  }
  xSemaphoreGive(sdKilit);
  return ok;
}

void kurtarmaYaz() {
  KurtarmaKaydi k;
  memset(&k, 0, sizeof(k));
  k.sihir = KURTARMA_SIHIR;
  k.mod = d.mod;
  k.manuel = d.manuelDuraklatma;
  k.kalanSn = d.kalanSn; k.hedefSn = d.hedefSn; k.oturumSn = d.oturumSn;
  k.isikToplam = isikToplam; k.isikSayac = isikSayac;
  k.sicakToplam = sicakToplam; k.sicakSayac = sicakSayac;
  k.oturumGurultu = oturumGurultu;
  k.oturumBaslangic = (int64_t)oturumBaslangic;
  time_t simdi = time(nullptr);
  k.yazilma = simdi > 1700000000 ? (int64_t)simdi : 0;
  k.sira = ++kurtarmaSira;
  k.kontrol = kurtarmaKontrol(k);

  if (kurtarmaSdyeYaz(k)) {
    kurtarmaSdde = true;
    if (kurtarmaNvsde) { hafiza.remove("oturum"); kurtarmaNvsde = false; }
  } else {
    hafiza.putBytes("oturum", &k, sizeof(k));
    kurtarmaNvsde = true;
  }
  kurtarmaKayitli = true;
  kurtarmaSonMod = d.mod;
  kurtarmaSayac = 0;
}

// Oturum yokken her saniye de cagrilir: SD cikarilmissa takilinca silinir
void kurtarmaSil() {
  if (kurtarmaNvsde) { hafiza.remove("oturum"); kurtarmaNvsde = false; }
  if (kurtarmaSdde && sdVar) {
    xSemaphoreTake(sdKilit, portMAX_DELAY);
    for (const char *yol : KURTARMA_DOSYA)
      if (SD_MMC.exists(yol)) SD_MMC.remove(yol);
    xSemaphoreGive(sdKilit);
    kurtarmaSdde = false;
  }
  kurtarmaKayitli = false;
  kurtarmaSonMod = 255;
}

// Kurulumda: yarim oturum var mi? SD'deki ve hafizadaki kayitlardan en yenisi alinir
void kurtarmaOku() {
  KurtarmaKaydi k, enYeni;
  bool bulundu = false;
  if (sdVar) {
    xSemaphoreTake(sdKilit, portMAX_DELAY);
    for (const char *yol : KURTARMA_DOSYA) {
      if (!SD_MMC.exists(yol)) continue;
      kurtarmaSdde = true;
      File f = SD_MMC.open(yol, FILE_READ);
      bool tam = f && f.size() == sizeof(k) && f.read((uint8_t *)&k, sizeof(k)) == sizeof(k);
      if (f) f.close();
      if (tam && kurtarmaGecerli(k) && (!bulundu || k.sira > enYeni.sira)) { enYeni = k; bulundu = true; }
    }
    xSemaphoreGive(sdKilit);
  }
  if (hafiza.isKey("oturum")) {
    kurtarmaNvsde = true;
    if (hafiza.getBytesLength("oturum") == sizeof(k) &&
        hafiza.getBytes("oturum", &k, sizeof(k)) == sizeof(k) &&
        kurtarmaGecerli(k) && (!bulundu || k.sira > enYeni.sira)) { enYeni = k; bulundu = true; }
  }
  if (!bulundu || enYeni.oturumSn < 60) { kurtarmaSil(); return; }   // yok, bozuk ya da cok kisa
  kurtarmaKayitli = true;
  kurtarmaSira = enYeni.sira;
  bekleyenKurtarma = enYeni;
  kurtarmaBekliyor = true;
  kurtarmaBitis = millis() + KURTARMA_SORU_MS;
  Serial.printf("[Kurtarma] Yarim kalan oturum bulundu: %lu dk. Devam icin dokun.\n",
                (unsigned long)(enYeni.oturumSn / 60));
}

// bitisAni: oturum simdi degil, daha once bittiyse (elektrik kesintisi) o an; 0 = simdi
void oturumKaydet(bool tamamlandi, time_t bitisAni = 0) {
  kurtarmaSil();                 // oturum bitti, kesinti kaydina gerek yok
  if (d.oturumSn < 60) return;   // 1 dk'dan kisa denemeleri kaydetme
  OturumKaydi k;
  k.sureSn = d.oturumSn;
  k.tamamlandi = tamamlandi;
  k.ortIsik = isikSayac ? isikToplam / isikSayac : 0;
  k.ortSicaklik = sicakSayac ? sicakToplam / sicakSayac : NAN;
  k.gurultuOlay = oturumGurultu;
  k.baslangic = oturumBaslangic;
  time_t simdi = time(nullptr);
  k.bitis = bitisAni ? bitisAni : (simdi > 1700000000 ? simdi : 0);   // gercek bitis ani (gonderim ani degil)
  k.bitisMillis = millis();
  oturumuSdyeYaz(k);
  oturumuBulutKuyruguna(k);
  oturumuGuneEkle(k.bitis);
}

void calismaBaslat() {
  d.mod = CALISMA;
  d.hedefSn = ayar.calismaDk * 60;
  d.kalanSn = d.hedefSn;
  d.oturumSn = 0;
  d.manuelDuraklatma = false;
  oturumIstatistikSifirla();
  bipCal(BIP_CIFT);
  mesajGoster(METIN("Iyi calismalar!", "Focus time!"));
}

void duraklat(bool manuel) {
  d.mod = DURAKLADI;
  d.manuelDuraklatma = manuel;
  duraklamaBasi = millis();
  bipCal(BIP_KISA);
  mesajGoster(manuel ? METIN("Duraklatildi", "Paused") : METIN("Masada yoksun", "Away from desk"));
}

void devamEt() {
  d.mod = CALISMA;
  d.manuelDuraklatma = false;
  bipCal(BIP_KISA);
  mesajGoster(METIN("Devam ediliyor", "Resuming"));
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
  mesajGoster(METIN("MOLA ZAMANI!", "BREAK TIME!"), 6000);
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
  mesajGoster(METIN("Sifirlandi", "Reset done"));
}

void kisaDokunma() {
  switch (d.mod) {
    case BEKLEME:   calismaBaslat(); break;
    case CALISMA:   duraklat(true);  break;
    case DURAKLADI: devamEt();       break;
    case MOLA:      beklemeyeDon(); otoKilit = d.masada; bipCal(BIP_KISA); mesajGoster(METIN("Mola atlandi", "Break skipped")); break;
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
  mesajGoster(METIN("Kaldigin yerden", "Picking up again"), 5000);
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
  oturumKaydet(false, (time_t)k.yazilma);   // bitis = kesinti ani; kesinti kaydini da siler
  beklemeyeDon();
  mesajGoster(METIN("Oturum kaydedildi", "Session saved"));
  Serial.println("[Kurtarma] Devam edilmedi, oturum gecmise yazildi");
}

// Her saniye: calisirken kesinti kaydini taze tut, soru suresi dolduysa vazgec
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
  else if (!strcmp(k, "atla"))     { if (d.mod == MOLA) { beklemeyeDon(); otoKilit = d.masada; mesajGoster(METIN("Mola atlandi", "Break skipped")); } }
  else if (!strcmp(k, "sifirla"))  { sifirla(); }
  else if (!strcmp(k, "bip"))      { bipCal(BIP_CIFT, true); mesajGoster(METIN("Merhaba :)", "Hello :)")); }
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
        mesajGoster(METIN("Oturum bitti", "Session over"));
      }
      break;

    case MOLA:
      if (d.kalanSn > 0) d.kalanSn--;
      if (d.kalanSn == 0) {
        beklemeyeDon();
        otoKilit = false;
        bipCal(BIP_BITTI);
        mesajGoster(METIN("Mola bitti!", "Break over!"), 5000);
      } else if (d.masada && simdi - sonMolaHatirlatma >= 60000UL) {
        sonMolaHatirlatma = simdi;
        bipCal(BIP_HATIR);
        mesajGoster(METIN("Kalk, esnes :)", "Stand & stretch"));
      }
      break;
  }

  // Tarih / gun degisimi (NTP saati geldiyse)
  struct tm t;
  if (getLocalTime(&t, 0)) {
    char bugun[11];
    strftime(bugun, sizeof(bugun), "%Y-%m-%d", &t);
    if (strcmp(bugun, d.tarih) != 0) gunDegisti(bugun);   // ilk tarih ya da gece yarisi
  }
  gunGuncelle();

  kurtarmaGuncelle();

  // Dakikalik ozet (SD + Firebase grafikleri)
  if (d.masada) dkMasadaSn++;
  dkIsikToplam += d.isikYuzde;
  if (++dkSaniye >= 60) {
    dakikaOzeti();
    dkSaniye = 0; dkMasadaSn = 0; dkIsikToplam = 0; dkGurultu = 0;
  }
}
