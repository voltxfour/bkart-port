#include <jni.h>
#include <stdio.h>
#include <stdint.h>
#include <android/log.h>

#include "cdvd_io.h"
#include "ee_memory.h"
#include "r5900_state.h"
#include "syscall_shim.h"

#define LOG_TAG "ps2_r5900_jni"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

extern void recompiled_0x0010011c(r5900_state_t *st, uint8_t *ram);

static const char *probe_iso_status(char *out, size_t cap) {
    static const char *candidates[] = {
        "/storage/emulated/0/Download/downhill.iso",
        "/storage/emulated/0/Download/game.iso",
        "/sdcard/Download/downhill.iso",
        "/sdcard/game.iso",
    };
    size_t n = sizeof(candidates) / sizeof(candidates[0]);
    for (size_t i = 0; i < n; i++) {
        cdvd_disc_t disc;
        if (cdvd_open(&disc, candidates[i]) == 0) {
            uint32_t lsn = 0u, sz = 0u;
            int found_cnf = (cdvd_find_root_entry(&disc, "SYSTEM.CNF", &lsn, &sz) == 0);
            snprintf(out, cap, "ready(%uMB,cnf=%d)",
                     (unsigned)(disc.file_size / (1024u * 1024u)),
                     found_cnf);
            cdvd_close(&disc);
            return out;
        }
    }
    snprintf(out, cap, "none");
    return out;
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

    char buf[320];
    snprintf(
        buf,
        sizeof(buf),
        "PS2 Port v0.2\n"
        "Boot ELF: SLES_513.02 (Bomberman)\n"
        "entry=0x00100008 MIPS\n"
        "Native libps2_r5900: Tahap 2 aktif\n"
        "RAM=%s | traps=%llu | v0=0x%llx\n"
        "sys=%llu (last=%llu, k=%llu/u=%llu) | sp=0x%x\n"
        "iso=%s",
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

    LOGI("runNativeSmoke: ram=%s traps=%llu v0=0x%llx sys=%llu last=%llu k=%llu u=%llu sp=0x%x iso=%s",
         mem_status,
         (unsigned long long)st.unverified_traps,
         (unsigned long long)st.gpr[2],
         (unsigned long long)st.syscall_count,
         (unsigned long long)st.last_syscall,
         (unsigned long long)st.known_syscalls,
         (unsigned long long)st.unknown_syscalls,
         (unsigned int)sp_check,
         iso_status);

    return (*env)->NewStringUTF(env, buf);
}
