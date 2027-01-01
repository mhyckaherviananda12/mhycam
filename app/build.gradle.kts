plugins {
    id("com.android.application")
}

fun com.android.build.api.dsl.ApplicationBuildType.kamera(paket: String) {
    resValue("string", "kamera_pabrik", paket)
    manifestPlaceholders["kameraPabrik"] = paket
}

android {
    namespace = "app.mhycam"
    compileSdk = 34
    System.getenv("NDK_VERSI")?.let { ndkVersion = it }

    defaultConfig {
        applicationId = "app.mhycam"
        minSdk = 26
        targetSdk = 34
        versionCode = (System.getenv("GITHUB_RUN_NUMBER") ?: "2").toInt() + 1
        versionName = "1.0." + (System.getenv("GITHUB_RUN_NUMBER") ?: "0")
        externalNativeBuild { cmake { arguments += listOf("-DANDROID_STL=c++_static") } }
    }

    // Kunci tetap supaya versi baru bisa dipasang menimpa versi lama.
    signingConfigs {
        create("tetap") {
            storeFile = file("kunci.jks")
            storePassword = "dac0f132a069d4fe"
            keyAlias = "kunci"
            keyPassword = "dac0f132a069d4fe"
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            signingConfig = signingConfigs.getByName("tetap")
            ndk { abiFilters += listOf("arm64-v8a", "armeabi-v7a") }
            kamera("com.sec.android.app.camera")
        }
        // Versi uji memakai kamera bawaan emulator supaya alur kamera bawaan ikut teruji.
        debug {
            signingConfig = signingConfigs.getByName("tetap")
            ndk { abiFilters += listOf("x86_64") }
            externalNativeBuild { cmake { arguments += listOf("-DCMAKE_BUILD_TYPE=Release") } }
            kamera("com.android.camera2")
        }
    }

    externalNativeBuild { cmake { path = file("src/main/cpp/CMakeLists.txt") } }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    lint {
        checkReleaseBuilds = false
        abortOnError = false
    }
}
