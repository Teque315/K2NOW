# K2InMyOldPC-Recomp — Killzone 2 on Windows (native recomp)

Killzone 2 running natively on Windows, built on your PC from your own copy of the game.

This is **not an emulator**: the original PlayStation 3 game code is statically translated ahead of
time to native x86-64, and its graphics run on a Vulkan renderer. The original engine logic runs
directly on your processor, at the resolutions and frame rates of a modern PC.

## What it does

- Statically recompiles the PPU (PowerPC) code from your own decrypted `EBOOT.elf` into C++ and
  compiles it to native x86-64 on your machine, once.
- Statically recompiles the embedded SPU programs into native x86-64.
- Reimplements the PS3's OS/library layer (lv2, SPURS, filesystem, threads, input, audio) natively.
- Translates the game's own RSX shader programs to SPIR-V and draws them through a Vulkan renderer.
- Full campaign and Skirmish, up to 4K, with mouse and keyboard.

## What it doesn't do

- No online multiplayer.
- **Contains no game files**: no code, data, textures, sound, or artwork from Killzone 2. You supply
  your own copy and the port builds from it locally.
- Does not decrypt protected game files for you.
- Not a remaster: the original game's look, sound, and gameplay are preserved.
- No AVX2 code anywhere. Built for an **AVX1 + FMA3** baseline.

## CPU baseline: AVX1 + FMA3 (no AVX2)

Every compiler flag and every generated or handwritten code path in this project avoids AVX2:

- Allowed: x86-64 with SSE4.2, AVX1, and FMA3 (AMD FX-8350 / Piledriver class and newer).
- Forbidden: `-march=x86-64-v3`, `/arch:AVX2`, `-mavx2`, `__m256`, `__m256d`, `__m256i`,
  `_mm256_*`, `ymm` registers, and AVX2-only instructions.
- Build baseline: `-mavx -mfma` (Windows: clang-cl dash-style flags; Linux: clang with the same
  baseline). FMA3 `_mm_fmadd_*` is permitted; 256-bit vector work is written as 128-bit AVX1/SSE
  pairs or scalar loops.

## How it works

1. Point the launcher at your own copy of the game (disc files and updates).
2. On first launch, the PPU and SPU recompilers translate the game's PS3 machine code to C++ and
   compile a native game module on your PC.
3. The renderer prepares the Vulkan pipelines from the game's own shader programs.
4. The native runtime hosts the module and runs the game.

Nothing from the game is bundled or downloaded. The build outputs stay next to the installation.

## Requirements

- 64-bit Windows (or Linux) with a Vulkan-capable graphics card
- A processor with AVX1 and FMA3; **no AVX2 required**
- Your own legally owned copy of Killzone 2, with its updates
- Free disk space for the generated sources, objects, and shader cache

## RPCS3's role

RPCS3 is used only as a local reference and debugging tool (inspecting guest behaviour, syscalls,
and graphics command streams). The port itself does not embed or run RPCS3. See
[RPCS3-INVENTORY.md](RPCS3-INVENTORY.md) for the local setup and subsystem mapping.

## Roadmap

See [ROADMAP.md](ROADMAP.md) for the phased engineering plan and milestone gates.

## Disclaimer

This is an unofficial fan project, not affiliated with or endorsed by Sony Interactive Entertainment
or Guerrilla Games. Killzone 2 is a trademark of Sony Interactive Entertainment. You are responsible
for owning a legitimate copy of the game and for following the law in your region.

## License

[License for the project's own code to be chosen and stated here.]
