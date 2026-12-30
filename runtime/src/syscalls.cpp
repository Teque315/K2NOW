#include <kz/syscalls.h>
#include <cstdio>
#include <unordered_map>

const char* kz_syscall_name(u64 n) {
    switch (n) {
    case 1: return "sys_process_getpid";
    case 3: return "sys_process_exit";
    case 14: return "sys_process_is_spu_lock_line_reservation_address";
    case 25: return "sys_process_getppid";
    case 41: return "sys_ppu_thread_exit";
    case 90: return "sys_semaphore_create";
    case 92: return "sys_semaphore_wait";
    case 93: return "sys_semaphore_trywait";
    case 94: return "sys_semaphore_post";
    case 100: return "sys_mutex_create";
    case 102: return "sys_mutex_lock";
    case 104: return "sys_mutex_unlock";
    case 147: return "sys_time_get_current_time";
    case 160: return "sys_raw_spu_create";
    case 169: return "sys_spu_initialize";
    case 256: return "sys_spu_thread_group_create";
    case 271: return "sys_prx_load_module";
    case 332: return "sys_memory_allocate";
    case 348: return "sys_memory_get_user_memory_size";
    case 403: return "sys_tty_write";
    case 486: return "sys_timer_usleep";
    default: return "unknown";
    }
}

u64 kz_syscall(PPUContext& c, u8* base) {
    (void)base;
    const u64 n = c.gpr[11];
    static std::unordered_map<u64, unsigned> seen;
    unsigned count = ++seen[n];
    if (count <= 10 || (count % 10000) == 0) {
        std::fprintf(stderr, "[syscall] %llu (%s) r3=0x%llX r4=0x%llX r5=0x%llX\n",
            (unsigned long long)n, kz_syscall_name(n),
            (unsigned long long)c.gpr[3], (unsigned long long)c.gpr[4], (unsigned long long)c.gpr[5]);
    }
    switch (n) {
    case 1:  c.gpr[3] = 1; return 0; // getpid
    case 41: // ppu_thread_exit
    case 3:  // process_exit
        std::fprintf(stderr, "[syscall] process/thread exit requested (code=%llu)\n", (unsigned long long)c.gpr[3]);
        return 0;
    case 348: // memory_get_user_memory_size
        // write {total, available} as be32 if r3 points to struct
        return 0;
    case 486: return 0; // usleep (stub)
    default:
        c.gpr[3] = (u64)(s64)-2147418113; // CELL_ENOSYS-like placeholder
        return (u64)(s64)-2147418113;
    }
}
