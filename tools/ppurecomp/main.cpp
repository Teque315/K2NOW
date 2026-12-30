#include "emit.h"
#include <kz/base.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <string>
#include <vector>

struct Elf64Header {
    u64 entry = 0, phoff = 0, shoff = 0;
    u32 flags = 0;
    u16 type = 0, machine = 0, version = 0, ehsize = 0, phentsize = 0, phnum = 0;
};
struct Elf64Phdr {
    u32 type = 0, flags = 0;
    u64 offset = 0, vaddr = 0, paddr = 0, filesz = 0, memsz = 0, align = 0;
};
struct FuncDesc { u32 addr = 0; u32 toc = 0; };

static bool read_file(const char* path, std::vector<u8>& out) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return false;
    const std::streamsize n = f.tellg();
    if (n <= 0) return false;
    out.resize(size_t(n));
    f.seekg(0);
    return bool(f.read(reinterpret_cast<char*>(out.data()), n));
}
static Elf64Header parse_header(const std::vector<u8>& buf) {
    Elf64Header h;
    h.type = be16(buf.data() + 16); h.machine = be16(buf.data() + 18); h.version = be32(buf.data() + 20);
    h.entry = be64(buf.data() + 24); h.phoff = be64(buf.data() + 32); h.shoff = be64(buf.data() + 40);
    h.flags = be32(buf.data() + 48); h.ehsize = be16(buf.data() + 52); h.phentsize = be16(buf.data() + 54); h.phnum = be16(buf.data() + 56);
    return h;
}
static Elf64Phdr parse_phdr(const std::vector<u8>& buf, size_t o) {
    Elf64Phdr p;
    p.type = be32(buf.data() + o); p.flags = be32(buf.data() + o + 4);
    p.offset = be64(buf.data() + o + 8); p.vaddr = be64(buf.data() + o + 16);
    p.paddr = be64(buf.data() + o + 24); p.filesz = be64(buf.data() + o + 32);
    p.memsz = be64(buf.data() + o + 40); p.align = be64(buf.data() + o + 48);
    return p;
}
static const Elf64Phdr* find_phdr(const std::vector<Elf64Phdr>& ph, u64 va) {
    for (const auto& p : ph) if (va >= p.vaddr && va < p.vaddr + p.filesz) return &p;
    return nullptr;
}
static u32 read_u32_va(const std::vector<u8>& buf, const std::vector<Elf64Phdr>& ph, u64 va) {
    const Elf64Phdr* p = find_phdr(ph, va);
    if (!p || va + 4 > p->vaddr + p->filesz) return 0;
    return be32(buf.data() + size_t(p->offset + (va - p->vaddr)));
}
static bool in_exec(const std::vector<Elf64Phdr>& ph, u64 va) {
    for (const auto& p : ph) if ((p.flags & 1) && va >= p.vaddr && va < p.vaddr + p.filesz) return true;
    return false;
}

static std::vector<FuncDesc> discover_functions(const std::vector<u8>& buf, const std::vector<Elf64Phdr>& ph, u32 entry_opd) {
    std::set<u32> seen;
    std::vector<FuncDesc> out;
    auto add = [&](u32 addr, u32 toc) {
        if (!addr || (addr & 3) || !in_exec(ph, addr)) return;
        if (seen.insert(addr).second) out.push_back({addr, toc});
    };
    // Entry from OPD.
    add(read_u32_va(buf, ph, entry_opd), read_u32_va(buf, ph, entry_opd + 4));
    u32 main_toc = read_u32_va(buf, ph, entry_opd + 4);

    // Scan data segments for OPD-like pairs (code ptr, TOC ptr).
    for (const auto& p : ph) {
        if (p.flags & 1) continue; // skip executable
        if (p.filesz < 8) continue;
        for (u64 off = 0; off + 8 <= p.filesz; off += 4) {
            u32 a = be32(buf.data() + size_t(p.offset + off));
            u32 t = be32(buf.data() + size_t(p.offset + off + 4));
            if (!in_exec(ph, a) || (a & 3)) continue;
            // TOC heuristic: PS3 PPC64 typically uses one TOC base.
            if (t == main_toc) add(a, t);
        }
    }
    std::sort(out.begin(), out.end(), [](auto& a, auto& b){ return a.addr < b.addr; });
    return out;
}

static void emit_function(std::ofstream& out, const std::vector<u8>& buf, const std::vector<Elf64Phdr>& ph, const FuncDesc& fn) {
    char name[64]; std::snprintf(name, sizeof name, "sub_%08X", fn.addr);
    out << "void " << name << "(PPUContext& c, u8* base) {\n";
    out << "    // toc=0x" << std::hex << fn.toc << std::dec << "\n";
    // Emit a small sketch: first 64 instructions or until blr.
    for (u32 i = 0; i < 64; ++i) {
        u32 addr = fn.addr + i * 4;
        u32 raw = read_u32_va(buf, ph, addr);
        if (i == 0 && raw == 0) { out << "    // no bytes at entry\n"; break; }
        PPUInsn in = decode_ppu(raw);
        out << "    " << emit_ppu(in, addr);
        if (in.op == 19 && in.xo == 16) break; // blr
    }
    out << "}\n\n";
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: ppurecomp <decrypted EBOOT.elf> <outdir>\n");
        return 2;
    }
    std::vector<u8> buf;
    if (!read_file(argv[1], buf)) { std::fprintf(stderr, "cannot read %s\n", argv[1]); return 1; }
    if (buf.size() < 64 || std::memcmp(buf.data(), "\x7f" "ELF", 4) != 0 || buf[4] != 2 || buf[5] != 2) {
        std::fprintf(stderr, "not a 64-bit big-endian ELF (decrypt with the player's own tools first)\n");
        return 1;
    }
    Elf64Header h = parse_header(buf);
    if (h.machine != 21 || h.type != 2) { std::fprintf(stderr, "expected ET_EXEC/EM_PPC64\n"); return 1; }
    std::printf("entry OPD: 0x%llX, %u program headers\n", (unsigned long long)h.entry, h.phnum);

    std::vector<Elf64Phdr> ph;
    for (u32 i = 0; i < h.phnum; ++i) {
        size_t o = size_t(h.phoff) + size_t(i) * h.phentsize;
        if (o + 56 > buf.size()) break;
        ph.push_back(parse_phdr(buf, o));
        auto& p = ph.back();
        std::printf("  phdr %2u: type=%u va=0x%llX off=0x%llX filesz=0x%llX flags=%u\n", i, p.type, (unsigned long long)p.vaddr, (unsigned long long)p.offset, (unsigned long long)p.filesz, p.flags);
    }
    u32 entry_code = read_u32_va(buf, ph, h.entry);
    u32 entry_toc = read_u32_va(buf, ph, h.entry + 4);
    std::printf("entry code: 0x%08X, TOC: 0x%08X\n", entry_code, entry_toc);

    std::vector<FuncDesc> funcs = discover_functions(buf, ph, (u32)h.entry);
    std::printf("discovered %zu function descriptors\n", funcs.size());

    const std::string dir = argv[2];
    {
        std::ofstream out(dir + "/ppu_funcs.h", std::ios::binary);
        out << "#pragma once\n#include <kz/ppu_context.h>\n\n";
        for (auto& fn : funcs) { char n[64]; std::snprintf(n,sizeof n,"sub_%08X", fn.addr); out << "void " << n << "(PPUContext& c, u8* base);\n"; }
    }
    {
        std::ofstream out(dir + "/ppu_stubs.cpp", std::ios::binary);
        out << "#include \"ppu_funcs.h\"\n#include <kz/base.h>\n#include <cstdio>\n";
        out << "extern \"C\" void kz_call(PPUContext& c, unsigned char* base, unsigned int addr);\n\n";
        size_t limit = funcs.size() < 256 ? funcs.size() : 256; // scaffold: emit first chunk only
        for (size_t i = 0; i < limit; ++i) emit_function(out, buf, ph, funcs[i]);
        out << "// Scaffold note: " << funcs.size() << " functions discovered; emitted " << limit << " stubs.\n";
    }
    {
        std::ofstream out(dir + "/ppu_registry.cpp", std::ios::binary);
        out << "#include \"ppu_funcs.h\"\n#include <kz/ppu_context.h>\n";
        out << "struct PpuFunc { u32 addr; void (*fn)(PPUContext&,u8*); };\n";
        out << "static const PpuFunc kPpuFuncs[] = {\n";
        size_t limit = funcs.size() < 256 ? funcs.size() : 256;
        for (size_t i = 0; i < limit; ++i) { char n[64]; std::snprintf(n,sizeof n,"sub_%08X", funcs[i].addr); out << "  {0x" << std::hex << funcs[i].addr << std::dec << ", " << n << "},\n"; }
        out << "};\nextern const unsigned kPpuFuncCount = " << limit << ";\n";
        out << "extern \"C\" void (*kz_ppu_lookup(u32 addr))(PPUContext&,u8*) {\n";
        out << "  for (unsigned i=0;i<kPpuFuncCount;i++) if (kPpuFuncs[i].addr==addr) return kPpuFuncs[i].fn;\n";
        out << "  return nullptr;\n}\n";
    }
    {
        std::ofstream out(dir + "/CMakeLists.txt", std::ios::binary);
        out << "cmake_minimum_required(VERSION 3.20)\nproject(kz_ppu CXX)\nset(CMAKE_CXX_STANDARD 20)\n";
        out << "add_library(kz_ppu STATIC ppu_stubs.cpp ppu_registry.cpp)\n";
        out << "target_include_directories(kz_ppu PUBLIC . ${CMAKE_CURRENT_LIST_DIR}/../../runtime/include)\n";
        out << "target_compile_options(kz_ppu PRIVATE -O2 -mavx -mfma -fno-strict-aliasing -Wno-unused-parameter)\n";
    }
    std::printf("wrote %s/ppu_funcs.h, ppu_stubs.cpp, ppu_registry.cpp, CMakeLists.txt\n", dir.c_str());
    return 0;
}
