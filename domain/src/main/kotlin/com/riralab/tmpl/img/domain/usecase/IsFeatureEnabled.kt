package com.riralab.tmpl.imgui.domain.usecase

import com.riralab.tmpl.imgui.domain.model.FeatureConfig

class IsFeatureEnabled {
    operator fun invoke(config: FeatureConfig, key: String): Boolean = config.isEnabled(key)
}