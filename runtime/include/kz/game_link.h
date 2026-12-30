#pragma once
#include <kz/base.h>
#include <kz/ppu_context.h>

// Versioned contract between the native runtime (exe) and the recompiled game module (dll).
// Bump this when the layout/signature changes; runtime must refuse mismatched modules.
static constexpr u32 KZ_GAME_LINK_VERSION = 1;

struct KzRuntimeExports {
    u32 version = KZ_GAME_LINK_VERSION;
    u8* guest_base = nullptr;
    u64 guest_size = 0;
    // TODO: syscall table, reservation/lock table, file/io, timing, audio, gpu callbacks.
};

struct KzGameExports {
    u32 version = KZ_GAME_LINK_VERSION;
    void (*entry)(PPUContext&, u8*) = nullptr;
    // TODO: PPU function table, SPU program table, hook originals.
};

extern "C" {
    // Exported by the game module; called by the runtime after load.
    typedef int (*kz_game_link_fn)(const KzRuntimeExports*, KzGameExports*);
}
