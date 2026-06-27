package com.al_khushi.videocombiner

import android.util.Log

object VideoCombiner {
    init {
        try {
            System.loadLibrary("avutil")
            System.loadLibrary("swresample")
            System.loadLibrary("avcodec")
            System.loadLibrary("avformat")
            System.loadLibrary("swscale")
            System.loadLibrary("avfilter")
            System.loadLibrary("avdevice")
            System.loadLibrary("video_v1")
            Log.d("VideoCombiner", "Native engines loaded successfully!")
        } catch (e: UnsatisfiedLinkError) {
            Log.e("VideoCombiner", "Failed to load native libraries: ${e.message}")
            // Re-throw to make it obvious in the crash report if loading fails
            throw e
        }
    }

    // This calls the C function underneath
    private external fun combvideo(videoPath: String, audioPath: String, outputPath: String): Int

    fun mergeTracks(videoPath: String, audioPath: String, outputPath: String): Boolean {
        return combvideo(videoPath, audioPath, outputPath) == 0
    }
}