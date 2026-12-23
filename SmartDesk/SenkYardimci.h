// SmartDesk - SD -> Firebase senkronunun Arduino'dan bagimsiz parcalari.
// Arduino'ya bagli olmadigi icin bilgisayarda da test edilir: tests/senk_test.cpp
#pragma once
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

// Firebase'in kabul edecegi bir JSON sayisi mi? -?(0|[1-9][0-9]*)(\.[0-9]+)?
// "26..3", "1.", ".5", "-", "05", "1-2" gibi metinler reddedilir.
inline bool sayiMetniUygun(const char *s) {
  if (!s) return false;
  if (!strcmp(s, "null")) return true;
  if (strlen(s) > 15) return false;              // makul olcum degerleri bu kadar uzun olmaz
  if (*s == '-') s++;
  if (*s < '0' || *s > '9') return false;
  if (*s == '0' && s[1] >= '0' && s[1] <= '9') return false;   // basta sifir: JSON'da gecersiz
  while (*s >= '0' && *s <= '9') s++;
  if (*s == '.') {
    s++;
    if (*s < '0' || *s > '9') return false;
    while (*s >= '0' && *s <= '9') s++;
  }
  return *s == 0;
}

// desende '0' = rakam, diger karakterler aynen olmali ("0000-00-00", "00:00")
inline bool desenMetniUygun(const char *s, const char *desen) {
  if (!s || strlen(s) != strlen(desen)) return false;
  for (size_t i = 0; desen[i]; i++)
    if (desen[i] == '0' ? (s[i] < '0' || s[i] > '9') : s[i] != desen[i]) return false;
  return true;
}

// Bir paketi yukler. Firebase paketi 400 ile reddederse (tek bir bozuk kayit
// butun paketi bozar) kayitlar tek tek denenir: yalniz kendisi reddedilen kayit
// atlanir, saglam olanlar yine yuklenir.
//   gonderPaket()  -> butun paketin HTTP kodu
//   gonderTek(i)   -> i. kaydin HTTP kodu
// Doner: bastan itibaren kesintisiz "islenmis" (yuklenmis ya da kalici reddedilmis)
// kayit sayisi. adet'ten kucukse ag sorunu var demektir; senk isareti yalniz
// o kayda kadar ilerletilir, kalanlar sonra yeniden denenir.
template <typename Paket, typename Tek>
int paketiYukle(int adet, Paket gonderPaket, Tek gonderTek, int &reddedilen) {
  reddedilen = 0;
  if (adet <= 0) return 0;
  int kod = gonderPaket();
  if (kod == 200) return adet;
  if (kod != 400) return 0;                      // ag / jeton sorunu: hicbiri islenmedi
  for (int i = 0; i < adet; i++) {
    int k = gonderTek(i);
    if (k == 400) reddedilen++;                  // bu kayit gercekten bozuk: atla
    else if (k != 200) return i;                 // ag koptu: buradan sonra tekrar dene
  }
  return adet;
}

// ------------------------------------------------------------------
//  Biten calisma oturumu
// ------------------------------------------------------------------
struct OturumKaydi {
  uint32_t sureSn;
  bool     tamamlandi;
  int      ortIsik;
  float    ortSicaklik;   // NAN = olculemedi
  int      gurultuOlay;
  time_t   baslangic;     // 0 = bilinmiyor
  time_t   bitis;         // oturumun gercekten bittigi an; 0 = o an saat bilinmiyordu
  uint32_t bitisMillis;   // bitis anindaki millis(); ayni acilista saat sonradan gelirse bitis buradan bulunur
};

// Saat bilinmiyorken biten oturumun bitisini, saat sonradan gelince geriye dogru hesaplar.
// (Yalniz ayni acilista: kart yeniden baslarsa millis() sifirlanir, o zaman 0 doner.)
inline time_t bitisZamani(const OturumKaydi &k, time_t simdi, uint32_t simdiMillis) {
  if (k.bitis) return k.bitis;
  if (!k.bitisMillis || simdi < 1700000000 || simdiMillis < k.bitisMillis) return 0;
  return simdi - (time_t)((simdiMillis - k.bitisMillis) / 1000);
}

// SD'deki bekleyen oturum satiri (/log/oturum_kuyruk.csv). Excel icin degil, kartin kendisi icin:
//   O1;sureSn;tamamlandi(0/1);ortIsik;ortSicaklik|null;gurultu;baslangic;bitis
inline int oturumSatiriYaz(char *hedef, size_t boy, const OturumKaydi &k) {
  char sicak[16];
  if (isnan(k.ortSicaklik)) strcpy(sicak, "null");
  else snprintf(sicak, sizeof(sicak), "%.1f", k.ortSicaklik);
  return snprintf(hedef, boy, "O1;%lu;%d;%d;%s;%d;%lld;%lld", (unsigned long)k.sureSn, k.tamamlandi ? 1 : 0,
                  k.ortIsik, sicak, k.gurultuOlay, (long long)k.baslangic, (long long)k.bitis);
}

inline bool oturumSatiriniCoz(const char *satir, OturumKaydi &k) {
  char tampon[128];
  if (!satir || strlen(satir) >= sizeof(tampon)) return false;
  strcpy(tampon, satir);
  char *p[8];
  int n = 0;
  char *bas = tampon;
  for (char *c = tampon;; c++) {
    if (*c == ';' || *c == 0) {
      bool son = (*c == 0);
      *c = 0;
      if (n == 8) return false;          // fazla alan
      p[n++] = bas;
      bas = c + 1;
      if (son) break;
    }
  }
  if (n != 8 || strcmp(p[0], "O1")) return false;
  for (int i = 1; i < 8; i++) if (!sayiMetniUygun(p[i])) return false;
  if (!strcmp(p[1], "null") || !strcmp(p[3], "null") || !strcmp(p[5], "null") ||
      !strcmp(p[6], "null") || !strcmp(p[7], "null")) return false;
  if (strcmp(p[2], "0") && strcmp(p[2], "1")) return false;
  if (p[1][0] == '-' || p[6][0] == '-' || p[7][0] == '-') return false;
  k.sureSn      = strtoul(p[1], nullptr, 10);
  k.tamamlandi  = p[2][0] == '1';
  k.ortIsik     = atoi(p[3]);
  k.ortSicaklik = strcmp(p[4], "null") ? (float)atof(p[4]) : NAN;
  k.gurultuOlay = atoi(p[5]);
  k.baslangic   = (time_t)strtoll(p[6], nullptr, 10);
  k.bitis       = (time_t)strtoll(p[7], nullptr, 10);
  k.bitisMillis = 0;                     // SD'den okunan: baska bir acilistan olabilir
  return true;
}

// ------------------------------------------------------------------
//  Gunun toplami (gunluk/YYYY-MM-DD): internet yokken ve yeniden baslarken kaybolmasin
//
//  toplam : masanin bildigi deger (LCD'de gorunen)
//  taban  : toplamin, bulutta zaten olabilecek kismi. Bulut okununca yalniz tabani asan
//           bulut degeri eklenir; boylece ayni sure iki kez sayilmaz.
// ------------------------------------------------------------------
struct GunKaydi {
  char     tarih[12];          // YYYY-MM-DD, bos = kayit yok
  uint32_t calismaSn, tabanSn;
  uint16_t mola, oturum;
  uint16_t tabanMola, tabanOturum;
};

template <typename T> inline T gunDegeriBirlestir(T toplam, T taban, T bulut) {
  return bulut > taban ? (T)(toplam + (bulut - taban)) : toplam;
}

// Buluttaki degeri kat. Sonuc kesin toplamdir: tekrar cagrilirsa (or. gonderirken elektrik
// kesildi) deger degismez.
inline void gunBulutlaBirlestir(GunKaydi &k, uint32_t calismaSn, uint16_t mola, uint16_t oturum) {
  k.calismaSn = gunDegeriBirlestir(k.calismaSn, k.tabanSn, calismaSn);
  k.mola      = gunDegeriBirlestir(k.mola, k.tabanMola, mola);
  k.oturum    = gunDegeriBirlestir(k.oturum, k.tabanOturum, oturum);
  k.tabanSn = k.calismaSn; k.tabanMola = k.mola; k.tabanOturum = k.oturum;
}

// Buluta gonderilmeyi bekleyen gecmis gunler (en eskisi basta)
#define GUN_KUYRUK 14
struct GunKuyrugu {
  uint32_t adet;
  GunKaydi gun[GUN_KUYRUK];
};

inline int gunBul(const GunKuyrugu &q, const char *tarih) {
  for (uint32_t i = 0; i < q.adet; i++) if (!strcmp(q.gun[i].tarih, tarih)) return (int)i;
  return -1;
}

inline bool gunCikar(GunKuyrugu &q, const char *tarih, GunKaydi *cikan = nullptr) {
  int i = gunBul(q, tarih);
  if (i < 0) return false;
  if (cikan) *cikan = q.gun[i];
  for (uint32_t j = i; j + 1 < q.adet; j++) q.gun[j] = q.gun[j + 1];
  q.adet--;
  return true;
}

// Ayni gun zaten varsa yeni kaydin buluta gitmemis kismi ustune eklenir. Yer yoksa en eski gun birakilir.
inline void gunEkle(GunKuyrugu &q, const GunKaydi &yeni) {
  if (!yeni.tarih[0] || (!yeni.calismaSn && !yeni.mola && !yeni.oturum)) return;
  int i = gunBul(q, yeni.tarih);
  if (i >= 0) {
    GunKaydi &e = q.gun[i];
    if (!memcmp(&e, &yeni, sizeof(e))) return;        // ayni kayit ikinci kez geldi
    e.calismaSn += yeni.calismaSn - yeni.tabanSn;     // taban degismez: eldeki toplam kaybolmaz
    e.mola      += yeni.mola - yeni.tabanMola;
    e.oturum    += yeni.oturum - yeni.tabanOturum;
    return;
  }
  if (q.adet >= GUN_KUYRUK) {
    for (uint32_t j = 0; j + 1 < q.adet; j++) q.gun[j] = q.gun[j + 1];
    q.adet--;
  }
  q.gun[q.adet++] = yeni;
}
