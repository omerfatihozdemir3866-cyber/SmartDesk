package com.smartdesk.app.data

import android.content.Context
import android.content.SharedPreferences
import com.smartdesk.app.BuildConfig
import java.net.HttpURLConnection
import java.net.URL
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.withContext

enum class KurulumSonucu { TAMAM, ADRES_HATALI, ANAHTAR_HATALI, BULUNAMADI, AG_YOK }

/**
 * Uygulamanın bağlandığı Firebase projesi.
 * APK adresle derlendiyse o kullanılır; genel APK'da herkes ilk açılışta kendi projesini yazar.
 */
object Sunucu {
    /** Adres APK'ya derlemede konmuşsa kurulum ekranı hiç gösterilmez. */
    val gomulu: Boolean = BuildConfig.FIREBASE_URL.isNotBlank()

    @Volatile var url: String = BuildConfig.FIREBASE_URL
        private set
    @Volatile var apiKey: String = BuildConfig.FIREBASE_API_KEY
        private set

    private val _hazir = MutableStateFlow(gomulu)
    val hazir: StateFlow<Boolean> = _hazir.asStateFlow()

    private var tercih: SharedPreferences? = null

    fun baslat(baglam: Context) {
        if (gomulu) return
        val t = baglam.getSharedPreferences("sunucu", Context.MODE_PRIVATE)
        tercih = t
        url = t.getString("url", "") ?: ""
        apiKey = t.getString("apiKey", "") ?: ""
        _hazir.value = url.isNotEmpty() && apiKey.isNotEmpty()
    }

    /** Yazılanları denetler, veritabanının gerçekten var olduğuna bakar ve kaydeder. */
    suspend fun kur(adres: String, anahtar: String): KurulumSonucu {
        val u = adresDuzelt(adres) ?: return KurulumSonucu.ADRES_HATALI
        val a = anahtar.trim()
        if (!anahtarUygun(a)) return KurulumSonucu.ANAHTAR_HATALI
        val kod = yokla(u) ?: return KurulumSonucu.AG_YOK
        // 401: kurallar kapalı (olması gereken), 200: kurallar açık. İkisi de veritabanı var demek.
        if (kod != 200 && kod != 401) return KurulumSonucu.BULUNAMADI
        url = u
        apiKey = a
        tercih?.edit()?.putString("url", u)?.putString("apiKey", a)?.apply()
        Kimlik.cikis()          // önceki projeden kalan oturum yeni projede geçmez
        _hazir.value = true
        return KurulumSonucu.TAMAM
    }

    /** Kayıtlı projeyi unutur; kurulum ekranı yeniden açılır. */
    fun degistir() {
        if (gomulu) return
        _hazir.value = false
        Kimlik.cikis()
        url = ""
        apiKey = ""
        tercih?.edit()?.clear()?.apply()
    }

    private suspend fun yokla(u: String): Int? = withContext(Dispatchers.IO) {
        try {
            val c = URL("$u/smartdesk/durum/mod.json").openConnection() as HttpURLConnection
            c.connectTimeout = 10_000
            c.readTimeout = 10_000
            try { c.responseCode } finally { c.disconnect() }
        } catch (e: Exception) {
            null
        }
    }

    /** "ornek-default-rtdb.firebaseio.com/" -> "https://ornek-default-rtdb.firebaseio.com"; Firebase adresi değilse null. */
    internal fun adresDuzelt(yazi: String): String? {
        val s = yazi.trim().lowercase(java.util.Locale.ROOT).removePrefix("https://").trimEnd('/')
        return if (ADRES.matches(s)) "https://$s" else null
    }

    internal fun anahtarUygun(a: String): Boolean = ANAHTAR.matches(a)

    private val ADRES = Regex("""[a-z0-9-]+(\.firebaseio\.com|\.[a-z0-9-]+\.firebasedatabase\.app)""")
    private val ANAHTAR = Regex("""[A-Za-z0-9_-]{30,60}""")
}
