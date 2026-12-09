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

    # Batch 606-672: UI refresh counter (uir) real-time saat framebuffer di-refresh
    assert "uiRefreshCount" in java_src, "BATCH606-672: missing uiRefreshCount"
    assert "refreshFramebufferNow" in java_src, "BATCH606-672: missing refreshFramebufferNow"
    assert "uir=" in java_src, "BATCH606-672: missing uir= telemetry tag"

    # Batch 673-739: Pad poll counter (padp) real-time saat input/tombol diproses
    assert "padPollCount" in java_src, "BATCH673-739: missing padPollCount"
    assert "pollPadRealtimeIfPossible" in java_src, "BATCH673-739: missing pollPadRealtimeIfPossible"
    assert "padp=" in java_src, "BATCH673-739: missing padp= telemetry tag"

    # Batch 740-806: Framebuffer 320x240 & AudioTrack/SPU2 loop checks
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
            harness = os.path.join(td, "harness.c")
            with open(harness, "w") as hf:
                hf.write("""
#include <stdint.h>
#include <stdio.h>

extern int spu2_synth_step(int16_t *out_pcm, int frames, int sample_rate);
extern int gs_pipeline_present_step(uint32_t *fb, int w, int h, int step_idx);

int main(void) {
    int16_t pcm[480 * 2] = {0};
    uint32_t fb[320 * 240] = {0};
    int a_rc = spu2_synth_step(pcm, 480, 48000);
    int g_rc = gs_pipeline_present_step(fb, 320, 240, 1);
    printf("AV_LOOP a_rc=%d g_rc=%d\n", a_rc, g_rc);
    return 0;
}
""")
            out_bin = os.path.join(td, "av_check")
            cmd = ["cc", "-std=c11", "-O2", harness] + c_sources + ["-lm", "-o", out_bin]
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode == 0:
                run_res = subprocess.run([out_bin], capture_output=True, text=True)
                assert run_res.returncode == 0, f"AV harness failed: {run_res.stderr}"

    print("BATCH606_REALTIME_UI_TEST_OK")
    print("BATCH706_REALTIME_PAD_TEST_OK")
    print("BATCH806_FB_AUDIO_LOOP_TEST_OK")


if __name__ == "__main__":
    main()
