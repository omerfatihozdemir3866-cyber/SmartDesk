// =====================================================================
//  SmartDesk – Akıllı Çalışma Masası kutusu (Nebula Takımı)
//  OpenSCAD ile parametrik tasarım. Tüm ölçüler mm.
//
//  Hangi parçanın üretileceğini "parca" belirler:
//    "govde"   : ana kutu (tabanı yatağa gelecek şekilde, olduğu gibi bas)
//    "kapak"   : üst kapak (baskıya hazır: üst yüzü yatağa gelecek şekilde çevrilmiş)
//    "deneme"  : ön panelin ince bir dilimi + dokunmatik deneme karesi
//                (asıl kutudan önce ~1 saatte basılır, parçaların oturduğunu kontrol eder)
//    "carpisma": kontrol – parçaların gövdeyle kesişimi (boş çıkmalı)
//    "kesit"   : kapak-gövde birleşimini gösteren kesit görünümü
//    "montaj"  : önizleme – kutu + parçalar (renkli kutular), baskı için değil
//
//  Komut satırından:  openscad -o govde.stl -D 'parca="govde"' SmartDesk_kutu.scad
//
//  Koordinatlar (montaj görünümü): x = soldan sağa (önden bakınca),
//  y = önden arkaya, z = yukarı. Orijin = kutunun İÇ sol-ön-taban köşesi.
//  Ölçü kaynakları: ../README.md
// =====================================================================

parca = "montaj";
kapak_goster = true;   // montajda kapak görünsün mü

// ---------------- Genel ----------------
duvar   = 2.4;     // yan duvar kalınlığı
taban   = 2.4;     // taban kalınlığı
W = 110;           // iç genişlik  (x)
D = 72;            // iç derinlik  (y)
H = 88;            // iç yükseklik (z)
kose_r  = 4;       // dış köşe yuvarlaklığı
bosluk  = 0.3;     // geçme parçalarda genel boşluk (yazıcıya göre 0.2–0.4)

kapak_t = 3;       // kapak kalınlığı
dudak_h = 3;       // kapağın içe giren kenar dudağı yüksekliği
dudak_t = 1.6;
kolon   = 8;       // köşe vida kolonu (kare)
vida_pilot = 2.5;  // M3 sac vidası için kılavuz deliği (ısıl ek için 4.0 yap)
vida_gecis = 3.4;  // kapaktaki M3 geçiş deliği

$fn = 48;

// ---------------- LCD 16x2 + I2C (Waveshare LCD1602 çizimi) ----------------
lcd_x = 21.5; lcd_z = 48;            // kartın sol-alt köşesi (önden bakınca)
lcd_w = 80; lcd_h = 36;
lcd_cerceve = [72.2, 24.1];          // siyah çerçeve
lcd_cerceve_alt = 5.8;               // kart alt kenarından çerçeveye
lcd_gorus = [64.5, 14.5];            // görünen alan
lcd_pencere_pay = 0.75;              // pencere, görünen alandan her yana bu kadar büyük
lcd_destek = true;                   // baskı için kırılabilir kaburgalar (68 mm köprüyü 4 parçaya böler)
lcd_destek_n = 3; lcd_destek_t = 1.0; lcd_destek_bosluk = 0.2;   // kaburga sayısı, kalınlığı, üstteki hava payı (1 katman)
lcd_cerceve_h = 7.0;                 // ÇERÇEVENİN karttan yüksekliği  << deneme baskısıyla doğrula
lcd_delik = [[2.5,2.5],[77.5,2.5],[2.5,33.5],[77.5,33.5]];
lcd_pilot = 2.1;                     // M2.5 sac vidası

// ---------------- HC-SR04 ----------------
hc_x = 32; hc_z = 32;                // kart merkezi
hc_kart = [45, 20];
hc_goz_ara = 26;                     // iki gözün merkezleri arası
hc_goz_cap = 16.8;                   // göz Ø16 + pay
hc_ara = 4;                          // kart ile duvar arası (öndeki kristal için)

// ---------------- HC-SR501 PIR ----------------
pir_x = 82; pir_z = 32;              // kart / kubbe merkezi
pir_kart = [32.34, 24.03];
pir_kubbe_cap = 23.4;                // kubbe Ø23 + pay
pir_delik_ara = 28;
pir_ara = 2.0;                       // mercek eteği kalınlığı (kart ile duvar arası)

// ---------------- Yarım boy breadboard (400 delik, standart) ----------------
// Yazılar okunur, 1. sütun solda tutulunca: geçme ÇIKINTILARI solda ve önde,
// geçme YUVALARI sağda ve arkada. Sağ ve arka kenar durdurucuya dayanır.
bb = [82.5, 54.5, 8.5];              // gövde: uzunluk, genişlik, yükseklik (markaya göre 8.5–10)
bb_cikinti = 2.5;                    // kırlangıç çıkıntısı için pay
bb_x = kolon + 0.3;                  // köşe kolonlarının sağında (sol çıkıntı kolonların arasına uzanır)
bb_y = 6.3 + bb_cikinti;             // ön çıkıntı için yer
bb_ilk_delik = 4.4;                  // breadboard ucundan 1. sütun deliğinin merkezine
bb_pay = 0.5;                        // yuva boşluğu

// ---------------- Deneyap Kart v2 (resmî STEP/STL'den) ----------------
// Kart breadboard'un ortasındaki kanalın üstünde, b ve i sıralarında.
// İlk pini (USB tarafı) 4. sütuna takılır -> kart breadboard'dan sola taşar, USB-C sol duvara gelir.
dk_sutun = 4;
dk_ilk_pin = 18.21;                  // PCB'nin USB kenarından ilk pine
dk_boy = 63.5; dk_en = 25.4; dk_pcb = 1.6;
dk_x = bb_x + bb_ilk_delik + (dk_sutun-1)*2.54 - dk_ilk_pin;   // PCB'nin USB kenarı
dk_y = bb_y + bb[1]/2 - dk_en/2;
dk_ayak = bb[2] + 2.53;              // breadboard + pin başlığının plastiği
dk_usb_z = 3.34;                     // USB-C merkezi, kart altından yükseklik
dk_usb_delik = [12.5, 9];            // fiş gövdesi geçsin (breadboard yükseklik farkını da karşılar)
dk_usb_kaydir = 0.75;                // 8.5–10 mm breadboard'ların ikisine de uysun

// ---------------- DS1302 (arka duvar, çift taraflı köpük bantla) ----------------
ds_x = 72; ds_z = 24;                // kartın sol-alt köşesi (arka duvarda, dikey)
ds_kart = [23, 44];

// ---------------- Buzzer (arka duvar) ----------------
bz_x = 30; bz_z = 72; bz_cap = 12.4;

// ---------------- DHT11 (sağ duvar, havalandırmalı) ----------------
// DHT22 (AM2302) modülü: beyaz sensör 15,1 x 25 x 7,7 mm, siyah kart ~16 x 40 mm (üreticiye göre 37-40).
// Izgaralı yüzü duvara, sensör altta, pinler YUKARIDA durur. Mikrofon kartıyla çakışmasın diye öne (y=25) alındı.
dht_y = 25; dht_z = 8; dht_gen = 15.5;   // çitler arası = dht_gen + 1 = 16,5 (beyaz gövde 15,1)
dht_kart = [16, 40, 1.6]; dht_govde = [15.1, 25, 7.7];

// ---------------- Mikrofon KY-038 (sağ duvar) ----------------
mik_y = 50; mik_z = 64; mik_cap = 10.3;

// ---------------- Kapak üstündekiler ----------------
dok_x = 88; dok_y = 27; dok_kare = 24.8; dok_kalan = 1.0;   // TTP223B (mavi, 24x24), ön-sağ köşe, LCD'nin üstü
dok_delik = 12;                      // parmağın pede doğrudan değdiği delik (ped Ø11)
ldr_x = 55; ldr_y = 62; ldr_cap = 5.2;                     // ışık sensörü penceresi
yazi_derin = 1.0;                    // kapaktaki "SmartDesk" oyma derinliği

// =====================================================================
module yuvarlak_kutu(p, s, r) {        // p: köşe, s: boyut, z yönünde düz
    translate(p) hull() for (i=[r, s[0]-r], j=[r, s[1]-r])
        translate([i, j, 0]) cylinder(r=r, h=s[2]);
}

module yatay_silindir_y(x, z, r, y0, y1) {   // y ekseni boyunca silindir
    translate([x, y0, z]) rotate([-90,0,0]) cylinder(r=r, h=y1-y0);
}
module yatay_silindir_x(y, z, r, x0, x1) {   // x ekseni boyunca silindir
    translate([x0, y, z]) rotate([0,90,0]) cylinder(r=r, h=x1-x0);
}

// Vida ayağı ile duvar arasına dikey üçgen takviye (y: duvardan içeri, s=+1 yukarı / -1 aşağı).
// Dikey plaka olduğu için baskıda 45° ve daha dik kalır, destek istemez.
takviye_t = 1.2;
module ucgen_takviye(x, z, r, s, L, h) {
    zs = z + s*(r-0.5);
    hull() {
        translate([x-takviye_t/2, -0.1, zs]) cube([takviye_t, h+0.1, 0.01]);
        translate([x-takviye_t/2, -0.1, zs + s*(L+0.5)]) cube([takviye_t, 0.1, 0.01]);
    }
}

module kolonlar() {
    for (p = [[0,0],[W-kolon,0],[0,D-kolon],[W-kolon,D-kolon]])
        translate([p[0], p[1], 0]) cube([kolon, kolon, H]);
}
function kolon_merkez() = [[kolon/2,kolon/2],[W-kolon/2,kolon/2],[kolon/2,D-kolon/2],[W-kolon/2,D-kolon/2]];

// --------------------- Gövdeye eklenenler ---------------------
module ekler() {
    kolonlar();
    // LCD ayakları (ön duvardan içeri)
    for (d = lcd_delik) yatay_silindir_y(lcd_x+d[0], lcd_z+d[1], 2.4, -0.1, lcd_cerceve_h);
    // LCD ayak takviyeleri: alt ayaklar ↑↓, üst ayaklar yalnız ↓ (üstte kapağın dudağı var).
    // Plakalar x'te çerçevenin 0,8 mm dışında kalır; LCD kartına (y=7) değmez.
    for (d = lcd_delik) for (sy = (d[1] < 10 ? [-1, 1] : [-1]))
        ucgen_takviye(lcd_x+d[0], lcd_z+d[1], 2.4, sy, 4, 4);
    // HC-SR04: köşelerde 4 mesafe takozu
    for (i=[0,1], j=[0,1])
        translate([hc_x - hc_kart[0]/2 + i*(hc_kart[0]-3), -0.1, hc_z - hc_kart[1]/2 + j*(hc_kart[1]-3)])
            cube([3, hc_ara+0.1, 3]);
    // PIR ayakları
    for (s=[-1,1]) yatay_silindir_y(pir_x + s*pir_delik_ara/2, pir_z, 2, -0.1, pir_ara);
    for (s=[-1,1], sy=[-1,1]) ucgen_takviye(pir_x + s*pir_delik_ara/2, pir_z, 2, sy, 2.5, pir_ara-0.2);
    // Breadboard yuvası: sağ ve arka (yuvalı, düz) kenarlarda durdurucu; sol ve ön çıkıntılara açık
    translate([bb_x+bb[0]+bb_pay, bb_y+6, -0.1]) cube([2, bb[1]-6+bb_pay+1.6, 5.1]);
    translate([bb_x+12, bb_y+bb[1]+bb_pay, -0.1]) cube([bb[0]-12+bb_pay, 1.6, 5.1]);
    // DS1302 yuvası: alt raf (45° destekli) + iki yan çit
    translate([ds_x-0.6, D, ds_z]) rotate([90,0,90]) linear_extrude(ds_kart[0]+1.2)
        polygon([[0,0],[-5,0],[0,-5]]);
    for (s = [ds_x-0.6-2, ds_x+ds_kart[0]+0.6])
        translate([s, D-5, ds_z-0.1]) cube([2, 5.1, 32]);
    // Buzzer kovanı
    yatay_silindir_y(bz_x, bz_z, bz_cap/2+1.6, D-6, D+0.1);
    // DHT11 çitleri
    for (s=[-1,1]) translate([W-3, dht_y + s*(dht_gen/2+0.5) - (s<0?2:0), dht_z])
        cube([3.1, 2, 24]);
    // Mikrofon kovanı
    yatay_silindir_x(mik_y, mik_z, mik_cap/2+1.4, W-4, W+0.1);
}

// --------------------- LCD penceresi baskı desteği ---------------------
// Pencerenin içinde ince dikey kaburgalar; tepeleriyle pencerenin üst kenarı arasında 1 katman boşluk var.
// Baskıdan sonra pense/maket bıçağıyla kırılıp alttaki iz eğelenir. Yalnızca gövde STL'ine eklenir.
module lcd_pencere_kesim() {
    pc = [lcd_x + lcd_w/2, lcd_z + lcd_cerceve_alt + lcd_cerceve[1]/2];
    pw = lcd_gorus + [2,2]*lcd_pencere_pay;
    hull() {
        translate([pc[0]-pw[0]/2, -1, pc[1]-pw[1]/2]) cube([pw[0], 1.1, pw[1]]);
        translate([pc[0]-pw[0]/2-1, -duvar-0.01, pc[1]-pw[1]/2-1]) cube([pw[0]+2, 0.01, pw[1]+2]);
    }
}
module lcd_baski_destegi() {
    pc = [lcd_x + lcd_w/2, lcd_z + lcd_cerceve_alt + lcd_cerceve[1]/2];
    pw = lcd_gorus + [2,2]*lcd_pencere_pay;
    // kaburga = pencere boşluğunun lcd_destek_bosluk kadar aşağı kaydırılmışı ile ince dilimin kesişimi:
    // altı pencerenin eğimli alt yüzüne gömülür (yapışır), üstü eğimli üst yüzü 1 katman arayla izler.
    intersection() {
        translate([0, 0, -lcd_destek_bosluk]) lcd_pencere_kesim();
        for (i = [1:lcd_destek_n])
            translate([pc[0] - pw[0]/2 + i*pw[0]/(lcd_destek_n+1) - lcd_destek_t/2, -duvar+0.3, 0])
                cube([lcd_destek_t, duvar-0.6, 200]);
    }
}

// --------------------- Gövdeden çıkarılanlar ---------------------
module oyuklar() {
    // LCD penceresi (dışa doğru 1 mm pahlı)
    pc = [lcd_x + lcd_w/2, lcd_z + lcd_cerceve_alt + lcd_cerceve[1]/2];
    pw = lcd_gorus + [2,2]*lcd_pencere_pay;
    lcd_pencere_kesim();
    for (d = lcd_delik) yatay_silindir_y(lcd_x+d[0], lcd_z+d[1], lcd_pilot/2, 0, lcd_cerceve_h+1);
    // HC-SR04 gözleri
    for (s=[-1,1]) yatay_silindir_y(hc_x + s*hc_goz_ara/2, hc_z, hc_goz_cap/2, -duvar-1, 1);
    // PIR kubbesi
    yatay_silindir_y(pir_x, pir_z, pir_kubbe_cap/2, -duvar-1, 0.01);
    for (s=[-1,1]) yatay_silindir_y(pir_x + s*pir_delik_ara/2, pir_z, 0.8, -0.5, pir_ara+1);
    // USB-C (sol duvar), dışa pahlı
    uy = dk_y + dk_en/2; uz = dk_ayak + dk_usb_z + dk_usb_kaydir;
    hull() {
        translate([-0.5, uy, uz]) cube([2, dk_usb_delik[0], dk_usb_delik[1]], center=true);   // iç yüzü (x=0) 0,5 mm aşar
        translate([-duvar-0.01, uy, uz]) cube([0.02, dk_usb_delik[0]+2, dk_usb_delik[1]+2], center=true);
    }
    // Buzzer ses delikleri + kovan içi
    yatay_silindir_y(bz_x, bz_z, bz_cap/2, D-6.1, D-0.6);
    for (a=[0:60:300]) yatay_silindir_y(bz_x+3*cos(a), bz_z+3*sin(a), 0.8, D-1, D+duvar+1);
    yatay_silindir_y(bz_x, bz_z, 0.8, D-1, D+duvar+1);
    // DHT11 havalandırma yarıkları (sağ duvar)
    for (i=[-3:3]) translate([W-1, dht_y + i*3 - 0.9, dht_z+3]) cube([duvar+2, 1.8, 18]);
    // Mikrofon: kovan içi + ızgara
    yatay_silindir_x(mik_y, mik_z, mik_cap/2, W-4.1, W-0.6);
    for (p = [[0,0],[0,2.6],[0,-2.6],[2.25,1.3],[2.25,-1.3],[-2.25,1.3],[-2.25,-1.3]])
        yatay_silindir_x(mik_y+p[0], mik_z+p[1], 0.8, W-1, W+duvar+1);
    // Sol duvar havalandırma (kartın sıcak havası çıksın)
    for (i=[0:6]) translate([-duvar-1, 34 + i*4, 60]) cube([duvar+2, 1.8, 16]);
    // Kapak vidaları için kılavuz
    for (c = kolon_merkez()) translate([c[0], c[1], H-15]) cylinder(d=vida_pilot, h=16);
    // Tabanda kauçuk ayak yuvaları
    for (x=[12, W-12], y=[12, D-12]) translate([x, y, -taban-0.01]) cylinder(d=10.5, h=0.8);
}

module govde() {
    difference() {
        union() {
            difference() {
                yuvarlak_kutu([-duvar,-duvar,-taban], [W+2*duvar, D+2*duvar, H+taban], kose_r);
                translate([0,0,0]) cube([W, D, H+1]);
            }
            intersection() {                       // ekler kutunun dışına taşmasın
                ekler();
                translate([-duvar,-duvar,-taban]) cube([W+2*duvar, D+2*duvar, H+taban]);
            }
        }
        oyuklar();
    }
}

// --------------------- Kapak (montaj konumunda) ---------------------
module kapak() {
    difference() {
        union() {
            yuvarlak_kutu([-duvar,-duvar,H], [W+2*duvar, D+2*duvar, kapak_t], kose_r);
            // içe giren dudak (köşelerde kolonlar için kesik)
            difference() {
                translate([bosluk, bosluk, H-dudak_h]) cube([W-2*bosluk, D-2*bosluk, dudak_h+0.01]);
                translate([bosluk+dudak_t, bosluk+dudak_t, H-dudak_h-1]) cube([W-2*bosluk-2*dudak_t, D-2*bosluk-2*dudak_t, dudak_h+2]);
                for (c = kolon_merkez()) translate([c[0]-kolon/2-1-bosluk, c[1]-kolon/2-1-bosluk, H-dudak_h-1])
                    cube([kolon+2+2*bosluk, kolon+2+2*bosluk, dudak_h+2]);
            }
            // LDR kılavuz borusu
            translate([ldr_x, ldr_y, H-3]) cylinder(d=ldr_cap+3.2, h=3.01);
        }
        // vida delikleri + havşa
        for (c = kolon_merkez()) {
            translate([c[0], c[1], H-1]) cylinder(d=vida_gecis, h=kapak_t+2);
            translate([c[0], c[1], H+kapak_t-1.6]) cylinder(d1=vida_gecis, d2=6.6, h=1.61);
        }
        // dokunmatik cebi (alttan), üstte 1 mm plastik kalır
        translate([dok_x-dok_kare/2, dok_y-dok_kare/2, H-0.01]) cube([dok_kare, dok_kare, kapak_t-dok_kalan+0.01]);
        // dokunma deliği (üstte 0.6 mm pah)
        if (dok_delik > 0) {
            translate([dok_x, dok_y, H-1]) cylinder(d=dok_delik, h=kapak_t+2);
            translate([dok_x, dok_y, H+kapak_t-0.6]) cylinder(d1=dok_delik, d2=dok_delik+1.2, h=0.61);
        }
        // LDR penceresi
        translate([ldr_x, ldr_y, H-4]) cylinder(d=ldr_cap, h=kapak_t+5);
        translate([ldr_x, ldr_y, H-3.1]) cylinder(d=ldr_cap+0.2, h=3);
        // yazı (tek renk baskı için 1 mm derin oyma)
        translate([W/2, 47, H+kapak_t-yazi_derin]) linear_extrude(yazi_derin+1)
            text("SmartDesk", size=8, font="Liberation Sans:style=Bold", halign="center", valign="center");
    }
}

// --------------------- Parçaların temsilleri (montaj) ---------------------
module parcalar() {
    // LCD
    color("SteelBlue") translate([lcd_x, lcd_cerceve_h, lcd_z]) cube([lcd_w, 1.6, lcd_h]);
    color("DimGray") translate([lcd_x+(lcd_w-lcd_cerceve[0])/2, 0, lcd_z+lcd_cerceve_alt]) cube([lcd_cerceve[0], lcd_cerceve_h, lcd_cerceve[1]]);
    color("Navy") translate([lcd_x+5, lcd_cerceve_h+1.6, lcd_z+6]) cube([42, 4, 20]);
    // HC-SR04
    color("RoyalBlue") translate([hc_x-hc_kart[0]/2, hc_ara, hc_z-hc_kart[1]/2]) cube([hc_kart[0], 1.6, hc_kart[1]]);
    color("Silver") for (s=[-1,1]) yatay_silindir_y(hc_x+s*hc_goz_ara/2, hc_z, 8, hc_ara-12, hc_ara);
    // PIR
    color("Green") translate([pir_x-pir_kart[0]/2, pir_ara, pir_z-pir_kart[1]/2]) cube([pir_kart[0], 1.6, pir_kart[1]]);
    color("White") translate([pir_x, pir_ara, pir_z]) rotate([90,0,0]) sphere(d=23);
    // Deneyap Kart
    color("Crimson") translate([dk_x, dk_y, dk_ayak]) cube([dk_boy, dk_en, dk_pcb]);
    color("Silver") translate([dk_x+28, dk_y+3, dk_ayak+dk_pcb]) cube([20, 18, 3.2]);
    color("Black") for (v=[1.27, 24.13]) translate([dk_x+dk_ilk_pin-1.27, dk_y+v-1.27, dk_ayak-2.53]) cube([16*2.54, 2.54, 2.53]);
    // Breadboard
    color("WhiteSmoke") translate([bb_x, bb_y, 0]) cube(bb);
    color("Gainsboro") {   // geçme çıkıntıları (temsili)
        translate([bb_x-2, bb_y+bb[1]/2-3, 0]) cube([2, 6, bb[2]]);
        for (xx=[15, bb[0]-21]) translate([bb_x+xx, bb_y-2, 0]) cube([6, 2, bb[2]]);
    }
    // DS1302
    color("Teal") translate([ds_x, D-1.6-1, ds_z]) cube([ds_kart[0], 1.6, ds_kart[1]]);
    color("Silver") translate([ds_x+11.5, D-1.6-1, ds_z+14]) rotate([90,0,0]) cylinder(d=20, h=5);
    // Buzzer
    color("Black") yatay_silindir_y(bz_x, bz_z, 6, D-0.6-9.7, D-0.6);
    // DHT22: beyaz gövde duvara dayalı, arkasında siyah kart, üstte 3 pin + Dupont fişleri
    color("White") translate([W-dht_govde[2], dht_y-dht_govde[0]/2, dht_z]) cube([dht_govde[2], dht_govde[0], dht_govde[1]]);
    color("Black") translate([W-dht_govde[2]-dht_kart[2], dht_y-dht_kart[0]/2, dht_z]) cube([dht_kart[2], dht_kart[0], dht_kart[1]]);
    color("DimGray") translate([W-dht_govde[2]-dht_kart[2]-1.3, dht_y-4, dht_z+dht_kart[1]]) cube([2.6, 8, 14]);
    // Mikrofon
    color("Black") yatay_silindir_x(mik_y, mik_z, 4.85, W-0.6-6.7, W-0.6);
    color("Gold") translate([W-0.6-6.7-1.6, mik_y-7.5, mik_z-25]) cube([1.6, 15, 35]);
    // TTP223B ve LDR (kapak altında)
    color("MediumBlue") translate([dok_x-12, dok_y-12, H+kapak_t-dok_kalan-1.6-0.01]) cube([24, 24, 1.6]);
    color("Orange") translate([ldr_x, ldr_y, H-3]) cylinder(d=5, h=4);
}

// --------------------- Deneme parçası ---------------------
module deneme() {
    // Ön panel dilimi: LCD, HC-SR04 ve PIR'in oturduğunu dener. Ön yüzü yatağa gelir.
    rotate([90,0,0]) intersection() {
        govde();
        translate([5, -duvar-1, 18]) cube([W-10, duvar+1+lcd_cerceve_h+0.5, 70]);
    }
    // Dokunmatik denemesi: kapaktaki cebin aynısı (1 mm üst)
    translate([0, -122, -duvar]) difference() {   // yatağa otursun (parça duvar kadar yukarı kaydırılıyor)
        translate([-3, -3, 0]) cube([dok_kare+6, dok_kare+6, kapak_t]);
        translate([0, 0, dok_kalan]) cube([dok_kare, dok_kare, kapak_t]);
        translate([dok_kare/2, dok_kare/2, -1]) cylinder(d=dok_delik, h=kapak_t+2);
    }
}

// =====================================================================
if (parca == "govde") {
    translate([duvar, duvar, taban]) { govde(); if (lcd_destek) lcd_baski_destegi(); }
} else if (parca == "kapak") {
    translate([duvar, D+duvar, H+kapak_t]) rotate([180,0,0]) kapak();
} else if (parca == "deneme") {
    translate([duvar, 0, duvar]) deneme();
} else if (parca == "carpisma") {   // kontrol: parçalar gövde/kapakla çakışıyor mu (boş çıkmalı)
    intersection() { union() { govde(); kapak(); } parcalar(); }
} else if (parca == "kesit") {   // kapağın gövdeye oturuşu (köşe vidası hizasından kesit)
    intersection() {
        union() { color("SteelBlue") govde(); color("LightGray") translate([0,0,6]) kapak(); }
        translate([-10, kolon/2, -10]) cube([W+20, D, H+40]);
    }
} else if (parca == "sablon_on") {     // kâğıt şablon: dışarıdan görünüş, duvarın ortasından kesit
    projection(cut=true) translate([0,0,-duvar/2]) rotate([-90,0,0]) govde();
} else if (parca == "sablon_sol") {
    projection(cut=true) translate([0,0,-duvar/2]) multmatrix([[0,-1,0,0],[0,0,1,0],[-1,0,0,0]]) govde();
} else if (parca == "sablon_sag") {
    projection(cut=true) translate([0,0,-(W+duvar/2)]) multmatrix([[0,1,0,0],[0,0,1,0],[1,0,0,0]]) govde();
} else if (parca == "sablon_arka") {
    projection(cut=true) translate([0,0,-(D+duvar/2)]) multmatrix([[-1,0,0,0],[0,0,1,0],[0,1,0,0]]) govde();
} else if (parca == "sablon_taban") {    // içeriden, tabanın 2 mm üstünden kesit (kolonlar, breadboard yuvası)
    projection(cut=true) translate([0,0,-2]) govde();
} else if (parca == "sablon_kapak") {    // üstten; dokunmatik cebinin içinden kesit
    projection(cut=true) translate([0,0,-(H+1)]) kapak();
} else {   // montaj
    govde();
    parcalar();
    if (kapak_goster) translate([0, 0, 25]) color("LightGray", 0.6) kapak();
}
