/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.core.common

fun ClassLoader.classOrNull(name: String): Class<*>? = try {
    Class.forName(name, false, this)
} catch (_: Throwable) {
    null
}