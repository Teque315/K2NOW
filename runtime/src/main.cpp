#include <kz/game_link.h>
#include <kz/memory.h>
#include <kz/elf.h>
#include <kz/syscalls.h>
#include <cstdio>
#include <string>

bool kz_load_game_module(const char* path, const KzRuntimeExports& rt, KzGameExports& game);

static void usage() {
    std::fprintf(stderr,
        "Killzone-2-running-natively-on-Windows (AVX1+FMA3 baseline, no AVX2)\n"
        "usage:\n"
        "  killzone-2-running-natively-on-windows --info\n"
        "  killzone-2-running-natively-on-windows --load-eboot <decrypted-EBOOT.elf>\n"
        "  killzone-2-running-natively-on-windows --run <game-module.dll> <decrypted-EBOOT.elf>\n");
}

int main(int argc, char** argv) {
    std::fprintf(stdout, "Killzone-2-running-natively-on-Windows (AVX1+FMA3). No game files are bundled.\n");
    if (argc < 2) { usage(); return 2; }

    std::string cmd = argv[1];
    if (cmd == "--info") {
        std::fprintf(stdout, "ISA baseline: AVX1+FMA3 (-mavx -mfma), AVX2 forbidden\n");
        std::fprintf(stdout, "renderer: Vulkan (stub)\n");
        std::fprintf(stdout, "game module: not built (requires player's own copy)\n");
        return 0;
    }
    if (cmd == "--load-eboot" && argc >= 3) {
        GuestMemory mem;
        if (!mem.reserve()) { std::fprintf(stderr, "failed to reserve 4GB guest memory\n"); return 1; }
        LoadedElf elf{}; std::string err;
        if (!load_ppu_elf(argv[2], mem, elf, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        std::fprintf(stdout, "[boot] guest memory ready, entry=0x%08X toc=0x%08X\n", elf.entry_code, elf.entry_toc);
        return 0;
    }
    if (cmd == "--run" && argc >= 4) {
        GuestMemory mem;
        if (!mem.reserve()) { std::fprintf(stderr, "failed to reserve 4GB guest memory\n"); return 1; }
        LoadedElf elf{}; std::string err;
        if (!load_ppu_elf(argv[3], mem, elf, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        KzRuntimeExports rt{};
        rt.version = KZ_GAME_LINK_VERSION;
        rt.guest_base = mem.base();
        rt.guest_size = mem.size();
        KzGameExports game{};
        if (!kz_load_game_module(argv[2], rt, game)) return 1;
        if (!game.entry) { std::fprintf(stderr, "game module has no entry\n"); return 1; }
        PPUContext ctx{}; ctx.base = mem.base(); ctx.gpr[2] = elf.entry_toc;
        std::fprintf(stdout, "[boot] starting entry 0x%08X toc=0x%08X\n", elf.entry_code, elf.entry_toc);
        game.entry(ctx, mem.base());
        std::fprintf(stdout, "[boot] entry returned\n");
        return 0;
    }
    usage();
    return 2;
}
