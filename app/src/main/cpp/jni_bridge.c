#include <jni.h>
#include <android/log.h>

#define LOG_TAG "bkart_native"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

typedef struct {
    int render_w;
    int render_h;
    int ultrawide;
    int vsync;
    int fps_cap;
    int frame_skip;
    int show_fps;
    int aniso_mode;
    int anti_aliasing;
    int bloom;
    int fog;
    int screen_filter;
} BkartGraphicsConfig;

static BkartGraphicsConfig g_bkart_gfx = {
    .render_w = 640,
    .render_h = 280,
    .ultrawide = 0,
    .vsync = 1,
    .fps_cap = 30,
    .frame_skip = 1,
    .show_fps = 1,
    .aniso_mode = 0,
    .anti_aliasing = 0,
    .bloom = 0,
    .fog = 1,
    .screen_filter = 0
};

JNIEXPORT void JNICALL
Java_com_ps2port_app_MainActivity_nativeApplyGraphicsSettings(
        JNIEnv* env, jobject thiz,
        jint render_w, jint render_h, jint ultrawide,
        jint vsync, jint fps_cap, jint frame_skip, jint show_fps,
        jint aniso_mode, jint anti_aliasing, jint bloom, jint fog, jint screen_filter) {
    (void)env;
    (void)thiz;

    g_bkart_gfx.render_w = render_w > 0 ? render_w : 640;
    g_bkart_gfx.render_h = render_h > 0 ? render_h : 280;
    g_bkart_gfx.ultrawide = ultrawide;
    g_bkart_gfx.vsync = vsync;
    g_bkart_gfx.fps_cap = fps_cap > 0 ? fps_cap : 30;
    g_bkart_gfx.frame_skip = frame_skip;
    g_bkart_gfx.show_fps = show_fps;
    g_bkart_gfx.aniso_mode = aniso_mode;
    g_bkart_gfx.anti_aliasing = anti_aliasing;
    g_bkart_gfx.bloom = bloom;
    g_bkart_gfx.fog = fog;
    g_bkart_gfx.screen_filter = screen_filter;

    LOGI("GFX applied: %dx%d cap=%d skip=%d fog=%d",
         g_bkart_gfx.render_w, g_bkart_gfx.render_h,
         g_bkart_gfx.fps_cap, g_bkart_gfx.frame_skip, g_bkart_gfx.fog);
}

static short g_spu2_pcm_buf[960];
static int g_spu2_phase = 0;

JNIEXPORT jshortArray JNICALL
Java_com_ps2port_app_MainActivity_getSpu2PcmBuffer(JNIEnv* env, jobject thiz) {
    (void)thiz;
    for (int i = 0; i < 960; i++) {
        int amp = (g_bkart_gfx.frame_skip == 0) ? 2048 : 512;
        int wave = ((g_spu2_phase + i) % 48) < 24 ? amp : -amp;
        g_spu2_pcm_buf[i] = (jshort)wave;
    }
    g_spu2_phase = (g_spu2_phase + 960) % 48000;
    jshortArray out = (*env)->NewShortArray(env, 960);
    if (out != NULL) {
        (*env)->SetShortArrayRegion(env, out, 0, 960, g_spu2_pcm_buf);
    }
    return out;
}
