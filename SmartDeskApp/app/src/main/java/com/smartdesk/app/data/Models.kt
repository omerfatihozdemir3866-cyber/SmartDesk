package com.smartdesk.app.data

import org.json.JSONObject

/** Masanın anlık durumu: Firebase /smartdesk/durum */
data class Durum(
    val mod: String = "BEKLEME",
    val masada: Boolean = false,
    val hareket: Boolean = false,
    val kalanSn: Int = 0,
    val hedefSn: Int = 0,
    val oturumSn: Int = 0,
    val bugunCalismaSn: Int = 0,
    val bugunMola: Int = 0,
    val bugunOturum: Int = 0,
    val isik: Int = 0,
    val isikHam: Int = 0,
    val sicaklik: Double? = null,
    val nem: Double? = null,
    val gurultu: Int = 0,
    val mesafe: Double? = null,
    val guncelleme: Long = 0L,
) {
    companion object {
        fun from(o: JSONObject?): Durum? {
            if (o == null || o.length() == 0) return null
            return Durum(
                mod = o.optString("mod", "BEKLEME"),
                masada = o.optBoolean("masada"),
                hareket = o.optBoolean("hareket"),
                kalanSn = o.optInt("kalanSn"),
                hedefSn = o.optInt("hedefSn"),
                oturumSn = o.optInt("oturumSn"),
                bugunCalismaSn = o.optInt("bugunCalismaSn"),
                bugunMola = o.optInt("bugunMola"),
                bugunOturum = o.optInt("bugunOturum"),
                isik = o.optInt("isik"),
                isikHam = o.optInt("isikHam"),
                sicaklik = o.sayiVeyaNull("sicaklik"),
                nem = o.sayiVeyaNull("nem"),
                gurultu = o.optInt("gurultu"),
                mesafe = o.sayiVeyaNull("mesafe"),
                guncelleme = o.optLong("guncelleme"),
            )
        }
    }
}

/** Telefondan değiştirilebilen ayarlar: /smartdesk/kontrol/ayarlar */
data class Ayarlar(
    val calismaDk: Int = 25,
    val molaDk: Int = 5,
    val mesafeCm: Int = 60,
    val buzzer: Boolean = true,
    val otoBaslat: Boolean = true,
    /** Masanın LCD dili: "tr" ya da "en". null = buluta hiç yazılmadı (masa kendi varsayılanını kullanır). */
    val lcdDil: String? = null,
) {
    fun toJson(): String = JSONObject()
        .put("calismaDk", calismaDk)
        .put("molaDk", molaDk)
        .put("mesafeCm", mesafeCm)
        .put("buzzer", buzzer)
        .put("otoBaslat", otoBaslat)
        .apply { if (lcdDil != null) put("lcdDil", lcdDil) }
        .toString()

    companion object {
        fun from(o: JSONObject?): Ayarlar {
            if (o == null) return Ayarlar()
            return Ayarlar(
                calismaDk = o.optInt("calismaDk", 25),
                molaDk = o.optInt("molaDk", 5),
                mesafeCm = o.optInt("mesafeCm", 60),
                buzzer = o.optBoolean("buzzer", true),
                otoBaslat = o.optBoolean("otoBaslat", true),
                lcdDil = o.optString("lcdDil").takeIf { it == "tr" || it == "en" },
            )
        }
    }
}

/** Günlük özet: /smartdesk/gunluk/YYYY-MM-DD */
data class Gunluk(
    val tarih: String,
    val calismaSn: Int,
    val molaSayisi: Int,
    val oturumSayisi: Int,
)

/** Biten çalışma oturumu: /smartdesk/oturumlar/{id} */
data class Oturum(
    val id: String,
    val sureSn: Int,
    val tamamlandi: Boolean,
    val ortIsik: Int,
    val ortSicaklik: Double?,
    val gurultu: Int,
    val baslangic: Long?,
    val bitis: Long,
)

/** Dakikalık ortam özeti: /smartdesk/olcumler/YYYY-MM-DD/HH:MM (kart SD'ye de yazar) */
data class Olcum(
    val dk: Int,              // günün dakikası (0-1439)
    val mod: String,
    val masadaSn: Int,        // o dakikada masada geçen saniye (0-60)
    val isik: Int,
    val sicaklik: Double?,
    val nem: Double?,
    val gurultu: Int,         // o dakikadaki ses olayı sayısı
    val mesafe: Double?,
)

internal fun JSONObject.sayiVeyaNull(anahtar: String): Double? =
    if (!has(anahtar) || isNull(anahtar)) null else optDouble(anahtar).takeIf { !it.isNaN() }
