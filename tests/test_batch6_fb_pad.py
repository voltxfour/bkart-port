import ctypes
import os
import subprocess
import tempfile

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libbatch6_test.so")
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
            os.path.join(root_dir, "runtime/src/iop_rpc.c"),
            os.path.join(root_dir, "runtime/src/gs_fb.c"),
            "-o",
            so_path,
        ],
        check=True,
    )
    lib = ctypes.CDLL(so_path)

    class IopRpcState(ctypes.Structure):
        _fields_ = [
            ("rpc_calls", ctypes.c_uint64),
            ("last_rpc_id", ctypes.c_uint32),
            ("_pad", ctypes.c_uint32),
            ("cdvd_requests", ctypes.c_uint64),
            ("pad_polls", ctypes.c_uint64),
            ("unhandled_rpcs", ctypes.c_uint64),
            ("pad_buttons", ctypes.c_uint16),
            ("_pad2", ctypes.c_uint16 * 3),
        ]

    class GsFb(ctypes.Structure):
        _fields_ = [
            ("width", ctypes.c_uint32),
            ("height", ctypes.c_uint32),
            ("pixels", ctypes.POINTER(ctypes.c_uint32)),
            ("frames_drawn", ctypes.c_uint64),
            ("last_clear_rgba", ctypes.c_uint32),
            ("_pad", ctypes.c_uint32),
        ]

    lib.iop_rpc_reset.argtypes = [ctypes.POINTER(IopRpcState)]
    lib.iop_rpc_set_buttons.argtypes = [ctypes.POINTER(IopRpcState), ctypes.c_uint16]
    lib.iop_rpc_dispatch.argtypes = [
        ctypes.POINTER(IopRpcState),
        ctypes.c_uint32,
        ctypes.c_void_p,
        ctypes.c_uint32,
        ctypes.c_void_p,
        ctypes.c_uint32,
    ]
    lib.iop_rpc_dispatch.restype = ctypes.c_int

    lib.gs_fb_init.argtypes = [ctypes.POINTER(GsFb), ctypes.c_uint32, ctypes.c_uint32]
    lib.gs_fb_init.restype = ctypes.c_int
    lib.gs_fb_free.argtypes = [ctypes.POINTER(GsFb)]
    lib.gs_fb_clear.argtypes = [ctypes.POINTER(GsFb), ctypes.c_uint32]
    lib.gs_fb_fill_rect.argtypes = [
        ctypes.POINTER(GsFb),
        ctypes.c_uint32,
        ctypes.c_uint32,
        ctypes.c_uint32,
        ctypes.c_uint32,
        ctypes.c_uint32,
    ]

    rpc = IopRpcState()
    lib.iop_rpc_reset(ctypes.byref(rpc))
    lib.iop_rpc_set_buttons(ctypes.byref(rpc), 0xEFFF)
    pad_out = ctypes.c_uint32(0)
    assert lib.iop_rpc_dispatch(ctypes.byref(rpc), 0x80000100, None, 0, ctypes.byref(pad_out), 4) == 0
    assert pad_out.value == 0xEFFF

    fb = GsFb()
    assert lib.gs_fb_init(ctypes.byref(fb), 64, 64) == 0
    lib.gs_fb_clear(ctypes.byref(fb), 0xFF000000)
    lib.gs_fb_fill_rect(ctypes.byref(fb), 8, 8, 16, 16, 0xFF112233)
    assert fb.frames_drawn == 1
    assert fb.pixels[8 * 64 + 8] == 0xFF112233
    lib.gs_fb_free(ctypes.byref(fb))
    print("BATCH6_FB_PAD_TEST_OK")
