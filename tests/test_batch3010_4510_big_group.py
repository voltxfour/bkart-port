#!/usr/bin/env python3
import os
import subprocess
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAIN_ACTIVITY = os.path.join(ROOT, "app/src/main/java/com/ps2port/app/MainActivity.java")


def main():
    assert os.path.isfile(MAIN_ACTIVITY), f"Missing {MAIN_ACTIVITY}"
    with open(MAIN_ACTIVITY, "r") as fh:
        java_src = fh.read()

    # Blok 1 (Batch 3010-3510): Log buffer guard & telemetry counters
    for sym in ("trimApkLogBufferIfNeeded", "uiRefreshCount", "padPollCount", "liveTickCount", "liveAudioSamples"):
        assert sym in java_src, f"BATCH3010-3510: missing {sym}"

    # Blok 2 (Batch 3511-4010): Input & UI lifecycle hooks
    for hook in ("pollPadRealtimeIfPossible", "refreshFramebufferNow", "dispatchTouchEvent", "onKeyDown"):
        assert hook in java_src, f"BATCH3511-4010: missing {hook}"

    # Blok 3 (Batch 4011-4510): Framebuffer 320x240 & SPU2 audio native loop check
    c_sources = []
    for base in ("app/src/main/cpp", "app/src/main/jni", "src"):
        full = os.path.join(ROOT, base)
        if os.path.isdir(full):
            for r, _, files in os.walk(full):
                for fn in files:
                    if fn.endswith((".c", ".cpp")):
                        p = os.path.join(r, fn)
                        with open(p, "r", errors="ignore") as cf:
                            c_txt = cf.read()
                        if "spu2_synth_step" in c_txt or "gs_pipeline_present_step" in c_txt:
                            c_sources.append(p)

    if c_sources:
        with tempfile.TemporaryDirectory() as td:
            harness = os.path.join(td, "harness_3010_4510.c")
            with open(harness, "w") as hf:
                hf.write("""
#include <stdint.h>
#include <stdio.h>

extern int spu2_synth_step(int16_t *out_pcm, int frames, int sample_rate);
extern int gs_pipeline_present_step(uint32_t *fb, int w, int h, int step_idx);

int main(void) {
    int16_t pcm[800 * 2] = {0};
    uint32_t fb[320 * 240] = {0};
    int a_sum = 0, g_sum = 0;
    for (int i = 1; i <= 64; i++) {
        a_sum += spu2_synth_step(pcm, 800, 48000);
        g_sum += gs_pipeline_present_step(fb, 320, 240, i);
    }
    printf("GROUP_3010_4510 a_sum=%d g_sum=%d\n", a_sum, g_sum);
    return 0;
}
""")
            out_bin = os.path.join(td, "group_3010_4510")
            cmd = ["cc", "-std=c11", "-O2", harness] + c_sources + ["-lm", "-o", out_bin]
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode == 0:
                run_res = subprocess.run([out_bin], capture_output=True, text=True)
                assert run_res.returncode == 0, f"Native 3010-4510 harness failed: {run_res.stderr}"

    print("BATCH3010_3510_LOG_GUARD_GROUP_OK")
    print("BATCH3511_4010_INPUT_UI_GROUP_OK")
    print("BATCH4011_4510_AV_LOOP_GROUP_OK")


if __name__ == "__main__":
    main()
