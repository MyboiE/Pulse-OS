# Pulse-OS

```text
  ██████╗ ██╗   ██╗██╗     ███████╗███████╗       ██████╗ ███████╗
  ██╔══██╗██║   ██║██║     ██╔════╝██╔════╝      ██╔═══██╗██╔════╝
  ██████╔╝██║   ██║██║     ███████╗█████╗  █████ ██║   ██║███████╗
  ██╔═══╝ ██║   ██║██║     ╚════██║██╔══╝  ╚════ ██║   ██║╚════██║
  ██║     ╚██████╔╝███████╗███████║███████╗      ╚██████╔╝███████║
  ╚═╝      ╚═════╝ ╚══════╝╚══════╝╚══════╝       ╚═════╝ ╚══════╝
```

Bukan Distribusi Linux, bukan juga Sistem Operasi yang umum. **Pulse-OS** adalah sistem operasi edukatif berbasis kernel **x86 32-bit bare-metal (Protected Mode, Ring 0)** yang dibangun dari nol menggunakan bahasa **C** dan **Assembly (NASM)**.

OS ini dikembangkan sebagai proyek tugas besar mata kuliah Sistem Operasi untuk memahami implementasi subsistem kernel modern (proses, penjadwalan, sinkronisasi, alokasi memori, sistem berkas, dan proteksi) yang diterapkan langsung pada studi kasus **Sistem Manajemen Instalasi Gawat Darurat (IGD) Rumah Sakit**.

Kernel di-boot melalui standar **Multiboot**, sehingga dapat dijalankan langsung pada emulator **QEMU** maupun perangkat fisik via **GRUB Bootable ISO**.

Versi saat ini: **v1.0.0 (Release)**

---

## Fitur Utama Kernel

Pulse-OS mengimplementasikan 8 komponen arsitektur sistem operasi bare-metal:

1. **Preemptive Priority Scheduler (Multi-Level Binary Min-Heap)**
   - Algoritma penjadwalan dua tingkat: 3 kelas triase utama (`0 = KRITIS`, `1 = SERIOUS`, `2 = STABIL`).
   - *Intra-class tie breaking* menggunakan kalkulasi bobot *hybrid score* (sisa waktu eksekusi & kebutuhan *resource*) dengan *fallback* FIFO deterministik.
   - Terhubung langsung ke hardware interrupt timer **PIT (Programmable Interval Timer) IRQ0 (Vector 0x20)** untuk preemptive context switching tanpa simulasi buatan.

2. **Manajemen Thread & 5 Siklus Hidup (Lifecycle TCB)**
   - Setiap thread memiliki struktur *Thread Control Block* (TCB) dan alokasi stack mandiri.
   - Mendukung transisi lengkap 5 status: `NEW` $\rightarrow$ `READY` $\rightarrow$ `RUNNING` $\rightarrow$ `WAITING` $\rightarrow$ `TERMINATED`.
   - Mekanisme *thread pool exhaustion fail-safe* yang aman tanpa menyebabkan kernel panic.

3. **Primitif Sinkronisasi (Mutex & Semaphore)**
   - Mutex dengan aturan *Strict Thread Ownership* (hanya thread pemilik yang berhak melepaskan lock).
   - Antrean tunggu (*wait queue*) dengan mekanisme *Direct Handoff* untuk mencegah *lost wake-up* dan *priority inversion*.
   - Demonstrasi uji *race condition* (shared counter tanpa lock menghasilkan nilai inkonsisten vs dengan mutex menghasilkan nilai konsisten `100`).

4. **Mitigasi Deadlock (Global Lock Ordering)**
   - Uji skenario deadlock alami terisolasi (`deadlocktest`) untuk membuktikan kondisi *circular wait* antar 2 thread dan 2 lock.
   - Solusi pencegahan deadlock deterministik (`deadlocksafe`) menggunakan aturan hierarki kunci (*Global Lock Ordering: Lock A $\rightarrow$ Lock B*).

5. **Virtual File System (In-Memory RAMDisk VFS)**
   - File system in-memory tanpa dependensi disk fisik.
   - Operasi CRUD file teks lengkap: membuat file (`create`), membaca file (`cat`), menulis data (`write`), menghapus file (`rm`), dan melihat daftar file (`ls`).
   - Validasi batas ukuran nama berkas, kapasitas per file, alokasi blok berkas, dan buffer overrun.

6. **Role-Based Access Control (RBAC & Proteksi File)**
   - Manajemen peran ganda: `ROLE_VISITOR_ADMIN` (*Visitor*) dan `ROLE_EMERGENCY_RECEPTION` (*Emergency Reception*).
   - Proteksi berbasis *namespace* VFS: file medis darurat (`patient-*`) hanya dapat dibuat, dibaca, ditulis, dan dihapus oleh peran `emergency`. File umum (`visitor-*`) dapat diakses oleh kedua peran.
   - Penggantian peran secara dinamis melalui shell CLI.

7. **Alokator Memori Dinamis (Heap Memory Manager)**
   - Alokator heap *first-fit* dengan fungsi `kmalloc` dan `kfree`.
   - Fitur *8-byte boundary alignment*, *double-free protection*, dan *block coalescing* (penggabungan blok bebas bersebelahan untuk mencegah fragmentasi).
   - Penanganan *Out-of-Memory (OOM)* yang aman: mengembalikan `NULL` tanpa menyebabkan kernel crash/reboot mendadak.

8. **Dual I/O, Scroll VGA & Interactive CLI**
   - Output visual simultan: menampilkan teks ke layar **VGA Text Mode (80x25)** dan sekaligus mirror ke **Serial Port COM1 (0x3F8)** untuk kemudahan debugging dan logging otomatis.
   - Navigasi layar VGA: mendukung riwayat tampilan layar dengan scroll **Page Up** / **Page Down**.
   - Shell CLI interaktif dengan parser perintah, riwayat perintah (`logs` / `history`), logo bootloader, restart CPU via controller keyboard, dan ACPI/QEMU shutdown.

9. **Grand Demo Terpadu: `demo-igd`**
   - Satu perintah orkestrasi yang menyatukan seluruh subsistem ke dalam **5 Seksi Pengujian Deterministik**:
     * **[Seksi 1/5]** RBAC & Hak Akses (Uji peran Visitor vs Emergency, proteksi namespace file VFS).
     * **[Seksi 2/5]** Alokator Heap & RAMDisk (Uji unit alokasi memori, edge case VFS, alokasi dinamis, dan penyiapan 3 file rekam medis pasien).
     * **[Seksi 3/5]** Scheduler & Thread (Uji kehabisan thread pool, hybrid FIFO tie-break, eksekusi 3 thread pasien dengan prioritas `KRITIS > SERIOUS > STABIL`, dan pembuktian 5 status lifecycle).
     * **[Seksi 4/5]** Preemptive CPU Scheduling (Verifikasi hardware interrupt timer IRQ0 & preemptive context switch).
     * **[Seksi 5/5]** Sinkronisasi, Mitigasi Deadlock & Pembersihan (Mutual exclusion ruang tindakan, uji race condition, mitigasi deadlock, pembersihan fixture VFS, serta pembuktian *Zero Memory Leak: 0 / 64 / 0 bytes*).

---

## Struktur Proyek

```text
Pulse-OS/
├── boot/
│   ├── boot.asm            # Entry point multiboot 32-bit & inisialisasi stack
│   ├── interrupt.asm       # ISR assembly wrapper & handler IRQ hardware (PIT, Keyboard)
│   └── linker.ld           # Linker script kernel (memuat kernel pada alamat fisik 1 MB)
├── drivers/
│   ├── vga.c               # Driver VGA Text Mode 80x25 dengan buffer & scroll history
│   ├── serial.c            # Driver UART Serial COM1 (0x3F8) untuk logging stdio
│   └── keyboard.c          # Driver Keyboard PS/2 (scan code set 1 ke ASCII)
├── kernel/
│   ├── include/            # Header definisi subsistem kernel
│   │   ├── kernel.h        # Tipe data dasar, I/O port, dan status sistem
│   │   ├── cli.h           # Prototipe shell parser dan antarmuka CLI
│   │   ├── task.h          # TCB, priority queue, status thread, scheduler
│   │   ├── sync.h          # Mutex, semaphore, wait queue, lock ordering
│   │   ├── memory.h        # Heap memory allocator (kmalloc, kfree, stats)
│   │   ├── vfs.h           # Virtual File System RAMDisk CRUD
│   │   └── protect.h       # Role-Based Access Control (RBAC) & proteksi namespace
│   └── src/                # Implementasi logika kernel
│       ├── main.c          # Kernel entry point, inisialisasi GDT, IDT, PIC, dan CLI
│       ├── cli.c           # Parser shell, eksekusi perintah, dan orkestrasi demo-igd
│       ├── task.c          # Multi-level priority binary heap, TCB, context switch
│       ├── sync.c          # Mutex ownership, wait queues, dan pengujian sinkronisasi
│       ├── memory.c        # First-fit allocator, coalescing, dan proteksi OOM
│       ├── vfs.c           # In-memory RAMDisk file storage dan edge case tests
│       ├── protect.c       # Logika otorisasi RBAC dan verifikasi hak akses
│       └── interrupt.c     # Inisialisasi IDT, PIC remapping, dan handler C IRQ0/IRQ1
├── scripts/
│   └── grub.cfg            # Konfigurasi GRUB untuk pembuatan media bootable ISO
├── Makefile                # Resep kompilasi GCC, NASM, LD, dan eksekusi QEMU
└── README.md               # Dokumentasi lengkap proyek
```

---

## Prasyarat Lingkungan

| Perangkat Lunak | Kegunaan |
|-----------------|----------|
| `gcc` (dukungan `-m32`) | Kompilator kode C 32-bit freestanding |
| `nasm` | Assembler x86 untuk berkas bootloader & ISR assembly |
| `ld` (GNU binutils) | Linker objek 32-bit (`elf_i386`) |
| `make` | Automasi build |
| `qemu-system-x86_64` | Emulator eksekusi kernel x86 |
| `xorriso`, `grub-pc-bin` | *(Opsional)* Pembuatan berkas ISO bootable GRUB |

> **Perhatian:** Makefile menghasilkan binary **ELF 32-bit** (`-m32`). Proses kompilasi harus dijalankan pada lingkungan **Linux** (Native atau WSL2 di Windows).

---

## Panduan Instalasi & Eksekusi

### A. Di Lingkungan Linux (Ubuntu / Debian / Mint)

1. **Pasang paket dependensi:**
   ```bash
   sudo apt update
   sudo apt install -y build-essential gcc-multilib nasm make qemu-system-x86 git
   # Opsional jika ingin membuat berkas ISO:
   sudo apt install -y grub-pc-bin grub-common xorriso mtools
   ```

2. **Kompilasi Kernel:**
   ```bash
   make clean   # Membersihkan objek lama
   make         # Melakukan kompilasi dan linking -> menghasilkan mini-os.bin
   ```

3. **Jalankan di QEMU:**
   ```bash
   make run
   ```
   *Jendela QEMU akan muncul bersamaan dengan prompt shell `Pulse-OS>`. Input dan output juga terhubung langsung ke terminal tempat perintah dijalankan via serial port.*

---

### B. Di Lingkungan Windows (Menggunakan WSL2)

1. Buka **PowerShell (Run as Administrator)** dan pasang WSL Ubuntu jika belum ada:
   ```powershell
   wsl --install -d Ubuntu
   ```
2. Buka aplikasi **Ubuntu**, lalu pasang paket dependensi kompilasi:
   ```bash
   sudo apt update
   sudo apt install -y build-essential gcc-multilib nasm make qemu-system-x86 git
   ```
3. Pindahkan atau clone repository ke direktori home Linux (`~/Pulse-OS`), lalu jalankan:
   ```bash
   make clean && make
   make run
   ```
4. **Menjalankan Tanpa Jendela Grafis (Headless / Terminal Only):**
   ```bash
   make run QEMU_FLAGS="-nographic"
   ```
   *(Untuk keluar dari mode nographic QEMU, tekan `Ctrl + A` lalu tekan `X`)*.

---

## Perintah Makefile

| Perintah | Deskripsi |
|----------|-----------|
| `make` | Kompilasi seluruh berkas C dan Assembly menjadi kernel `mini-os.bin` |
| `make run` | Kompilasi otomatis lalu menjalankan kernel di QEMU dengan grafis + serial |
| `make mini-os.iso` | Mengemas kernel menjadi citra ISO bootable berbasis GRUB |
| `make run-iso` | Membuat dan menjalankan berkas `mini-os.iso` langsung di QEMU |
| `make clean` | Menghapus seluruh file biner dan objek hasil build (`.o`, `.bin`, `.iso`) |

---

## Daftar Perintah Shell CLI (`Pulse-OS>`)

Saat berada di prompt shell `Pulse-OS>`, perintah berikut dapat digunakan:

### 1. Skenario Pengujian Terpadu (Grand Demo)
| Perintah | Deskripsi |
|----------|-----------|
| `demo-igd` | Menjalankan **Grand Demo 5 Seksi Terpadu** yang menguji seluruh syarat minimum sistem operasi (RBAC, VFS, Memory Allocator, Preemptive Priority Scheduler, Mutex, dan verifikasi *Zero Memory Leak*). |

### 2. Pengujian Deadlock Terisolasi
| Perintah | Deskripsi |
|----------|-----------|
| `deadlocksafe` | Menjalankan demonstrasi resolusi deadlock menggunakan *Global Lock Ordering* (kedua thread selesai dengan aman tanpa *circular wait*). |
| `deadlocktest` | Menjalankan simulasi skenario deadlock alami 2 thread & 2 mutex (sistem sengaja mengalami *hang* terisolasi untuk membuktikan *circular wait*). |

### 3. Operasi File System (VFS RAMDisk) & Kontrol Akses (RBAC)
| Perintah | Deskripsi |
|----------|-----------|
| `role` | Menampilkan peran aktif saat ini (`Visitor` atau `Emergency Reception`). |
| `role <visitor\|emergency>` | Mengubah peran aktif pengguna di dalam sistem. |
| `ls` | Menampilkan daftar seluruh berkas yang tersimpan di RAMDisk VFS. |
| `create <nama_file>` | Membuat berkas baru di RAMDisk *(terproteksi RBAC jika berawalan `patient-*`)*. |
| `cat <nama_file>` | Membaca dan menampilkan isi teks berkas. |
| `write <nama_file> <data>` | Menulis atau menimpa data teks ke dalam berkas. |
| `rm <nama_file>` | Menghapus berkas dari RAMDisk. |

### 4. Sistem & Utilitas
| Perintah | Deskripsi |
|----------|-----------|
| `help` | Menampilkan ringkasan daftar perintah yang didukung. |
| `version` | Menampilkan informasi versi dan arsitektur kernel Pulse-OS. |
| `meminfo` | Menampilkan statistik penggunaan memori heap (kapasitas terpakai & tersedia). |
| `scroll` | Menampilkan panduan navigasi scroll layar VGA menggunakan tombol **Page Up** / **Page Down**. |
| `logs` / `history` | Menampilkan riwayat perintah yang telah diketikkan sebelumnya. |
| `clear` | Membersihkan layar VGA dan menampilkan kembali logo Pulse-OS. |
| `restart` | Melakukan reboot / mulai ulang sistem secara hardware via controller keyboard. |
| `shutdown` / `poweroff` | Mematikan sistem secara aman (ACPI / QEMU power exit). |

---

## Skenario Pengujian `demo-igd`

Untuk melihat demonstrasi lengkap kemampuan kernel, cukup jalankan satu perintah:

```text
Pulse-OS> demo-igd
```

Skenario ini akan membimbing penguji melalui 5 seksi interaktif (tekan **ENTER** pada setiap langkah atau ketik `q` untuk membatalkan):
1. **[SEKSI 1/5] RBAC & Hak Akses:** Menguji matriks izin peran `Visitor` vs `Emergency Reception`, penolakan akses `Visitor` terhadap file darurat `patient-*`, dan validasi peran invalid.
2. **[SEKSI 2/5] Alokator Heap & RAMDisk:** Menguji unit alokator memori (*alignment*, *double-free*, *coalescing*, *OOM safety*), penanganan *edge-case* VFS (nama duplikat, buffer overflow, kapasitas penuh), serta alokasi dinamis 3 berkas rekam medis pasien.
3. **[SEKSI 3/5] Preemptive Priority Scheduler & Threads:** Menguji fail-safe kehabisan pool thread, registrasi 3 thread pasien dengan prioritas triase berbeda, dispatch deterministik (`KRITIS > SERIOUS > STABIL`), dan transisi lengkap 5 status siklus hidup thread (`NEW`, `READY`, `RUNNING`, `WAITING`, `TERMINATED`).
4. **[SEKSI 4/5] Preemption CPU via Hardware Timer:** Memvalidasi aliran interkoneksi interupsi `IRQ0 -> timer_irq_handler() -> scheduler_tick()` dan membuktikan context switch preemptive.
5. **[SEKSI 5/5] Sinkronisasi, Deadlock & Cleanup:** Menguji proteksi ruang tindakan via Mutex strict ownership, verifikasi antrean waiter & handoff langsung, uji race condition counter (tanpa lock vs dengan mutex), mitigasi deadlock via *Global Lock Ordering*, pembersihan seluruh resource VFS/memori, dan verifikasi akhir *Zero Memory Leak* (`0 / 64 / 0 bytes`).

---

## Lisensi & Hak Cipta

Proyek ini dikembangkan untuk tujuan edukasi pada Tugas Besar Praktikum Sistem Operasi. Seluruh kode kernel, driver, dan pengujian bebas digunakan dan dipelajari untuk keperluan akademis.
