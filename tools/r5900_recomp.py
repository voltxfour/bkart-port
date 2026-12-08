import importlib.util
import os
import struct
import sys

def _load_disasm():
    path = os.path.join(os.path.dirname(__file__), "r5900_disasm.py")
    spec = importlib.util.spec_from_file_location("r5900_disasm", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod

BRANCH_OPS = {0x02, 0x03, 0x04, 0x05, 0x06, 0x07}
SPECIAL_BRANCH_FNS = {0x08, 0x09}

def is_control_flow(w):
    op = (w >> 26) & 0x3F
    fn = w & 0x3F
    return (op in BRANCH_OPS) or (op == 0 and fn in SPECIAL_BRANCH_FNS)

def lift_word(addr, w, disasm_mod):
    asm = disasm_mod.decode_word(addr, w)
    if "unverified_r5900" in asm:
        return f"r5900_trap_unverified(st, 0x{addr:08x}u, 0x{w:08x}u); /* {asm} */"
    op = (w >> 26) & 0x3F
    rs = (w >> 21) & 0x1F
    rt = (w >> 16) & 0x1F
    rd = (w >> 11) & 0x1F
    sa = (w >> 6) & 0x1F
    fn = w & 0x3F
    imm = w & 0xFFFF
    simm = disasm_mod.sign16(imm)

    if w == 0:
        return "/* nop */"
    if op == 0x09:
        if rs == 0:
            return f"st->gpr[{rt}] = (int64_t)({simm});"
        return f"st->gpr[{rt}] = (uint64_t)((int32_t)st->gpr[{rs}] + {simm});"
    if op == 0x0F:
        return f"st->gpr[{rt}] = (uint64_t)((int32_t)(0x{imm:04x}u << 16));"
    if op == 0x1E:
        return f"st->gpr[{rt}] = (uint64_t)ee_buf_read32(ram, (uint32_t)(st->gpr[{rs}] + ({simm})));"
    if op == 0x23:
        return f"st->gpr[{rt}] = (uint64_t)(int64_t)(int32_t)ee_buf_read32(ram, (uint32_t)(st->gpr[{rs}] + ({simm})));"
    if op == 0x2B:
        return f"ee_buf_write32(ram, (uint32_t)(st->gpr[{rs}] + ({simm})), (uint32_t)st->gpr[{rt}]);"
    if op == 0x37:
        return f"st->gpr[{rt}] = ee_buf_read64(ram, (uint32_t)(st->gpr[{rs}] + ({simm})));"
    if op == 0x3F:
        return f"ee_buf_write64(ram, (uint32_t)(st->gpr[{rs}] + ({simm})), st->gpr[{rt}]);"
    if op == 0:
        if fn == 0x21:
            return f"st->gpr[{rd}] = (uint64_t)((uint32_t)st->gpr[{rs}] + (uint32_t)st->gpr[{rt}]); /* lifted: {asm} */"
        if fn == 0x23:
            return f"st->gpr[{rd}] = (uint64_t)(int64_t)(int32_t)((uint32_t)st->gpr[{rs}] - (uint32_t)st->gpr[{rt}]); /* lifted: {asm} */"
        if fn == 0x24:
            return f"st->gpr[{rd}] = st->gpr[{rs}] & st->gpr[{rt}]; /* lifted: {asm} */"
        if fn == 0x25:
            return f"st->gpr[{rd}] = st->gpr[{rs}] | st->gpr[{rt}]; /* lifted: {asm} */"
        if fn == 0x26:
            return f"st->gpr[{rd}] = st->gpr[{rs}] ^ st->gpr[{rt}]; /* lifted: {asm} */"
        if fn == 0x27:
            return f"st->gpr[{rd}] = ~(st->gpr[{rs}] | st->gpr[{rt}]); /* lifted: {asm} */"
        if fn == 0x2A:
            return f"st->gpr[{rd}] = (uint64_t)(((int32_t)st->gpr[{rs}] < (int32_t)st->gpr[{rt}]) ? 1u : 0u); /* lifted: {asm} */"
        if fn == 0x2D:
            return f"st->gpr[{rd}] = st->gpr[{rs}] + st->gpr[{rt}]; /* lifted: {asm} */"
        if fn == 0x00:
            return f"st->gpr[{rd}] = (uint64_t)(int64_t)(int32_t)((uint32_t)st->gpr[{rt}] << {sa}); /* lifted: {asm} */"
        if fn == 0x02:
            return f"st->gpr[{rd}] = (uint64_t)(int64_t)(int32_t)((uint32_t)st->gpr[{rt}] >> {sa}); /* lifted: {asm} */"
        if fn == 0x03:
            return f"st->gpr[{rd}] = (uint64_t)(int64_t)((int32_t)st->gpr[{rt}] >> {sa}); /* lifted: {asm} */"
    if op == 9:  # addiu
        imm_s = (imm - 0x10000) if (imm & 0x8000) else imm
        return f"st->gpr[{rt}] = (uint64_t)(int64_t)((int32_t)st->gpr[{rs}] + {imm_s}); /* lifted: {asm} */"
    if op == 15: # lui
        return f"st->gpr[{rt}] = (uint64_t)(int64_t)(int32_t)({imm}u << 16); /* lifted: {asm} */"
    if op == 13: # ori
        return f"st->gpr[{rt}] = st->gpr[{rs}] | {imm}u; /* lifted: {asm} */"
    if op == 0 and fn == 0x0C:
        code = (w >> 6) & 0xFFFFF
        return f"r5900_handle_syscall(st, 0x{code:x}u); /* lifted: {asm} */"
    if op == 0 and fn == 0x2B:
        return f"st->gpr[{rd}] = (uint64_t)(((uint32_t)st->gpr[{rs}] < (uint32_t)st->gpr[{rt}]) ? 1u : 0u); /* lifted: {asm} */"
    if op == 0x03:
        return f"st->gpr[31] = (uint64_t)(0x{addr + 8:08x}u); /* lifted: {asm} */"
    if op == 0x02:
        tgt = ((addr + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
        return f"st->pc = 0x{tgt:08x}u; /* lifted: {asm} */"
    return f"/* lifted: {asm} */"

def emit_c_range(elf_path, start_vaddr, end_vaddr, base_off=0x80, base_vaddr=0x00100000):
    d = _load_disasm()
    lines = [
        "#include <stdint.h>",
        '#include "r5900_state.h"',
        '#include "ee_memory.h"',
        '#include "syscall_shim.h"',
        "",
        f"void recompiled_0x{start_vaddr:08x}(r5900_state_t *st, uint8_t *ram) {{",
        "    (void)ram;",
    ]
    with open(elf_path, "rb") as f:
        for addr in range(start_vaddr, end_vaddr, 4):
            off = base_off + (addr - base_vaddr)
            f.seek(off)
            raw = f.read(4)
            if len(raw) < 4:
                break
            w = struct.unpack("<I", raw)[0]
            stmt = lift_word(addr, w, d)
            lines.append(f"    /* 0x{addr:08x} */ {stmt}")
            if is_control_flow(w):
                lines.append("    /* delay slot follows on next word */")
    lines.append("}")
    return "\n".join(lines) + "\n"

if __name__ == "__main__":
    if len(sys.argv) < 4:
        print("usage: r5900_recomp.py <elf_path> <start_hex> <end_hex>")
        sys.exit(1)
    print(emit_c_range(sys.argv[1], int(sys.argv[2], 0), int(sys.argv[3], 0)), end="")
