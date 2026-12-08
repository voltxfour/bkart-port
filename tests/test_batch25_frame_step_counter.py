import ctypes
import os
import subprocess
import tempfile

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libbatch25_test.so")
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
            os.path.join(root_dir, "runtime/src/spu2_sync.c"),
            os.path.join(root_dir, "runtime/src/gs_fb.c"),
            os.path.join(root_dir, "runtime/src/gs_pipeline.c"),
            "-o",
            so_path,
        ],
        check=True,
    )
    lib = ctypes.CDLL(so_path)

    class Spu2SyncState(ctypes.Structure):
        _fields_ = [
            ("frame_ticks", ctypes.c_uint64),
            ("audio_samples_queued", ctypes.c_uint64),
            ("sample_rate", ctypes.c_uint32),
            ("target_fps", ctypes.c_uint32),
            ("max_steps_override", ctypes.c_uint32),
            ("_pad", ctypes.c_uint32),
        ]

    lib.spu2_sync_reset.argtypes = [ctypes.POINTER(Spu2SyncState), ctypes.c_uint32, ctypes.c_uint32]
    lib.spu2_sync_step_frame.argtypes = [ctypes.POINTER(Spu2SyncState)]

    s = Spu2SyncState()
    lib.spu2_sync_reset(ctypes.byref(s), 60, 48000)
    for _ in range(3):
        lib.spu2_sync_step_frame(ctypes.byref(s))
    assert s.frame_ticks == 3
    assert s.audio_samples_queued == 2400
    print("BATCH25_FRAME_STEP_COUNTER_TEST_OK")
