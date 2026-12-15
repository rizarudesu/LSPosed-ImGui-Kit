plugins {
    id("mymodule.android.library")
}

android {
    namespace = "com.riralab.tmpl.imgui.hook.runtime"
}

dependencies {
    api(projects.hook.api)
    implementation(projects.domain)
    implementation(projects.core.common)
    implementation(projects.core.config)
    compileOnly(libs.xposed.api)

    testImplementation(projects.core.testing)
    testImplementation(libs.bundles.test.unit)
}
