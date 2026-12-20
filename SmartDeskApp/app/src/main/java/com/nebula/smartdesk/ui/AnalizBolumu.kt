package com.nebula.smartdesk.ui

import androidx.annotation.StringRes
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
import com.nebula.smartdesk.R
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
data class Bant(@StringRes val ad: Int, @StringRes val aralik: Int, val oran: Float?, val dk: Int)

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

private fun bant(@StringRes ad: Int, @StringRes aralik: Int, dakikalar: List<Olcum>) = Bant(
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
        sessiz = bant(R.string.sessiz, R.string.ar_sessiz, calisma.filter { it.gurultu < GURULTULU_ESIK }),
        gurultulu = bant(R.string.gurultulu, R.string.ar_gurultulu, calisma.filter { it.gurultu >= GURULTULU_ESIK }),
        isik = listOf(
            bant(R.string.los, R.string.ar_los, isikli.filter { it.isik < 30 }),
            bant(R.string.orta, R.string.ar_orta, isikli.filter { it.isik in 30..60 }),
            bant(R.string.aydinlik, R.string.ar_aydinlik, isikli.filter { it.isik > 60 }),
        ),
        sicaklik = listOf(
            bant(R.string.serin, R.string.ar_serin, sicakli.filter { it.sicaklik!! < 22.0 }),
            bant(R.string.ilik, R.string.ar_ilik, sicakli.filter { it.sicaklik!! in 22.0..26.0 }),
            bant(R.string.sicak, R.string.ar_sicak, sicakli.filter { it.sicaklik!! > 26.0 }),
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
                Text(yazi(R.string.analiz), style = MaterialTheme.typography.titleLarge)
                Text(yazi(R.string.analiz_alt, a.calismaDk),
                    style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
            }
            if (ui.analizYukleniyor) CircularProgressIndicator(Modifier.padding(12.dp).width(20.dp), strokeWidth = 2.dp)
        }

        HaftaKarsilastirma(a.buHaftaSn, a.gecenHaftaSn)

        if (a.calismaDk < 30) {
            Kart(Modifier.fillMaxWidth()) {
                Text(
                    yazi(R.string.analiz_az, a.calismaDk),
                    color = MetinIkinci, style = MaterialTheme.typography.bodyMedium
                )
            }
            return@Column
        }

        Kart(Modifier.fillMaxWidth()) {
            Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
                Baslik(yazi(R.string.gd_baslik), yazi(R.string.gd_alt))
                OranCubugu(a.sessiz, enIyi = false)
                OranCubugu(a.gurultulu, enIyi = false)
                val s = a.sessiz.oran; val g = a.gurultulu.oran
                if (s != null && g != null) {
                    val fark = ((s - g) * 100).roundToInt()
                    Yorum(when {
                        fark >= 5 -> yazi(R.string.gd_dusuk, fark)
                        fark <= -5 -> yazi(R.string.gd_yuksek, -fark)
                        else -> yazi(R.string.gd_ayni)
                    })
                } else {
                    Yorum(yazi(R.string.gd_az, EN_AZ_DK))
                }
            }
        }

        BantKarti(yazi(R.string.isik), yazi(R.string.isik_soru), a.isik)
        BantKarti(yazi(R.string.sicaklik), yazi(R.string.sicaklik_soru), a.sicaklik)

        if (a.tamamlanan.isNotEmpty() && a.yarida.isNotEmpty()) {
            Kart(Modifier.fillMaxWidth()) {
                Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
                    Baslik(yazi(R.string.oturumlar), yazi(R.string.oturumlar_alt))
                    OturumOzeti(yazi(R.string.tamamlanan), a.tamamlanan, Yesil)
                    OturumOzeti(yazi(R.string.yarida_kalan), a.yarida, Amber)
                }
            }
        }

        Text(
            yazi(R.string.egilim),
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
                Text(yazi(R.string.bu_hafta), style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
                Text(kisaSure(bu), style = MaterialTheme.typography.titleMedium)
            }
            Column(Modifier.weight(1f)) {
                Text(yazi(R.string.gecen_hafta), style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
                Text(kisaSure(gecen), style = MaterialTheme.typography.titleMedium)
            }
            val (ikon, metin, renk) = when {
                gecen == 0 && bu == 0 -> Triple(Icons.AutoMirrored.Rounded.TrendingFlat, yazi(R.string.veri_yok), MetinIkinci)
                gecen == 0 -> Triple(Icons.AutoMirrored.Rounded.TrendingUp, yazi(R.string.yeni), Yesil)
                else -> {
                    val y = ((bu - gecen) * 100f / gecen).roundToInt()
                    when {
                        y > 0 -> Triple(Icons.AutoMirrored.Rounded.TrendingUp, "+" + yuzde(y), Yesil)
                        y < 0 -> Triple(Icons.AutoMirrored.Rounded.TrendingDown, "-" + yuzde(-y), Amber)
                        else -> Triple(Icons.AutoMirrored.Rounded.TrendingFlat, yazi(R.string.ayni), MetinIkinci)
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
                    yazi(R.string.en_cok, yazi(enIyi.ad).lowercase(dil()), yazi(enIyi.aralik, GURULTULU_ESIK), yuzde((enIyi.oran!! * 100).roundToInt()))
                else yazi(R.string.aralik_az, EN_AZ_DK)
            )
        }
    }
}

@Composable
private fun OranCubugu(b: Bant, enIyi: Boolean) {
    Column {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Text(yazi(b.ad), style = MaterialTheme.typography.labelLarge, color = MetinAna)
            Spacer(Modifier.width(6.dp))
            Text(yazi(b.aralik, GURULTULU_ESIK), style = MaterialTheme.typography.labelMedium, color = MetinIkinci, modifier = Modifier.weight(1f))
            if (enIyi) {
                Text(yazi(R.string.en_iyi), style = MaterialTheme.typography.labelMedium, color = Yesil)
                Spacer(Modifier.width(8.dp))
            }
            Text(
                b.oran?.let { yuzde((it * 100).roundToInt()) } ?: yazi(R.string.az_veri),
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
        Text(yazi(R.string.dk, b.dk), style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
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
            yazi(R.string.isik_n, yuzde(isik)) + (if (sicaklar.isNotEmpty()) " · " + derece(sicaklar.average()) else "") +
                " · " + yazi(R.string.n_ses, gurultu),
            style = MaterialTheme.typography.labelMedium, color = MetinIkinci
        )
    }
}
