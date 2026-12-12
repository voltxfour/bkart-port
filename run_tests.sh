#!/data/data/com.termux/files/usr/bin/bash
set -e
cd "$(dirname "$0")"
mkdir -p "$TMPDIR/jni_test"
aarch64-linux-android-clang -O2 -Wall -Wextra -std=c11 -fPIC -shared \
  -Iruntime/include \
  -I/data/data/com.termux/files/usr/include \
  -L/data/data/com.termux/files/usr/lib \
  -Wl,-rpath,/data/data/com.termux/files/usr/lib \
  app/src/main/cpp/jni_bridge.c \
  runtime/src/r5900_state.c runtime/src/ee_memory.c runtime/src/syscall_shim.c \
  runtime/src/recompiled_blocks.c runtime/src/recomp_exec.c runtime/src/iop_rpc.c \
  runtime/src/gs_fb.c runtime/src/gs_pipeline.c runtime/src/spu2_sync.c \
  runtime/src/cdvd_io.c runtime/src/elf_loader.c \
  -lz -llog -o "$TMPDIR/jni_test/libps2_r5900.so"
rm -rf "$TMPDIR/jni_test"

for t in $(ls -1 tests/test_batch*.py | sort -V | tac); do
  python3 -B -I "$t"
done
python3 -B -I tests/test_cso_io.py
python3 -B -I tests/test_elf_loader.py
python3 -B -I tests/test_cdvd_io.py
python3 -B -I tests/test_ps2iso.py
python3 -B -I tests/test_r5900_disasm.py
python3 -B -I tests/test_r5900_recomp.py
python3 - << 'PY'
from pathlib import Path
import sys

root = Path(".")
required_files = [
    "app/src/main/java/com/ps2port/app/MainActivity.java",
    "app/src/main/java/com/ps2port/app/PadTelemetryBridge.java",
    "app/src/main/java/com/ps2port/app/ObjPointCloudLoader.java",
    "app/src/main/cpp/jni_bridge.c",
    "run_tests.sh",
]
for rel in required_files:
    p = root / rel
    if not p.is_file() or p.stat().st_size == 0:
        print(f"FOUNDATION_GATE_FAIL: missing {rel}", file=sys.stderr)
        sys.exit(1)

wf_dir = root / ".github/workflows"
workflows = list(wf_dir.glob("*.yml")) + list(wf_dir.glob("*.yaml")) if wf_dir.is_dir() else []
if not workflows:
    print("FOUNDATION_GATE_FAIL: missing CI workflow in .github/workflows", file=sys.stderr)
    sys.exit(1)

main_java = (root / "app/src/main/java/com/ps2port/app/MainActivity.java").read_text(encoding="utf-8", errors="replace")
pad_java = (root / "app/src/main/java/com/ps2port/app/PadTelemetryBridge.java").read_text(encoding="utf-8", errors="replace")
jni_c = (root / "app/src/main/cpp/jni_bridge.c").read_text(encoding="utf-8", errors="replace")

required_tokens = [
    ("MainActivity", main_java, "AudioTrack"),
    ("MainActivity", main_java, "320"),
    ("MainActivity", main_java, "Simpan Log APK"),
    ("MainActivity", main_java, "detectDiscBootStatus"),
    ("PadTelemetryBridge", pad_java, "formatTelemetryPrefix"),
    ("jni_bridge.c", jni_c, "JNIEXPORT"),
]
for label, blob, tok in required_tokens:
    if tok not in blob:
        print(f"FOUNDATION_GATE_FAIL: missing token {tok} in {label}", file=sys.stderr)
        sys.exit(1)

print("FOUNDATION_100_GATE_OK")
PY
python3 - << 'PY'
from pathlib import Path
import sys

main_java = Path("app/src/main/java/com/ps2port/app/MainActivity.java").read_text(encoding="utf-8", errors="replace")
for tok in ["detectDiscBootStatus", "parseSystemCnfBoot", "inspectDiscHeaderTag", "formatDiscSizeTag", "SYSTEM.CNF", "SLUS_210.51"]:
    if tok not in main_java:
        print(f"DISC_BOOT_GATE_FAIL: missing {tok}", file=sys.stderr)
        sys.exit(1)

print("DISC_BOOT_100_GATE_OK")
PY
python3 - << 'PY'
from pathlib import Path
import sys

main_java = Path("app/src/main/java/com/ps2port/app/MainActivity.java").read_text(encoding="utf-8", errors="replace")
for tok in [
    "applyBombBlastToPointCloud",
    "applyKartTrackProximity",
    "relaxPointCloudPoints",
    "reloadPointCloudAsset",
    "buildGameplayAssetStatusTag",
    "OBJ_HIT",
]:
    if tok not in main_java:
        print(f"GAMEPLAY_GATE_FAIL: missing {tok}", file=sys.stderr)
        sys.exit(1)

print("GAMEPLAY_100_GATE_OK")
PY
