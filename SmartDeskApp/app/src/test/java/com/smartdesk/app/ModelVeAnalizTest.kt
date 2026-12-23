package com.smartdesk.app

import com.smartdesk.app.data.Ayarlar
import com.smartdesk.app.data.Durum
import com.smartdesk.app.data.Gunluk
import com.smartdesk.app.data.Olcum
import com.smartdesk.app.data.SunucuSaati
import com.smartdesk.app.ui.UiDurum
import com.smartdesk.app.ui.analizEt
import java.time.LocalDate
import java.time.ZoneId
import org.json.JSONObject
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class ModelVeAnalizTest {
    private fun olcum(dk: Int, masadaSn: Int, gurultu: Int, mod: String = "CALISMA") =
        Olcum(dk, mod, masadaSn, isik = 70, sicaklik = 24.0, nem = 40.0, gurultu = gurultu, mesafe = 50.0)

    @Test fun `bos durum null olur`() {
        assertNull(Durum.from(null))
        assertNull(Durum.from(JSONObject()))
    }

    @Test fun `okunamayan sensor null kalir`() {
        val d = Durum.from(JSONObject("""{"mod":"CALISMA","sicaklik":null,"nem":41}"""))!!
        assertNull(d.sicaklik)
        assertEquals(41.0, d.nem!!, 0.0)
    }

    @Test fun `ayarlar yazilip ayni okunur`() {
        val a = Ayarlar(50, 10, 80, buzzer = false, otoBaslat = false)
        assertEquals(a, Ayarlar.from(JSONObject(a.toJson())))
    }

    @Test fun `lcd dili yalniz secildiyse buluta yazilir`() {
        // Kurallar guncellenmemis bir projede eski ayar kaydi bozulmasin: secilmediyse alan hic gitmez
        assertFalse(JSONObject(Ayarlar().toJson()).has("lcdDil"))
        val en = Ayarlar(lcdDil = "en")
        assertEquals("en", JSONObject(en.toJson()).getString("lcdDil"))
        assertEquals(en, Ayarlar.from(JSONObject(en.toJson())))
        assertNull(Ayarlar.from(JSONObject("""{"calismaDk":25,"lcdDil":"de"}""")).lcdDil)
    }

    @Test fun `masa 15 saniye susarsa cevrimdisi sayilir`() {
        val d = Durum(mod = "CALISMA", guncelleme = 100_000)
        assertTrue(UiDurum(durum = d, simdi = 114_000).masaCevrimici)
        assertFalse(UiDurum(durum = d, simdi = 116_000).masaCevrimici)
        assertFalse(UiDurum(durum = d.copy(mod = "KAPALI"), simdi = 101_000).masaCevrimici)
    }

    private val bugun = LocalDate.of(2026, 12, 23)
    private fun an(gun: LocalDate, saat: Int) = gun.atTime(saat, 0).atZone(ZoneId.systemDefault()).toInstant().toEpochMilli()
    private val dunku = Gunluk("2026-12-22", 5400, 3, 4)

    @Test fun `dunku sure bugun diye gorunmez`() {
        val dun = Durum(mod = "BEKLEME", bugunCalismaSn = 5400, bugunMola = 3, bugunOturum = 4, guncelleme = an(bugun.minusDays(1), 20))
        val ui = UiDurum(durum = dun, simdi = an(bugun, 9), gunlukler = listOf(dunku))
        assertEquals(Gunluk("2026-12-23", 0, 0, 0), ui.bugunOzeti)
    }

    @Test fun `kapali masanin buradayim demesi dunku sureyi bugune tasimaz`() {
        val d = Durum(mod = "KAPALI", bugunCalismaSn = 5400, bugunMola = 3, bugunOturum = 4, guncelleme = an(bugun, 9))
        assertEquals(0, UiDurum(durum = d, simdi = an(bugun, 9), gunlukler = listOf(dunku)).bugunOzeti.calismaSn)
        // Bugün çalışıp kapatıldıysa günlük kayıt gösterilir
        val kayit = Gunluk("2026-12-23", 1800, 1, 1)
        assertEquals(kayit, UiDurum(durum = d, simdi = an(bugun, 9), gunlukler = listOf(dunku, kayit)).bugunOzeti)
    }

    @Test fun `bugunun canli degeri kullanilir`() {
        val d = Durum(mod = "CALISMA", bugunCalismaSn = 1900, bugunMola = 1, bugunOturum = 1, guncelleme = an(bugun, 9))
        val ui = UiDurum(durum = d, simdi = an(bugun, 10), gunlukler = listOf(Gunluk("2026-12-23", 1800, 1, 1)))
        assertEquals(Gunluk("2026-12-23", 1900, 1, 1), ui.bugunOzeti)
    }

    @After fun saatiSifirla() = SunucuSaati.ogren(1_000_000, 1_000_000, 1_000_000)

    @Test fun `telefon saati yanlissa sunucu saati kullanilir`() {
        val telefon = System.currentTimeMillis()
        for (kayma in listOf(-3_600_000L, 60_000L)) {          // telefon 1 saat ileri, 1 dakika geri
            SunucuSaati.ogren(telefon + kayma, telefon, telefon + 200)
            assertEquals(kayma.toDouble(), (SunucuSaati.simdi() - System.currentTimeMillis()).toDouble(), 1000.0)
        }
        SunucuSaati.ogren(0, telefon, telefon + 200)            // Date başlığı yok: bilinen fark kalır
        assertTrue(SunucuSaati.simdi() - System.currentTimeMillis() > 50_000)
        SunucuSaati.ogren(telefon + 900, telefon, telefon + 200)   // önemsiz fark düzeltilmez
        assertEquals(0.0, (SunucuSaati.simdi() - System.currentTimeMillis()).toDouble(), 100.0)
    }

    @Test fun `geri sayim tahmini eksiye dusmez`() {
        val d = Durum(mod = "MOLA", kalanSn = 2, guncelleme = 10_000)
        assertEquals(0, UiDurum(durum = d, alinmaZamani = 10_000, simdi = 14_000).tahminiKalanSn)
    }

    @Test fun `gurultulu ve sessiz dakikalar ayrilir`() {
        val olcumler = (0 until 10).map { olcum(it, 60, 0) } +
            (10 until 20).map { olcum(it, 30, 5) } +
            olcum(30, 0, 9, "BEKLEME")
        val s = analizEt(olcumler, emptyList(), null, emptyList())
        assertEquals(20, s.calismaDk)                     // BEKLEME sayılmaz
        assertEquals(1f, s.sessiz.oran!!, 0.001f)
        assertEquals(0.5f, s.gurultulu.oran!!, 0.001f)
    }

    @Test fun `az veride oran verilmez`() {
        assertNull(analizEt(listOf(olcum(1, 60, 0)), emptyList(), null, emptyList()).sessiz.oran)
    }

    @Test fun `bu hafta ve gecen hafta toplanir`() {
        val b = LocalDate.now()
        val g = listOf(
            Gunluk(b.toString(), 100, 0, 0),
            Gunluk(b.minusDays(6).toString(), 10, 0, 0),
            Gunluk(b.minusDays(7).toString(), 5, 0, 0),
        )
        val s = analizEt(emptyList(), g, 150, emptyList())
        assertEquals(160, s.buHaftaSn)                    // bugün için canlı değer daha güncel
        assertEquals(5, s.gecenHaftaSn)
    }
}
