#!/usr/bin/env python3
import os
import sys
import struct

MAX_SAFE_STREAM_BYTES = 8 * 1024 * 1024  # Batas aman 8 MB per operasi skrip di perangkat RAM kecil


def load_dig_records(dig_path, max_records=2048):
    size = os.path.getsize(dig_path)
    total_sectors = size // 2048
    records = []
    with open(dig_path, "rb") as f:
        for idx in range(max_records):
            raw = f.read(12)
            if len(raw) < 12:
                break
            v0, v1, v2 = struct.unpack("<III", raw)
            if v0 == 0 or v1 == 0 or v0 + v1 > total_sectors:
                break
            records.append((idx, v0, v1, v2))
    return records


def extract_record(dig_path, rec_idx, out_dir):
    recs = load_dig_records(dig_path)
    for idx, v0, v1, v2 in recs:
        if idx == rec_idx:
            byte_len = v1 * 2048
            if byte_len > MAX_SAFE_STREAM_BYTES:
                raise MemoryError(
                    f"Record {rec_idx} berukuran {byte_len} bytes (> {MAX_SAFE_STREAM_BYTES} bytes); "
                    "baca bertahap agar RAM 3GB tetap aman."
                )
            os.makedirs(out_dir, exist_ok=True)
            with open(dig_path, "rb") as f:
                f.seek(v0 * 2048)
                data = f.read(byte_len)
            base_name = os.path.splitext(os.path.basename(dig_path))[0]
            out_path = os.path.join(out_dir, f"{base_name}_rec{idx:03d}_t{v2:02d}_lba{v0}_n{v1}.bin")
            with open(out_path, "wb") as wf:
                wf.write(data)
            return out_path, len(data)
    raise IndexError(f"Record {rec_idx} tidak ditemukan di {dig_path}")


def dump_stride144_obj(sub_bin_path, rel_offset, out_obj_path, label, max_points=4096):
    pts = []
    file_size = os.path.getsize(sub_bin_path)
    with open(sub_bin_path, "rb") as f:
        off = rel_offset
        while off + 12 <= file_size and len(pts) < max_points:
            f.seek(off)
            x, y, z = struct.unpack("<3f", f.read(12))
            if all(abs(v) < 1e6 for v in (x, y, z)):
                pts.append((x, y, z))
            off += 144

    os.makedirs(os.path.dirname(out_obj_path), exist_ok=True)
    with open(out_obj_path, "w") as out:
        out.write(f"# {label}\n")
        for x, y, z in pts:
            out.write(f"v {x:.4f} {y:.4f} {z:.4f}\n")
        for i in range(1, len(pts)):
            out.write(f"l {i} {i + 1}\n")
    return len(pts)


def main():
    base_dig = os.path.expanduser("~/ps2/extracted_bkart/CDDATA0.DIG")
    sub14_7 = os.path.expanduser("~/ps2/extracted_sub13_14/rec_14_sub07_sz212448.bin")
    prev_dir = "/sdcard/Download/bomberman_preview"

    if len(sys.argv) == 1 or sys.argv[1] == "summary":
        recs = load_dig_records(base_dig)
        print(f"CDDATA0.DIG valid records: {len(recs)}")
        for idx, v0, v1, v2 in recs[:15]:
            print(f"  rec[{idx:02d}]: lba={v0:<7} n_sec={v1:<5} bytes={v1*2048:<10} type={v2}")
    elif sys.argv[1] == "extract" and len(sys.argv) >= 3:
        rec_i = int(sys.argv[2])
        out_p, sz = extract_record(base_dig, rec_i, os.path.expanduser("~/ps2/extracted_recs"))
        print(f"Terekstrak: {out_p} ({sz} bytes)")
    elif sys.argv[1] == "obj14":
        if not os.path.exists(sub14_7):
            print("File rec_14_sub07_sz212448.bin belum ada.")
            sys.exit(1)
        n0 = dump_stride144_obj(
            sub14_7, 0x0010, os.path.join(prev_dir, "rec14_sub07_t0.obj"), "Bomberman Kart rec_14 sub07 +0x00"
        )
        n2 = dump_stride144_obj(
            sub14_7, 0x0028, os.path.join(prev_dir, "rec14_sub07_t2.obj"), "Bomberman Kart rec_14 sub07 +0x18"
        )
        print(f"OBJ tersimpan ke {prev_dir}: t0={n0} pts, t2={n2} pts")
    else:
        print("Pemakaian: python3 bkart_dig_parser.py [summary | extract <idx> | obj14]")


if __name__ == "__main__":
    main()
