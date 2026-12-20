package com.smartdesk.app

import android.app.Application
import com.smartdesk.app.data.Kimlik
import com.smartdesk.app.data.SifreliDepo

class SmartDeskUygulamasi : Application() {
    override fun onCreate() {
        super.onCreate()
        Kimlik.baslat(SifreliDepo(this))
    }
}
