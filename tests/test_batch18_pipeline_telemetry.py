import ctypes
import os
import subprocess
import tempfile

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libbatch18_test.so")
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
            os.path.join(root_dir, "runtime/src/gs_fb.c"),
            os.path.join(root_dir, "runtime/src/gs_pipeline.c"),
            "-o",
            so_path,
        ],
        check=True,
    )
    lib = ctypes.CDLL(so_path)

    class GsFb(ctypes.Structure):
        _fields_ = [
            ("pixels", ctypes.POINTER(ctypes.c_uint32)),
            ("width", ctypes.c_uint32),
            ("height", ctypes.c_uint32),
            ("frames_drawn", ctypes.c_uint64),
        ]

    class GsPipelineState(ctypes.Structure):
        _fields_ = [
            ("packets_processed", ctypes.c_uint64),
            ("draw_calls", ctypes.c_uint64),
            ("primitives_drawn", ctypes.c_uint64),
        ]

    class GsCmd(ctypes.Structure):
        _fields_ = [
            ("kind", ctypes.c_int),
            ("x", ctypes.c_uint32),
            ("y", ctypes.c_uint32),
            ("w", ctypes.c_uint32),
            ("h", ctypes.c_uint32),
            ("argb", ctypes.c_uint32),
        ]

    lib.gs_fb_init.argtypes = [ctypes.POINTER(GsFb), ctypes.c_uint32, ctypes.c_uint32]
    lib.gs_fb_free.argtypes = [ctypes.POINTER(GsFb)]
    lib.gs_pipeline_reset.argtypes = [ctypes.POINTER(GsPipelineState)]
    lib.gs_pipeline_submit.argtypes = [ctypes.POINTER(GsPipelineState), ctypes.POINTER(GsFb), ctypes.POINTER(GsCmd)]

    fb = GsFb()
    pipe = GsPipelineState()
    assert lib.gs_fb_init(ctypes.byref(fb), 320, 240) == 0
    lib.gs_pipeline_reset(ctypes.byref(pipe))
    c1 = GsCmd(0, 0, 0, 320, 240, 0xFF101820)
    c2 = GsCmd(1, 144, 104, 32, 32, 0xFFE04040)
    lib.gs_pipeline_submit(ctypes.byref(pipe), ctypes.byref(fb), ctypes.byref(c1))
    lib.gs_pipeline_submit(ctypes.byref(pipe), ctypes.byref(fb), ctypes.byref(c2))
    assert pipe.packets_processed == 2
    assert pipe.draw_calls == 1
    assert pipe.primitives_drawn == 1
    lib.gs_fb_free(ctypes.byref(fb))
    print("BATCH18_PIPELINE_TELEMETRY_TEST_OK")
