package com.riralab.tmpl.imgui.domain.usecase

import com.riralab.tmpl.imgui.domain.model.FeatureConfig

class ResolveActiveFeatures {
    operator fun invoke(config: FeatureConfig, keys: List<String>): List<String> =
        keys.filter { config.isEnabled(it) }
}