#pragma once
#include <kz/base.h>

// PPU thread state handed to every recompiled function.
// The guest's 4 GB memory reservation lives at `base`; guest addresses are offsets from it.
struct PPUContext {
    u8* base = nullptr;
    u64 gpr[32]{};
    u64 cr = 0;      // condition register (8 x 4-bit fields packed into 32 bits)
    u64 lr = 0;      // link register
    u64 ctr = 0;     // count register
    u64 toc = 0;     // table of contents (r2)
    u64 xer = 0;     // exception/extension register (SO, OV, CA, byte count)
    u64 fpscr = 0;   // floating-point status and control register
    __m128i vr[32]{}; // VMX vector registers, byte-reversed (guest word 0 = host lane 3)
    __m128i vscr{};
    u32 reservation_addr = 0; // address reserved by lwarx/stwcx.
    bool reservation_valid = false;
};

// Every generated PPU function has this signature.
// Tail calls use [[clang::musttail]] so the guest call chain does not grow the host stack.
using PPUFunction = void (*)(PPUContext&, u8*);
