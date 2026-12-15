package com.riralab.tmpl.imgui.hook.feature.universal

import com.riralab.tmpl.imgui.core.common.safe
import com.riralab.tmpl.imgui.hook.api.HookContext
import com.riralab.tmpl.imgui.hook.api.Hooker
import com.riralab.tmpl.imgui.hook.runtime.NativeImGuiLoader

/**
 * Fallback hooker for arbitrary Unity games injected via LSPosed Scope.
 */
class UniversalHooker : Hooker {

    override val targetPackage: String = "*"

    override fun install(context: HookContext) {
        if (!context.isMainProcess) {
            context.logger.d("skip non-main process ${context.processName}")
            return
        }
        context.logger.safe("universal hook (${context.packageName})") {
            installUniversalHooks(context)
        }
    }

    private fun installUniversalHooks(context: HookContext) {
        context.logger.i("UniversalHooker attached to ${context.packageName} (process=${context.processName})")
        NativeImGuiLoader.installIfActivated(context)
    }
}
