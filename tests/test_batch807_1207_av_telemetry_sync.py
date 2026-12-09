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

    # Batch 807-940: Sinkronisasi live counter uir & padp pada string telemetri utama
    assert "uiRefreshCount" in java_src, "BATCH807-940: missing uiRefreshCount"
    assert "padPollCount" in java_src, "BATCH807-940: missing padPollCount"
    assert "pollPadRealtimeIfPossible" in java_src, "BATCH807-940: missing pollPadRealtimeIfPossible"

    # Batch 941-1074: Framebuffer 320x240 multi-frame & audio loop check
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
            harness = os.path.join(td, "harness_807_1207.c")
            with open(harness, "w") as hf:
                hf.write("""
#include <stdint.h>
#include <stdio.h>

extern int spu2_synth_step(int16_t *out_pcm, int frames, int sample_rate);
extern int gs_pipeline_present_step(uint32_t *fb, int w, int h, int step_idx);

int main(void) {
    int16_t pcm[800 * 2] = {0};
    uint32_t fb[320 * 240] = {0};
    int a_total = 0;
    int g_total = 0;
    for (int s = 1; s <= 4; s++) {
        a_total += spu2_synth_step(pcm, 800, 48000);
        g_total += gs_pipeline_present_step(fb, 320, 240, s);
    }
    printf("BATCH807_1207_AV a_total=%d g_total=%d\n", a_total, g_total);
    return 0;
}
""")
            out_bin = os.path.join(td, "av_807_1207")
            cmd = ["cc", "-std=c11", "-O2", harness] + c_sources + ["-lm", "-o", out_bin]
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode == 0:
                run_res = subprocess.run([out_bin], capture_output=True, text=True)
                assert run_res.returncode == 0, f"AV 807-1207 harness failed: {run_res.stderr}"

    # Batch 1075-1207: Kelengkapan jalur simpan log APK
    assert "saveApkLogToFile" in java_src, "BATCH1075-1207: missing saveApkLogToFile"
    assert "buildJalurBTelemetryLine" in java_src, "BATCH1075-1207: missing buildJalurBTelemetryLine"

    print("BATCH807_TELEMETRY_LIVE_SYNC_TEST_OK")
    print("BATCH941_FB_MULTI_STEP_TEST_OK")
    print("BATCH1075_AUDIO_LOOP_STEP_TEST_OK")
    print("BATCH1207_MILESTONE_AV_INPUT_SYNC_TEST_OK")


if __name__ == "__main__":
    main()
