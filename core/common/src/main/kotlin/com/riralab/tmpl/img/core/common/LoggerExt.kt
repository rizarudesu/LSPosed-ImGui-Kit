/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.core.common

inline fun Logger.safe(label: String, block: () -> Unit) {
    try {
        block()
    } catch (t: Throwable) {
        e("$label failed", t)
    }
}

class TaggedLogger(private val delegate: Logger, private val tag: String) : Logger {
    override fun d(message: String) = delegate.d("[$tag] $message")
    override fun i(message: String) = delegate.i("[$tag] $message")
    override fun w(message: String, throwable: Throwable?) = delegate.w("[$tag] $message", throwable)
    override fun e(message: String, throwable: Throwable?) = delegate.e("[$tag] $message", throwable)
}