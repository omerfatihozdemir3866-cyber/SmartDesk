package com.smartdesk.app.data

import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.flow
import kotlinx.coroutines.flow.flowOn
import kotlinx.coroutines.withContext
import org.json.JSONObject
import java.io.IOException
import java.net.HttpURLConnection
import java.net.URL
import java.net.URLEncoder

/**
 * Firebase Realtime Database'e REST API ile bağlanır.
 * Ek SDK veya google-services.json gerekmez.
 * Canlı veri için Firebase'in "Server-Sent Events" akışı kullanılır.
 */
object FirebaseRepo {
    private const val KOK = "/smartdesk"

    sealed interface Olay {
        data class Veri(val tur: String, val yol: String, val veri: Any?) : Olay
        data class Hata(val mesaj: String) : Olay
        data object Baglandi : Olay
    }

    /** İsteğin tam adresi; giriş gerekiyorsa kimliği ekler. Kimlik alınamazsa null. */
    private suspend fun adres(yol: String, sorgu: String = ""): URL? {
        if (!Kimlik.gerekli) return URL("${Sunucu.url}$KOK/$yol.json$sorgu")
        val jeton = Kimlik.jetonAl() ?: return null
        return URL("${Sunucu.url}$KOK/$yol.json" + (if (sorgu.isEmpty()) "?" else "$sorgu&") + "auth=$jeton")
    }

    /** /smartdesk/{yol} düğümünü canlı dinler; bağlantı koparsa yeniden bağlanır. */
    fun dinle(yol: String): Flow<Olay> = flow {
        while (true) {
            var jetonBitti = false
            var baglanti: HttpURLConnection? = null
            try {
                baglanti = ((adres(yol) ?: throw IOException("Kimlik alınamadı")).openConnection() as HttpURLConnection).apply {
                    setRequestProperty("Accept", "text/event-stream")
                    connectTimeout = 10_000
                    readTimeout = 75_000   // Firebase her 30 sn'de keep-alive gönderir
                    instanceFollowRedirects = true
                }
                val istekAni = System.currentTimeMillis()
                val kod = baglanti.responseCode
                SunucuSaati.ogren(baglanti, istekAni)
                if (kod != 200) {
                    if (baglanti.responseCode == 401) Kimlik.jetonuUnut()
                    emit(Olay.Hata("Sunucu yanıtı: ${baglanti.responseCode}"))
                } else {
                    emit(Olay.Baglandi)
                    val okuyucu = baglanti.inputStream.bufferedReader()
                    var tur = ""
                    while (true) {
                        val satir = okuyucu.readLine() ?: break
                        when {
                            satir.startsWith("event:") -> tur = satir.substringAfter(":").trim()
                            satir.startsWith("data:") && (tur == "put" || tur == "patch") -> {
                                val j = JSONObject(satir.substringAfter(":").trim())
                                emit(Olay.Veri(tur, j.optString("path", "/"), j.opt("data")))
                            }
                            // Kimliğin 1 saati doldu: hata göstermeden yenisiyle hemen yeniden bağlan
                            satir.startsWith("data:") && tur == "auth_revoked" -> { jetonBitti = true; break }
                            satir.startsWith("data:") && tur == "cancel" -> break   // erişim reddedildi
                        }
                    }
                    if (jetonBitti) Kimlik.jetonuUnut() else emit(Olay.Hata("Bağlantı kapandı"))
                }
            } catch (e: CancellationException) {
                throw e
            } catch (e: Exception) {
                emit(Olay.Hata(e.message ?: "Bağlantı hatası"))
            } finally {
                baglanti?.disconnect()
            }
            delay(if (jetonBitti) 200 else 3_000)
        }
    }.flowOn(Dispatchers.IO)

    suspend fun oku(yol: String, sorgu: String = ""): String? = withContext(Dispatchers.IO) {
        try {
            val c = (adres(yol, sorgu) ?: return@withContext null).openConnection() as HttpURLConnection
            c.connectTimeout = 10_000
            c.readTimeout = 10_000
            val istekAni = System.currentTimeMillis()
            val kod = c.responseCode
            SunucuSaati.ogren(c, istekAni)
            when (kod) {
                200 -> c.inputStream.bufferedReader().use { it.readText() }
                401 -> { Kimlik.jetonuUnut(); null }
                else -> null
            }
        } catch (e: Exception) {
            null
        }
    }

    suspend fun yaz(yol: String, govde: String): Boolean = withContext(Dispatchers.IO) {
        try {
            val c = (adres(yol) ?: return@withContext false).openConnection() as HttpURLConnection
            c.requestMethod = "PUT"
            c.doOutput = true
            c.connectTimeout = 10_000
            c.readTimeout = 10_000
            c.setRequestProperty("Content-Type", "application/json")
            c.outputStream.use { it.write(govde.toByteArray()) }
            if (c.responseCode == 401) Kimlik.jetonuUnut()
            c.responseCode == 200
        } catch (e: Exception) {
            false
        }
    }

    /** Masaya komut gönderir: baslat, duraklat, devam, mola, atla, sifirla, bip */
    suspend fun komutGonder(islem: String): Boolean =
        yaz("kontrol/komut", JSONObject().put("komutId", System.currentTimeMillis()).put("islem", islem).toString())

    suspend fun ayarlariOku(): Ayarlar? = oku("kontrol/ayarlar")?.let {
        if (it == "null") Ayarlar() else Ayarlar.from(JSONObject(it))
    }

    suspend fun ayarlariKaydet(a: Ayarlar): Boolean = yaz("kontrol/ayarlar", a.toJson())

    private fun sonKayitlar(adet: Int): String {
        val sira = URLEncoder.encode("\"\$key\"", "UTF-8")
        return "?orderBy=$sira&limitToLast=$adet"
    }

    /** Son günlerin toplamları. Bağlantı hatasında null. */
    suspend fun gunlukleriOku(adet: Int = 14): List<Gunluk>? {
        val metin = oku("gunluk", sonKayitlar(adet)) ?: return null
        if (metin == "null") return emptyList()
        val o = JSONObject(metin)
        return o.keys().asSequence().map { k ->
            val g = o.getJSONObject(k)
            Gunluk(k, g.optInt("calismaSn"), g.optInt("molaSayisi"), g.optInt("oturumSayisi"))
        }.sortedBy { it.tarih }.toList()
    }

    /** Bir günün dakikalık ortam ölçümleri. Bağlantı hatasında null. */
    suspend fun olcumleriOku(tarih: String): List<Olcum>? {
        val metin = oku("olcumler/$tarih") ?: return null
        if (metin == "null") return emptyList()
        val o = JSONObject(metin)
        return o.keys().asSequence().mapNotNull { k ->
            val p = k.split(':')
            val sa = p.getOrNull(0)?.toIntOrNull() ?: return@mapNotNull null
            val dk = p.getOrNull(1)?.toIntOrNull() ?: return@mapNotNull null
            val s = o.optJSONObject(k) ?: return@mapNotNull null
            Olcum(
                dk = sa * 60 + dk,
                mod = s.optString("mod"),
                masadaSn = s.optInt("masadaSn"),
                isik = s.optInt("isik"),
                sicaklik = s.sayiVeyaNull("sicaklik"),
                nem = s.sayiVeyaNull("nem"),
                gurultu = s.optInt("gurultu"),
                mesafe = s.sayiVeyaNull("mesafe"),
            )
        }.sortedBy { it.dk }.toList()
    }

    /** Son oturumlar. Bağlantı hatasında null. */
    suspend fun oturumlariOku(adet: Int = 30): List<Oturum>? {
        val metin = oku("oturumlar", sonKayitlar(adet)) ?: return null
        if (metin == "null") return emptyList()
        val o = JSONObject(metin)
        return o.keys().asSequence().map { k ->
            val s = o.getJSONObject(k)
            Oturum(
                id = k,
                sureSn = s.optInt("sureSn"),
                tamamlandi = s.optBoolean("tamamlandi"),
                ortIsik = s.optInt("ortIsik"),
                ortSicaklik = s.sayiVeyaNull("ortSicaklik"),
                gurultu = s.optInt("gurultu"),
                baslangic = if (s.has("baslangic")) s.optLong("baslangic") else null,
                bitis = s.optLong("bitis"),
            )
        }.sortedByDescending { it.bitis }.toList()
    }
}

/** Firebase "put"/"patch" olaylarını yerel JSON ağacına uygular. */
object JsonAgac {
    fun uygula(kok: JSONObject?, tur: String, yol: String, veri: Any?): JSONObject? {
        val parcalar = yol.trim('/').split('/').filter { it.isNotEmpty() }
        if (parcalar.isEmpty()) {
            return if (tur == "patch") {
                val sonuc = kok?.let { JSONObject(it.toString()) } ?: JSONObject()
                (veri as? JSONObject)?.let { p -> p.keys().forEach { k -> sonuc.put(k, p.get(k)) } }
                sonuc
            } else veri as? JSONObject
        }
        val sonuc = kok?.let { JSONObject(it.toString()) } ?: JSONObject()
        var dugum = sonuc
        for (p in parcalar.dropLast(1)) {
            dugum = dugum.optJSONObject(p) ?: JSONObject().also { dugum.put(p, it) }
        }
        val son = parcalar.last()
        if (tur == "patch") {
            val hedef = dugum.optJSONObject(son) ?: JSONObject().also { dugum.put(son, it) }
            (veri as? JSONObject)?.let { p -> p.keys().forEach { k -> hedef.put(k, p.get(k)) } }
        } else {
            if (veri == null || veri == JSONObject.NULL) dugum.remove(son) else dugum.put(son, veri)
        }
        return sonuc
    }
}
