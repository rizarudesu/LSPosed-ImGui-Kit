/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.core.testing

import com.riralab.tmpl.imgui.core.common.Logger

class FakeLogger : Logger {
    val entries = mutableListOf<String>()

    override fun d(message: String) { entries += "D $message" }
    override fun i(message: String) { entries += "I $message" }
    override fun w(message: String, throwable: Throwable?) { entries += "W $message" }
    override fun e(message: String, throwable: Throwable?) { entries += "E $message" }
}