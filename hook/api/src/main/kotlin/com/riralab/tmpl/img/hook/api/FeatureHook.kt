package com.riralab.tmpl.imgui.hook.api

interface FeatureHook {
    val key: String
    fun install(context: HookContext)
}