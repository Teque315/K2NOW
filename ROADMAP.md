# Roadmap — native Killzone 2 on Windows (AVX1 + FMA3, no AVX2)

## Approach

Static recompilation of the player's own PS3 game code, following the proven architecture of
`dodoflump/K2XPC` (audited 29 December 2026), with every AVX2 dependency removed from the start:

- `tools/ppurecomp`: PPU (PowerPC) machine code from the user's `EBOOT.elf` → C++ functions taking
  a `PPUContext&` and a pointer to the 4 GB big-endian guest memory reservation; tail calls use
  `[[clang::musttail]]`.
- `tools/spurecomp`: embedded SPU ELF programs → C++ translating each SPU instruction to native code,
  with an instruction-semantics test suite.
- `runtime`: PS3 OS/library layer (lv2 syscalls, SPURS job manager, filesystem, threads, timers,
  input, audio) and an executable that exports the runtime functions called by the generated module.
- `gpu`: Vulkan renderer executing RSX command streams; the game's own RSX shader programs are
  translated to SPIR-V and cached in the driver's pipeline cache.
- Launcher: requires the player's own copy; builds the game module and shader cache locally on
  first launch; ships no game code, data, images, or sound.

RPCS3 is a local reference for verifying guest behaviour, not part of the shipped port.

## ISA policy (no AVX2 anywhere)

| Forbidden | Use instead |
|---|---|
| `-march=x86-64-v3`, `-mavx2`, `/arch:AVX2` | `-mavx -mfma` (clang-cl: `-mavx -mfma`, dash-style flags) |
| `__m256`, `__m256d`, `__m256i`, `_mm256_*`, `ymm` | `__m128`/`__m128i` pairs or scalar code |
| `_mm_fmadd_*` (FMA3) | Allowed (AVX1 + FMA3 baseline supports it) |
| Runtime CPU dispatch to AVX2 | None; single AVX1 + FMA3 baseline |

Upstream AVX2 sites that must be rewritten in our implementation:

| Upstream location | What it does | Non-AVX2 replacement |
|---|---|---|
| `CMakeLists.txt:9`, `runtime/src/game_build.cpp:236,239,246`, `linux/ninja.py:11`, `linux/targets.py:3`, `linux/tools/ffmpeg.py:15`, `tools/spurecomp/spurecomp.py:762`, `tools/spurecomp/tests/CMakeLists.txt:15`, test `run.sh`/`mutate.py` scripts | Global `-march=x86-64-v3` and `/arch:AVX2` | `-mavx -mfma`, no `/arch:AVX2` |
| `runtime/include/kz/spu_ops.h` (`ext_to_double4`, `ext_fma`) | Extended-range SPU float FMA fast path using 256-bit double lanes | 128-bit SSE/AVX1 (`__m128d`) pairs or exact scalar form |
| `runtime/include/kz/spu_context.h` | 256-bit sleep-mask loads for DMA / line writes | 128-bit loads or scalar OR/compare |
| `runtime/src/spu.cpp` | 256-bit DMA copy and equality check | 128-bit copy/compare loop |
| `runtime/src/spu_native.cpp` | FMA3 plus `__m256` bone matrices | `__m128` pairs plus FMA3 |
| `runtime/src/gpu/state.cpp` | 256-bit index byte-order conversion, restart/min/max scan | 128-bit SSE/AVX1 loop or scalar scan |
| `runtime/src/gpu/texture.cpp`, `runtime/src/rsx_backend.h` | 256-bit texture/vertex byte swap | 128-bit `pshufb` or scalar `bswap` |
| `runtime/include/kz/ppu_ops.h`, `tools/ppurecomp/emit.cpp:114` | `_mm_fmadd_sd` / `_mm_fmadd_ps` (FMA3) | Keep (works on AVX1 + FMA3) |
| `linux/ffmpeg/config.h` | `HAVE_AVX2` etc. defines | Build ffmpeg with `--disable-x86asm` and no AVX2 defines |
| `README.md`, `tools/package/make_package.sh`, `docs/ARCHITECTURE.md` | Documented AVX2 requirement | Document AVX1 + FMA3 requirement |

Verification rule: every build flag file and every source file is checked for
`avx2|x86-64-v3|__m256|_mm256|ymm` before a release. Zero hits required.

## Phases and milestone gates

### Phase 0 — Charter and environment (current)
- [x] Inspect RPCS3 installation and game copy (read-only)
- [x] Audit upstream `dodoflump/K2XPC` for architecture and AVX2 sites
- [x] Choose AVX1 + FMA3 baseline and static-recomp blueprint
- [ ] Restore shell/compiler execution on this machine (currently blocked by `pwsh.EXE` elevation error 740)

### Phase 1 — Inventory and capture
- Identify the decrypted game EBOOT, embedded SPU ELFs, imports, and shaders from the player's copy.
- Use RPCS3 as a reference to record executed code regions, syscall/NID usage, and RSX command
  streams for comparison. No game data enters source control.

### Phase 2 — PPU / SPU static recompilers
- `tools/ppurecomp`: decode PPU instructions, emit C++ with guest context and tail calls; handle
  jump tables and indirect branches; verify against an instruction-level test suite.
- `tools/spurecomp`: translate all embedded SPU programs; verify float semantics (SPU extended-range
  float needs the exact scalar or 128-bit path — no 256-bit fast path).

### Phase 3 — Native runtime
- 4 GB big-endian guest memory reservation, lock/reservation table shared by game and runtime threads.
- lv2 syscalls, loader, SPURS, shared memory, events, threads, filesystem, timers, pad/keyboard/mouse,
  audio, save data.
- **Gate:** all PPU and SPU code compiles and links; entry point runs natively to the first imports.

### Phase 4 — Vulkan renderer
- Parse RSX command buffers; translate the game's RSX vertex/fragment programs to SPIR-V.
- Implement pipeline state, surfaces, depth/stencil, post-processing, and shader/pipeline caching.
- **Gate:** first frame, then menus, then in-game, matched against RPCS3/PS3 reference frames.

### Phase 5 — Launcher and local build
- Bundled toolchain (clang-cl, lld-link, Python) builds the game module from the player's own files
  on first launch; no game files in the package.
- Shader/pipeline preparation on first launch to avoid compilation stutter.
- **Gate:** clean install with no Visual Studio or Python installed builds and starts the game.

### Phase 6 — Validation and optimisation
- Full campaign and Skirmish, up to 4K, mouse and keyboard, no online multiplayer.
- Optimise the AVX1 + FMA3 hot paths (128-bit equivalents of upstream's AVX2 loops) and measure
  against the AVX2 baseline to quantify the cost.

## Known environment blocker

As of 29 December 2026 the agent's shell tool fails on every command with
`failed to spawn C:\Program Files\PowerShell\7\pwsh.EXE: The requested operation requires elevation.
(os error 740)`. File reads/writes work, so documentation and source drafting can proceed, but
cloning, compiling, and running RPCS3 or the port require shell execution to be restored first.
