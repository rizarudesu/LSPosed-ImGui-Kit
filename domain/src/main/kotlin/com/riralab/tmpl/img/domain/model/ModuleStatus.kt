/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.domain.model

data class ModuleStatus(
    val isModuleActive: Boolean,
    val lastAttachedPackage: String? = null,
    val lastAttachedHooker: String? = null,
    val lastAttachedAtMillis: Long? = null,
) {
    fun isVerifiedFor(packageName: String?): Boolean =
        isModuleActive && !packageName.isNullOrBlank() && lastAttachedPackage == packageName
}
