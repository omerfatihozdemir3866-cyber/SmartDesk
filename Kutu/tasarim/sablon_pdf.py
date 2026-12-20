# SmartDesk kutusu: 1:1 kağıt şablon PDF'i (OpenSCAD kesitleri + modül yerleri)
import re, sys, fitz

S = sys.argv[1]            # svg klasörü
OUT = sys.argv[2]
k = 72 / 25.4              # mm -> pt
FONT = "C:/Windows/Fonts/arial.ttf"
FONTB = "C:/Windows/Fonts/arialbd.ttf"

# --- tasarım ölçüleri (SmartDesk_kutu.scad ile aynı) ---
W, D, H, du, ta = 110, 72, 88, 2.4, 2.4
lcd_x, lcd_z = 21.5, 48
bb_x, bb_y, bb = 8.3, 8.8, (82.5, 54.5, 8.5)
dk_x = bb_x + 4.4 + 3 * 2.54 - 18.21
dk_y = bb_y + bb[1] / 2 - 12.7
dk_ayak = bb[2] + 2.53

def svg_paths(name):
    t = open(f"{S}/{name}.svg", encoding="utf-8").read()
    d = " ".join(re.findall(r'd="([^"]+)"', t, re.S))
    paths = []
    for part in d.split("M")[1:]:
        nums = re.findall(r"(-?[\d.]+(?:e-?\d+)?),(-?[\d.]+(?:e-?\d+)?)", part)
        paths.append([(float(x), -float(y)) for x, y in nums])   # svg y aşağı -> yukarı
    return paths

# Görünümler: (başlık, svg, dış çerçeve [xmin,xmax,ymin,ymax], katmanlar)
# katman: ("rect", x0,y0,x1,y1, renk, etiket) / ("circle", cx,cy,r, renk, etiket) / ("dot", cx,cy, etiket)
MAVI, YESIL, KIRMIZI, MOR, TURUNCU = (0, .35, .8), (0, .55, .25), (.8, .1, .1), (.5, .2, .7), (.85, .45, 0)

def on():
    L = []
    L.append(("rect", lcd_x, lcd_z, lcd_x+80, lcd_z+36, MAVI, "LCD kartı 80×36"))
    L.append(("rect", lcd_x+3.9, lcd_z+5.8, lcd_x+76.1, lcd_z+29.9, MAVI, ""))
    for dx, dz in [(2.5,2.5),(77.5,2.5),(2.5,33.5),(77.5,33.5)]:
        L.append(("dot", lcd_x+dx, lcd_z+dz, ""))
    L.append(("rect", 32-22.5, 32-10, 32+22.5, 32+10, YESIL, "HC-SR04 45×20"))
    L.append(("rect", 82-16.17, 32-12.015, 82+16.17, 32+12.015, MOR, "PIR 32×24"))
    L.append(("dot", 82-14, 32, "")); L.append(("dot", 82+14, 32, ""))
    return ("ÖN YÜZ – dışarıdan görünüş", "on", [-du, W+du, -ta, H], L)

def arka():
    L = [("circle", -30, 72, 6, KIRMIZI, "Buzzer Ø12"),
         ("rect", -95, 24, -72, 68, YESIL, "DS1302 23×44 (içeride)")]
    return ("ARKA YÜZ – dışarıdan görünüş", "arka", [-(W+du), du, -ta, H], L)

def sol():
    uy = dk_y + 12.7; uz = dk_ayak + 3.34
    L = [("rect", -(uy+4.47), uz-1.58, -(uy-4.47), uz+1.58, KIRMIZI, "USB-C"),
         ("rect", -(dk_y+25.4), dk_ayak, -dk_y, dk_ayak+1.6, KIRMIZI, ""),
         ("rect", -(bb_y+bb[1]), 0, -bb_y, bb[2], TURUNCU, "breadboard")]
    return ("SOL YAN – dışarıdan", "sol", [-(D+du), du, -ta, H], L)

def sag():
    L = [("rect", 50-7.75, 10, 50+7.75, 22, MAVI, "DHT11"),
         ("circle", 50, 64, 4.85, KIRMIZI, "Mikrofon Ø9,7")]
    return ("SAĞ YAN – dışarıdan", "sag", [-du, D+du, -ta, H], L)

def taban():
    L = [("rect", bb_x, bb_y, bb_x+bb[0], bb_y+bb[1], TURUNCU, "Breadboard 82,5×54,5 (sağ-arka köşeye dayalı)"),
         ("rect", dk_x, dk_y, dk_x+63.5, dk_y+25.4, KIRMIZI, "Deneyap Kart"),
         ("dot", dk_x+18.21, dk_y+1.27, "1. pin = 4. sütun")]
    return ("TABAN – üstten, içeriden (breadboard yuvası)", "taban", [-du, W+du, -du, D+du], L)

def kapak():
    L = [("rect", 88-12, 27-12, 88+12, 27+12, MAVI, "TTP223B 24×24 (kapağın altında)"),
         ("circle", 88, 27, 6, KIRMIZI, "Ø12 dokunma deliği"),
         ("circle", 55, 62, 2.5, TURUNCU, "Işık sensörü (LDR)")]
    return ("KAPAK – üstten görünüş", "kapak", [-du, W+du, -du, D+du], L)

doc = fitz.open()

def baslik_sayfa(page, yazi):
    page.insert_font(fontname="ar", fontfile=FONT)
    page.insert_font(fontname="arb", fontfile=FONTB)
    page.insert_text((15*k, 14*k), "SmartDesk kutusu – 1:1 kâğıt şablon", fontname="arb", fontsize=13)
    for i, satir in enumerate(yazi.split("\n")):
        page.insert_text((15*k, (19.5 + i*4)*k), satir, fontname="ar", fontsize=8.5)
    # ölçek çizgisi
    y = 285*k; x0 = 15*k
    sh = page.new_shape()
    sh.draw_line((x0, y), (x0+100*k, y))
    for i in range(11):
        h = 2.5 if i % 5 else 4
        sh.draw_line((x0+i*10*k, y), (x0+i*10*k, y-h*k))
    sh.finish(color=(0,0,0), width=0.8); sh.commit()
    page.insert_text((x0+103*k, y), "100 mm – cetvelle ölçün, tutmuyorsa yazıcı ölçeklemiş demektir",
                     fontname="ar", fontsize=7.5)

def ciz(page, gorunum, ox, oy):
    ad, svg, (xmin, xmax, ymin, ymax), katman = gorunum
    P = lambda X, Y: (ox + (X - xmin)*k, oy + (ymax - Y)*k)
    page.insert_text((ox, oy - 2.5*k), ad, fontname="arb", fontsize=9)
    # kesit (duvar + delikler), çift-tek dolgu
    sh = page.new_shape()
    for p in svg_paths(svg):
        if len(p) > 2: sh.draw_polyline([P(*q) for q in p + [p[0]]])
    sh.finish(color=(.25,.25,.25), fill=(.88,.88,.88), width=0.5, even_odd=True)
    # dış çerçeve (kutunun dış ölçüsü)
    sh.draw_rect(fitz.Rect(*P(xmin, ymax), *P(xmax, ymin)))
    sh.finish(color=(0,0,0), width=1.0)
    sh.commit()
    for L in katman:
        sh = page.new_shape()
        if L[0] == "rect":
            _, x0, y0, x1, y1, c, et = L
            sh.draw_rect(fitz.Rect(*P(x0, y1), *P(x1, y0)))
            sh.finish(color=c, width=0.9, dashes="[3 2] 0"); sh.commit()
            if et: page.insert_text((P(x0, y1)[0]+1.2, P(x0, y1)[1]+2.8*k), et, fontname="ar", fontsize=6.5, color=c)
        elif L[0] == "circle":
            _, cx, cy, r, c, et = L
            sh.draw_circle(P(cx, cy), r*k)
            sh.finish(color=c, width=0.9, dashes="[3 2] 0"); sh.commit()
            if et: page.insert_text((P(cx+r+1, cy)[0], P(cx, cy)[1]+1), et, fontname="ar", fontsize=6.5, color=c)
        elif L[0] == "dot":
            _, cx, cy, et = L
            sh.draw_circle(P(cx, cy), 0.6*k); sh.draw_line(P(cx-2, cy), P(cx+2, cy)); sh.draw_line(P(cx, cy-2), P(cx, cy+2))
            sh.finish(color=(0,0,0), width=0.5); sh.commit()
            if et: page.insert_text((P(cx+2.5, cy)[0], P(cx, cy)[1]-2), et, fontname="ar", fontsize=6.5)
    return (xmax - xmin), (ymax - ymin)

aciklama = ("Yazdırırken 'Gerçek boyut / %100' seçin (Sayfaya sığdır KAPALI). Gri = duvar, beyaz = delik, "
            "kesik çizgi = modülün oturduğu yer.\nModülleri ön yüzleri size bakacak şekilde kâğıdın üstüne koyun.")

# Sayfa 1: ön + arka
pg = doc.new_page(width=595.28, height=841.89); baslik_sayfa(pg, aciklama)
w, h = ciz(pg, on(), 47*k, 36*k)
ciz(pg, arka(), 47*k, (36 + h + 18)*k)

# Sayfa 2: sol + sağ + taban
pg = doc.new_page(width=595.28, height=841.89); baslik_sayfa(pg, aciklama)
w, h = ciz(pg, sol(), 18*k, 36*k)
ciz(pg, sag(), (18 + w + 20)*k, 36*k)
ciz(pg, taban(), 47*k, (36 + h + 20)*k)

# Sayfa 3: kapak + açıklama
pg = doc.new_page(width=595.28, height=841.89); baslik_sayfa(pg, aciklama)
w, h = ciz(pg, kapak(), 47*k, 36*k)
notlar = [
    "Nasıl kullanılır",
    "1. Sayfaları %100 ölçekte yazdırın; alttaki 100 mm çizgisini cetvelle kontrol edin.",
    "2. Her yüzü dış çerçevesinden makasla kesin. İsterseniz kartona yapıştırıp delikleri maket bıçağıyla açın.",
    "3. Modülleri kesik çizgili yerlerine koyun:",
    "   • LCD ekran, pencerenin arkasında tam görünmeli; 4 vida deliği (+) kartın köşe deliklerine denk gelmeli.",
    "   • HC-SR04'ün iki gözü ve PIR kubbesi dairelerin içine girmeli.",
    "   • Breadboard tabandaki çerçeveye sığmalı; Deneyap'ın USB-C'si sol yandaki deliğe gelmeli.",
    "   • Dokunmatik sensörün yuvarlak pedi kapaktaki Ø12 deliğin tam altına, ışık sensörü küçük deliğe gelmeli.",
    "4. Tutmayan bir yer olursa hangi parça, kaç mm kaydığını not edin; tasarımda o sayı değiştirilir.",
    "",
    "Kartona yapıştırıp kenarlarından bantlarsanız kutunun gerçek boyutlu bir maketi olur.",
]
y = (36 + h + 18) * k
for i, n in enumerate(notlar):
    pg.insert_text((18*k, y + i*5.2*k), n, fontname="arb" if i == 0 else "ar", fontsize=10 if i == 0 else 8.5)

doc.save(OUT)
print("kaydedildi", OUT, doc.page_count, "sayfa")
