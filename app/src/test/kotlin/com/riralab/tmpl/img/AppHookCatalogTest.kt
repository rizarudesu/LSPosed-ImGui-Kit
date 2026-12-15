package com.riralab.tmpl.imgui

import com.riralab.tmpl.imgui.di.AppHookCatalog
import com.riralab.tmpl.imgui.domain.model.TargetPackage
import com.riralab.tmpl.imgui.hook.feature.subwaysurf.SubwaySurfHooker
import com.riralab.tmpl.imgui.hook.feature.universal.UniversalHooker
import com.google.common.truth.Truth.assertThat
import org.junit.Test

class AppHookCatalogTest {

    @Test
    fun `all declared target packages have a hooker`() {
        val catalog = AppHookCatalog()

        for (pkg in TargetPackage.ALL) {
            assertThat(catalog.hookerFor(pkg)).isNotNull()
        }
        assertThat(catalog.hookerFor(TargetPackage.SUBWAY_SURF)).isInstanceOf(SubwaySurfHooker::class.java)
        assertThat(catalog.hookerFor("com.example.unregistered")).isNull()
        assertThat(catalog.fallbackHooker()).isInstanceOf(UniversalHooker::class.java)
    }
}
