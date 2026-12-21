# SmartDesk Kutusu – Tasarım

Tüm parçaları alan tek kutu + vidalı üst kapak. Kaynak dosya: [`SmartDesk_kutu.scad`](SmartDesk_kutu.scad) (OpenSCAD, parametrik).

![Montaj](images/montaj_on.png)

## Dış ölçü

**114,8 × 76,8 × 93,4 mm** (G × D × Y, kapak dahil). İç hacim 110 × 72 × 88 mm.

## Hangi yüzde ne var

| Yüz | Parçalar |
|---|---|
| **Ön** | LCD penceresi (üstte), HC-SR04'ün iki gözü (sol altta), PIR kubbesi (sağ altta) |
| **Üst (kapak)** | Ön-sağ köşede Ø12 dokunma deliği (TTP223B'nin pedi hemen altında), ışık sensörü deliği, ortada oyma "SmartDesk" yazısı (tek renk baskıya uygun, 1 mm derin) |
| **Sol** | USB-C girişi (Deneyap Kart), üstte havalandırma yarıkları |
| **Sağ** | Mikrofon ızgarası (üstte), DHT22 havalandırması (altta) |
| **Arka** | Buzzer ses delikleri |
| **İç** | Tabanda yarım boy breadboard (yuvalı), Deneyap Kart üstünde; DS1302 arka duvarda yuvada |

DHT22, kartın ısısından etkilenmesin diye kartın tam karşı tarafında ve altta.

## Dosyalar

İki gövdeden **yalnızca birini** basın; kapak ikisine de uyar. `SmartDesk_Enclosure.stl`, 14 Aralık 2026'da PETG ile **basılan** sürümdür. Düz tabanlı gövde henüz basılmadı.

| Dosya | Ne | Süre* | PLA |
|---|---|---|---|
| `stl/SmartDesk_Test_Print.stl` | **Önce bunu basın.** Ön panelin ince dilimi + dokunmatik deneme karesi (delikli) | ~1 sa 45 dk | ~18 g |
| `stl/SmartDesk_Enclosure.stl` | Ana kutu, tabanında yarım boy breadboard yuvası var; tabanı yatağa gelecek şekilde, olduğu gibi | ~13 sa 10 dk | ~140 g |
| `stl/SmartDesk_Enclosure_Flat_Base.stl` | Breadboard kullanmayanlar için: **tabanı içten düz**, USB-C deliği aşağı doğru uzun | ~13 sa 5 dk | ~140 g |
| `stl/SmartDesk_Lid.stl` | Kapak – zaten ters çevrilmiş (yazılı yüz yatağa gelir) | ~2 sa | ~21 g |

\* PrusaSlicer'ın varsayılan (yavaş, 60–80 mm/s) ayarıyla; hızlı yazıcılarda (Bambu, Prusa MK4 vb.) yaklaşık üçte biri. Toplam ~180 g PLA.

### Düz tabanlı gövde

![Düz tabanlı gövde](images/duz_taban.png)

Breadboard durdurucuları yok; kartı istediğin gibi (lehimli delikli plaket, bant, yükseltici) yerleştirebilirsin.
USB-C deliği tabandan 1–19,6 mm arasında açık, yani kart tabana yakın da breadboard yüksekliğinde de durabilir.
USB-C ucu sol duvara dönük ve kutunun ön-arka ortasına yakın (iç ön duvardan 36 mm) olmalı. Diğer her şey aynı.
OpenSCAD'de `breadboard = false` ile üretilir.

## Kâğıt şablon (yazıcı olmadan deneme)

[`SmartDesk_kagit_sablon.pdf`](SmartDesk_kagit_sablon.pdf): kutunun 6 yüzü **1:1 ölçekte** (3 × A4). Delikler
doğrudan 3D modelden kesilerek çizildi; kesik çizgiler modüllerin oturacağı yerler. **%100 / Gerçek boyut**
yazdırın, alttaki 100 mm çizgisini cetvelle kontrol edin, modülleri üstüne koyup deliklerin tuttuğuna bakın.

Yeniden üretmek için: her yüzün kesitini `-D 'parca="sablon_on"'` (on, sol, sag, arka, taban, kapak) ile
SVG olarak alın, sonra `python sablon_pdf.py <svg_klasörü> SmartDesk_kagit_sablon.pdf`.

## Baskı ayarları (öneri)

- PLA veya PETG, katman 0,2 mm, 3 duvar (perimeter), %15–20 dolgu.
- **PETG ile basılıyor.** Kapağın yazılı yüzü yatağa gelir; PETG düz PEI/cama çok yapışır, glue stick
  sürün. LCD kaburgaları PETG'de biraz daha sıkı tutabilir: pense ile yana bükerek kırın.
- **Dilimleyicide destek açmayın.** LCD penceresinin içinde modele gömülü 3 ince kaburga var
  (`images/lcd_destek.png`): 68 mm'lik üst kenarı ~16 mm'lik 4 parçaya böler ve üst kenarın
  1 katman (0,2 mm) altında biter. Baskıdan sonra kaburgaları pense ile kırıp alttaki izi
  maket bıçağı/eğeyle düzeltin. İstenmezse `lcd_destek = false`.
- LCD (4) ve PIR (2) vida ayaklarının duvara birleştiği yerde dikey üçgen takviyeler var
  (`images/takviye_on_ic.png`); kırılmayı önler, baskıda destek istemez.
- PrusaSlicer gövdede yine "collapsing overhang" uyarısı verebilir; bu, kaburgaların 0,2 mm
  boşluğundan kaynaklanır, beklenen durumdur.
- Gövde için yatak en az 120 × 80 mm olmalı.
- **Tek renk filament yeterli.** Kapaktaki "SmartDesk" yazısı 1 mm derin oyma; yatağa gelen düz yüzde
  basıldığı için temiz çıkar. Dilimleyicide *fil ayağı telafisi* (elephant foot compensation) 0,2 mm
  açık olsun, yoksa ilk katman ezilip harf aralarını daraltır.
- PrusaSlicer kapak için "uzun köprü / düşük yatak tutunması" uyarısı verebilir: köprüler harflerin
  tavanıdır (1–2 mm), kapak 83 cm² ile yatağa tam oturur – sorun değil.
- Kontrol: `-D 'parca="carpisma"'` ile parçaların gövdeyle kesişimi alınır; yalnızca yüzey temasları
  (LCD ayakları, PIR pulları, DS1302 rafı) çıkmalı, hacimli kesişim çıkmamalı.

## Montaj için gerekenler

| Malzeme | Adet | Nereye |
|---|---|---|
| M3 × 10 sac vidası (havşa başlı) | 4 | Kapak → köşe kolonları |
| M2.5 × 6 sac vidası | 4 | LCD → ön duvardaki ayaklar |
| M2 × 5 sac vidası | 2 | PIR ayakları |
| Çift taraflı köpük bant | biraz | DS1302 (arka yuvada); breadboard kendi yapışkanıyla |
| İnce çift taraflı bant (köpüksüz) | biraz | TTP223B (kapak cebinde – arada boşluk kalmasın) |
| Sıcak silikon | biraz | HC-SR04, mikrofon, DHT22, ışık sensörü |
| Kauçuk ayak Ø10 | 4 | Tabandaki yuvalar (isteğe bağlı) |

## Montaj sırası

1. **LCD**: Önce penceredeki 3 baskı kaburgasını kır ve izleri temizle. Çerçevesi pencereye gelecek şekilde içeriden yerleştir, 4 vidayla ayaklara bağla. I2C pinleri **sola** bakar.
2. **HC-SR04**: Gözleri ön duvardaki deliklerden it; kart 4 takoza dayanır. Pinler aşağı bakar. Kenarından silikonla sabitle.
3. **PIR**: Kubbeyi delikten geçir, 2 vidayla bağla. Ayar trimpotları içeriden erişilebilir.
4. **Breadboard + Deneyap Kart**: Breadboard'u (yarım boy) yazıları okunur, **1. sütun solda** olacak şekilde
   tut: geçme çıkıntıları sola ve öne, geçme yuvaları sağa ve arkaya bakar. Tabandaki yuvada
   **sağ-arka köşedeki durdurucuya dayayıp** kendi yapışkanıyla yapıştır (çıkıntılara solda ve önde yer var).
   Deneyap Kart'ı ortadaki kanalın üstüne **b ve i sıralarına**, USB tarafındaki ilk pini **4. sütuna**
   gelecek şekilde tak: kart breadboard'dan sola taşar ve USB-C sol duvardaki deliğe denk gelir.
   MicroSD yuvası kartın altında: kart değişirken Deneyap Kart breadboard'dan çekilir.
5. **DS1302**: Pil tarafı içeri bakacak şekilde arka duvardaki yuvaya köpük bantla yapıştır (pinler yukarı).
6. **Buzzer**: Arka duvardaki kovana it.
7. **DHT22**: Beyaz ızgaralı yüzü sağ duvardaki yarıklara dayalı, iki çitin arasına; **sensör altta, pinler yukarıda**.
   Yuva DHT11 ölçüsüne göre çizildi; mikrofon kartına değiyorsa modülü biraz öne kaydırıp silikonla tuttur.
   Kartın arkasından silikonla sabitle. VCC 3V3, DATA D5.
8. **Mikrofon**: Kapsülü sağ duvardaki kovana it (kapsül duvara değsin, sıkışmasın), kartı silikonla tuttur.
9. **Kapak**: TTP223B'yi kapak altındaki kare cebe, yuvarlak pedli yüzü yukarı (delikten görünecek şekilde) **ince** bantla
   yapıştır; köpük bant kullanma. Kart açılırken sensöre dokunma (TTP223 açılışta kendini ayarlar).
   Işık sensörünün LDR başını kapaktaki deliğe yerleştir. Kapağı 4 vidayla kapat.

## Doğrulanmamış ölçüler (deneme baskısıyla kontrol edin)

| Parametre | Değer | Ne olursa |
|---|---|---|
| `lcd_cerceve_h` | 7,0 | LCD çerçevesinin karttan yüksekliği. Çerçeve duvara değmiyorsa küçült |
| `hc_goz_ara`, `hc_goz_cap` | 26 / 16,8 | Gözler deliklere girmiyorsa |
| `pir_kubbe_cap`, `pir_ara` | 23,4 / 2,0 | Kubbe sıkışıyor ya da kart oynuyorsa |
| `dok_delik` | 12 | Dokunma deliği çapı (ped Ø11). `0` yapılırsa delik kapanır, sensör 1 mm plastiğin arkasından algılar |
| `bosluk` | 0,3 | Kapak dar ya da bolsa |
| `bb`, `bb_cikinti` | 82,5 × 54,5 × 8,5 / 2,5 | Breadboard'unuz farklı boydaysa ya da geçme çıkıntıları 2,5 mm'den uzunsa |
| `dk_sutun`, `bb_ilk_delik` | 4 / 4,4 | USB-C deliğe denk gelmiyorsa |

Değiştirdikten sonra OpenSCAD'de **F6 → Export STL**. Ya da komut satırından:

```powershell
& "C:\Program Files\OpenSCAD\openscad.com" -o stl\SmartDesk_Enclosure.stl -D 'parca=\"govde\"' SmartDesk_kutu.scad
```
