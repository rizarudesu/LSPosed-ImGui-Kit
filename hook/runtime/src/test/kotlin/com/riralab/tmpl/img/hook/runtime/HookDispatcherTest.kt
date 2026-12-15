package com.riralab.tmpl.imgui.hook.runtime

import android.content.Context
import com.riralab.tmpl.imgui.core.testing.FakeLogger
import com.riralab.tmpl.imgui.domain.model.FeatureConfig
import com.riralab.tmpl.imgui.hook.api.HookCatalog
import com.riralab.tmpl.imgui.hook.api.HookContext
import com.riralab.tmpl.imgui.hook.api.Hooker
import com.google.common.truth.Truth.assertThat
import io.mockk.mockk
import org.junit.Test

class HookDispatcherTest {

    private fun createContext(
        packageName: String,
        logger: FakeLogger,
    ): HookContext = HookContext(
        classLoader = javaClass.classLoader!!,
        packageName = packageName,
        processName = packageName,
        config = FeatureConfig.EMPTY,
        logger = logger,
        appContext = mockk<Context>(relaxed = true),
    )

    @Test
    fun `dispatch installs matching hooker and logs success`() {
        val logger = FakeLogger()
        var called = false
        val hooker = object : Hooker {
            override val targetPackage: String = "com.example.targeta"
            override fun install(context: HookContext) {
                called = true
            }
        }
        val dispatcher = HookDispatcher(object : HookCatalog {
            override fun hookerFor(packageName: String): Hooker? =
                if (packageName == hooker.targetPackage) hooker else null
        })

        dispatcher.dispatch(createContext("com.example.targeta", logger))

        assertThat(called).isTrue()
        assertThat(logger.entries.any { it.startsWith("I installed ") }).isTrue()
    }

    @Test
    fun `dispatch uses fallback hooker for non-catalog package`() {
        val logger = FakeLogger()
        var hookedPackage: String? = null
        val fallback = object : Hooker {
            override val targetPackage: String = "*"
            override fun install(context: HookContext) {
                hookedPackage = context.packageName
            }
        }
        val dispatcher = HookDispatcher(object : HookCatalog {
            override fun hookerFor(packageName: String): Hooker? = null
            override fun fallbackHooker(): Hooker = fallback
        })

        dispatcher.dispatch(createContext("com.example.game", logger))

        assertThat(hookedPackage).isEqualTo("com.example.game")
        assertThat(logger.entries.any { it.startsWith("I installed ") }).isTrue()
    }

    @Test
    fun `dispatch ignores unknown packages without fallback and catches hooker errors`() {
        val logger = FakeLogger()
        val failingHooker = object : Hooker {
            override val targetPackage: String = "com.example.broken"
            override fun install(context: HookContext) {
                error("install error")
            }
        }
        val dispatcher = HookDispatcher(object : HookCatalog {
            override fun hookerFor(packageName: String): Hooker? =
                if (packageName == failingHooker.targetPackage) failingHooker else null
        })

        dispatcher.dispatch(createContext("com.example.unknown", logger))
        assertThat(logger.entries).isEmpty()

        dispatcher.dispatch(createContext("com.example.broken", logger))
        assertThat(logger.entries.any { it.startsWith("E install ") }).isTrue()
    }

    @Test
    fun `dispatch invokes onHookInstalled callback only after successful install`() {
        val logger = FakeLogger()
        val installed = mutableListOf<Pair<String, String>>()
        val workingHooker = object : Hooker {
            override val targetPackage: String = "com.example.ok"
            override fun install(context: HookContext) = Unit
        }
        val failingHooker = object : Hooker {
            override val targetPackage: String = "com.example.fail"
            override fun install(context: HookContext) {
                error("boom")
            }
        }
        val dispatcher = HookDispatcher(
            catalog = object : HookCatalog {
                override fun hookerFor(packageName: String): Hooker? = when (packageName) {
                    workingHooker.targetPackage -> workingHooker
                    failingHooker.targetPackage -> failingHooker
                    else -> null
                }
            },
            onHookInstalled = { ctx, hooker ->
                installed += ctx.packageName to hooker.javaClass.simpleName
                error("callback error should not fail dispatch")
            },
        )

        dispatcher.dispatch(createContext("com.example.fail", logger))
        assertThat(installed).isEmpty()

        dispatcher.dispatch(createContext("com.example.ok", logger))
        assertThat(installed).hasSize(1)
        assertThat(installed.first().first).isEqualTo("com.example.ok")
        assertThat(logger.entries.any { it.startsWith("I installed ") }).isTrue()
    }
}
