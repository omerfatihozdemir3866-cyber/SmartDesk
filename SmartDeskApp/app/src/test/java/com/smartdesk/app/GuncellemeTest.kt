package com.smartdesk.app

import com.smartdesk.app.data.Guncelleme
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class GuncellemeTest {
    @Test fun `surum numaralari sayi sayi karsilastirilir`() {
        assertTrue(Guncelleme.dahaYeni("v1.5.0", "1.4.2"))
        assertTrue(Guncelleme.dahaYeni("1.4.10", "1.4.9"))      // metin olarak degil, sayi olarak
        assertTrue(Guncelleme.dahaYeni("2.0", "1.9.9"))
        assertTrue(Guncelleme.dahaYeni("1.5.1", "1.5"))
        assertFalse(Guncelleme.dahaYeni("v1.4.2", "1.4.2"))
        assertFalse(Guncelleme.dahaYeni("1.4.1", "1.4.2"))
        assertFalse(Guncelleme.dahaYeni("1.5", "1.5.0"))
        assertFalse(Guncelleme.dahaYeni("", "1.0.0"))
    }

    private fun yanit(ad: String, adres: String) = """
        {"tag_name":"v1.5.0","assets":[
          {"name":"baska.zip","browser_download_url":"https://github.com/${Guncelleme.DEPO}/releases/download/v1.5.0/baska.zip","size":5},
          {"name":"$ad","browser_download_url":"$adres","size":1346528}]}
    """.trimIndent()

    @Test fun `github yanitindan genel apk bulunur`() {
        val s = Guncelleme.surumuOku(yanit("SmartDesk-genel.apk",
            "https://github.com/${Guncelleme.DEPO}/releases/download/v1.5.0/SmartDesk-genel.apk"))!!
        assertEquals("1.5.0", s.ad)
        assertTrue(s.apkAdresi.endsWith("/v1.5.0/SmartDesk-genel.apk"))
        assertEquals(1346528L, s.boyut)
    }

    @Test fun `apk yoksa ya da baska siteden geliyorsa kabul edilmez`() {
        assertNull(Guncelleme.surumuOku(yanit("SmartDesk.apk",
            "https://github.com/${Guncelleme.DEPO}/releases/download/v1.5.0/SmartDesk.apk")))
        assertNull(Guncelleme.surumuOku(yanit("SmartDesk-genel.apk", "https://ornek.example/SmartDesk-genel.apk")))
        assertNull(Guncelleme.surumuOku("""{"tag_name":"","assets":[]}"""))
    }
}
