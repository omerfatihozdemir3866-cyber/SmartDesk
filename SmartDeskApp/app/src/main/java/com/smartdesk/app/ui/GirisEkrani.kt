package com.smartdesk.app.ui

import androidx.annotation.StringRes
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.imePadding
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.systemBarsPadding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Weekend
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import com.smartdesk.app.R
import com.smartdesk.app.data.GirisSonucu
import com.smartdesk.app.data.Kimlik
import com.smartdesk.app.data.Sunucu
import com.smartdesk.app.ui.theme.Arkaplan
import com.smartdesk.app.ui.theme.Kirmizi
import com.smartdesk.app.ui.theme.Mavi
import com.smartdesk.app.ui.theme.MetinAna
import com.smartdesk.app.ui.theme.MetinIkinci
import com.smartdesk.app.ui.theme.Mor
import kotlinx.coroutines.launch

@Composable
fun GirisEkrani() {
    var eposta by rememberSaveable { mutableStateOf("") }
    var sifre by remember { mutableStateOf("") }          // bilerek kaydedilmez
    var bekliyor by remember { mutableStateOf(false) }
    var hata by remember { mutableStateOf<Int?>(null) }
    val kapsam = rememberCoroutineScope()
    val hazir = eposta.isNotBlank() && sifre.isNotEmpty() && !bekliyor

    fun gir() {
        if (!hazir) return
        bekliyor = true
        hata = null
        kapsam.launch {
            hata = when (Kimlik.giris(eposta, sifre)) {
                GirisSonucu.TAMAM -> null
                GirisSonucu.HATALI_BILGI -> R.string.g_hatali
                GirisSonucu.COK_DENEME -> R.string.g_cok_deneme
                GirisSonucu.AG_YOK -> R.string.g_ag_yok
                GirisSonucu.SUNUCU -> R.string.g_sunucu
            }
            bekliyor = false
        }
    }

    KarsilamaDuzeni(R.string.g_aciklama) {
        OutlinedTextField(
            value = eposta, onValueChange = { eposta = it },
            modifier = Modifier.fillMaxWidth(),
            label = { Text(yazi(R.string.g_eposta)) }, singleLine = true,
            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Email, imeAction = ImeAction.Next),
        )
        Spacer(Modifier.height(12.dp))
        OutlinedTextField(
            value = sifre, onValueChange = { sifre = it },
            modifier = Modifier.fillMaxWidth(),
            label = { Text(yazi(R.string.g_sifre)) }, singleLine = true,
            visualTransformation = PasswordVisualTransformation(),
            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Password, imeAction = ImeAction.Done),
            keyboardActions = KeyboardActions(onDone = { gir() }),
        )
        HataYazisi(hata)
        Spacer(Modifier.height(22.dp))
        AnaDugme(if (bekliyor) R.string.g_bekle else R.string.g_gir, hazir) { gir() }
        if (!Sunucu.gomulu) {
            Spacer(Modifier.height(8.dp))
            TextButton(onClick = { Sunucu.degistir() }, enabled = !bekliyor) {
                Text(yazi(R.string.kr_degistir), color = MetinIkinci)
            }
        }
    }
}

/** Giriş ve kurulum ekranlarının ortak düzeni: simge, ad, açıklama, altında form. */
@Composable
internal fun KarsilamaDuzeni(@StringRes aciklama: Int, form: @Composable ColumnScope.() -> Unit) {
    Column(
        Modifier
            .fillMaxSize()
            .background(Arkaplan)
            .systemBarsPadding()
            .imePadding()
            .verticalScroll(rememberScrollState())
            .padding(start = 28.dp, end = 28.dp, top = 16.dp, bottom = 64.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        DilSecici(Modifier.align(Alignment.End))
        Spacer(Modifier.height(32.dp))
        Box(
            Modifier
                .size(72.dp)
                .clip(RoundedCornerShape(22.dp))
                .background(Brush.linearGradient(listOf(Mor, Mavi))),
            contentAlignment = Alignment.Center
        ) {
            Icon(Icons.Rounded.Weekend, null, tint = Color.White, modifier = Modifier.size(38.dp))
        }
        Spacer(Modifier.height(18.dp))
        Text("SmartDesk", style = MaterialTheme.typography.headlineMedium, color = MetinAna)
        Spacer(Modifier.height(6.dp))
        Text(
            yazi(aciklama), style = MaterialTheme.typography.bodyMedium,
            color = MetinIkinci, textAlign = TextAlign.Center
        )
        Spacer(Modifier.height(28.dp))
        form()
    }
}

@Composable
internal fun HataYazisi(@StringRes hata: Int?) {
    if (hata == null) return
    Spacer(Modifier.height(12.dp))
    Text(yazi(hata), color = Kirmizi, style = MaterialTheme.typography.bodyMedium, textAlign = TextAlign.Center)
}

@Composable
internal fun AnaDugme(@StringRes metin: Int, etkin: Boolean, tikla: () -> Unit) {
    Button(
        onClick = tikla, enabled = etkin,
        modifier = Modifier.fillMaxWidth().height(52.dp),
        shape = RoundedCornerShape(16.dp),
        colors = ButtonDefaults.buttonColors(containerColor = Mor, contentColor = Color.White),
    ) {
        Text(yazi(metin))
    }
}
