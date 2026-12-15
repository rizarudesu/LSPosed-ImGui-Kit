package com.riralab.tmpl.imgui.hook.api

interface HookCatalog {
    fun hookerFor(packageName: String): Hooker?
    fun fallbackHooker(): Hooker? = null
}