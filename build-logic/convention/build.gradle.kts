import org.jetbrains.kotlin.gradle.dsl.JvmTarget

plugins {
    `kotlin-dsl`
}

java {
    sourceCompatibility = JavaVersion.VERSION_17
    targetCompatibility = JavaVersion.VERSION_17
}

kotlin {
    compilerOptions.jvmTarget.set(JvmTarget.JVM_17)
}

dependencies {
    compileOnly(libs.android.gradlePlugin)
    compileOnly(libs.kotlin.gradlePlugin)
    compileOnly(files(libs.javaClass.superclass.protectionDomain.codeSource.location))
}

gradlePlugin {
    plugins {
        register("androidApplication") {
            id = "mymodule.android.application"
            implementationClass = "buildlogic.AndroidApplicationConventionPlugin"
        }
        register("androidLibrary") {
            id = "mymodule.android.library"
            implementationClass = "buildlogic.AndroidLibraryConventionPlugin"
        }
        register("androidCompose") {
            id = "mymodule.android.compose"
            implementationClass = "buildlogic.AndroidComposeConventionPlugin"
        }
        register("jvmLibrary") {
            id = "mymodule.jvm.library"
            implementationClass = "buildlogic.JvmLibraryConventionPlugin"
        }
    }
}