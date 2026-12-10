import struct
import re
from pathlib import Path

data = Path("recomp_work/elf/SLES_513.02").read_bytes()
seg_off = 0x80
seg_vaddr = 0x00100000
seg_size = 0x0177500
seg = data[seg_off:seg_off + seg_size]
code_end = min(seg_size, 0x00260000 - seg_vaddr)

# 1. Cari LUI dengan imm == 0x1200 (GS MMIO base)
gs_lui = []
for off in range(0, code_end, 4):
    va = seg_vaddr + off
    w = struct.unpack_from("<I", seg, off)[0]
    op = (w >> 26) & 0x3F
    rt = (w >> 16) & 0x1F
    uimm = w & 0xFFFF
    if op == 15 and uimm == 0x1200:
        gs_lui.append((va, rt))

print(f"Found {len(gs_lui)} LUI 0x1200 instructions:")
for va, rt in gs_lui[:25]:
    print(f"  0x{va:08x}: lui $r{rt}, 0x1200")

# 2. Cari string yang mengandung 'Gs', 'logo', 'disp', 'frame', 'pal', 'ntsc'
strings = re.findall(rb"[ -~]{4,}", seg)
hits = []
for s in strings:
    low = s.lower()
    if any(k in low for k in (b"scegs", b"logo", b"dispenv", b"drawenv", b"ntsc", b"pal")):
        idx = seg.find(s)
        va = seg_vaddr + idx
        hits.append((va, s.decode("ascii", "replace")))

print(f"\nFound {len(hits)} display/logo/GS candidate strings:")
for va, txt in hits[:30]:
    print(f"  0x{va:08x}: {txt}")
