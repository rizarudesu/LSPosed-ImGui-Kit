/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.hook.api

import com.riralab.tmpl.imgui.core.common.safe

abstract class CompositeHooker : Hooker {

    protected abstract val features: List<FeatureHook>

    override fun install(context: HookContext) {
        for (feature in features) {
            if (!context.featureEnabled(feature.key)) {
                context.logger.d("skip ${feature.key}")
                continue
            }
            context.logger.safe("feature ${feature.key}") { feature.install(context) }
        }
    }
}