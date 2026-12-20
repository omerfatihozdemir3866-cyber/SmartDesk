package com.smartdesk.app.ui

import androidx.annotation.StringRes
import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import com.smartdesk.app.R
import com.smartdesk.app.data.Ayarlar
import com.smartdesk.app.data.Durum
import com.smartdesk.app.data.FirebaseRepo
import com.smartdesk.app.data.Gunluk
import com.smartdesk.app.data.JsonAgac
import com.smartdesk.app.data.Kimlik
import com.smartdesk.app.data.Olcum
import com.smartdesk.app.data.Oturum
import java.time.LocalDate
import kotlinx.coroutines.async
import kotlinx.coroutines.awaitAll
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.collectLatest
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch
import org.json.JSONObject

enum class Baglanti { BAGLANIYOR, CANLI, HATA }

data class UiDurum(
    val durum: Durum? = null,
    val alinmaZamani: Long = 0L,       // telefonda verinin geldiği an
    val simdi: Long = System.currentTimeMillis(),
    val baglanti: Baglanti = Baglanti.BAGLANIYOR,
    val hataMesaji: String? = null,
    val ayarlar: Ayarlar? = null,
    val ayarKaydediliyor: Boolean = false,
    val gunlukler: List<Gunluk> = emptyList(),
    val oturumlar: List<Oturum> = emptyList(),
    val gecmisYukleniyor: Boolean = false,
    val ortamTarihi: LocalDate = LocalDate.now(),
    val olcumler: List<Olcum> = emptyList(),
    val olcumYukleniyor: Boolean = false,
    val analizOlcumleri: List<Olcum> = emptyList(),   // son 7 günün dakikalık ölçümleri
    val analizYukleniyor: Boolean = false,
    @StringRes val bildirim: Int? = null,
) {
    /** Masa dokunmatik tuşla kapatıldıysa son durum "KAPALI" olur. */
    val masaKapatildi: Boolean
        get() = durum?.mod == "KAPALI"

    /** Masa son 15 sn içinde veri gönderdiyse (ve kapatılmadıysa) çevrimiçidir. */
    val masaCevrimici: Boolean
        get() = durum != null && !masaKapatildi && durum.guncelleme > 0 && simdi - durum.guncelleme < 15_000

    /** Güncellemeler arasında geri sayımı akıcı göstermek için tahmini kalan süre. */
    val tahminiKalanSn: Int
        get() {
            val d = durum ?: return 0
            val sayiyor = (d.mod == "CALISMA" && d.masada) || d.mod == "MOLA"
            if (!sayiyor || !masaCevrimici) return d.kalanSn
            val gecen = ((simdi - alinmaZamani) / 1000).toInt().coerceIn(0, 5)
            return (d.kalanSn - gecen).coerceAtLeast(0)
        }
}

class MainViewModel : ViewModel() {
    private val _ui = MutableStateFlow(UiDurum())
    val ui: StateFlow<UiDurum> = _ui.asStateFlow()

    private var durumJson: JSONObject? = null

    // Geçmiş günlerin ölçümleri değişmez: bir kez indirip sakla.
    // (init'ten ÖNCE tanımlı olmalı, yoksa init içinde null olur)
    private val gunOnbellek = mutableMapOf<String, List<Olcum>>()

    init {
        viewModelScope.launch {
            // Giriş yapılınca her şey baştan yüklenir, çıkışta ekrandaki veriler silinir
            Kimlik.girisli.collectLatest { girisli ->
                durumJson = null
                gunOnbellek.clear()
                _ui.value = UiDurum()
                if (girisli) {
                    ayarlariYukle()
                    gecmisiYukle()
                    durumuDinle()
                }
            }
        }
        viewModelScope.launch {
            while (true) {
                _ui.update { it.copy(simdi = System.currentTimeMillis()) }
                delay(500)
            }
        }
    }

    private suspend fun durumuDinle() {
        FirebaseRepo.dinle("durum").collect { olay ->
            when (olay) {
                is FirebaseRepo.Olay.Baglandi ->
                    _ui.update { it.copy(baglanti = Baglanti.CANLI, hataMesaji = null) }
                is FirebaseRepo.Olay.Hata ->
                    _ui.update { it.copy(baglanti = Baglanti.HATA, hataMesaji = olay.mesaj) }
                is FirebaseRepo.Olay.Veri -> {
                    durumJson = JsonAgac.uygula(durumJson, olay.tur, olay.yol, olay.veri)
                    _ui.update {
                        it.copy(
                            durum = Durum.from(durumJson),
                            alinmaZamani = System.currentTimeMillis(),
                            baglanti = Baglanti.CANLI,
                        )
                    }
                }
            }
        }
    }

    fun cikisYap() = Kimlik.cikis()

    fun komut(islem: String, @StringRes aciklama: Int) {
        viewModelScope.launch {
            val ok = FirebaseRepo.komutGonder(islem)
            bildir(if (ok) aciklama else R.string.h_komut)
        }
    }

    fun ayarlariYukle() {
        viewModelScope.launch {
            FirebaseRepo.ayarlariOku()?.let { a -> _ui.update { it.copy(ayarlar = a) } }
        }
    }

    fun ayarlariKaydet(a: Ayarlar) {
        viewModelScope.launch {
            _ui.update { it.copy(ayarKaydediliyor = true) }
            val ok = FirebaseRepo.ayarlariKaydet(a)
            _ui.update { it.copy(ayarKaydediliyor = false, ayarlar = if (ok) a else it.ayarlar) }
            bildir(if (ok) R.string.ayar_gitti else R.string.h_ayar)
        }
    }

    fun gecmisiYukle() {
        viewModelScope.launch {
            _ui.update { it.copy(gecmisYukleniyor = true) }
            val g = FirebaseRepo.gunlukleriOku()
            val o = FirebaseRepo.oturumlariOku()
            _ui.update { it.copy(gunlukler = g, oturumlar = o, gecmisYukleniyor = false) }
        }
        olcumleriYukle(_ui.value.ortamTarihi)
        analizYukle()
    }

    private fun analizYukle() {
        viewModelScope.launch {
            _ui.update { it.copy(analizYukleniyor = true) }
            val bugun = LocalDate.now()
            val gunler = (6 downTo 0).map { bugun.minusDays(it.toLong()).toString() }
            val sonuc = gunler.map { g ->
                async {
                    gunOnbellek[g] ?: FirebaseRepo.olcumleriOku(g)?.also {
                        if (g != bugun.toString()) gunOnbellek[g] = it
                    } ?: emptyList()
                }
            }.awaitAll().flatten()
            _ui.update { it.copy(analizOlcumleri = sonuc, analizYukleniyor = false) }
        }
    }

    /** Ortam grafikleri için günü değiştir (gun: -1 önceki, +1 sonraki). */
    fun ortamGunu(gun: Long) {
        val yeni = _ui.value.ortamTarihi.plusDays(gun)
        if (yeni.isAfter(LocalDate.now())) return
        olcumleriYukle(yeni)
    }

    private fun olcumleriYukle(tarih: LocalDate) {
        viewModelScope.launch {
            _ui.update { it.copy(ortamTarihi = tarih, olcumYukleniyor = true) }
            val o = FirebaseRepo.olcumleriOku(tarih.toString())
            _ui.update {
                if (it.ortamTarihi != tarih) it   // bu arada başka güne geçildi
                else it.copy(olcumler = o ?: emptyList(), olcumYukleniyor = false)
            }
            if (o == null) bildir(R.string.h_olcum)
        }
    }

    fun bildirimGosterildi() = _ui.update { it.copy(bildirim = null) }

    private fun bildir(@StringRes m: Int) = _ui.update { it.copy(bildirim = m) }
}
