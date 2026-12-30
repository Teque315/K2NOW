#include <kz/elf.h>
#include <cstdio>
#include <cstring>
#include <fstream>

static bool read_file(const std::string& path, std::vector<u8>& out) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return false;
    auto n = f.tellg();
    if (n <= 0) return false;
    out.resize((size_t)n);
    f.seekg(0);
    return bool(f.read((char*)out.data(), n));
}

bool load_ppu_elf(const std::string& path, GuestMemory& mem, LoadedElf& out, std::string& err) {
    std::vector<u8> buf;
    if (!read_file(path, buf)) { err = "cannot read EBOOT: " + path; return false; }
    if (buf.size() < 64 || std::memcmp(buf.data(), "\x7f" "ELF", 4) != 0 || buf[4] != 2 || buf[5] != 2) {
        err = "not a 64-bit big-endian ELF (decrypt with player's tools first)"; return false;
    }
    u16 type = be16(buf.data()+16), machine = be16(buf.data()+18);
    u64 entry = be64(buf.data()+24), phoff = be64(buf.data()+32);
    u16 phentsize = be16(buf.data()+54), phnum = be16(buf.data()+56);
    if (machine != 21 || (type != 2 && type != 0xFFA4)) { err = "unexpected ELF type/machine"; return false; }
    if (!mem.base() && !mem.reserve()) { err = "failed to reserve guest memory"; return false; }

    for (u16 i = 0; i < phnum; ++i) {
        size_t o = (size_t)phoff + (size_t)i * phentsize;
        if (o + 56 > buf.size()) break;
        u32 ptype = be32(buf.data()+o);
        u64 poff = be64(buf.data()+o+8), vaddr = be64(buf.data()+o+16);
        u64 filesz = be64(buf.data()+o+32), memsz = be64(buf.data()+o+40);
        if (ptype != 1 /*PT_LOAD*/ || memsz == 0) continue;
        if (vaddr + memsz > mem.size()) { err = "segment outside 4GB reservation"; return false; }
        if (poff + filesz > buf.size()) { err = "segment outside file"; return false; }
        std::memcpy(mem.base() + (size_t)vaddr, buf.data() + (size_t)poff, (size_t)filesz);
        if (memsz > filesz) std::memset(mem.base() + (size_t)vaddr + (size_t)filesz, 0, (size_t)(memsz - filesz));
        u32 end = (u32)(vaddr + memsz);
        if (out.image_base == 0 || (u32)vaddr < out.image_base) out.image_base = (u32)vaddr;
        if (end > out.image_end) out.image_end = end;
        std::fprintf(stdout, "[elf] PT_LOAD va=0x%08X filesz=0x%llX memsz=0x%llX\n", (u32)vaddr, (unsigned long long)filesz, (unsigned long long)memsz);
    }
    out.entry_opd = entry;
    // Read OPD (code ptr, toc)
    if (entry + 8 <= mem.size()) {
        out.entry_code = be32(mem.base() + (size_t)entry);
        out.entry_toc  = be32(mem.base() + (size_t)entry + 4);
    }
    std::fprintf(stdout, "[elf] entry_opd=0x%llX code=0x%08X toc=0x%08X\n", (unsigned long long)entry, out.entry_code, out.entry_toc);
    return out.entry_code != 0;
}
