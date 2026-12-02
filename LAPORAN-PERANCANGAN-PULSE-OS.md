# Laporan dan Hasil Perancangan Pembuatan Pulse-OS: Sistem Operasi dengan Implementasi Skenario Gawat Darurat di IGD (Instalasi Gawat Darurat)

---

## Ringkasan Eksekutif

Laporan ini menyajikan dokumentasi perancangan, implementasi, dan pengujian dari **Pulse-OS**, sebuah sistem operasi monolitik edukatif berbasis arsitektur **x86 32-bit bare-metal (Protected Mode, Ring 0)**. Pulse-OS dirancang secara khusus untuk mengimplementasikan dan membuktikan konsep-konsep fundamental sistem operasi modern—mencakup *bootstrapping*, manajemen proses/thread, penjadwalan CPU preemptive, primitif sinkronisasi, mitigasi *deadlock*, alokasi memori dinamis, *virtual file system* (VFS), dan keamanan kontrol akses berbasis peran (RBAC)—yang seluruhnya diintegrasikan ke dalam studi kasus nyata: **Sistem Manajemen dan Penanganan Pasien di Instalasi Gawat Darurat (IGD) Rumah Sakit**.

Pengujian menyeluruh dilakukan pada emulator QEMU dengan mengonsolidasikan seluruh subsistem ke dalam satu skenario orkestrasi terpadu (**`demo-igd`**) yang terdiri atas 5 seksi pengujian deterministik, serta pengujian isolasi deadlock (`deadlocktest` dan `deadlocksafe`). Seluruh 8 syarat minimum perancangan sistem operasi berhasil dipenuhi dengan predikat **100% Lolos**, bebas dari kebocoran memori (*Zero Memory Leak: 0 / 64 / 0 bytes*), dan tervalidasi secara nyata melalui interupsi hardware timer PIT (IRQ0).

---

## DAFTAR ISI

- [Ringkasan Eksekutif](#ringkasan-eksekutif)
- [BAB I PENDAHULUAN](#bab-i-pendahuluan)
  - [1.1 Deskripsi Singkat Pulse-OS](#11-deskripsi-singkat-pulse-os)
  - [1.2 Bahasa Pemrograman, Toolchain, dan Lingkungan Pengujian](#12-bahasa-pemrograman-toolchain-dan-lingkungan-pengujian)
- [BAB II RANCANGAN & IMPLEMENTASI](#bab-ii-rancangan--implementasi)
  - [2.1 Diagram Arsitektur Pulse-OS](#21-diagram-arsitektur-pulse-os)
  - [2.2 Struktur Data dan Algoritma yang Digunakan](#22-struktur-data-dan-algoritma-yang-digunakan)
  - [2.3 Proses Kerja Setiap Komponen dalam Pulse-OS](#23-proses-kerja-setiap-komponen-dalam-pulse-os)
- [BAB III PENGUJIAN DAN HASIL](#bab-iii-pengujian-dan-hasil)
  - [3.1 Skenario Pengujian](#31-skenario-pengujian)
  - [3.2 Hasil Pengujian dan Pembahasan](#32-hasil-pengujian-dan-pembahasan)
- [BAB IV KESIMPULAN DAN SARAN](#bab-iv-kesimpulan-dan-saran)
  - [4.1 Kesimpulan](#41-kesimpulan)
  - [4.2 Saran dan Pengembangan Lanjutan](#42-saran-dan-pengembangan-lanjutan)
- [DAFTAR PUSTAKA](#daftar-pustaka)

---

# BAB I PENDAHULUAN

### 1.1 Deskripsi Singkat Pulse-OS

**Pulse-OS** adalah sistem operasi bare-metal mandiri (*standalone bare-metal operating system*) yang berjalan pada arsitektur prosesor x86 32-bit (IA-32) dalam modus terlindungi (*Protected Mode* tanpa paging, privilege level Ring 0). Pulse-OS **bukan merupakan distribusi Linux**, bukan turunan Unix, dan bukan pula program simulasi yang dieksekusi di atas sistem operasi lain (*user-space emulator*). Kernel Pulse-OS dimuat langsung ke memori fisik melalui standar bootloader **Multiboot Specification**, menjadikannya dapat di-boot secara langsung pada komputer fisik maupun mesin virtual seperti QEMU, VirtualBox, dan VMware.

Latar belakang perancangan Pulse-OS berangkat dari kebutuhan akademis untuk mengontekstualisasikan teori-teori abstrak dalam mata kuliah Sistem Operasi—seperti *concurrency*, *race conditions*, *deadlock*, *priority inversion*, dan *fragmentasi memori*—ke dalam sebuah domain aplikasi yang menuntut keandalan tinggi dan determinisme waktu nyata. Domain yang dipilih adalah **Instalasi Gawat Darurat (IGD) Rumah Sakit**.

Dalam Pulse-OS, abstraksi sistem operasi dipetakan secara harmonis ke dalam entitas operasional IGD:
1. **Pasien Medis dimodelkan sebagai Kernel Threads:** Setiap pasien yang tiba di IGD direpresentasikan oleh sebuah *Thread Control Block* (TCB) dengan status siklus hidup mandiri.
2. **Kategori Triase Medis dimodelkan sebagai Priority Class:** Tingkat kegawatan pasien diterjemahkan menjadi kelas prioritas penjadwalan CPU (`0 = KRITIS / Resusitasi Merah`, `1 = SERIOUS / Kuning`, `2 = STABIL / Hijau`).
3. **Ruang Tindakan Bersama dimodelkan sebagai Shared Critical Section:** Ruang medis kritis hanya dapat dimasuki oleh satu dokter/pasien pada satu waktu, diproteksi menggunakan primitif sinkronisasi **Mutex dengan Strict Thread Ownership**.
4. **Alat Medis Bersama dimodelkan sebagai Resource Lock Berjenjang:** Menggambarkan potensi *deadlock* saat beberapa tindakan membutuhkan dua alat medis sekaligus, serta pembuktian mitigasinya via **Global Lock Ordering**.
5. **Rekam Medis Pasien dimodelkan sebagai Berkas VFS RAMDisk:** Berkas teks in-memory (`patient-*.txt`) menyimpan riwayat diagnosis, unit kerja, dan alokasi sumber daya.
6. **Otorisasi Petugas dimodelkan sebagai Software Role-Based Access Control (RBAC):** Pemisahan hak akses antara staf medis (`ROLE_EMERGENCY_RECEPTION`) yang berhak memanipulasi rekam medis darurat dan pengunjung umum (`ROLE_VISITOR_ADMIN`) yang dibatasi hanya pada berkas publik (`visitor-*.txt`).

---

### 1.2 Bahasa Pemrograman, Toolchain, dan Lingkungan Pengujian

Pembangunan sistem operasi bare-metal membutuhkan kendali mutlak atas tata letak memori fisik, register prosesor, serta instruksi I/O level mesin. Oleh karena itu, Pulse-OS dibangun menggunakan kombinasi dua bahasa pemrograman tingkat rendah tanpa pustaka standar C (*freestanding environment*).

#### 1. Bahasa Pemrograman
* **C (Dialek GNU C99 / Freestanding):** Digunakan untuk mengimplementasikan ~90% logika kernel, meliputi pengatur memori (*heap allocator*), algoritma antrean penjadwalan (*binary min-heap*), primitif sinkronisasi (*mutex* dan *semaphore*), *virtual file system*, parser *command line interface* (CLI), dan driver perangkat periferal. Seluruh pustaka standar C (`glibc`, `stdio.h`, `stdlib.h`) ditiadakan (`-ffreestanding`); fungsi manipulasi string, memori, dan konversi angka diimplementasikan secara mandiri di dalam kernel.
* **x86 Assembly (NASM - Netwide Assembler, Sintaks Intel):** Digunakan pada lapisan paling awal (*entry point*) untuk menangani instruksi yang tidak dapat diekspresikan dalam C standar. Komponen assembly mencakup:
  - Header Multiboot (magic numbers, flags, checksum).
  - Peralihan stack awal (*bootstrap stack* 16 KB).
  - Pemuatan tabel deskriptor global (*Global Descriptor Table* / GDT) dan pemuatan tabel interupsi (*Interrupt Descriptor Table* / IDT).
  - Pembungkus rutin layanan interupsi (*Interrupt Service Routine* / ISR assembly stubs) yang melakukan penyimpanan dan pemulihan konteks register CPU (`pusha`/`popa`).
  - Mekanisme pergantian konteks thread tingkat rendah (`context_switch`).

#### 2. Toolchain Kompilasi dan Build System
Kompilasi dilakukan dengan rantai perkakas (*toolchain*) standar GNU pada arsitektur target x86 32-bit:
* **Compiler:** `gcc -m32 -ffreestanding -O2 -Wall -Wextra -Ikernel/include`
  - `-m32`: Menghasilkan instruksi mesin 32-bit x86.
  - `-ffreestanding`: Menginstruksikan kompilator bahwa program berjalan tanpa OS host dan tanpa pustaka `libc` standar (hanya header bawaan kompilator seperti `<stddef.h>` dan `<stdint.h>`).
  - `-O2`: Optimasi kode biner untuk eksekusi kernel yang cepat dan ringkas.
* **Assembler:** `nasm -f elf32`
  - Menghasilkan berkas objek dalam format ELF (*Executable and Linkable Format*) 32-bit.
* **Linker:** `ld -m elf_i386 -T boot/linker.ld`
  - Menggabungkan berkas objek assembly dan C sesuai konfigurasi skrip linker.
  - **Peta Memori Linker (`boot/linker.ld`):** Kernel diletakkan pada alamat fisik **`0x00100000` (1 MB)** untuk menghindari wilayah memori konvensional (*Real Mode IVT*, BDA, dan area VGA buffer `0xA0000 - 0xFFFFF`). Seluruh seksi kode (`.text`), data read-only (`.rodata`), data terinisialisasi (`.data`), dan data belum terinisialisasi (`.bss`) diatur dengan perataan halaman 4096 byte (*4 KB alignment*).
* **Build System:** `GNU Make` melalui [Makefile](file:///home/myboie/Documents/Coding%20project/Kulyah/SO/Pulse-OS/Makefile) otomatis yang mendukung kompilasi inkremental, pembersihan objek (`make clean`), pembuatan ISO GRUB (`make mini-os.iso`), dan eksekusi langsung ke emulator (`make run`).

#### 3. Lingkungan Pengujian dan Emulasi
* **Emulator Utama:** `qemu-system-x86_64`
  - Mensimulasikan CPU x86-64 dalam kompatibilitas 32-bit penuh.
  - Meniru periferal standar IBM PC: Programmable Interval Timer (Intel 8254 PIT), Programmable Interrupt Controller (Intel 8259 PIC master & slave), pengontrol keyboard PS/2 (Intel 8042), adapter grafis VGA teks standar, dan port serial UART 16550 (COM1).
* **Konfigurasi Eksekusi QEMU:**
  - `QEMU_FLAGS = -serial stdio -display gtk,zoom-to-fit=on`
  - Mendukung eksekusi tanpa display grafis (*headless mode*) untuk lingkungan server/CI/WSL via flag `QEMU_FLAGS="-nographic"`.
* **Sistem Operasi Host Pengembang:** Lingkungan Linux natif (Ubuntu 22.04 / Debian / Arch Linux) dan Windows 11 melalui subsystem WSL2 (Ubuntu).

---

# BAB II RANCANGAN & IMPLEMENTASI

### 2.1 Diagram Arsitektur Pulse-OS

Arsitektur Pulse-OS dirancang mengikuti model kernel monolitik berlapis (*layered monolithic architecture*). Pemisahan tanggung jawab (*separation of concerns*) dilakukan secara ketat antara perangkat keras, driver periferal, manajemen core kernel, dan antarmuka pengguna CLI.

```mermaid
flowchart TD
    subgraph Layer_Hardware["LAPISAN 1: HARDWARE EMULASI (QEMU / BARE-METAL x86)"]
        CPU["CPU x86 32-bit (Protected Mode Ring 0)"]
        PIT["8254 PIT Timer (~100 Hz, Channel 0)"]
        PIC["8259 PIC (Master 0x20..0x27, Slave 0x28..0x2F)"]
        RAM["Physical RAM (1 MB+ Base & Dynamic Heap)"]
        UART["UART 16550 Serial Port COM1 (0x3F8)"]
        KBD["PS/2 Keyboard Controller (Port 0x60 / 0x64)"]
        VGA["VGA Controller (VRAM Buffer 0xB8000)"]
    end

    subgraph Layer_Boot_HAL["LAPISAN 2: BOOTLOADER & HARDWARE ABSTRACTION LAYER (HAL)"]
        MBOOT["Multiboot Header & Entry Point (boot.asm)"]
        GDT_IDT["Tabel Deskriptor: GDT & IDT Setup"]
        ISR_STUB["Assembly ISR Wrappers (irq0_entry, irq1_entry)"]
        DRV_VGA["Driver VGA Text 80x25 (Scroll Buffer PageUp/Down)"]
        DRV_SERIAL["Driver Serial COM1 (Baud 38400, 8N1)"]
        DRV_KBD["Driver Keyboard PS/2 (Scan Code Set 1 -> ASCII)"]
    end

    subgraph Layer_Core_Kernel["LAPISAN 3: SUBSISTEM CORE KERNEL"]
        MEM["Alokator Heap Memori Dinamis (kmalloc / kfree, Coalescing)"]
        VFS_MOD["Virtual File System (RAMDisk In-Memory CRUD)"]
        RBAC["Role-Based Access Control & Namespace Guard"]
        SCHED["Preemptive Priority Scheduler (Binary Min-Heap)"]
        TCB_MGR["Thread & Process Manager (TCB Pool & Stack 4KB)"]
        SYNC_MGR["Primitif Sinkronisasi (Mutex Strict Ownership & Semaphore)"]
    end

    subgraph Layer_App_Shell["LAPISAN 4: ANTARMUKA PENGGUNA & PENGUJIAN"]
        CLI_SHELL["Interactive CLI Shell (Prompt: Pulse-OS>)"]
        GRAND_DEMO["Skenario Terpadu IGD (demo-igd: 5 Seksi Deterministik)"]
        DEADLOCK_TOOLS["Uji Deadlock Terisolasi (deadlocktest & deadlocksafe)"]
    end

    %% Relasi Antar-Lapisan
    PIT -->|Pulsa IRQ0| PIC
    KBD -->|Scan Code IRQ1| PIC
    PIC -->|Vektor Interupsi 0x20, 0x21| ISR_STUB
    MBOOT --> GDT_IDT --> ISR_STUB
    ISR_STUB -->|scheduler_tick| SCHED
    ISR_STUB -->|keyboard_handler| DRV_KBD

    CPU <--> TCB_MGR
    RAM <--> MEM
    VGA <--> DRV_VGA
    UART <--> DRV_SERIAL

    SCHED <-->|Pick / Preempt| TCB_MGR
    TCB_MGR <-->|Block / Wake| SYNC_MGR
    MEM <--> VFS_MOD
    VFS_MOD <--> RBAC

    DRV_VGA & DRV_SERIAL <--> CLI_SHELL
    DRV_KBD --> CLI_SHELL
    CLI_SHELL --> GRAND_DEMO
    CLI_SHELL --> DEADLOCK_TOOLS
    GRAND_DEMO --> SCHED & SYNC_MGR & VFS_MOD & MEM & RBAC
```

---

### 2.2 Struktur Data dan Algoritma yang Digunakan

#### 1. Algoritma Penjadwalan: Multi-Level Hybrid Binary Min-Heap
Pulse-OS menerapkan algoritma penjadwalan *Preemptive Priority Queue* berbasis pohon biner minimum (*Binary Min-Heap*). Min-Heap dipilih karena menjamin operasi pengambilan thread prioritas tertinggi (`heap_pop`) dalam waktu $O(1)$ dan penyisipan thread baru (`heap_push`) dalam $O(\log N)$.

* **Struktur Data Pohon Biner dalam Larik (Array-Based Heap):**
  Larik `ready_heap[MAX_THREADS]` menyimpan indeks thread aktif. Relasi indeks anak dan induk didefinisikan sebagai:
  $$\text{Parent}(i) = \left\lfloor \frac{i - 1}{2} \right\rfloor, \quad \text{Left}(i) = 2i + 1, \quad \text{Right}(i) = 2i + 2$$

* **Evaluasi Urutan Prioritas Tiga Tingkat (*is_higher_priority*):**
  Keputusan perbandingan dua thread ($T_A$ dan $T_B$) dilakukan secara hierarkis:
  1. **Tingkat 1 (Kelas Triase Medis):** Kelas nilai numerik lebih kecil memiliki hak mutlak.
     $$\text{Kelas Triase: } 0 \ (\text{KRITIS}) < 1 \ (\text{SERIOUS}) < 2 \ (\text{STABIL})$$
     Thread kelas KRITIS tidak dapat dikalahkan oleh thread kelas SERIOUS atau STABIL, berapapun beban kerja atau skor workload-nya (*non-preemptible by workload score*).
  2. **Tingkat 2 (Intra-Class Hybrid Workload Score):** Bila kelas triase sama, dihitung skor beban kerja gabungan berdasarkan sisa waktu eksekusi (*remaining work*) dan beban sumber daya (*resource load*):
     $$\text{norm\_time} = \min\left(100, \frac{\text{remaining\_work} \times 100}{10}\right)$$
     $$\text{norm\_res} = \min\left(100, \frac{\text{resource\_load} \times 100}{5}\right)$$
     $$\text{hybrid\_score} = \frac{60 \times \text{norm\_time} + 40 \times \text{norm\_res}}{100}$$
     Thread dengan $\text{hybrid\_score}$ lebih rendah dieksekusi lebih dulu.
  3. **Tingkat 3 (Tie-Breaker FIFO):** Bila kelas triase dan skor hybrid identik, digunakan penanda waktu kedatangan antrean (`enqueue_order`) sebagai pemecah seri deterministik.

#### 2. Struktur Data Thread Control Block (TCB)
Manajemen proses dan thread direpresentasikan oleh struktur `thread_t` di [kernel/include/task.h](file:///home/myboie/Documents/Coding%20project/Kulyah/SO/Pulse-OS/kernel/include/task.h):

```c
typedef enum {
    THREAD_NEW,        // Thread baru dialokasikan
    THREAD_READY,      // Berada di antrean Min-Heap, siap dieksekusi
    THREAD_RUNNING,    // Sedang memegang kendali register CPU
    THREAD_WAITING,    // Ditangguhkan (menunggu Mutex, I/O, atau Timer)
    THREAD_TERMINATED  // Eksekusi selesai, menunggu pembersihan TCB
} thread_state_t;

typedef struct {
    int id;                                // Pengenal unik (0..MAX_THREADS-1)
    char name[32];                         // Nama pengenal thread
    thread_state_t state;                  // Status siklus hidup saat ini
    unsigned int esp;                      // Simpanan register ESP saat context switch
    unsigned char stack[STACK_SIZE];       // Stack privat terisolasi (4096 byte)
    triage_priority_t triage_class;        // Kategori triase medis (0, 1, 2)
    int remaining_work;                    // Sisa durasi unit kerja simulasi
    int resource_load;                     // Kuantitas kebutuhan sumber daya
    int hybrid_score;                      // Nilai kalkulasi hybrid (0..100)
    unsigned int enqueue_order;            // Nomor tiket antrean FIFO
    int wait_ticks;                        // Sisa durasi tidur (-1 jika menunggu lock)
} thread_t;
```

#### 3. Primitif Sinkronisasi: Mutex & Wait Queue Direct Handoff
Untuk mencegah kondisi balapan (*race condition*) dan pemborosan CPU (*busy waiting*), Mutex diimplementasikan menggunakan antrean tidur:

```c
typedef struct {
    int locked;                            // Status kunci: 1 (dikunci), 0 (bebas)
    int owner_id;                          // Thread ID pemilik sah kunci
    int wait_queue[MAX_WAITERS];           // Circular array antrean tidur
    int wait_head;                         // Indeks kepala antrean
    int wait_tail;                         // Indeks ekor antrean
    int wait_count;                        // Jumlah thread yang tertidur
} mutex_t;
```
* **Strict Ownership:** Mutex memvalidasi `owner_id`. Thread asing yang memanggil `mutex_unlock()` langsung ditolak.
* **Direct Handoff Protocol:** Saat pemilik melepaskan kunci (`mutex_unlock`), kunci tidak dibiarkan mengambang untuk diperebutkan kembali secara acak. Kepemilikan langsung dialihkan kepada thread pertama pada antrean (`wait_queue[wait_head]`), statusnya diubah dari `THREAD_WAITING` menjadi `THREAD_READY`, dan scheduler diberitahu untuk memasukkannya kembali ke min-heap. Hal ini mengeliminasi masalah *lost wake-up* dan *thundering herd problem*.

#### 4. Alokator Heap Memori: First-Fit dengan Block Coalescing
Manajemen memori dinamis (`kmalloc`/`kfree`) bekerja di atas arena memori terdedikasi berukuran 1 MB (1.048.576 byte).

* **Header Blok Memori:**
  ```c
  typedef struct block_header {
      size_t size;                         // Ukuran payload blok dalam byte
      int is_free;                         // Flag status: 1 jika bebas, 0 jika terpakai
      struct block_header *next;           // Penunjuk ke blok berikutnya
  } block_header_t;
  ```
* **8-Byte Alignment:** Setiap permintaan ukuran dibulatkan ke kelipatan 8 byte terdekat:
  $$\text{aligned\_size} = (\text{size} + 7) \ \& \ \sim 7$$
  Guna menjamin efisiensi transfer data bus memori prosesor x86 32-bit.
* **Block Coalescing:** Saat fungsi `kfree(ptr)` dipanggil, alokator secara rekursif memeriksa apakah blok memori tetangga fisik di sebelah kanan berstatus bebas (`is_free == 1`). Jika ya, kedua blok digabungkan menjadi satu blok besar, mengeliminasi fragmentasi eksternal memori secara instan.

#### 5. Virtual File System (In-Memory RAMDisk)
Sistem berkas RAMDisk diatur melalui tabel berkas terindeks:
* Kapasitas maksimum 16 file berkas (`MAX_FILES`).
* Batas panjang nama file 16 karakter (`MAX_FILENAME`).
* Kapasitas muatan file 1024 byte (`MAX_FILE_SIZE`).
* Operasi CRUD (`vfs_create`, `vfs_read`, `vfs_write`, `vfs_delete`, `vfs_list`) memvalidasi batasan ukuran dan penanganan *buffer overrun* secara defensif.

---

### 2.3 Proses Kerja Setiap Komponen dalam Pulse-OS

#### 1. Inisialisasi Bootloader & Setup Lingkungan Mesin (`boot/boot.asm`)
1. Bootloader Multiboot (GRUB atau QEMU `-kernel`) mengenali magic number `0x1BADB002` pada header binary dan memuat kernel ke memori fisik `0x00100000`.
2. CPU x86 beralih ke 32-bit Protected Mode, menonaktifkan interupsi (`cli`), mengatur segmen data (`DS`, `ES`, `FS`, `GS`, `SS`), dan menyiapkan stack pointer (`ESP`) pada label `stack_top`.
3. Memanggil fungsi `kernel_main()` di [kernel/src/main.c](file:///home/myboie/Documents/Coding%20project/Kulyah/SO/Pulse-OS/kernel/src/main.c).

#### 2. Pemuatan Tabel Deskriptor & Interupsi (`kernel/src/interrupt.c`)
1. **Inisialisasi GDT:** Membangun *flat memory model* 32-bit (Ring 0 Code Segment `0x08`, Ring 0 Data Segment `0x10`) yang mencakup rentang alamat 0 hingga 4 GB.
2. **Remapping Intel 8259 PIC:** Port I/O PIC master (`0x20/0x21`) dan slave (`0xA0/0xA1`) dipetakan ulang dari vektor aslinya (0x08-0x0F yang bertabrakan dengan CPU Exceptions) ke rentang vektor bebas **`0x20` s.d. `0x2F`**.
3. **Pemasangan Gerbang IDT:**
   - Vektor `0x20` dipasang untuk timer PIT IRQ0.
   - Vektor `0x21` dipasang untuk keyboard PS/2 IRQ1.
4. **Konfigurasi Timer PIT (8254):** Channel 0 diatur dalam Mode 3 (Square Wave Generator) dengan divisor frekuensi `11932`, menghasilkan detak interupsi perangkat keras sekitar **100 Hz (~10 ms per tick)**.

#### 3. Mekanisme Preemption & Context Switch Tingkat Rendah
Setiap kali timer PIT berdetak, alur interupsi perangkat keras berlangsung sebagai berikut:
1. CPU menunda instruksi aktif, menyimpan `EFLAGS`, `CS`, dan `EIP` ke dalam stack thread aktif.
2. Melompat ke assembly stub `irq0_entry` di [boot/interrupt.asm](file:///home/myboie/Documents/Coding%20project/Kulyah/SO/Pulse-OS/boot/interrupt.asm), yang mengeksekusi instruksi `pusha` untuk menyimpan register umum (`EAX`, `ECX`, `EDX`, `EBX`, `ESP`, `EBP`, `ESI`, `EDI`).
3. Mengirim sinyal EOI (*End of Interrupt*) ke PIC port `0x20`.
4. Memanggil handler C `timer_irq_handler()` yang memicu `scheduler_tick()`.
5. Scheduler memanggil `schedule()`:
   - Jika terdapat thread berstatus `READY` di Min-Heap dengan prioritas lebih tinggi daripada thread yang sedang `RUNNING`, terjadi **preemption**.
   - Status thread lama diubah menjadi `READY` dan dimasukkan kembali ke Min-Heap.
   - Status thread baru diubah menjadi `RUNNING`.
   - Fungsi assembly `context_switch(&old_esp, new_esp)` dipanggil untuk menukar nilai register `ESP` CPU dari stack thread lama ke stack thread baru.
6. Thread baru memulihkan registernya via instruksi `popa` dan melanjutkan eksekusinya secara transparan via `iretd`.

#### 4. Pengendalian I/O & Dual Output Driver
* **Driver VGA Text Mode (`drivers/vga.c`):** Berkomunikasi langsung dengan memori video di alamat `0xB8000`. Menyediakan buffer riwayat (*history scroll buffer*) berkapasitas 200 baris teks, memungkinkan pengguna menggulung tampilan layar menggunakan tombol **Page Up** dan **Page Down**.
* **Driver Serial COM1 (`drivers/serial.c`):** Mengirim dan menerima karakter melalui register I/O UART 16550 pada port `0x3F8`. Seluruh fungsi keluaran CLI menggunakan fungsi ganda `cli_dual_print()`, sehingga tampilan tercetak secara instan baik pada layar monitor VGA maupun terminal konsol serial QEMU secara simultan.

---

# BAB III PENGUJIAN DAN HASIL

### 3.1 Skenario Pengujian

Pengujian Pulse-OS dirancang untuk menguji validitas arsitektur, kepatuhan terhadap 8 syarat minimum mata kuliah Sistem Operasi, stabilitas konkurensi, dan pencegahan *system crash*.

Pengujian dibagi menjadi 3 skenario operasional utama:

#### 1. Skenario 1: Grand Demo Terpadu IGD (`demo-igd`)
Skenario orkestrasi all-in-one yang menyatukan 5 seksi pengujian sistem secara bertahap dan terpandu:
* **[Seksi 1/5] RBAC & Proteksi Hak Akses:**
  - Uji matriks izin 9 aturan RBAC (Visitor vs Emergency Reception).
  - Pembuktian bahwa peran `Visitor` dilarang membuat, membaca, menulis, atau menghapus berkas darurat `patient-*`.
  - Pembuktian bahwa peran `Visitor` diizinkan mengelola berkas umum `visitor-*`.
  - Pembuktian penolakan terhadap nama peran invalid.
* **[Seksi 2/5] Alokator Heap & RAMDisk VFS:**
  - Inspeksi status awal kapasitas memori heap.
  - Uji unit alokasi memori dinamis: perataan 8-byte, penolakan alokasi 0 byte, penolakan free pointer liar, pemulihan kapasitas via *coalescing*, dan fail-safe out-of-memory (OOM).
  - Uji unit 11 edge case VFS: duplikasi nama file, pembacaan/penulisan file fiktif, pembatasan nama melebihi 16 byte, payload melebihi 1024 byte, penolakan buffer baca terlalu kecil, dan penolakan pembuatan file saat RAMDisk penuh (16/16).
  - Alokasi buffer dinamis 64 byte via `kmalloc(64)` dan pembuatan 3 berkas rekam medis pasien di RAMDisk.
* **[Seksi 3/5] Preemptive Priority Scheduler & Lifecycle Thread:**
  - Uji fail-safe *thread pool exhaustion* saat alokasi melebihi batas maksimum 8 thread.
  - Uji deterministik *hybrid intra-class* dan pemecah seri *FIFO tie-break*.
  - Pembuatan 3 thread pasien: Pasien-A (Kritis), Pasien-B (Serius), Pasien-C (Stabil).
  - Pembuktian urutan eksekusi dispatching: `KRITIS > SERIOUS > STABIL`.
  - Pembuktian bahwa seluruh 5 status siklus hidup thread (`NEW`, `READY`, `RUNNING`, `WAITING`, `TERMINATED`) berhasil dicapai.
* **[Seksi 4/5] Preemption CPU Berbasis Hardware Timer:**
  - Pengecekan keaktifan detak interupsi PIT timer IRQ0 pada IDT Vektor `0x20`.
  - Uji preemption deterministik saat thread prioritas tinggi dibangunkan untuk merebut CPU dari thread prioritas rendah.
* **[Seksi 5/5] Sinkronisasi, Deadlock Resolution & Zero Memory Leak:**
  - Uji *mutual exclusion* ruang tindakan bersama menggunakan Mutex kepemilikan ketat.
  - Verifikasi antrean waiter dan serah-terima langsung (*direct handoff*).
  - Uji perbandingan *race condition* counter bersama (tanpa lock vs dengan mutex).
  - Demonstrasi pencegahan deadlock melalui *Global Lock Ordering*.
  - Pembersihan seluruh berkas fixture VFS dan pelepasan buffer heap via `kfree`.
  - Rekonsiliasi penggunaan memori untuk memvalidasi garansi **Zero Memory Leak** (`0 / 64 / 0 bytes`).

#### 2. Skenario 2: Pengujian Deadlock Alami Terisolasi (`deadlocktest`)
Pengujian terisolasi untuk mereproduksi kondisi klasik *Deadlock* (Coffman conditions: Mutual Exclusion, Hold and Wait, No Preemption, Circular Wait) dengan melibatkan 2 thread pekerja dan 2 Mutex. Skenario ini membuktikan bahwa tanpa urutan penguncian global, kernel akan mengalami kebuntuan (*hang*) permanen.

#### 3. Skenario 3: Pengujian Solusi Mitigasi Deadlock (`deadlocksafe`)
Menjalankan beban kerja identik dengan Skenario 2, namun kedua thread dipaksa mematuhi aturan hierarki universal **Global Lock Ordering** (Mutex A selalu diambil sebelum Mutex B). Skenario ini membuktikan eliminasi total dari kondisi *Circular Wait*.

---

### 3.2 Hasil Pengujian dan Pembahasan

Pengujian dijalankan pada emulator QEMU dengan luaran ditangkap secara utuh melalui UART Serial COM1.

#### 1. Cuplikan Log Eksekusi Skenario Terpadu `demo-igd`

```text
Pulse-OS> demo-igd

=============================================================
     DEMO & UJI TERPADU SYARAT MINIMUM SKENARIO IGD
=============================================================

-------------------------------------------------------------
 [SEKSI 1/5] ROLE AND PROTECTION (RBAC & HAK AKSES)
-------------------------------------------------------------
Tekan ENTER untuk menjalankan [SEKSI 1/5], ketik 'q' lalu ENTER untuk batal: 
  Role aktif saat ini : Emergency Reception
  [1] Uji RBAC Lengkap (Visitor vs Emergency & Namespace VFS):
[PASS] visitor administration operation allowed
[PASS] visitor administration emergency operation denied
[PASS] emergency reception operation allowed
[PASS] VFS visitor create/read/write/delete allowed
[PASS] VFS visitor read emergency denied
[PASS] VFS visitor write emergency denied
[PASS] VFS visitor create emergency denied
[PASS] VFS visitor delete emergency denied
[PASS] VFS emergency reception read/write/delete allowed
  [2] Uji Matriks Izin & Penolakan Role Invalid:
[PASS] emergency reception allowed for visitor administration
[PASS] visitor administration denied emergency access
[PASS] invalid role rejected
  [3] Peran operasional IGD aktif: Emergency Reception

-------------------------------------------------------------
 [SEKSI 2/5] MEMORY ALLOCATION & VFS RAMDISK
-------------------------------------------------------------
Tekan ENTER untuk menjalankan [SEKSI 2/5], ketik 'q' lalu ENTER untuk batal: 
  [1] Status Memori Awal (Heap):
      >> Terpakai: 0 bytes | Tersedia: 1048560 bytes
  [2] Uji Unit Alokator Heap (Align, Double-Free, Coalesce, OOM):
[PASS] allocation is aligned
[PASS] zero-size allocation rejected
[PASS] invalid pointer free ignored
[PASS] allocation updates used/free capacity
[PASS] double free leaves live allocation intact
[PASS] free restores heap capacity
[PASS] freed/coalesced heap space can be reused
[PASS] out-of-memory returns NULL without kernel crash
[PASS] failed allocation leaves heap unchanged
  [3] Uji Edge-Case VFS RAMDisk (Duplikat, Overflow, Full Disk):
[PASS] create succeeds
[PASS] duplicate filename rejected
[PASS] missing file read rejected
[PASS] missing file write rejected
[PASS] missing file delete rejected
[PASS] overlong filename rejected
[PASS] oversized file data rejected
[PASS] maximum supported file size accepted
[PASS] undersized read buffer rejected
[PASS] exact-fit read buffer accepted
[PASS] full RAMDisk rejects create
  [4] Alokasi Buffer Dinamis IGD (kmalloc 64 byte)...
      >> [PASS] kmalloc(64) berhasil dialokasikan.
  [5] Pembuatan 3 File Rekam Medis Pasien di VFS RAMDisk:
      >> [VFS CREATED] patient-A.txt : triage=KRITIS;work=2;resource=1
      >> [VFS CREATED] patient-B.txt : triage=SERIOUS;work=3;resource=1
      >> [VFS CREATED] patient-C.txt : triage=STABIL;work=4;resource=1
      >> [PASS] 3 fixture file rekam medis siap di RAMDisk.

-------------------------------------------------------------
 [SEKSI 3/5] SCHEDULER & THREADS (LIFECYCLE & HYBRID FIFO)
-------------------------------------------------------------
Tekan ENTER untuk menjalankan [SEKSI 3/5], ketik 'q' lalu ENTER untuk batal: 
  [1] Uji Fail-Safe Alokasi Thread (Thread-Pool Exhaustion)...
  [PASS] Thread-pool exhaustion returns NULL
  [2] Uji Deterministik Hybrid Intra-Kelas & FIFO Tie-Break...
  [PASS] Hybrid FIFO tie-break order is FIFO
  [3] Registrasi 3 Kernel Thread Pasien IGD (Tugas Berbeda):
  [TASK] Thread 0 (Pasien-A-Kritis) dibuat dengan status NEW
  [TASK] Thread 0 (Pasien-A-Kritis): NEW -> READY
  [TASK] Thread 1 (Pasien-B-Serius) dibuat dengan status NEW
  [TASK] Thread 1 (Pasien-B-Serius): NEW -> READY
  [TASK] Thread 2 (Pasien-C-Stabil) dibuat dengan status NEW
  [TASK] Thread 2 (Pasien-C-Stabil): NEW -> READY
      >> [PASS] 3 Thread Pasien terdaftar (Status: READY, Urutan: FIFO).
  [4] Menjalankan Preemptive Priority Scheduler...
  [SCHED] Pilih Thread 0 (Pasien-A-Kritis) | triage=0, hybrid=20, fifo=1
  [TASK] Thread 0 (Pasien-A-Kritis): READY -> RUNNING
  [IGD] Pasien-A-Kritis: Resusitasi darurat prioritas utama
  [TASK] Thread 0 (Pasien-A-Kritis): RUNNING -> TERMINATED
  [SCHED] Pilih Thread 1 (Pasien-B-Serius) | triage=1, hybrid=26, fifo=2
  [TASK] Thread 1 (Pasien-B-Serius): READY -> RUNNING
  [IGD] Pasien-B-Serius: Observasi & tunggu hasil lab (WAITING)
  [TASK] Thread 1 (Pasien-B-Serius): RUNNING -> WAITING
  [SCHED] Pilih Thread 2 (Pasien-C-Stabil) | triage=2, hybrid=32, fifo=3
  [TASK] Thread 2 (Pasien-C-Stabil): READY -> RUNNING
  [IGD] Pasien-C-Stabil: Triase rawat jalan (yield antrean)
  [TASK] Thread 2 (Pasien-C-Stabil): RUNNING -> READY
  [TASK] Thread 1 (Pasien-B-Serius): WAITING -> READY
  [SCHED] Pilih Thread 1 (Pasien-B-Serius) | triage=1, hybrid=26, fifo=2
  [TASK] Thread 1 (Pasien-B-Serius): READY -> RUNNING
  [IGD] Pasien-B-Serius: Hasil lab siap, lanjut ruang tindakan
  [TASK] Thread 1 (Pasien-B-Serius): RUNNING -> TERMINATED
  [SCHED] Pilih Thread 2 (Pasien-C-Stabil) | triage=2, hybrid=32, fifo=3
  [TASK] Thread 2 (Pasien-C-Stabil): READY -> RUNNING
  [TASK] Thread 2 (Pasien-C-Stabil): RUNNING -> TERMINATED
  [5] Hasil Dispatch Deterministik Scheduler:
      >> Urutan Triase Aktual : KRITIS > SERIOUS > STABIL
      >> [PASS] Eksekusi tepat: KRITIS > SERIOUS > STABIL.
  [6] Status Siklus Hidup Akhir TCB (NEW/READY/RUNNING/WAITING/TERMINATED):
      >> Pasien-A-Kritis : TERMINATED
      >> Pasien-B-Serius : TERMINATED
      >> Pasien-C-Stabil : TERMINATED
      >> [PASS] Seluruh 5 status & thread selesai ke TERMINATED.
      >> Ringkasan Transisi 5 Status:
         1. NEW        -> thread_create_prio() dipanggil
         2. READY      -> Masuk ke antrean penjadwalan
         3. RUNNING    -> Scheduler mendispatch thread aktif
         4. WAITING    -> Pasien-B observasi via thread_wait()
         5. TERMINATED -> Selesai tugas tindakan IGD / exit

-------------------------------------------------------------
 [SEKSI 4/5] CPU PREEMPTIVE SCHEDULING (TIMER TICK & PREEMPTION)
-------------------------------------------------------------
Tekan ENTER untuk menjalankan [SEKSI 4/5], ketik 'q' lalu ENTER untuk batal: 
  [1] Status PIT Timer Hardware Interrupt (IRQ0 Gate 0x20):
      >> Timer ticks aktif : 44 ticks
      >> Jalur Interkoneksi: IRQ0 -> timer_irq_handler() -> scheduler_tick()
  [2] Uji Preemption Deterministik (Prioritas Tinggi vs Rendah):
      >> [PASS] Preemptive Context Switch terverifikasi via timer tick.

-------------------------------------------------------------
 [SEKSI 5/5] SYNCHRONIZATION, DEADLOCK & CLEANUP
-------------------------------------------------------------
Tekan ENTER untuk menjalankan [SEKSI 5/5], ketik 'q' lalu ENTER untuk batal: 
  [1] Verifikasi Akses Ruang Tindakan IGD (Mutual Exclusion):
      >> [PASS] Ruang tindakan terlindungi Mutex (Strict Ownership).
  [2] Verifikasi Lock Waiter & Direct Handoff (No Lost Wake-Up):
      >> [PASS] Antrean waiter teratur & kepemilikan diserah-terimakan langsung.
  [3] Uji Shared Counter Race Condition (Tanpa Lock vs Mutex):
      >> Hasil TANPA lock : 50 (Expected: 100) -> RACE CONDITION TERAMATI!
      >> Hasil DENGAN lock : 100 (Expected: 100) -> KONSISTEN & AMAN!
  [4] Demonstrasi Mitigasi Deadlock (Global Lock Ordering):
      >> [HASIL] Kedua thread selesai tanpa deadlock (Circular Wait hilang)!
  [5] Pembersihan Resource & Rekonsiliasi Memori:
      >> [PASS] 3 fixture file rekam medis dihapus dari VFS RAMDisk.
      >> [PASS] Buffer dinamis 64-byte dibebaskan (kfree).
      >> Penggunaan Memori (Sebelum/Saat/Sesudah): 0 / 64 / 0 bytes
      >> [PASS] Zero Memory Leak terverifikasi!

=============================================================
    SELURUH 5 SEKSI DEMO & UJI IGD SELESAI DENGAN SUKSES
  (Info: Uji deadlock hang terisolasi tetap di 'deadlocktest')
=============================================================
```

#### 2. Pembahasan Hasil Pengujian

1. **Pembuktian Penjadwalan Preemptive & 5 Status Thread:**
   - Log pada Seksi 3 membuktikan bahwa thread `Pasien-A-Kritis` langsung menduduki urutan eksekusi pertama meskipun ketiga thread didaftarkan secara bersamaan.
   - Saat `Pasien-B-Serius` memanggil `thread_wait(2)`, statusnya berubah menjadi `WAITING` dan CPU segera dialihkan ke `Pasien-C-Stabil`. Ketika timer observasi selesai, statusnya kembali ke `READY` dan merebut kembali CPU mendahului Pasien C.
   - Seluruh 5 status thread terbukti tercapai: `NEW` (saat alokasi TCB), `READY` (saat masuk min-heap), `RUNNING` (saat dieksekusi CPU), `WAITING` (saat observasi/lock), dan `TERMINATED` (saat selesai).

2. **Pembuktian Kondisi Balapan (*Race Condition*) & Efektivitas Mutex:**
   - Pada pengujian *shared counter* (Seksi 5), dua thread masing-masing melakukan 50 iterasi pembacaan, penambahan, dan penyimpanan variabel global bersama yang diselingi `thread_yield()`.
   - **Tanpa Mutex:** Nilai akhir counter hanya mencapai **50** (dari ekspektasi 100). Hal ini membuktikan terjadinya *lost update* akibat intervensi pergantian konteks di tengah critical section.
   - **Dengan Mutex:** Nilai akhir counter tepat bernilai **100**. Mutex berhasil menjamin sifat *mutual exclusion* dan *atomicity*.

3. **Pembuktian Penanganan Deadlock:**
   - Pada perintah terisolasi `deadlocktest`, Thread 1 memegang Lock A dan meminta Lock B, sedangkan Thread 2 memegang Lock B dan meminta Lock A. Sistem mengalami *infinite blocking* (hang), memvalidasi keberadaan kondisi *circular wait*.
   - Pada `deadlocksafe` dan `demo-igd` Seksi 5, diterapkannya **Global Lock Ordering** ($A \rightarrow B$) memaksa Thread 2 menunggu Lock A terlebih dahulu sebelum meminta Lock B. Kedua thread berhasil menyelesaikan unit kerja secara bergantian tanpa terjadi kebuntuan sistem.

4. **Integritas Memori & Zero Memory Leak:**
   - Alokator heap membuktikan keandalannya saat menghadapi skenario *out-of-memory*, di mana alokasi melebihi kapasitas 1 MB berhasil ditolak dengan mengembalikan pointer `NULL` tanpa menyebabkan kernel panic.
   - Rekonsiliasi penggunaan heap memori pada awal skenario (0 byte terpakai), saat eksekusi IGD (64 byte terpakai untuk buffer dinamis), dan setelah pembersihan (0 byte terpakai) membuktikan bahwa seluruh alokasi memori berhasil dibebaskan secara sempurna (*Zero Memory Leak: 0 / 64 / 0 bytes*).

5. **Efektivitas Proteksi RBAC:**
   - Validasi hak akses menunjukkan bahwa peran `Visitor` ditolak saat mencoba melakukan operasi CRUD pada berkas dengan awalan `patient-*`, namun berhasil saat mengakses berkas `visitor-*`.
   - Sistem berhasil menolak nama peran invalid dan mencegah eskalasi hak akses ilegal.

---

# BAB IV KESIMPULAN DAN SARAN

### 4.1 Kesimpulan

Berdasarkan hasil perancangan, implementasi, dan pengujian runtime pada emulator QEMU, dapat disimpulkan bahwa:
1. **Pulse-OS berhasil dibangun sebagai sistem operasi monolitik bare-metal 32-bit x86 yang fungsional**, berjalan langsung di atas perangkat keras tanpa dependensi terhadap pustaka sistem operasi host.
2. **Seluruh 8 Syarat Minimum Mata Kuliah Sistem Operasi terpenuhi secara sempurna (100% Lolos)**, mencakup bootstrapping Multiboot, shell CLI interaktif, manajemen thread TCB, penjadwalan CPU preemptive, primitif sinkronisasi bebas race condition, mitigasi deadlock, alokator heap dinamis, RAMDisk VFS, dan kontrol akses RBAC.
3. **Penerapan studi kasus Instalasi Gawat Darurat (IGD) berhasil memberikan model komputasi yang deterministik dan realistis**, di mana urgensi medis terbukti dapat diatur secara presisi menggunakan kombinasi algoritma *multi-level binary min-heap*, interupsi hardware timer PIT (IRQ0), dan primitif sinkronisasi *strict ownership mutex*.
4. **Konsolidasi pengujian unit ke dalam Grand Demo `demo-igd` menghasilkan alur pengujian yang efisien, transparan, dan terstruktur**, membuktikan keandalan sistem tanpa adanya kebocoran memori (*Zero Memory Leak*).

---

### 4.2 Saran dan Pengembangan Lanjutan

Untuk pengembangan Pulse-OS pada iterasi arsitektur berikutnya, beberapa peningkatan yang disarankan meliputi:
1. **Penerapan Mekanisme Penuaan (*Aging Mechanism*):** Pada kondisi beban tinggi, thread berprioritas STABIL dapat mengalami kelaparan (*starvation*) jika pasien KRITIS terus berdatangan. Penambahan peningkatan skor prioritas secara berkala berdasarkan waktu tunggu (*tick aging*) perlu diterapkan untuk menjamin keadilan (*fairness*).
2. **Implementasi Priority Inheritance Protocol (PIP):** Untuk mencegah fenomena *Priority Inversion*, di mana thread berkategori KRITIS terhambat oleh thread STABIL yang sedang memegang Mutex ruang tindakan.
3. **Proteksi Memori Perangkat Keras (Paging MMU & Ring 3 User Mode):** Mengaktifkan unit paging x86 (CR0.PG) dan Task State Segment (TSS) untuk mengisolasi ruang alamat memori fisik setiap proses dari kernel (*kernel space vs user space separation*).
4. **Driver Penyimpanan Sekunder Persisten:** Mengembangkan driver pengendali disk ATA PIO (*Advanced Technology Attachment*) agar berkas VFS dapat disimpan secara persisten ke dalam media citra disk (*hard disk image*), bukan sekadar RAMDisk volatil.

---

# DAFTAR PUSTAKA

1. Silberschatz, A., Galvin, P. B., & Gagne, G. (2018). *Operating System Concepts* (10th ed.). John Wiley & Sons.
2. Tanenbaum, A. S., & Bos, H. (2015). *Modern Operating Systems* (4th ed.). Pearson.
3. Intel Corporation. (2023). *Intel 64 and IA-32 Architectures Software Developer's Manual, Volume 3A: System Programming Guide, Part 1*. Intel Corporation.
4. Free Software Foundation. (2021). *Multiboot Specification Version 0.6.96*. Free Software Foundation, Inc.
5. OSDev Wiki Community. (2024). *Bare Bones, GDT Tutorial, Interrupt Descriptor Table, and Programmable Interval Timer*. Diakses dari <https://wiki.osdev.org/>.
6. Coffman, E. G., Elphick, M., & Shoshani, A. (1971). *System Deadlocks*. ACM Computing Surveys (CSUR), 3(2), 67-78.
