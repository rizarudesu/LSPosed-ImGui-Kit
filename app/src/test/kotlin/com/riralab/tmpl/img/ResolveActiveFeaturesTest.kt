package com.riralab.tmpl.imgui

import com.riralab.tmpl.imgui.domain.model.FeatureConfig
import com.riralab.tmpl.imgui.domain.usecase.ResolveActiveFeatures
import com.google.common.truth.Truth.assertThat
import org.junit.Test

class ResolveActiveFeaturesTest {

    private val useCase = ResolveActiveFeatures()

    @Test
    fun `only enabled keys are returned`() {
        val config = FeatureConfig(mapOf("a" to true, "b" to false, "c" to true))

        val result = useCase(config, listOf("a", "b", "c"))

        assertThat(result).containsExactly("a", "c").inOrder()
    }

    @Test
    fun `unknown keys default to disabled`() {
        val result = useCase(FeatureConfig.EMPTY, listOf("x"))

        assertThat(result).isEmpty()
    }
}