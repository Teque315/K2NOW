#pragma once
#include <kz/base.h>
#include <string>

struct PPUInsn {
    u32 raw = 0;
    u32 op = 0;
    u32 xo = 0;
    u32 rt = 0, ra = 0, rb = 0, rs = 0; // rs aliases rt for stores
    u32 bo = 0, bi = 0, sh = 0, mb = 0, me = 0;
    s16 simm = 0;
    u16 uimm = 0;
    s32 bd = 0;      // branch displacement (bytes)
    u32 li = 0;      // branch immediate (raw field)
    bool aa = false, lk = false, rc = false;
    std::string mnemonic = "unknown";
};

PPUInsn decode_ppu(u32 raw);
std::string emit_ppu(const PPUInsn& in, u32 addr);
const char* gpr_name(u32 r);
