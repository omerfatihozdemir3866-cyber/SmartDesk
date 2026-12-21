package com.smartdesk.app

import android.content.Context
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.SystemBarStyle
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.animation.AnimatedContent
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.togetherWith
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.statusBarsPadding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Insights
import androidx.compose.material.icons.rounded.PowerSettingsNew
import androidx.compose.material.icons.rounded.SpaceDashboard
import androidx.compose.material.icons.rounded.Tune
import androidx.compose.material.icons.rounded.Weekend
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.NavigationBarItemDefaults
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Snackbar
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import androidx.lifecycle.viewmodel.compose.viewModel
import com.smartdesk.app.data.Guncelleme
import com.smartdesk.app.data.Kimlik
import com.smartdesk.app.data.Sunucu
import com.smartdesk.app.ui.AyarlarEkrani
import com.smartdesk.app.ui.Baglanti
import com.smartdesk.app.ui.Dil
import com.smartdesk.app.ui.Etiket
import com.smartdesk.app.ui.GecmisEkrani
import com.smartdesk.app.ui.GirisEkrani
import com.smartdesk.app.ui.GuncellemePenceresi
import com.smartdesk.app.ui.KurulumEkrani
import com.smartdesk.app.ui.MainViewModel
import com.smartdesk.app.ui.PanelEkrani
import com.smartdesk.app.ui.UiDurum
import com.smartdesk.app.ui.yazi
import com.smartdesk.app.ui.theme.Arkaplan
import com.smartdesk.app.ui.theme.Amber
import com.smartdesk.app.ui.theme.Kirmizi
import com.smartdesk.app.ui.theme.Mavi
import com.smartdesk.app.ui.theme.MetinIkinci
import com.smartdesk.app.ui.theme.Mor
import com.smartdesk.app.ui.theme.SmartDeskTheme
import com.smartdesk.app.ui.theme.Yesil
import com.smartdesk.app.ui.theme.Yuzey
import com.smartdesk.app.ui.theme.Yuzey2

class MainActivity : ComponentActivity() {
    override fun attachBaseContext(b: Context) = super.attachBaseContext(Dil.uygula(b))

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge(
            statusBarStyle = SystemBarStyle.dark(android.graphics.Color.TRANSPARENT),
            navigationBarStyle = SystemBarStyle.dark(android.graphics.Color.TRANSPARENT),
        )
        setContent {
            SmartDeskTheme {
                val kurulu by Sunucu.hazir.collectAsStateWithLifecycle()
                val girisli by Kimlik.girisli.collectAsStateWithLifecycle()
                when {
                    !kurulu -> KurulumEkrani()
                    !girisli -> GirisEkrani()
                    else -> Uygulama()
                }
            }
        }
    }
}

private data class Sekme(val baslik: Int, val ikon: androidx.compose.ui.graphics.vector.ImageVector)

private val SEKMELER = listOf(
    Sekme(R.string.sekme_panel, Icons.Rounded.SpaceDashboard),
    Sekme(R.string.sekme_gecmis, Icons.Rounded.Insights),
    Sekme(R.string.sekme_ayarlar, Icons.Rounded.Tune),
)

@Composable
fun Uygulama(vm: MainViewModel = viewModel()) {
    val ui by vm.ui.collectAsStateWithLifecycle()
    var sekme by rememberSaveable { mutableIntStateOf(0) }
    val snackbar = remember { SnackbarHostState() }

    val baglam = LocalContext.current
    LaunchedEffect(Unit) { Guncelleme.denetle(sessiz = true) }   // açılışta bir kez, sessizce
    GuncellemePenceresi()
    LaunchedEffect(ui.bildirim) {
        ui.bildirim?.let {
            snackbar.showSnackbar(baglam.getString(it))
            vm.bildirimGosterildi()
        }
    }

    Scaffold(
        containerColor = Arkaplan,
        snackbarHost = {
            SnackbarHost(snackbar) {
                Snackbar(it, containerColor = Yuzey2, contentColor = Color.White, shape = RoundedCornerShape(16.dp))
            }
        },
        topBar = { UstBar(ui, vm::komut) },
        bottomBar = {
            NavigationBar(containerColor = Yuzey, tonalElevation = 0.dp) {
                SEKMELER.forEachIndexed { i, s ->
                    NavigationBarItem(
                        selected = sekme == i,
                        onClick = { sekme = i },
                        icon = { Icon(s.ikon, yazi(s.baslik)) },
                        label = { Text(yazi(s.baslik)) },
                        colors = NavigationBarItemDefaults.colors(
                            selectedIconColor = Color.White,
                            selectedTextColor = Color.White,
                            indicatorColor = Mor.copy(alpha = 0.35f),
                            unselectedIconColor = MetinIkinci,
                            unselectedTextColor = MetinIkinci,
                        )
                    )
                }
            }
        }
    ) { ic ->
        Box(Modifier.fillMaxSize().padding(ic)) {
            AnimatedContent(sekme, transitionSpec = { fadeIn() togetherWith fadeOut() }, label = "sekme") { s ->
                when (s) {
                    0 -> PanelEkrani(ui, vm::komut)
                    1 -> GecmisEkrani(ui, vm::gecmisiYukle, vm::ortamGunu)
                    else -> AyarlarEkrani(ui, vm::ayarlariKaydet, vm::ayarlariYukle, vm::komut, vm::cikisYap)
                }
            }
        }
    }
}

@Composable
private fun UstBar(ui: UiDurum, komut: (String, Int) -> Unit) {
    var kapatOnayi by remember { mutableStateOf(false) }
    if (kapatOnayi) {
        AlertDialog(
            onDismissRequest = { kapatOnayi = false },
            icon = { Icon(Icons.Rounded.PowerSettingsNew, contentDescription = null, tint = Kirmizi) },
            title = { Text(yazi(R.string.kapat_soru)) },
            text = { Text(yazi(R.string.kapat_aciklama)) },
            confirmButton = {
                TextButton(onClick = {
                    kapatOnayi = false
                    komut("kapat", R.string.k_kapat)
                }) { Text(yazi(R.string.kapat), color = Kirmizi) }
            },
            dismissButton = { TextButton(onClick = { kapatOnayi = false }) { Text(yazi(R.string.vazgec)) } },
            containerColor = Yuzey2,
        )
    }
    Row(
        Modifier
            .statusBarsPadding()
            .padding(horizontal = 20.dp, vertical = 14.dp),
        verticalAlignment = Alignment.CenterVertically
    ) {
        Box(
            Modifier
                .size(44.dp)
                .clip(RoundedCornerShape(14.dp))
                .background(Brush.linearGradient(listOf(Mor, Mavi))),
            contentAlignment = Alignment.Center
        ) {
            Icon(Icons.Rounded.Weekend, null, tint = Color.White)
        }
        Spacer(Modifier.width(12.dp))
        Column(Modifier.weight(1f)) {
            Text("SmartDesk", style = MaterialTheme.typography.headlineMedium)
            Text(yazi(R.string.alt_baslik), style = MaterialTheme.typography.labelMedium, color = MetinIkinci)
        }
        when {
            ui.baglanti == Baglanti.HATA -> Etiket(yazi(R.string.b_yok), Kirmizi, nokta = true)
            ui.baglanti == Baglanti.BAGLANIYOR -> Etiket(yazi(R.string.b_baglaniyor), Amber, nokta = true)
            ui.masaCevrimici -> Etiket(yazi(R.string.b_canli), Yesil, nokta = true)
            ui.masaKapatildi -> Etiket(yazi(R.string.b_kapatildi), MetinIkinci, nokta = true)
            else -> Etiket(yazi(R.string.b_kapali), MetinIkinci, nokta = true)
        }
        if (ui.masaCevrimici) {
            Spacer(Modifier.width(6.dp))
            IconButton(
                onClick = { kapatOnayi = true },
                modifier = Modifier
                    .size(40.dp)
                    .clip(RoundedCornerShape(12.dp))
                    .background(Kirmizi.copy(alpha = 0.15f))
            ) {
                Icon(Icons.Rounded.PowerSettingsNew, yazi(R.string.masayi_kapat), tint = Kirmizi)
            }
        }
    }
}
