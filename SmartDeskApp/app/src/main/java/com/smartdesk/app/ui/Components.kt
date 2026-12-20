package com.smartdesk.app.ui

import androidx.annotation.StringRes
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import com.smartdesk.app.R
import com.smartdesk.app.ui.theme.Cizgi
import com.smartdesk.app.ui.theme.MetinIkinci
import com.smartdesk.app.ui.theme.Yuzey
import com.smartdesk.app.ui.theme.Yuzey2
import java.util.Locale

/** Yumuşak kenarlı koyu kart */
@Composable
fun Kart(modifier: Modifier = Modifier, icerik: @Composable () -> Unit) {
    Box(
        modifier
            .clip(RoundedCornerShape(24.dp))
            .background(Yuzey)
            .border(1.dp, Cizgi.copy(alpha = 0.6f), RoundedCornerShape(24.dp))
            .padding(18.dp)
    ) { icerik() }
}

/** Renkli ikon kutusu */
@Composable
fun IkonKutusu(ikon: ImageVector, renk: Color, boyut: Dp = 40.dp) {
    Box(
        Modifier
            .size(boyut)
            .clip(RoundedCornerShape(12.dp))
            .background(renk.copy(alpha = 0.16f)),
        contentAlignment = Alignment.Center
    ) {
        Icon(ikon, contentDescription = null, tint = renk, modifier = Modifier.size(boyut * 0.55f))
    }
}

/** Küçük durum etiketi (ör. "Canlı", "Masada") */
@Composable
fun Etiket(metin: String, renk: Color, ikon: ImageVector? = null, nokta: Boolean = false) {
    Row(
        Modifier
            .clip(CircleShape)
            .background(renk.copy(alpha = 0.14f))
            .padding(horizontal = 12.dp, vertical = 6.dp),
        verticalAlignment = Alignment.CenterVertically
    ) {
        if (nokta) {
            Box(Modifier.size(8.dp).clip(CircleShape).background(renk))
            Spacer(Modifier.width(6.dp))
        }
        if (ikon != null) {
            Icon(ikon, null, tint = renk, modifier = Modifier.size(16.dp))
            Spacer(Modifier.width(6.dp))
        }
        Text(metin, color = renk, style = MaterialTheme.typography.labelMedium)
    }
}

/** Ortam ölçüm kartı */
@Composable
fun OlcumKarti(
    modifier: Modifier,
    ikon: ImageVector,
    renk: Color,
    baslik: String,
    deger: String,
    alt: String,
    oran: Float? = null,
    uyari: Boolean = false,
) {
    Kart(modifier) {
        Column {
            Row(verticalAlignment = Alignment.CenterVertically) {
                IkonKutusu(ikon, renk, 36.dp)
                Spacer(Modifier.weight(1f))
                if (uyari) Box(Modifier.size(8.dp).clip(CircleShape).background(com.smartdesk.app.ui.theme.Kirmizi))
            }
            Spacer(Modifier.height(14.dp))
            Text(baslik, style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
            Text(
                deger,
                style = MaterialTheme.typography.titleLarge.copy(fontWeight = FontWeight.Bold),
                maxLines = 1,
                overflow = TextOverflow.Ellipsis
            )
            Text(alt, style = MaterialTheme.typography.labelMedium, color = if (uyari) com.smartdesk.app.ui.theme.Kirmizi else MetinIkinci, maxLines = 1)
            if (oran != null) {
                Spacer(Modifier.height(10.dp))
                Cubuk(oran, renk)
            }
        }
    }
}

@Composable
fun Cubuk(oran: Float, renk: Color) {
    val animli by animateFloatAsState(oran.coerceIn(0f, 1f), tween(600), label = "cubuk")
    Box(
        Modifier
            .fillMaxWidth()
            .height(6.dp)
            .clip(CircleShape)
            .background(Yuzey2)
    ) {
        Box(
            Modifier
                .fillMaxWidth(animli)
                .height(6.dp)
                .clip(CircleShape)
                .background(Brush.horizontalGradient(listOf(renk.copy(alpha = 0.6f), renk)))
        )
    }
}

/** Gradyanlı ilerleme halkası */
@Composable
fun IlerlemeHalkasi(
    oran: Float,
    renk1: Color,
    renk2: Color,
    modifier: Modifier = Modifier,
    kalinlik: Dp = 18.dp,
    icerik: @Composable () -> Unit,
) {
    val animli by animateFloatAsState(oran.coerceIn(0f, 1f), tween(900), label = "halka")
    Box(modifier, contentAlignment = Alignment.Center) {
        Canvas(Modifier.matchParentSize()) {
            val k = kalinlik.toPx()
            val cap = Size(size.minDimension - k, size.minDimension - k)
            val sol = Offset((size.width - cap.width) / 2, (size.height - cap.height) / 2)
            // arka iz
            drawArc(Yuzey2, 0f, 360f, false, sol, cap, style = Stroke(k))
            // dış hafif parıltı
            drawCircle(
                Brush.radialGradient(listOf(renk1.copy(alpha = 0.18f), Color.Transparent)),
                radius = size.minDimension / 2
            )
            rotate(-90f) {
                drawArc(
                    Brush.sweepGradient(listOf(renk1, renk2, renk1)),
                    0f, 360f * animli, false, sol, cap,
                    // neredeyse doluyken yuvarlak uçlar üst üste binip çentik yapmasın
                    style = Stroke(k, cap = if (animli > 0.96f) StrokeCap.Butt else StrokeCap.Round)
                )
            }
        }
        icerik()
    }
}

/** Gradyan arka planlı büyük düğme */
@Composable
fun GradyanDugme(
    metin: String,
    ikon: ImageVector,
    renk1: Color,
    renk2: Color,
    modifier: Modifier = Modifier,
    etkin: Boolean = true,
    tikla: () -> Unit,
) {
    Row(
        modifier
            .height(58.dp)
            .clip(RoundedCornerShape(20.dp))
            .background(
                if (etkin) Brush.horizontalGradient(listOf(renk1, renk2))
                else Brush.horizontalGradient(listOf(Yuzey2, Yuzey2))
            )
            .tiklanabilir(etkin, tikla)
            .padding(horizontal = 14.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.Center
    ) {
        Icon(ikon, null, tint = if (etkin) Color.White else MetinIkinci)
        Spacer(Modifier.width(8.dp))
        Text(
            metin, color = if (etkin) Color.White else MetinIkinci,
            style = MaterialTheme.typography.titleMedium, maxLines = 1, softWrap = false,
            overflow = TextOverflow.Ellipsis
        )
    }
}

/** Kare ikincil düğme */
@Composable
fun IkincilDugme(ikon: ImageVector, aciklama: String, renk: Color, etkin: Boolean = true, tikla: () -> Unit) {
    Column(horizontalAlignment = Alignment.CenterHorizontally) {
        Box(
            Modifier
                .size(58.dp)
                .clip(RoundedCornerShape(20.dp))
                .background(Yuzey)
                .border(1.dp, Cizgi, RoundedCornerShape(20.dp))
                .tiklanabilir(etkin, tikla),
            contentAlignment = Alignment.Center
        ) {
            Icon(ikon, aciklama, tint = if (etkin) renk else MetinIkinci.copy(alpha = 0.4f))
        }
    }
}

fun Modifier.tiklanabilir(etkin: Boolean, tikla: () -> Unit): Modifier =
    this.clickable(enabled = etkin, onClick = tikla)

/** Seçilen dile, seçim yoksa telefonun diline göre metin (values = İngilizce, values-tr = Türkçe) */
@Composable
fun yazi(@StringRes id: Int, vararg deger: Any): String = stringResource(id, *deger)

/** Uygulamanın o an kullandığı dil (tarih ve sayı biçimi için) */
@Composable
fun dil(): Locale = Locale.forLanguageTag(stringResource(R.string.dil))

@Composable
fun yuzde(n: Int): String = yazi(R.string.yuzde, n)

@Composable
fun derece(v: Double): String = "%.1f°C".format(dil(), v)

@Composable
fun sureMetni(sn: Int): String {
    val s = sn / 3600
    val d = (sn % 3600) / 60
    return if (s > 0) yazi(R.string.sa_dk, s, d) else yazi(R.string.dk, d)
}

/** Dar kutular için kısa biçim: "7sa 35dk" */
@Composable
fun kisaSure(sn: Int): String {
    val s = sn / 3600
    val d = (sn % 3600) / 60
    return if (s > 0) yazi(R.string.kisa_sa_dk, s, d) else yazi(R.string.kisa_dk, d)
}

fun sayacMetni(sn: Int): String = "%02d:%02d".format(sn / 60, sn % 60)
