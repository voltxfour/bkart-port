#!/usr/bin/env python3
"""ps2iso.py — baca ISO9660 PS2 (sektor 2048 byte), tampilkan SYSTEM.CNF,
keluarkan ELF boot (BOOT2) dan ringkas header ELF-nya (MIPS R5900).

Format: .iso (2048) atau .bin mentah (2352/2336), otomatis.
Pemakaian:
  python3 ps2iso.py ls   game.iso
  python3 ps2iso.py boot game.iso [folder_keluar]
Hanya pustaka standar. ISO dibaca dengan seek (tidak dimuat ke RAM).
"""
import os, re, struct, sys

SECTOR = 2048

class IsoError(Exception):
    pass

class Img:
    """Citra disk: ISO 2048 byte, atau BIN mentah 2352 byte (Mode1 header 16 / Mode2 header 24)
    dan 2336 byte (header 8). Dideteksi dari tanda "CD001" di sektor 16."""
    LAYOUTS = ((2048, 0), (2352, 16), (2352, 24), (2336, 8))

    def __init__(self, path):
        self.f = open(path, "rb")
        for ss, off in self.LAYOUTS:
            self.f.seek(16 * ss + off)
            h = self.f.read(6)
            if len(h) == 6 and h[0] == 1 and h[1:6] == b"CD001":
                self.ss, self.off = ss, off
                return
        self.f.close()
        raise IsoError("bukan ISO9660 (CD001 tidak ditemukan di sektor 16 pada layout 2048/2352/2336)")

    def read(self, lba, nbytes):
        out = bytearray()
        for i in range((nbytes + SECTOR - 1) // SECTOR):
            self.f.seek((lba + i) * self.ss + self.off)
            d = self.f.read(SECTOR)
            if len(d) != SECTOR:
                raise IsoError("citra terpotong di sektor %d" % (lba + i))
            out += d
        return bytes(out[:nbytes])

    def close(self):
        self.f.close()

    def __enter__(self):
        return self

    def __exit__(self, *a):
        self.close()

def read_sectors(f, lba, n=1):
    fp = getattr(f, "fp", getattr(f, "f", f))
    fp.seek(lba * SECTOR)
    return fp.read(n * SECTOR)

def parse_dir(f, lba, size):
    """Daftar entri direktori ISO9660: (nama, lba, ukuran, is_dir)."""
    out, data = [], read_sectors(f, lba, (size + SECTOR - 1) // SECTOR)[:size]
    pos = 0
    while pos < len(data):
        ln = data[pos]
        if ln == 0:                       # padding sampai batas sektor
            pos = (pos // SECTOR + 1) * SECTOR
            continue
        rec = data[pos:pos + ln]
        ext = struct.unpack_from("<I", rec, 2)[0]
        sz = struct.unpack_from("<I", rec, 10)[0]
        flags = rec[25]
        nl = rec[32]
        raw = rec[33:33 + nl]
        pos += ln
        if raw in (b"\x00", b"\x01"):     # '.' dan '..'
            continue
        out.append((raw.decode("ascii", "replace"), ext, sz, bool(flags & 2)))
    return out

def open_root(f):
    pvd = read_sectors(f, 16)
    if pvd[0] != 1 or pvd[1:6] != b"CD001":
        raise IsoError("PVD tidak valid di sektor 16")
    root = pvd[156:190]
    return struct.unpack_from("<I", root, 2)[0], struct.unpack_from("<I", root, 10)[0]

def walk(f, lba, size, prefix=""):
    for name, ext, sz, isdir in parse_dir(f, lba, size):
        path = prefix + name
        yield path, ext, sz, isdir
        if isdir:
            yield from walk(f, ext, sz, path + "/")

def find(f, path):
    root = open_root(f)
    want = path.upper().lstrip("/\\").replace("\\", "/")
    for p, ext, sz, isdir in walk(f, *root):
        base = p.upper()
        if base == want or base.split(";")[0] == want.split(";")[0]:
            return ext, sz
    raise IsoError("tidak ada di ISO: " + path)

def read_file(f, ext, sz):
    if sz <= 0:
        return b""
    n = (sz + SECTOR - 1) // SECTOR
    return read_sectors(f, ext, n)[:sz]

def boot_path(system_cnf):
    m = re.search(rb"BOOT2\s*=\s*cdrom0:\\?([^\s;]+)", system_cnf, re.I)
    if not m:
        raise IsoError("SYSTEM.CNF tanpa baris BOOT2 (mungkin game PS1)")
    return m.group(1).decode("ascii")

def elf_summary(d):
    if len(d) < 52 or d[:4] != b"\x7fELF":
        raise IsoError("bukan ELF")
    cls, enc = d[4], d[5]
    if cls != 1 or enc != 1:
        raise IsoError("ELF bukan 32-bit little-endian (class=%d enc=%d)" % (cls, enc))
    (etype, machine, _v, entry, phoff, shoff, flags, _eh, phentsize, phnum,
     shentsize, shnum, shstrndx) = struct.unpack_from("<HHIIIIIHHHHHH", d, 16)
    segs = []
    for i in range(phnum):
        t, off, va, _pa, fsz, msz, fl, al = struct.unpack_from("<IIIIIIII", d, phoff + i * phentsize)
        segs.append(dict(type=t, offset=off, vaddr=va, filesz=fsz, memsz=msz, flags=fl, align=al))
    return dict(type=etype, machine=machine, entry=entry, flags=flags,
                phnum=phnum, shnum=shnum, segments=segs, mips=(machine == 8))

def main(argv):
    if len(argv) < 3 or argv[1] not in ("ls", "boot"):
        print(__doc__); return 2
    with Img(argv[2]) as f:
        if argv[1] == "ls":
            for p, ext, sz, isdir in walk(f, *open_root(f)):
                print("%-40s lba=%-8d %10d %s" % (p, ext, sz, "<DIR>" if isdir else ""))
            return 0
        cnf = read_file(f, *find(f, "SYSTEM.CNF"))
        print("SYSTEM.CNF:\n" + cnf.decode("ascii", "replace").strip())
        bp = boot_path(cnf)
        elf = read_file(f, *find(f, bp))
        outdir = argv[3] if len(argv) > 3 else "."
        os.makedirs(outdir, exist_ok=True)
        name = bp.split(";")[0].replace("/", "_")
        with open(os.path.join(outdir, name), "wb") as o:
            o.write(elf)
        s = elf_summary(elf)
        print("\nBoot ELF: %s (%d byte) -> %s" % (bp, len(elf), os.path.join(outdir, name)))
        print("machine=%d (%s) entry=0x%08X e_flags=0x%08X segmen=%d" %
              (s["machine"], "MIPS" if s["mips"] else "BUKAN MIPS", s["entry"], s["flags"], s["phnum"]))
        for g in s["segments"]:
            print("  type=%d vaddr=0x%08X filesz=0x%X memsz=0x%X flags=%d" %
                  (g["type"], g["vaddr"], g["filesz"], g["memsz"], g["flags"]))
    return 0

if __name__ == "__main__":
    sys.exit(main(sys.argv))
