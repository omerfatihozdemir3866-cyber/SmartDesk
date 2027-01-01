import java.util.Properties

plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
    id("org.jetbrains.kotlin.plugin.compose")
}

val yerel = Properties().apply {
    val f = rootProject.file("local.properties")
    if (f.exists()) f.inputStream().use { load(it) }
}

android {
    namespace = "com.smartdesk.app"
    compileSdk = 34

    // Bütün APK'lar (bilgisayarda ve GitHub'da derlenen) AYNI anahtarla imzalanmalı; yoksa yeni sürüm
    // telefondaki eskisinin üstüne kurulamaz. Anahtar: IMZA_DOSYASI ortam değişkeni (GitHub Actions),
    // yoksa local.properties'teki imza.dosyasi, yoksa ~/.android/debug.keystore.
    // Beklenen sertifika parmak izi: docs/ANDROID.md ("İmza").
    signingConfigs {
        create("ortak") {
            val yol = System.getenv("IMZA_DOSYASI") ?: yerel.getProperty("imza.dosyasi")
                ?: (System.getProperty("user.home") + "/.android/debug.keystore")
            storeFile = file(yol)
            storePassword = "android"
            keyAlias = "androiddebugkey"
            keyPassword = "android"
        }
    }

    defaultConfig {
        applicationId = "com.smartdesk.app"
        minSdk = 26
        targetSdk = 34
        versionCode = 10
        versionName = "1.5.1"

        // Firebase adresi depoya konmaz: önce FIREBASE_URL ortam değişkeni (GitHub Actions),
        // yoksa local.properties'teki firebase.url okunur. "-Pgenel" ile ikisi de yok sayılır:
        // uygulama ilk açılışta adresi sorar, böylece aynı APK'yı herkes kendi projesiyle kullanır.
        val genel = project.hasProperty("genel")
        val firebaseUrl = if (genel) "" else System.getenv("FIREBASE_URL") ?: yerel.getProperty("firebase.url") ?: ""
        if (firebaseUrl.isBlank()) logger.lifecycle("Genel APK: Firebase adresi ilk açılışta sorulacak")
        buildConfigField("String", "FIREBASE_URL", "\"$firebaseUrl\"")

        // Boşsa uygulama giriş istemez (kurallar kapatılmadan önceki düzen)
        val apiKey = if (firebaseUrl.isBlank()) "" else System.getenv("FIREBASE_API_KEY") ?: yerel.getProperty("firebase.apiKey") ?: ""
        buildConfigField("String", "FIREBASE_API_KEY", "\"$apiKey\"")
    }

    buildTypes {
        release {
            isMinifyEnabled = true
            isShrinkResources = true
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro")
            // Yarışma/test dağıtımı için debug anahtarıyla imzalanır (Play Store için ayrı anahtar gerekir)
            signingConfig = signingConfigs.getByName("ortak")
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions { jvmTarget = "17" }
    buildFeatures { compose = true; buildConfig = true }
}

dependencies {
    val composeBom = platform("androidx.compose:compose-bom:2024.09.03")
    implementation(composeBom)
    implementation("androidx.compose.ui:ui")
    implementation("androidx.compose.ui:ui-graphics")
    implementation("androidx.compose.foundation:foundation")
    implementation("androidx.compose.material3:material3")
    implementation("androidx.compose.material:material-icons-extended")
    implementation("androidx.core:core-ktx:1.13.1")
    implementation("androidx.activity:activity-compose:1.9.2")
    implementation("androidx.lifecycle:lifecycle-runtime-compose:2.8.6")
    implementation("androidx.lifecycle:lifecycle-viewmodel-compose:2.8.6")
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-android:1.8.1")

    testImplementation("junit:junit:4.13.2")
    testImplementation("org.json:json:20240303")   // Android'deki org.json testlerde boş gövdelidir
}
