// SmartDesk - SD -> Firebase senkronu icin bilgisayarda calisan testler.
// Derle ve calistir:  g++ -std=c++17 -Wall -Werror -I SmartDesk tests/senk_test.cpp -o senk_test && ./senk_test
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

static void oturumTestleri() {
  OturumKaydi k = {1500, true, 63, 24.5f, 7, 1766300000, 1766301800, 123456};
  char satir[128];
  oturumSatiriYaz(satir, sizeof(satir), k);
  BEKLE(!strcmp(satir, "O1;1500;1;63;24.5;7;1766300000;1766301800"));
  OturumKaydi c = {};
  BEKLE(oturumSatiriniCoz(satir, c));
  BEKLE(c.sureSn == 1500 && c.tamamlandi && c.ortIsik == 63 && fabsf(c.ortSicaklik - 24.5f) < 0.01f);
  BEKLE(c.gurultuOlay == 7 && c.baslangic == 1766300000 && c.bitis == 1766301800 && c.bitisMillis == 0);

  // Sicaklik olculemediyse null, saat bilinmiyorsa 0
  OturumKaydi n = {600, false, 0, NAN, 0, 0, 0, 0};
  oturumSatiriYaz(satir, sizeof(satir), n);
  BEKLE(!strcmp(satir, "O1;600;0;0;null;0;0;0"));
  BEKLE(oturumSatiriniCoz(satir, c) && isnan(c.ortSicaklik) && !c.tamamlandi && c.bitis == 0);

  // Bozuk satirlar (yarim yazilmis, eksik/fazla alan, yanlis bicim) reddedilir
  for (const char *b : {"", "O1;1500;1;63;24.5;7;1766300000", "O1;1500;1;63;24.5;7;1766300000;1766301800;9",
                        "O2;1500;1;63;24.5;7;1766300000;1766301800", "O1;15..0;1;63;24.5;7;0;0",
                        "O1;1500;2;63;24.5;7;0;0", "O1;-5;1;63;24.5;7;0;0", "O1;1500;1;63;24.5;7;0;-1",
                        "O1;null;1;63;24.5;7;0;0", "tarih;baslangic", "O1;1500;1;63;24.5;7;0;0;"})
    BEKLE(!oturumSatiriniCoz(b, c));
}

static void bitisTestleri() {
  // Raporlanan durum: 14:00'te biten oturum, internet 18:00'de gelince 14:00 olarak gitmeli
  const time_t saat14 = 1766314800;            // herhangi bir an
  OturumKaydi k = {1500, true, 50, NAN, 0, saat14 - 1500, saat14, 1000};
  BEKLE(bitisZamani(k, saat14 + 4 * 3600, 1000 + 4 * 3600 * 1000u) == saat14);
  // Bitis aninda saat bilinmiyordu; saat sonradan geldi (ayni acilis): millis farkindan hesaplanir
  OturumKaydi s = {1500, true, 50, NAN, 0, 0, 0, 5000};
  BEKLE(bitisZamani(s, saat14 + 4 * 3600, 5000 + 4 * 3600 * 1000u) == saat14);
  // Saat hala bilinmiyor ya da kart yeniden basladi (millis geride / SD'den okundu): bilinmez
  BEKLE(bitisZamani(s, 1000, 9000) == 0);
  BEKLE(bitisZamani(s, saat14, 100) == 0);
  s.bitisMillis = 0;
  BEKLE(bitisZamani(s, saat14, 9000) == 0);
}

static GunKaydi gun(const char *t, uint32_t c, uint16_t m, uint16_t o, uint32_t tc = 0, uint16_t tm = 0, uint16_t to = 0) {
  GunKaydi k = {};
  strcpy(k.tarih, t);
  k.calismaSn = c; k.mola = m; k.oturum = o; k.tabanSn = tc; k.tabanMola = tm; k.tabanOturum = to;
  return k;
}

static void gunTestleri() {
  { // internetsiz acilis: yerelde 600 sn, bulutta 1000 sn -> ikisi toplanir
    GunKaydi k = gun("2026-12-23", 600, 1, 1);
    gunBulutlaBirlestir(k, 1000, 2, 3);
    BEKLE(k.calismaSn == 1600 && k.mola == 3 && k.oturum == 4);
    gunBulutlaBirlestir(k, 1000, 2, 3);          // gonderilemeden kesildi: bulut eski
    BEKLE(k.calismaSn == 1600 && k.mola == 3 && k.oturum == 4);
    gunBulutlaBirlestir(k, 1600, 3, 4);          // gonderildi ama kayit silinmeden kesildi
    BEKLE(k.calismaSn == 1600 && k.mola == 3 && k.oturum == 4);
  }
  { // toplam 1000 iken internet koptu, 1600'e geldi, kart yeniden basladi, 60 sn daha calisildi
    GunKaydi k = gun("2026-12-23", 1660, 0, 0, 1600);
    gunBulutlaBirlestir(k, 1000, 0, 0);
    BEKLE(k.calismaSn == 1660);
  }
  { // hafizadaki kayit buluttan biraz eski (dakikada bir yazilir): buluttaki fark eklenir
    GunKaydi k = gun("2026-12-23", 1610, 0, 0, 1600);
    gunBulutlaBirlestir(k, 1650, 0, 0);
    BEKLE(k.calismaSn == 1660);
  }
  GunKuyrugu q = {};
  gunEkle(q, gun("", 5, 0, 0)); gunEkle(q, gun("2026-12-20", 0, 0, 0));
  BEKLE(q.adet == 0);                            // tarihsiz ve bos gun girmez
  gunEkle(q, gun("2026-12-20", 100, 1, 1, 40));
  gunEkle(q, gun("2026-12-20", 100, 1, 1, 40));  // ayni kayit iki kez sayilmaz
  BEKLE(q.adet == 1 && q.gun[0].calismaSn == 100);
  gunEkle(q, gun("2026-12-20", 0, 0, 1));        // kesintiden kalan oturum o gune eklenir
  BEKLE(q.adet == 1 && q.gun[0].oturum == 2);
  gunBulutlaBirlestir(q.gun[0], 40, 0, 0);
  BEKLE(q.gun[0].calismaSn == 100 && q.gun[0].oturum == 2);
  { // dun internetsiz 1600'e geldi (bulutta 1000), bugun dunden yarim kalan oturum eklendi
    GunKuyrugu w = {};
    gunEkle(w, gun("2026-12-22", 1600, 2, 1, 1600, 2, 1));
    gunEkle(w, gun("2026-12-22", 0, 0, 1));
    gunBulutlaBirlestir(w.gun[0], 1000, 1, 1);
    BEKLE(w.adet == 1 && w.gun[0].calismaSn == 1600 && w.gun[0].mola == 2 && w.gun[0].oturum == 2);
  }
  GunKaydi c = {};
  BEKLE(!gunCikar(q, "2026-12-19", &c) && gunCikar(q, "2026-12-20", &c) && c.calismaSn == 100 && q.adet == 0);
  char t[12];
  for (int i = 1; i <= 16; i++) { snprintf(t, sizeof(t), "2026-11-%02d", i); gunEkle(q, gun(t, i, 0, 0)); }
  BEKLE(q.adet == GUN_KUYRUK && !strcmp(q.gun[0].tarih, "2026-11-03") && !strcmp(q.gun[13].tarih, "2026-11-16"));
}

int main() {
  gunTestleri();
  oturumTestleri();
  bitisTestleri();
  sayiTestleri();
  desenTestleri();
  paketTestleri();
  if (hata) { printf("%d test basarisiz\n", hata); return 1; }
  printf("Tum senk testleri gecti\n");
  return 0;
}
