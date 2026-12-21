// SmartDesk - SD -> Firebase senkronunun Arduino'dan bagimsiz parcalari.
// Arduino'ya bagli olmadigi icin bilgisayarda da test edilir: test/senk_test.cpp
#pragma once
#include <string.h>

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
