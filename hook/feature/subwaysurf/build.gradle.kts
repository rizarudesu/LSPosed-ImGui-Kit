plugins {
    id("mymodule.android.library")
}

android {
    namespace = "com.riralab.tmpl.imgui.hook.feature.subwaysurf"
}

dependencies {
    implementation(projects.hook.api)
    implementation(projects.hook.runtime)
    implementation(projects.domain)
    implementation(projects.core.common)
    compileOnly(libs.xposed.api)

    testImplementation(projects.core.testing)
    testImplementation(libs.bundles.test.unit)
}
