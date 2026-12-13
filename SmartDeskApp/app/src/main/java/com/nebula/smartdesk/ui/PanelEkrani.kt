package com.nebula.smartdesk.ui

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.animateColorAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.CloudOff
import androidx.compose.material.icons.rounded.Coffee
import androidx.compose.material.icons.rounded.GraphicEq
import androidx.compose.material.icons.rounded.LightMode
import androidx.compose.material.icons.rounded.Lightbulb
import androidx.compose.material.icons.rounded.LocalFireDepartment
import androidx.compose.material.icons.rounded.NotificationsActive
import androidx.compose.material.icons.rounded.Pause
import androidx.compose.material.icons.rounded.Person
import androidx.compose.material.icons.rounded.PersonOff
import androidx.compose.material.icons.rounded.PlayArrow
import androidx.compose.material.icons.rounded.PowerSettingsNew
import androidx.compose.material.icons.rounded.RestartAlt
import androidx.compose.material.icons.rounded.SkipNext
import androidx.compose.material.icons.rounded.Straighten
import androidx.compose.material.icons.rounded.Thermostat
import androidx.compose.material.icons.rounded.WaterDrop
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import com.nebula.smartdesk.ui.theme.Yuzey2
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.nebula.smartdesk.data.Durum
import com.nebula.smartdesk.ui.theme.Amber
import com.nebula.smartdesk.ui.theme.Indigo
import com.nebula.smartdesk.ui.theme.Kirmizi
import com.nebula.smartdesk.ui.theme.MetinIkinci
import com.nebula.smartdesk.ui.theme.Mavi
import com.nebula.smartdesk.ui.theme.Mor
import com.nebula.smartdesk.ui.theme.Pembe
import com.nebula.smartdesk.ui.theme.Turkuaz
import com.nebula.smartdesk.ui.theme.Turuncu
import com.nebula.smartdesk.ui.theme.Yesil
import com.nebula.smartdesk.ui.theme.modRenkleri

@Composable
fun PanelEkrani(ui: UiDurum, komut: (String, String) -> Unit) {
    val d = ui.durum ?: Durum()
    val cevrimici = ui.masaCevrimici
    val (r1, r2) = modRenkleri(d.mod)
    val renk1 by animateColorAsState(r1, label = "r1")
    val renk2 by animateColorAsState(r2, label = "r2")
    var sifirlaOnayi by remember { mutableStateOf(false) }

    if (sifirlaOnayi) {
        AlertDialog(
            onDismissRequest = { sifirlaOnayi = false },
            icon = { Icon(Icons.Rounded.RestartAlt, contentDescription = null, tint = Kirmizi) },
            title = { Text("Oturum sıfırlansın mı?") },
            text = {
                Text(
                    if ((d.mod == "CALISMA" || d.mod == "DURAKLADI") && d.oturumSn >= 60)
                        "Sayaç başa döner. Şu ana kadarki ${d.oturumSn / 60} dakikalık çalışma yarıda kalmış oturum olarak kaydedilir."
                    else "Sayaç başa döner ve masa beklemeye geçer."
                )
            },
            confirmButton = {
                TextButton(onClick = {
                    sifirlaOnayi = false
                    komut("sifirla", "Oturum sıfırlandı")
                }) { Text("Sıfırla", color = Kirmizi) }
            },
            dismissButton = {
                TextButton(onClick = { sifirlaOnayi = false }) { Text("Vazgeç") }
            },
            containerColor = Yuzey2,
        )
    }

    Column(
        Modifier
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 20.dp)
    ) {
        Spacer(Modifier.height(8.dp))

        AnimatedVisibility(!cevrimici) {
            Kart(Modifier.fillMaxWidth().padding(bottom = 14.dp)) {
                // Kapalı masa 20 sn'de bir "buradayım" der; 60 sn içinde ses geldiyse uzaktan açılabilir
                val uzaktanAcilir = ui.masaKapatildi && ui.simdi - d.guncelleme < 60_000
                Column {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        IkonKutusu(if (ui.masaKapatildi) Icons.Rounded.PowerSettingsNew else Icons.Rounded.CloudOff, Kirmizi)
                        Spacer(Modifier.width(12.dp))
                        Column {
                            Text(
                                if (ui.masaKapatildi) "Masa kapatıldı" else "Masa çevrimdışı",
                                style = MaterialTheme.typography.titleMedium
                            )
                            Text(
                                when {
                                    uzaktanAcilir -> "Masa uykuda. Buradan ya da dokunmatik tuşa 2 sn basılı tutarak açabilirsin."
                                    ui.masaKapatildi -> "Masadan ${gecenSure(ui.simdi - d.guncelleme)}dır ses yok. Gücü kesilmiş olabilir."
                                    ui.durum == null -> "Masadan henüz veri gelmedi. Deneyap Kart açık ve Wi-Fi'ye bağlı mı?"
                                    else -> "Son veri ${gecenSure(ui.simdi - d.guncelleme)} önce geldi."
                                },
                                style = MaterialTheme.typography.bodyMedium, color = MetinIkinci
                            )
                        }
                    }
                    if (ui.masaKapatildi) {
                        Spacer(Modifier.height(12.dp))
                        GradyanDugme("Masayı aç", Icons.Rounded.PowerSettingsNew, Mor, Mavi, Modifier.fillMaxWidth(), uzaktanAcilir) {
                            komut("ac", "Açma komutu gönderildi")
                        }
                    }
                }
            }
        }

        // ---- Zamanlayıcı ----
        Kart(Modifier.fillMaxWidth()) {
            Column(Modifier.fillMaxWidth(), horizontalAlignment = Alignment.CenterHorizontally) {
                Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
                    Etiket(modBasligi(d.mod), renk1, nokta = true)
                    Spacer(Modifier.weight(1f))
                    if (d.masada) Etiket("Masada", Yesil, Icons.Rounded.Person)
                    else Etiket("Masada değil", MetinIkinci, Icons.Rounded.PersonOff)
                }
                Spacer(Modifier.height(18.dp))

                val kalan = ui.tahminiKalanSn
                val oran = if (d.hedefSn > 0) kalan.toFloat() / d.hedefSn else 1f
                IlerlemeHalkasi(oran, renk1, renk2, Modifier.size(250.dp)) {
                    Column(horizontalAlignment = Alignment.CenterHorizontally) {
                        Text(
                            sayacMetni(kalan),
                            style = MaterialTheme.typography.displayLarge.copy(fontSize = 56.sp)
                        )
                        Text(modAltMetni(d), style = MaterialTheme.typography.bodyMedium, color = MetinIkinci)
                    }
                }
                Spacer(Modifier.height(20.dp))

                // ---- Düğmeler ----
                Row(
                    Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(12.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    when (d.mod) {
                        "CALISMA" -> GradyanDugme("Duraklat", Icons.Rounded.Pause, Amber, Turuncu, Modifier.weight(1f), cevrimici) {
                            komut("duraklat", "Duraklatma komutu gönderildi")
                        }
                        "DURAKLADI" -> GradyanDugme("Devam et", Icons.Rounded.PlayArrow, Mor, Mavi, Modifier.weight(1f), cevrimici) {
                            komut("devam", "Devam komutu gönderildi")
                        }
                        "MOLA" -> GradyanDugme("Molayı atla", Icons.Rounded.SkipNext, Turkuaz, Yesil, Modifier.weight(1f), cevrimici) {
                            komut("atla", "Mola atlandı")
                        }
                        else -> GradyanDugme("Çalışmaya başla", Icons.Rounded.PlayArrow, Mor, Mavi, Modifier.weight(1f), cevrimici) {
                            komut("baslat", "Başlatma komutu gönderildi")
                        }
                    }
                    IkincilDugme(Icons.Rounded.Coffee, "Molaya geç", Turkuaz, cevrimici && d.mod != "MOLA") {
                        komut("mola", "Mola başlatıldı")
                    }
                    IkincilDugme(Icons.Rounded.RestartAlt, "Sıfırla", Kirmizi, cevrimici) {
                        sifirlaOnayi = true
                    }
                }
            }
        }

        Spacer(Modifier.height(14.dp))

        // ---- Bugün özeti ----
        Kart(Modifier.fillMaxWidth()) {
            Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
                IkonKutusu(Icons.Rounded.LocalFireDepartment, Turuncu, 44.dp)
                Spacer(Modifier.width(14.dp))
                Column(Modifier.weight(1f)) {
                    Text("Bugün", style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
                    Text(sureMetni(d.bugunCalismaSn), style = MaterialTheme.typography.headlineMedium)
                }
                Column(horizontalAlignment = Alignment.End) {
                    Text("${d.bugunOturum} oturum", style = MaterialTheme.typography.labelLarge)
                    Text("${d.bugunMola} mola", style = MaterialTheme.typography.labelLarge, color = Turkuaz)
                }
            }
        }

        Spacer(Modifier.height(20.dp))
        Text("Ortam", style = MaterialTheme.typography.titleLarge)
        Spacer(Modifier.height(10.dp))

        // ---- Ortam ölçümleri ----
        val isikAz = d.isik < 30
        val sicak = (d.sicaklik ?: 0.0) > 28
        val gurultulu = d.gurultu >= 4
        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            OlcumKarti(Modifier.weight(1f), Icons.Rounded.LightMode, Amber, "Işık", "%${d.isik}",
                if (isikAz) "Yetersiz" else "Uygun", d.isik / 100f, isikAz)
            OlcumKarti(Modifier.weight(1f), Icons.Rounded.Thermostat, Turuncu, "Sıcaklık",
                d.sicaklik?.let { "%.1f°C".format(it) } ?: "--",
                when { d.sicaklik == null -> "Ölçülüyor"; sicak -> "Sıcak"; d.sicaklik < 18 -> "Serin"; else -> "Rahat" },
                d.sicaklik?.let { ((it - 10) / 25).toFloat() }, sicak)
        }
        Spacer(Modifier.height(12.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            OlcumKarti(Modifier.weight(1f), Icons.Rounded.WaterDrop, Mavi, "Nem",
                d.nem?.let { "%${it.toInt()}" } ?: "--",
                when { d.nem == null -> "Ölçülüyor"; d.nem < 30 -> "Kuru"; d.nem > 65 -> "Nemli"; else -> "Uygun" },
                d.nem?.let { (it / 100).toFloat() })
            OlcumKarti(Modifier.weight(1f), Icons.Rounded.GraphicEq, Pembe, "Gürültü",
                when { d.gurultu == 0 -> "Sessiz"; gurultulu -> "Yüksek"; else -> "Hafif" },
                "${d.gurultu} ses / 10 sn", (d.gurultu / 8f), gurultulu)
        }
        Spacer(Modifier.height(12.dp))
        OlcumKarti(Modifier.fillMaxWidth(), Icons.Rounded.Straighten, Indigo, "Masaya uzaklık",
            d.mesafe?.let { "${it.toInt()} cm" } ?: "Ölçülemiyor",
            if (d.hareket) "Hareket algılandı" else "Ultrasonik sensör")

        // ---- Öneri ----
        val oneri = oneriUret(d, isikAz, sicak, gurultulu)
        Spacer(Modifier.height(14.dp))
        Kart(Modifier.fillMaxWidth()) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                IkonKutusu(if (d.mod == "MOLA") Icons.Rounded.NotificationsActive else Icons.Rounded.Lightbulb, Mor)
                Spacer(Modifier.width(12.dp))
                Column {
                    Text("SmartDesk önerisi", style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
                    Text(oneri, style = MaterialTheme.typography.bodyLarge.copy(fontWeight = FontWeight.Medium))
                }
            }
        }
        Spacer(Modifier.height(24.dp))
    }
}

private fun modBasligi(mod: String) = when (mod) {
    "CALISMA" -> "Çalışılıyor"
    "MOLA" -> "Mola"
    "DURAKLADI" -> "Duraklatıldı"
    "KAPALI" -> "Kapalı"
    else -> "Beklemede"
}

private fun modAltMetni(d: Durum) = when (d.mod) {
    "CALISMA" -> if (d.masada) "odaklan, yapabilirsin" else "masaya dön"
    "MOLA" -> "kalk, esne, su iç"
    "DURAKLADI" -> "oturum duraklatıldı"
    "KAPALI" -> "masa kapalı"
    else -> if (d.masada) "başlamak için hazır" else "masaya oturunca başlar"
}

private fun oneriUret(d: Durum, isikAz: Boolean, sicak: Boolean, gurultulu: Boolean): String = when {
    d.mod == "MOLA" && d.masada -> "Mola zamanı! Masadan kalkıp birkaç dakika hareket et."
    d.mod == "MOLA" -> "Güzel mola. Gözlerini dinlendir, biraz su iç."
    isikAz -> "Ortam ışığı düşük. Gözlerini yormamak için masa lambanı aç."
    gurultulu -> "Ortam gürültülü. Kulaklık takmayı ya da daha sakin bir yere geçmeyi dene."
    sicak -> "Ortam biraz sıcak. Odayı havalandırmak odaklanmana yardımcı olur."
    d.mod == "CALISMA" -> "Her şey yolunda. Telefonu bir kenara bırak ve odaklan."
    d.bugunCalismaSn > 7200 -> "Bugün harika çalıştın! Düzenli molalar vermeyi unutma."
    else -> "Masaya oturduğunda çalışma sayacı otomatik başlar."
}

fun gecenSure(ms: Long): String {
    val sn = (ms / 1000).coerceAtLeast(0)
    return when {
        sn < 60 -> "$sn sn"
        sn < 3600 -> "${sn / 60} dk"
        sn < 86400 -> "${sn / 3600} sa"
        else -> "${sn / 86400} gün"
    }
}
