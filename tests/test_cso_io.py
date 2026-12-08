import ctypes
import os
import struct
import subprocess
import tempfile
import zlib

root_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
with tempfile.TemporaryDirectory() as td:
    so_path = os.path.join(td, "libcso_test.so")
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
            f"-I{os.environ.get('PREFIX', '/data/data/com.termux/files/usr')}/include",
            os.path.join(root_dir, "runtime/src/cdvd_io.c"),
            f"-L{os.environ.get('PREFIX', '/data/data/com.termux/files/usr')}/lib",
            "-lz",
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
            ("is_cso", ctypes.c_int),
            ("cso_block_size", ctypes.c_uint32),
            ("cso_align", ctypes.c_uint8),
            ("cso_index", ctypes.POINTER(ctypes.c_uint32)),
            ("cso_index_count", ctypes.c_size_t),
        ]

    lib.cdvd_open.argtypes = [ctypes.POINTER(CdvdDisc), ctypes.c_char_p]
    lib.cdvd_open.restype = ctypes.c_int
    lib.cdvd_close.argtypes = [ctypes.POINTER(CdvdDisc)]
    lib.cdvd_read_file_at_offset.argtypes = [
        ctypes.POINTER(CdvdDisc),
        ctypes.c_char_p,
        ctypes.c_uint32,
        ctypes.POINTER(ctypes.c_uint8),
        ctypes.c_size_t,
    ]
    lib.cdvd_read_file_at_offset.restype = ctypes.c_int

    sector = 2048
    iso_img = bytearray(sector * 19)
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

    msg = b"BOOT2 = cdrom0:\\SLUS_210.51;1\n"
    iso_img[18 * sector : 18 * sector + len(msg)] = msg

    root_buf = bytearray(sector)
    root_buf[0:34] = dot
    name_b = b"SYSTEM.CNF;1"
    rec_len = 33 + len(name_b)
    if rec_len % 2 == 1:
        rec_len += 1
    rec = bytearray(rec_len)
    rec[0] = rec_len
    rec[2:6] = struct.pack("<I", 18)
    rec[6:10] = struct.pack(">I", 18)
    rec[10:14] = struct.pack("<I", len(msg))
    rec[14:18] = struct.pack(">I", len(msg))
    rec[25] = 0
    rec[28:32] = struct.pack("<HH", 1, 1)
    rec[32] = len(name_b)
    rec[33 : 33 + len(name_b)] = name_b
    root_buf[34 : 34 + rec_len] = rec
    iso_img[17 * sector : 18 * sector] = root_buf

    pvd = bytearray(sector)
    pvd[0] = 1
    pvd[1:6] = b"CD001"
    pvd[6] = 1
    pvd[156 : 156 + 34] = dot
    iso_img[16 * sector : 17 * sector] = pvd

    # Kemas menjadi CSO (block_size = 2048, align = 0)
    block_size = 2048
    num_blocks = len(iso_img) // block_size
    hdr = struct.pack("<4sIQIB3x", b"CISO", 24, len(iso_img), block_size, 0)
    idx = []
    comp_blobs = []

    def raw_deflate(data: bytes) -> bytes:
        comp = zlib.compressobj(level=6, wbits=-15)
        return comp.compress(data) + comp.flush()

    cur_off = 24 + (num_blocks + 1) * 4
    for b in range(num_blocks):
        raw_b = bytes(iso_img[b * block_size : (b + 1) * block_size])
        c_b = raw_deflate(raw_b)
        idx.append(cur_off)
        comp_blobs.append(c_b)
        cur_off += len(c_b)
    idx.append(cur_off)

    cso_path = os.path.join(td, "sample.cso")
    with open(cso_path, "wb") as f:
        f.write(hdr)
        f.write(struct.pack(f"<{len(idx)}I", *idx))
        for cb in comp_blobs:
            f.write(cb)

    d = CdvdDisc()
    assert lib.cdvd_open(ctypes.byref(d), cso_path.encode()) == 0
    assert d.is_cso == 1
    out_buf = (ctypes.c_uint8 * 10)()
    assert lib.cdvd_read_file_at_offset(ctypes.byref(d), b"SYSTEM.CNF", 8, out_buf, 10) == 0
    assert bytes(out_buf) == b"cdrom0:\\SL"
    lib.cdvd_close(ctypes.byref(d))
    print("CSO_IO_TEST_OK")
