package com.riralab.tmpl.imgui.domain

import com.riralab.tmpl.imgui.domain.model.FeatureConfig
import com.riralab.tmpl.imgui.domain.usecase.IsFeatureEnabled
import com.google.common.truth.Truth.assertThat
import org.junit.Test

class FeatureConfigTest {

    @Test
    fun `isEnabled returns stored value or default`() {
        val config = FeatureConfig(mapOf("a" to true, "b" to false))

        assertThat(config.isEnabled("a")).isTrue()
        assertThat(config.isEnabled("b")).isFalse()
        assertThat(config.isEnabled("missing")).isFalse()
        assertThat(config.isEnabled("missing", default = true)).isTrue()
    }

    @Test
    fun `IsFeatureEnabled delegates to config`() {
        val useCase = IsFeatureEnabled()
        val config = FeatureConfig(mapOf("ads" to true))

        assertThat(useCase(config, "ads")).isTrue()
        assertThat(useCase(config, "premium")).isFalse()
    }
}
