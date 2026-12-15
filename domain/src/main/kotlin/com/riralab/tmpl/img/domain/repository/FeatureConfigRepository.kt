package com.riralab.tmpl.imgui.domain.repository

import com.riralab.tmpl.imgui.domain.model.FeatureConfig

interface FeatureConfigRepository {
    fun snapshot(): FeatureConfig
    fun setEnabled(key: String, enabled: Boolean)
}