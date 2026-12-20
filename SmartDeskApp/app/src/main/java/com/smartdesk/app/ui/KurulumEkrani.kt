package com.smartdesk.app.ui

import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import com.smartdesk.app.R
import com.smartdesk.app.data.KurulumSonucu
import com.smartdesk.app.data.Sunucu
import com.smartdesk.app.ui.theme.MetinIkinci
import kotlinx.coroutines.launch

/** Genel APK'nın ilk açılışı: kullanıcı kendi Firebase projesini yazar. */
@Composable
fun KurulumEkrani() {
    var adres by rememberSaveable { mutableStateOf("") }
    var anahtar by rememberSaveable { mutableStateOf("") }
    var bekliyor by remember { mutableStateOf(false) }
    var hata by remember { mutableStateOf<Int?>(null) }
    val kapsam = rememberCoroutineScope()
    val hazir = adres.isNotBlank() && anahtar.isNotBlank() && !bekliyor

    fun devam() {
        if (!hazir) return
        bekliyor = true
        hata = null
        kapsam.launch {
            hata = when (Sunucu.kur(adres, anahtar)) {
                KurulumSonucu.TAMAM -> null
                KurulumSonucu.ADRES_HATALI -> R.string.kr_adres_hatali
                KurulumSonucu.ANAHTAR_HATALI -> R.string.kr_anahtar_hatali
                KurulumSonucu.BULUNAMADI -> R.string.kr_bulunamadi
                KurulumSonucu.AG_YOK -> R.string.g_ag_yok
            }
            bekliyor = false
        }
    }

    KarsilamaDuzeni(R.string.kr_aciklama) {
        OutlinedTextField(
            value = adres, onValueChange = { adres = it },
            modifier = Modifier.fillMaxWidth(),
            label = { Text(yazi(R.string.kr_adres)) }, singleLine = true,
            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Uri, imeAction = ImeAction.Next),
        )
        Spacer(Modifier.height(12.dp))
        OutlinedTextField(
            value = anahtar, onValueChange = { anahtar = it },
            modifier = Modifier.fillMaxWidth(),
            label = { Text(yazi(R.string.kr_anahtar)) }, singleLine = true,
            // Ascii: klavye büyük/küçük harfi kendiliğinden değiştirmesin
            keyboardOptions = KeyboardOptions(autoCorrectEnabled = false, keyboardType = KeyboardType.Ascii, imeAction = ImeAction.Done),
            keyboardActions = KeyboardActions(onDone = { devam() }),
        )
        HataYazisi(hata)
        Spacer(Modifier.height(22.dp))
        AnaDugme(if (bekliyor) R.string.kr_bekle else R.string.kr_devam, hazir) { devam() }
        Spacer(Modifier.height(18.dp))
        Text(
            yazi(R.string.kr_yardim), style = MaterialTheme.typography.bodySmall,
            color = MetinIkinci, textAlign = TextAlign.Center
        )
    }
}
