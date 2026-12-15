/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.domain.model

data class FeatureConfig(
    private val values: Map<String, Boolean> = emptyMap(),
) {

    fun isEnabled(key: String, default: Boolean = false): Boolean = values[key] ?: default

    companion object {
        val EMPTY = FeatureConfig()
    }
}