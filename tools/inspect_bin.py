#!/usr/bin/env python3
import os
import sys
import struct

SECTOR_CANDIDATES = [
    (2048, 0, "ISO / Mode 1 (2048 bytes, offset 0)"),
    (2352, 24, "Raw BIN Mode 2 Form 1 (2352 bytes, offset 24)"),
    (2352, 16, "Raw BIN Mode 1 (2352 bytes, offset 16)"),
    (2336, 8, "Mode 2 Form 1 tanpa sync (2336 bytes, offset 8)"),
]


def detect_sector_format(f):
    for sector_size, user_offset, desc in SECTOR_CANDIDATES:
        f.seek(16 * sector_size + user_offset)
        pvd = f.read(2048)
        if len(pvd) == 2048 and pvd[0:6] == b"\x01CD001":
            return sector_size, user_offset, desc, pvd
    return None, None, None, None


def read_sector(f, lba, sector_size, user_offset):
    f.seek(lba * sector_size + user_offset)
    return f.read(2048)


def read_extent(f, lba, size, sector_size, user_offset):
    chunks = []
    remaining = size
    cur_lba = lba
    while remaining > 0:
        sec = read_sector(f, cur_lba, sector_size, user_offset)
        if not sec:
            break
        take = min(remaining, 2048)
        chunks.append(sec[:take])
        remaining -= take
        cur_lba += 1
    return b"".join(chunks)


def parse_directory(f, dir_lba, dir_size, sector_size, user_offset, prefix=""):
    raw = read_extent(f, dir_lba, dir_size, sector_size, user_offset)
    pos = 0
    entries = []
    while pos < len(raw):
        rec_len = raw[pos]
        if rec_len == 0:
            next_sec = ((pos // 2048) + 1) * 2048
            if next_sec >= len(raw):
                break
            pos = next_sec
            continue

        rec = raw[pos : pos + rec_len]
        pos += rec_len
        if len(rec) < 34:
            continue

        extent_lba = struct.unpack("<I", rec[2:6])[0]
        data_len = struct.unpack("<I", rec[10:14])[0]
        flags = rec[25]
        name_len = rec[32]
        raw_name = rec[33 : 33 + name_len]

        if raw_name in (b"\x00", b"\x01"):
            continue

        name = raw_name.decode("ascii", errors="replace").split(";")[0]
        full_path = f"{prefix}/{name}" if prefix else name
        is_dir = bool(flags & 0x02)

        entries.append((full_path, is_dir, extent_lba, data_len))
        if is_dir:
            entries.extend(
                parse_directory(
                    f, extent_lba, data_len, sector_size, user_offset, full_path
                )
            )
    return entries


def main():
    if len(sys.argv) < 2:
        print("Pemakaian: python3 inspect_bin.py <path_ke_file.bin> [--extract <folder_output>]")
        sys.exit(1)

    bin_path = sys.argv[1]
    extract_dir = None
    if "--extract" in sys.argv:
        idx = sys.argv.index("--extract")
        if idx + 1 >= len(sys.argv):
            print("Error: tentukan folder tujuan setelah --extract")
            sys.exit(1)
        extract_dir = sys.argv[idx + 1]

    if not os.path.isfile(bin_path):
        print(f"File tidak ditemukan: {bin_path}")
        sys.exit(1)

    file_size = os.path.getsize(bin_path)
    print(f"File : {bin_path} ({file_size / (1024*1024):.2f} MB)")

    with open(bin_path, "rb") as f:
        sector_size, user_offset, desc, pvd = detect_sector_format(f)
        if not pvd:
            print("Gagal mendeteksi Primary Volume Descriptor (CD001).")
            sys.exit(1)

        vol_id = pvd[40:72].decode("ascii", errors="replace").strip()
        root_rec = pvd[156:190]
        root_lba = struct.unpack("<I", root_rec[2:6])[0]
        root_size = struct.unpack("<I", root_rec[10:14])[0]

        print(f"Format Sektor : {desc}")
        print(f"Volume ID     : {vol_id}")
        print(f"Root LBA/Size : {root_lba} / {root_size} bytes\n")

        entries = parse_directory(f, root_lba, root_size, sector_size, user_offset)
        print(f"Total entri ditemukan: {len(entries)}")
        for path, is_dir, lba, size in entries:
            tag = "[DIR ]" if is_dir else "[FILE]"
            print(f"{tag} LBA={lba:<7} Size={size:<10} {path}")

        for path, is_dir, lba, size in entries:
            if not is_dir and path.upper() == "SYSTEM.CNF":
                cnf_data = read_extent(f, lba, size, sector_size, user_offset)
                print("\n--- ISI SYSTEM.CNF ---")
                print(cnf_data.decode("ascii", errors="replace").strip())
                print("----------------------")

        if extract_dir:
            os.makedirs(extract_dir, exist_ok=True)
            print(f"\nMengekstrak ke: {extract_dir} ...")
            for path, is_dir, lba, size in entries:
                out_path = os.path.join(extract_dir, path)
                if is_dir:
                    os.makedirs(out_path, exist_ok=True)
                else:
                    os.makedirs(os.path.dirname(out_path), exist_ok=True)
                    data = read_extent(f, lba, size, sector_size, user_offset)
                    with open(out_path, "wb") as out_f:
                        out_f.write(data)
            print("Ekstraksi selesai tanpa mengubah file .bin asli.")


if __name__ == "__main__":
    main()
