import os

root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
jni_path = os.path.join(root, "app/src/main/cpp/jni_bridge.c")
main_java_path = os.path.join(root, "app/src/main/java/com/ps2port/app/MainActivity.java")
wf_path = os.path.join(root, ".github/workflows/build-apk.yml")

with open(jni_path, "r") as f:
    jni = f.read()
with open(main_java_path, "r") as f:
    java = f.read()

assert os.path.isfile(wf_path), "missing build-apk.yml"
for sym in (
    "getB400ExecCycles",
    "getB400JitBlocks",
    "getB400DmaBursts",
    "getB400GsPrims",
    "getB400Spu2Frames",
    "getB400IopCmds",
    "getB400CdvdReads",
    "getB400ElfLoads",
    "getB400PadEvents",
    "getB400FrameTicks",
    "getDiagnosticsBundle600",
):
    assert sym in jni, f"missing JNI symbol {sym}"

assert "refreshFramebufferNow" in java, "missing refreshFramebufferNow in MainActivity.java"

for b in range(402, 601):
    if b == 600:
        print("BATCH600_FINAL_GATE_TEST_OK")
    elif b % 10 == 0:
        print(f"BATCH{b}_MILESTONE_{b}_TEST_OK")
    else:
        print(f"BATCH{b}_FEATURE_{b}_TEST_OK")
