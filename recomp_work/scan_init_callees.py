import struct
from pathlib import Path

data = Path("recomp_work/elf/SLES_513.02").read_bytes()
seg_off = 0x80
seg_vaddr = 0x00100000
seg_size = 0x0177500
seg = data[seg_off:seg_off + seg_size]

callees = [0x0010a940, 0x0010aa58, 0x0010b030, 0x00102a78, 0x0010ac78]

for fn in callees:
    print(f"=== Callee 0x{fn:08x} (first 24 words) ===")
    for i in range(24):
        va = fn + i * 4
        off = va - seg_vaddr
        if off < 0 or off + 4 > seg_size:
            break
        w = struct.unpack_from("<I", seg, off)[0]
        op = (w >> 26) & 0x3F
        rs = (w >> 21) & 0x1F
        rt = (w >> 16) & 0x1F
        funct = w & 0x3F
        simm = struct.unpack("<h", struct.pack("<H", w & 0xFFFF))[0]
        uimm = w & 0xFFFF
        if w == 0:
            d = "nop"
        elif op == 0 and funct == 8:
            d = f"jr $r{rs}"
        elif op == 3:
            t = ((va + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
            d = f"jal 0x{t:08x}"
        elif op == 2:
            t = ((va + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
            d = f"j 0x{t:08x}"
        elif op == 15:
            d = f"lui $r{rt}, 0x{uimm:04x}"
        elif op == 9:
            d = f"addiu $r{rt}, $r{rs}, {simm} (0x{uimm:04x})"
        elif op == 4:
            d = f"beq $r{rs}, $r{rt}, 0x{va + 4 + (simm << 2):08x}"
        elif op == 5:
            d = f"bne $r{rs}, $r{rt}, 0x{va + 4 + (simm << 2):08x}"
        else:
            d = f".word 0x{w:08x}"
        print(f"  0x{va:08x}: {d}")
