#include <kz/game_link.h>
#include <cstdio>

extern "C" void (*kz_ppu_lookup(unsigned int addr))(PPUContext&, unsigned char*);

extern "C" void kz_call(PPUContext& c, unsigned char* base, unsigned int addr) {
    auto fn = kz_ppu_lookup(addr);
    if (fn) { fn(c, base); return; }
    static unsigned warned = 0;
    if (warned < 64) { std::fprintf(stderr, "[ppu] missing function 0x%08X\n", addr); warned++; }
}

extern "C" __declspec(dllexport) int kz_game_link(const KzRuntimeExports* rt, KzGameExports* out) {
    if (!rt || !out) return -1;
    if (rt->version != KZ_GAME_LINK_VERSION) {
        std::fprintf(stderr, "[game] runtime version mismatch\n");
        return -2;
    }
    out->version = KZ_GAME_LINK_VERSION;
    out->entry = kz_ppu_lookup(0x000105E0);
    std::fprintf(stdout, "[game] module linked. guest_base=%p size=0x%llX entry=%p\n", rt->guest_base, (unsigned long long)rt->guest_size, (void*)out->entry);
    return 0;
}
