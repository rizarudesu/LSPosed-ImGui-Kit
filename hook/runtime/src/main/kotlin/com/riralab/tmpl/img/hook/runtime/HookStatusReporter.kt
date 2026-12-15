/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.hook.runtime

import android.content.Context
import android.net.Uri
import android.os.Bundle
import com.riralab.tmpl.imgui.core.config.ConfigContract

class HookStatusReporter(
    private val context: Context,
    private val modulePackageName: String = ConfigReader.DEFAULT_MODULE_PACKAGE,
) {

    fun report(packageName: String, hookerName: String) {
        try {
            val authority = ConfigContract.authorityFor(modulePackageName)
            val extras = Bundle().apply {
                putString(ConfigContract.EXTRA_ATTACHED_PACKAGE, packageName)
                putString(ConfigContract.EXTRA_ATTACHED_HOOKER, hookerName)
            }
            context.contentResolver.call(
                Uri.parse("content://$authority"),
                ConfigContract.METHOD_REPORT_HOOK,
                packageName,
                extras,
            )
        } catch (_: Throwable) {
            // Best-effort status telemetry; ignore when target package visibility blocks IPC.
        }
    }
}
