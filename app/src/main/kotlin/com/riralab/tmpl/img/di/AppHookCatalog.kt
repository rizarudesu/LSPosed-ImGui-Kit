package com.riralab.tmpl.imgui.di

import com.riralab.tmpl.imgui.hook.api.HookCatalog
import com.riralab.tmpl.imgui.hook.api.Hooker
import com.riralab.tmpl.imgui.hook.feature.subwaysurf.SubwaySurfHooker
import com.riralab.tmpl.imgui.hook.feature.universal.UniversalHooker

class AppHookCatalog(
    private val fallback: Hooker = UniversalHooker(),
) : HookCatalog {

    private val hookers: Map<String, Hooker> = listOf(
        SubwaySurfHooker(),
    ).associateBy { it.targetPackage }

    override fun hookerFor(packageName: String): Hooker? = hookers[packageName]

    override fun fallbackHooker(): Hooker = fallback
}