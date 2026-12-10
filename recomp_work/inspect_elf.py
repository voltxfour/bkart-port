import sys
import struct
import hashlib
from pathlib import Path

if len(sys.argv) < 2:
    print("Usage: python3 inspect_elf.py <path_to_elf>")
    sys.exit(1)

p = Path(sys.argv[1])
if not p.exists():
    print(f"File not found: {p}")
    sys.exit(1)

data = p.read_bytes()
sha256 = hashlib.sha256(data).hexdigest()

if data[:4] != b"\x7fELF":
    print("Not a valid ELF header")
    sys.exit(1)

ei_class = data[4]
ei_data = data[5]
e_machine = struct.unpack_from("<H", data, 18)[0]
e_entry = struct.unpack_from("<I", data, 24)[0]
e_phoff = struct.unpack_from("<I", data, 28)[0]
e_shoff = struct.unpack_from("<I", data, 32)[0]
e_phentsize = struct.unpack_from("<H", data, 42)[0]
e_phnum = struct.unpack_from("<H", data, 44)[0]
e_shentsize = struct.unpack_from("<H", data, 46)[0]
e_shnum = struct.unpack_from("<H", data, 48)[0]
e_shstrndx = struct.unpack_from("<H", data, 50)[0]

print(f"File       : {p}")
print(f"Size       : {len(data)} bytes")
print(f"SHA-256    : {sha256}")
print(f"Class/End  : {ei_class} / {ei_data} (1=32bit, 1=little-endian)")
print(f"Machine    : {e_machine} (8 = MIPS)")
print(f"Entry point: 0x{e_entry:08x}")
print(f"Prog hdrs  : {e_phnum} (off=0x{e_phoff:x}, entsize={e_phentsize})")
print(f"Sect hdrs  : {e_shnum} (off=0x{e_shoff:x}, entsize={e_shentsize}, shstrndx={e_shstrndx})")

if e_phoff and e_phnum and e_phentsize >= 32:
    print("\nProgram Headers:")
    for i in range(e_phnum):
        base = e_phoff + i * e_phentsize
        p_type, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_flags, p_align = struct.unpack_from("<8I", data, base)
        print(f"  [{i:2d}] type=0x{p_type:08x} off=0x{p_offset:07x} vaddr=0x{p_vaddr:08x} filesz=0x{p_filesz:07x} memsz=0x{p_memsz:07x} flags=0x{p_flags:x}")

if e_shoff and e_shnum and e_shstrndx < e_shnum:
    shstr_off = struct.unpack_from("<I", data, e_shoff + e_shstrndx * e_shentsize + 16)[0]
    shstr_size = struct.unpack_from("<I", data, e_shoff + e_shstrndx * e_shentsize + 20)[0]
    strtab = data[shstr_off:shstr_off + shstr_size]

    def get_name(off):
        end = strtab.find(b"\x00", off)
        return strtab[off:end].decode("ascii", errors="replace") if end != -1 else "?"

    print("\nSections:")
    for i in range(e_shnum):
        base = e_shoff + i * e_shentsize
        sh_name, sh_type, sh_flags, sh_addr, sh_offset, sh_size = struct.unpack_from("<6I", data, base)
        print(f"  [{i:2d}] {get_name(sh_name):16s} addr=0x{sh_addr:08x} off=0x{sh_offset:07x} size=0x{sh_size:07x} flags=0x{sh_flags:x}")
