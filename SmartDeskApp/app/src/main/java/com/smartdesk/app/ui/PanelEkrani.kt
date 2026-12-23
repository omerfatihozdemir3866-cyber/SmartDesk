package com.smartdesk.app.ui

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
import com.smartdesk.app.ui.theme.Yuzey2
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.smartdesk.app.R
import com.smartdesk.app.data.Durum
import com.smartdesk.app.ui.theme.Amber
import com.smartdesk.app.ui.theme.Indigo
import com.smartdesk.app.ui.theme.Kirmizi
import com.smartdesk.app.ui.theme.MetinIkinci
import com.smartdesk.app.ui.theme.Mavi
import com.smartdesk.app.ui.theme.Mor
import com.smartdesk.app.ui.theme.Pembe
import com.smartdesk.app.ui.theme.Turkuaz
import com.smartdesk.app.ui.theme.Turuncu
import com.smartdesk.app.ui.theme.Yesil
import com.smartdesk.app.ui.theme.modRenkleri

@Composable
fun PanelEkrani(ui: UiDurum, komut: (String, Int) -> Unit) {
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
            title = { Text(yazi(R.string.sifirla_soru)) },
            text = {
                Text(
                    if ((d.mod == "CALISMA" || d.mod == "DURAKLADI") && d.oturumSn >= 60)
                        yazi(R.string.sifirla_kayitli, d.oturumSn / 60)
                    else yazi(R.string.sifirla_bos)
                )
            },
            confirmButton = {
                TextButton(onClick = {
                    sifirlaOnayi = false
                    komut("sifirla", R.string.k_sifirla)
                }) { Text(yazi(R.string.sifirla), color = Kirmizi) }
            },
            dismissButton = {
                TextButton(onClick = { sifirlaOnayi = false }) { Text(yazi(R.string.vazgec)) }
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
                                if (ui.masaKapatildi) yazi(R.string.masa_kapatildi) else yazi(R.string.masa_cevrimdisi),
                                style = MaterialTheme.typography.titleMedium
                            )
                            Text(
                                when {
                                    uzaktanAcilir -> yazi(R.string.uykuda)
                                    ui.masaKapatildi -> yazi(R.string.ses_yok, gecenSure(ui.simdi - d.guncelleme))
                                    ui.durum == null -> yazi(R.string.veri_gelmedi)
                                    else -> yazi(R.string.son_veri, gecenSure(ui.simdi - d.guncelleme))
                                },
                                style = MaterialTheme.typography.bodyMedium, color = MetinIkinci
                            )
                        }
                    }
                    if (ui.masaKapatildi) {
                        Spacer(Modifier.height(12.dp))
                        GradyanDugme(yazi(R.string.masayi_ac), Icons.Rounded.PowerSettingsNew, Mor, Mavi, Modifier.fillMaxWidth(), uzaktanAcilir) {
                            komut("ac", R.string.k_ac)
                        }
                    }
                }
            }
        }

        // ---- Zamanlayıcı ----
        Kart(Modifier.fillMaxWidth()) {
            Column(Modifier.fillMaxWidth(), horizontalAlignment = Alignment.CenterHorizontally) {
                Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
                    Etiket(yazi(modBasligi(d.mod)), renk1, nokta = true)
                    Spacer(Modifier.weight(1f))
                    if (d.masada) Etiket(yazi(R.string.masada), Yesil, Icons.Rounded.Person)
                    else Etiket(yazi(R.string.masada_degil), MetinIkinci, Icons.Rounded.PersonOff)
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
                        Text(yazi(modAltMetni(d)), style = MaterialTheme.typography.bodyMedium, color = MetinIkinci)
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
                        "CALISMA" -> GradyanDugme(yazi(R.string.duraklat), Icons.Rounded.Pause, Amber, Turuncu, Modifier.weight(1f), cevrimici) {
                            komut("duraklat", R.string.k_duraklat)
                        }
                        "DURAKLADI" -> GradyanDugme(yazi(R.string.devam), Icons.Rounded.PlayArrow, Mor, Mavi, Modifier.weight(1f), cevrimici) {
                            komut("devam", R.string.k_devam)
                        }
                        "MOLA" -> GradyanDugme(yazi(R.string.mola_atla), Icons.Rounded.SkipNext, Turkuaz, Yesil, Modifier.weight(1f), cevrimici) {
                            komut("atla", R.string.k_atla)
                        }
                        else -> GradyanDugme(yazi(R.string.basla), Icons.Rounded.PlayArrow, Mor, Mavi, Modifier.weight(1f), cevrimici) {
                            komut("baslat", R.string.k_baslat)
                        }
                    }
                    IkincilDugme(Icons.Rounded.Coffee, yazi(R.string.molaya_gec), Turkuaz, cevrimici && d.mod != "MOLA") {
                        komut("mola", R.string.k_mola)
                    }
                    IkincilDugme(Icons.Rounded.RestartAlt, yazi(R.string.sifirla), Kirmizi, cevrimici) {
                        sifirlaOnayi = true
                    }
                }
            }
        }

        Spacer(Modifier.height(14.dp))

        // ---- Bugün özeti ----
        val bugun = ui.bugunOzeti
        Kart(Modifier.fillMaxWidth()) {
            Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
                IkonKutusu(Icons.Rounded.LocalFireDepartment, Turuncu, 44.dp)
                Spacer(Modifier.width(14.dp))
                Column(Modifier.weight(1f)) {
                    Text(yazi(R.string.bugun), style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
                    Text(sureMetni(bugun.calismaSn), style = MaterialTheme.typography.headlineMedium)
                }
                Column(horizontalAlignment = Alignment.End) {
                    Text(yazi(R.string.n_oturum, bugun.oturumSayisi), style = MaterialTheme.typography.labelLarge)
                    Text(yazi(R.string.n_mola, bugun.molaSayisi), style = MaterialTheme.typography.labelLarge, color = Turkuaz)
                }
            }
        }

        Spacer(Modifier.height(20.dp))
        Text(yazi(R.string.ortam), style = MaterialTheme.typography.titleLarge)
        Spacer(Modifier.height(10.dp))

        // ---- Ortam ölçümleri ----
        val isikAz = d.isik < 30
        val sicak = (d.sicaklik ?: 0.0) > 28
        val gurultulu = d.gurultu >= 4
        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            OlcumKarti(Modifier.weight(1f), Icons.Rounded.LightMode, Amber, yazi(R.string.isik), yuzde(d.isik),
                if (isikAz) yazi(R.string.yetersiz) else yazi(R.string.uygun), d.isik / 100f, isikAz)
            OlcumKarti(Modifier.weight(1f), Icons.Rounded.Thermostat, Turuncu, yazi(R.string.sicaklik),
                d.sicaklik?.let { derece(it) } ?: "--",
                when { d.sicaklik == null -> yazi(R.string.olculuyor); sicak -> yazi(R.string.sicak); d.sicaklik < 18 -> yazi(R.string.serin); else -> yazi(R.string.rahat) },
                d.sicaklik?.let { ((it - 10) / 25).toFloat() }, sicak)
        }
        Spacer(Modifier.height(12.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            OlcumKarti(Modifier.weight(1f), Icons.Rounded.WaterDrop, Mavi, yazi(R.string.nem),
                d.nem?.let { yuzde(it.toInt()) } ?: "--",
                when { d.nem == null -> yazi(R.string.olculuyor); d.nem < 30 -> yazi(R.string.kuru); d.nem > 65 -> yazi(R.string.nemli); else -> yazi(R.string.uygun) },
                d.nem?.let { (it / 100).toFloat() })
            OlcumKarti(Modifier.weight(1f), Icons.Rounded.GraphicEq, Pembe, yazi(R.string.gurultu),
                when { d.gurultu == 0 -> yazi(R.string.sessiz); gurultulu -> yazi(R.string.yuksek); else -> yazi(R.string.hafif) },
                yazi(R.string.ses_10sn, d.gurultu), (d.gurultu / 8f), gurultulu)
        }
        Spacer(Modifier.height(12.dp))
        OlcumKarti(Modifier.fillMaxWidth(), Icons.Rounded.Straighten, Indigo, yazi(R.string.uzaklik),
            d.mesafe?.let { "${it.toInt()} cm" } ?: yazi(R.string.olculemiyor),
            if (d.hareket) yazi(R.string.hareket) else yazi(R.string.ultrasonik))

        // ---- Öneri ----
        val oneri = oneriUret(d, bugun.calismaSn, isikAz, sicak, gurultulu)
        Spacer(Modifier.height(14.dp))
        Kart(Modifier.fillMaxWidth()) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                IkonKutusu(if (d.mod == "MOLA") Icons.Rounded.NotificationsActive else Icons.Rounded.Lightbulb, Mor)
                Spacer(Modifier.width(12.dp))
                Column {
                    Text(yazi(R.string.oneri), style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
                    Text(yazi(oneri), style = MaterialTheme.typography.bodyLarge.copy(fontWeight = FontWeight.Medium))
                }
            }
        }
        Spacer(Modifier.height(24.dp))
    }
}

private fun modBasligi(mod: String): Int = when (mod) {
    "CALISMA" -> R.string.m_calisma
    "MOLA" -> R.string.m_mola
    "DURAKLADI" -> R.string.m_durakladi
    "KAPALI" -> R.string.m_kapali
    else -> R.string.m_bekleme
}

private fun modAltMetni(d: Durum): Int = when (d.mod) {
    "CALISMA" -> if (d.masada) R.string.a_odaklan else R.string.a_don
    "MOLA" -> R.string.a_mola
    "DURAKLADI" -> R.string.a_durakladi
    "KAPALI" -> R.string.a_kapali
    else -> if (d.masada) R.string.a_hazir else R.string.a_otur
}

private fun oneriUret(d: Durum, bugunSn: Int, isikAz: Boolean, sicak: Boolean, gurultulu: Boolean): Int = when {
    d.mod == "MOLA" && d.masada -> R.string.o_mola_masada
    d.mod == "MOLA" -> R.string.o_mola
    isikAz -> R.string.o_isik
    gurultulu -> R.string.o_gurultu
    sicak -> R.string.o_sicak
    d.mod == "CALISMA" -> R.string.o_yolunda
    bugunSn > 7200 -> R.string.o_harika
    else -> R.string.o_otur
}

@Composable
fun gecenSure(ms: Long): String {
    val sn = (ms / 1000).coerceAtLeast(0)
    return when {
        sn < 60 -> yazi(R.string.sn, sn.toInt())
        sn < 3600 -> yazi(R.string.dk, sn / 60)
        sn < 86400 -> yazi(R.string.sa, sn / 3600)
        else -> yazi(R.string.gun, sn / 86400)
    }
}
