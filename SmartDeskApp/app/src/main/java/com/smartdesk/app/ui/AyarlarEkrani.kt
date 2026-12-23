package com.smartdesk.app.ui

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.AutoMode
import androidx.compose.material.icons.rounded.Campaign
import androidx.compose.material.icons.rounded.Coffee
import androidx.compose.material.icons.rounded.Person
import androidx.compose.material.icons.rounded.Save
import androidx.compose.material.icons.rounded.Storage
import androidx.compose.material.icons.rounded.Straighten
import androidx.compose.material.icons.rounded.Timer
import androidx.compose.material.icons.rounded.Translate
import androidx.compose.material.icons.rounded.VolumeOff
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Slider
import androidx.compose.material3.SliderDefaults
import androidx.compose.material3.Switch
import androidx.compose.material3.SwitchDefaults
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.unit.dp
import com.smartdesk.app.R
import com.smartdesk.app.data.Ayarlar
import com.smartdesk.app.data.Kimlik
import com.smartdesk.app.data.Sunucu
import com.smartdesk.app.ui.theme.Amber
import com.smartdesk.app.ui.theme.Indigo
import com.smartdesk.app.ui.theme.Mavi
import com.smartdesk.app.ui.theme.MetinIkinci
import com.smartdesk.app.ui.theme.Mor
import com.smartdesk.app.ui.theme.Pembe
import com.smartdesk.app.ui.theme.Turkuaz
import com.smartdesk.app.ui.theme.Yuzey2
import kotlin.math.roundToInt

@Composable
fun AyarlarEkrani(
    ui: UiDurum,
    kaydet: (Ayarlar) -> Unit,
    yenile: () -> Unit,
    komut: (String, Int) -> Unit,
    cikis: () -> Unit,
) {
    LaunchedEffect(Unit) { yenile() }
    Column(
        Modifier
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 20.dp)
    ) {
        Spacer(Modifier.height(8.dp))
        // Ayarlar okunmadan düzenletme: varsayılanlar gerçek ayarların üstüne yazılırdı
        if (ui.ayarlar != null) MasaAyarlari(ui, ui.ayarlar, kaydet) else AyarlarYok(ui.ayarHatasi, yenile)

        Spacer(Modifier.height(10.dp))
        TextButton(onClick = { komut("bip", R.string.k_bip) }, modifier = Modifier.fillMaxWidth()) {
            Text(yazi(R.string.test))
        }
        TextButton(
            onClick = { komut("kapat", R.string.k_kapat) },
            enabled = ui.masaCevrimici,
            modifier = Modifier.fillMaxWidth()
        ) {
            Text(yazi(R.string.masayi_kapat), color = if (ui.masaCevrimici) com.smartdesk.app.ui.theme.Kirmizi else MetinIkinci)
        }

        Spacer(Modifier.height(16.dp))
        Text(yazi(R.string.dil_baslik), style = MaterialTheme.typography.titleLarge)
        Spacer(Modifier.height(10.dp))
        DilSecici()

        Spacer(Modifier.height(16.dp))
        Text(yazi(R.string.hakkinda), style = MaterialTheme.typography.titleLarge)
        Spacer(Modifier.height(10.dp))
        Kart(Modifier.fillMaxWidth()) {
            Column {
                BilgiSatiri(Icons.Rounded.Person, Pembe, "omerfatihozdemir3866-cyber", yazi(R.string.program))
                Spacer(Modifier.height(14.dp))
                BilgiSatiri(Icons.Rounded.Storage, Turkuaz, "Firebase Realtime Database",
                    yazi(if (Kimlik.gerekli) R.string.g_acik else R.string.g_kapali))
                if (Kimlik.gerekli) {
                    Spacer(Modifier.height(6.dp))
                    TextButton(onClick = cikis) { Text(yazi(R.string.g_cikis), color = MetinIkinci) }
                }
                if (!Sunucu.gomulu) {
                    TextButton(onClick = { Sunucu.degistir() }) { Text(yazi(R.string.kr_degistir), color = MetinIkinci) }
                }
                Spacer(Modifier.height(10.dp))
                GuncellemeSatiri()
            }
        }
        Spacer(Modifier.height(24.dp))
    }
}

/** Ayarlar henüz okunamadı: bekle ya da yeniden dene. */
@Composable
private fun AyarlarYok(hata: Boolean, yenile: () -> Unit) {
    Kart(Modifier.fillMaxWidth()) {
        Column {
            Text(yazi(if (hata) R.string.h_ayar_oku else R.string.yukleniyor),
                style = MaterialTheme.typography.bodyMedium, color = MetinIkinci)
            if (hata) TextButton(onClick = yenile) { Text(yazi(R.string.yenile)) }
        }
    }
}

@Composable
private fun MasaAyarlari(ui: UiDurum, kayitli: Ayarlar, kaydet: (Ayarlar) -> Unit) {
    var calisma by remember(kayitli) { mutableStateOf(kayitli.calismaDk.toFloat()) }
    var mola by remember(kayitli) { mutableStateOf(kayitli.molaDk.toFloat()) }
    var mesafe by remember(kayitli) { mutableStateOf(kayitli.mesafeCm.toFloat()) }
    var buzzer by remember(kayitli) { mutableStateOf(kayitli.buzzer) }
    var otoBaslat by remember(kayitli) { mutableStateOf(kayitli.otoBaslat) }
    var lcdDil by remember(kayitli) { mutableStateOf(kayitli.lcdDil) }

    val yeni = Ayarlar(calisma.roundToInt(), mola.roundToInt(), mesafe.roundToInt(), buzzer, otoBaslat, lcdDil)
    val degisti = yeni != kayitli

    Column {
        Text(yazi(R.string.zamanlayici), style = MaterialTheme.typography.titleLarge)
        Spacer(Modifier.height(10.dp))

        Kart(Modifier.fillMaxWidth()) {
            Column {
                KaydiriciSatiri(Icons.Rounded.Timer, Mor, yazi(R.string.calisma_suresi), yazi(R.string.dk, calisma.roundToInt()),
                    calisma, 5f..90f, 16) { calisma = it }
                Spacer(Modifier.height(18.dp))
                KaydiriciSatiri(Icons.Rounded.Coffee, Turkuaz, yazi(R.string.mola_suresi), yazi(R.string.dk, mola.roundToInt()),
                    mola, 1f..30f, 28) { mola = it }
                Spacer(Modifier.height(12.dp))
                Row {
                    HazirAyar("Pomodoro 25/5") { calisma = 25f; mola = 5f }
                    HazirAyar(yazi(R.string.uzun)) { calisma = 50f; mola = 10f }
                    HazirAyar(yazi(R.string.kisa)) { calisma = 15f; mola = 3f }
                }
            }
        }

        Spacer(Modifier.height(20.dp))
        Text(yazi(R.string.masa), style = MaterialTheme.typography.titleLarge)
        Spacer(Modifier.height(10.dp))

        Kart(Modifier.fillMaxWidth()) {
            Column {
                KaydiriciSatiri(Icons.Rounded.Straighten, Indigo, yazi(R.string.algilama), "${mesafe.roundToInt()} cm",
                    mesafe, 20f..150f, 12) { mesafe = it }
                Text(
                    yazi(R.string.algilama_alt),
                    style = MaterialTheme.typography.bodyMedium, color = MetinIkinci,
                    modifier = Modifier.padding(start = 52.dp)
                )
                Spacer(Modifier.height(18.dp))
                AnahtarSatiri(Icons.Rounded.AutoMode, Mavi, yazi(R.string.oto),
                    yazi(R.string.oto_alt), otoBaslat) { otoBaslat = it }
                Spacer(Modifier.height(14.dp))
                AnahtarSatiri(if (buzzer) Icons.Rounded.Campaign else Icons.Rounded.VolumeOff, Amber, yazi(R.string.sesli),
                    yazi(R.string.sesli_alt), buzzer) { buzzer = it }
                Spacer(Modifier.height(14.dp))
                Row(verticalAlignment = Alignment.CenterVertically) {
                    IkonKutusu(Icons.Rounded.Translate, Pembe)
                    Spacer(Modifier.width(12.dp))
                    Column(Modifier.weight(1f)) {
                        Text(yazi(R.string.lcd_dili), style = MaterialTheme.typography.titleMedium)
                        Text(yazi(R.string.lcd_dili_alt), style = MaterialTheme.typography.bodyMedium, color = MetinIkinci)
                    }
                }
                Spacer(Modifier.height(8.dp))
                // Bulutta henüz seçim yoksa masa varsayılan olarak İngilizce açılır (SmartDesk.ino: LCD_ENGLISH 1)
                DilDugmeleri(lcdDil ?: "en", Modifier.padding(start = 52.dp)) { lcdDil = it }
            }
        }

        Spacer(Modifier.height(16.dp))
        GradyanDugme(
            if (ui.ayarKaydediliyor) yazi(R.string.gonderiliyor) else if (degisti) yazi(R.string.kaydet) else yazi(R.string.guncel),
            Icons.Rounded.Save, Mor, Mavi, Modifier.fillMaxWidth(), degisti && !ui.ayarKaydediliyor
        ) { kaydet(yeni) }

    }
}

@Composable
private fun KaydiriciSatiri(
    ikon: ImageVector, renk: Color, baslik: String, deger: String,
    v: Float, aralik: ClosedFloatingPointRange<Float>, adim: Int, degis: (Float) -> Unit,
) {
    Column {
        Row(verticalAlignment = Alignment.CenterVertically) {
            IkonKutusu(ikon, renk)
            Spacer(Modifier.width(12.dp))
            Text(baslik, style = MaterialTheme.typography.titleMedium, modifier = Modifier.weight(1f))
            Spacer(Modifier.width(8.dp))
            Text(deger, style = MaterialTheme.typography.titleMedium, color = renk, maxLines = 1, softWrap = false)
        }
        Slider(
            value = v, onValueChange = degis, valueRange = aralik, steps = adim,
            modifier = Modifier.padding(start = 52.dp),
            colors = SliderDefaults.colors(
                thumbColor = renk, activeTrackColor = renk, inactiveTrackColor = Yuzey2,
                activeTickColor = Color.Transparent, inactiveTickColor = Color.Transparent
            )
        )
    }
}

@Composable
private fun AnahtarSatiri(ikon: ImageVector, renk: Color, baslik: String, alt: String, acik: Boolean, degis: (Boolean) -> Unit) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        IkonKutusu(ikon, renk)
        Spacer(Modifier.width(12.dp))
        Column(Modifier.weight(1f)) {
            Text(baslik, style = MaterialTheme.typography.titleMedium)
            Text(alt, style = MaterialTheme.typography.bodyMedium, color = MetinIkinci)
        }
        Switch(
            acik, degis,
            colors = SwitchDefaults.colors(checkedTrackColor = renk, uncheckedTrackColor = Yuzey2)
        )
    }
}

@Composable
private fun BilgiSatiri(ikon: ImageVector, renk: Color, baslik: String, alt: String) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        IkonKutusu(ikon, renk)
        Spacer(Modifier.width(12.dp))
        Column {
            Text(baslik, style = MaterialTheme.typography.titleMedium)
            Text(alt, style = MaterialTheme.typography.bodyMedium, color = MetinIkinci)
        }
    }
}

@Composable
private fun HazirAyar(metin: String, sec: () -> Unit) {
    TextButton(onClick = sec) { Text(metin, style = MaterialTheme.typography.labelMedium) }
}
