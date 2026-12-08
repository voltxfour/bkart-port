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
