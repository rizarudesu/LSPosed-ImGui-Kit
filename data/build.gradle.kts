plugins {
    id("mymodule.android.library")
}

android {
    namespace = "com.riralab.tmpl.imgui.data"
}

dependencies {
    implementation(projects.domain)
    implementation(projects.core.config)
    implementation(projects.core.common)
    implementation(libs.bundles.coroutines)
}