# Slide Deck Presentasi Progress: Pulse-OS
**Tema:** Implementasi Preemptive Priority Queue Scheduler, Sinkronisasi, Deadlock Mitigation, dan Simulasi Terpadu IGD pada Kernel Bare-Metal x86  
**Mata Kuliah:** Sistem Operasi (Tugas Besar Mini-OS)  
**Kelompok / Tim:** Pulse-OS Team (Nijar, Kiran, Qina, Fathir)  

---

## Daftar Isi Slide

1. [Slide 1: Judul & Pengantar Pulse-OS](#slide-1-judul--pengantar-pulse-os)
2. [Slide 2: Arsitektur Umum & Filosofi Pulse-OS](#slide-2-arsitektur-umum--filosofi-pulse-os)
3. [Slide 3: Audit Pemenuhan 8 Syarat Minimum Tugas Besar](#slide-3-audit-pemenuhan-8-syarat-minimum-tugas-besar)
4. [Slide 4: Deep Dive Priority Queue: Multi-Level Hybrid Min-Heap](#slide-4-deep-dive-priority-queue-multi-level-hybrid-min-heap)
5. [Slide 5: Mekanisme Preemptive CPU & Hardware Timer Interrupt (IRQ0/PIT)](#slide-5-mekanisme-preemptive-cpu--hardware-timer-interrupt-irq0pit)
6. [Slide 6: Manajemen Thread & 5 Siklus Hidup (Lifecycle) TCB](#slide-6-manajemen-thread--5-siklus-hidup-lifecycle-tcb)
7. [Slide 7: Primitif Sinkronisasi & Uji Race Condition (Shared Counter)](#slide-7-primitif-sinkronisasi--uji-race-condition-shared-counter)
8. [Slide 8: Demonstrasi Deadlock & Mitigasi Global Lock Ordering](#slide-8-demonstrasi-deadlock--mitigasi-global-lock-ordering)
9. [Slide 9: Memory Allocator Dinamis & Virtual File System (RAMDisk)](#slide-9-memory-allocator-dinamis--virtual-file-system-ramdisk)
10. [Slide 10: Keamanan & Role-Based Access Control (RBAC)](#slide-10-keamanan--role-based-access-control-rbac)
11. [Slide 11: Demo Terpadu IGD (`demo-igd`) — Orkestrasi 5 Seksi Sistem](#slide-11-demo-terpadu-igd-demo-igd--orkestrasi-5-seksi-sistem)
12. [Slide 12: Bukti Eksekusi & Hasil Pengujian Nyata di QEMU](#slide-12-bukti-eksekusi--hasil-pengujian-nyata-di-qemu)
13. [Slide 13: Evaluasi, Keterbatasan, & Fitur Sisanya (Roadmap)](#slide-13-evaluasi-keterbatasan--fitur-sisanya-roadmap)
14. [Slide 14: Pembagian Tugas Tim & Kesimpulan](#slide-14-pembagian-tugas-tim--kesimpulan)

---

<!-- slide -->
## Slide 1: Judul & Pengantar Pulse-OS

```
  ██████╗ ██╗   ██╗██╗     ███████╗███████╗      ██████╗ ███████╗
  ██╔══██╗██║   ██║██║     ██╔════╝██╔════╝     ██╔═══██╗██╔════╝
  ██████╔╝██║   ██║██║     ███████╗█████╗  ███████║   ██║███████╗
  ██╔═══╝ ██║   ██║██║     ╚════██║██╔══╝  ╚════██║   ██║╚════██║
  ██║     ╚██████╔╝███████╗███████║███████╗     ╚██████╔╝███████║
  ╚═╝      ╚═════╝ ╚══════╝╚══════╝╚══════╝      ╚═════╝ ╚══════╝
```

### Pulse-OS: 32-bit x86 Bare-Metal Kernel
**"Sistem Operasi Edukatif Berbasis Preemptive Priority Scheduler & Simulasi Triase IGD"**

- **Platform:** Arsitektur x86 32-bit (Protected Mode, Ring 0)
- **Lingkungan Pengujian:** QEMU Emulator (`qemu-system-x86_64`)
- **Toolchain:** GCC (`-m32 -ffreestanding`), NASM (`elf32`), GNU LD (`elf_i386`)
- **Fokus Utama:** Preemptive Multi-level Priority Scheduling, Sinkronisasi Mutex/Semaphore Bebas Deadlock, Dynamic Arena Allocator, RAMDisk VFS, dan Software RBAC.

> **Catatan Presenter:**  
> Sambut dosen dan rekan mahasiswa. Jelaskan bahwa Pulse-OS bukan aplikasi simulasi di atas Linux/Windows, melainkan kernel bare-metal mandiri yang di-boot langsung oleh bootloader multiboot ke Protected Mode 32-bit x86.

---

<!-- slide -->
## Slide 2: Arsitektur Umum & Filosofi Pulse-OS

```mermaid
flowchart TD
    subgraph Hardware_Layer["Lapisan Hardware (Bare-Metal / QEMU)"]
        CPU["CPU x86 32-bit"]
        PIT["8254 PIT (Timer ~100Hz)"]
        PIC["8259 PIC (Master/Slave)"]
        RAM["RAM / Physical Memory (1MB+ Heap)"]
        VGA_IO["VGA 80x25 & Serial COM1"]
    end

    subgraph Core_Kernel["Core Kernel (Pulse-OS)"]
        Boot["Bootloader & GDT/IDT Setup"]
        Trap["Interrupt Handler (IRQ0 Gate 0x20)"]
        Sched["Preemptive Priority Scheduler\n(Binary Min-Heap)"]
        TCB["Thread Management (TCB Pool)"]
        SyncMod["Sync Subsystem\n(Mutex, Semaphore, Wait Queue)"]
        MemMgr["Memory Allocator\n(kmalloc / kfree)"]
        VFS["RAMDisk VFS (CRUD Records)"]
        Sec["RBAC Security & Protection"]
    end

    subgraph Application_CLI["User & Demo Interface"]
        CLI["Interactive CLI Shell\n(Pulse-OS> prompt)"]
        DemoIGD["Skenario Terpadu: demo-igd\n(Triase & Penanganan IGD)"]
    end

    PIT -->|IRQ0 Interrupt| PIC
    PIC -->|Vector 0x20| Trap
    Trap -->|scheduler_tick| Sched
    Sched -->|Context Switch| TCB
    TCB <-->|Wait / Wake| SyncMod
    CLI --> DemoIGD
    DemoIGD --> Sched
    DemoIGD --> SyncMod
    DemoIGD --> VFS
    DemoIGD --> MemMgr
    DemoIGD --> Sec
```

### Filosofi Desain: Simulasi Instalasi Gawat Darurat (IGD)
- Menghubungkan seluruh teori abstrak OS (Process, Scheduling, Synchronization, Deadlock, Memory, Storage, Protection) ke dalam **satu domain use-case nyata**: Triase & Penanganan Pasien Emergency.
- Pasien dimodelkan sebagai **Kernel Thread**, tingkat keparahan sebagai **Priority Class**, ruang tindakan medis sebagai **Shared Resource (Mutex)**, dan rekam medis sebagai **VFS Files**.

---

<!-- slide -->
## Slide 3: Audit Pemenuhan 8 Syarat Minimum Tugas Besar

| No | Syarat Minimum PDF | Status | Bukti Implementasi & Fitur di Pulse-OS |
|:--:|:---|:---:|:---|
| **1** | **Bootstrapping & CLI Kernel** | **100% Lolos** | Multiboot x86, Logo ASCII, Prompt `Pulse-OS>`, History log, navigasi scroll VGA (PageUp/Down), CLI interaktif (`help`, `clear`, `ls`, `create`, `role`, dll). |
| **2** | **Pengelolaan Thread** | **100% Lolos** | Struktur TCB lengkap, 5 status siklus hidup (`NEW`, `READY`, `RUNNING`, `WAITING`, `TERMINATED`), alokasi stack 4KB terisolasi, penanganan thread pool exhaustion. |
| **3** | **Penjadwalan Preemptive** | **100% Lolos** | Preemptive 2-Level Priority Queue berbasis Binary Min-Heap (Triase + Skor Hybrid + FIFO), terhubung hardware interrupt PIT Timer (IRQ0/Vector 0x20). |
| **4** | **Sinkronisasi Data Bersama** | **100% Lolos** | Mutex (Strict Ownership) & Counting Semaphore dengan FIFO Wait Queue & Direct Handoff. Uji Shared Counter: tanpa lock = 50 (Race), dengan mutex = 100 konsisten. |
| **5** | **Deadlock & Solusi** | **100% Lolos** | Uji `deadlocktest` (Circular Wait 2 Mutex) dan solusi mitigasi `deadlocksafe` berbasis **Global Lock Ordering** (Lock A $\rightarrow$ Lock B). |
| **6** | **Alokator Memori Dinamis** | **100% Lolos** | Dynamic heap (`kmalloc`, `kfree`), 8-byte alignment, block coalescing, pelacakan memori (`meminfo`), penanganan OOM aman tanpa crash. |
| **7** | **Virtual File System (VFS)** | **100% Lolos** | In-Memory RAMDisk VFS mendukung operasi lengkap CRUD (`create`, `cat`, `write`, `rm`, `ls`), proteksi batas file & buffer overflow. |
| **8** | **Proteksi & Hak Akses** | **100% Lolos** | Role-Based Access Control (RBAC): `Emergency Reception` vs `Visitor Administration`. Proteksi namespace isolasi file `visitor-*` vs file emergency `patient-*`. |

> **Catatan Verifikasi Terpadu:**  
> Seluruh 8 syarat minimum di atas telah dikonsolidasikan dan dapat dibuktikan sekaligus secara end-to-end melalui satu perintah orkestrasi: `demo-igd`.

---

<!-- slide -->
## Slide 4: Deep Dive Priority Queue: Multi-Level Hybrid Min-Heap

### Mengapa Memerlukan Priority Queue?
Pada sistem umum, Round Robin mengabaikan urgensi proses. Di IGD medis, pasien henti jantung tidak boleh menunggu rotasi kuantum CPU setelah pasien flu biasa. Oleh karena itu, Pulse-OS mengimplementasikan **Priority Queue 2-Tingkat + Tie-Breaker FIFO**.

```mermaid
graph TD
    subgraph Multi_Level_Evaluation["Evaluasi Urutan Penjadwalan (is_higher_priority)"]
        Step1{"Tingkat 1:\nKelas Triase Berbeda?"}
        PrioWin["Kelas Triase Terkecil Menang\n(0=KRITIS, 1=SERIUS, 2=STABIL)\n*Non-preemptible by workload score*"]
        
        Step2{"Tingkat 2 (Intra-Kelas):\nSkor Hybrid Berbeda?"}
        HybridWin["Skor Hybrid Terkecil Menang\nScore = 0.6*Waktu + 0.4*Resource"]
        
        Step3["Tingkat 3 (Tie-Breaker):\nFIFO Enqueue Order\n(global_enqueue_counter)"]
    end

    Step1 -->|Ya| PrioWin
    Step1 -->|Sama| Step2
    Step2 -->|Ya| HybridWin
    Step2 -->|Sama| Step3
```

### Rumus Matematis Hybrid Score (Intra-Kelas)
Bila dua thread memiliki kelas triase yang sama, scheduler menghitung beban kerja:
$$\text{norm\_time} = \min\left(100, \frac{\text{remaining\_work} \times 100}{10}\right)$$
$$\text{norm\_res} = \min\left(100, \frac{\text{resource\_load} \times 100}{5}\right)$$
$$\text{hybrid\_score} = \frac{60 \times \text{norm\_time} + 40 \times \text{norm\_res}}{100}$$

### Struktur Data Binary Min-Heap
- `ready_heap[MAX_THREADS]` diatur dengan relasi indeks:
  - Parent: `(pos - 1) / 2`
  - Left Child: `pos * 2 + 1`, Right Child: `pos * 2 + 2`
- Operasi `heap_push()` melakukan **bubble-up** dengan kompleksitas $O(\log N)$.
- Operasi `heap_pop()` mengambil elemen root minimum dan melakukan **bubble-down** $O(\log N)$.

---

<!-- slide -->
## Slide 5: Mekanisme Preemptive CPU & Hardware Timer Interrupt (IRQ0/PIT)

```mermaid
sequenceDiagram
    autonumber
    participant PIT as 8254 PIT Timer (~100Hz)
    participant PIC as 8259 PIC (Master)
    participant ASM as Assembly Stub (irq0_entry)
    participant C_IRQ as timer_irq_handler()
    participant SCHED as scheduler_tick() & schedule()
    participant T_LOW as Thread Prioritas Rendah (RUNNING)
    participant T_HIGH as Thread Prioritas Tinggi (READY)

    PIT->>PIC: Pulsa Clock Hardware
    PIC->>ASM: Trigger Interrupt Vector 0x20
    Note over ASM: pusha (Simpan EAX..EDI ke Stack)
    ASM->>C_IRQ: Panggil Handler C
    Note over C_IRQ: outb(0x20, 0x20) -> Kirim EOI ke PIC
    C_IRQ->>SCHED: scheduler_tick()
    SCHED->>SCHED: pick_next_thread() via Min-Heap
    alt Thread Baru Lebih Prioritas
        Note over SCHED: Preemption Aktif!
        SCHED->>T_LOW: Turunkan State: RUNNING -> READY
        SCHED->>T_HIGH: Naikkan State: READY -> RUNNING
        SCHED->>ASM: context_switch(&esp_old, esp_new)
        Note over ASM: Ganti Register ESP CPU ke Stack T_HIGH
    else Thread Aktif Masih Tertinggi
        Note over SCHED: Lanjutkan Thread Aktif
    end
    ASM-->>T_HIGH: popa & iretd (Eksekusi Dilanjutkan)
```

### Keunggulan Implementasi Hardware Preemption
- **Bukan Simulasi Teks:** Terhubung langsung ke Programmable Interval Timer (PIT 8254) pada channel 0 dengan divisor `11932` ($\approx 100\text{ Hz}$).
- **IDT Mandiri:** Vektor `0x20` dipetakan ke gate interrupt ring-0 dengan atribut `0x8E` (Present, 32-bit Interrupt Gate).
- **Atomic State Protection:** Flag register `eflags` dinonaktifkan (`cli`) dan dipulihkan (`sti`) saat memanipulasi TCB.

---

<!-- slide -->
## Slide 6: Manajemen Thread & 5 Siklus Hidup (Lifecycle) TCB

### Thread Control Block (TCB)
Setiap thread di Pulse-OS dialokasikan memori independen di `thread_pool[MAX_THREADS]` dengan stack berukuran **4096 byte (4 KB)**.

```c
typedef struct {
    int id;                                // Thread ID unik (0..MAX_THREADS-1)
    char name[32];                         // Nama identitas thread
    thread_state_t state;                  // Status siklus hidup saat ini
    unsigned int esp;                      // Pointer Stack CPU saat ditangguhkan
    unsigned char stack[STACK_SIZE];       // Stack memori terisolasi
    triage_priority_t triage_class;        // Prioritas triase: 0=KRITIS, 1=SERIUS, 2=STABIL
    int remaining_work;                    // Sisa unit kerja
    int resource_load;                     // Kebutuhan kuota resource
    int hybrid_score;                      // Nilai kalkulasi hybrid (0-100)
    unsigned int enqueue_order;            // Nomor antrean kedatangan FIFO
    int wait_ticks;                        // Durasi tidur timer / -1 jika lock
} thread_t;
```

### Diagram 5 Siklus Hidup Thread (State Transition)

```mermaid
stateDiagram-v2
    [*] --> NEW : thread_create_prio()
    NEW --> READY : Inisialisasi TCB & Masuk Heap
    READY --> RUNNING : Scheduler Dispatch (context_switch)
    RUNNING --> READY : Preempted by Timer / thread_yield()
    RUNNING --> WAITING : thread_block() / mutex_lock() / thread_wait()
    WAITING --> READY : thread_wake() / mutex_unlock() / Timer Expired
    RUNNING --> TERMINATED : thread_exit() / Pekerjaan Selesai
    TERMINATED --> [*] : Slot TCB Dibersihkan (id = -1)
```

---

<!-- slide -->
## Slide 7: Primitif Sinkronisasi & Uji Race Condition (Shared Counter)

### 1. Desain Mutex (Strict Ownership & Handoff)
- **Strict Ownership:** Hanya thread yang berhasil mengunci (`owner_id == tid`) yang diizinkan memanggil `mutex_unlock()`.
- **FIFO Wait Queue:** Jika mutex sedang sibuk, thread pemanggil dimasukkan ke antrean melingkar (`wait_queue`), status diubah menjadi `WAITING`, dan scheduler segera mengalihkan CPU (`thread_block()`) **tanpa busy-waiting (spin-lock O(N))**.
- **Direct Handoff:** Saat `unlock()`, kepemilikan langsung diserahkan kepada kepala antrean (`wait_head`) dan waiter dibangunkan via `thread_wake()`.

### 2. Counting Semaphore
- Menyediakan kuota akses bersama (`sem->value`) dengan operasi `sem_wait()` (P) dan `sem_post()` (V).

### 3. Hasil Pengujian Nyata: Shared Counter
Dua thread masing-masing melakukan operasi inkremen 50 kali (Expected Total = 100):

```
===========================================================
  UJI SHARED COUNTER: TANPA LOCK VS DENGAN MUTEX LOCK
===========================================================
[1] Menjalankan 2 thread TANPA lock (50 increment/thread)...
    Operasi baca-ubah-tulis disisipi thread_yield()
    >> Hasil TANPA lock  : 50  (Expected: 100) -> RACE CONDITION TERAMATI!

[2] Menjalankan 2 thread DENGAN mutex lock (50 increment/thread)...
    Mutual exclusion terjaga meskipun terjadi context switch
    >> Hasil DENGAN lock : 100 (Expected: 100) -> KONSISTEN & AMAN!
===========================================================
```

---

<!-- slide -->
## Slide 8: Demonstrasi Deadlock & Mitigasi Global Lock Ordering

```mermaid
flowchart LR
    subgraph Deadlock_Unsafe["Skenario DEADLOCK (Circular Wait)"]
        direction TB
        T1["Thread 1"]
        T2["Thread 2"]
        LA["Mutex A (Ruang Tindakan)"]
        LB["Mutex B (Alat Monitor)"]

        T1 -->|Memegang| LA
        LA -.->|Ditunggu oleh| T2
        T2 -->|Memegang| LB
        LB -.->|Ditunggu oleh| T1
    end

    subgraph Deadlock_Safe["Mitigasi: GLOBAL LOCK ORDERING"]
        direction TB
        ST1["Thread 1"]
        ST2["Thread 2"]
        HLA["1. Ambil Mutex A Dulu"]
        HLB["2. Baru Ambil Mutex B"]

        ST1 --> HLA
        HLA --> HLB
        ST2 --> HLA
        Note["Aturan Hirarki Universal:\nMutex A harus selalu di-lock sebelum Mutex B.\nCircular Wait terbukti IMPOSSIBLE!"]
    end
```

### Evaluasi 4 Kondisi Coffman di Pulse-OS
1. **Mutual Exclusion:** Hanya 1 thread yang memegang resource (Terpenuhi oleh Mutex).
2. **Hold and Wait:** Thread memegang Lock A sambil menunggu Lock B (Terpenuhi pada skenario unsafe).
3. **No Preemption:** Lock tidak bisa direbut paksa di tengah jalan (Terpenuhi).
4. **Circular Wait:** T1 tunggu T2, dan T2 tunggu T1. **$\leftarrow$ Ini yang dipatahkan!**

### Solusi yang Diimplementasikan
- Command `deadlocksafe` menerapkan **Global Lock Ordering** ($A \rightarrow B$).
- Hasil uji: Kedua thread berhasil menyelesaikan tugas secara sekuensial dan melepas kedua lock tanpa freeze.

---

<!-- slide -->
## Slide 9: Memory Allocator Dinamis & Virtual File System (RAMDisk)

### Dynamic Memory Allocator (`kmalloc` / `kfree`)
- **Mekanisme:** First-Fit Block Allocator di atas arena heap berukuran **1 MB (1048576 Byte)**.
- **Header Block:** Menyimpan `size`, pointer `next`, dan flag `free`.
- **Fitur Keamanan:**
  - **8-Byte Memory Alignment** untuk integritas akses memori 32-bit.
  - **Boundary Verification:** Mencegah invalid pointer free di luar zona heap.
  - **Coalescing:** Penggabungan blok bebas yang bersebelahan saat `kfree()`.
  - **OOM Safety:** Mengembalikan pointer `NULL` jika memori tidak cukup, tanpa panic kernel.

### Virtual File System (RAMDisk)
- **Tipe:** In-Memory Table-based File System.
- **Spesifikasi:** Maksimal 16 file (`MAX_FILES`), batas nama 16 karakter (`MAX_FILENAME`), payload per file hingga 1024 byte (`MAX_FILE_SIZE`).
- **Operasi CRUD Lengkap:**
  - `create <nama>`: Alokasi inode RAMDisk.
  - `write <nama> <teks>`: Penulisan data teks dengan proteksi buffer overflow.
  - `read / cat <nama>`: Pembacaan isi file ke buffer pemanggil.
  - `rm <nama>`: Pelepasan slot file dan sanitasi data.
  - `ls`: Penelusuran katalog file beserta ukuran bytes.

---

<!-- slide -->
## Slide 10: Keamanan & Role-Based Access Control (RBAC)

```mermaid
graph TD
    User["Aktor / Pengguna Sistem"] --> RoleSelector{"Peran Aktif (RBAC)"}
    
    RoleSelector -->|ROLE_EMERGENCY_RECEPTION| AdminRole["Peran Emergency Reception\n(Level Otoritas Tertinggi)"]
    RoleSelector -->|ROLE_VISITOR_ADMIN| VisitorRole["Peran Visitor Administration\n(Level Terbatas)"]

    AdminRole -->|ALLOW| ResEmerg["Resource Medis Darurat\n- Operasi Ruang Tindakan\n- File Pasien: patient-*.txt\n- Eksekusi demo-igd"]
    AdminRole -->|ALLOW| ResVis["Resource Visitor\n- File Administrasi: visitor-*.txt"]

    VisitorRole -->|DENIED| ResEmerg
    VisitorRole -->|ALLOW| ResVis

    style ResEmerg fill:#ffcccc,stroke:#ff0000,stroke-width:2px;
    style ResVis fill:#ccffcc,stroke:#00aa00,stroke-width:2px;
```

### Mekanisme Proteksi Software RBAC
1. **Pemisahan Peran:**
   - `Emergency Reception`: Akses penuh ke seluruh resource darurat dan fungsi administratif.
   - `Visitor Administration`: Dibatasi secara ketat hanya pada pengelolaan file tamu (`visitor-*`).
2. **Namespace Guard:**
   - Operasi VFS (`create`, `read`, `write`, `delete`) secara otomatis memeriksa awalan nama file.
   - Jika peran `Visitor` mencoba membaca atau memanipulasi file rekam medis pasien (`patient-A.txt`), sistem langsung **menolak akses** dan mencatat pelanggaran keamanan.

---

<!-- slide -->
## Slide 11: Demo Terpadu IGD (`demo-igd`) — Orkestrasi 5 Seksi Sistem

Perintah tunggal `demo-igd` menjalankan simulasi end-to-end yang menyatukan seluruh komponen kernel ke dalam **5 Seksi Pengujian Deterministik**:

```mermaid
flowchart TD
    Start(["Ketik: demo-igd"]) --> Sec1["[SEKSI 1/5] RBAC & Hak Akses\n- 9 Unit Test RBAC Lengkap\n- Proteksi Namespace VFS: visitor-* vs patient-*\n- Matriks Izin & Penolakan Role Invalid"]
    Sec1 --> Sec2["[SEKSI 2/5] Memory & RAMDisk VFS\n- Status Heap Memori Awal (1 MB)\n- 9 Unit Test Alokator (Align, Coalesce, OOM Safe)\n- 11 Unit Test Edge-Case VFS (Duplikat, Overflow, Full Disk)\n- Alokasi Buffer Dinamis (64 Byte) & 3 File Pasien"]
    Sec2 --> Sec3["[SEKSI 3/5] Scheduler & Priority Queue\n- Uji Fail-Safe Thread Pool Exhaustion (Pool=8)\n- Uji Deterministik Hybrid Intra-Kelas & FIFO Tie-Break\n- Registrasi 3 Pasien: A (Kritis), B (Serius), C (Stabil)\n- Dispatching Deterministik: KRITIS > SERIOUS > STABIL\n- Verifikasi Transisi Lengkap 5 Status Siklus Hidup"]
    Sec3 --> Sec4["[SEKSI 4/5] Preemptive Hardware Timer\n- Cek Status IRQ0 PIT Timer Hardware (Vector 0x20)\n- Jalur Interkoneksi: IRQ0 -> timer_irq_handler -> scheduler_tick\n- Uji Preemption Nyata (High vs Low Priority Context Switch)"]
    Sec4 --> Sec5["[SEKSI 5/5] Sinkronisasi, Deadlock & Pembersihan\n- Mutex Ruang Tindakan Bersama (Strict Ownership)\n- Verifikasi Waiter Handoff (No Lost Wake-Up)\n- Uji Shared Counter Race Condition (50 vs 100)\n- Mitigasi Deadlock (Global Lock Ordering: Lock A -> B)\n- Hapus Fixture File & kfree Buffer Dinamis\n- Verifikasi Zero Memory Leak (0 / 64 / 0 Bytes)"]
    Sec5 --> Done(["Status: SELURUH SEKSI LULUS [PASS]"])
```

### Filosofi Desain: Konsolidasi Pengujian Mandiri ke `demo-igd`
Sebelumnya, pengujian fitur tersebar pada beberapa perintah terpisah (`vfstest`, `protecttest`, `task2thread`, `memtest`, `synctest`). Kami mengonsolidasikan seluruh pengujian subsistem tersebut ke dalam alur `demo-igd` dengan alasan:
1. **Seamless Demonstration:** Penguji atau dosen cukup mengetik satu perintah utama untuk menginspeksi seluruh kapabilitas kernel secara terpadu tanpa perlu menghafal atau mengetik belasan command berbeda.
2. **Interactive Stepping:** Dilengkapi konfirmasi interaktif per seksi (`cli_confirm_step`) via tombol **ENTER** untuk melangkah ke seksi berikutnya, atau ketik **`q`** untuk membatalkan skenario secara aman.
3. **Fail-Safe Cleanup Guarantee:** Menjamin seluruh *fixture* file VFS dan alokasi heap dibersihkan secara otomatis jika terjadi pembatalan maupun setelah skenario selesai, dibuktikan dengan pengecekan memori *Zero Memory Leak* (`0 / 64 / 0 bytes`).

---

<!-- slide -->
## Slide 12: Bukti Eksekusi & Hasil Pengujian Nyata di QEMU

Cuplikan log eksekusi terminal serial QEMU saat menjalankan perintah `demo-igd`:

```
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
      >> [PASS] 3 Thread Pasien terdaftar (Status: READY, Urutan: FIFO).
  [4] Menjalankan Preemptive Priority Scheduler...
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

---

<!-- slide -->
## Slide 13: Evaluasi, Keterbatasan, & Fitur Sisanya (Roadmap)

### Apa yang Sudah Selesai 100%?
- Seluruh 8 Ketentuan Minimum Tugas Besar telah lulus verifikasi kode dan pengujian runtime QEMU.
- Kernel stabil, bebas compile warning (`-Wall -Wextra`), dan tidak mengalami memory leak / freeze tak terduga.

### Keterbatasan Saat Ini & Rencana Pengembangan Lanjutan (Next Features):

```mermaid
timeline
    title Roadmap Pengembangan Pulse-OS
    Progress Saat Ini (Milestone Selesai) : Multi-Level Binary Heap : Hardware Preemption IRQ0/PIT : Strict Ownership Mutex & Semaphore : Global Lock Ordering : 5-Section demo-igd & RBAC
    Fitur Sisanya (Future Enhancements) : Persistent Ready Queue (Menghindari rebuild heap O(N)) : Aging Mechanism (Pencegahan starvation pasien non-kritis) : Priority Inheritance Protocol (Mitigasi Priority Inversion) : Hardware Ring-3 & Paging MMU (Isolasi memori user mode) : Storage Device Driver (ATA PIO driver ke disk image)
```

1. **Persistent Ready Queue:**
   - *Saat ini:* Min-Heap dibangun ulang dari scan pool thread READY saat penjadwalan.
   - *Sisa Target:* Struktur heap persisten yang di-update langsung saat `enqueue` dan `dequeue` ($O(\log N)$).
2. **Mekanisme Aging:**
   - *Saat ini:* Pasien kritis selalu mengalahkan pasien stabil.
   - *Sisa Target:* Penambahan usia tick pada thread yang menunggu terlalu lama untuk mencegah kelaparan (*starvation*).
3. **Priority Inheritance Protocol (PIP):**
   - Menghindari masalah klasik *Priority Inversion* bila thread prioritas rendah memegang lock yang dibutuhkan thread kritis.
4. **Proteksi Level Perangkat Keras (Ring-3 User Mode):**
   - Mengembangkan Task State Segment (TSS) dan Paging Virtual Memory untuk isolasi memori fisik antar-proses.

---

<!-- slide -->
## Slide 14: Pembagian Tugas Tim & Kesimpulan

### Pembagian Tugas Anggota Kelompok

| Nama Anggota | Modul Utama yang Dikembangkan | Tanggung Jawab & Kontribusi Spesifik |
|:---|:---|:---|
| **Nijar** | **Boot, CLI, VFS RAMDisk, Allocator & RBAC** | Bootloader Multiboot, Shell parser CLI, In-memory RAMDisk CRUD, Arena Heap Allocator (`kmalloc`/`kfree`), Software RBAC (Emergency vs Visitor), dan Orkestrasi `demo-igd`. |
| **Kiran** | **Thread Management & Context Switching** | Struktur data TCB, pengelolaan 5 status siklus hidup thread, implementasi assembly low-level `context_switch`, integrasi timer IRQ0 ke scheduler. |
| **Qina** | **Preemptive Priority Queue Scheduler** | Algoritma Binary Min-Heap (`heap_push`, `heap_pop`), evaluasi prioritas 2-tingkat (Triase + Skor Hybrid) + tie-break FIFO, dan uji preemption. |
| **Fathir** | **Sinkronisasi & Penanganan Deadlock** | Implementasi primitif Mutex & Semaphore, antrean FIFO waiter dengan direct handoff, uji komparasi race condition shared counter, serta demonstrasi mitigasi deadlock (Lock Ordering). |

### Kesimpulan Akhir
1. **Pulse-OS membuktikan integrasi nyata** konsep sistem operasi dari tingkat terendah (interrupt hardware x86, stack manipulation) hingga abstraksi tingkat tinggi (RBAC, VFS, Multi-level Priority Scheduling).
2. Skenario terpadu **`demo-igd` berhasil mendemonstrasikan kelayakan sistem** secara holistik, deterministik, dan dapat diulang tanpa crash atau memory leak.
3. Seluruh syarat minimum dan kriteria kelulusan praktikum sistem operasi telah terpenuhi secara utuh dan terverifikasi di emulator QEMU.

---

# Sesi Tanya Jawab (Q&A)

*Terima kasih atas perhatian Bapak/Ibu Dosen dan Rekan-rekan Mahasiswa.*  
**Repositori Source Code:** [Pulse-OS Repository](https://github.com/MyboiE/Pulse-OS)  
**Dokumentasi Pengujian:** `demo-igd` (All-in-One Integration Test), `deadlocktest` (Uji Deadlock Terisolasi), `deadlocksafe` (Mitigasi Lock Ordering), `meminfo`, `role`, `ls`, `create`, `cat`, `write`, `rm`
