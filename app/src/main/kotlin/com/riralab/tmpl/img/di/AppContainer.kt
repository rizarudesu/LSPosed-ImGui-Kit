/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.di

import android.content.Context
import com.riralab.tmpl.imgui.data.prefs.LocalModuleStatusRepository
import com.riralab.tmpl.imgui.data.prefs.PrefsFeatureConfigRepository
import com.riralab.tmpl.imgui.domain.repository.FeatureConfigRepository
import com.riralab.tmpl.imgui.domain.repository.ModuleStatusRepository

class AppContainer(context: Context) {
    private val appContext = context.applicationContext ?: context

    val featureConfigRepository: FeatureConfigRepository =
        PrefsFeatureConfigRepository(appContext)

    val moduleStatusRepository: ModuleStatusRepository =
        LocalModuleStatusRepository(appContext)
}
