package com.smartdesk.app

import com.smartdesk.app.data.GirisSonucu
import com.smartdesk.app.data.Kimlik
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class KimlikTest {
    private fun hata(m: String) = """{"error":{"code":400,"message":"$m"}}"""

    @Test fun `giris yaniti cozulur`() {
        val o = Kimlik.oturumCoz(
            """{ "idToken": "a", "refreshToken": "b", "expiresIn": "3600" }""", "idToken", "refreshToken", "expiresIn"
        )!!
        assertEquals("a", o.jeton)
        assertEquals("b", o.yenileme)
        assertEquals(3600L, o.sureSn)
    }

    @Test fun `eksik yanit kabul edilmez`() {
        assertNull(Kimlik.oturumCoz("""{"idToken":"a"}""", "idToken", "refreshToken", "expiresIn"))
    }

    @Test fun `hatalar dogru ayrilir`() {
        assertEquals(GirisSonucu.HATALI_BILGI, Kimlik.hataCoz(hata("INVALID_LOGIN_CREDENTIALS")))
        assertEquals(GirisSonucu.COK_DENEME, Kimlik.hataCoz(hata("TOO_MANY_ATTEMPTS_TRY_LATER : bekle")))
        assertEquals(GirisSonucu.SUNUCU, Kimlik.hataCoz(hata("API key not valid.")))
        assertEquals(GirisSonucu.SUNUCU, Kimlik.hataCoz("<html>"))
    }

    @Test fun `yalniz gercek oturum hatasi cikis yaptirir`() {
        assertTrue(Kimlik.oturumGecersiz(hata("USER_DISABLED")))
        assertFalse(Kimlik.oturumGecersiz(hata("API key not valid.")))
        assertFalse(Kimlik.oturumGecersiz(""))
    }
}
