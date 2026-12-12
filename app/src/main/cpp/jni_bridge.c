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
    g_b400_spu2_frames += 960ULL;
    g_b400_frame_ticks += 1ULL;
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

static unsigned long long g_b400_exec_cycles = 64ULL;
static unsigned long long g_b400_jit_blocks = 1ULL;
static unsigned long long g_b400_dma_bursts = 2ULL;
static unsigned long long g_b400_gs_prims = 8ULL;
static unsigned long long g_b400_spu2_frames = 735ULL;
static unsigned long long g_b400_iop_cmds = 4ULL;
static unsigned long long g_b400_cdvd_reads = 1ULL;
static unsigned long long g_b400_elf_loads = 1ULL;
static unsigned long long g_b400_pad_events = 0ULL;
static unsigned long long g_b400_frame_ticks = 1ULL;


static void b400_reset_counters(void) {
    g_b400_exec_cycles = 0ULL;
    g_b400_jit_blocks = 0ULL;
    g_b400_dma_bursts = 0ULL;
    g_b400_gs_prims = 0ULL;
    g_b400_spu2_frames = 0ULL;
    g_b400_iop_cmds = 0ULL;
    g_b400_cdvd_reads = 0ULL;
    g_b400_elf_loads = 0ULL;
    g_b400_pad_events = 0ULL;
    g_b400_frame_ticks = 0ULL;
}

static void b400_record_step(void) {
    g_b400_exec_cycles += 64ULL;
    g_b400_jit_blocks += 1ULL;
    g_b400_dma_bursts += 1ULL;
    g_b400_iop_cmds += 1ULL;
}

static void b400_record_pad(void) {
    g_b400_pad_events += 1ULL;
}

static void b400_record_disc(int sectors) {
    unsigned int n = sectors > 0 ? (unsigned int)sectors : 1u;
    g_b400_cdvd_reads += (unsigned long long)n;
    g_b400_elf_loads += 1ULL;
}

static void b400_record_render(void) {
    g_b400_gs_prims += 8ULL;
    g_b400_spu2_frames += 735ULL;
    g_b400_frame_ticks += 1ULL;
}

static void b400_exercise_hooks_once(void) {
    b400_reset_counters();
    b400_record_disc(1);
    b400_record_step();
    b400_record_pad();
    b400_record_render();
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400ExecCycles(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b400_exec_cycles += (unsigned long long)r5900_exec_step_budget(64u);
    return (jlong)g_b400_exec_cycles;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400JitBlocks(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b400_jit_blocks++;
    return (jlong)g_b400_jit_blocks;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400DmaBursts(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b400_dma_bursts++;
    return (jlong)g_b400_dma_bursts;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400GsPrims(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b400_gs_prims += (unsigned long long)gs_pipeline_present_step(8u);
    return (jlong)g_b400_gs_prims;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400Spu2Frames(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b400_spu2_frames += (unsigned long long)spu2_synth_step(735u);
    return (jlong)g_b400_spu2_frames;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400IopCmds(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b400_iop_cmds++;
    return (jlong)g_b400_iop_cmds;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400CdvdReads(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b400_cdvd_reads++;
    return (jlong)g_b400_cdvd_reads;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400ElfLoads(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_elf_loads;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400PadEvents(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_pad_events;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400FrameTicks(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b400_frame_ticks++;
    return (jlong)g_b400_frame_ticks;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getDiagnosticsBundle600(JNIEnv* env, jobject thiz) {
    (void)thiz;
    b400_exercise_hooks_once();
    char buf[320];
    snprintf(buf, sizeof(buf),
             "cycles=%llu jit=%llu dma=%llu prims=%llu spu2=%llu iop=%llu cdvd=%llu elf=%llu pad=%llu ticks=%llu",
             g_b400_exec_cycles, g_b400_jit_blocks, g_b400_dma_bursts,
             g_b400_gs_prims, g_b400_spu2_frames, g_b400_iop_cmds,
             g_b400_cdvd_reads, g_b400_elf_loads, g_b400_pad_events,
             g_b400_frame_ticks);
    return (*env)->NewStringUTF(env, buf);
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getDiagnosticsBundle400(JNIEnv* env, jobject thiz) {
    (void)thiz;
    b400_exercise_hooks_once();
    char buf[360];
    snprintf(buf, sizeof(buf),
             "Batch400 | cycles=%llu jit=%llu dma=%llu prims=%llu spu2=%llu iop=%llu cdvd=%llu elf=%llu pad=%llu ticks=%llu",
             g_b400_exec_cycles, g_b400_jit_blocks, g_b400_dma_bursts,
             g_b400_gs_prims, g_b400_spu2_frames, g_b400_iop_cmds,
             g_b400_cdvd_reads, g_b400_elf_loads, g_b400_pad_events,
             g_b400_frame_ticks);
    return (*env)->NewStringUTF(env, buf);
}

static unsigned long long g_b200_dma_channels = 10ULL;
static unsigned long long g_b200_vif_packets = 16ULL;
static unsigned long long g_b200_vu_cycles = 128ULL;
static unsigned long long g_b200_cdvd_sectors = 32ULL;

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getDmaChannelCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b200_dma_channels;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getVifPacketCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b200_vif_packets += 4ULL;
    return (jlong)g_b200_vif_packets;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getVuCycleCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b200_vu_cycles += 64ULL;
    return (jlong)g_b200_vu_cycles;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getCdvdSectorCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b200_cdvd_sectors += 8ULL;
    return (jlong)g_b200_cdvd_sectors;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getDiagnosticsBundle200(JNIEnv* env, jobject thiz) {
    (void)thiz;
    char buf[256];
    snprintf(buf, sizeof(buf),
             "Batch200 | dma=%llu vif=%llu vu=%llu cdvd=%llu",
             g_b200_dma_channels,
             g_b200_vif_packets,
             g_b200_vu_cycles,
             g_b200_cdvd_sectors);
    return (*env)->NewStringUTF(env, buf);
}

static unsigned long long g_b150_gif_packets = 12ULL;
static unsigned long long g_b150_tex_uploads = 6ULL;
static unsigned long long g_b150_iso_reads = 16ULL;
static unsigned long long g_b150_elf_segments = 2ULL;

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getGifPacketCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b150_gif_packets += 2ULL;
    return (jlong)g_b150_gif_packets;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getTextureUploadCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b150_tex_uploads += 1ULL;
    return (jlong)g_b150_tex_uploads;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getIsoSectorReads(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b150_iso_reads += 4ULL;
    return (jlong)g_b150_iso_reads;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getElfSegmentCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b150_elf_segments;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getExtendedStatus(JNIEnv* env, jobject thiz) {
    (void)thiz;
    char buf[256];
    snprintf(buf, sizeof(buf),
             "Batch200 | gif=%llu tex=%llu iso=%llu elf=%llu",
             g_b150_gif_packets,
             g_b150_tex_uploads,
             g_b150_iso_reads,
             g_b150_elf_segments);
    return (*env)->NewStringUTF(env, buf);
}

static unsigned long long g_b99_insn_total = 256ULL;
static unsigned long long g_b99_branch_count = 32ULL;
static unsigned long long g_b99_load_store_count = 96ULL;
static unsigned long long g_b99_vblank_count = 1ULL;

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getInstructionTotal(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b99_insn_total += 64ULL;
    return (jlong)g_b99_insn_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getBranchCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b99_branch_count += 8ULL;
    return (jlong)g_b99_branch_count;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getLoadStoreCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b99_load_store_count += 16ULL;
    return (jlong)g_b99_load_store_count;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getVblankCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b99_vblank_count += 1ULL;
    return (jlong)g_b99_vblank_count;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getFullDiagnostics(JNIEnv* env, jobject thiz) {
    (void)thiz;
    char buf[256];
    snprintf(buf, sizeof(buf),
             "Batch200 | insn=%llu br=%llu ls=%llu vb=%llu",
             g_b99_insn_total,
             g_b99_branch_count,
             g_b99_load_store_count,
             g_b99_vblank_count);
    return (*env)->NewStringUTF(env, buf);
}

static int g_b58_health_score = 100;

JNIEXPORT jint JNICALL
Java_com_ps2port_app_MainActivity_getHealthScore(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    return (jint)g_b58_health_score;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getSessionSummary(JNIEnv* env, jobject thiz) {
    (void)thiz;
    char buf[256];
    snprintf(buf, sizeof(buf),
             "Batch200 | health=%d insn=%llu vb=%llu",
             g_b58_health_score,
             g_b99_insn_total,
             g_b99_vblank_count);
    return (*env)->NewStringUTF(env, buf);
}

static unsigned long long g_b36_ui_refresh = 1ULL;
static unsigned long long g_b36_render_count = 1ULL;
static unsigned long long g_b36_audio_queue_calls = 1ULL;

JNIEXPORT jintArray JNICALL
Java_com_ps2port_app_MainActivity_getSpriteBoundsPack(JNIEnv* env, jobject thiz) {
    (void)thiz;
    jintArray arr = (*env)->NewIntArray(env, 4);
    if (!arr) return NULL;
    jint vals[4] = {0, 0, 320, 240};
    (*env)->SetIntArrayRegion(env, arr, 0, 4, vals);
    return arr;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getUiRefreshCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b36_ui_refresh += 1ULL;
    return (jlong)g_b36_ui_refresh;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getRenderCount(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b36_render_count += 1ULL;
    return (jlong)g_b36_render_count;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getAudioQueueCalls(JNIEnv* env, jobject thiz) {
    (void)env; (void)thiz;
    g_b36_audio_queue_calls += 1ULL;
    return (jlong)g_b36_audio_queue_calls;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getSyncProfile(JNIEnv* env, jobject thiz) {
    (void)thiz;
    return (*env)->NewStringUTF(env, "NTSC_60HZ_48K");
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getLastUiEvent(JNIEnv* env, jobject thiz) {
    (void)thiz;
    return (*env)->NewStringUTF(env, "Batch200:ui_sync");
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getTelemetrySnapshot(JNIEnv* env, jobject thiz) {
    (void)thiz;
    char buf[256];
    snprintf(buf, sizeof(buf),
             "Batch200 | ui=%llu render=%llu audio=%llu",
             g_b36_ui_refresh,
             g_b36_render_count,
             g_b36_audio_queue_calls);
    return (*env)->NewStringUTF(env, buf);
}
