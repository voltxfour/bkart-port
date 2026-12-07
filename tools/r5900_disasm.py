import struct
import sys

REGS = [
    "zero", "at", "v0", "v1", "a0", "a1", "a2", "a3",
    "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7",
    "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7",
    "t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra",
]

FPREGS = [f"f{i}" for i in range(32)]

def sign16(val):
    val &= 0xFFFF
    return val - 0x10000 if (val & 0x8000) else val

def branch_target(addr, simm):
    return (addr + 4 + (simm << 2)) & 0xFFFFFFFF

def decode_word(addr, w):
    op = (w >> 26) & 0x3F
    rs = (w >> 21) & 0x1F
    rt = (w >> 16) & 0x1F
    rd = (w >> 11) & 0x1F
    sa = (w >> 6) & 0x1F
    fn = w & 0x3F
    imm = w & 0xFFFF
    simm = sign16(imm)
    tgt = ((addr + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)

    if w == 0:
        return "nop"
    if op == 0:
        if fn == 0x00:
            return f"sll {REGS[rd]}, {REGS[rt]}, {sa}"
        if fn == 0x02:
            return f"srl {REGS[rd]}, {REGS[rt]}, {sa}"
        if fn == 0x03:
            return f"sra {REGS[rd]}, {REGS[rt]}, {sa}"
        if fn == 0x04:
            return f"sllv {REGS[rd]}, {REGS[rt]}, {REGS[rs]}"
        if fn == 0x06:
            return f"srlv {REGS[rd]}, {REGS[rt]}, {REGS[rs]}"
        if fn == 0x07:
            return f"srav {REGS[rd]}, {REGS[rt]}, {REGS[rs]}"
        if fn == 0x08:
            return f"jr {REGS[rs]}"
        if fn == 0x09:
            return f"jalr {REGS[rd]}, {REGS[rs]}"
        if fn == 0x0C:
            return f"syscall 0x{(w >> 6) & 0xFFFFF:x}"
        if fn == 0x20:
            return f"add {REGS[rd]}, {REGS[rs]}, {REGS[rt]}"
        if fn == 0x21:
            return f"addu {REGS[rd]}, {REGS[rs]}, {REGS[rt]}"
        if fn == 0x23:
            return f"subu {REGS[rd]}, {REGS[rs]}, {REGS[rt]}"
        if fn == 0x24:
            return f"and {REGS[rd]}, {REGS[rs]}, {REGS[rt]}"
        if fn == 0x25:
            return f"or {REGS[rd]}, {REGS[rs]}, {REGS[rt]}"
        if fn == 0x26:
            return f"xor {REGS[rd]}, {REGS[rs]}, {REGS[rt]}"
        if fn == 0x27:
            return f"nor {REGS[rd]}, {REGS[rs]}, {REGS[rt]}"
        if fn == 0x2A:
            return f"slt {REGS[rd]}, {REGS[rs]}, {REGS[rt]}"
        if fn == 0x2B:
            return f"sltu {REGS[rd]}, {REGS[rs]}, {REGS[rt]}"
        if fn == 0x2D:
            return f"daddu {REGS[rd]}, {REGS[rs]}, {REGS[rt]}"
        return f".word 0x{w:08x} ; unverified_r5900 special fn=0x{fn:02x}"
    if op == 0x02:
        return f"j 0x{tgt:08x}"
    if op == 0x03:
        return f"jal 0x{tgt:08x}"
    if op == 0x04:
        return f"beq {REGS[rs]}, {REGS[rt]}, 0x{branch_target(addr, simm):08x}"
    if op == 0x05:
        return f"bne {REGS[rs]}, {REGS[rt]}, 0x{branch_target(addr, simm):08x}"
    if op == 0x06:
        return f"blez {REGS[rs]}, 0x{branch_target(addr, simm):08x}"
    if op == 0x07:
        return f"bgtz {REGS[rs]}, 0x{branch_target(addr, simm):08x}"
    if op == 0x09:
        return f"addiu {REGS[rt]}, {REGS[rs]}, {simm}"
    if op == 0x0A:
        return f"slti {REGS[rt]}, {REGS[rs]}, {simm}"
    if op == 0x0B:
        return f"sltiu {REGS[rt]}, {REGS[rs]}, {simm}"
    if op == 0x0C:
        return f"andi {REGS[rt]}, {REGS[rs]}, 0x{imm:04x}"
    if op == 0x0D:
        return f"ori {REGS[rt]}, {REGS[rs]}, 0x{imm:04x}"
    if op == 0x0E:
        return f"xori {REGS[rt]}, {REGS[rs]}, 0x{imm:04x}"
    if op == 0x0F:
        return f"lui {REGS[rt]}, 0x{imm:04x}"
    if op == 0x11:
        fmt = rs
        if fmt == 0x00 and (w & 0x7FF) == 0:
            return f"mfc1 {REGS[rt]}, {FPREGS[rd]}"
        if fmt == 0x04 and (w & 0x7FF) == 0:
            return f"mtc1 {REGS[rt]}, {FPREGS[rd]}"
        return f".word 0x{w:08x} ; unverified_r5900 cop1 fmt=0x{fmt:02x}"
    if op == 0x1E:
        return f"lwu {REGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x20:
        return f"lb {REGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x21:
        return f"lh {REGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x23:
        return f"lw {REGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x24:
        return f"lbu {REGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x25:
        return f"lhu {REGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x28:
        return f"sb {REGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x29:
        return f"sh {REGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x2B:
        return f"sw {REGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x31:
        return f"lwc1 {FPREGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x37:
        return f"ld {REGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x39:
        return f"swc1 {FPREGS[rt]}, {simm}({REGS[rs]})"
    if op == 0x3F:
        return f"sd {REGS[rt]}, {simm}({REGS[rs]})"
    return f".word 0x{w:08x} ; unverified_r5900 op={op}"

def disasm_range(elf_path, start_vaddr, end_vaddr, base_off=0x80, base_vaddr=0x00100000):
    out = []
    with open(elf_path, "rb") as f:
        for addr in range(start_vaddr, end_vaddr, 4):
            off = base_off + (addr - base_vaddr)
            f.seek(off)
            raw = f.read(4)
            if len(raw) < 4:
                break
            w = struct.unpack("<I", raw)[0]
            out.append(f"0x{addr:08x}: {decode_word(addr, w)}")
    return out

if __name__ == "__main__":
    if len(sys.argv) < 4:
        print("usage: r5900_disasm.py <elf_path> <start_hex> <end_hex>")
        sys.exit(1)
    lines = disasm_range(sys.argv[1], int(sys.argv[2], 0), int(sys.argv[3], 0))
    print("\n".join(lines))
