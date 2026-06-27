# Video Combiner for Android (`video-combiner`)

[![JitPack](https://jitpack.io/v/iamMehtab7/video-combiner.svg)](https://jitpack.io/#iamMehtab7/video-combiner)
![Android Minimum SDK](https://img.shields.io/badge/minSdk-23-brightgreen.svg)
![Platform](https://img.shields.io/badge/platform-Android-orange.svg)

A high-performance, lightweight background native media engine designed to stitch separate video and audio tracks natively on Android devices. Powered by optimized JNI compilation layers, it handles stream multiplexing (remuxing) without re-encoding, finishing tasks in under a second with zero quality loss.

---

## 🚀 Features
- **Lightning Fast Muxing:** Combines audio and video tracks without re-encoding, running at hardware filesystem limits.
- **DASH/High-Res Ready:** Perfect for merging separate YouTube video (e.g., 4K/1080p) and audio streams from raw DASH/HLS segments.
- **Tiny Footprint:** Stripped down to handle only core container layouts (MP4/M4A/MOV) to maximize space efficiency.
- **Background Execution:** Runs cleanly as a decoupled logic module with no UI overhead.
- **Modern Architecture:** Ready for Jetpack Compose and Kotlin-first projects targeting Android SDK 37+.
- **ABI Support:** Optimized for `armeabi-v7a` and `arm64-v8a`.

---

## 📦 Installation

You can integrate this library into your Android project in two ways: via **Maven (JitPack)** or as a **Local Binary Asset (`.aar`)**.

### Option A: Remote Dependency via Maven (Recommended)

**1. Add the JitPack Repository**
Open your root-level `settings.gradle.kts` file and add the JitPack URL inside the `dependencyResolutionManagement` block:

```kotlin
dependencyResolutionManagement {
    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS)
    repositories {
        google()
        mavenCentral()
        maven { url = uri("https://jitpack.io") }
    }
}
```

**2. Add the Dependency**
Open your application module-level `build.gradle.kts` file (usually inside the `app` folder) and add this line to your `dependencies` block:

```kotlin
dependencies {
    // High-performance background media multiplexer engine
    implementation("com.github.iamMehtab7:video-combiner:1.0.0")
}
```

---

### Option B: Local Binary Asset (`.aar`)

If you prefer to manually pack the binary into your source repository:

1. Download the latest compiled `app-release.aar` from the **Releases** tab.
2. Place the file inside your local application module's library directory:
   `YourAndroidProject/app/libs/video-combiner-release.aar`
3. Open your application module's `build.gradle.kts` file and add the local file dependency:

```kotlin
dependencies {
    implementation(files("libs/video-combiner-release.aar"))
}
```

---

## 🛠️ Permissions Configuration

The library operates on local device files. Ensure your application's `AndroidManifest.xml` includes the necessary storage flags. For API 33+, use granular media permissions.

```xml
<manifest xmlns:android="http://schemas.android.com/apk/res/android">

    <!-- For API 32 and below -->
    <uses-permission android:name="android.permission.READ_EXTERNAL_STORAGE" android:maxSdkVersion="32" />
    <uses-permission android:name="android.permission.WRITE_EXTERNAL_STORAGE" android:maxSdkVersion="29" />

    <!-- For API 33+ -->
    <uses-permission android:name="android.permission.READ_MEDIA_VIDEO" />
    <uses-permission android:name="android.permission.READ_MEDIA_AUDIO" />

    <application
        android:requestLegacyExternalStorage="true">
        ...
    </application>
</manifest>
```

---

## 💻 Technical Usage Implementation

Integrating the execution pipeline into your application is straightforward. Always run the multiplexing on a background thread.

```kotlin
import android.util.Log
import com.al_khushi.videocombiner.VideoCombiner
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

suspend fun processDownloadedStreams(
    rawVideoPath: String, 
    rawAudioPath: String, 
    finalOutputPath: String
) {
    // Shift execution off the Main Thread
    withContext(Dispatchers.IO) {
        Log.d("MediaMuxer", "Initializing native stream multiplexing pipeline...")
        
        // Execute the native C/C++ combining algorithm
        val processingSuccess = VideoCombiner.mergeTracks(
            videoPath = rawVideoPath,   // e.g., "/storage/emulated/0/Download/video.mp4"
            audioPath = rawAudioPath,   // e.g., "/storage/emulated/0/Download/audio.m4a"
            outputPath = finalOutputPath // e.g., "/storage/emulated/0/Download/merged_output.mp4"
        )
        
        if (processingSuccess) {
            Log.d("MediaMuxer", "Muxing pipeline completed successfully!")
        } else {
            Log.e("MediaMuxer", "Native layer returned a failure flag.")
        }
    }
}
```

---

## 🏗️ Architecture Under the Hood

The engine uses a JNI bridge to maintain high-speed execution directly above the filesystem layer.

```
+-------------------------------------------------------+
|                 Your Android Application              |
+-------------------------------------------------------+
                           |
                           v  (Kotlin Interface Call)
+-------------------------------------------------------+
|     JNI Layer Bridge Engine (`VideoCombiner.kt`)      |
+-------------------------------------------------------+
                           |
                           v  (C/C++ Native Boundary)
+-------------------------------------------------------+
|      Native Merging Module Core (`combin_task.c`)     |
+-------------------------------------------------------+
                           |
                           v  (FFmpeg Native Libraries)
+-------------------------------------------------------+
|      Statically Linked Media Engine Protocols (.a)    |
+-------------------------------------------------------+
```

---

## 📝 License

This library is licensed under the MIT License. See the `LICENSE` file for more details.

## 🤝 Contributing

Contributions, bug reports, and optimizations are welcome! Feel free to open issues or submit pull requests.
