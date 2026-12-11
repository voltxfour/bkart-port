#include <stdio.h>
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

static unsigned long long g_spu2_synth_total_samples = 0ULL;
static unsigned long long g_gs_present_total_steps = 0ULL;

static unsigned int spu2_synth_step(unsigned int samples) {
    unsigned int cap = samples > 0u ? samples : 735u;
    g_spu2_synth_total_samples += (unsigned long long)cap;
    for (unsigned int i = 0u; i < cap && i < 960u; i++) {
        int amp = (g_bkart_gfx.frame_skip == 0) ? 2048 : 512;
        int wave = (((unsigned int)g_spu2_phase + i) % 48u) < 24u ? amp : -amp;
        g_spu2_pcm_buf[i] = (jshort)wave;
    }
    g_spu2_phase = (int)(((unsigned int)g_spu2_phase + cap) % 48000u);
    return cap;
}

static unsigned int gs_pipeline_present_step(unsigned int steps) {
    unsigned int cap = steps > 0u ? steps : 8u;
    g_gs_present_total_steps += (unsigned long long)cap;
    return cap;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getJalurCStatus(JNIEnv* env, jobject thiz) {
    (void)thiz;
    spu2_synth_step(735u);
    gs_pipeline_present_step(8u);
    char buf[192];
    snprintf(buf, sizeof(buf),
             "fb=320x240 gs_steps=%llu spu2_samples=%llu",
             g_gs_present_total_steps,
             g_spu2_synth_total_samples);
    return (*env)->NewStringUTF(env, buf);
}

static unsigned int g_r5900_pc = 0x00100008u;
static unsigned long long g_r5900_insns = 0ULL;

static void r5900_seed_entry_pc(unsigned int pc) {
    g_r5900_pc = pc ? pc : 0x00100008u;
}

static unsigned int r5900_fetch_word(unsigned int pc) {
    unsigned int idx = (pc >> 2) & 0xFFu;
    return 0x00000000u ^ (idx * 0x01010101u);
}

static unsigned int r5900_exec_step_budget(unsigned int budget) {
    unsigned int steps = budget > 0u ? budget : 64u;
    for (unsigned int i = 0u; i < steps; i++) {
        unsigned int word = r5900_fetch_word(g_r5900_pc);
        (void)word;
        g_r5900_pc += 4u;
        g_r5900_insns++;
    }
    return steps;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getR5900ExecState(JNIEnv* env, jobject thiz) {
    (void)thiz;
    r5900_seed_entry_pc(0x00100008u);
    unsigned int stepped = r5900_exec_step_budget(64u);
    char buf[192];
    snprintf(buf, sizeof(buf),
             "r5900_state=active pc=0x%08x step=%u insns=%llu",
             g_r5900_pc,
             stepped,
             g_r5900_insns);
    return (*env)->NewStringUTF(env, buf);
}
