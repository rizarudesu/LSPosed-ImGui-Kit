/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.hook.runtime

import android.content.Context
import android.net.Uri
import com.riralab.tmpl.imgui.core.config.ConfigContract
import com.riralab.tmpl.imgui.domain.model.FeatureConfig
import de.robv.android.xposed.XSharedPreferences

class ConfigReader(
    private val context: Context,
    private val modulePackageName: String = DEFAULT_MODULE_PACKAGE,
) {

    fun snapshot(): FeatureConfig =
        readFromXSharedPreferences()
            ?: readFromContentProvider()
            ?: FeatureConfig.EMPTY

    private fun readFromXSharedPreferences(): FeatureConfig? = try {
        val prefs = XSharedPreferences(modulePackageName, ConfigContract.PREFS_NAME)
        if (!prefs.file.canRead()) {
            null
        } else {
            prefs.reload()
            val booleans = prefs.all.mapNotNull { (key, value) ->
                (value as? Boolean)?.let { key to it }
            }.toMap()
            FeatureConfig(values = booleans)
        }
    } catch (_: Throwable) {
        null
    }

    private fun readFromContentProvider(): FeatureConfig? {
        val authority = ConfigContract.authorityFor(modulePackageName)
        val bundle = try {
            context.contentResolver.call(
                Uri.parse("content://$authority"),
                ConfigContract.METHOD_SNAPSHOT,
                null,
                null,
            )
        } catch (_: Throwable) {
            null
        } ?: return null

        val keys = bundle.getStringArrayList(ConfigContract.EXTRA_KEYS).orEmpty()
        val values = bundle.getBooleanArray(ConfigContract.EXTRA_VALUES) ?: BooleanArray(0)
        return FeatureConfig(values = keys.zip(values.asList()).toMap())
    }

    companion object {
        const val DEFAULT_MODULE_PACKAGE = "com.riralab.tmpl.imgui"
    }
}
