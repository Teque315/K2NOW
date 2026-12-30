#pragma once
#include <kz/ppu_context.h>

// Handles a PS3 lv2 syscall. Syscall number is in r11; args in r3-r10.
u64 kz_syscall(PPUContext& c, u8* base);
const char* kz_syscall_name(u64 n);
