import struct
from pathlib import Path

data = Path("recomp_work/elf/SLES_513.02").read_bytes()
seg_off = 0x80
seg_vaddr = 0x00100000
seg_size = 0x0177500
seg = data[seg_off:seg_off + seg_size]
code_end = min(seg_size, 0x00260000 - seg_vaddr)

def decode_basic(va, w):
    op = (w >> 26) & 0x3F
    rs = (w >> 21) & 0x1F
    rt = (w >> 16) & 0x1F
    rd = (w >> 11) & 0x1F
    shamt = (w >> 6) & 0x1F
    funct = w & 0x3F
    simm = struct.unpack("<h", struct.pack("<H", w & 0xFFFF))[0]
    uimm = w & 0xFFFF

    if w == 0:
        return "nop"
    if op == 0 and funct == 8:
        return f"jr $r{rs}"
    if op == 0 and funct == 9:
        return f"jalr $r{rd}, $r{rs}"
    if op == 3:
        t = ((va + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
        return f"jal 0x{t:08x}"
    if op == 2:
        t = ((va + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
        return f"j 0x{t:08x}"
    if op == 15:
        return f"lui $r{rt}, 0x{uimm:04x}"
    if op == 9:
        return f"addiu $r{rt}, $r{rs}, {simm} (0x{uimm:04x})"
    if op == 13:
        return f"ori $r{rt}, $r{rs}, 0x{uimm:04x}"
    if op == 35:
        return f"lw $r{rt}, {simm}($r{rs})"
    if op == 43:
        return f"sw $r{rt}, {simm}($r{rs})"
    if op == 4:
        t = va + 4 + (simm << 2)
        return f"beq $r{rs}, $r{rt}, 0x{t:08x}"
    if op == 5:
        t = va + 4 + (simm << 2)
        return f"bne $r{rs}, $r{rt}, 0x{t:08x}"
    return f".word 0x{w:08x} (op={op},rs={rs},rt={rt},rd={rd},fn={funct},imm=0x{uimm:04x})"

print("=== Boot window 0x00100000 .. 0x00100220 ===")
for off in range(0, 0x220, 4):
    va = seg_vaddr + off
    w = struct.unpack_from("<I", seg, off)[0]
    print(f"  0x{va:08x}: {decode_basic(va, w)}")

print("\n=== Exact refs to 0x00271dd8 ('cdrom0:') ===")
# 0x00271dd8 -> hi=0x0027, lo=0x1dd8 (positif karena < 0x8000)
for off in range(0, code_end - 16, 4):
    va = seg_vaddr + off
    w = struct.unpack_from("<I", seg, off)[0]
    op = (w >> 26) & 0x3F
    rt = (w >> 16) & 0x1F
    uimm = w & 0xFFFF
    if op == 15 and uimm == 0x0027:
        for look in range(1, 7):
            w2 = struct.unpack_from("<I", seg, off + look * 4)[0]
            op2 = (w2 >> 26) & 0x3F
            rs2 = (w2 >> 21) & 0x1F
            rt2 = (w2 >> 16) & 0x1F
            imm2 = w2 & 0xFFFF
            if rs2 == rt and imm2 == 0x1dd8 and op2 in (9, 13, 35, 36, 37, 43):
                va2 = va + look * 4
                print(f"  0x{va:08x}: lui $r{rt}, 0x0027  -->  0x{va2:08x}: {decode_basic(va2, w2)}")
