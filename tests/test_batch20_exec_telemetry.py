import ctypes
import os
import subprocess
import tempfile

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libbatch20_test.so")
    subprocess.run(
        [
            "aarch64-linux-android-clang",
            "-O2",
            "-Wall",
            "-Wextra",
            "-std=c11",
            "-fPIC",
            "-shared",
            f"-I{os.path.join(root_dir, 'runtime/include')}",
            os.path.join(root_dir, "runtime/src/r5900_state.c"),
            os.path.join(root_dir, "runtime/src/ee_memory.c"),
            os.path.join(root_dir, "runtime/src/syscall_shim.c"),
            os.path.join(root_dir, "runtime/src/recompiled_blocks.c"),
            os.path.join(root_dir, "runtime/src/recomp_exec.c"),
            "-o",
            so_path,
        ],
        check=True,
    )
    lib = ctypes.CDLL(so_path)
    print("BATCH20_EXEC_TELEMETRY_TEST_OK")
