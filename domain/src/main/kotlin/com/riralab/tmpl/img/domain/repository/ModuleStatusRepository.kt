package com.riralab.tmpl.imgui.domain.repository

import com.riralab.tmpl.imgui.domain.model.ModuleStatus

interface ModuleStatusRepository {
    fun getStatus(): ModuleStatus
    fun clearLastAttached()
}
