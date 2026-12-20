package com.nebula.smartdesk.ui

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
import com.nebula.smartdesk.data.Ayarlar
import com.nebula.smartdesk.data.FirebaseRepo
import com.nebula.smartdesk.ui.theme.Amber
import com.nebula.smartdesk.ui.theme.Indigo
import com.nebula.smartdesk.ui.theme.Mavi
import com.nebula.smartdesk.ui.theme.MetinIkinci
import com.nebula.smartdesk.ui.theme.Mor
import com.nebula.smartdesk.ui.theme.Pembe
import com.nebula.smartdesk.ui.theme.Turkuaz
import com.nebula.smartdesk.ui.theme.Yuzey2

@Composable
fun AyarlarEkrani(
    ui: UiDurum,
    kaydet: (Ayarlar) -> Unit,
    yenile: () -> Unit,
    komut: (String, String) -> Unit,
) {
    LaunchedEffect(Unit) { yenile() }
    val kayitli = ui.ayarlar ?: Ayarlar()
    var calisma by remember(kayitli) { mutableStateOf(kayitli.calismaDk.toFloat()) }
    var mola by remember(kayitli) { mutableStateOf(kayitli.molaDk.toFloat()) }
    var mesafe by remember(kayitli) { mutableStateOf(kayitli.mesafeCm.toFloat()) }
    var buzzer by remember(kayitli) { mutableStateOf(kayitli.buzzer) }
    var otoBaslat by remember(kayitli) { mutableStateOf(kayitli.otoBaslat) }

    val yeni = Ayarlar(calisma.toInt(), mola.toInt(), mesafe.toInt(), buzzer, otoBaslat)
    val degisti = yeni != kayitli

    Column(
        Modifier
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 20.dp)
    ) {
        Spacer(Modifier.height(8.dp))
        Text("Zamanlayıcı", style = MaterialTheme.typography.titleLarge)
        Spacer(Modifier.height(10.dp))

        Kart(Modifier.fillMaxWidth()) {
            Column {
                KaydiriciSatiri(Icons.Rounded.Timer, Mor, "Çalışma süresi", "${calisma.toInt()} dk",
                    calisma, 5f..90f, 16) { calisma = it }
                Spacer(Modifier.height(18.dp))
                KaydiriciSatiri(Icons.Rounded.Coffee, Turkuaz, "Mola süresi", "${mola.toInt()} dk",
                    mola, 1f..30f, 28) { mola = it }
                Spacer(Modifier.height(12.dp))
                Row {
                    HazirAyar("Pomodoro 25/5") { calisma = 25f; mola = 5f }
                    HazirAyar("Uzun 50/10") { calisma = 50f; mola = 10f }
                    HazirAyar("Kısa 15/3") { calisma = 15f; mola = 3f }
                }
            }
        }

        Spacer(Modifier.height(20.dp))
        Text("Masa", style = MaterialTheme.typography.titleLarge)
        Spacer(Modifier.height(10.dp))

        Kart(Modifier.fillMaxWidth()) {
            Column {
                KaydiriciSatiri(Icons.Rounded.Straighten, Indigo, "Algılama mesafesi", "${mesafe.toInt()} cm",
                    mesafe, 20f..150f, 12) { mesafe = it }
                Text(
                    "Ultrasonik sensör bu mesafeden yakın bir şey görürse öğrenci masada sayılır.",
                    style = MaterialTheme.typography.bodyMedium, color = MetinIkinci,
                    modifier = Modifier.padding(start = 52.dp)
                )
                Spacer(Modifier.height(18.dp))
                AnahtarSatiri(Icons.Rounded.AutoMode, Mavi, "Otomatik başlat",
                    "Masaya oturunca sayaç kendiliğinden başlar", otoBaslat) { otoBaslat = it }
                Spacer(Modifier.height(14.dp))
                AnahtarSatiri(if (buzzer) Icons.Rounded.Campaign else Icons.Rounded.VolumeOff, Amber, "Sesli uyarı",
                    "Mola zamanı buzzer ile bildirilir", buzzer) { buzzer = it }
            }
        }

        Spacer(Modifier.height(16.dp))
        GradyanDugme(
            if (ui.ayarKaydediliyor) "Gönderiliyor..." else if (degisti) "Kaydet ve masaya gönder" else "Ayarlar güncel",
            Icons.Rounded.Save, Mor, Mavi, Modifier.fillMaxWidth(), degisti && !ui.ayarKaydediliyor
        ) { kaydet(yeni) }

        Spacer(Modifier.height(10.dp))
        TextButton(onClick = { komut("bip", "Masaya bip komutu gönderildi") }, modifier = Modifier.fillMaxWidth()) {
            Text("Masayı test et (buzzer çalsın)")
        }
        TextButton(
            onClick = { komut("kapat", "Masaya kapatma komutu gönderildi") },
            enabled = ui.masaCevrimici,
            modifier = Modifier.fillMaxWidth()
        ) {
            Text("Masayı kapat", color = if (ui.masaCevrimici) com.nebula.smartdesk.ui.theme.Kirmizi else MetinIkinci)
        }

        Spacer(Modifier.height(16.dp))
        Text("Hakkında", style = MaterialTheme.typography.titleLarge)
        Spacer(Modifier.height(10.dp))
        Kart(Modifier.fillMaxWidth()) {
            Column {
                BilgiSatiri(Icons.Rounded.Person, Pembe, "omerfatihozdemir3866-cyber", "SmartDesk · Deneyap Takımlar Dönemi 2026")
                Spacer(Modifier.height(14.dp))
                BilgiSatiri(Icons.Rounded.Storage, Turkuaz, "Firebase Realtime Database",
                    FirebaseRepo.DB_URL.removePrefix("https://"))
            }
        }
        Spacer(Modifier.height(24.dp))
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
