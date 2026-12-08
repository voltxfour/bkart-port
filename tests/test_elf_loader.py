import ctypes
import os
import struct
import subprocess
import tempfile

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libelf_loader_test.so")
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
            os.path.join(root_dir, "runtime/src/cdvd_io.c"),
            f"-L/data/data/com.termux/files/usr/lib",
            "-Wl,-rpath,/data/data/com.termux/files/usr/lib",
            "-lz",
            os.path.join(root_dir, "runtime/src/ee_memory.c"),
            os.path.join(root_dir, "runtime/src/elf_loader.c"),
            "-o",
            so_path,
        ],
        check=True,
    )
    lib = ctypes.CDLL(so_path)

    class CdvdDisc(ctypes.Structure):
        _fields_ = [
            ("fp", ctypes.c_void_p),
            ("file_size", ctypes.c_uint64),
            ("sector_count", ctypes.c_uint32),
            ("raw_sector_size", ctypes.c_uint32),
            ("data_offset", ctypes.c_uint32),
        ]

    class EeMem(ctypes.Structure):
        _fields_ = [
            ("ram", ctypes.POINTER(ctypes.c_uint8)),
            ("size", ctypes.c_size_t),
            ("scratchpad", ctypes.c_uint8 * (16 * 1024)),
        ]

    class ElfLoadInfo(ctypes.Structure):
        _fields_ = [
            ("entry_addr", ctypes.c_uint32),
            ("program_headers", ctypes.c_uint32),
            ("loaded_segments", ctypes.c_uint32),
            ("total_loaded_bytes", ctypes.c_uint32),
        ]

    lib.cdvd_open.argtypes = [ctypes.POINTER(CdvdDisc), ctypes.c_char_p]
    lib.cdvd_open.restype = ctypes.c_int
    lib.cdvd_close.argtypes = [ctypes.POINTER(CdvdDisc)]
    lib.ee_mem_init.argtypes = [ctypes.POINTER(EeMem), ctypes.c_size_t]
    lib.ee_mem_init.restype = ctypes.c_int
    lib.ee_mem_free.argtypes = [ctypes.POINTER(EeMem)]
    lib.ee_mem_read32.argtypes = [ctypes.POINTER(EeMem), ctypes.c_uint32]
    lib.ee_mem_read32.restype = ctypes.c_uint32
    lib.elf_load_from_disc.argtypes = [
        ctypes.POINTER(CdvdDisc),
        ctypes.c_char_p,
        ctypes.POINTER(EeMem),
        ctypes.POINTER(ElfLoadInfo),
    ]
    lib.elf_load_from_disc.restype = ctypes.c_int

    sector = 2048
    img = bytearray(sector * 24)

    # Buat ELF32 kecil di LSN 18 dengan 1 segmen PT_LOAD pada vaddr 0x00100000
    ehdr_size = 52
    phdr_size = 32
    seg_off = ehdr_size + phdr_size
    code_word = 0x2402002A  # addiu $v0, $zero, 42
    seg_bytes = struct.pack("<I", code_word)

    ehdr = bytearray(ehdr_size)
    ehdr[0:4] = b"\x7fELF"
    ehdr[4] = 1  # ELFCLASS32
    ehdr[5] = 1  # ELFDATA2LSB
    ehdr[6] = 1
    struct.pack_into("<HHIIIIIHHHHHH", ehdr, 16, 2, 8, 1, 0x00100000, ehdr_size, 0, 0, ehdr_size, phdr_size, 1, 0, 0, 0)

    phdr = struct.pack("<IIIIIIII", 1, seg_off, 0x00100000, 0x00100000, len(seg_bytes), 16, 5, 16)
    elf_blob = bytes(ehdr) + phdr + seg_bytes
    img[18 * sector : 18 * sector + len(elf_blob)] = elf_blob

    # Root dir at LSN 17
    root_buf = bytearray(sector)
    dot = bytearray(34)
    dot[0] = 34
    dot[2:6] = struct.pack("<I", 17)
    dot[6:10] = struct.pack(">I", 17)
    dot[10:14] = struct.pack("<I", sector)
    dot[14:18] = struct.pack(">I", sector)
    dot[25] = 2
    dot[28:32] = struct.pack("<HH", 1, 1)
    dot[32] = 1
    dot[33] = 0x00
    root_buf[0:34] = dot

    name_b = b"BOOT.ELF;1"
    rec_len = 33 + len(name_b)
    if rec_len % 2 == 1:
        rec_len += 1
    rec = bytearray(rec_len)
    rec[0] = rec_len
    rec[2:6] = struct.pack("<I", 18)
    rec[6:10] = struct.pack(">I", 18)
    rec[10:14] = struct.pack("<I", len(elf_blob))
    rec[14:18] = struct.pack(">I", len(elf_blob))
    rec[25] = 0
    rec[28:32] = struct.pack("<HH", 1, 1)
    rec[32] = len(name_b)
    rec[33 : 33 + len(name_b)] = name_b
    root_buf[34 : 34 + rec_len] = rec
    img[17 * sector : 18 * sector] = root_buf

    # PVD at LSN 16
    pvd = bytearray(sector)
    pvd[0] = 1
    pvd[1:6] = b"CD001"
    pvd[6] = 1
    pvd[156 : 156 + 34] = dot
    img[16 * sector : 17 * sector] = pvd

    iso_path = os.path.join(td, "elf_boot.iso")
    with open(iso_path, "wb") as f:
        f.write(img)

    disc = CdvdDisc()
    mem = EeMem()
    info = ElfLoadInfo()
    assert lib.cdvd_open(ctypes.byref(disc), iso_path.encode()) == 0
    assert lib.ee_mem_init(ctypes.byref(mem), 32 * 1024 * 1024) == 0
    assert lib.elf_load_from_disc(ctypes.byref(disc), b"BOOT.ELF", ctypes.byref(mem), ctypes.byref(info)) == 0
    assert info.entry_addr == 0x00100000
    assert info.loaded_segments == 1
    assert lib.ee_mem_read32(ctypes.byref(mem), 0x00100000) == code_word
    lib.ee_mem_free(ctypes.byref(mem))
    lib.cdvd_close(ctypes.byref(disc))
    print("ELF_LOADER_TEST_OK")
