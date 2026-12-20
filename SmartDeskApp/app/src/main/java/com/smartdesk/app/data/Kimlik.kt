package com.smartdesk.app.data

import java.net.HttpURLConnection
import java.net.URL
import java.net.URLEncoder
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.withContext
import org.json.JSONObject

enum class GirisSonucu { TAMAM, HATALI_BILGI, COK_DENEME, AG_YOK, SUNUCU }

/**
 * Firebase Authentication (e-posta + şifre), REST ile.
 * Adresle derlenmiş APK'da API anahtarı yoksa giriş istenmez, istekler kimliksiz gider.
 * Şifre hiçbir yere kaydedilmez; yalnızca yenileme anahtarı şifreli saklanır.
 */
object Kimlik {
    val gerekli: Boolean get() = Sunucu.apiKey.isNotBlank()

    private val _girisli = MutableStateFlow(Sunucu.gomulu && !gerekli)
    val girisli: StateFlow<Boolean> = _girisli.asStateFlow()

    private var depo: JetonDeposu? = null
    private val kilit = Mutex()
    @Volatile private var yenileme: String? = null
    @Volatile private var jeton: String? = null
    @Volatile private var jetonBitis = 0L

    internal data class Oturum(val jeton: String, val yenileme: String, val sureSn: Long)

    fun baslat(d: JetonDeposu) {
        depo = d
        if (!gerekli) return    // kurulum yapılmamış ya da giriş kullanılmıyor
        yenileme = d.oku()
        _girisli.value = yenileme != null
    }

    suspend fun giris(eposta: String, sifre: String): GirisSonucu = kilit.withLock {
        val govde = JSONObject().put("email", eposta.trim()).put("password", sifre).put("returnSecureToken", true)
        val (kod, metin) = gonder(
            "https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=${Sunucu.apiKey}",
            "application/json", govde.toString()
        ) ?: return@withLock GirisSonucu.AG_YOK
        val o = if (kod == 200) oturumCoz(metin, "idToken", "refreshToken", "expiresIn") else null
        if (o == null) return@withLock hataCoz(metin)
        sakla(o)
        _girisli.value = true
        GirisSonucu.TAMAM
    }

    fun cikis() {
        jeton = null
        yenileme = null
        jetonBitis = 0L
        depo?.yaz(null)
        _girisli.value = Sunucu.gomulu && !gerekli
    }

    /** Geçerli kimlik; alınamazsa null. Süresi 5 dk'dan az kaldıysa yeniler. */
    suspend fun jetonAl(): String? = kilit.withLock {
        if (System.currentTimeMillis() < jetonBitis) jeton?.let { return@withLock it }
        val y = yenileme ?: return@withLock null
        val (kod, metin) = gonder(
            "https://securetoken.googleapis.com/v1/token?key=${Sunucu.apiKey}",
            "application/x-www-form-urlencoded",
            "grant_type=refresh_token&refresh_token=" + URLEncoder.encode(y, "UTF-8")
        ) ?: return@withLock null
        if (yenileme != y) return@withLock null   // bu arada çıkış yapıldı
        val o = if (kod == 200) oturumCoz(metin, "id_token", "refresh_token", "expires_in") else null
        when {
            o != null -> { sakla(o); o.jeton }
            kod == 400 && oturumGecersiz(metin) -> { cikis(); null }   // hesap silinmiş / şifre değişmiş
            else -> null
        }
    }

    /** Sunucu kimliği kabul etmediğinde: bir sonraki istekte yenisi alınır. */
    fun jetonuUnut() { jetonBitis = 0L }

    private fun sakla(o: Oturum) {
        jeton = o.jeton
        jetonBitis = System.currentTimeMillis() + (o.sureSn - 300) * 1000
        if (o.yenileme != yenileme) {
            yenileme = o.yenileme
            depo?.yaz(o.yenileme)
        }
    }

    private suspend fun gonder(adres: String, tur: String, govde: String): Pair<Int, String>? = withContext(Dispatchers.IO) {
        try {
            val c = URL(adres).openConnection() as HttpURLConnection
            c.requestMethod = "POST"
            c.doOutput = true
            c.connectTimeout = 10_000
            c.readTimeout = 10_000
            c.setRequestProperty("Content-Type", tur)
            c.outputStream.use { it.write(govde.toByteArray()) }
            val kod = c.responseCode
            kod to ((if (kod < 400) c.inputStream else c.errorStream)?.bufferedReader()?.use { it.readText() } ?: "")
        } catch (e: Exception) {
            null
        }
    }

    internal fun oturumCoz(metin: String, jetonAdi: String, yenilemeAdi: String, sureAdi: String): Oturum? = try {
        val j = JSONObject(metin)
        Oturum(j.getString(jetonAdi), j.getString(yenilemeAdi), j.getString(sureAdi).toLong())
    } catch (e: Exception) {
        null
    }

    private fun hataKodu(metin: String): String =
        try { JSONObject(metin).getJSONObject("error").getString("message") } catch (e: Exception) { "" }

    internal fun oturumGecersiz(metin: String): Boolean = hataKodu(metin).let { m ->
        listOf("TOKEN_EXPIRED", "USER_DISABLED", "USER_NOT_FOUND", "INVALID_REFRESH_TOKEN").any { m.startsWith(it) }
    }

    internal fun hataCoz(metin: String): GirisSonucu {
        val m = hataKodu(metin)
        return when {
            m.startsWith("TOO_MANY_ATTEMPTS") -> GirisSonucu.COK_DENEME
            listOf("INVALID_LOGIN_CREDENTIALS", "INVALID_PASSWORD", "EMAIL_NOT_FOUND", "INVALID_EMAIL", "MISSING_", "USER_DISABLED")
                .any { m.startsWith(it) } -> GirisSonucu.HATALI_BILGI
            else -> GirisSonucu.SUNUCU
        }
    }
}
