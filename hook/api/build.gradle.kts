plugins {
    id("mymodule.android.library")
}

android {
    namespace = "com.riralab.tmpl.imgui.hook.api"
}

dependencies {
    api(projects.domain)
    api(projects.core.common)

    testImplementation(projects.core.testing)
    testImplementation(libs.bundles.test.unit)
}
