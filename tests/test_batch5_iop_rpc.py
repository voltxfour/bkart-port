import ctypes
import os
import subprocess
import tempfile

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libbatch5_test.so")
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
        ]

    lib.iop_rpc_reset.argtypes = [ctypes.POINTER(IopRpcState)]
    lib.iop_rpc_dispatch.argtypes = [
        ctypes.POINTER(IopRpcState),
        ctypes.c_uint32,
        ctypes.c_void_p,
        ctypes.c_uint32,
        ctypes.c_void_p,
        ctypes.c_uint32,
    ]
    lib.iop_rpc_dispatch.restype = ctypes.c_int

    rpc = IopRpcState()
    lib.iop_rpc_reset(ctypes.byref(rpc))

    pad_out = ctypes.c_uint32(0)
    assert lib.iop_rpc_dispatch(ctypes.byref(rpc), 0x80000100, None, 0, ctypes.byref(pad_out), 4) == 0
    assert pad_out.value == 0xFFFF

    cdvd_out = ctypes.c_uint32(0)
    assert lib.iop_rpc_dispatch(ctypes.byref(rpc), 0x80000592, None, 0, ctypes.byref(cdvd_out), 4) == 0
    assert cdvd_out.value == 1

    assert rpc.rpc_calls == 2
    assert rpc.pad_polls == 1
    assert rpc.cdvd_requests == 1
    print("BATCH5_IOP_RPC_TEST_OK")
