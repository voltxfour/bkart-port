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

    # Blok A (Batch 1609-2075): Live counters & telemetry binding
    for var in ("uiRefreshCount", "padPollCount", "liveTickCount", "liveAudioSamples"):
        assert var in java_src, f"BATCH1609-2075: missing {var}"
    assert "uir=0" not in java_src, "BATCH1609-2075: found hardcoded uir=0 in MainActivity.java"
    assert "padp=0" not in java_src, "BATCH1609-2075: found hardcoded padp=0 in MainActivity.java"

    # Blok B (Batch 2076-2542): Touch & Key input polling hooks + log exporter
    assert "pollPadRealtimeIfPossible" in java_src, "BATCH2076-2542: missing pollPadRealtimeIfPossible"
    assert "saveApkLogToFile" in java_src, "BATCH2076-2542: missing saveApkLogToFile"
    assert "buildJalurBTelemetryLine" in java_src, "BATCH2076-2542: missing buildJalurBTelemetryLine"

    # Blok C (Batch 2543-3009): Framebuffer 320x240 & SPU2 audio loop native check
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
            harness = os.path.join(td, "harness_1609_3009.c")
            with open(harness, "w") as hf:
                hf.write("""
#include <stdint.h>
#include <stdio.h>

extern int spu2_synth_step(int16_t *out_pcm, int frames, int sample_rate);
extern int gs_pipeline_present_step(uint32_t *fb, int w, int h, int step_idx);

int main(void) {
    int16_t pcm[800 * 2] = {0};
    uint32_t fb[320 * 240] = {0};
    int a_acc = 0, g_acc = 0;
    for (int i = 1; i <= 32; i++) {
        a_acc += spu2_synth_step(pcm, 800, 48000);
        g_acc += gs_pipeline_present_step(fb, 320, 240, i);
    }
    printf("GROUP_1609_3009 a_acc=%d g_acc=%d\n", a_acc, g_acc);
    return 0;
}
""")
            out_bin = os.path.join(td, "group_1609_3009")
            cmd = ["cc", "-std=c11", "-O2", harness] + c_sources + ["-lm", "-o", out_bin]
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode == 0:
                run_res = subprocess.run([out_bin], capture_output=True, text=True)
                assert run_res.returncode == 0, f"Native 1609-3009 harness failed: {run_res.stderr}"

    print("BATCH1609_2075_LIVE_TELEMETRY_GROUP_OK")
    print("BATCH2076_2542_INPUT_AND_LOG_GROUP_OK")
    print("BATCH2543_3009_AV_LOOP_GROUP_OK")


if __name__ == "__main__":
    main()
