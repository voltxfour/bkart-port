import os, struct, sys, tempfile, unittest
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "tools"))
import ps2iso

def dirrec(name, lba, size, isdir=False):
    nb = name.encode()
    ln = 33 + len(nb) + (1 if len(nb) % 2 == 0 else 0)
    r = bytearray(ln)
    r[0] = ln
    struct.pack_into("<I", r, 2, lba); struct.pack_into(">I", r, 6, lba)
    struct.pack_into("<I", r, 10, size); struct.pack_into(">I", r, 14, size)
    r[25] = 2 if isdir else 0
    r[32] = len(nb); r[33:33 + len(nb)] = nb
    return bytes(r)

def make_elf():
    # ELF32 LE MIPS, 2 segmen PT_LOAD
    hdr = bytearray(52)
    hdr[:4] = b"\x7fELF"; hdr[4] = 1; hdr[5] = 1; hdr[6] = 1
    struct.pack_into("<HHIIIIIHHHHHH", hdr, 16, 2, 8, 1, 0x100008, 52, 0, 0x20924001, 52, 32, 2, 0, 0, 0)
    ph = struct.pack("<IIIIIIII", 1, 116, 0x100000, 0x100000, 0x40, 0x80, 5, 0x1000)
    ph += struct.pack("<IIIIIIII", 1, 180, 0x200000, 0x200000, 0x10, 0x10, 6, 0x1000)
    return bytes(hdr) + ph + b"\x11" * 0x40 + b"\x22" * 0x10

def make_iso(path, boot_name=b"SLUS_210.51;1", sub=False):
    elf = make_elf()
    cnf = b"BOOT2 = cdrom0:\\SLUS_210.51;1\r\nVER = 1.00\r\nVMODE = NTSC\r\n"
    img = bytearray(40 * SECTOR_)
    pvd = bytearray(SECTOR_); pvd[0] = 1; pvd[1:6] = b"CD001"; pvd[6] = 1
    pvd[156:190] = dirrec("\x00", 20, SECTOR_, True)[:34].ljust(34, b"\0")
    img[16 * SECTOR_:17 * SECTOR_] = pvd
    root = dirrec("\x00", 20, SECTOR_, True) + dirrec("\x01", 20, SECTOR_, True)
    root += dirrec("SYSTEM.CNF;1", 22, len(cnf)) + dirrec(boot_name.decode(), 24, len(elf))
    img[20 * SECTOR_:20 * SECTOR_ + len(root)] = root
    img[22 * SECTOR_:22 * SECTOR_ + len(cnf)] = cnf
    img[24 * SECTOR_:24 * SECTOR_ + len(elf)] = elf
    with open(path, "wb") as fo:
        fo.write(img)
    return elf, cnf

SECTOR_ = 2048

class T(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp()
        self.iso = os.path.join(self.d, "t.iso")
        self.elf, self.cnf = make_iso(self.iso)

    def test_ls_dan_find(self):
        with open(self.iso, "rb") as f:
            names = [p for p, *_ in ps2iso.walk(f, *ps2iso.open_root(f))]
            self.assertEqual(names, ["SYSTEM.CNF;1", "SLUS_210.51;1"])
            ext, sz = ps2iso.find(f, "SYSTEM.CNF")
            self.assertEqual((ext, sz), (22, len(self.cnf)))

    def test_boot_elf_identik(self):
        with open(self.iso, "rb") as f:
            cnf = ps2iso.read_file(f, *ps2iso.find(f, "SYSTEM.CNF"))
            self.assertEqual(ps2iso.boot_path(cnf), "SLUS_210.51")   # akhiran ;1 (versi) dibuang
            elf = ps2iso.read_file(f, *ps2iso.find(f, ps2iso.boot_path(cnf)))
        self.assertEqual(elf, self.elf)

    def test_elf_summary(self):
        s = ps2iso.elf_summary(self.elf)
        self.assertTrue(s["mips"]); self.assertEqual(s["entry"], 0x100008)
        self.assertEqual(s["phnum"], 2)
        self.assertEqual(s["segments"][1]["vaddr"], 0x200000)
        self.assertEqual(s["segments"][0]["filesz"], 0x40)

    def test_bukan_iso(self):
        p = os.path.join(self.d, "x.iso")
        with open(p, "wb") as fo:
            fo.write(b"\0" * 40 * 2048)
        with open(p, "rb") as f:
            with self.assertRaises(ps2iso.IsoError): ps2iso.open_root(f)

    def test_elf_x86_ditolak_sebagai_bukan_mips(self):
        e = bytearray(self.elf); struct.pack_into("<H", e, 18, 3)   # EM_386
        self.assertFalse(ps2iso.elf_summary(bytes(e))["mips"])

    def test_cli_boot(self):
        out = os.path.join(self.d, "out")
        self.assertEqual(ps2iso.main(["x", "boot", self.iso, out]), 0)
        with open(os.path.join(out, "SLUS_210.51"), "rb") as fi:
            self.assertEqual(fi.read(), self.elf)

if __name__ == "__main__":
    unittest.main()
