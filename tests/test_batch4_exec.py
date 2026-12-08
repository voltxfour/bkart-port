import ctypes
import os
import subprocess
import tempfile

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libbatch4_test.so")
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

    class R5900State(ctypes.Structure):
        _fields_ = [
            ("gpr", ctypes.c_uint64 * 32),
            ("hi", ctypes.c_uint64),
            ("lo", ctypes.c_uint64),
            ("fpr", ctypes.c_float * 32),
            ("pc", ctypes.c_uint32),
            ("branch_target", ctypes.c_uint32),
            ("pending_branch", ctypes.c_uint8),
            ("_pad0", ctypes.c_uint8 * 7),
            ("unverified_traps", ctypes.c_uint64),
            ("syscall_count", ctypes.c_uint64),
            ("last_syscall", ctypes.c_uint64),
            ("known_syscalls", ctypes.c_uint64),
            ("unknown_syscalls", ctypes.c_uint64),
        ]

    class EeMem(ctypes.Structure):
        _fields_ = [
            ("ram", ctypes.POINTER(ctypes.c_uint8)),
            ("size", ctypes.c_size_t),
            ("scratchpad", ctypes.c_uint8 * (16 * 1024)),
        ]

    class RecompExecResult(ctypes.Structure):
        _fields_ = [
            ("entry_pc", ctypes.c_uint32),
            ("final_pc", ctypes.c_uint32),
            ("executed_blocks", ctypes.c_uint32),
            ("executed_steps", ctypes.c_uint32),
            ("matched_recompiled_block", ctypes.c_int),
        ]

    lib.r5900_state_reset.argtypes = [ctypes.POINTER(R5900State), ctypes.c_uint32]
    lib.ee_mem_init.argtypes = [ctypes.POINTER(EeMem), ctypes.c_size_t]
    lib.ee_mem_init.restype = ctypes.c_int
    lib.ee_mem_free.argtypes = [ctypes.POINTER(EeMem)]
    lib.ee_mem_write32.argtypes = [ctypes.POINTER(EeMem), ctypes.c_uint32, ctypes.c_uint32]
    lib.recomp_run_program.argtypes = [
        ctypes.POINTER(R5900State),
        ctypes.POINTER(EeMem),
        ctypes.c_uint32,
        ctypes.c_uint32,
        ctypes.POINTER(RecompExecResult),
    ]
    lib.recomp_run_program.restype = ctypes.c_int

    st = R5900State()
    mem = EeMem()
    res = RecompExecResult()
    assert lib.ee_mem_init(ctypes.byref(mem), 32 * 1024 * 1024) == 0
    lib.r5900_state_reset(ctypes.byref(st), 0x00120000)

    base = 0x00120000
    lib.ee_mem_write32(ctypes.byref(mem), base + 0, 0x24020007)
    lib.ee_mem_write32(ctypes.byref(mem), base + 4, 0x2403003C)
    lib.ee_mem_write32(ctypes.byref(mem), base + 8, 0x0000000C)

    assert lib.recomp_run_program(ctypes.byref(st), ctypes.byref(mem), base, 4, ctypes.byref(res)) == 0
    assert res.executed_steps == 4
    assert st.syscall_count >= 1, f"syscall_count={st.syscall_count}"
    assert st.last_syscall == 60, f"last_syscall={st.last_syscall}"
    lib.ee_mem_free(ctypes.byref(mem))
    print("BATCH4_EXEC_TEST_OK")
