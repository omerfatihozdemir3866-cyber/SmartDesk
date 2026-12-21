package com.smartdesk.app.ui

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.width
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.SystemUpdate
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Icon
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.smartdesk.app.BuildConfig
import com.smartdesk.app.R
import com.smartdesk.app.data.Guncelleme
import com.smartdesk.app.data.Guncelleme.Durum
import com.smartdesk.app.data.Sunucu
import com.smartdesk.app.ui.theme.MetinIkinci
import com.smartdesk.app.ui.theme.Mor
import com.smartdesk.app.ui.theme.Yesil
import com.smartdesk.app.ui.theme.Yuzey2
import kotlinx.coroutines.launch

/** Yeni sürüm bulununca açılan pencere: indir, kur ya da sonra. */
@Composable
fun GuncellemePenceresi() {
    val durum by Guncelleme.durum.collectAsStateWithLifecycle()
    val baglam = LocalContext.current
    val kapsam = rememberCoroutineScope()
    if (Guncelleme.ertelendi) return
    val d = durum
    when (d) {
        is Durum.Yeni -> AlertDialog(
            onDismissRequest = Guncelleme::kapat,
            icon = { Icon(Icons.Rounded.SystemUpdate, null, tint = Mor) },
            title = { Text(yazi(R.string.gn_yeni_baslik, d.surum.ad)) },
            text = {
                Column {
                    Text(yazi(R.string.gn_yeni_metin, BuildConfig.VERSION_NAME, d.surum.ad))
                    if (Sunucu.gomulu) {
                        Spacer(Modifier.height(8.dp))
                        Text(yazi(R.string.gn_genel_not), color = MetinIkinci, style = MaterialTheme.typography.bodySmall)
                    }
                }
            },
            confirmButton = {
                TextButton(onClick = { kapsam.launch { Guncelleme.indirVeKur(baglam.applicationContext, d.surum) } }) {
                    Text(yazi(R.string.gn_indir))
                }
            },
            dismissButton = { TextButton(onClick = Guncelleme::kapat) { Text(yazi(R.string.gn_sonra)) } },
            containerColor = Yuzey2,
        )
        is Durum.Indiriliyor -> AlertDialog(
            onDismissRequest = {},
            icon = { Icon(Icons.Rounded.SystemUpdate, null, tint = Mor) },
            title = { Text(yazi(R.string.gn_indiriliyor, d.yuzde)) },
            text = { LinearProgressIndicator(progress = { d.yuzde / 100f }, modifier = Modifier.fillMaxWidth(), color = Mor) },
            confirmButton = {},
            containerColor = Yuzey2,
        )
        is Durum.Hazir -> AlertDialog(
            onDismissRequest = Guncelleme::kapat,
            icon = { Icon(Icons.Rounded.SystemUpdate, null, tint = Yesil) },
            title = { Text(yazi(R.string.gn_hazir_baslik, d.surum.ad)) },
            text = { Text(yazi(R.string.gn_hazir_metin)) },
            confirmButton = { TextButton(onClick = { Guncelleme.kur(baglam) }) { Text(yazi(R.string.gn_kur)) } },
            dismissButton = { TextButton(onClick = Guncelleme::kapat) { Text(yazi(R.string.gn_sonra)) } },
            containerColor = Yuzey2,
        )
        is Durum.Hata -> if (d.surum != null) AlertDialog(
            onDismissRequest = Guncelleme::kapat,
            icon = { Icon(Icons.Rounded.SystemUpdate, null, tint = MetinIkinci) },
            title = { Text(yazi(R.string.gn_hata_baslik)) },
            text = { Text(yazi(d.mesaj)) },
            confirmButton = { TextButton(onClick = { Guncelleme.sayfayiAc(baglam); Guncelleme.kapat() }) { Text(yazi(R.string.gn_tarayici)) } },
            dismissButton = { TextButton(onClick = Guncelleme::kapat) { Text(yazi(R.string.gn_kapat)) } },
            containerColor = Yuzey2,
        )
        else -> {}
    }
}

/** Ayarlar > Hakkında: sürüm numarası ve "Güncellemeleri denetle". */
@Composable
fun GuncellemeSatiri() {
    val durum by Guncelleme.durum.collectAsStateWithLifecycle()
    val kapsam = rememberCoroutineScope()
    val alt = when (val d = durum) {
        Durum.Denetleniyor -> yazi(R.string.gn_denetleniyor)
        Durum.Guncel -> yazi(R.string.gn_guncel)
        is Durum.Yeni -> yazi(R.string.gn_yeni_baslik, d.surum.ad)
        is Durum.Indiriliyor -> yazi(R.string.gn_indiriliyor, d.yuzde)
        is Durum.Hazir -> yazi(R.string.gn_hazir_baslik, d.surum.ad)
        is Durum.Hata -> yazi(d.mesaj)
        Durum.Bos -> yazi(R.string.gn_kaynak)
    }
    Row(verticalAlignment = Alignment.CenterVertically) {
        IkonKutusu(Icons.Rounded.SystemUpdate, Mor)
        Spacer(Modifier.width(12.dp))
        Column(Modifier.weight(1f)) {
            Text(yazi(R.string.gn_surum, BuildConfig.VERSION_NAME), style = MaterialTheme.typography.titleMedium)
            Text(alt, style = MaterialTheme.typography.bodyMedium, color = MetinIkinci)
        }
    }
    TextButton(
        onClick = {
            Guncelleme.ertelendi = false
            kapsam.launch { Guncelleme.denetle() }
        },
        enabled = durum !is Durum.Denetleniyor && durum !is Durum.Indiriliyor,
    ) { Text(yazi(R.string.gn_denetle), color = MetinIkinci) }
}
