import ctypes
import os
import struct
import subprocess
import tempfile

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libcdvd_test.so")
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
        ]

    lib.cdvd_open.argtypes = [ctypes.POINTER(CdvdDisc), ctypes.c_char_p]
    lib.cdvd_open.restype = ctypes.c_int
    lib.cdvd_close.argtypes = [ctypes.POINTER(CdvdDisc)]
    lib.cdvd_read_sectors.argtypes = [ctypes.POINTER(CdvdDisc), ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p]
    lib.cdvd_read_sectors.restype = ctypes.c_int
    lib.cdvd_find_root_entry.argtypes = [
        ctypes.POINTER(CdvdDisc),
        ctypes.c_char_p,
        ctypes.POINTER(ctypes.c_uint32),
        ctypes.POINTER(ctypes.c_uint32),
    ]
    lib.cdvd_find_root_entry.restype = ctypes.c_int

    sector = 2048
    img = bytearray(sector * 20)

    # Root dir at LSN 17 (1 sector)
    root_dir_buf = bytearray(sector)
    # '.' entry
    dot_rec = bytearray(34)
    dot_rec[0] = 34
    dot_rec[2:6] = struct.pack("<I", 17)
    dot_rec[6:10] = struct.pack(">I", 17)
    dot_rec[10:14] = struct.pack("<I", sector)
    dot_rec[14:18] = struct.pack(">I", sector)
    dot_rec[25] = 2
    dot_rec[28:32] = struct.pack("<HH", 1, 1)
    dot_rec[32] = 1
    dot_rec[33] = 0x00
    root_dir_buf[0:34] = dot_rec

    # 'SYSTEM.CNF;1' at LSN 18, size 26
    payload = b"BOOT2 = cdrom0:\\TEST;1\n"
    img[18 * sector : 18 * sector + len(payload)] = payload
    name_b = b"SYSTEM.CNF;1"
    rec_len = 33 + len(name_b)
    if rec_len % 2 == 1:
        rec_len += 1
    file_rec = bytearray(rec_len)
    file_rec[0] = rec_len
    file_rec[2:6] = struct.pack("<I", 18)
    file_rec[6:10] = struct.pack(">I", 18)
    file_rec[10:14] = struct.pack("<I", len(payload))
    file_rec[14:18] = struct.pack(">I", len(payload))
    file_rec[25] = 0
    file_rec[28:32] = struct.pack("<HH", 1, 1)
    file_rec[32] = len(name_b)
    file_rec[33 : 33 + len(name_b)] = name_b
    root_dir_buf[34 : 34 + rec_len] = file_rec
    img[17 * sector : 18 * sector] = root_dir_buf

    # PVD at LSN 16
    pvd = bytearray(sector)
    pvd[0] = 1
    pvd[1:6] = b"CD001"
    pvd[6] = 1
    pvd[156 : 156 + 34] = dot_rec
    img[16 * sector : 17 * sector] = pvd

    iso_path = os.path.join(td, "sample.iso")
    with open(iso_path, "wb") as f:
        f.write(img)

    disc = CdvdDisc()
    assert lib.cdvd_open(ctypes.byref(disc), iso_path.encode()) == 0
    lsn = ctypes.c_uint32(0)
    sz = ctypes.c_uint32(0)
    assert lib.cdvd_find_root_entry(ctypes.byref(disc), b"SYSTEM.CNF", ctypes.byref(lsn), ctypes.byref(sz)) == 0
    assert lsn.value == 18 and sz.value == len(payload)

    out_buf = (ctypes.c_uint8 * sector)()
    assert lib.cdvd_read_sectors(ctypes.byref(disc), lsn.value, 1, out_buf) == 0
    assert bytes(out_buf[: len(payload)]) == payload
    lib.cdvd_close(ctypes.byref(disc))
    print("CDVD_IO_TEST_OK")
