#include <kz/game_link.h>
#include <cstdio>

#ifdef _WIN32
#include <windows.h>
static void* open_module(const char* path) { return (void*)LoadLibraryA(path); }
static void* sym(void* m, const char* name) { return (void*)GetProcAddress((HMODULE)m, name); }
#else
#include <dlfcn.h>
static void* open_module(const char* path) { return dlopen(path, RTLD_NOW); }
static void* sym(void* m, const char* name) { return dlsym(m, name); }
#endif

bool kz_load_game_module(const char* path, const KzRuntimeExports& rt, KzGameExports& game) {
    void* mod = open_module(path);
    if (!mod) { std::fprintf(stderr, "game module not found: %s\n", path); return false; }
    auto link = (kz_game_link_fn)sym(mod, "kz_game_link");
    if (!link) { std::fprintf(stderr, "missing kz_game_link in %s\n", path); return false; }
    KzGameExports out{};
    int rc = link(&rt, &out);
    if (rc != 0) { std::fprintf(stderr, "kz_game_link failed: %d\n", rc); return false; }
    if (out.version != KZ_GAME_LINK_VERSION) {
        std::fprintf(stderr, "game module version mismatch (got %u expected %u)\n", out.version, KZ_GAME_LINK_VERSION);
        return false;
    }
    game = out;
    return true;
}
