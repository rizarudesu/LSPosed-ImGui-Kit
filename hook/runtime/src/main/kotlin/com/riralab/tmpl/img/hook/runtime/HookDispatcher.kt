/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.hook.runtime

import com.riralab.tmpl.imgui.hook.api.HookCatalog
import com.riralab.tmpl.imgui.hook.api.HookContext
import com.riralab.tmpl.imgui.hook.api.Hooker

class HookDispatcher(
    private val catalog: HookCatalog,
    private val onHookInstalled: (HookContext, Hooker) -> Unit = { _, _ -> },
) {

    fun dispatch(context: HookContext) {
        val hooker = catalog.hookerFor(context.packageName) ?: catalog.fallbackHooker() ?: return
        try {
            hooker.install(context)
            context.logger.i("installed ${hooker.javaClass.simpleName} for ${context.packageName}")
        } catch (t: Throwable) {
            context.logger.e("install ${hooker.javaClass.simpleName} failed", t)
            return
        }
        try {
            onHookInstalled(context, hooker)
        } catch (t: Throwable) {
            context.logger.w("post-install callback failed", t)
        }
    }
}