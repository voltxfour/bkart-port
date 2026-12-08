import ctypes
import os
import subprocess
import tempfile

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libbatch9_test.so")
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
            os.path.join(root_dir, "runtime/src/gs_pipeline.c"),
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
    lib.gs_pipeline_reset.argtypes = [ctypes.POINTER(GsPipelineState)]
    lib.gs_pipeline_submit.argtypes = [
        ctypes.POINTER(GsPipelineState),
        ctypes.POINTER(GsFb),
        ctypes.POINTER(GsCmd),
    ]
    lib.gs_pipeline_submit.restype = ctypes.c_int

    rpc = IopRpcState()
    lib.iop_rpc_reset(ctypes.byref(rpc))
    lib.iop_rpc_set_buttons(ctypes.byref(rpc), 0xBFFF)
    pad_out = ctypes.c_uint32(0)
    assert lib.iop_rpc_dispatch(ctypes.byref(rpc), 0x80000100, None, 0, ctypes.byref(pad_out), 4) == 0
    assert pad_out.value == 0xBFFF

    fb = GsFb()
    pipe = GsPipelineState()
    assert lib.gs_fb_init(ctypes.byref(fb), 320, 240) == 0
    lib.gs_pipeline_reset(ctypes.byref(pipe))
    c_clear = GsCmd(1, 0, 0, 320, 240, 0xFF101820)
    c_player = GsCmd(2, 144, 104, 32, 32, 0xFF40E060)
    assert lib.gs_pipeline_submit(ctypes.byref(pipe), ctypes.byref(fb), ctypes.byref(c_clear)) == 0
    assert lib.gs_pipeline_submit(ctypes.byref(pipe), ctypes.byref(fb), ctypes.byref(c_player)) == 0
    assert fb.pixels[104 * 320 + 144] == 0xFF40E060
    lib.gs_fb_free(ctypes.byref(fb))
    print("BATCH9_PREVIEW_PAD_TEST_OK")
