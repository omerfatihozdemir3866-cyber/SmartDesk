package com.smartdesk.app

import com.smartdesk.app.data.JsonAgac
import org.json.JSONObject
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Test

/** Firebase'in canlı akışındaki put/patch olaylarının yerel kopyaya uygulanması. */
class JsonAgacTest {
    private val kok get() = JSONObject("""{"mod":"CALISMA","kalanSn":100}""")

    @Test fun `kokte put her seyi degistirir`() {
        val s = JsonAgac.uygula(kok, "put", "/", JSONObject("""{"mod":"MOLA"}"""))!!
        assertEquals("MOLA", s.getString("mod"))
        assertFalse(s.has("kalanSn"))
    }

    @Test fun `kokte patch yalniz gelen alanlari degistirir`() {
        val s = JsonAgac.uygula(kok, "patch", "/", JSONObject("""{"mod":"KAPALI"}"""))!!
        assertEquals("KAPALI", s.getString("mod"))
        assertEquals(100, s.getInt("kalanSn"))
    }

    @Test fun `alt yola put yazar ve null siler`() {
        assertEquals(99, JsonAgac.uygula(kok, "put", "/kalanSn", 99)!!.getInt("kalanSn"))
        assertFalse(JsonAgac.uygula(kok, "put", "/kalanSn", JSONObject.NULL)!!.has("kalanSn"))
    }

    @Test fun `olmayan ara dugumleri olusturur`() {
        val s = JsonAgac.uygula(null, "put", "/a/b", 5)!!
        assertEquals(5, s.getJSONObject("a").getInt("b"))
    }

    @Test fun `kok silinince null olur`() {
        assertNull(JsonAgac.uygula(kok, "put", "/", JSONObject.NULL))
    }

    @Test fun `eski kopyayi degistirmez`() {
        val eski = kok
        JsonAgac.uygula(eski, "put", "/kalanSn", 1)
        assertEquals(100, eski.getInt("kalanSn"))
    }
}
