# AI Usage — Pulse-OS

## Tujuan dokumen

Dokumen ini merangkum penggunaan AI untuk pengerjaan Pulse-OS berdasarkan konteks percakapan dan perubahan yang tercatat. Ini rangkuman, bukan transkrip verbatim. Riwayat yang tidak tersedia penuh tidak direka sebagai kutipan atau kejadian terperinci.

## Peran AI

AI dipakai sebagai asisten coding untuk:

- meninjau struktur repo, kode kernel, Makefile, brief, dan kriteria tugas;
- mengusulkan serta menerapkan perubahan terbatas pada CLI, integrasi build, dan demo `demo-igd`;
- membantu menyusun tahapan kerja dan audit bukti pengujian;
- menjalankan build/QEMU dan membaca hasil aktual;
- memperbarui brief proyek sesuai status yang diuji;
- membantu menyiapkan branch publikasi tanpa menyertakan `brief/` atau dokumen Markdown yang tidak diizinkan.

Keputusan ruang lingkup, penerimaan hasil, dan koreksi arah tetap ditentukan pemilik proyek. AI tidak menggantikan pemahaman, pemeriksaan kode, atau tanggung jawab tim.

## Ringkasan kontribusi dan percakapan

1. Pemulihan dan audit awal
   - Meninjau persyaratan Mini OS dan subsistem yang tersedia: task/scheduler, sinkronisasi, allocator, VFS, RBAC, CLI, serta jalur boot.
   - Memulihkan build yang sebelumnya gagal karena target object interrupt tidak tersedia; kemudian meninjau integrasi interrupt/PIT yang ada pada source.
   - Mencatat bahwa hasil build atau exit QEMU sendiri tidak cukup untuk menyatakan semua kriteria terpenuhi.

2. Pengujian subsistem
   - Membantu menjalankan QEMU untuk command subsystem seperti `memtest`, `meminfo`, `vfstest`, `protecttest`, `synctest`, `deadlocksafe`, dan shutdown.
   - Hasil lama yang tercatat: 29 `[PASS]`, 0 `[FAIL]`; shared counter tanpa lock `50` dari expected `100`, dengan mutex `100`.
   - Mengingatkan bahwa counter tersebut menunjukkan interleaving kooperatif, bukan race CPU paralel.
   - Mengisolasi pembahasan `deadlocktest` karena skenario dapat macet; pemakaian harus dibatasi dengan timeout.
   - Membedakan scheduler priority queue dari round-robin serta mensyaratkan bukti runtime sebelum mengklaim preemption.

3. Demo terpadu IGD
   - Menggunakan konsep brief IGD sebagai batas desain: satu command demo dengan pasien sintetis, VFS, scheduler, thread, sinkronisasi, allocator, kontrol akses, dan cleanup.
   - Membantu memperluas `demo-igd` agar menjalankan lima bagian: RBAC, allocator/VFS, scheduler/thread, uji timer, serta sinkronisasi/deadlock/cleanup.
   - Menambahkan atau merapikan output bukti seperti dispatch aktual, state thread, statistik memori, pembersihan fixture, dan serial output.
   - Pengguna menyatakan demo sudah berfungsi; setelah itu AI menjalankan ulang verifikasi pada binary terkini.

4. Verifikasi runtime terakhir yang tercatat
   - Build: `make -B` berhasil.
   - Perintah QEMU menjalankan `demo-igd` dan `shutdown` dengan serial headless.
   - Log lokal: `/tmp/pulse-demo-igd-limited.log`.
   - Output yang diperiksa: QEMU exit `0`, marker `SELURUH 5 SEKSI DEMO & UJI IGD SELESAI DENGAN SUKSES`, 46 `[PASS]`, 0 `[FAIL]`.
   - Log mencakup dispatch `KRITIS > SERIOUS > STABIL`, hybrid/FIFO test, thread-pool exhaustion, thread WAITING → READY dan TERMINATED, test timer yang melaporkan PASS, shared counter, mitigasi deadlock aman, allocator/VFS tests, serta penggunaan memori `0 / 64 / 0 bytes` setelah cleanup.
   - Bukti ini berlaku pada skenario yang dijalankan. Tidak membuktikan SMP safety atau keamanan seluruh kemungkinan context-switch.

5. Brief dan publikasi
   - Memperbarui seluruh lima file `brief/*.md` agar status, bukti demo, batasan, dan sisa tugas sesuai run terkini.
   - Pengguna meminta agar push mengecualikan `brief/` dan file `.md` lain selain README serta AI usage.
   - Karena `main` lokal divergen dari remote, AI membuat branch terpisah `publish-pulse-os` dari `origin/main` dan mem-push branch itu. Remote GitHub mengonfirmasi ref pada commit `5522a8b32fc4cc26e07db99194329752ce664c66`.
   - Branch tersebut hanya membawa commit dasar remote terbaru; perubahan demo lokal tidak ikut masuk. Tidak ada klaim bahwa kerja demo lokal telah dipush.

## Batasan dan pekerjaan tersisa

- `/tmp/pulse-demo-igd-limited.log` adalah berkas lokal sementara; salin ke lokasi artefak laporan bila bukti harus dibagikan atau diarsipkan.
- Uji input CLI overflow belum tercakup dalam run terakhir.
- `deadlocktest` yang sengaja hang belum dijalankan dalam run terkini; bila diperlukan, jalankan terisolasi dengan timeout.
- Scheduler memakai binary min-heap yang dibangun ulang saat seleksi, bukan persistent ready queue.
- Timer test demo melaporkan PASS untuk skenario tersebut; jangan memperluas klaim ke SMP atau semua jalur interrupt.
- RBAC merupakan kontrol akses software, bukan autentikasi atau isolasi ring-3/hardware.
- IGD hanyalah simulasi edukasi, bukan alat medis.

## Prinsip penggunaan AI

- Tinjau perubahan dan output tool aktual sebelum menerima klaim.
- Jangan menandai kriteria lulus hanya karena kode mencetak PASS; cocokkan dengan log runtime.
- Jangan menganggap build/QEMU exit `0` sebagai bukti semua acceptance.
- Pertahankan perubahan lokal yang tidak terkait; jangan reset, clean, stash, commit, atau push tanpa ruang lingkup yang jelas.
- Dokumentasikan kontribusi AI secara akurat dan jangan mengarang detail percakapan yang tidak tersimpan.

Dokumen ini digenerate langsung oleh AI yang kami gunakan
