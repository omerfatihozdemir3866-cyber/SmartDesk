package com.smartdesk.app.data

import android.content.Context
import android.security.keystore.KeyGenParameterSpec
import android.security.keystore.KeyProperties
import android.util.Base64
import java.security.KeyStore
import javax.crypto.Cipher
import javax.crypto.KeyGenerator
import javax.crypto.SecretKey
import javax.crypto.spec.GCMParameterSpec

/** Oturum anahtarının saklandığı yer. */
interface JetonDeposu {
    fun oku(): String?
    fun yaz(jeton: String?)
}

/** Anahtarı AES-GCM ile şifreler; şifreleme anahtarı telefonun Android Keystore'undan dışarı çıkmaz. */
class SifreliDepo(baglam: Context) : JetonDeposu {
    private val tercih = baglam.getSharedPreferences("kimlik", Context.MODE_PRIVATE)

    private fun anahtar(): SecretKey {
        val depo = KeyStore.getInstance("AndroidKeyStore").apply { load(null) }
        (depo.getKey(TAKMA_AD, null) as? SecretKey)?.let { return it }
        return KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, "AndroidKeyStore").run {
            init(
                KeyGenParameterSpec.Builder(TAKMA_AD, KeyProperties.PURPOSE_ENCRYPT or KeyProperties.PURPOSE_DECRYPT)
                    .setBlockModes(KeyProperties.BLOCK_MODE_GCM)
                    .setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
                    .build()
            )
            generateKey()
        }
    }

    override fun oku(): String? = try {
        tercih.getString(ALAN, null)?.let { kayit ->
            val (iv, veri) = kayit.split(':').map { Base64.decode(it, Base64.NO_WRAP) }
            val c = Cipher.getInstance(DONUSUM).apply { init(Cipher.DECRYPT_MODE, anahtar(), GCMParameterSpec(128, iv)) }
            String(c.doFinal(veri), Charsets.UTF_8)
        }
    } catch (e: Exception) {
        null   // anahtar silinmiş ya da kayıt bozuk: yeniden giriş istenir
    }

    override fun yaz(jeton: String?) {
        if (jeton == null) {
            tercih.edit().remove(ALAN).apply()
            return
        }
        try {
            val c = Cipher.getInstance(DONUSUM).apply { init(Cipher.ENCRYPT_MODE, anahtar()) }
            val veri = c.doFinal(jeton.toByteArray(Charsets.UTF_8))
            val metin = listOf(c.iv, veri).joinToString(":") { Base64.encodeToString(it, Base64.NO_WRAP) }
            tercih.edit().putString(ALAN, metin).apply()
        } catch (e: Exception) {
            tercih.edit().remove(ALAN).apply()   // şifrelenemiyorsa açık metin yazma; oturum yalnızca bu açılışta sürer
        }
    }

    private companion object {
        const val TAKMA_AD = "smartdesk_oturum"
        const val ALAN = "jeton"
        const val DONUSUM = "AES/GCM/NoPadding"
    }
}
