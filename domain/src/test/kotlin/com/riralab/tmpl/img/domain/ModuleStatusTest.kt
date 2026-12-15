package com.riralab.tmpl.imgui.domain

import com.google.common.truth.Truth.assertThat
import com.riralab.tmpl.imgui.domain.model.ModuleStatus
import org.junit.Test

class ModuleStatusTest {

    @Test
    fun `isVerifiedFor returns true only when module is active and attached package matches`() {
        val status = ModuleStatus(
            isModuleActive = true,
            lastAttachedPackage = "com.example.targeta",
            lastAttachedHooker = "TargetAHooker",
            lastAttachedAtMillis = 1_700_000_000_000L,
        )

        assertThat(status.isVerifiedFor("com.example.targeta")).isTrue()
        assertThat(status.isVerifiedFor("com.example.targetb")).isFalse()
        assertThat(status.isVerifiedFor(null)).isFalse()
        assertThat(status.isVerifiedFor("  ")).isFalse()
    }

    @Test
    fun `isVerifiedFor returns false when module is inactive even if package matches`() {
        val status = ModuleStatus(
            isModuleActive = false,
            lastAttachedPackage = "com.example.targeta",
        )

        assertThat(status.isVerifiedFor("com.example.targeta")).isFalse()
    }
}
