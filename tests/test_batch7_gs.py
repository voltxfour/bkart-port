import ctypes
import os
import subprocess
import tempfile

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libbatch7_test.so")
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
            ("width", ctypes.c_uint32),
            ("height", ctypes.c_uint32),
            ("pixels", ctypes.POINTER(ctypes.c_uint32)),
            ("frames_drawn", ctypes.c_uint64),
            ("last_clear_rgba", ctypes.c_uint32),
            ("_pad", ctypes.c_uint32),
        ]

    class GsCmd(ctypes.Structure):
        _fields_ = [
            ("type", ctypes.c_uint32),
            ("x", ctypes.c_uint32),
            ("y", ctypes.c_uint32),
            ("w", ctypes.c_uint32),
            ("h", ctypes.c_uint32),
            ("color_rgba", ctypes.c_uint32),
        ]

    class GsPipelineState(ctypes.Structure):
        _fields_ = [
            ("packets_processed", ctypes.c_uint64),
            ("draw_calls", ctypes.c_uint64),
            ("primitives_drawn", ctypes.c_uint64),
            ("last_cmd_type", ctypes.c_uint32),
            ("_pad", ctypes.c_uint32),
        ]

    lib.gs_fb_init.argtypes = [ctypes.POINTER(GsFb), ctypes.c_uint32, ctypes.c_uint32]
    lib.gs_fb_init.restype = ctypes.c_int
    lib.gs_fb_free.argtypes = [ctypes.POINTER(GsFb)]
    lib.gs_pipeline_reset.argtypes = [ctypes.POINTER(GsPipelineState)]
    lib.gs_pipeline_submit.argtypes = [
        ctypes.POINTER(GsPipelineState),
        ctypes.POINTER(GsFb),
        ctypes.POINTER(GsCmd),
    ]
    lib.gs_pipeline_submit.restype = ctypes.c_int

    fb = GsFb()
    pipe = GsPipelineState()
    assert lib.gs_fb_init(ctypes.byref(fb), 64, 64) == 0
    lib.gs_pipeline_reset(ctypes.byref(pipe))

    c1 = GsCmd(1, 0, 0, 64, 64, 0xFF000000)
    c2 = GsCmd(2, 4, 4, 8, 8, 0xFFABCDEF)
    assert lib.gs_pipeline_submit(ctypes.byref(pipe), ctypes.byref(fb), ctypes.byref(c1)) == 0
    assert lib.gs_pipeline_submit(ctypes.byref(pipe), ctypes.byref(fb), ctypes.byref(c2)) == 0
    assert pipe.packets_processed == 2
    assert pipe.draw_calls == 2
    assert pipe.primitives_drawn == 2
    assert fb.pixels[5 * 64 + 5] == 0xFFABCDEF
    lib.gs_fb_free(ctypes.byref(fb))
    print("BATCH7_GS_TEST_OK")
