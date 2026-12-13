package com.nebula.smartdesk.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.gestures.detectHorizontalDragGestures
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.rounded.KeyboardArrowLeft
import androidx.compose.material.icons.automirrored.rounded.KeyboardArrowRight
import androidx.compose.material.icons.rounded.Air
import androidx.compose.material.icons.rounded.Chair
import androidx.compose.material.icons.rounded.Thermostat
import androidx.compose.material.icons.rounded.WbSunny
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.PathEffect
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import com.nebula.smartdesk.data.Olcum
import com.nebula.smartdesk.ui.theme.Amber
import com.nebula.smartdesk.ui.theme.Cizgi
import com.nebula.smartdesk.ui.theme.Mavi
import com.nebula.smartdesk.ui.theme.MetinAna
import com.nebula.smartdesk.ui.theme.MetinIkinci
import com.nebula.smartdesk.ui.theme.Mor
import com.nebula.smartdesk.ui.theme.Pembe
import com.nebula.smartdesk.ui.theme.Turuncu
import java.time.LocalDate
import java.time.format.DateTimeFormatter
import java.util.Locale

private val gunBicimi = DateTimeFormatter.ofPattern("d MMMM EEEE", Locale("tr", "TR"))

private fun saatMetni(dk: Int) = "%02d:%02d".format(dk / 60, dk % 60)

/**
 * Kartın dakikada bir gönderdiği ortam ölçümlerinin grafikleri.
 * Grafiklere dokunup parmağı kaydırınca o dakikanın değerleri tüm grafiklerde görünür.
 */
@Composable
fun OrtamBolumu(tarih: LocalDate, olcumler: List<Olcum>, yukleniyor: Boolean, gunDegistir: (Long) -> Unit) {
    val bugun = LocalDate.now()
    var secili by remember { mutableStateOf<Int?>(null) }   // seçili dakika (parmak kalkınca null)

    Column(verticalArrangement = Arrangement.spacedBy(12.dp)) {
        Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.padding(top = 8.dp)) {
            Column(Modifier.weight(1f)) {
                Text("Ortam", style = MaterialTheme.typography.titleLarge)
                Text(
                    if (tarih == bugun) "Bugün" else tarih.format(gunBicimi),
                    style = MaterialTheme.typography.labelMedium, color = MetinIkinci
                )
            }
            if (yukleniyor) CircularProgressIndicator(Modifier.padding(12.dp).width(20.dp), strokeWidth = 2.dp)
            IconButton(onClick = { gunDegistir(-1) }) {
                Icon(Icons.AutoMirrored.Rounded.KeyboardArrowLeft, "Önceki gün", tint = MetinIkinci)
            }
            IconButton(onClick = { gunDegistir(1) }, enabled = tarih.isBefore(bugun)) {
                Icon(
                    Icons.AutoMirrored.Rounded.KeyboardArrowRight, "Sonraki gün",
                    tint = if (tarih.isBefore(bugun)) MetinIkinci else Cizgi
                )
            }
        }

        if (olcumler.isEmpty()) {
            Kart(Modifier.fillMaxWidth()) {
                Text(
                    if (yukleniyor) "Yükleniyor…"
                    else "Bu gün için ölçüm yok. Masa açıkken her dakika bir ölçüm gelir; " +
                        "aynı veriler kartın SD kartına da CSV olarak yazılır.",
                    color = MetinIkinci, style = MaterialTheme.typography.bodyMedium
                )
            }
            return@Column
        }

        // Ortak zaman ekseni: tüm grafikler aynı dakika aralığını gösterir
        val xMin = olcumler.first().dk
        val xMax = maxOf(olcumler.last().dk, xMin + 30)
        val dakikaya = remember(olcumler) { olcumler.associateBy { it.dk } }
        val seciliOlcum = secili?.let { s -> (0..2).firstNotNullOfOrNull { dakikaya[s - it] ?: dakikaya[s + it] } }

        // Özet
        val masadaDk = olcumler.sumOf { it.masadaSn } / 60
        val sicaklar = olcumler.mapNotNull { it.sicaklik }
        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            OzetMini(Modifier.weight(1f), "Masada", kisaSure(masadaDk * 60))
            OzetMini(Modifier.weight(1f), "Sıcaklık",
                if (sicaklar.isEmpty()) "–" else "%.1f°C".format(sicaklar.average()))
            OzetMini(Modifier.weight(1f), "Ort. ışık", "%${olcumler.map { it.isik }.average().toInt()}")
        }

        val ortak = GrafikOrtak(xMin, xMax, secili) { secili = it }

        GrafikKarti(Icons.Rounded.Thermostat, Turuncu, "Sıcaklık", seciliOlcum, olcumler.last(),
            deger = { it.sicaklik?.let { v -> "%.1f°C".format(v) } ?: "–" }) {
            CizgiGrafik(olcumler.map { it.dk to it.sicaklik?.toFloat() }, Turuncu, ortak,
                minAralik = 4f, esik = 28f, esikEtiketi = "sıcak")
        }
        GrafikKarti(Icons.Rounded.Air, Mavi, "Nem", seciliOlcum, olcumler.last(),
            deger = { it.nem?.let { v -> "%${v.toInt()}" } ?: "–" }) {
            CizgiGrafik(olcumler.map { it.dk to it.nem?.toFloat() }, Mavi, ortak, minAralik = 10f)
        }
        GrafikKarti(Icons.Rounded.WbSunny, Amber, "Işık", seciliOlcum, olcumler.last(),
            deger = { "%${it.isik}" }) {
            CizgiGrafik(olcumler.map { it.dk to it.isik.toFloat() }, Amber, ortak,
                sabitMin = 0f, sabitMax = 100f, esik = 30f, esikEtiketi = "yetersiz")
        }
        GrafikKarti(null, Pembe, "Gürültü (ses olayı / dk)", seciliOlcum, olcumler.last(),
            deger = { "${it.gurultu}" }) {
            CubukGrafik(olcumler.map { it.dk to it.gurultu.toFloat() }, Pembe, ortak, minUst = 5f)
        }
        GrafikKarti(Icons.Rounded.Chair, Mor, "Masada geçen süre (sn / dk)", seciliOlcum, olcumler.last(),
            deger = { "${it.masadaSn} sn" }) {
            CubukGrafik(olcumler.map { it.dk to it.masadaSn.toFloat() }, Mor, ortak, minUst = 60f)
        }
        Text(
            "Grafiğe dokunup parmağını kaydırırsan o dakikanın değerleri görünür.",
            style = MaterialTheme.typography.labelMedium, color = MetinIkinci,
            modifier = Modifier.fillMaxWidth(), textAlign = TextAlign.Center
        )
    }
}

private class GrafikOrtak(val xMin: Int, val xMax: Int, val secili: Int?, val sec: (Int?) -> Unit)

@Composable
private fun OzetMini(modifier: Modifier, baslik: String, deger: String) {
    Kart(modifier) {
        Column {
            Text(baslik, style = MaterialTheme.typography.labelMedium, color = MetinIkinci, maxLines = 1)
            Text(deger, style = MaterialTheme.typography.titleMedium, maxLines = 1, softWrap = false)
        }
    }
}

@Composable
private fun GrafikKarti(
    ikon: ImageVector?, renk: Color, baslik: String,
    secili: Olcum?, son: Olcum, deger: (Olcum) -> String,
    grafik: @Composable () -> Unit,
) {
    val gosterilen = secili ?: son
    Kart(Modifier.fillMaxWidth()) {
        Column {
            Row(verticalAlignment = Alignment.CenterVertically) {
                if (ikon != null) {
                    Icon(ikon, null, tint = renk, modifier = Modifier.width(18.dp))
                    Spacer(Modifier.width(6.dp))
                }
                Text(baslik, style = MaterialTheme.typography.labelMedium, color = MetinIkinci,
                    modifier = Modifier.weight(1f))
                Text(deger(gosterilen), style = MaterialTheme.typography.titleMedium, color = MetinAna)
                Spacer(Modifier.width(6.dp))
                Text(
                    if (secili != null) saatMetni(secili.dk) else "son",
                    style = MaterialTheme.typography.labelMedium, color = MetinIkinci
                )
            }
            Spacer(Modifier.height(10.dp))
            grafik()
        }
    }
}

/** Dokunma + yatay kaydırma ile dakika seçimi (dikey kaydırma listeye kalır). */
private fun Modifier.dakikaSecimi(o: GrafikOrtak): Modifier = this
    .pointerInput(o.xMin, o.xMax) {
        fun dk(x: Float) = (o.xMin + (x / size.width).coerceIn(0f, 1f) * (o.xMax - o.xMin)).toInt()
        detectTapGestures(onPress = { p ->
            o.sec(dk(p.x))
            tryAwaitRelease()
            o.sec(null)
        })
    }
    .pointerInput(o.xMin, o.xMax) {
        fun dk(x: Float) = (o.xMin + (x / size.width).coerceIn(0f, 1f) * (o.xMax - o.xMin)).toInt()
        detectHorizontalDragGestures(
            onDragStart = { p -> o.sec(dk(p.x)) },
            onDragEnd = { o.sec(null) },
            onDragCancel = { o.sec(null) },
            onHorizontalDrag = { degisim, _ -> o.sec(dk(degisim.position.x)); degisim.consume() },
        )
    }

@Composable
private fun EksenEtiketleri(o: GrafikOrtak) {
    Row(Modifier.fillMaxWidth().padding(top = 6.dp)) {
        val orta = (o.xMin + o.xMax) / 2
        listOf(o.xMin to TextAlign.Start, orta to TextAlign.Center, o.xMax to TextAlign.End).forEach { (dk, hiza) ->
            Text(saatMetni(dk), Modifier.weight(1f), style = MaterialTheme.typography.labelMedium,
                color = MetinIkinci, textAlign = hiza)
        }
    }
}

@Composable
private fun CizgiGrafik(
    noktalar: List<Pair<Int, Float?>>, renk: Color, o: GrafikOrtak,
    sabitMin: Float? = null, sabitMax: Float? = null, minAralik: Float = 1f,
    esik: Float? = null, esikEtiketi: String? = null,
) {
    val degerler = noktalar.mapNotNull { it.second }
    if (degerler.isEmpty()) {
        Text("Bu sensörden veri yok", color = MetinIkinci, style = MaterialTheme.typography.bodyMedium)
        return
    }
    var yMin = sabitMin ?: degerler.min()
    var yMax = sabitMax ?: degerler.max()
    if (yMax - yMin < minAralik) { val m = (yMax + yMin) / 2; yMin = m - minAralik / 2; yMax = m + minAralik / 2 }
    if (sabitMin == null) yMin = kotlin.math.floor(yMin)
    if (sabitMax == null) yMax = kotlin.math.ceil(yMax)
    val esikGorunur = esik != null && esik in yMin..yMax

    Row {
        Column(Modifier.height(110.dp).width(30.dp), verticalArrangement = Arrangement.SpaceBetween) {
            Text("%.0f".format(yMax), style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
            Text("%.0f".format(yMin), style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
        }
        Column(Modifier.weight(1f)) {
            Box(Modifier.fillMaxWidth().height(110.dp).dakikaSecimi(o)) {
                Canvas(Modifier.matchParentSize()) {
                    fun x(dk: Int) = (dk - o.xMin).toFloat() / (o.xMax - o.xMin) * size.width
                    fun y(v: Float) = size.height - (v - yMin) / (yMax - yMin) * size.height

                    // ızgara: üst / orta / alt
                    listOf(0f, 0.5f, 1f).forEach { f ->
                        drawLine(Cizgi, Offset(0f, size.height * f), Offset(size.width, size.height * f), 1f)
                    }
                    if (esikGorunur) {
                        drawLine(
                            MetinIkinci.copy(alpha = 0.7f), Offset(0f, y(esik!!)), Offset(size.width, y(esik)), 2f,
                            pathEffect = PathEffect.dashPathEffect(floatArrayOf(10f, 8f))
                        )
                    }

                    // 3 dakikadan uzun boşluklarda çizgiyi kes (masa kapalıydı / sensör okuyamadı)
                    val parcalar = mutableListOf<MutableList<Offset>>()
                    var oncekiDk = Int.MIN_VALUE
                    noktalar.forEach { (dk, v) ->
                        if (v == null) return@forEach
                        if (parcalar.isEmpty() || dk - oncekiDk > 3) parcalar.add(mutableListOf())
                        parcalar.last().add(Offset(x(dk), y(v)))
                        oncekiDk = dk
                    }
                    val dolgu = Brush.verticalGradient(listOf(renk.copy(alpha = 0.28f), Color.Transparent))
                    parcalar.forEach { p ->
                        if (p.size == 1) {                 // tek ölçüm: çizgi olmaz, nokta çiz
                            drawCircle(renk, 3.dp.toPx(), p[0])
                            return@forEach
                        }
                        val cizgi = Path().apply { moveTo(p[0].x, p[0].y); p.drop(1).forEach { lineTo(it.x, it.y) } }
                        val alan = Path().apply {
                            addPath(cizgi)
                            lineTo(p.last().x, size.height); lineTo(p[0].x, size.height); close()
                        }
                        drawPath(alan, dolgu)
                        drawPath(cizgi, renk, style = Stroke(2.dp.toPx(), cap = StrokeCap.Round, join = StrokeJoin.Round))
                    }

                    // seçili dakika
                    o.secili?.let { s ->
                        val sx = x(s.coerceIn(o.xMin, o.xMax))
                        drawLine(MetinAna.copy(alpha = 0.5f), Offset(sx, 0f), Offset(sx, size.height), 1.5f)
                        noktalar.filter { it.second != null }.minByOrNull { kotlin.math.abs(it.first - s) }
                            ?.takeIf { kotlin.math.abs(it.first - s) <= 2 }
                            ?.let { (dk, v) ->
                                val c = Offset(x(dk), y(v!!))
                                drawCircle(Color(0xFF141A2B), 6.dp.toPx(), c)
                                drawCircle(renk, 4.dp.toPx(), c)
                            }
                    }
                }
                if (esikGorunur && esikEtiketi != null) {
                    // etiketi kesikli çizginin hemen üstüne koy (sığmazsa altına)
                    val oran = 1f - (esik!! - yMin) / (yMax - yMin)
                    val yDp = (oran * 110f - 18f).let { if (it < 0f) oran * 110f + 2f else it }
                    Text(
                        esikEtiketi, style = MaterialTheme.typography.labelMedium,
                        color = MetinIkinci,
                        modifier = Modifier.align(Alignment.TopEnd).offset(y = yDp.dp)
                    )
                }
            }
            EksenEtiketleri(o)
        }
    }
}

@Composable
private fun CubukGrafik(noktalar: List<Pair<Int, Float>>, renk: Color, o: GrafikOrtak, minUst: Float) {
    val yMax = maxOf(minUst, noktalar.maxOfOrNull { it.second } ?: 0f)
    Row {
        Column(Modifier.height(80.dp).width(30.dp), verticalArrangement = Arrangement.SpaceBetween) {
            Text("%.0f".format(yMax), style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
            Text("0", style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
        }
        Column(Modifier.weight(1f)) {
            Box(Modifier.fillMaxWidth().height(80.dp).dakikaSecimi(o)) {
                Canvas(Modifier.matchParentSize()) {
                    val adim = size.width / (o.xMax - o.xMin + 1)
                    val genislik = maxOf(1f, adim * 0.8f)
                    drawLine(Cizgi, Offset(0f, size.height), Offset(size.width, size.height), 1f)
                    noktalar.forEach { (dk, v) ->
                        if (v <= 0f) return@forEach
                        val h = v / yMax * size.height
                        val secildi = o.secili != null && kotlin.math.abs(dk - o.secili) <= 0
                        drawRect(
                            if (o.secili == null || secildi) renk else renk.copy(alpha = 0.45f),
                            Offset((dk - o.xMin) * adim, size.height - h), Size(genislik, h)
                        )
                    }
                    o.secili?.let { s ->
                        val sx = (s.coerceIn(o.xMin, o.xMax) - o.xMin) * adim + genislik / 2
                        drawLine(MetinAna.copy(alpha = 0.5f), Offset(sx, 0f), Offset(sx, size.height), 1.5f)
                    }
                }
            }
            EksenEtiketleri(o)
        }
    }
}
