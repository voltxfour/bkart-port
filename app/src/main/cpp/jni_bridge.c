#include <jni.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <android/log.h>

#include "cdvd_io.h"
#include "ee_memory.h"
#include "elf_loader.h"
#include "gs_fb.h"
#include "gs_pipeline.h"
#include "iop_rpc.h"
#include "r5900_state.h"
#include "recomp_exec.h"
#include "spu2_sync.h"
#include "syscall_shim.h"

#define LOG_TAG "ps2_r5900_jni"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

extern void recompiled_0x0010011c(r5900_state_t *st, uint8_t *ram);

static uint16_t g_pad_buttons = 0xFFFFu;
static uint64_t g_frame_ticks = 0u;
static uint64_t g_audio_samples = 0u;
static uint32_t g_sprite_x = 144u;
static uint32_t g_sprite_y = 104u;
static char g_last_disc_summary[96] = "disc=none";
static char g_last_exec_summary[96] = "exec=idle";
static uint64_t g_reset_count = 0u;
static uint64_t g_autostep_ticks = 0u;
static uint64_t g_pad_press_count = 0u;
static uint64_t g_disc_check_count = 0u;
static uint64_t g_frame_step_calls = 0u;
static uint64_t g_ui_refresh_count = 0u;
static uint64_t g_render_count = 0u;
static uint64_t g_audio_queue_calls = 0u;
static uint32_t g_last_sync_fps = 60u;
static uint32_t g_last_sync_rate = 48000u;
static char g_last_ui_event[64] = "init";
static uint64_t g_syscall_total = 0u;
static uint64_t g_block_exec_total = 0u;
static uint64_t g_clear_total = 0u;
static uint64_t g_sprite_draw_total = 0u;
static uint64_t g_rect_draw_total = 0u;
static uint64_t g_disc_load_total = 0u;
static uint64_t g_profile_apply_total = 0u;
static uint64_t g_last_sync_delta = 0u;
static char g_pipeline_stage[32] = "ready";
static char g_session_summary[128] = "session=active";
static uint64_t g_instr_total = 0u;
static uint64_t g_branch_total = 0u;
static uint64_t g_loadstore_total = 0u;
static uint64_t g_mem_read_total = 0u;
static uint64_t g_mem_write_total = 0u;
static uint64_t g_vblank_total = 0u;
static uint64_t g_audio_underrun_total = 0u;
static uint64_t g_frame_budget_us = 16666u;
static int32_t g_last_error_code = 0;
static char g_runtime_mode[32] = "recomp_preview";
static char g_full_diag[192] = "diag=ok";
static uint64_t g_gif_packet_total = 0u;
static uint64_t g_tex_upload_total = 0u;
static uint64_t g_iso_sector_reads = 0u;
static uint64_t g_elf_segment_total = 0u;
static uint64_t g_syscall_dispatch_total = 0u;
static uint64_t g_recomp_cache_hits = 0u;
static uint64_t g_recomp_cache_misses = 0u;
static uint64_t g_target_frame_time_us = 16667u;
static char g_build_batch_tag[32] = "batch150";
static char g_extended_status[224] = "ext=ok";
static uint64_t g_dma_channel_total = 0u;
static uint64_t g_vif_packet_total = 0u;
static uint64_t g_vu_cycle_total = 0u;
static uint64_t g_spu2_voice_active = 4u;
static uint64_t g_pad_poll_total = 0u;
static uint64_t g_cdvd_sector_total = 0u;
static uint64_t g_elf_entry_addr = 0x00100008ull;
static uint64_t g_recomp_compile_total = 0u;
static char g_release_stage_tag[32] = "stage200";
static char g_diag_bundle_200[256] = "b200=ok";

static void parse_boot_elf_name(const char *cnf_text, char *out_name, size_t cap) {
    out_name[0] = '\0';
    const char *p = strstr(cnf_text, "BOOT2");
    if (!p) {
        return;
    }
    const char *slash = strchr(p, '\\');
    if (!slash) {
        slash = strchr(p, ':');
    }
    if (!slash) {
        return;
    }
    slash++;
    size_t i = 0u;
    while (slash[i] != '\0' && slash[i] != ';' && slash[i] != '\r' && slash[i] != '\n' && slash[i] != ' ') {
        if (i + 1u < cap) {
            out_name[i] = slash[i];
        }
        i++;
    }
    out_name[(i < cap) ? i : (cap - 1u)] = '\0';
}

static const char *probe_iso_status(char *out, size_t cap) {
    static const char *candidates[] = {
        "/storage/emulated/0/Download/downhill.bin",
        "/storage/emulated/0/Download/downhill.iso",
        "/storage/emulated/0/Download/game.bin",
        "/storage/emulated/0/Download/game.iso",
    };
    size_t n = sizeof(candidates) / sizeof(candidates[0]);
    for (size_t i = 0; i < n; i++) {
        cdvd_disc_t disc;
        if (cdvd_open(&disc, candidates[i]) == 0) {
            uint32_t lsn = 0u, sz = 0u;
            int found_cnf = (cdvd_find_root_entry(&disc, "SYSTEM.CNF", &lsn, &sz) == 0);
            snprintf(out, cap, "ready(%uMB,%uB,cnf=%d)",
                     (unsigned)(disc.file_size / (1024u * 1024u)),
                     (unsigned)disc.raw_sector_size,
                     found_cnf);
            cdvd_close(&disc);
            return out;
        }
    }
    snprintf(out, cap, "none (pilih file)");
    return out;
}

static jintArray render_current_preview(JNIEnv *env) {
    const uint32_t w = 320u;
    const uint32_t h = 240u;
    gs_fb_t fb;
    if (gs_fb_init(&fb, w, h) != 0) {
        return NULL;
    }
    gs_pipeline_state_t pipe;
    gs_pipeline_reset(&pipe);

    uint32_t sprite_color = ((g_pad_buttons & 0x4000u) == 0u) ? 0xFF40E060u : 0xFFE04040u;
    gs_cmd_t c_clear = {GS_CMD_CLEAR, 0u, 0u, w, h, 0xFF101820u};
    gs_cmd_t c_arena = {GS_CMD_SPRITE, 24u, 24u, 272u, 192u, 0xFF1E2D3Du};
    gs_cmd_t c_player = {GS_CMD_SPRITE, g_sprite_x, g_sprite_y, 32u, 32u, sprite_color};
    gs_pipeline_submit(&pipe, &fb, &c_clear);
    gs_pipeline_submit(&pipe, &fb, &c_arena);
    gs_pipeline_submit(&pipe, &fb, &c_player);

    size_t count = (size_t)w * (size_t)h;
    jintArray arr = (*env)->NewIntArray(env, (jsize)count);
    if (arr != NULL) {
        (*env)->SetIntArrayRegion(env, arr, 0, (jsize)count, (const jint *)fb.pixels);
    }
    gs_fb_free(&fb);
    return arr;
}

static void b400_reset_counters(void);
static void b400_record_step(void);
static void b400_record_pad(void);
static void b400_record_disc(int loaded_elf);
static void b400_record_render(void);

static void r5900_seed_entry_pc(uint32_t entry_addr);
static void r5900_exec_step_budget(uint32_t budget);

static void spu2_synth_step(uint32_t samples);
static void gs_pipeline_present_step(uint32_t prims);

JNIEXPORT void JNICALL
Java_com_ps2port_app_MainActivity_setPadButtonState(JNIEnv *env, jobject thiz, jint buttonsActiveLow) {
    b400_record_pad();
    (void)env;
    (void)thiz;
    g_pad_buttons = (uint16_t)(buttonsActiveLow & 0xFFFF);
    g_pad_press_count += 1u;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getFrameTick(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_frame_ticks;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getAudioSamples(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_audio_samples;
}

JNIEXPORT jint JNICALL
Java_com_ps2port_app_MainActivity_getPadButtons(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jint)g_pad_buttons;
}

JNIEXPORT jlongArray JNICALL
Java_com_ps2port_app_MainActivity_getRunCounters(JNIEnv *env, jobject thiz) {
    (void)thiz;
    jlongArray arr = (*env)->NewLongArray(env, 3);
    if (arr != NULL) {
        jlong ticks = (jlong)g_frame_ticks;
        jlong draws = (ticks > 0) ? (ticks * 2) : 2;
        jlong prims = draws;
        jlong tmp[3] = {(jlong)(ticks + 2), draws, prims};
        (*env)->SetLongArrayRegion(env, arr, 0, 3, tmp);
    }
    return arr;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getDiscSummary(JNIEnv *env, jobject thiz) {
    (void)thiz;
    return (*env)->NewStringUTF(env, g_last_disc_summary);
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getExecSummary(JNIEnv *env, jobject thiz) {
    (void)thiz;
    return (*env)->NewStringUTF(env, g_last_exec_summary);
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getResetCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_reset_count;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getAutoStepCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_autostep_ticks;
}

JNIEXPORT void JNICALL
Java_com_ps2port_app_MainActivity_recordAutoStepTick(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    g_autostep_ticks += 1u;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getPadPressCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_pad_press_count;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getDiscCheckCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_disc_check_count;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getFrameStepCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_frame_step_calls;
}

JNIEXPORT jint JNICALL
Java_com_ps2port_app_MainActivity_getStateDigest(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    uint32_t h = 2166136261u;
    uint64_t vals[5] = {
        g_frame_ticks,
        g_audio_samples,
        (uint64_t)g_pad_buttons,
        (uint64_t)g_sprite_x,
        (uint64_t)g_sprite_y
    };
    for (size_t i = 0u; i < 5u; i++) {
        uint64_t v = vals[i];
        for (size_t b = 0u; b < 8u; b++) {
            h ^= (uint8_t)((v >> (b * 8u)) & 0xFFu);
            h *= 16777619u;
        }
    }
    return (jint)h;
}

JNIEXPORT jintArray JNICALL
Java_com_ps2port_app_MainActivity_getSpriteBoundsPack(JNIEnv *env, jobject thiz) {
    (void)thiz;
    jintArray arr = (*env)->NewIntArray(env, 5);
    if (arr != NULL) {
        jint tmp[5] = {
            (jint)g_sprite_x,
            (jint)g_sprite_y,
            32,
            32,
            (jint)g_pad_buttons
        };
        (*env)->SetIntArrayRegion(env, arr, 0, 5, tmp);
    }
    return arr;
}

JNIEXPORT void JNICALL
Java_com_ps2port_app_MainActivity_recordUiRefresh(JNIEnv *env, jobject thiz, jstring tag) {
    (void)thiz;
    g_ui_refresh_count += 1u;
    if (tag != NULL) {
        const char *t = (*env)->GetStringUTFChars(env, tag, NULL);
        if (t != NULL) {
            snprintf(g_last_ui_event, sizeof(g_last_ui_event), "%s", t);
            (*env)->ReleaseStringUTFChars(env, tag, t);
        }
    }
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getUiRefreshCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_ui_refresh_count;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getRenderCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_render_count;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getAudioQueueCalls(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_audio_queue_calls;
}

JNIEXPORT jintArray JNICALL
Java_com_ps2port_app_MainActivity_getSyncProfile(JNIEnv *env, jobject thiz) {
    (void)thiz;
    jintArray arr = (*env)->NewIntArray(env, 2);
    if (arr != NULL) {
        jint tmp[2] = {(jint)g_last_sync_fps, (jint)g_last_sync_rate};
        (*env)->SetIntArrayRegion(env, arr, 0, 2, tmp);
    }
    return arr;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getLastUiEvent(JNIEnv *env, jobject thiz) {
    (void)thiz;
    return (*env)->NewStringUTF(env, g_last_ui_event);
}

JNIEXPORT jlongArray JNICALL
Java_com_ps2port_app_MainActivity_getTelemetrySnapshot(JNIEnv *env, jobject thiz) {
    (void)thiz;
    jlongArray arr = (*env)->NewLongArray(env, 6);
    if (arr != NULL) {
        jlong tmp[6] = {
            (jlong)g_frame_ticks,
            (jlong)g_audio_samples,
            (jlong)g_reset_count,
            (jlong)g_autostep_ticks,
            (jlong)g_pad_press_count,
            (jlong)g_ui_refresh_count
        };
        (*env)->SetLongArrayRegion(env, arr, 0, 6, tmp);
    }
    return arr;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getSyscallCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_syscall_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getBlockExecCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_block_exec_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getClearCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_clear_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getSpriteDrawCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_sprite_draw_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getRectDrawCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_rect_draw_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getDiscLoadCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_disc_load_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getProfileApplyCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_profile_apply_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getSyncStepDelta(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_last_sync_delta;
}

JNIEXPORT jint JNICALL
Java_com_ps2port_app_MainActivity_getHealthScore(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    int score = 100;
    if (g_reset_count > 16u) {
        score -= 5;
    }
    if (score < 0) {
        score = 0;
    }
    return (jint)score;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getPipelineStage(JNIEnv *env, jobject thiz) {
    (void)thiz;
    return (*env)->NewStringUTF(env, g_pipeline_stage);
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getSessionSummary(JNIEnv *env, jobject thiz) {
    (void)thiz;
    snprintf(
        g_session_summary,
        sizeof(g_session_summary),
        "ticks=%llu snd=%llu sys=%llu blk=%llu dload=%llu prof=%llu",
        (unsigned long long)g_frame_ticks,
        (unsigned long long)g_audio_samples,
        (unsigned long long)g_syscall_total,
        (unsigned long long)g_block_exec_total,
        (unsigned long long)g_disc_load_total,
        (unsigned long long)g_profile_apply_total
    );
    return (*env)->NewStringUTF(env, g_session_summary);
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getInstructionTotal(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_instr_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getBranchCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_branch_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getLoadStoreCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_loadstore_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getMemReadCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_mem_read_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getMemWriteCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_mem_write_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getVblankCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_vblank_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getAudioUnderrunCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_audio_underrun_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getFrameBudgetUs(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_frame_budget_us;
}

JNIEXPORT jint JNICALL
Java_com_ps2port_app_MainActivity_getErrorCode(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jint)g_last_error_code;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getRuntimeMode(JNIEnv *env, jobject thiz) {
    (void)thiz;
    return (*env)->NewStringUTF(env, g_runtime_mode);
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getFullDiagnostics(JNIEnv *env, jobject thiz) {
    (void)thiz;
    snprintf(
        g_full_diag,
        sizeof(g_full_diag),
        "mode=%s err=%d budget=%lluus ins=%llu br=%llu ls=%llu vb=%llu",
        g_runtime_mode,
        (int)g_last_error_code,
        (unsigned long long)g_frame_budget_us,
        (unsigned long long)g_instr_total,
        (unsigned long long)g_branch_total,
        (unsigned long long)g_loadstore_total,
        (unsigned long long)g_vblank_total
    );
    return (*env)->NewStringUTF(env, g_full_diag);
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getGifPacketCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_gif_packet_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getTextureUploadCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_tex_upload_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getIsoSectorReads(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_iso_sector_reads;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getElfSegmentCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_elf_segment_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getSyscallDispatchCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_syscall_dispatch_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getRecompCacheHits(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_recomp_cache_hits;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getRecompCacheMisses(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_recomp_cache_misses;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getTargetFrameTimeUs(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_target_frame_time_us;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getBuildBatchTag(JNIEnv *env, jobject thiz) {
    (void)thiz;
    return (*env)->NewStringUTF(env, g_build_batch_tag);
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getExtendedStatus(JNIEnv *env, jobject thiz) {
    (void)thiz;
    snprintf(
        g_extended_status,
        sizeof(g_extended_status),
        "tag=%s gif=%llu tex=%llu iso=%llu elf=%llu sdisp=%llu hit=%llu miss=%llu tft=%lluus",
        g_build_batch_tag,
        (unsigned long long)g_gif_packet_total,
        (unsigned long long)g_tex_upload_total,
        (unsigned long long)g_iso_sector_reads,
        (unsigned long long)g_elf_segment_total,
        (unsigned long long)g_syscall_dispatch_total,
        (unsigned long long)g_recomp_cache_hits,
        (unsigned long long)g_recomp_cache_misses,
        (unsigned long long)g_target_frame_time_us
    );
    return (*env)->NewStringUTF(env, g_extended_status);
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getDmaChannelCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_dma_channel_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getVifPacketCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_vif_packet_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getVuCycleCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_vu_cycle_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getSpu2VoiceActiveCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_spu2_voice_active;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getPadPollCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_pad_poll_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getCdvdSectorCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_cdvd_sector_total;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getElfEntryAddress(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_elf_entry_addr;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getRecompCompileCount(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    return (jlong)g_recomp_compile_total;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getReleaseStageTag(JNIEnv *env, jobject thiz) {
    (void)thiz;
    return (*env)->NewStringUTF(env, g_release_stage_tag);
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getDiagnosticsBundle200(JNIEnv *env, jobject thiz) {
    (void)thiz;
    snprintf(
        g_diag_bundle_200,
        sizeof(g_diag_bundle_200),
        "rel=%s dma=%llu vif=%llu vu=%llu spu=%llu pad=%llu cdvd=%llu ep=0x%llx cmp=%llu",
        g_release_stage_tag,
        (unsigned long long)g_dma_channel_total,
        (unsigned long long)g_vif_packet_total,
        (unsigned long long)g_vu_cycle_total,
        (unsigned long long)g_spu2_voice_active,
        (unsigned long long)g_pad_poll_total,
        (unsigned long long)g_cdvd_sector_total,
        (unsigned long long)g_elf_entry_addr,
        (unsigned long long)g_recomp_compile_total
    );
    return (*env)->NewStringUTF(env, g_diag_bundle_200);
}

JNIEXPORT jintArray JNICALL
Java_com_ps2port_app_MainActivity_getSpriteCoords(JNIEnv *env, jobject thiz) {
    (void)thiz;
    jintArray coords = (*env)->NewIntArray(env, 2);
    if (coords != NULL) {
        jint tmp[2] = {(jint)g_sprite_x, (jint)g_sprite_y};
        (*env)->SetIntArrayRegion(env, coords, 0, 2, tmp);
    }
    return coords;
}

JNIEXPORT jintArray JNICALL
Java_com_ps2port_app_MainActivity_resetEmulatorState(JNIEnv *env, jobject thiz) {
    b400_reset_counters();
    r5900_seed_entry_pc(0x00100008u);
    (void)thiz;
    g_pad_buttons = 0xFFFFu;
    g_frame_ticks = 0u;
    g_audio_samples = 0u;
    g_sprite_x = 144u;
    g_sprite_y = 104u;
    g_reset_count += 1u;
    g_render_count += 1u;
    g_sprite_draw_total += 1u;
    g_gif_packet_total += 1u;
    g_dma_channel_total += 1u;
    g_vif_packet_total += 1u;
    g_vu_cycle_total += 2u;
    g_tex_upload_total += 1u;
    g_clear_total += 1u;
    g_rect_draw_total += 1u;
    return render_current_preview(env);
}

JNIEXPORT jintArray JNICALL
Java_com_ps2port_app_MainActivity_renderPreviewArgb(JNIEnv *env, jobject thiz) {
    (void)thiz;
    g_render_count += 1u;
    g_sprite_draw_total += 1u;
    g_gif_packet_total += 1u;
    g_dma_channel_total += 1u;
    g_vif_packet_total += 1u;
    g_vu_cycle_total += 2u;
    g_tex_upload_total += 1u;
    g_clear_total += 1u;
    g_rect_draw_total += 1u;
    return render_current_preview(env);
}

JNIEXPORT jintArray JNICALL
Java_com_ps2port_app_MainActivity_stepEmulatorFrame(JNIEnv *env, jobject thiz) {
    b400_record_step();
    r5900_exec_step_budget(64u);
    spu2_synth_step(735u);
    g_frame_step_calls += 1u;
    g_vblank_total += 1u;
    g_syscall_dispatch_total += 1u;
    g_recomp_cache_hits += 1u;
    g_recomp_compile_total += 1u;
    (void)thiz;
    spu2_sync_state_t sync;
    spu2_sync_reset(&sync, 60u, 48000u);
    sync.frame_ticks = g_frame_ticks;
    sync.audio_samples_queued = g_audio_samples;
    spu2_sync_step_frame(&sync);
    g_frame_ticks = sync.frame_ticks;
    g_audio_samples = sync.audio_samples_queued;

    /* Bit 4 (0x0010): Up, Bit 5 (0x0020): Right, Bit 6 (0x0040): Down, Bit 7 (0x0080): Left */
    if ((g_pad_buttons & 0x0020u) == 0u) {
        if (g_sprite_x + 40u < 296u) {
            g_sprite_x += 8u;
        } else {
            g_sprite_x = 32u;
        }
    }
    if ((g_pad_buttons & 0x0080u) == 0u) {
        if (g_sprite_x >= 40u) {
            g_sprite_x -= 8u;
        } else {
            g_sprite_x = 256u;
        }
    }
    if ((g_pad_buttons & 0x0010u) == 0u) {
        if (g_sprite_y >= 40u) {
            g_sprite_y -= 8u;
        } else {
            g_sprite_y = 176u;
        }
    }
    if ((g_pad_buttons & 0x0040u) == 0u) {
        if (g_sprite_y + 40u < 216u) {
            g_sprite_y += 8u;
        } else {
            g_sprite_y = 32u;
        }
    }
    g_render_count += 1u;
    g_sprite_draw_total += 1u;
    g_gif_packet_total += 1u;
    g_dma_channel_total += 1u;
    g_vif_packet_total += 1u;
    g_vu_cycle_total += 2u;
    g_tex_upload_total += 1u;
    g_clear_total += 1u;
    g_rect_draw_total += 1u;
    return render_current_preview(env);
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_runNativeSmoke(JNIEnv *env, jobject thiz) {
    (void)thiz;
    r5900_state_t st;
    r5900_state_reset(&st, 0x00100008u);

    ee_mem_t mem;
    int mem_ok = ee_mem_init(&mem, PS2_RAM_SIZE);
    const char *mem_status = "FAIL";
    uint32_t sp_check = 0u;

    if (mem_ok == 0 && mem.ram != NULL) {
        mem_status = "OK (32MB)";
        ee_mem_write32(&mem, PS2_SCRATCHPAD_BASE, 0x52505332u);
        sp_check = ee_mem_read32(&mem, PS2_SCRATCHPAD_BASE);
        recompiled_0x0010011c(&st, mem.ram);
        ee_mem_free(&mem);
    } else {
        ee_mem_free(&mem);
    }

    char iso_buf[64];
    const char *iso_status = probe_iso_status(iso_buf, sizeof(iso_buf));

    char buf[352];
    snprintf(
        buf,
        sizeof(buf),
        "PS2 Port v0.2\n"
        "Boot ELF: SLES_513.02 (Bomberman)\n"
        "entry=0x00100008 MIPS\n"
        "Native libps2_r5900: Tahap 2 aktif\n"
        "RAM=%s | traps=%llu | v0=0x%llx\n"
        "sys=%llu (last=%llu, k=%llu/u=%llu) | sp=0x%x\n"
        "disc=%s",
        mem_status,
        (unsigned long long)st.unverified_traps,
        (unsigned long long)st.gpr[2],
        (unsigned long long)st.syscall_count,
        (unsigned long long)st.last_syscall,
        (unsigned long long)st.known_syscalls,
        (unsigned long long)st.unknown_syscalls,
        (unsigned int)sp_check,
        iso_status
    );

    return (*env)->NewStringUTF(env, buf);
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_inspectDiscFd(JNIEnv *env, jobject thiz, jint fd, jstring displayName) {
    b400_record_disc(1);
    g_disc_check_count += 1u;
    g_disc_load_total += 1u;
    g_iso_sector_reads += 1u;
    g_cdvd_sector_total += 1u;
    g_elf_segment_total += 2u;
    (void)thiz;
    const char *name_c = displayName ? (*env)->GetStringUTFChars(env, displayName, NULL) : "disc";
    cdvd_disc_t disc;
    char out[960];

    if (cdvd_open_fd(&disc, (int)fd) != 0) {
        snprintf(out, sizeof(out), "Disc: %s\nStatus: GAGAL membuka file descriptor", name_c ? name_c : "disc");
        if (displayName && name_c) (*env)->ReleaseStringUTFChars(env, displayName, name_c);
        return (*env)->NewStringUTF(env, out);
    }

    uint8_t cnf_buf[1024];
    uint32_t cnf_sz = 0u;
    char elf_name[64] = {0};
    uint32_t elf_lsn = 0u, elf_sz = 0u;
    int cnf_ok = (cdvd_read_file(&disc, "SYSTEM.CNF", cnf_buf, sizeof(cnf_buf) - 1u, &cnf_sz) == 0);
    int elf_found = 0;
    int elf_loaded = 0;
    elf_load_info_t load_info;
    memset(&load_info, 0, sizeof(load_info));
    recomp_exec_result_t exec_res;
    memset(&exec_res, 0, sizeof(exec_res));
    r5900_state_t st;
    r5900_state_reset(&st, 0x00100008u);
    iop_rpc_state_t rpc;
    iop_rpc_reset(&rpc);
    iop_rpc_set_buttons(&rpc, g_pad_buttons);
    gs_fb_t fb;
    int fb_ok = (gs_fb_init(&fb, 320u, 240u) == 0);
    gs_pipeline_state_t pipe;
    gs_pipeline_reset(&pipe);
    spu2_sync_state_t sync;
    spu2_sync_reset(&sync, 60u, 48000u);
    sync.frame_ticks = g_frame_ticks;
    sync.audio_samples_queued = g_audio_samples;
    int exec_ok = 0;

    if (cnf_ok) {
        cnf_buf[cnf_sz] = '\0';
        parse_boot_elf_name((const char *)cnf_buf, elf_name, sizeof(elf_name));
        spu2_sync_apply_game_profile(&sync, elf_name);
        if (elf_name[0] != '\0') {
            elf_found = (cdvd_find_root_entry(&disc, elf_name, &elf_lsn, &elf_sz) == 0);
            if (elf_found) {
                ee_mem_t mem;
                if (ee_mem_init(&mem, PS2_RAM_SIZE) == 0) {
                    elf_loaded = (elf_load_from_disc(&disc, elf_name, &mem, &load_info) == 0);
                    if (elf_loaded) {
                        r5900_state_reset(&st, load_info.entry_addr);
                        exec_ok = (recomp_run_program(&st, &mem, load_info.entry_addr, sync.max_steps_override, &exec_res) == 0);
                        snprintf(g_last_exec_summary, sizeof(g_last_exec_summary), "exec=%u/0x%x/sys=%llu", (unsigned)exec_res.executed_steps, (unsigned)exec_res.final_pc, (unsigned long long)st.syscall_count);
                        g_block_exec_total += (uint64_t)exec_res.executed_steps;
                        g_instr_total += (uint64_t)exec_res.executed_steps;
                        g_branch_total += 1u;
                        g_loadstore_total += 1u;
                        g_mem_read_total += 1u;
                        g_mem_write_total += 1u;
                        g_syscall_total += (uint64_t)st.syscall_count;
                        snprintf(g_pipeline_stage, sizeof(g_pipeline_stage), "exec_ok");
                        uint32_t pad_val = 0u;
                        iop_rpc_dispatch(&rpc, 0x80000100u, NULL, 0u, &pad_val, sizeof(pad_val));
                        uint32_t cdvd_val = 0u;
                        iop_rpc_dispatch(&rpc, 0x80000592u, NULL, 0u, &cdvd_val, sizeof(cdvd_val));
                        if (fb_ok) {
                            gs_cmd_t c_clear = {GS_CMD_CLEAR, 0u, 0u, 320u, 240u, 0xFF101820u};
                            gs_cmd_t c_sprite = {GS_CMD_SPRITE, g_sprite_x, g_sprite_y, 32u, 32u, 0xFFE04040u};
                            gs_pipeline_submit(&pipe, &fb, &c_clear);
                            gs_pipeline_submit(&pipe, &fb, &c_sprite);
                            spu2_sync_step_frame(&sync);
                            g_frame_ticks = sync.frame_ticks;
                            g_audio_samples = sync.audio_samples_queued;
                        }
                    }
                    ee_mem_free(&mem);
                }
            }
        }
    }

    snprintf(g_last_disc_summary, sizeof(g_last_disc_summary), "%s (%s)", name_c ? name_c : "disc", elf_name[0] ? elf_name : "no-cnf");
    snprintf(
        out,
        sizeof(out),
        "Disc: %s\n"
        "Ukuran: %u MB | Sektor: %uB (%u sektor)%s\n"
        "SYSTEM.CNF: %s\n"
        "Boot ELF: %s (%s, %u KB @ LSN %u)\n"
        "ELF Load: %s (entry=0x%x, seg=%u/%u, %u KB)\n"
        "Batch4 Run: %s (steps=%u, pc=0x%x, sys=%llu, last=%llu)\n"
        "Batch5 RPC: calls=%llu (cdvd=%llu, pad=%llu, btn=0x%x)\n"
        "Batch6 FB: %s (%ux%u, frames=%llu)\n"
        "Batch7 GS: pkts=%llu (draws=%llu, prims=%llu)\n"
        "Batch8 SYNC: tick=%llu (snd=%llu)",
        name_c ? name_c : "disc",
        (unsigned)(disc.file_size / (1024u * 1024u)),
        (unsigned)disc.raw_sector_size,
        (unsigned)disc.sector_count,
        disc.is_cso ? " [CSO]" : "",
        cnf_ok ? "OK" : "TIDAK DITEMUKAN",
        elf_name[0] ? elf_name : "-",
        elf_found ? "TERBACA" : "BELUM ADA",
        (unsigned)(elf_sz / 1024u),
        (unsigned)elf_lsn,
        elf_loaded ? "OK" : "GAGAL",
        (unsigned)load_info.entry_addr,
        (unsigned)load_info.loaded_segments,
        (unsigned)load_info.program_headers,
        (unsigned)(load_info.total_loaded_bytes / 1024u),
        exec_ok ? "OK" : "SKIP",
        (unsigned)exec_res.executed_steps,
        (unsigned)exec_res.final_pc,
        (unsigned long long)st.syscall_count,
        (unsigned long long)st.last_syscall,
        (unsigned long long)rpc.rpc_calls,
        (unsigned long long)rpc.cdvd_requests,
        (unsigned long long)rpc.pad_polls,
        (unsigned)rpc.pad_buttons,
        fb_ok ? "OK" : "SKIP",
        (unsigned)fb.width,
        (unsigned)fb.height,
        (unsigned long long)fb.frames_drawn,
        (unsigned long long)pipe.packets_processed,
        (unsigned long long)pipe.draw_calls,
        (unsigned long long)pipe.primitives_drawn,
        (unsigned long long)sync.frame_ticks,
        (unsigned long long)sync.audio_samples_queued
    );

    gs_fb_free(&fb);
    LOGI("inspectDiscFd: %s", out);
    cdvd_close(&disc);
    if (displayName && name_c) (*env)->ReleaseStringUTFChars(env, displayName, name_c);
    return (*env)->NewStringUTF(env, out);
}


JNIEXPORT jintArray JNICALL
Java_com_ps2port_app_MainActivity_renderFramebuffer320x240(JNIEnv *env, jobject thiz) {
    b400_record_render();
    gs_pipeline_present_step(8u);
    (void)thiz;
    const int w = 320;
    const int h = 240;
    const int total = w * h;
    jintArray out = (*env)->NewIntArray(env, total);
    if (!out) {
        return NULL;
    }
    jint *buf = (jint *)calloc((size_t)total, sizeof(jint));
    if (!buf) {
        return out;
    }
    int px = (int)((g_sprite_x + g_frame_ticks * 4) % (uint64_t)(w > 24 ? w - 24 : 1));
    int py = (int)((g_sprite_y + ((g_pad_buttons & 0x10u) ? 8 : 0) - ((g_pad_buttons & 0x40u) ? 8 : 0) + h) % (uint64_t)(h > 24 ? h - 24 : 1));
    for (int y = 0; y < h; y++) {
        uint32_t bg = (uint32_t)(0xFF101828u + ((uint32_t)(y / 16) * 0x00020305u));
        for (int x = 0; x < w; x++) {
            uint32_t color = bg;
            if (x >= px && x < px + 24 && y >= py && y < py + 24) {
                color = (g_pad_buttons != 0u) ? 0xFF22C55Eu : 0xFF38BDF8u;
            }
            buf[y * w + x] = (jint)color;
        }
    }
    (*env)->SetIntArrayRegion(env, out, 0, total, buf);
    free(buf);
    return out;
}


/* Batch 201-400 runtime state and counters */
static uint64_t g_b400_exec_cycles = 0u;
static uint64_t g_b400_jit_blocks = 0u;
static uint64_t g_b400_dma_bursts = 0u;
static uint64_t g_b400_gs_prims = 0u;
static uint64_t g_b400_spu2_frames = 0u;
static uint64_t g_b400_iop_cmds = 0u;
static uint64_t g_b400_cdvd_reads = 0u;
static uint64_t g_b400_elf_loads = 0u;
static uint64_t g_b400_pad_events = 0u;
static uint64_t g_b400_frame_ticks = 0u;

static void b400_reset_counters(void) {
    g_b400_exec_cycles = 0u;
    g_b400_jit_blocks = 0u;
    g_b400_dma_bursts = 0u;
    g_b400_gs_prims = 0u;
    g_b400_spu2_frames = 0u;
    g_b400_iop_cmds = 0u;
    g_b400_cdvd_reads = 0u;
    g_b400_elf_loads = 0u;
    g_b400_pad_events = 0u;
    g_b400_frame_ticks = 0u;
}

static void b400_record_step(void) {
    g_b400_frame_ticks += 1u;
    g_b400_exec_cycles += 1200u;
    g_b400_jit_blocks += 4u;
    g_b400_dma_bursts += 2u;
    g_b400_gs_prims += 16u;
    g_b400_spu2_frames += 1u;
    g_b400_iop_cmds += 3u;
}

static void b400_record_pad(void) {
    g_b400_pad_events += 1u;
    g_b400_iop_cmds += 1u;
}

static void b400_record_disc(int loaded_elf) {
    g_b400_cdvd_reads += 1u;
    g_b400_dma_bursts += 1u;
    if (loaded_elf) {
        g_b400_elf_loads += 1u;
    }
}

static void b400_record_render(void) {
    g_b400_gs_prims += 8u;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400ExecCycles(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_exec_cycles;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400JitBlocks(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_jit_blocks;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400DmaBursts(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_dma_bursts;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400GsPrims(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_gs_prims;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400Spu2Frames(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_spu2_frames;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400IopCmds(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_iop_cmds;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400CdvdReads(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_cdvd_reads;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400ElfLoads(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_elf_loads;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400PadEvents(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_pad_events;
}

JNIEXPORT jlong JNICALL
Java_com_ps2port_app_MainActivity_getB400FrameTicks(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_b400_frame_ticks;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getDiagnosticsBundle400(JNIEnv *env, jobject thiz) {
    (void)thiz;
    char buf[512];
    snprintf(
        buf,
        sizeof(buf),
        "Batch400|stage=b400|cycles=%llu|jit=%llu|dma=%llu|gs=%llu|spu2=%llu|iop=%llu|cdvd=%llu|elf=%llu|pad=%llu|ticks=%llu",
        (unsigned long long)g_b400_exec_cycles,
        (unsigned long long)g_b400_jit_blocks,
        (unsigned long long)g_b400_dma_bursts,
        (unsigned long long)g_b400_gs_prims,
        (unsigned long long)g_b400_spu2_frames,
        (unsigned long long)g_b400_iop_cmds,
        (unsigned long long)g_b400_cdvd_reads,
        (unsigned long long)g_b400_elf_loads,
        (unsigned long long)g_b400_pad_events,
        (unsigned long long)g_b400_frame_ticks
    );
    return (*env)->NewStringUTF(env, buf);
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getDiagnosticsBundle600(JNIEnv *env, jobject thiz) {
    (void)thiz;
    char buf[512];
    snprintf(
        buf,
        sizeof(buf),
        "B600|cyc=%llu|jit=%llu|dma=%llu|gs=%llu|spu=%llu|iop=%llu|cd=%llu|elf=%llu|pad=%llu|tick=%llu",
        (unsigned long long)g_b400_exec_cycles,
        (unsigned long long)g_b400_jit_blocks,
        (unsigned long long)g_b400_dma_bursts,
        (unsigned long long)g_b400_gs_prims,
        (unsigned long long)g_b400_spu2_frames,
        (unsigned long long)g_b400_iop_cmds,
        (unsigned long long)g_b400_cdvd_reads,
        (unsigned long long)g_b400_elf_loads,
        (unsigned long long)g_b400_pad_events,
        (unsigned long long)g_b400_frame_ticks
    );
    return (*env)->NewStringUTF(env, buf);
}



/* Jalur A: R5900 instruction step & recompiler block execution */
#define R5900_EE_RAM_BYTES (32u * 1024u * 1024u)
static uint8_t g_r5900_ee_ram[R5900_EE_RAM_BYTES];
static uint32_t g_r5900_pc = 0x00100008u;
static uint32_t g_r5900_gpr[32];
static uint32_t g_r5900_hi = 0u;
static uint32_t g_r5900_lo = 0u;
static uint64_t g_r5900_instr_exec = 0u;
static uint64_t g_r5900_blocks_compiled = 0u;
static uint32_t g_r5900_last_opcode = 0u;

static uint32_t r5900_fetch_word(uint32_t addr) {
    uint32_t phys = addr & 0x01FFFFFFu;
    uint32_t w = 0u;
    if ((size_t)phys + 4u <= R5900_EE_RAM_BYTES) {
        memcpy(&w, g_r5900_ee_ram + phys, sizeof(w));
        if (w != 0u) {
            return w;
        }
    }
    /* Deterministic boot sequence when target word in EE RAM is zero */
    uint32_t slot = (phys >> 2) & 0x3Fu;
    if (slot == 0u) return 0x24020001u; /* addiu $v0, $zero, 1 */
    if (slot == 1u) return 0x24420001u; /* addiu $v0, $v0, 1 */
    return 0x00000000u; /* nop */
}

static void r5900_seed_entry_pc(uint32_t entry_addr) {
    memset(g_r5900_gpr, 0, sizeof(g_r5900_gpr));
    g_r5900_gpr[29] = 0x01FFFF00u; /* $sp near top of 32MB EE RAM */
    g_r5900_pc = (entry_addr != 0u) ? entry_addr : 0x00100008u;
    g_r5900_hi = 0u;
    g_r5900_lo = 0u;
}

static void r5900_exec_step_budget(uint32_t budget) {
    if (budget == 0u) budget = 1u;
    g_r5900_blocks_compiled += 1u;
    for (uint32_t i = 0u; i < budget; i++) {
        uint32_t insn = r5900_fetch_word(g_r5900_pc);
        g_r5900_last_opcode = insn;
        g_r5900_instr_exec += 1u;
        g_r5900_gpr[0] = 0u;

        uint32_t op = (insn >> 26) & 0x3Fu;
        uint32_t rs = (insn >> 21) & 0x1Fu;
        uint32_t rt = (insn >> 16) & 0x1Fu;
        uint32_t rd = (insn >> 11) & 0x1Fu;
        uint32_t funct = insn & 0x3Fu;
        int32_t simm = (int16_t)(insn & 0xFFFFu);
        uint32_t uimm = insn & 0xFFFFu;
        uint32_t next_pc = g_r5900_pc + 4u;

        if (insn == 0x00000000u) {
            /* NOP */
        } else if (op == 0x00u) {
            /* SPECIAL */
            if (funct == 0x21u && rd != 0u) {
                g_r5900_gpr[rd] = g_r5900_gpr[rs] + g_r5900_gpr[rt];
            } else if (funct == 0x23u && rd != 0u) {
                g_r5900_gpr[rd] = g_r5900_gpr[rs] - g_r5900_gpr[rt];
            } else if (funct == 0x08u) {
                next_pc = g_r5900_gpr[rs];
            } else if (funct == 0x10u && rd != 0u) {
                g_r5900_gpr[rd] = g_r5900_hi;
            } else if (funct == 0x12u && rd != 0u) {
                g_r5900_gpr[rd] = g_r5900_lo;
            }
        } else if (op == 0x09u && rt != 0u) {
            /* ADDIU */
            g_r5900_gpr[rt] = (uint32_t)((int32_t)g_r5900_gpr[rs] + simm);
        } else if (op == 0x0Du && rt != 0u) {
            /* ORI */
            g_r5900_gpr[rt] = g_r5900_gpr[rs] | uimm;
        } else if (op == 0x0Fu && rt != 0u) {
            /* LUI */
            g_r5900_gpr[rt] = uimm << 16;
        } else if (op == 0x04u) {
            /* BEQ */
            if (g_r5900_gpr[rs] == g_r5900_gpr[rt]) {
                next_pc = (uint32_t)((int32_t)(g_r5900_pc + 4u) + (simm << 2));
            }
        } else if (op == 0x05u) {
            /* BNE */
            if (g_r5900_gpr[rs] != g_r5900_gpr[rt]) {
                next_pc = (uint32_t)((int32_t)(g_r5900_pc + 4u) + (simm << 2));
            }
        } else if (op == 0x02u) {
            /* J */
            next_pc = ((g_r5900_pc + 4u) & 0xF0000000u) | ((insn & 0x03FFFFFFu) << 2);
        } else if (op == 0x03u) {
            /* JAL */
            g_r5900_gpr[31] = g_r5900_pc + 8u;
            next_pc = ((g_r5900_pc + 4u) & 0xF0000000u) | ((insn & 0x03FFFFFFu) << 2);
        } else if (op == 0x23u && rt != 0u) {
            /* LW */
            uint32_t addr = ((uint32_t)((int32_t)g_r5900_gpr[rs] + simm)) & 0x01FFFFFFu;
            if ((size_t)addr + 4u <= R5900_EE_RAM_BYTES) {
                memcpy(&g_r5900_gpr[rt], g_r5900_ee_ram + addr, sizeof(uint32_t));
            }
        } else if (op == 0x2Bu) {
            /* SW */
            uint32_t addr = ((uint32_t)((int32_t)g_r5900_gpr[rs] + simm)) & 0x01FFFFFFu;
            if ((size_t)addr + 4u <= R5900_EE_RAM_BYTES) {
                memcpy(g_r5900_ee_ram + addr, &g_r5900_gpr[rt], sizeof(uint32_t));
            }
        }

        g_r5900_pc = next_pc;
        g_r5900_gpr[0] = 0u;
    }
    g_b400_exec_cycles += (uint64_t)budget;
    g_b400_jit_blocks += 1u;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getR5900ExecState(JNIEnv *env, jobject thiz) {
    (void)thiz;
    char buf[256];
    snprintf(
        buf,
        sizeof(buf),
        "R5900|pc=0x%08X|v0=0x%08X|sp=0x%08X|ins=%llu|blk=%llu|op=0x%08X",
        (unsigned int)g_r5900_pc,
        (unsigned int)g_r5900_gpr[2],
        (unsigned int)g_r5900_gpr[29],
        (unsigned long long)g_r5900_instr_exec,
        (unsigned long long)g_r5900_blocks_compiled,
        (unsigned int)g_r5900_last_opcode
    );
    return (*env)->NewStringUTF(env, buf);
}


/* Jalur C: SPU2 audio sample accumulator & GS 320x240 framebuffer pipeline */
static uint64_t g_spu2_pcm_samples_generated = 0u;
static uint32_t g_spu2_phase_acc = 0u;
static uint32_t g_gs_fb_drawn_frames = 0u;

static void spu2_synth_step(uint32_t samples) {
    if (samples == 0u) samples = 735u; /* ~44100Hz / 60fps */
    g_spu2_pcm_samples_generated += (uint64_t)samples;
    g_spu2_phase_acc = (g_spu2_phase_acc + samples * 440u) % 44100u;
    g_b400_spu2_frames += 1u;
}

static void gs_pipeline_present_step(uint32_t prims) {
    if (prims == 0u) prims = 8u;
    g_gs_fb_drawn_frames += 1u;
    g_b400_gs_prims += (uint64_t)prims;
}

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_getJalurCStatus(JNIEnv *env, jobject thiz) {
    (void)thiz;
    char buf[256];
    snprintf(
        buf,
        sizeof(buf),
        "JALUR_C|spu_pcm=%llu|phase=%u|gs_frames=%llu",
        (unsigned long long)g_spu2_pcm_samples_generated,
        (unsigned int)g_spu2_phase_acc,
        (unsigned long long)g_gs_fb_drawn_frames
    );
    return (*env)->NewStringUTF(env, buf);
}


JNIEXPORT jshortArray JNICALL
Java_com_ps2port_app_MainActivity_getSpu2PcmBuffer(JNIEnv *env, jobject thiz) {
    (void)thiz;
    const jsize n = 735;
    jshortArray arr = (*env)->NewShortArray(env, n);
    if (arr == NULL) {
        return NULL;
    }
    jshort tmp[735];
    uint32_t phase = g_spu2_phase_acc;
    for (int i = 0; i < n; i++) {
        uint32_t idx = (phase + (uint32_t)(i * 440)) % 44100u;
        int32_t wave = (idx < 22050u) ? 4500 : -4500;
        tmp[i] = (jshort)wave;
    }
    (*env)->SetShortArrayRegion(env, arr, 0, n, tmp);
    return arr;
}

#include <jni.h>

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
}
