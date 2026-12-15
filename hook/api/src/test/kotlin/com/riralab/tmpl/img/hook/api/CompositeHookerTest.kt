package com.riralab.tmpl.imgui.hook.api

import android.content.Context
import com.riralab.tmpl.imgui.core.testing.FakeLogger
import com.riralab.tmpl.imgui.domain.model.FeatureConfig
import com.google.common.truth.Truth.assertThat
import io.mockk.mockk
import org.junit.Test

class CompositeHookerTest {

    @Test
    fun `installs only enabled features and isolates failures`() {
        val installed = mutableListOf<String>()
        val logger = FakeLogger()
        val hooker = object : CompositeHooker() {
            override val targetPackage: String = "com.example.target"
            override val features: List<FeatureHook> = listOf(
                object : FeatureHook {
                    override val key: String = "disabled"
                    override fun install(context: HookContext) {
                        installed += key
                    }
                },
                object : FeatureHook {
                    override val key: String = "broken"
                    override fun install(context: HookContext) {
                        throw IllegalStateException("boom")
                    }
                },
                object : FeatureHook {
                    override val key: String = "working"
                    override fun install(context: HookContext) {
                        installed += key
                    }
                },
            )
        }

        val context = HookContext(
            classLoader = javaClass.classLoader!!,
            packageName = "com.example.target",
            processName = "com.example.target",
            config = FeatureConfig(mapOf("disabled" to false, "broken" to true, "working" to true)),
            logger = logger,
            appContext = mockk<Context>(relaxed = true),
        )

        hooker.install(context)

        assertThat(installed).containsExactly("working")
        assertThat(logger.entries).contains("D skip disabled")
        assertThat(logger.entries).contains("E feature broken failed")
    }
}
