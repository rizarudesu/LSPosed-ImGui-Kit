plugins {
    id("mymodule.jvm.library")
}

dependencies {
    testImplementation(libs.bundles.test.unit)
}