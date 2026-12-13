package com.nebula.smartdesk.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.rounded.TrendingDown
import androidx.compose.material.icons.automirrored.rounded.TrendingFlat
import androidx.compose.material.icons.automirrored.rounded.TrendingUp
import androidx.compose.material.icons.rounded.Insights
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.nebula.smartdesk.data.Gunluk
import com.nebula.smartdesk.data.Olcum
import com.nebula.smartdesk.data.Oturum
import com.nebula.smartdesk.ui.theme.Amber
import com.nebula.smartdesk.ui.theme.MetinAna
import com.nebula.smartdesk.ui.theme.MetinIkinci
import com.nebula.smartdesk.ui.theme.Mor
import com.nebula.smartdesk.ui.theme.Yesil
import com.nebula.smartdesk.ui.theme.Yuzey2
import java.time.LocalDate
import kotlin.math.roundToInt

// ------------------------------------------------------------------
//  Hesaplama
// ------------------------------------------------------------------

private const val EN_AZ_DK = 10          // bir grubun yorumlanması için en az dakika
private const val GURULTULU_ESIK = 3     // dakikada bu kadar ses olayı -> gürültülü dakika

/** Bir grup dakikada "masada kalma oranı" (0-1) ve kaç dakikaya dayandığı. */
data class Bant(val ad: String, val aralik: String, val oran: Float?, val dk: Int)

data class Analiz(
    val calismaDk: Int,
    val buHaftaSn: Int,
    val gecenHaftaSn: Int,
    val sessiz: Bant,
    val gurultulu: Bant,
    val isik: List<Bant>,
    val sicaklik: List<Bant>,
    val tamamlanan: List<Oturum>,
    val yarida: List<Oturum>,
)

private fun bant(ad: String, aralik: String, dakikalar: List<Olcum>) = Bant(
    ad, aralik,
    if (dakikalar.size >= EN_AZ_DK) dakikalar.map { it.masadaSn / 60f }.average().toFloat() else null,
    dakikalar.size
)

fun analizEt(olcumler: List<Olcum>, gunlukler: List<Gunluk>, bugunCanliSn: Int?, oturumlar: List<Oturum>): Analiz {
    // Sadece çalışma oturumu açıkken geçen dakikalar (duraklama = masadan kalkma da dahil)
    val calisma = olcumler.filter { it.mod == "CALISMA" || it.mod == "DURAKLADI" }

    val bugun = LocalDate.now()
    val gunMap = gunlukler.associateBy { it.tarih }
    fun gunSn(geri: Int): Int {
        val anahtar = bugun.minusDays(geri.toLong()).toString()
        val kayit = gunMap[anahtar]?.calismaSn ?: 0
        return if (geri == 0 && bugunCanliSn != null) maxOf(bugunCanliSn, kayit) else kayit
    }

    val isikli = calisma
    val sicakli = calisma.filter { it.sicaklik != null }
    return Analiz(
        calismaDk = calisma.size,
        buHaftaSn = (0..6).sumOf { gunSn(it) },
        gecenHaftaSn = (7..13).sumOf { gunSn(it) },
        sessiz = bant("Sessiz", "< $GURULTULU_ESIK ses/dk", calisma.filter { it.gurultu < GURULTULU_ESIK }),
        gurultulu = bant("Gürültülü", "≥ $GURULTULU_ESIK ses/dk", calisma.filter { it.gurultu >= GURULTULU_ESIK }),
        isik = listOf(
            bant("Loş", "%0–30", isikli.filter { it.isik < 30 }),
            bant("Orta", "%30–60", isikli.filter { it.isik in 30..60 }),
            bant("Aydınlık", "%60+", isikli.filter { it.isik > 60 }),
        ),
        sicaklik = listOf(
            bant("Serin", "< 22°C", sicakli.filter { it.sicaklik!! < 22.0 }),
            bant("Ilık", "22–26°C", sicakli.filter { it.sicaklik!! in 22.0..26.0 }),
            bant("Sıcak", "> 26°C", sicakli.filter { it.sicaklik!! > 26.0 }),
        ),
        tamamlanan = oturumlar.filter { it.tamamlandi },
        yarida = oturumlar.filter { !it.tamamlandi },
    )
}

// ------------------------------------------------------------------
//  Görünüm
// ------------------------------------------------------------------

@Composable
fun AnalizBolumu(ui: UiDurum) {
    val a = remember(ui.analizOlcumleri, ui.gunlukler, ui.oturumlar, ui.durum?.bugunCalismaSn) {
        analizEt(ui.analizOlcumleri, ui.gunlukler, ui.durum?.bugunCalismaSn, ui.oturumlar)
    }

    Column(verticalArrangement = Arrangement.spacedBy(12.dp)) {
        Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.padding(top = 8.dp)) {
            Icon(Icons.Rounded.Insights, null, tint = MetinIkinci)
            Spacer(Modifier.width(8.dp))
            Column(Modifier.weight(1f)) {
                Text("Analiz", style = MaterialTheme.typography.titleLarge)
                Text("Son 7 gün · ${a.calismaDk} dk çalışma verisi",
                    style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
            }
            if (ui.analizYukleniyor) CircularProgressIndicator(Modifier.padding(12.dp).width(20.dp), strokeWidth = 2.dp)
        }

        HaftaKarsilastirma(a.buHaftaSn, a.gecenHaftaSn)

        if (a.calismaDk < 30) {
            Kart(Modifier.fillMaxWidth()) {
                Text(
                    "Ortam analizi için en az 30 dakikalık çalışma verisi gerekiyor (şu an ${a.calismaDk} dk). " +
                        "Masa açıkken her dakika bir ölçüm toplanır; birkaç gün kullanınca burası dolacak.",
                    color = MetinIkinci, style = MaterialTheme.typography.bodyMedium
                )
            }
            return@Column
        }

        Kart(Modifier.fillMaxWidth()) {
            Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
                Baslik("Gürültü ve dikkat", "Çalışırken masada kalma oranı")
                OranCubugu(a.sessiz, enIyi = false)
                OranCubugu(a.gurultulu, enIyi = false)
                val s = a.sessiz.oran; val g = a.gurultulu.oran
                if (s != null && g != null) {
                    val fark = ((s - g) * 100).roundToInt()
                    Yorum(when {
                        fark >= 5 -> "Gürültülü dakikalarda masada kalma $fark puan daha düşük: gürültü dikkatini dağıtıyor olabilir."
                        fark <= -5 -> "Gürültülü dakikalarda bile masada daha çok kalmışsın (${-fark} puan). Gürültü seni pek etkilemiyor."
                        else -> "Gürültülü ve sessiz dakikalar arasında belirgin bir fark yok."
                    })
                } else {
                    Yorum("Karşılaştırma için her iki gruptan da en az $EN_AZ_DK dakika gerekiyor.")
                }
            }
        }

        BantKarti("Işık", "Hangi ışıkta masada daha çok kaldın?", a.isik)
        BantKarti("Sıcaklık", "Hangi sıcaklıkta masada daha çok kaldın?", a.sicaklik)

        if (a.tamamlanan.isNotEmpty() && a.yarida.isNotEmpty()) {
            Kart(Modifier.fillMaxWidth()) {
                Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
                    Baslik("Oturumlar", "Tamamlanan ve yarıda kalan oturumların ortamı")
                    OturumOzeti("Tamamlanan", a.tamamlanan, Yesil)
                    OturumOzeti("Yarıda kalan", a.yarida, Amber)
                }
            }
        }

        Text(
            "Bunlar birlikte görülen eğilimler, kesin sebep göstermez. Veri arttıkça sonuçlar daha güvenilir olur.",
            style = MaterialTheme.typography.labelMedium, color = MetinIkinci,
            modifier = Modifier.padding(horizontal = 4.dp)
        )
    }
}

@Composable
private fun Baslik(baslik: String, alt: String) {
    Column {
        Text(baslik, style = MaterialTheme.typography.titleMedium)
        Text(alt, style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
    }
}

@Composable
private fun Yorum(metin: String) {
    Text(metin, style = MaterialTheme.typography.bodyMedium, color = MetinAna)
}

@Composable
private fun HaftaKarsilastirma(bu: Int, gecen: Int) {
    Kart(Modifier.fillMaxWidth()) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Column(Modifier.weight(1f)) {
                Text("Bu hafta", style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
                Text(kisaSure(bu), style = MaterialTheme.typography.titleMedium)
            }
            Column(Modifier.weight(1f)) {
                Text("Geçen hafta", style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
                Text(kisaSure(gecen), style = MaterialTheme.typography.titleMedium)
            }
            val (ikon, metin, renk) = when {
                gecen == 0 && bu == 0 -> Triple(Icons.AutoMirrored.Rounded.TrendingFlat, "veri yok", MetinIkinci)
                gecen == 0 -> Triple(Icons.AutoMirrored.Rounded.TrendingUp, "yeni", Yesil)
                else -> {
                    val y = ((bu - gecen) * 100f / gecen).roundToInt()
                    when {
                        y > 0 -> Triple(Icons.AutoMirrored.Rounded.TrendingUp, "+%$y", Yesil)
                        y < 0 -> Triple(Icons.AutoMirrored.Rounded.TrendingDown, "-%${-y}", Amber)
                        else -> Triple(Icons.AutoMirrored.Rounded.TrendingFlat, "aynı", MetinIkinci)
                    }
                }
            }
            Icon(ikon, null, tint = renk)
            Spacer(Modifier.width(4.dp))
            Text(metin, style = MaterialTheme.typography.titleMedium, color = MetinAna)
        }
    }
}

@Composable
private fun BantKarti(baslik: String, alt: String, bantlar: List<Bant>) {
    val enIyi = bantlar.filter { it.oran != null }.maxByOrNull { it.oran!! }
    val gecerli = bantlar.count { it.oran != null }
    Kart(Modifier.fillMaxWidth()) {
        Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
            Baslik(baslik, alt)
            bantlar.forEach { OranCubugu(it, enIyi = gecerli >= 2 && it == enIyi) }
            Yorum(
                if (gecerli >= 2 && enIyi != null)
                    "En çok \"${enIyi.ad.lowercase()}\" (${enIyi.aralik}) ortamda masada kaldın: %${(enIyi.oran!! * 100).roundToInt()}."
                else "Karşılaştırma için en az iki aralıkta $EN_AZ_DK'ar dakika veri gerekiyor."
            )
        }
    }
}

@Composable
private fun OranCubugu(b: Bant, enIyi: Boolean) {
    Column {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Text(b.ad, style = MaterialTheme.typography.labelLarge, color = MetinAna)
            Spacer(Modifier.width(6.dp))
            Text(b.aralik, style = MaterialTheme.typography.labelMedium, color = MetinIkinci, modifier = Modifier.weight(1f))
            if (enIyi) {
                Text("en iyi", style = MaterialTheme.typography.labelMedium, color = Yesil)
                Spacer(Modifier.width(8.dp))
            }
            Text(
                b.oran?.let { "%${(it * 100).roundToInt()}" } ?: "az veri",
                style = MaterialTheme.typography.labelLarge,
                color = if (b.oran != null) MetinAna else MetinIkinci
            )
        }
        Spacer(Modifier.height(4.dp))
        Box(Modifier.fillMaxWidth().height(8.dp).clip(RoundedCornerShape(4.dp)).background(Yuzey2)) {
            b.oran?.let { o ->
                Box(
                    Modifier.fillMaxHeight().fillMaxWidth(o.coerceIn(0.02f, 1f))
                        .clip(RoundedCornerShape(4.dp))
                        .background(if (enIyi) Mor else Mor.copy(alpha = 0.55f))
                )
            }
        }
        Text("${b.dk} dk", style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
    }
}

@Composable
private fun OturumOzeti(ad: String, liste: List<Oturum>, renk: Color) {
    val isik = liste.map { it.ortIsik }.average().roundToInt()
    val sicaklar = liste.mapNotNull { it.ortSicaklik }
    val gurultu = liste.map { it.gurultu }.average().roundToInt()
    Row(verticalAlignment = Alignment.CenterVertically) {
        Box(Modifier.width(10.dp).height(10.dp).clip(RoundedCornerShape(5.dp)).background(renk))
        Spacer(Modifier.width(8.dp))
        Text("$ad (${liste.size})", style = MaterialTheme.typography.labelLarge, modifier = Modifier.weight(1f))
        Text(
            "ışık %$isik" + (if (sicaklar.isNotEmpty()) " · %.1f°C".format(sicaklar.average()) else "") + " · $gurultu ses",
            style = MaterialTheme.typography.labelMedium, color = MetinIkinci
        )
    }
}
