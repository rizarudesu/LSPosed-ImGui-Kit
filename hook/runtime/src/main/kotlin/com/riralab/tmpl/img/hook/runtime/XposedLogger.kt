/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.hook.runtime

import com.riralab.tmpl.imgui.core.common.Logger
import de.robv.android.xposed.XposedBridge

class XposedLogger(private val tag: String) : Logger {

    override fun d(message: String) = log("D", message)
    override fun i(message: String) = log("I", message)
    override fun w(message: String, throwable: Throwable?) = log("W", message, throwable)
    override fun e(message: String, throwable: Throwable?) = log("E", message, throwable)

    private fun log(level: String, message: String, throwable: Throwable? = null) {
        XposedBridge.log("[$tag] $level $message")
        if (throwable != null) XposedBridge.log(throwable)
    }
}