import ctypes
import os
import subprocess
import tempfile

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libbatch17_test.so")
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
            os.path.join(root_dir, "runtime/src/spu2_sync.c"),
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
            ("_pad0", ctypes.c_uint32),
            ("cdvd_requests", ctypes.c_uint64),
            ("pad_polls", ctypes.c_uint64),
            ("unhandled_rpcs", ctypes.c_uint64),
            ("pad_buttons", ctypes.c_uint16),
            ("_pad1", ctypes.c_uint16 * 3),
        ]

    lib.iop_rpc_reset.argtypes = [ctypes.POINTER(IopRpcState)]
    lib.iop_rpc_set_buttons.argtypes = [ctypes.POINTER(IopRpcState), ctypes.c_uint16]

    rpc = IopRpcState()
    lib.iop_rpc_reset(ctypes.byref(rpc))
    assert rpc.pad_buttons == 0xFFFF
    lib.iop_rpc_set_buttons(ctypes.byref(rpc), 0xBFFF)
    assert rpc.pad_buttons == 0xBFFF
    print("BATCH17_PAD_TELEMETRY_TEST_OK")
