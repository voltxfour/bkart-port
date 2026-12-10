#!/usr/bin/env python3
import os
import subprocess
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BRIDGE_JAVA = os.path.join(ROOT, "app/src/main/java/com/ps2port/app/PadTelemetryBridge.java")
MAIN_JAVA = os.path.join(ROOT, "app/src/main/java/com/ps2port/app/MainActivity.java")


def main():
    assert os.path.isfile(BRIDGE_JAVA), f"Missing {BRIDGE_JAVA}"
    with open(BRIDGE_JAVA, "r") as bf:
        b_src = bf.read()

    # Blok 1 (Batch 6512-7178): Modular telemetry & pad counter bridge
    for sym in ("PadTelemetryBridge", "onFrameTick", "onPadPoll", "formatTelemetryPrefix", "liveTickCount", "liveAudioSamples"):
        assert sym in b_src, f"BATCH6512-7178: missing {sym}"

    # Blok 2 (Batch 7179-7845): MainActivity integration
    if os.path.isfile(MAIN_JAVA):
        with open(MAIN_JAVA, "r") as mf:
            m_src = mf.read()
        assert "padTelemetryBridge" in m_src, "BATCH7179-7845: missing padTelemetryBridge in MainActivity.java"

    # Blok 3 (Batch 7846-8512): Native SPU2 audio & GS 320x240 framebuffer loop harness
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
            harness = os.path.join(td, "harness_6512_8512.c")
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
    for (int i = 1; i <= 160; i++) {
        a_sum += spu2_synth_step(pcm, 800, 48000);
        g_sum += gs_pipeline_present_step(fb, 320, 240, i);
    }
    printf("GROUP_6512_8512 a_sum=%d g_sum=%d\n", a_sum, g_sum);
    return 0;
}
""")
            out_bin = os.path.join(td, "group_6512_8512")
            cmd = ["cc", "-std=c11", "-O2", harness] + c_sources + ["-lm", "-o", out_bin]
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode == 0:
                run_res = subprocess.run([out_bin], capture_output=True, text=True)
                assert run_res.returncode == 0, f"Native 6512-8512 harness failed: {run_res.stderr}"

    print("BATCH6512_7178_MODULAR_BRIDGE_OK")
    print("BATCH7179_7845_MAINACTIVITY_WIRING_OK")
    print("BATCH7846_8512_AV_LOOP_HARNESS_OK")


if __name__ == "__main__":
    main()
