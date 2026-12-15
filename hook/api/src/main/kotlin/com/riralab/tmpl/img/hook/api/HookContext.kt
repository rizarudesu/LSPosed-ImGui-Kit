/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.hook.api

import android.content.Context
import com.riralab.tmpl.imgui.core.common.Logger
import com.riralab.tmpl.imgui.domain.model.FeatureConfig

class HookContext(
    val classLoader: ClassLoader,
    val packageName: String,
    val processName: String,
    val config: FeatureConfig,
    val logger: Logger,
    val appContext: Context,
) {
    val isMainProcess: Boolean get() = processName == packageName

    fun featureEnabled(key: String): Boolean = config.isEnabled(key)
}