#include "emit.h"
#include <cstdio>
#include <sstream>

const char* gpr_name(u32 r) {
    static thread_local char b[16];
    std::snprintf(b, sizeof b, "c.gpr[%u]", r);
    return b;
}

static std::string r(u32 n) { return "c.gpr[" + std::to_string(n) + "]"; }
static std::string ra0(const PPUInsn& in) { return in.ra ? r(in.ra) : "0ull"; }

static std::string xo_name(u32 xo) {
    switch (xo) {
    case 0: return "cmp"; case 8: return "subfc"; case 10: return "addc";
    case 19: return "mfcr"; case 20: return "lwarx"; case 23: return "lwzx";
    case 24: return "slw"; case 26: return "cntlzw"; case 28: return "and";
    case 32: return "cmpl"; case 40: return "subf"; case 54: return "dcbst";
    case 60: return "andc"; case 62: return "wait"; case 83: return "mfmsr";
    case 104: return "neg"; case 124: return "nor"; case 150: return "stwcx.";
    case 151: return "stwx"; case 202: return "addze"; case 266: return "add";
    case 316: return "xor"; case 339: return "mfspr"; case 444: return "or";
    case 467: return "mtspr"; case 470: return "dcbi"; case 476: return "nand";
    case 495: return "divwu";
    case 922: return "extsh"; case 954: return "extsb"; case 983: return "extsw";
    default: return "xo" + std::to_string(xo);
    }
}

PPUInsn decode_ppu(u32 raw) {
    PPUInsn in;
    in.raw = raw;
    in.op = raw >> 26;
    in.rt = (raw >> 21) & 31;
    in.rs = in.rt;
    in.ra = (raw >> 16) & 31;
    in.rb = (raw >> 11) & 31;
    in.bo = (raw >> 21) & 31;
    in.bi = (raw >> 16) & 31;
    in.sh = (raw >> 11) & 31;
    in.mb = (raw >> 6) & 31;
    in.me = (raw >> 1) & 31;
    in.simm = (s16)(raw & 0xffff);
    in.uimm = (u16)(raw & 0xffff);
    in.bd = (s32)((s16)(raw & 0xfffc));
    in.li = raw & 0x03fffffc;
    if (in.li & 0x02000000) in.li |= 0xfc000000; // sign extend 26-bit
    in.aa = (raw >> 1) & 1;
    in.lk = raw & 1;
    in.rc = raw & 1;

    switch (in.op) {
    case 14: in.mnemonic = "addi"; break;
    case 15: in.mnemonic = "addis"; break;
    case 16: in.mnemonic = "bc"; break;
    case 17: in.mnemonic = "sc"; break;
    case 18: in.mnemonic = "b"; break;
    case 19: {
        u32 xo = (raw >> 1) & 0x3ff;
        in.xo = xo;
        if (xo == 16) in.mnemonic = "bclr";
        else if (xo == 528) in.mnemonic = "bcctr";
        else if (xo == 150) in.mnemonic = "isync";
        else in.mnemonic = "op19_" + std::to_string(xo);
        break;
    }
    case 24: in.mnemonic = "ori"; break;
    case 25: in.mnemonic = "oris"; break;
    case 26: in.mnemonic = "xori"; break;
    case 27: in.mnemonic = "xoris"; break;
    case 28: in.mnemonic = "andi."; break;
    case 29: in.mnemonic = "andis."; break;
    case 30: in.mnemonic = "rlwimi/rlwinm"; break; // simplified bucket
    case 31: {
        in.xo = (raw >> 1) & 0x3ff;
        in.mnemonic = xo_name(in.xo);
        break;
    }
    case 32: in.mnemonic = "lwz"; break;
    case 33: in.mnemonic = "lwzu"; break;
    case 34: in.mnemonic = "lbz"; break;
    case 36: in.mnemonic = "stw"; break;
    case 37: in.mnemonic = "stwu"; break;
    case 38: in.mnemonic = "stb"; break;
    case 40: in.mnemonic = "lhz"; break;
    case 44: in.mnemonic = "sth"; break;
    case 46: in.mnemonic = "lmw"; break;
    case 47: in.mnemonic = "stmw"; break;
    case 48: in.mnemonic = "lfs"; break;
    case 50: in.mnemonic = "lfd"; break;
    case 52: in.mnemonic = "stfs"; break;
    case 54: in.mnemonic = "stfd"; break;
    case 58: { // ld/std/lwa family (ds-form)
        u32 ds = raw & 3;
        if (ds == 0) in.mnemonic = "ld";
        else if (ds == 1) in.mnemonic = "ldu";
        else if (ds == 2) in.mnemonic = "lwa";
        break;
    }
    case 62: {
        u32 ds = raw & 3;
        if (ds == 0) in.mnemonic = "std";
        else if (ds == 1) in.mnemonic = "stdu";
        break;
    }
    default: break;
    }
    return in;
}

std::string emit_ppu(const PPUInsn& in, u32 addr) {
    char buf[512];
    const std::string RA = ra0(in);
    switch (in.op) {
    case 14: std::snprintf(buf,sizeof buf,"%s = (u64)((s64)%s + (s64)%d); // addi\n", r(in.rt).c_str(), RA.c_str(), (int)in.simm); return buf;
    case 15: std::snprintf(buf,sizeof buf,"%s = (u64)((s64)%s + ((s64)%d << 16)); // addis\n", r(in.rt).c_str(), RA.c_str(), (int)in.simm); return buf;
    case 18: {
        u32 target = in.aa ? (u32)in.li : (u32)(addr + (s32)in.li);
        if (in.lk) {
            std::snprintf(buf,sizeof buf,"c.lr = 0x%08Xull; kz_call(c, base, 0x%08X); // bl\n", addr+4, target);
        } else {
            std::snprintf(buf,sizeof buf,"/* b 0x%08X (unresolved tail jump in stub) */\n", target);
        }
        return buf;
    }
    case 16: std::snprintf(buf,sizeof buf,"/* bc bo=%u bi=%u bd=%d (cfg) */\n", in.bo, in.bi, in.bd); return buf;
    case 24: std::snprintf(buf,sizeof buf,"%s = %s | 0x%Xull; // ori\n", r(in.ra).c_str(), in.rs? r(in.rs).c_str():"0ull", in.uimm); return buf;
    case 25: std::snprintf(buf,sizeof buf,"%s = %s | (0x%Xull << 16); // oris\n", r(in.ra).c_str(), in.rs? r(in.rs).c_str():"0ull", in.uimm); return buf;
    case 26: std::snprintf(buf,sizeof buf,"%s = %s ^ 0x%Xull; // xori\n", r(in.ra).c_str(), r(in.rs).c_str(), in.uimm); return buf;
    case 27: std::snprintf(buf,sizeof buf,"%s = %s ^ (0x%Xull << 16); // xoris\n", r(in.ra).c_str(), r(in.rs).c_str(), in.uimm); return buf;
    case 28: std::snprintf(buf,sizeof buf,"%s = %s & 0x%Xull; /* andi. */\n", r(in.ra).c_str(), r(in.rs).c_str(), in.uimm); return buf;
    case 32: std::snprintf(buf,sizeof buf,"%s = (u64)be32(base + (u32)(%s + (s64)%d)); // lwz\n", r(in.rt).c_str(), RA.c_str(), (int)in.simm); return buf;
    case 33: std::snprintf(buf,sizeof buf,"{ u64 ea=%s + (s64)%d; %s = (u64)be32(base+(u32)ea); %s = ea; } // lwzu\n", RA.c_str(), (int)in.simm, r(in.rt).c_str(), r(in.ra).c_str()); return buf;
    case 34: std::snprintf(buf,sizeof buf,"%s = base[(u32)(%s + (s64)%d)]; // lbz\n", r(in.rt).c_str(), RA.c_str(), (int)in.simm); return buf;
    case 36: std::snprintf(buf,sizeof buf,"put_be32(base + (u32)(%s + (s64)%d), (u32)%s); // stw\n", RA.c_str(), (int)in.simm, r(in.rs).c_str()); return buf;
    case 37: std::snprintf(buf,sizeof buf,"{ u64 ea=%s + (s64)%d; put_be32(base+(u32)ea,(u32)%s); %s = ea; } // stwu\n", RA.c_str(), (int)in.simm, r(in.rs).c_str(), r(in.ra).c_str()); return buf;
    case 38: std::snprintf(buf,sizeof buf,"base[(u32)(%s + (s64)%d)] = (u8)%s; // stb\n", RA.c_str(), (int)in.simm, r(in.rs).c_str()); return buf;
    case 40: std::snprintf(buf,sizeof buf,"%s = be16(base + (u32)(%s + (s64)%d)); // lhz\n", r(in.rt).c_str(), RA.c_str(), (int)in.simm); return buf;
    case 44: std::snprintf(buf,sizeof buf,"{ u16 v=(u16)%s; u8* p=base+(u32)(%s + (s64)%d); p[0]=v>>8; p[1]=(u8)v; } // sth\n", r(in.rs).c_str(), RA.c_str(), (int)in.simm); return buf;
    case 58: { // ld/ldu/lwa ds
        s32 ds = (s16)(in.raw & 0xfffc);
        if ((in.raw & 3) == 0) std::snprintf(buf,sizeof buf,"%s = be64(base + (u32)(%s + (s64)%d)); // ld\n", r(in.rt).c_str(), RA.c_str(), ds);
        else if ((in.raw & 3) == 1) std::snprintf(buf,sizeof buf,"{ u64 ea=%s + (s64)%d; %s = be64(base+(u32)ea); %s = ea; } // ldu\n", RA.c_str(), ds, r(in.rt).c_str(), r(in.ra).c_str());
        else std::snprintf(buf,sizeof buf,"%s = (u64)(s64)(s32)be32(base + (u32)(%s + (s64)%d)); // lwa\n", r(in.rt).c_str(), RA.c_str(), ds);
        return buf;
    }
    case 62: {
        s32 ds = (s16)(in.raw & 0xfffc);
        if ((in.raw & 3) == 0) std::snprintf(buf,sizeof buf,"{ u64 v=%s; u8* p=base+(u32)(%s + (s64)%d); put_be32(p,(u32)(v>>32)); put_be32(p+4,(u32)v); } // std\n", r(in.rs).c_str(), RA.c_str(), ds);
        else std::snprintf(buf,sizeof buf,"{ u64 ea=%s + (s64)%d; u8* p=base+(u32)ea; u64 v=%s; put_be32(p,(u32)(v>>32)); put_be32(p+4,(u32)v); %s=ea; } // stdu\n", RA.c_str(), ds, r(in.rs).c_str(), r(in.ra).c_str());
        return buf;
    }
    case 19:
        if (in.xo == 16) return "return; // blr (simplified)\n";
        if (in.xo == 528) return "/* bcctr (indirect tail call) */\n";
        return "/* op19 */\n";
    case 31:
        switch (in.xo) {
        case 0: if (in.lk) std::snprintf(buf,sizeof buf,"/* cmp */\n"); else std::snprintf(buf,sizeof buf,"/* cmp */\n"); return buf;
        case 40: std::snprintf(buf,sizeof buf,"%s = %s - %s; // subf\n", r(in.rt).c_str(), r(in.rb).c_str(), r(in.ra).c_str()); return buf;
        case 266: std::snprintf(buf,sizeof buf,"%s = %s + %s; // add\n", r(in.rt).c_str(), r(in.ra).c_str(), r(in.rb).c_str()); return buf;
        case 444: if (in.rs==in.rb) std::snprintf(buf,sizeof buf,"%s = %s; // mr\n", r(in.ra).c_str(), r(in.rs).c_str()); else std::snprintf(buf,sizeof buf,"%s = %s | %s; // or\n", r(in.ra).c_str(), r(in.rs).c_str(), r(in.rb).c_str()); return buf;
        case 28: std::snprintf(buf,sizeof buf,"%s = %s & %s; // and\n", r(in.ra).c_str(), r(in.rs).c_str(), r(in.rb).c_str()); return buf;
        case 316: std::snprintf(buf,sizeof buf,"%s = %s ^ %s; // xor\n", r(in.ra).c_str(), r(in.rs).c_str(), r(in.rb).c_str()); return buf;
        case 124: std::snprintf(buf,sizeof buf,"%s = ~(%s | %s); // nor\n", r(in.ra).c_str(), r(in.rs).c_str(), r(in.rb).c_str()); return buf;
        case 339: {
            u32 spr = (in.rb << 5) | in.ra;
            if (spr == 8) return "c.gpr[" + std::to_string(in.rt) + "] = c.lr; // mflr\n";
            if (spr == 9) return "c.gpr[" + std::to_string(in.rt) + "] = c.ctr; // mfctr\n";
            return "/* mfspr */\n";
        }
        case 467: {
            u32 spr = (in.rb << 5) | in.ra;
            if (spr == 8) return "c.lr = c.gpr[" + std::to_string(in.rs) + "]; // mtlr\n";
            if (spr == 9) return "c.ctr = c.gpr[" + std::to_string(in.rs) + "]; // mtctr\n";
            return "/* mtspr */\n";
        }
        default: std::snprintf(buf,sizeof buf,"/* %s xo=%u */\n", in.mnemonic.c_str(), in.xo); return buf;
        }
    default:
        std::snprintf(buf,sizeof buf,"/* %s op=%u */\n", in.mnemonic.c_str(), in.op); return buf;
    }
}
