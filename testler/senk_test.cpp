// SmartDesk - SD -> Firebase senkronu icin bilgisayarda calisan testler.
// Derle ve calistir:  g++ -std=c++17 -Wall -Werror -I SmartDesk testler/senk_test.cpp -o senk_test && ./senk_test
#include "SenkYardimci.h"
#include <cstdio>
#include <vector>

static int hata = 0;
#define BEKLE(kosul) do { if (!(kosul)) { printf("HATA %s:%d  %s\n", __FILE__, __LINE__, #kosul); hata++; } } while (0)

static void sayiTestleri() {
  for (const char *s : {"0", "7", "26.3", "-4", "-0.5", "100", "1234567", "null", "65535"})
    BEKLE(sayiMetniUygun(s));
  for (const char *s : {"", "-", ".", "26..3", "1.", ".5", "05", "-05", "1-2", "1.2.3", "--1",
                        "1e5", "nan", "inf", " 1", "1 ", "+1", "1,5", "1234567890123456", "nul"})
    BEKLE(!sayiMetniUygun(s));
  BEKLE(!sayiMetniUygun(nullptr));
}

static void desenTestleri() {
  BEKLE(desenMetniUygun("2026-12-21", "0000-00-00"));
  BEKLE(desenMetniUygun("09:05", "00:00"));
  BEKLE(!desenMetniUygun("2026-12-2", "0000-00-00"));
  BEKLE(!desenMetniUygun("2026/12/21", "0000-00-00"));
  BEKLE(!desenMetniUygun("9:05", "00:00"));
  BEKLE(!desenMetniUygun("0a:05", "00:00"));
}

// Sahte Firebase: bozuk kayitlar paketi 400 ile reddeder, ag belirli bir istekten sonra kopabilir
struct SahteBulut {
  std::vector<bool> bozuk;
  int agKopmaIstegi = -1;      // bu siradaki istekten itibaren -1 (ag yok)
  int istek = 0;
  std::vector<int> yuklenen;
  int sonraki() { int n = istek++; return (agKopmaIstegi >= 0 && n >= agKopmaIstegi) ? -1 : 0; }
  int paket() {
    if (sonraki() < 0) return -1;
    for (bool b : bozuk) if (b) return 400;
    for (size_t i = 0; i < bozuk.size(); i++) yuklenen.push_back((int)i);
    return 200;
  }
  int tek(int i) {
    if (sonraki() < 0) return -1;
    if (bozuk[i]) return 400;
    yuklenen.push_back(i);
    return 200;
  }
};

static int yukle(SahteBulut &b, int &reddedilen) {
  return paketiYukle((int)b.bozuk.size(), [&]() { return b.paket(); }, [&](int i) { return b.tek(i); }, reddedilen);
}

static void paketTestleri() {
  int red;
  { // hepsi saglam: tek istekte biter
    SahteBulut b; b.bozuk.assign(30, false);
    BEKLE(yukle(b, red) == 30); BEKLE(red == 0); BEKLE(b.yuklenen.size() == 30); BEKLE(b.istek == 1);
  }
  { // raporlanan durum: 30'luk pakette tek bozuk kayit -> saglam 29 kayit kaybolmamali
    SahteBulut b; b.bozuk.assign(30, false); b.bozuk[12] = true;
    BEKLE(yukle(b, red) == 30); BEKLE(red == 1); BEKLE(b.yuklenen.size() == 29);
    for (int i : b.yuklenen) BEKLE(i != 12);
  }
  { // paket gonderilirken ag yok: hicbiri islenmez, isaret ilerlemez
    SahteBulut b; b.bozuk.assign(30, false); b.agKopmaIstegi = 0;
    BEKLE(yukle(b, red) == 0); BEKLE(b.yuklenen.empty());
  }
  { // tek tek gonderirken ag koparsa: yalniz o ana kadar islenenler sayilir
    SahteBulut b; b.bozuk.assign(10, false); b.bozuk[0] = true; b.agKopmaIstegi = 5;  // paket + 4 tek istek
    int islenen = yukle(b, red);
    BEKLE(islenen == 4); BEKLE(red == 1); BEKLE(b.yuklenen.size() == 3);
  }
  { // jeton / kural sorunu (401) bozuk kayit sayilmaz
    int r2; int n = paketiYukle(5, []() { return 401; }, [](int) { return 200; }, r2);
    BEKLE(n == 0); BEKLE(r2 == 0);
  }
  { // bos paket
    int r2; BEKLE(paketiYukle(0, []() { return 200; }, [](int) { return 200; }, r2) == 0);
  }
}

int main() {
  sayiTestleri();
  desenTestleri();
  paketTestleri();
  if (hata) { printf("%d test basarisiz\n", hata); return 1; }
  printf("Tum senk testleri gecti\n");
  return 0;
}
