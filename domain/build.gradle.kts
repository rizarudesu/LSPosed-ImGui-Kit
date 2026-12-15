plugins {
    id("mymodule.jvm.library")
}

dependencies {
    api(projects.core.common)
    testImplementation(libs.bundles.test.unit)
}