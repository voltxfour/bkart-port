#include <jni.h>
#include <stdio.h>
#include <stdint.h>
#include <android/log.h>

#include "ee_memory.h"
#include "r5900_state.h"
#include "syscall_shim.h"

#define LOG_TAG "ps2_r5900_jni"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

extern void recompiled_0x0010011c(r5900_state_t *st, uint8_t *ram);

JNIEXPORT jstring JNICALL
Java_com_ps2port_app_MainActivity_runNativeSmoke(JNIEnv *env, jobject thiz) {
    (void)thiz;
    r5900_state_t st;
    r5900_state_reset(&st, 0x00100008u);

    ee_mem_t mem;
    int mem_ok = ee_mem_init(&mem, PS2_RAM_SIZE);
    const char *mem_status = "FAIL";

    if (mem_ok == 0 && mem.ram != NULL) {
        mem_status = "OK (32MB)";
        recompiled_0x0010011c(&st, mem.ram);
        ee_mem_free(&mem);
    } else {
        ee_mem_free(&mem);
    }

    char buf[256];
    snprintf(
        buf,
        sizeof(buf),
        "PS2 Port v0.2\n"
        "Boot ELF: SLES_513.02 (Bomberman)\n"
        "entry=0x00100008 MIPS\n"
        "Native libps2_r5900: Tahap 2 aktif\n"
        "RAM=%s | traps=%llu | v0=0x%llx\n"
        "sys=%llu (last=%llu, k=%llu/u=%llu)",
        mem_status,
        (unsigned long long)st.unverified_traps,
        (unsigned long long)st.gpr[2],
        (unsigned long long)st.syscall_count,
        (unsigned long long)st.last_syscall,
        (unsigned long long)st.known_syscalls,
        (unsigned long long)st.unknown_syscalls
    );

    LOGI("runNativeSmoke: ram=%s traps=%llu v0=0x%llx sys=%llu last=%llu k=%llu u=%llu",
         mem_status,
         (unsigned long long)st.unverified_traps,
         (unsigned long long)st.gpr[2],
         (unsigned long long)st.syscall_count,
         (unsigned long long)st.last_syscall,
         (unsigned long long)st.known_syscalls,
         (unsigned long long)st.unknown_syscalls);

    return (*env)->NewStringUTF(env, buf);
}
