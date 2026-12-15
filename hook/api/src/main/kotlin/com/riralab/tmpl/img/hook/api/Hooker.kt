package com.riralab.tmpl.imgui.hook.api

interface Hooker {
    val targetPackage: String
    fun install(context: HookContext)
}