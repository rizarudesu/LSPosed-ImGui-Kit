package com.riralab.tmpl.imgui

import android.app.Application
import com.riralab.tmpl.imgui.di.AppContainer

class ModuleApplication : Application() {

    lateinit var container: AppContainer
        private set

    override fun onCreate() {
        super.onCreate()
        container = AppContainer(this)
    }
}