/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.di

import com.riralab.tmpl.imgui.hook.api.HookCatalog
import com.riralab.tmpl.imgui.hook.api.Hooker
import com.riralab.tmpl.imgui.hook.feature.subwaysurf.SubwaySurfHooker

class AppHookCatalog : HookCatalog {

    private val hookers: Map<String, Hooker> = listOf(
        SubwaySurfHooker(),
    ).associateBy { it.targetPackage }

    override fun hookerFor(packageName: String): Hooker? = hookers[packageName]
}