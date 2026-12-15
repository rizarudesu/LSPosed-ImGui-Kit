/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.core.config

object ConfigContract {
    const val PREFS_NAME = "feature_config"
    const val STATUS_PREFS_NAME = "hook_status"
    const val AUTHORITY_SUFFIX = ".config"
    const val AUTHORITY = "com.riralab.tmpl.imgui.config"
    const val METHOD_SNAPSHOT = "snapshot"
    const val METHOD_REPORT_HOOK = "report_hook"

    const val EXTRA_KEYS = "keys"
    const val EXTRA_VALUES = "values"

    const val EXTRA_ATTACHED_PACKAGE = "attached_package"
    const val EXTRA_ATTACHED_HOOKER = "attached_hooker"
    const val EXTRA_ATTACHED_AT = "attached_at"

    fun authorityFor(packageName: String): String = "$packageName$AUTHORITY_SUFFIX"
}