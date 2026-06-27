cmake_minimum_required(VERSION 3.18.1)
project("videocombiner")

# Safely point to the base ffmpeg folder inside your cpp directory
set(FFMPEG_BASE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/ffmpeg)

# Register prebuilt FFmpeg shared binaries matching your exact directory layout
add_library(avformat SHARED IMPORTED)
set_target_properties(avformat PROPERTIES IMPORTED_LOCATION
        ${FFMPEG_BASE_DIR}/${ANDROID_ABI}/libavformat.so)

add_library(avcodec SHARED IMPORTED)
set_target_properties(avcodec PROPERTIES IMPORTED_LOCATION
        ${FFMPEG_BASE_DIR}/${ANDROID_ABI}/libavcodec.so)

add_library(avutil SHARED IMPORTED)
set_target_properties(avutil PROPERTIES IMPORTED_LOCATION
        ${FFMPEG_BASE_DIR}/${ANDROID_ABI}/libavutil.so)

# Create your custom wrapper binary matching what Snaptube does
add_library(video_v1 SHARED combin_task.c)

# Tell CMake where the header blueprints are located
include_directories(${FFMPEG_BASE_DIR}/include/${ANDROID_ABI})

# Link your wrapper layer dynamically against the FFmpeg cores and the Android Log library
target_link_libraries(video_v1 avformat avcodec avutil log)