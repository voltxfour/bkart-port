# HANDOFF PS2 v1 — porting Tony Hawk's Downhill Jam (PS2) → Android

Bahasa: **Indonesia**, singkat. Pengguna hanya punya HP (Xiaomi Redmi 12C, Helio G85, 4/64) + Termux.
Pengguna TIDAK mau rekomendasi emulator (lag / grafik 1x terlalu buram). Tujuan: porting native.

## Aturan
1. Jangan klaim "jalan" tanpa output nyata. 2. ISO/ELF/BIOS milik pengguna JANGAN masuk zip/repo.
3. Verifikasi ke sumber primer (MIPS/R5900 manual, PS2 docs) dan tandai yang belum terverifikasi.
4. Uji mutasi untuk setiap tes baru; bandingkan md5 setelah pulih. Python dengan `-B -I`.
5. Satu bukti per perubahan. Jangan menebak: baca output/log dulu.

## Status (v0.1)
- `tools/ps2iso.py`: `ls` dan `boot` (ISO9660 sektor 2048; SYSTEM.CNF → BOOT2 → ELF; ringkasan header ELF).
- `tests/test_ps2iso.py`: 6 tes OK; mutasi (offset LBA, e_machine, offset ukuran) → gagal; md5 pulih.
- BELUM terverifikasi: pembacaan **ISO nyata** (tes memakai ISO sintetis buatan sendiri → sebagian sirkular);
  ISO format lain (2352 byte/CSO/CHD) tidak didukung.

## Langkah berikutnya
1. Pengguna menjalankan perintah Termux (di balasan) → kirim `ls.txt`, `boot.txt`, dan ELF hasil ekstrak.
2. Tahap 1: analisis ELF nyata (segmen, entry, string SDK/versi, ukuran kode), perbaiki parser bila ISO nyata beda dari sintetis.
3. Tahap 2: disassembler R5900 (jangan lompat ke recompiler sebelum itu).
