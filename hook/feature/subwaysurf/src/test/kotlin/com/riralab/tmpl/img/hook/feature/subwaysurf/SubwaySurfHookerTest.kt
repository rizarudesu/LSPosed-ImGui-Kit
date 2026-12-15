/*
 * Copyright (c) 2026 Rizaru-Riralabs (https://github.com/rizarudesu/LSPosed-ImGui-Kit)
 * SPDX-License-Identifier: MIT
 */

package com.riralab.tmpl.imgui.hook.feature.subwaysurf

import android.content.Context
import com.google.common.truth.Truth.assertThat
import com.riralab.tmpl.imgui.core.testing.FakeLogger
import com.riralab.tmpl.imgui.domain.model.FeatureConfig
import com.riralab.tmpl.imgui.domain.model.TargetPackage
import com.riralab.tmpl.imgui.hook.api.HookContext
import io.mockk.mockk
import org.junit.Test

class SubwaySurfHookerTest {

    @Test
    fun `targetPackage matches Subway Surfers`() {
        val hooker = SubwaySurfHooker()
        assertThat(hooker.targetPackage).isEqualTo(TargetPackage.SUBWAY_SURF)
    }

    @Test
    fun `install skips non-main process without throwing`() {
        val logger = FakeLogger()
        val hooker = SubwaySurfHooker()
        val context = HookContext(
            classLoader = javaClass.classLoader!!,
            packageName = TargetPackage.SUBWAY_SURF,
            processName = "${TargetPackage.SUBWAY_SURF}:remote",
            config = FeatureConfig.EMPTY,
            logger = logger,
            appContext = mockk<Context>(relaxed = true),
        )

        hooker.install(context)

        assertThat(logger.entries).contains("D skip non-main process ${TargetPackage.SUBWAY_SURF}:remote")
    }
}
