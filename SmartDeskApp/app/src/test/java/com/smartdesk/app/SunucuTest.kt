package com.smartdesk.app

import com.smartdesk.app.data.Sunucu
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class SunucuTest {
    @Test fun `firebase adresleri duzeltilip kabul edilir`() {
        val avrupa = "https://ornek-default-rtdb.europe-west1.firebasedatabase.app"
        assertEquals(avrupa, Sunucu.adresDuzelt(" $avrupa/ "))
        assertEquals(avrupa, Sunucu.adresDuzelt("ornek-default-rtdb.europe-west1.firebasedatabase.app"))
        assertEquals("https://ornek-default-rtdb.firebaseio.com", Sunucu.adresDuzelt("https://Ornek-default-rtdb.firebaseio.com/"))
    }

    @Test fun `baska adresler reddedilir`() {
        listOf(
            "", "ornek", "http://ornek.firebaseio.com", "https://console.firebase.google.com/project/ornek",
            "https://kotu.com/ornek.firebaseio.com", "https://ornek.firebaseio.com.kotu.com",
            "https://ornek.firebaseio.com@kotu.com", "https://ornek.firebaseio.com/smartdesk", "firebaseio.com",
        ).forEach { assertNull(it, Sunucu.adresDuzelt(it)) }
    }

    @Test fun `api anahtarinin bicimi denetlenir`() {
        assertTrue(Sunucu.anahtarUygun("x".repeat(39)))
        assertFalse(Sunucu.anahtarUygun("kisa"))
        assertFalse(Sunucu.anahtarUygun("x".repeat(38) + "&"))
    }
}
