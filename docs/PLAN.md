# Rencana porting native — Tony Hawk's Downhill Jam (PS2) → Android

Jujur soal skala: tanpa source code, "port native" dari ISO berarti **static recompilation**
(MIPS R5900 → C/C++ → dikompilasi NDK) + runtime yang menggantikan perangkat keras PS2.
Itu bukan emulator generik, tapi tetap butuh sebagian besar komponennya. Tidak ada jaminan hasil
atau jadwal; setiap tahap harus dibuktikan dengan log dari HP.

## Tahap
0. **Ekstrak** ELF boot dari ISO (alat: `tools/ps2iso.py`) — SELESAI (v0.1, diuji ISO sintetis).
1. **Analisis ELF**: segmen, entry, string versi SDK, daftar fungsi, pola syscall/SIF-RPC/IOP.
2. **Disassembler R5900** (integer + MMI + COP1/COP2) sebagai alat analisis, diuji vs sumber primer.
3. **Recompiler**: MIPS → C per fungsi; ditangani: delay slot, jump table, fungsi tak terdeteksi.
4. **Runtime**: memori EE (32 MB), syscall kernel EE, DMA, timer, interupsi (VBlank).
5. **IOP/CD/SPU2 HLE**: baca file dari ISO, audio. Modul IRX game perlu dianalisis.
6. **VU1 + GS → OpenGL ES**: bagian TERBERAT. Di sinilah resolusi bisa dinaikkan di atas 1x
   karena renderer milik sendiri (menjawab keluhan grafik 1x buram) — tetapi hanya setelah tahap 1–5.
7. Input, UI, penyimpanan, optimasi untuk Helio G85.

## Risiko yang sudah diketahui (belum diverifikasi ke game ini)
- Game Neversoft biasanya memakai VU1 microcode untuk geometri → perlu recompile/HLE VU1.
- Kode bisa dimuat dinamis (overlay) → recompile statis tidak cukup; butuh deteksi saat runtime.
- Performa G85 setelah semua selesai tidak bisa dipastikan sekarang.
