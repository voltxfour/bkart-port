import struct
from pathlib import Path

data = Path("recomp_work/elf/SLES_513.02").read_bytes()
seg_off = 0x80
seg_vaddr = 0x00100000
seg_size = 0x0177500
seg = data[seg_off:seg_off + seg_size]

# Hitung sebaran jr $ra (0x03e00008) dan jal (op=3) per blok 64 KB
block_sz = 0x10000
print("Code density per 64KB block (jr_ra, jal):")
first_code_va = None
for b_off in range(0, seg_size, block_sz):
    chunk = seg[b_off:b_off + block_sz]
    jr_ra = 0
    jal = 0
    for i in range(0, len(chunk) - 3, 4):
        w = struct.unpack_from("<I", chunk, i)[0]
        if w == 0x03e00008:
            jr_ra += 1
        elif ((w >> 26) & 0x3F) == 3:
            jal += 1
    if jr_ra > 0 or jal > 10:
        va = seg_vaddr + b_off
        if first_code_va is None and jr_ra > 5 and jal > 20:
            first_code_va = va
        print(f"  0x{va:08x}..0x{va + len(chunk):08x}: jr_ra={jr_ra:4d}, jal={jal:4d}")

# Cari string 'cdrom0:' dan 'sceGsResetGraph' atau 'main'
for needle in [b"cdrom0:", b"sceGsResetGraph", b"sceSifInitRpc", b"main"]:
    idx = seg.find(needle)
    while idx != -1:
        va = seg_vaddr + idx
        print(f"Found {needle!r} at vaddr=0x{va:08x} (off=0x{seg_off + idx:x})")
        idx = seg.find(needle, idx + 1)
