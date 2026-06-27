#include <jni.h>
#include <string.h>
#include <android/log.h>
#include "libavformat/avformat.h"

#define LOG_TAG "VideoCombinerNative"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

// Helper to log FFmpeg errors
void log_ffmpeg_error(int err, const char* context) {
    char err_buf[256];
    av_strerror(err, err_buf, sizeof(err_buf));
    LOGE("%s: %s (%d)", context, err_buf, err);
}

// IMPORTANT: This JNI function name is mapped explicitly to your package name.
// Change "com_yourdomain_videocombiner_VideoCombiner" if you change your Kotlin package path!
JNIEXPORT jint JNICALL
Java_com_al_1khushi_videocombiner_VideoCombiner_combvideo(JNIEnv *env, jobject thiz,
                                                          jstring video_path,
                                                          jstring audio_path,
                                                          jstring output_path) {

    const char *in_v = (*env)->GetStringUTFChars(env, video_path, NULL);
    const char *in_a = (*env)->GetStringUTFChars(env, audio_path, NULL);
    const char *out_f = (*env)->GetStringUTFChars(env, output_path, NULL);

    LOGI("Starting merge: Video=%s, Audio=%s, Output=%s", in_v, in_a, out_f);

    AVFormatContext *ifmt_ctx_v = NULL, *ifmt_ctx_a = NULL, *ofmt_ctx = NULL;
    AVPacket pkt;
    int ret = 0;
    int v_stream_idx = -1, a_stream_idx = -1;
    int out_v_idx = -1, out_a_idx = -1;

    // 1. Open both input streams
    if ((ret = avformat_open_input(&ifmt_ctx_v, in_v, 0, 0)) < 0) {
        log_ffmpeg_error(ret, "Cannot open video input");
        goto end;
    }
    if ((ret = avformat_find_stream_info(ifmt_ctx_v, 0)) < 0) {
        log_ffmpeg_error(ret, "Cannot find video stream info");
        goto end;
    }

    if ((ret = avformat_open_input(&ifmt_ctx_a, in_a, 0, 0)) < 0) {
        log_ffmpeg_error(ret, "Cannot open audio input");
        goto end;
    }
    if ((ret = avformat_find_stream_info(ifmt_ctx_a, 0)) < 0) {
        log_ffmpeg_error(ret, "Cannot find audio stream info");
        goto end;
    }

    // 2. Allocate the output container format
    avformat_alloc_output_context2(&ofmt_ctx, NULL, NULL, out_f);
    if (!ofmt_ctx) {
        LOGE("Could not create output context");
        ret = -1;
        goto end;
    }

    // 3. Map the Video Track
    for (int i = 0; i < ifmt_ctx_v->nb_streams; i++) {
        if (ifmt_ctx_v->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            v_stream_idx = i;
            AVStream *out_stream = avformat_new_stream(ofmt_ctx, NULL);
            if (!out_stream) {
                LOGE("Failed to create new video stream");
                ret = -1; goto end;
            }
            avcodec_parameters_copy(out_stream->codecpar, ifmt_ctx_v->streams[i]->codecpar);
            out_v_idx = out_stream->index;
            LOGI("Found Video Stream at index %d", v_stream_idx);
            break;
        }
    }

    // 4. Map the Audio Track
    for (int i = 0; i < ifmt_ctx_a->nb_streams; i++) {
        if (ifmt_ctx_a->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
            a_stream_idx = i;
            AVStream *out_stream = avformat_new_stream(ofmt_ctx, NULL);
            if (!out_stream) {
                LOGE("Failed to create new audio stream");
                ret = -1; goto end;
            }
            avcodec_parameters_copy(out_stream->codecpar, ifmt_ctx_a->streams[i]->codecpar);
            out_a_idx = out_stream->index;
            LOGI("Found Audio Stream at index %d", a_stream_idx);
            break;
        }
    }

    if (v_stream_idx == -1 || a_stream_idx == -1) {
        LOGE("Missing tracks: Video=%d, Audio=%d", v_stream_idx, a_stream_idx);
        ret = -1; goto end;
    }

    // 5. Open output file if required
    if (!(ofmt_ctx->oformat->flags & AVFMT_NOFILE)) {
        if ((ret = avio_open(&ofmt_ctx->pb, out_f, AVIO_FLAG_WRITE)) < 0) {
            log_ffmpeg_error(ret, "Could not open output file");
            goto end;
        }
    }

    // Write file header index
    if ((ret = avformat_write_header(ofmt_ctx, NULL)) < 0) {
        log_ffmpeg_error(ret, "Error occurred when opening output file");
        goto end;
    }

    LOGI("Muxing started...");

    // 6. Fast stream copy Video packets
    while (av_read_frame(ifmt_ctx_v, &pkt) >= 0) {
        if (pkt.stream_index == v_stream_idx) {
            AVStream *in_stream = ifmt_ctx_v->streams[v_stream_idx];
            AVStream *out_stream = ofmt_ctx->streams[out_v_idx];
            pkt.pts = av_rescale_q_rnd(pkt.pts, in_stream->time_base, out_stream->time_base, AV_ROUND_NEAR_INF|AV_ROUND_PASS_MINMAX);
            pkt.dts = av_rescale_q_rnd(pkt.dts, in_stream->time_base, out_stream->time_base, AV_ROUND_NEAR_INF|AV_ROUND_PASS_MINMAX);
            pkt.duration = av_rescale_q(pkt.duration, in_stream->time_base, out_stream->time_base);
            pkt.pos = -1;
            pkt.stream_index = out_v_idx;
            av_interleaved_write_frame(ofmt_ctx, &pkt);
        }
        av_packet_unref(&pkt);
    }

    // 7. Fast stream copy Audio packets
    while (av_read_frame(ifmt_ctx_a, &pkt) >= 0) {
        if (pkt.stream_index == a_stream_idx) {
            AVStream *in_stream = ifmt_ctx_a->streams[a_stream_idx];
            AVStream *out_stream = ofmt_ctx->streams[out_a_idx];
            pkt.pts = av_rescale_q_rnd(pkt.pts, in_stream->time_base, out_stream->time_base, AV_ROUND_NEAR_INF|AV_ROUND_PASS_MINMAX);
            pkt.dts = av_rescale_q_rnd(pkt.dts, in_stream->time_base, out_stream->time_base, AV_ROUND_NEAR_INF|AV_ROUND_PASS_MINMAX);
            pkt.duration = av_rescale_q(pkt.duration, in_stream->time_base, out_stream->time_base);
            pkt.pos = -1;
            pkt.stream_index = out_a_idx;
            av_interleaved_write_frame(ofmt_ctx, &pkt);
        }
        av_packet_unref(&pkt);
    }

    // Write file footer index
    av_write_trailer(ofmt_ctx);
    LOGI("Muxing finished successfully!");

    end:
    // Memory cleanup loop
    if (ifmt_ctx_v) avformat_close_input(&ifmt_ctx_v);
    if (ifmt_ctx_a) avformat_close_input(&ifmt_ctx_a);
    if (ofmt_ctx && !(ofmt_ctx->oformat->flags & AVFMT_NOFILE)) avio_closep(&ofmt_ctx->pb);
    if (ofmt_ctx) avformat_free_context(ofmt_ctx);

    (*env)->ReleaseStringUTFChars(env, video_path, in_v);
    (*env)->ReleaseStringUTFChars(env, audio_path, in_a);
    (*env)->ReleaseStringUTFChars(env, output_path, out_f);

    return ret;
}