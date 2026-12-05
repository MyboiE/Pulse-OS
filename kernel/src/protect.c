#include "../include/kernel.h"
#include "../include/protect.h"
#include "../include/vfs.h"

static user_role_t current_system_role = ROLE_EMERGENCY_RECEPTION;

void protect_init(void) {
    current_system_role = ROLE_EMERGENCY_RECEPTION;
}

int check_access_permission(user_role_t current_role, user_role_t required_role) {
    if ((current_role != ROLE_VISITOR_ADMIN && current_role != ROLE_EMERGENCY_RECEPTION) ||
        (required_role != ROLE_VISITOR_ADMIN && required_role != ROLE_EMERGENCY_RECEPTION)) return 0;
    return current_role >= required_role;
}

int protect_resource_allowed(protected_resource_t resource) {
    if (resource == RESOURCE_VISITOR_ADMIN)
        return current_system_role == ROLE_VISITOR_ADMIN || current_system_role == ROLE_EMERGENCY_RECEPTION;
    if (resource == RESOURCE_EMERGENCY)
        return current_system_role == ROLE_EMERGENCY_RECEPTION;
    return 0;
}

int protect_set_role(user_role_t role) {
    if (role != ROLE_VISITOR_ADMIN && role != ROLE_EMERGENCY_RECEPTION) return 0;
    current_system_role = role;
    return 1;
}

const char *protect_role_name(void) {
    return current_system_role == ROLE_EMERGENCY_RECEPTION ? "Resepsionis IGD" : "Administrasi Pengunjung";
}

static void test_result(int ok, const char* message) {
    const char* result = ok ? "    [LULUS] " : "    [GAGAL] ";
    vga_print(result);
    vga_print(message);
    vga_print("\n");
    serial_print(result);
    serial_print(message);
    serial_print("\n");
}

void test_memory_protection_violation(void) {
    vga_print("\n[PERLINDUNGAN] Uji kontrol akses peran (RBAC perangkat lunak; bukan isolasi memori perangkat keras)\n");
    serial_print("\n[PROTECT] Role access-control test (software RBAC; not hardware memory isolation)\n");
    test_result(check_access_permission(ROLE_EMERGENCY_RECEPTION, ROLE_VISITOR_ADMIN),
                "peran resepsionis IGD diizinkan untuk administrasi pengunjung");
    test_result(!check_access_permission(ROLE_VISITOR_ADMIN, ROLE_EMERGENCY_RECEPTION),
                "administrasi pengunjung ditolak mengakses sumber daya IGD");
    test_result(!check_access_permission((user_role_t)99, ROLE_VISITOR_ADMIN),
                "peran tidak valid ditolak");
}

void protect_self_test(void) {
    user_role_t saved_role = current_system_role;
    protect_set_role(ROLE_VISITOR_ADMIN);
    test_result(protect_resource_allowed(RESOURCE_VISITOR_ADMIN),
                "operasi administrasi pengunjung diizinkan");
    test_result(!protect_resource_allowed(RESOURCE_EMERGENCY),
                "operasi IGD ditolak untuk administrasi pengunjung");
    protect_set_role(ROLE_EMERGENCY_RECEPTION);
    test_result(protect_resource_allowed(RESOURCE_EMERGENCY),
                "operasi IGD diizinkan untuk resepsionis IGD");

    int emergency_ready = vfs_create("rbac-emergency.test") == 0 &&
                          vfs_write("rbac-emergency.test", "protected") == 0;
    protect_set_role(ROLE_VISITOR_ADMIN);
    int visitor_create = vfs_create("visitor-rbac.test") == 0;
    int visitor_write = visitor_create && vfs_write("visitor-rbac.test", "visitor") == 0;
    char data[32];
    int visitor_read = visitor_write && vfs_read("visitor-rbac.test", data, sizeof(data)) == 0;
    int visitor_delete = visitor_read && vfs_delete("visitor-rbac.test") == 0;
    test_result(visitor_create && visitor_write && visitor_read && visitor_delete,
                "pembuatan, pembacaan, penulisan, dan penghapusan berkas pengunjung diizinkan");
    test_result(emergency_ready && vfs_read("rbac-emergency.test", data, sizeof(data)) != 0,
                "pengunjung ditolak membaca berkas IGD");
    test_result(emergency_ready && vfs_write("rbac-emergency.test", "tampered") != 0,
                "pengunjung ditolak mengubah berkas IGD");
    test_result(vfs_create("rbac-denied.test") != 0,
                "pengunjung ditolak membuat berkas IGD");
    test_result(emergency_ready && vfs_delete("rbac-emergency.test") != 0,
                "pengunjung ditolak menghapus berkas IGD");

    protect_set_role(ROLE_EMERGENCY_RECEPTION);
    int emergency_access = emergency_ready &&
        vfs_read("rbac-emergency.test", data, sizeof(data)) == 0 &&
        vfs_write("rbac-emergency.test", "authorized") == 0 &&
        vfs_delete("rbac-emergency.test") == 0;
    test_result(emergency_access, "resepsionis IGD diizinkan membaca, mengubah, dan menghapus berkas IGD");
    protect_set_role(saved_role);
}

int protect_current_role(void) {
    return current_system_role;
}

int protect_authorize(user_role_t required_role) {
    if (!check_access_permission(current_system_role, required_role)) {
        vga_print("\n[DENIED] Izin akses tidak cukup.\n");
        serial_print("[DENIED] Insufficient access permission.\n");
        return 0;
    }
    return 1;
}
