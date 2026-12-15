/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.hook.feature.subwaysurf

import com.riralab.tmpl.imgui.core.common.safe
import com.riralab.tmpl.imgui.domain.model.TargetPackage
import com.riralab.tmpl.imgui.hook.api.CompositeHooker
import com.riralab.tmpl.imgui.hook.api.FeatureHook
import com.riralab.tmpl.imgui.hook.api.HookContext
import com.riralab.tmpl.imgui.hook.runtime.NativeImGuiLoader

/**
 * Dedicated hooker for Subway Surfers ([TargetPackage.SUBWAY_SURF]).
 */
class SubwaySurfHooker : CompositeHooker() {

    override val targetPackage: String = TargetPackage.SUBWAY_SURF

    override val features: List<FeatureHook> = emptyList()

    override fun install(context: HookContext) {
        if (!context.isMainProcess) {
            context.logger.d("skip non-main process ${context.processName}")
            return
        }
        context.logger.safe("subway surf base hook (${context.packageName})") {
            installBaseHooks(context)
        }
        super.install(context)
    }

    private fun installBaseHooks(context: HookContext) {
        context.logger.i("SubwaySurfHooker attached to ${context.packageName} (process=${context.processName})")
        NativeImGuiLoader.installIfActivated(context)
    }
}
