package com.smartdesk.app

import android.app.Application
import com.smartdesk.app.data.Kimlik
import com.smartdesk.app.data.SifreliDepo
import com.smartdesk.app.data.Sunucu

class SmartDeskUygulamasi : Application() {
    override fun onCreate() {
        super.onCreate()
        Sunucu.baslat(this)
        Kimlik.baslat(SifreliDepo(this))
    }
}
