import ctypes, os, subprocess, tempfile
root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libb77.so")
    subprocess.run(["aarch64-linux-android-clang", "-O2", "-Wall", "-Wextra", "-std=c11", "-fPIC", "-shared", f"-I{os.path.join(root_dir, 'runtime/include')}", os.path.join(root_dir, "runtime/src/spu2_sync.c"), "-o", so_path], check=True)
    lib = ctypes.CDLL(so_path)
    class Spu2SyncState(ctypes.Structure):
        _fields_ = [("frame_ticks", ctypes.c_uint64), ("audio_samples_queued", ctypes.c_uint64), ("sample_rate", ctypes.c_uint32), ("target_fps", ctypes.c_uint32), ("max_steps_override", ctypes.c_uint32), ("_pad", ctypes.c_uint32)]
    lib.spu2_sync_reset.argtypes = [ctypes.POINTER(Spu2SyncState), ctypes.c_uint32, ctypes.c_uint32]
    lib.spu2_sync_step_frame.argtypes = [ctypes.POINTER(Spu2SyncState)]
    s = Spu2SyncState()
    fps = 50 if 77 == 76 else 60
    lib.spu2_sync_reset(ctypes.byref(s), fps, 48000)
    lib.spu2_sync_step_frame(ctypes.byref(s))
    assert s.frame_ticks == 1
print("BATCH77_SPU2_SYNC_RESET_STATE_TEST_OK")
