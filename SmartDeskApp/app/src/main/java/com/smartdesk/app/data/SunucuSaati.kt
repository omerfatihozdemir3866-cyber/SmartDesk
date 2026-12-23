package com.smartdesk.app.data

import java.net.HttpURLConnection

/**
 * Firebase sunucusunun saati. Masanın "guncelleme" zamanını sunucu yazar; telefonun saati
 * ileri ya da geriyse masa yanlışlıkla çevrimdışı görünür. Fark, yanıtlardaki Date başlığından bulunur.
 */
object SunucuSaati {
    @Volatile private var farkMs = 0L

    /** Date başlığı saniye hassasiyetindedir; bundan küçük farkları düzeltmeye değmez. */
    private const val ONEMSIZ_MS = 2_000L

    fun simdi(): Long = System.currentTimeMillis() + farkMs

    fun ogren(c: HttpURLConnection, istekAni: Long) =
        ogren(c.getHeaderFieldDate("Date", 0L), istekAni, System.currentTimeMillis())

    /** sunucu: Date başlığı (0 = yok); istekAni ve yanitAni: telefonun saati. */
    internal fun ogren(sunucu: Long, istekAni: Long, yanitAni: Long) {
        val gidisDonus = yanitAni - istekAni
        if (sunucu <= 0 || gidisDonus !in 0..10_000) return   // çok yavaş yanıttan saat çıkmaz
        val fark = sunucu + 500 - (istekAni + gidisDonus / 2)
        farkMs = if (fark in -ONEMSIZ_MS..ONEMSIZ_MS) 0L else fark
    }
}
