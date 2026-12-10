import struct
from pathlib import Path

data = Path("recomp_work/elf/SLES_513.02").read_bytes()
seg_off = 0x80
seg_vaddr = 0x00100000
seg_size = 0x0177500
seg = data[seg_off:seg_off + seg_size]

# Hitung total JAL dan target unik di rentang kode 0x00100000..0x00260000
code_end = min(seg_size, 0x00260000 - seg_vaddr)
jal_targets = {}
for off in range(0, code_end, 4):
    va = seg_vaddr + off
    w = struct.unpack_from("<I", seg, off)[0]
    if ((w >> 26) & 0x3F) == 3:
        t = ((va + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
        jal_targets[t] = jal_targets.get(t, 0) + 1

print(f"Unique JAL targets in 0x00100000..0x00260000: {len(jal_targets)}")
top_targets = sorted(jal_targets.items(), key=lambda kv: -kv[1])[:20]
print("Top 20 most-called JAL targets:")
for addr, cnt in top_targets:
    print(f"  0x{addr:08x} : called {cnt:4d}x")

# Cari referensi ke 0x00271dd8 ("cdrom0:") lewat LUI (op=15, rs=0) dengan hi16=0x0027 atau 0x0028 (jika lo16 negatif)
target_va = 0x00271dd8
hi_candidates = [(target_va >> 16) & 0xFFFF, ((target_va + 0x8000) >> 16) & 0xFFFF]
lo_signed = target_va & 0xFFFF
print(f"\nLooking for LUI hi16 in {[hex(h) for h in hi_candidates]} for target 0x{target_va:08x} (lo16=0x{lo_signed:04x}):")
lui_hits = []
for off in range(0, code_end, 4):
    va = seg_vaddr + off
    w = struct.unpack_from("<I", seg, off)[0]
    op = (w >> 26) & 0x3F
    rs = (w >> 21) & 0x1F
    rt = (w >> 16) & 0x1F
    imm = w & 0xFFFF
    if op == 15 and rs == 0 and imm in hi_candidates:
        lui_hits.append((va, rt, imm))

print(f"Found {len(lui_hits)} LUI hits. First 25:")
for va, rt, imm in lui_hits[:25]:
    print(f"  at 0x{va:08x}: lui $r{rt}, 0x{imm:04x}")
