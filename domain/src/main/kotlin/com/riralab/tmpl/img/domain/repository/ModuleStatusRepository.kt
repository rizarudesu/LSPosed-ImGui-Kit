/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.domain.repository

import com.riralab.tmpl.imgui.domain.model.ModuleStatus

interface ModuleStatusRepository {
    fun getStatus(): ModuleStatus
    fun clearLastAttached()
}
