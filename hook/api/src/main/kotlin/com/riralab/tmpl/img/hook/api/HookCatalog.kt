/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.hook.api

interface HookCatalog {
    fun hookerFor(packageName: String): Hooker?
    fun fallbackHooker(): Hooker? = null
}