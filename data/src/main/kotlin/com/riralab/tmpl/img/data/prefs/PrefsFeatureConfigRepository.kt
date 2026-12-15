/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.data.prefs

import android.content.Context
import android.content.SharedPreferences
import com.riralab.tmpl.imgui.core.config.ConfigContract
import com.riralab.tmpl.imgui.domain.model.FeatureConfig
import com.riralab.tmpl.imgui.domain.repository.FeatureConfigRepository

internal fun isWorldReadablePrefsSupported(context: Context): Boolean {
    val appContext = context.applicationContext ?: context
    return try {
        @Suppress("DEPRECATION", "WorldReadableFiles")
        appContext.getSharedPreferences(ConfigContract.PREFS_NAME, Context.MODE_WORLD_READABLE)
        true
    } catch (_: SecurityException) {
        false
    }
}

internal fun openFeaturePreferences(context: Context): SharedPreferences {
    val appContext = context.applicationContext ?: context
    return try {
        @Suppress("DEPRECATION", "WorldReadableFiles")
        appContext.getSharedPreferences(ConfigContract.PREFS_NAME, Context.MODE_WORLD_READABLE)
    } catch (_: SecurityException) {
        appContext.getSharedPreferences(ConfigContract.PREFS_NAME, Context.MODE_PRIVATE)
    }
}

class PrefsFeatureConfigRepository(context: Context) : FeatureConfigRepository {

    private val prefs: SharedPreferences = openFeaturePreferences(context)

    override fun snapshot(): FeatureConfig {
        val all = prefs.all
        val booleans = all.mapNotNull { (key, value) ->
            (value as? Boolean)?.let { key to it }
        }.toMap()
        return FeatureConfig(values = booleans)
    }

    override fun setEnabled(key: String, enabled: Boolean) {
        prefs.edit().putBoolean(key, enabled).apply()
    }
}
