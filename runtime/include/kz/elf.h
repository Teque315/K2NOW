#pragma once
#include <kz/base.h>
#include <kz/memory.h>
#include <string>
#include <vector>

struct LoadedElf {
    u64 entry_opd = 0;
    u32 entry_code = 0;
    u32 entry_toc = 0;
    u32 image_base = 0;
    u32 image_end = 0;
};

bool load_ppu_elf(const std::string& path, GuestMemory& mem, LoadedElf& out, std::string& err);
