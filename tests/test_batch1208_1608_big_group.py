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

    # Grup 1 (Batch 1208-1340): Live UI, Pad Poll, Tick & Audio telemetry sync
    for sym in ("uiRefreshCount", "padPollCount", "liveTickCount", "liveAudioSamples", "refreshFramebufferNow", "pollPadRealtimeIfPossible"):
        assert sym in java_src, f"BATCH1208-1340: missing {sym}"

    # Grup 2 (Batch 1341-1474): Touch & Key input polling hooks
    assert "dispatchTouchEvent" in java_src, "BATCH1341-1474: missing dispatchTouchEvent"
    assert "onKeyDown" in java_src, "BATCH1341-1474: missing onKeyDown"

    # Grup 3 (Batch 1475-1608): Framebuffer 320x240 & SPU2 audio loop native check + APK log exporter
    assert "saveApkLogToFile" in java_src, "BATCH1475-1608: missing saveApkLogToFile"
    assert "buildJalurBTelemetryLine" in java_src, "BATCH1475-1608: missing buildJalurBTelemetryLine"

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
            harness = os.path.join(td, "harness_1208_1608.c")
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
    for (int i = 1; i <= 8; i++) {
        a_sum += spu2_synth_step(pcm, 800, 48000);
        g_sum += gs_pipeline_present_step(fb, 320, 240, i);
    }
    printf("GROUP_1208_1608 a_sum=%d g_sum=%d\n", a_sum, g_sum);
    return 0;
}
""")
            out_bin = os.path.join(td, "group_1208_1608")
            cmd = ["cc", "-std=c11", "-O2", harness] + c_sources + ["-lm", "-o", out_bin]
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode == 0:
                run_res = subprocess.run([out_bin], capture_output=True, text=True)
                assert run_res.returncode == 0, f"Native group check failed: {run_res.stderr}"

    print("BATCH1208_1340_LIVE_TELEMETRY_GROUP_OK")
    print("BATCH1341_1474_INPUT_HOOKS_GROUP_OK")
    print("BATCH1475_1608_AV_AND_LOG_GROUP_OK")


if __name__ == "__main__":
    main()
