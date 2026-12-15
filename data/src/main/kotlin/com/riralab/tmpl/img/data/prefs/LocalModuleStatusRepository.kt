/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.data.prefs

import android.content.Context
import android.content.SharedPreferences
import com.riralab.tmpl.imgui.core.config.ConfigContract
import com.riralab.tmpl.imgui.domain.model.ModuleStatus
import com.riralab.tmpl.imgui.domain.repository.ModuleStatusRepository

internal fun openStatusPreferences(context: Context): SharedPreferences {
    val appContext = context.applicationContext ?: context
    return appContext.getSharedPreferences(ConfigContract.STATUS_PREFS_NAME, Context.MODE_PRIVATE)
}

class LocalModuleStatusRepository(context: Context) : ModuleStatusRepository {

    private val appContext = context.applicationContext ?: context
    private val statusPrefs: SharedPreferences = openStatusPreferences(appContext)

    override fun getStatus(): ModuleStatus {
        val active = isWorldReadablePrefsSupported(appContext)
        val attachedPkg = statusPrefs.getString(ConfigContract.EXTRA_ATTACHED_PACKAGE, null)
            ?.trim()
            ?.takeIf { it.isNotEmpty() }
        val attachedHooker = statusPrefs.getString(ConfigContract.EXTRA_ATTACHED_HOOKER, null)
            ?.trim()
            ?.takeIf { it.isNotEmpty() }
        val attachedAt = if (statusPrefs.contains(ConfigContract.EXTRA_ATTACHED_AT)) {
            statusPrefs.getLong(ConfigContract.EXTRA_ATTACHED_AT, 0L).takeIf { it > 0L }
        } else {
            null
        }
        return ModuleStatus(
            isModuleActive = active,
            lastAttachedPackage = attachedPkg,
            lastAttachedHooker = attachedHooker,
            lastAttachedAtMillis = attachedAt,
        )
    }

    override fun clearLastAttached() {
        statusPrefs.edit().clear().apply()
    }
}
