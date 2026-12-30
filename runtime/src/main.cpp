#include <kz/game_link.h>
#include <kz/memory.h>
#include <cstdio>
#include <string>

bool kz_load_game_module(const char* path, const KzRuntimeExports& rt, KzGameExports& game);

static void usage() {
    std::fprintf(stderr,
        "K2InMyOldPC-Recomp (AVX1+FMA3 baseline, no AVX2)\n"
        "usage:\n"
        "  k2inmyoldpc-recomp --run <path-to-game-module>   load native game module (built locally from your own copy)\n"
        "  k2inmyoldpc-recomp --info                        show build/runtime info\n");
}

int main(int argc, char** argv) {
    std::fprintf(stdout, "K2InMyOldPC-Recomp scaffold (AVX1+FMA3). No game files are bundled.\n");
    if (argc < 2) { usage(); return 2; }

    std::string cmd = argv[1];
    if (cmd == "--info") {
        std::fprintf(stdout, "ISA baseline: AVX1+FMA3 (-mavx -mfma), AVX2 forbidden\n");
        std::fprintf(stdout, "renderer: Vulkan (stub)\n");
        std::fprintf(stdout, "game module: not built (requires player's own copy)\n");
        return 0;
    }
    if (cmd == "--run" && argc >= 3) {
        GuestMemory mem;
        if (!mem.reserve()) { std::fprintf(stderr, "failed to reserve 4GB guest memory\n"); return 1; }
        KzRuntimeExports rt{};
        rt.version = KZ_GAME_LINK_VERSION;
        rt.guest_base = mem.base();
        rt.guest_size = mem.size();
        KzGameExports game{};
        if (!kz_load_game_module(argv[2], rt, game)) return 1;
        if (!game.entry) { std::fprintf(stderr, "game module has no entry\n"); return 1; }
        PPUContext ctx{};
        ctx.base = mem.base();
        std::fprintf(stdout, "starting game module entry...\n");
        game.entry(ctx, mem.base());
        return 0;
    }

    usage();
    return 2;
}
