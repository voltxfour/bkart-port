import struct
from pathlib import Path

data = Path("recomp_work/elf/SLES_513.02").read_bytes()
seg_off = 0x80
seg_vaddr = 0x00100000
seg_size = 0x0177500
seg = data[seg_off:seg_off + seg_size]
code_end = min(seg_size, 0x00260000 - seg_vaddr)

syscalls = {}
for off in range(4, code_end, 4):
    va = seg_vaddr + off
    w = struct.unpack_from("<I", seg, off)[0]
    if w == 0x0000000c:  # syscall
        prev = struct.unpack_from("<I", seg, off - 4)[0]
        pop = (prev >> 26) & 0x3F
        prs = (prev >> 21) & 0x1F
        prt = (prev >> 16) & 0x1F
        psimm = struct.unpack("<h", struct.pack("<H", prev & 0xFFFF))[0]
        if pop == 9 and prs == 0 and prt == 3:
            key = f"r3={psimm} (0x{prev & 0xFFFF:04x})"
        else:
            key = f"prev=0x{prev:08x}"
        syscalls.setdefault(key, []).append(va)

print(f"Total syscall instructions in code window: {sum(len(v) for v in syscalls.values())}")
print(f"Unique syscall patterns: {len(syscalls)}")
for k in sorted(syscalls.keys()):
    addrs = syscalls[k]
    sample = ", ".join(f"0x{a:08x}" for a in addrs[:5])
    print(f"  {k:24s} : {len(addrs):3d}x  [{sample}]")
