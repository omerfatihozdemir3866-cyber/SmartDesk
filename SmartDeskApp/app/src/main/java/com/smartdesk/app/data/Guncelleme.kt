package com.smartdesk.app.data

import android.content.Context
import android.content.Intent
import android.content.pm.PackageInfo
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.provider.Settings
import androidx.annotation.StringRes
import androidx.core.content.FileProvider
import com.smartdesk.app.BuildConfig
import com.smartdesk.app.R
import java.io.File
import java.net.HttpURLConnection
import java.net.URL
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch
import org.json.JSONObject

/**
 * GitHub Releases'ten güncelleme: son sürümü denetler, genel APK'yı indirir ve Android'in
 * kurulum ekranını açar. Kurulumu kullanıcı onaylar; uygulama kendi kendine bir şey kurmaz.
 */
object Guncelleme {
    const val DEPO = "omerfatihozdemir3866-cyber/SmartDesk"
    private const val APK_ADI = "SmartDesk-genel.apk"
    private const val API = "https://api.github.com/repos/$DEPO/releases/latest"
    const val SAYFA = "https://github.com/$DEPO/releases/latest"

    data class Surum(val ad: String, val apkAdresi: String, val boyut: Long)

    sealed interface Durum {
        data object Bos : Durum
        data object Denetleniyor : Durum
        data object Guncel : Durum
        data class Yeni(val surum: Surum) : Durum
        data class Indiriliyor(val surum: Surum, val yuzde: Int) : Durum
        data class Hazir(val surum: Surum, val dosya: File) : Durum
        data class Hata(@StringRes val mesaj: Int, val surum: Surum? = null) : Durum
    }

    // Ekran dönse ya da kapansa da iş yarıda kalmaz; bu yüzden ekranın değil, kendi kapsamında çalışır
    private val kapsam = CoroutineScope(SupervisorJob() + Dispatchers.IO)

    private val _durum = MutableStateFlow<Durum>(Durum.Bos)
    val durum: StateFlow<Durum> = _durum.asStateFlow()

    /** Kullanıcı "Sonra" dediyse bu açılışta pencere bir daha açılmaz. */
    var ertelendi = false

    /** "v1.4.2" > "1.4.1" mi? Sayı sayı karşılaştırır; ön ek ve fazla parçalar sorun olmaz. */
    fun dahaYeni(uzak: String, yerel: String): Boolean {
        fun parca(s: String) = s.trim().removePrefix("v").removePrefix("V")
            .split('.', '-', '+').map { it.toIntOrNull() ?: 0 }
        val a = parca(uzak)
        val b = parca(yerel)
        for (i in 0 until maxOf(a.size, b.size)) {
            val x = a.getOrElse(i) { 0 }
            val y = b.getOrElse(i) { 0 }
            if (x != y) return x > y
        }
        return false
    }

    /** GitHub'ın "latest release" yanıtından sürümü ve genel APK'nın adresini çıkarır. */
    fun surumuOku(json: String): Surum? {
        val o = JSONObject(json)
        val ad = o.optString("tag_name").ifBlank { return null }
        val varliklar = o.optJSONArray("assets") ?: return null
        for (i in 0 until varliklar.length()) {
            val v = varliklar.getJSONObject(i)
            if (v.optString("name") == APK_ADI) {
                val adres = v.optString("browser_download_url")
                if (!adres.startsWith("https://github.com/$DEPO/releases/download/")) return null
                return Surum(ad.removePrefix("v"), adres, v.optLong("size", 0))
            }
        }
        return null
    }

    /** Son sürümü denetler. sessiz = açılıştaki otomatik denetim (ağ hatasını gösterme). */
    fun denetle(sessiz: Boolean = false) {
        val eski = _durum.value
        if (eski is Durum.Denetleniyor || eski is Durum.Indiriliyor) return
        if (sessiz && (eski is Durum.Yeni || eski is Durum.Hazir)) return   // ekran döndü: sonuç zaten var
        _durum.value = Durum.Denetleniyor
        kapsam.launch {
            val sonuc = runCatching {
                val c = URL(API).openConnection() as HttpURLConnection
                c.connectTimeout = 8000; c.readTimeout = 8000
                c.setRequestProperty("Accept", "application/vnd.github+json")
                c.setRequestProperty("User-Agent", "SmartDesk-Android")
                try {
                    if (c.responseCode != 200) return@runCatching Durum.Hata(R.string.gn_hata_denetim)
                    val surum = surumuOku(c.inputStream.bufferedReader().readText())
                        ?: return@runCatching Durum.Hata(R.string.gn_hata_denetim)
                    if (dahaYeni(surum.ad, BuildConfig.VERSION_NAME)) Durum.Yeni(surum) else Durum.Guncel
                } finally { c.disconnect() }
            }.getOrElse { Durum.Hata(R.string.gn_hata_ag) }
            _durum.value = if (sessiz && sonuc is Durum.Hata) Durum.Bos else sonuc
        }
    }

    /** APK'yı uygulamanın önbelleğine indirir, sonra kurulum ekranını açar. */
    fun indirVeKur(baglam: Context, surum: Surum) {
        if (_durum.value is Durum.Indiriliyor) return
        _durum.value = Durum.Indiriliyor(surum, 0)
        kapsam.launch {
            val sonuc = runCatching {
                val klasor = File(baglam.cacheDir, "guncelleme").apply { mkdirs() }
                val dosya = File(klasor, APK_ADI)
                klasor.listFiles()?.forEach { it.delete() }
                val gecici = File(klasor, "$APK_ADI.part")
                val c = URL(surum.apkAdresi).openConnection() as HttpURLConnection   // GitHub https'e yönlendirir
                c.connectTimeout = 10000; c.readTimeout = 20000
                c.setRequestProperty("User-Agent", "SmartDesk-Android")
                try {
                    if (c.responseCode != 200) return@runCatching Durum.Hata(R.string.gn_hata_indirme, surum)
                    val toplam = c.contentLengthLong.takeIf { it > 0 } ?: surum.boyut
                    c.inputStream.use { giris ->
                        gecici.outputStream().use { cikis ->
                            val tampon = ByteArray(32 * 1024)
                            var okunan = 0L
                            var sonYuzde = -1
                            while (true) {
                                val n = giris.read(tampon)
                                if (n < 0) break
                                cikis.write(tampon, 0, n)
                                okunan += n
                                val yuzde = if (toplam > 0) (okunan * 100 / toplam).toInt().coerceIn(0, 100) else 0
                                if (yuzde != sonYuzde) { sonYuzde = yuzde; _durum.value = Durum.Indiriliyor(surum, yuzde) }
                            }
                        }
                    }
                    if (!gecici.renameTo(dosya)) return@runCatching Durum.Hata(R.string.gn_hata_indirme, surum)
                    apkUygunMu(baglam, dosya) ?: Durum.Hazir(surum, dosya)
                } finally { c.disconnect() }
            }.getOrElse { Durum.Hata(R.string.gn_hata_ag, surum) }
            _durum.value = sonuc
            if (sonuc is Durum.Hazir) kur(baglam)
        }
    }

    /**
     * İndirilen APK bu uygulamanın daha yeni, aynı anahtarla imzalı bir sürümü mü?
     * Değilse Android kurulumu zaten reddeder; burada anlaşılır bir mesaj veririz. Sorun yoksa null.
     */
    private fun apkUygunMu(baglam: Context, dosya: File): Durum.Hata? {
        val pm = baglam.packageManager
        val imzaBayragi = if (Build.VERSION.SDK_INT >= 28) PackageManager.GET_SIGNING_CERTIFICATES
                          else @Suppress("DEPRECATION") PackageManager.GET_SIGNATURES
        val yeni = pm.getPackageArchiveInfo(dosya.path, imzaBayragi) ?: return Durum.Hata(R.string.gn_hata_bozuk)
        val eski = pm.getPackageInfo(baglam.packageName, imzaBayragi)
        if (yeni.packageName != baglam.packageName) return Durum.Hata(R.string.gn_hata_bozuk)
        if (surumKodu(yeni) <= surumKodu(eski)) return Durum.Hata(R.string.gn_hata_eski)
        if (imzalar(yeni) != imzalar(eski)) return Durum.Hata(R.string.gn_hata_imza)
        return null
    }

    @Suppress("DEPRECATION")
    private fun surumKodu(p: PackageInfo): Long =
        if (Build.VERSION.SDK_INT >= 28) p.longVersionCode else p.versionCode.toLong()

    @Suppress("DEPRECATION")
    private fun imzalar(p: PackageInfo): Set<String> {
        val liste = if (Build.VERSION.SDK_INT >= 28) p.signingInfo?.apkContentsSigners else p.signatures
        return liste.orEmpty().map { it.toCharsString() }.toSet()
    }

    /** Android'in kurulum ekranını açar (bilinmeyen kaynak izni yoksa önce o ayarı). */
    fun kur(baglam: Context) {
        val hazir = _durum.value as? Durum.Hazir ?: return
        if (Build.VERSION.SDK_INT >= 26 && !baglam.packageManager.canRequestPackageInstalls()) {
            baglam.startActivity(
                Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:${baglam.packageName}"))
                    .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
            )
            return   // izin verilince "Kur"a yeniden basılır
        }
        val uri = FileProvider.getUriForFile(baglam, "${baglam.packageName}.guncelleme", hazir.dosya)
        baglam.startActivity(
            Intent(Intent.ACTION_VIEW)
                .setDataAndType(uri, "application/vnd.android.package-archive")
                .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_ACTIVITY_NEW_TASK)
        )
    }

    /** Tarayıcıda sürüm sayfasını açar (indirme olmazsa yedek yol). */
    fun sayfayiAc(baglam: Context) {
        baglam.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(SAYFA)).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK))
    }

    fun kapat() {
        ertelendi = true
        if (_durum.value !is Durum.Indiriliyor) _durum.value = Durum.Bos
    }
}
