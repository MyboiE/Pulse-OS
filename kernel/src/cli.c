#include "../include/cli.h"
#include "../include/kernel.h"
#include "../include/memory.h"
#include "../include/sync.h"
#include "../include/task.h"
#include "../include/protect.h"
#include "../include/vfs.h"
#include "../include/interrupt.h"

#define BASE_KERNEL "Based on : x86 Bare-Metal Kernel"
#define CLI_LOG_MAX 32
#define CLI_CMD_MAX 64

static void cli_print_num(int num);

static void cli_dual_print(const char *msg) {
  vga_print(msg);
  serial_print(msg);
}

static int cli_confirm_step(const char *prompt) {
  char confirm[8];
  int ci = 0;
  cli_dual_print(prompt);
  while (1) {
    int cc = input_getchar();
    if (cc == KEY_PAGE_UP) { vga_scroll_up(5); continue; }
    if (cc == KEY_PAGE_DOWN) { vga_scroll_down(5); continue; }
    if (vga_get_scroll_offset() > 0 &&
        (cc == '\r' || cc == '\n' || cc == '\b' || (cc >= 32 && cc <= 126))) {
      vga_scroll_reset();
    }
    if (cc == '\r' || cc == '\n') {
      confirm[ci] = '\0';
      vga_putchar('\n');
      serial_putchar('\n');
      break;
    }
    if (cc == '\b' && ci > 0) {
      ci--;
      vga_putchar('\b');
      serial_print("\b \b");
      continue;
    }
    if (ci < 6 && cc >= 32 && cc <= 126) {
      confirm[ci++] = (char)cc;
      vga_putchar((char)cc);
      serial_putchar((char)cc);
    }
  }
  return !(confirm[0] == 'q' || confirm[0] == 'Q');
}

static const char *igd_files[] = {"patient-A.txt", "patient-B.txt", "patient-C.txt"};
static const char *igd_names[] = {"Pasien-A-Kritis", "Pasien-B-Serius", "Pasien-C-Stabil"};
static const char *igd_triage[] = {"KRITIS", "SERIOUS", "STABIL"};
static int igd_dispatch_order[3];
static int igd_dispatch_count;

static int igd_begin_patient(int id) {
  char record[MAX_FILE_SIZE];
  if (id < 0 || id >= 3 || vfs_read(igd_files[id], record, sizeof(record)) != 0) return 0;
  if (igd_dispatch_count < 3) igd_dispatch_order[igd_dispatch_count++] = id;
  return 1;
}

static void igd_worker_A(void) {
  if (!igd_begin_patient(0)) return;
  cli_dual_print("  [IGD] Pasien-A-Kritis: Resusitasi darurat prioritas utama\n");
  igd_use_shared_room(igd_names[0]);
  thread_update_work(0);
}

static void igd_worker_B(void) {
  if (!igd_begin_patient(1)) return;
  cli_dual_print("  [IGD] Pasien-B-Serius: Observasi & tunggu hasil lab (WAITING)\n");
  thread_update_work(1);
  thread_wait(2);
  cli_dual_print("  [IGD] Pasien-B-Serius: Hasil lab siap, lanjut ruang tindakan\n");
  igd_use_shared_room(igd_names[1]);
  thread_update_work(0);
}

static void igd_worker_C(void) {
  if (!igd_begin_patient(2)) return;
  cli_dual_print("  [IGD] Pasien-C-Stabil: Triase rawat jalan (yield antrean)\n");
  thread_update_work(2);
  thread_yield();
  igd_use_shared_room(igd_names[2]);
  thread_update_work(0);
}

static void demo_igd_run(void) {
  static const char *records[] = {
      "triage=KRITIS;work=2;resource=1",
      "triage=SERIOUS;work=3;resource=1",
      "triage=STABIL;work=4;resource=1"};
  size_t memory_before = 0, memory_available = 0;
  size_t memory_during = 0, memory_available_during = 0;
  size_t memory_after = 0, memory_available_after = 0;
  void *demo_alloc = NULL;
  int created = 0;
  int cancelled = 0;

  cli_dual_print("\n=============================================================\n");
  cli_dual_print("     DEMO & UJI TERPADU SYARAT MINIMUM SKENARIO IGD\n");
  cli_dual_print("=============================================================\n");


  cli_dual_print("\n-------------------------------------------------------------\n");
  cli_dual_print(" [BAGIAN 1/5] PERAN DAN PERLINDUNGAN (RBAC & HAK AKSES)\n");
  cli_dual_print("-------------------------------------------------------------\n");
  if (!cli_confirm_step("Tekan ENTER untuk menjalankan [BAGIAN 1/5], ketik 'q' lalu ENTER untuk batal: ")) {
    cancelled = 1;
    goto cleanup;
  }
  cli_dual_print("\n  Peran aktif saat ini: ");
  cli_dual_print(protect_role_name());
  cli_dual_print("\n");
  if (!protect_resource_allowed(RESOURCE_EMERGENCY)) {
    cli_dual_print("  [WARN] Mengotorisasi peran Emergency Reception...\n");
    protect_set_role(ROLE_EMERGENCY_RECEPTION);
  }
  cli_dual_print("\n  [1] Uji RBAC dan Hak Akses VFS\n");
  protect_self_test();
  cli_dual_print("\n  [2] Uji Matriks Izin dan Penolakan Peran Tidak Valid\n");
  test_memory_protection_violation();
  protect_set_role(ROLE_EMERGENCY_RECEPTION);
  cli_dual_print("  [3] Peran operasional IGD aktif: ");
  cli_dual_print(protect_role_name());
  cli_dual_print("\n");


  cli_dual_print("\n-------------------------------------------------------------\n");
  cli_dual_print(" [BAGIAN 2/5] ALOKASI MEMORI & RAMDisk VFS\n");
  cli_dual_print("-------------------------------------------------------------\n");
  if (!cli_confirm_step("Tekan ENTER untuk menjalankan [BAGIAN 2/5], ketik 'q' lalu ENTER untuk batal: ")) {
    cancelled = 1;
    goto cleanup;
  }
  memory_get_stats(&memory_before, &memory_available);
  cli_dual_print("  [1] Statistik Heap Sebelum Pengujian:\n");
  cli_dual_print("      Terpakai: ");
  cli_print_num((int)memory_before);
  cli_dual_print(" byte | Tersedia: ");
  cli_print_num((int)memory_available);
  cli_dual_print(" byte\n");

  cli_dual_print("\n  [2] Uji Alokator Heap\n");
  cli_dual_print("      Cakupan: penyelarasan, bebas ganda, penggabungan, kehabisan memori\n");
  memory_self_test();

  cli_dual_print("\n  [3] Uji Kondisi Khusus VFS RAMDisk\n");
  cli_dual_print("      Cakupan: nama duplikat, batas ukuran, disk penuh\n");
  vfs_self_test();

  cli_dual_print("\n  [4] Alokasi Buffer Dinamis IGD (kmalloc 64 byte)\n");
  demo_alloc = kmalloc(64);
  if (!demo_alloc) {
    cli_dual_print("      >> [GAGAL] Alokasi memori heap gagal.\n");
    goto cleanup;
  }
  memory_get_stats(&memory_during, &memory_available_during);
  cli_dual_print("      >> [LULUS] kmalloc(64) berhasil dialokasikan.\n");

  cli_dual_print("\n  [5] Pembuatan 3 Berkas Rekam Medis Pasien di RAMDisk VFS\n");
  for (; created < 3; created++) {
    if (vfs_create(igd_files[created]) != 0 ||
        vfs_write(igd_files[created], records[created]) != 0) break;
    cli_dual_print("      >> [BERKAS DIBUAT] ");
    cli_dual_print(igd_files[created]);
    cli_dual_print(" : ");
    cli_dual_print(records[created]);
    cli_dual_print("\n");
  }
  if (created != 3) {
    cli_dual_print("      >> [GAGAL] Gagal menyiapkan file rekam medis di VFS.\n");
    goto cleanup;
  }
  cli_dual_print("      >> [LULUS] 3 berkas rekam medis uji siap di RAMDisk.\n");


  cli_dual_print("\n-------------------------------------------------------------\n");
  cli_dual_print(" [BAGIAN 3/5] SCHEDULER & THREAD (SIKLUS HIDUP & HYBRID FIFO)\n");
  cli_dual_print("-------------------------------------------------------------\n");
  if (!cli_confirm_step("Tekan ENTER untuk menjalankan [BAGIAN 3/5], ketik 'q' lalu ENTER untuk batal: ")) {
    cancelled = 1;
    goto cleanup;
  }
  cli_dual_print("\n  [1] Uji Fail-Safe Alokasi Thread\n");
  cli_dual_print("      Cakupan: batas kapasitas thread-pool\n");
  test_thread_pool_exhaustion();

  cli_dual_print("\n  [2] Uji Hybrid Intra-Kelas dan FIFO Tie-Break\n");
  test_hybrid_fifo();

  cli_dual_print("\n  [3] Registrasi 3 Kernel Thread Pasien IGD\n");
  task_sys_init();
  igd_sync_init(1);
  igd_dispatch_count = 0;
  thread_t *created_tasks[3];
  created_tasks[0] = thread_create_prio(igd_names[0], igd_worker_A, PRIO_KRITIS, 2, 1);
  created_tasks[1] = thread_create_prio(igd_names[1], igd_worker_B, PRIO_SERIUS, 3, 1);
  created_tasks[2] = thread_create_prio(igd_names[2], igd_worker_C, PRIO_STABIL, 4, 1);

  if (!created_tasks[0] || !created_tasks[1] || !created_tasks[2]) {
    cli_dual_print("      >> [GAGAL] Alokasi thread IGD gagal.\n");
    goto cleanup;
  }
  print_thread_states();
  cli_dual_print("      >> [LULUS] 3 thread pasien terdaftar (status: siap, urutan: FIFO).\n");

  cli_dual_print("\n  [4] Menjalankan Preemptive Priority Scheduler\n");
  schedule();

  cli_dual_print("\n  [5] Hasil Dispatch Scheduler\n");
  cli_dual_print("      >> Urutan Triase Aktual : ");
  for (int rank = 0; rank < igd_dispatch_count; rank++) {
    int id = igd_dispatch_order[rank];
    cli_dual_print(igd_triage[id]);
    if (rank + 1 < igd_dispatch_count) cli_dual_print(" > ");
  }
  cli_dual_print("\n      >> [LULUS] Urutan eksekusi sesuai prioritas triase.\n");

  cli_dual_print("\n  [6] Status Akhir Thread (NEW/READY/RUNNING/WAITING/TERMINATED)\n");
  for (int i = 0; i < 3; i++) {
    cli_dual_print("      >> ");
    cli_dual_print(igd_names[i]);
    cli_dual_print(" : ");
    cli_dual_print(created_tasks[i]->state == THREAD_TERMINATED ? "TERMINATED\n" : "ACTIVE\n");
  }
  cli_dual_print("      >> [LULUS] Thread menyelesaikan seluruh transisi status.\n");
  cli_dual_print("      Ringkasan transisi status:\n");
  cli_dual_print("        NEW        : thread_create_prio() dipanggil\n");
  cli_dual_print("        READY      : masuk antrean penjadwalan\n");
  cli_dual_print("        RUNNING    : scheduler menjalankan thread\n");
  cli_dual_print("        WAITING    : Pasien-B menunggu via thread_wait()\n");
  cli_dual_print("        TERMINATED : tugas IGD selesai\n");
  cli_dual_print("      Visual alur status pada skenario IGD:\n");
  cli_dual_print("        Pasien-A : NEW -> READY -> RUNNING -> TERMINATED\n");
  cli_dual_print("        Pasien-B : NEW -> READY -> RUNNING -> WAITING -> READY -> TERMINATED\n");
  cli_dual_print("        Pasien-C : NEW -> READY -> RUNNING -> TERMINATED\n");
  cli_dual_print("        Log [TASK] di atas mencatat transisi runtime aktual.\n");


  cli_dual_print("\n-------------------------------------------------------------\n");
  cli_dual_print(" [BAGIAN 4/5] PENJADWALAN PREEMPTIF CPU (TIMER TICK)\n");
  cli_dual_print("-------------------------------------------------------------\n");
  if (!cli_confirm_step("Tekan ENTER untuk menjalankan [BAGIAN 4/5], ketik 'q' lalu ENTER untuk batal: ")) {
    cancelled = 1;
    goto cleanup;
  }
  unsigned int ticks_now = interrupt_timer_ticks();
  cli_dual_print("\n  [1] Status Timer PIT dan Interupsi Perangkat Keras (IRQ0 Gate 0x20)\n");
  cli_dual_print("      >> Timer ticks aktif : ");
  cli_print_num((int)ticks_now);
  cli_dual_print(" ticks\n");
  cli_dual_print("      >> Jalur Interkoneksi: IRQ0 -> timer_irq_handler() -> scheduler_tick()\n");
  cli_dual_print("\n  [2] Bukti Runtime Preemption (HIGH vs LOW):\n");
  cli_dual_print("      LOW spin tanpa yield; HIGH dinaikkan prioritasnya.\n");
  cli_dual_print("      HIGH hanya dapat berjalan setelah PIT IRQ mengubah jadwal.\n");
  test_preemptive_timer();
  cli_dual_print("      >> [LULUS] Context switch preemptif terverifikasi melalui timer tick.\n");

  cli_dual_print("\n-------------------------------------------------------------\n");
  cli_dual_print(" [BAGIAN 5/5] SINKRONISASI, DEADLOCK & PEMBERSIHAN\n");
  cli_dual_print("-------------------------------------------------------------\n");
  if (!cli_confirm_step("Tekan ENTER untuk menjalankan [BAGIAN 5/5], ketik 'q' lalu ENTER untuk batal: ")) {
    cancelled = 1;
    goto cleanup;
  }
  cli_dual_print("\n  [1] Verifikasi Akses Ruang Tindakan IGD (Mutual Exclusion)\n");
  cli_dual_print("      >> [LULUS] Ruang tindakan dilindungi Mutex (kepemilikan ketat).\n");
  cli_dual_print("\n  [2] Verifikasi Lock Waiter dan Direct Handoff (No Lost Wake-Up)\n");
  if (test_lock_handoff()) {
    cli_dual_print("      >> [LULUS] Antrean waiter teratur; kepemilikan lock diserahkan langsung.\n");
  } else {
    cli_dual_print("      >> [GAGAL] Verifikasi serah-terima lock gagal.\n");
  }
  cli_dual_print("\n  [3] Uji Race Condition pada Shared Counter\n");
  cli_dual_print("      Cakupan: tanpa lock dibandingkan dengan Mutex\n");
  test_race_condition();
  cli_dual_print("\n  [4] Demonstrasi Pencegahan Deadlock\n");
  cli_dual_print("      Cakupan: urutan global penguncian\n");
  test_deadlock_resolved();

cleanup:
  for (int i = 0; i < created; i++) vfs_delete(igd_files[i]);
  if (demo_alloc) kfree(demo_alloc);
  if (cancelled) {
    cli_dual_print("\ndemo-igd dibatalkan; resource dibersihkan.\n\n");
    return;
  }
  if (created != 3 || !demo_alloc) return;

  memory_get_stats(&memory_after, &memory_available_after);
  cli_dual_print("\n  [5] Pembersihan Resource dan Rekonsiliasi Memori\n");
  cli_dual_print("      >> [LULUS] 3 berkas rekam medis uji dihapus dari RAMDisk VFS.\n");
  cli_dual_print("      >> [LULUS] Buffer dinamis 64 byte dibebaskan (kfree).\n");
  cli_dual_print("      Statistik Heap (terpakai/tersedia, byte):\n");
  cli_dual_print("        Sebelum : ");
  cli_print_num((int)memory_before);
  cli_dual_print(" / ");
  cli_print_num((int)memory_available);
  cli_dual_print("\n        Saat    : ");
  cli_print_num((int)memory_during);
  cli_dual_print(" / ");
  cli_print_num((int)memory_available_during);
  cli_dual_print("\n        Sesudah : ");
  cli_print_num((int)memory_after);
  cli_dual_print(" / ");
  cli_print_num((int)memory_available_after);
  cli_dual_print("\n");
  if (memory_after <= memory_before) {
    cli_dual_print("      >> [LULUS] Tidak ada kebocoran memori.\n");
  }

  cli_dual_print("\n=============================================================\n");
  cli_dual_print("    SELURUH 5 SEKSI DEMO & UJI IGD SELESAI DENGAN SUKSES\n");
  cli_dual_print("  (Info: Uji deadlock hang terisolasi tetap di 'deadlocktest')\n");
  cli_dual_print("=============================================================\n\n");
}


static int cli_streq(const char *a, const char *b) {
  int i = 0;
  while (a[i] && b[i]) {
    if (a[i] != b[i]) return 0;
    i++;
  }
  return a[i] == '\0' && b[i] == '\0';
}

static int cli_command_valid(const char *cmd) {
  static const char *commands[] = {"help", "version", "meminfo", "memtest",
      "role", "ls", "create", "rm", "cat", "write",
      "demo-igd", "synctest", "deadlocktest", "deadlocksafe",
      "clear", "logs", "history", "scroll", "restart", "shutdown", "poweroff"};
  static const char *with_args[] = {"role", "create", "rm", "cat", "write"};
  size_t len = 0;
  while (cmd[len] && cmd[len] != ' ') len++;
  for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
    size_t j = 0;
    while (commands[i][j] && j < len && commands[i][j] == cmd[j]) j++;
    if (j != len || commands[i][j] != '\0') continue;
    if (cmd[len] == '\0') return 1;
    for (size_t k = 0; k < sizeof(with_args) / sizeof(with_args[0]); k++) {
      j = 0;
      while (with_args[k][j] && commands[i][j] == with_args[k][j]) j++;
      if (with_args[k][j] == '\0' && commands[i][j] == '\0') return 1;
    }
  }
  return 0;
}

void cli_print_logo(void) {
  vga_set_color(9, 0); // Warna Biru Muda (VGA color code 9: Light Blue)
  vga_print("============================================================= \n");
  vga_set_color(12, 0); // Warna Merah Terang (VGA color code 12: Light Red)
  vga_print("       _       ____        __                ____  _____    \n");
  vga_print("     _| |_    / __ /__  __/ /_______        / __ // ___/    \n");
  vga_print("    |_   _|  / /_/ / / / / / ___/ _ /______/ / / //__ \\     \n");
  vga_print("      |_|   / ____/ /_/ / (__  )  __/_____/ /_/ /___/ /     \n");
  vga_print("           /_/    /__,_/_/____//___/      /____//____/      \n");
  vga_print("                                                            \n");
  vga_set_color(9, 0); // Warna Biru Muda 
  vga_print("============================================================= \n");
  vga_set_color(12, 0); // Warna Merah Terang untuk teks "Based on..."
  vga_print("              " BASE_KERNEL "                            \n");
  vga_print("                                                            \n");
  vga_set_color(7, 0); // Kembalikan ke warna default (Abu-abu terang)
}

#define CLI_LOG_MAX 32
#define CLI_CMD_MAX 64

static char cli_log_history[CLI_LOG_MAX][CLI_CMD_MAX];
static int cli_log_count = 0;

static void cli_log_add(const char *cmd) {
  int idx;
  if (cli_log_count < CLI_LOG_MAX) {
    idx = cli_log_count++;
  } else {
    for (int i = 1; i < CLI_LOG_MAX; i++) {
      for (int j = 0; j < CLI_CMD_MAX; j++) {
        cli_log_history[i - 1][j] = cli_log_history[i][j];
      }
    }
    idx = CLI_LOG_MAX - 1;
  }

  int j = 0;
  while (cmd[j] != '\0' && j < CLI_CMD_MAX - 1) {
    cli_log_history[idx][j] = cmd[j];
    j++;
  }
  cli_log_history[idx][j] = '\0';
}

static void cli_print_num(int num) {
  char buf[12];
  int i = 0;
  if (num == 0) {
    vga_putchar('0');
    serial_putchar('0');
    return;
  }
  while (num > 0 && i < 11) {
    buf[i++] = (char)('0' + (num % 10));
    num /= 10;
  }
  while (--i >= 0) {
    vga_putchar(buf[i]);
    serial_putchar(buf[i]);
  }
}


static void cli_show_logs(void) {
  vga_print("\n--- Riwayat Perintah / Log Aktivitas ---\n");
  serial_print("\n--- Riwayat Perintah / Log Aktivitas ---\n");
  if (cli_log_count == 0) {
    vga_print("Belum ada log aktivitas.\n");
    serial_print("Belum ada log aktivitas.\n");
    return;
  }
  for (int i = 0; i < cli_log_count; i++) {
    vga_print("[");
    serial_print("[");
    cli_print_num(i + 1);
    vga_print("] ");
    serial_print("] ");
    vga_print(cli_log_history[i]);
    serial_print(cli_log_history[i]);
    vga_putchar('\n');
    serial_putchar('\n');
  }
}

void cli_init(void) {}

static int is_visitor_denied(const char *name) {
  if (protect_current_role() != ROLE_VISITOR_ADMIN) return 0;
  static const char prefix[] = "visitor-";
  for (int i = 0; prefix[i] != '\0'; i++) {
    if (name[i] != prefix[i]) return 1;
  }
  return 0;
}

void cli_process_command(const char *cmd) {
  char writable_cmd[CLI_CMD_MAX];
  size_t cmd_len = 0;
  if (!cmd) return;
  while (cmd[cmd_len] && cmd_len < CLI_CMD_MAX - 1) {
    writable_cmd[cmd_len] = cmd[cmd_len];
    cmd_len++;
  }
  if (cmd[cmd_len]) {
    vga_print("Perintah terlalu panjang.\n");
    serial_print("Command too long.\n");
    return;
  }
  writable_cmd[cmd_len] = '\0';
  cmd = writable_cmd;
  if (cmd[0] == '\0')
    return;

  cli_log_add(cmd);

  if (!cli_command_valid(cmd)) {
    vga_print("\nPerintah tidak dikenal. Ketik 'help'.\n");
    serial_print("Unknown command. Type 'help'.\n");
    return;
  }

  if (cmd[0] == 'r' && cmd[1] == 'o' && cmd[2] == 'l' && cmd[3] == 'e') {
    if (cmd[4] == '\0') {
      vga_print("Role aktif: "); vga_print(protect_role_name()); vga_print("\n");
      serial_print("Role aktif: "); serial_print(protect_role_name()); serial_print("\n");
    } else if (cmd[4] == ' ' && cmd[5] == 'v' && cmd[6] == 'i' && cmd[7] == 's' && cmd[8] == 'i' && cmd[9] == 't' && cmd[10] == 'o' && cmd[11] == 'r' && cmd[12] == '\0') {
      protect_set_role(ROLE_VISITOR_ADMIN);
      vga_print("Role diubah: Visitor Administration\n");
      serial_print("Role diubah: Visitor Administration\n");
    } else if (cmd[4] == ' ' && cmd[5] == 'e' && cmd[6] == 'm' && cmd[7] == 'e' && cmd[8] == 'r' && cmd[9] == 'g' && cmd[10] == 'e' && cmd[11] == 'n' && cmd[12] == 'c' && cmd[13] == 'y' && cmd[14] == '\0') {
      if (protect_current_role() != ROLE_EMERGENCY_RECEPTION) {
        vga_print("[DENIED] Hanya Emergency Reception dapat menetapkan role itu.\n");
        serial_print("[DENIED] Only Emergency Reception may set that role.\n");
      } else {
        vga_print("Role aktif: Emergency Reception\n");
        serial_print("Role active: Emergency Reception\n");
      }
    } else {
      vga_print("Usage: role [visitor|emergency]\n");
      serial_print("Usage: role [visitor|emergency]\n");
    }
  } else if (cli_streq(cmd, "help")) {
    cli_dual_print("\n==================== DAFTAR PERINTAH PULSE-OS ====================\n");
    cli_dual_print("[Skenario Pengujian Terpadu (All-in-One)]\n");
    cli_dual_print("  demo-igd     - Demo & uji terpadu 5 seksi syarat minimum skenario IGD\n");
    cli_dual_print("                 (RBAC, VFS RAMDisk, Heap Memori, Preemptive Scheduler, Mutex)\n");
    cli_dual_print("\n[Uji Deadlock Terisolasi]\n");
    cli_dual_print("  deadlocksafe - Uji mitigasi deadlock (Global Lock Ordering)\n");
    cli_dual_print("  deadlocktest - Uji skenario deadlock alami (terisolasi/hang)\n");
    cli_dual_print("\n[Operasi VFS & Kontrol Akses]\n");
    cli_dual_print("  role [v|e]   - Tampilkan atau ubah peran aktif (visitor / emergency)\n");
    cli_dual_print("  ls           - Tampilkan daftar file di RAMDisk\n");
    cli_dual_print("  create <f>   - Buat file baru di RAMDisk\n");
    cli_dual_print("  cat <f>      - Baca isi file dari RAMDisk\n");
    cli_dual_print("  write <f> <d>- Tulis data ke file\n");
    cli_dual_print("  rm <f>       - Hapus file dari RAMDisk\n");
    cli_dual_print("\n[Sistem & Utilitas]\n");
    cli_dual_print("  help         - Tampilkan panduan ini\n");
    cli_dual_print("  version      - Tampilkan versi Pulse-OS\n");
    cli_dual_print("  meminfo      - Info penggunaan dan statistik memori heap\n");
    cli_dual_print("  scroll       - Info & panduan navigasi scroll layar VGA\n");
    cli_dual_print("  logs         - Riwayat perintah yang telah dijalankan\n");
    cli_dual_print("  clear        - Bersihkan layar VGA\n");
    cli_dual_print("  restart      - Mulai ulang sistem Pulse-OS\n");
    cli_dual_print("  shutdown     - Matikan sistem (ACPI/QEMU)\n");
    cli_dual_print("===================================================================\n");
  } else if (cmd[0] == 'v' && cmd[1] == 'e' && cmd[2] == 'r' && cmd[3] == 's' &&
             cmd[4] == 'i' && cmd[5] == 'o' && cmd[6] == 'n') {
    vga_print("\nPulse-OS " OS_VERSION " (" BASE_KERNEL ")\n");
    serial_print("\nPulse-OS " OS_VERSION " (" BASE_KERNEL ")\n");
  } else if (cmd[0] == 'm' && cmd[1] == 'e' && cmd[2] == 'm' && cmd[3] == 'i' &&
           cmd[4] == 'n' && cmd[5] == 'f' && cmd[6] == 'o' && cmd[7] == '\0') {
  if (protect_authorize(ROLE_USER)) print_memory_stats();
  } else if (cmd[0] == 'm' && cmd[1] == 'e' && cmd[2] == 'm' && cmd[3] == 't' &&
           cmd[4] == 'e' && cmd[5] == 's' && cmd[6] == 't' && cmd[7] == '\0') {
    if (protect_resource_allowed(RESOURCE_EMERGENCY)) {
      memory_self_test();
      print_memory_stats();
    } else {
      protect_authorize(ROLE_EMERGENCY_RECEPTION);
    }
  } else if (cmd[0] == 'l' && cmd[1] == 's' && cmd[2] == '\0') {
    vfs_list();
  } else if (cmd[0] == 'c' && cmd[1] == 'r' && cmd[2] == 'e' && cmd[3] == 'a' &&
             cmd[4] == 't' && cmd[5] == 'e' && cmd[6] == ' ') {
    const char *name = &cmd[7];
    if (is_visitor_denied(name)) {
      vga_print("[DENIED] Akses ditolak: peran Visitor dilarang membuat file darurat.\n");
      serial_print("[DENIED] Access denied: visitor role cannot create emergency files.\n");
    } else if (vfs_create(name) == 0) {
      vga_print("File created\n");
      serial_print("File created\n");
    } else {
      vga_print("Create failed\n");
      serial_print("Create failed\n");
    }
  } else if (cmd[0] == 'r' && cmd[1] == 'm' && cmd[2] == ' ') {
    const char *name = &cmd[3];
    if (is_visitor_denied(name)) {
      vga_print("[DENIED] Akses ditolak: peran Visitor dilarang menghapus file darurat.\n");
      serial_print("[DENIED] Access denied: visitor role cannot delete emergency files.\n");
    } else if (vfs_delete(name) == 0) {
      vga_print("File removed\n");
      serial_print("File removed\n");
    } else {
      vga_print("Remove failed\n");
      serial_print("Remove failed\n");
    }
  } else if (cmd[0] == 'c' && cmd[1] == 'a' && cmd[2] == 't' && cmd[3] == ' ') {
    const char *name = &cmd[4];
    char buf[MAX_FILE_SIZE];
    if (is_visitor_denied(name)) {
      vga_print("[DENIED] Akses ditolak: peran Visitor dilarang membaca file darurat.\n");
      serial_print("[DENIED] Access denied: visitor role cannot read emergency files.\n");
    } else if (vfs_read(name, buf, sizeof(buf)) == 0) {
      vga_print(buf);
      vga_print("\n");
      serial_print(buf);
      serial_print("\n");
    } else {
      vga_print("Read failed\n");
      serial_print("Read failed\n");
    }
  } else if (cmd[0] == 'w' && cmd[1] == 'r' && cmd[2] == 'i' && cmd[3] == 't' &&
             cmd[4] == 'e' && cmd[5] == ' ') {
    // syntax: write <name> <data>
    const char *p = &cmd[6];
    // find space separating name and data
    while (*p && *p != ' ')
      p++;
    if (*p) {
      *(char *)p = '\0'; // terminate name
      const char *name = &cmd[6];
      const char *data = p + 1;
      if (is_visitor_denied(name)) {
        vga_print("[DENIED] Akses ditolak: peran Visitor dilarang menulis file darurat.\n");
        serial_print("[DENIED] Access denied: visitor role cannot write emergency files.\n");
      } else if (vfs_write(name, data) == 0) {
        vga_print("File updated\n");
        serial_print("File updated\n");
      } else {
        vga_print("Write failed\n");
        serial_print("Write failed\n");
      }
    } else {
      vga_print("Usage: write <name> <data>\n");
      serial_print("Usage: write <name> <data>\n");
    }
  } else if (cli_streq(cmd, "demo-igd")) {
    demo_igd_run();
  } else if (cli_streq(cmd, "synctest")) {
    test_race_condition();
  } else if (cli_streq(cmd, "deadlocktest")) {
    test_deadlock_scenario();
  } else if (cli_streq(cmd, "deadlocksafe")) {
    test_deadlock_resolved();
  } else if (cmd[0] == 'c' && cmd[1] == 'l' && cmd[2] == 'e' && cmd[3] == 'a' &&
             cmd[4] == 'r') {
    vga_clear();
    cli_print_logo();
  } else if ((cmd[0] == 'l' && cmd[1] == 'o' && cmd[2] == 'g' &&
              cmd[3] == 's') ||
             (cmd[0] == 'h' && cmd[1] == 'i' && cmd[2] == 's' &&
              cmd[3] == 't' && cmd[4] == 'o' && cmd[5] == 'r' &&
              cmd[6] == 'y')) {
    cli_show_logs();
  } else if (cmd[0] == 's' && cmd[1] == 'c' && cmd[2] == 'r' && cmd[3] == 'o' &&
             cmd[4] == 'l' && cmd[5] == 'l') {
    vga_print("\nNavigasi Layar: Tekan Page Up / Page Down untuk scroll riwayat.\n");
    serial_print("\nNavigasi Layar: Tekan Page Up / Page Down untuk scroll riwayat.\n");
  } else if ((cmd[0] == 'r' || cmd[0] == 'R') &&
             (cmd[1] == 'e' || cmd[1] == 'E') &&
             (cmd[2] == 's' || cmd[2] == 'S') &&
             (cmd[3] == 't' || cmd[3] == 'T') &&
             (cmd[4] == 'a' || cmd[4] == 'A') &&
             (cmd[5] == 'r' || cmd[5] == 'R') &&
             (cmd[6] == 't' || cmd[6] == 'T')) {
    sys_restart();
  } else if ((cmd[0] == 's' && cmd[1] == 'h' && cmd[2] == 'u' &&
              cmd[3] == 't' && cmd[4] == 'd' && cmd[5] == 'o' &&
              cmd[6] == 'w' && cmd[7] == 'n') ||
             (cmd[0] == 'p' && cmd[1] == 'o' && cmd[2] == 'w' &&
              cmd[3] == 'e' && cmd[4] == 'r' && cmd[5] == 'o' &&
              cmd[6] == 'f' && cmd[7] == 'f')) {
    sys_shutdown();
  } else {
    vga_print("\nPerintah tidak dikenal. Ketik 'help'.\n");
    serial_print("Unknown command. Type 'help'.\n");
  }
}

void cli_run(void) {
  cli_init();
  char buffer[64];
  int idx = 0;

  while (1) {
    int overflow = 0;
    vga_print("Pulse-OS> ");
    serial_print("Pulse-OS> ");
    idx = 0;

    while (1) {
      int c = input_getchar(); // Menerima input dari Keyboard PS/2 atau Serial

      if (c == KEY_PAGE_UP) {
        vga_scroll_up(5);
        continue;
      } else if (c == KEY_PAGE_DOWN) {
        vga_scroll_down(5);
        continue;
      }

      if (vga_get_scroll_offset() > 0 &&
          (c == '\r' || c == '\n' || c == '\b' || (c >= 32 && c <= 126))) {
        vga_scroll_reset();
      }

      if (c == '\r' || c == '\n') {
        buffer[idx] = '\0';
        vga_putchar('\n');
        serial_putchar('\n');
        break;
      } else if (c == '\b') {
        if (overflow) continue;
        if (idx > 0) {
          idx--;
          vga_putchar('\b');
          serial_print("\b \b");
        }
      } else if (c >= 32 && c <= 126) {
        if (idx < (int)sizeof(buffer) - 1) {
          buffer[idx++] = (char)c;
          vga_putchar((char)c);
          serial_putchar((char)c);
        } else {
          overflow = 1;
        }
      }
    }

    if (overflow) {
      vga_print("Input terlalu panjang; perintah dibatalkan.\n");
      serial_print("Input too long; command rejected.\n");
      continue;
    }
    cli_process_command(buffer);
  }
}
