package com.smartdesk.app.ui

import android.app.Activity
import android.content.Context
import android.content.ContextWrapper
import android.content.res.Configuration
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.unit.dp
import com.smartdesk.app.ui.theme.MetinIkinci
import com.smartdesk.app.ui.theme.Mor
import com.smartdesk.app.ui.theme.Yuzey2
import java.util.Locale

/** Elle seçilen dil. Seçim yapılmadıysa uygulama telefonun dilini kullanır. */
object Dil {
    private fun tercih(b: Context) = b.getSharedPreferences("dil", Context.MODE_PRIVATE)

    /** Etkinlik açılırken: seçilmiş dil varsa metinleri o dilde veren bağlam döner. */
    fun uygula(b: Context): Context {
        val kod = tercih(b).getString("kod", null) ?: return b
        val ayar = Configuration(b.resources.configuration)
        ayar.setLocale(Locale.forLanguageTag(kod))
        return b.createConfigurationContext(ayar)
    }

    fun sec(b: Context, kod: String) {
        tercih(b).edit().putString("kod", kod).apply()
        etkinlik(b)?.recreate()
    }

    private tailrec fun etkinlik(b: Context): Activity? = when (b) {
        is Activity -> b
        is ContextWrapper -> etkinlik(b.baseContext)
        else -> null
    }
}

// Dil adları çevrilmez: herkes kendi dilini kendi adıyla arar
private val DILLER = listOf("tr" to "Türkçe", "en" to "English")

@Composable
fun DilSecici(modifier: Modifier = Modifier) {
    val baglam = LocalContext.current
    DilDugmeleri(dil().language, modifier) { Dil.sec(baglam, it) }
}

/** Türkçe / English düğmeleri. Uygulamanın dili ve masanın LCD dili için. */
@Composable
fun DilDugmeleri(secili: String, modifier: Modifier = Modifier, sec: (String) -> Unit) {
    Row(modifier.clip(RoundedCornerShape(14.dp)).background(Yuzey2).padding(4.dp)) {
        DILLER.forEach { (kod, ad) ->
            val bu = kod == secili
            Text(
                ad,
                style = MaterialTheme.typography.labelLarge,
                color = if (bu) Color.White else MetinIkinci,
                modifier = Modifier
                    .clip(RoundedCornerShape(10.dp))
                    .background(if (bu) Mor else Color.Transparent)
                    .selectable(selected = bu, role = Role.RadioButton) { if (!bu) sec(kod) }
                    .padding(horizontal = 16.dp, vertical = 10.dp)
            )
        }
    }
}
