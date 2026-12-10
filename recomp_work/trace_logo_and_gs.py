import struct
from pathlib import Path

data = Path("recomp_work/elf/SLES_513.02").read_bytes()
seg_off = 0x80
seg_vaddr = 0x00100000
seg_size = 0x0177500
seg = data[seg_off:seg_off + seg_size]
code_end = min(seg_size, 0x00260000 - seg_vaddr)

# 1. Cari referensi ke 0x0025d688 ("\LOGO.DSI;1")
# 0x0025d688 -> hi=0x0025, lo=0xd688 (negatif signed 16-bit: -10616, jadi hi+1 = 0x0026)
logo_va = 0x0025d688
hi_cands = [(logo_va >> 16) & 0xFFFF, ((logo_va + 0x8000) >> 16) & 0xFFFF]
lo_u16 = logo_va & 0xFFFF
print(f"Searching refs to 0x{logo_va:08x} (hi_cands={[hex(h) for h in hi_cands]}, lo=0x{lo_u16:04x}):")
for off in range(0, code_end - 24, 4):
    va = seg_vaddr + off
    w = struct.unpack_from("<I", seg, off)[0]
    if ((w >> 26) & 0x3F) == 15 and (w & 0xFFFF) in hi_cands:
        rt = (w >> 16) & 0x1F
        for look in range(1, 7):
            w2 = struct.unpack_from("<I", seg, off + look * 4)[0]
            op2 = (w2 >> 26) & 0x3F
            rs2 = (w2 >> 21) & 0x1F
            imm2 = w2 & 0xFFFF
            if rs2 == rt and imm2 == lo_u16 and op2 in (9, 13, 35, 36, 37, 43):
                print(f"  0x{va:08x}: lui $r{rt}, 0x{w & 0xFFFF:04x} --> 0x{va + look*4:08x}: op={op2} imm=0x{imm2:04x}")

# 2. Dump blok GS sekitar 0x0011a9a0..0x0011aa60
print("\n=== GS block 0x0011a9a0..0x0011aa60 ===")
for va in range(0x0011a9a0, 0x0011aa60, 4):
    w = struct.unpack_from("<I", seg, va - seg_vaddr)[0]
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
    elif op == 13:
        d = f"ori $r{rt}, $r{rs}, 0x{uimm:04x}"
    elif op == 4:
        d = f"beq $r{rs}, $r{rt}, 0x{va + 4 + (simm << 2):08x}"
    elif op == 5:
        d = f"bne $r{rs}, $r{rt}, 0x{va + 4 + (simm << 2):08x}"
    else:
        d = f".word 0x{w:08x}"
    print(f"  0x{va:08x}: {d}")
