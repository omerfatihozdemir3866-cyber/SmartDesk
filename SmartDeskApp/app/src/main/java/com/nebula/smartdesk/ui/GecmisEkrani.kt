package com.nebula.smartdesk.ui

import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.CheckCircle
import androidx.compose.material.icons.rounded.Coffee
import androidx.compose.material.icons.rounded.History
import androidx.compose.material.icons.rounded.Refresh
import androidx.compose.material.icons.rounded.Schedule
import androidx.compose.material.icons.rounded.Timer
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.nebula.smartdesk.R
import com.nebula.smartdesk.data.Gunluk
import com.nebula.smartdesk.data.Oturum
import com.nebula.smartdesk.ui.theme.Amber
import com.nebula.smartdesk.ui.theme.Mavi
import com.nebula.smartdesk.ui.theme.MetinIkinci
import com.nebula.smartdesk.ui.theme.Mor
import com.nebula.smartdesk.ui.theme.Turkuaz
import com.nebula.smartdesk.ui.theme.Yesil
import com.nebula.smartdesk.ui.theme.Yuzey2
import java.time.Instant
import java.time.LocalDate
import java.time.ZoneId
import java.time.format.DateTimeFormatter
import java.time.format.TextStyle

@Composable
fun GecmisEkrani(ui: UiDurum, yenile: () -> Unit, ortamGunu: (Long) -> Unit) {
    LaunchedEffect(Unit) { yenile() }

    val bugun = LocalDate.now()
    val gunMap = ui.gunlukler.associateBy { it.tarih }
    // Son 7 gün (canlı "bugün" verisini masadan al)
    val hafta = (6 downTo 0).map { geri ->
        val t = bugun.minusDays(geri.toLong())
        val anahtar = t.toString()
        val sn = if (geri == 0 && ui.durum != null) maxOf(ui.durum.bugunCalismaSn, gunMap[anahtar]?.calismaSn ?: 0)
        else gunMap[anahtar]?.calismaSn ?: 0
        t to sn
    }
    val haftaToplam = hafta.sumOf { it.second }
    val aktifGun = hafta.count { it.second > 0 }
    val haftaMola = (0..6).sumOf { geri -> gunMap[bugun.minusDays(geri.toLong()).toString()]?.molaSayisi ?: 0 }

    LazyColumn(
        Modifier.padding(horizontal = 20.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        item {
            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.padding(top = 8.dp)) {
                Text(yazi(R.string.bu_hafta), style = MaterialTheme.typography.titleLarge, modifier = Modifier.weight(1f))
                if (ui.gecmisYukleniyor) CircularProgressIndicator(Modifier.padding(12.dp).width(20.dp), strokeWidth = 2.dp)
                else IconButton(onClick = yenile) { Icon(Icons.Rounded.Refresh, yazi(R.string.yenile), tint = MetinIkinci) }
            }
        }
        item {
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                OzetKutusu(Modifier.weight(1f), Icons.Rounded.Timer, Mor, yazi(R.string.toplam), kisaSure(haftaToplam))
                OzetKutusu(Modifier.weight(1f), Icons.Rounded.Schedule, Mavi, yazi(R.string.ortalama),
                    kisaSure(if (aktifGun > 0) haftaToplam / aktifGun else 0))
                OzetKutusu(Modifier.weight(1f), Icons.Rounded.Coffee, Turkuaz, yazi(R.string.molalar), "$haftaMola")
            }
        }
        item {
            Kart(Modifier.fillMaxWidth()) {
                Column {
                    Text(yazi(R.string.gunluk), style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
                    Spacer(Modifier.height(16.dp))
                    HaftaGrafigi(hafta)
                }
            }
        }
        item { OrtamBolumu(ui.ortamTarihi, ui.olcumler, ui.olcumYukleniyor, ortamGunu) }
        item { AnalizBolumu(ui) }
        item {
            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.padding(top = 8.dp)) {
                Icon(Icons.Rounded.History, null, tint = MetinIkinci)
                Spacer(Modifier.width(8.dp))
                Text(yazi(R.string.son_oturumlar), style = MaterialTheme.typography.titleLarge)
            }
        }
        if (ui.oturumlar.isEmpty() && !ui.gecmisYukleniyor) {
            item {
                Kart(Modifier.fillMaxWidth()) {
                    Text(
                        yazi(R.string.oturum_yok),
                        color = MetinIkinci, style = MaterialTheme.typography.bodyMedium
                    )
                }
            }
        }
        items(ui.oturumlar, key = { it.id }) { OturumSatiri(it) }
        item { Spacer(Modifier.height(16.dp)) }
    }
}

@Composable
private fun OzetKutusu(modifier: Modifier, ikon: androidx.compose.ui.graphics.vector.ImageVector, renk: androidx.compose.ui.graphics.Color, baslik: String, deger: String) {
    Kart(modifier) {
        Column {
            IkonKutusu(ikon, renk, 34.dp)
            Spacer(Modifier.height(10.dp))
            Text(baslik, style = MaterialTheme.typography.labelMedium, color = MetinIkinci, maxLines = 1)
            Text(deger, style = MaterialTheme.typography.titleMedium.copy(fontSize = 15.sp), maxLines = 1, softWrap = false)
        }
    }
}

@Composable
private fun HaftaGrafigi(hafta: List<Pair<LocalDate, Int>>) {
    val enBuyuk = (hafta.maxOfOrNull { it.second } ?: 0).coerceAtLeast(60 * 30)  // en az 30 dk ölçek
    val anim = remember { Animatable(0f) }
    LaunchedEffect(hafta) { anim.snapTo(0f); anim.animateTo(1f, tween(800)) }

    Column {
        Row(Modifier.fillMaxWidth()) {
            hafta.forEach { (_, sn) ->
                Text(
                    if (sn > 0) "${sn / 60}" else "",
                    modifier = Modifier.weight(1f),
                    style = MaterialTheme.typography.labelMedium,
                    color = MetinIkinci,
                    textAlign = androidx.compose.ui.text.style.TextAlign.Center
                )
            }
        }
        Spacer(Modifier.height(4.dp))
        Box(Modifier.fillMaxWidth().height(150.dp)) {
            Canvas(Modifier.matchParentSize()) {
                val n = hafta.size
                val aralik = size.width / n
                val genislik = aralik * 0.5f
                hafta.forEachIndexed { i, (_, sn) ->
                    val x = aralik * i + (aralik - genislik) / 2
                    // arka sütun
                    drawRoundRect(Yuzey2, Offset(x, 0f), Size(genislik, size.height), CornerRadius(genislik / 2))
                    val h = (sn.toFloat() / enBuyuk) * size.height * anim.value
                    if (h > 0f) {
                        val y = size.height - h
                        val bugunMu = i == n - 1
                        drawRoundRect(
                            Brush.verticalGradient(
                                if (bugunMu) listOf(Amber, Mor) else listOf(Mor, Mavi),
                                startY = y, endY = size.height
                            ),
                            Offset(x, y), Size(genislik, h), CornerRadius(genislik / 2)
                        )
                    }
                }
            }
        }
        Spacer(Modifier.height(8.dp))
        Row(Modifier.fillMaxWidth()) {
            hafta.forEachIndexed { i, (t, _) ->
                Text(
                    if (i == hafta.size - 1) yazi(R.string.bugun) else t.dayOfWeek.getDisplayName(TextStyle.SHORT, dil()),
                    modifier = Modifier.weight(1f),
                    style = MaterialTheme.typography.labelMedium,
                    color = if (i == hafta.size - 1) Amber else MetinIkinci,
                    textAlign = androidx.compose.ui.text.style.TextAlign.Center
                )
            }
        }
    }
}

@Composable
private fun OturumSatiri(o: Oturum) {
    val saatBicimi = DateTimeFormatter.ofPattern(yazi(R.string.tarih_saat), dil())
    val zaman = (o.baslangic ?: (o.bitis - o.sureSn * 1000L)).let {
        Instant.ofEpochMilli(it).atZone(ZoneId.systemDefault()).format(saatBicimi)
    }
    Kart(Modifier.fillMaxWidth()) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            IkonKutusu(
                if (o.tamamlandi) Icons.Rounded.CheckCircle else Icons.Rounded.Timer,
                if (o.tamamlandi) Yesil else Amber
            )
            Spacer(Modifier.width(12.dp))
            Column(Modifier.weight(1f)) {
                Text(yazi(if (o.tamamlandi) R.string.tamamlandi else R.string.yarida, sureMetni(o.sureSn)),
                    style = MaterialTheme.typography.titleMedium)
                Text(zaman, style = MaterialTheme.typography.bodyMedium, color = MetinIkinci)
            }
            Column(horizontalAlignment = Alignment.End) {
                Text(yazi(R.string.isik_n, yuzde(o.ortIsik)), style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
                o.ortSicaklik?.let { Text(derece(it), style = MaterialTheme.typography.labelMedium, color = MetinIkinci) }
            }
        }
    }
}
