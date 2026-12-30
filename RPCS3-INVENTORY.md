# RPCS3 inventory and reference setup

Read-only findings from 29 December 2026. Nothing in this folder is copied or modified; game files
and RPCS3 caches stay where they are.

## Local paths

| Item | Path |
|---|---|
| RPCS3 executable | `C:\Users\pablo\Documents\Emulators\RPCS3\RPCS3 Win64 MSVC\rpcs3.exe` |
| Older RPCS3 build | `C:\Users\pablo\Documents\Emulators\RPCS3\RPCS3 Win64 MSVC\rpcs3_old\rpcs3.exe` |
| PPU program cache | `C:\Users\pablo\Documents\Emulators\RPCS3\RPCS3 Win64 MSVC\ppu_progs\` |
| SPU program cache | `C:\Users\pablo\Documents\Emulators\RPCS3\RPCS3 Win64 MSVC\spu_progs\` |
| Shader log | `C:\Users\pablo\Documents\Emulators\RPCS3\RPCS3 Win64 MSVC\shaderlog\` |
| Logs / captures / recordings | `...\log\`, `...\captures\`, `...\recordings\` |
| Killzone 2 (USA) copy | `C:\Users\pablo\Documents\PS3 Games\Killzone 2 (USA) (PS3)\` |
| Disc image and update | `Killzone 2 (USA) (PS3).iso`, `Update 1.29\` |
| Another game-data folder | `C:\Users\pablo\Documents\Killzone 2 PC Data\` (`logs\`, `update-fetch\`) |

## Role of RPCS3 in this project

RPCS3 is a **reference/debugger only**, not a runtime or dependency of the shipped port. Its
PPU/SPU caches, logs, and Vulkan RSX output provide ground truth while our own static recompilers,
runtime, and Vulkan renderer are written. The port does not bundle RPCS3, its DLLs, or any game
data. RPCS3 is GPL-licensed software; if any of its source is ever reused directly, the project must
comply with that license — otherwise use it purely as a behavioural reference.

## Subsystem mapping

| RPCS3 subsystem | Purpose when studying it | Our component |
|---|---|---|
| PPU decoder / analyser / JIT | Understand instruction semantics, register conventions, indirect branches | `tools/ppurecomp` (static C++ emit) |
| SPU interpreter / JIT | Verify SPU instruction and extended-range float semantics | `tools/spurecomp` + semantics tests |
| lv2 / HLE syscalls, module loader | Syscall/NID lists and expected behaviour | `runtime` syscall layer |
| SPURS / cell modules | Job scheduling, SPU program loading | `runtime` SPURS and job threads |
| RSX (Vulkan backend) | Command-buffer decoding, framebuffer and pipeline state | `gpu` Vulkan renderer |
| Shader translator / GLSL→SPIR-V | Verify RSX program translation results | `gpu` shader translator |
| Pad / audio / filesystem hosts | Input, audio output, save-data paths | `runtime` host services |

## Reference capture workflow (once shell execution is restored)

1. Run RPCS3 with the Vulkan backend enabled on the player's own copy.
2. Enable PPU/SPU programme dumping and detailed logging to collect executed code regions and
   syscall/NID traces.
3. Capture RSX command streams and shader programmes for comparison against our renderer's output.
4. Compare native port frames and logs against RPCS3's output; resolve differences against the
   game's own code rather than approximating them.

Keep all dumps, traces, and derived sources in ignored local directories. They must never enter
source control or the distributed package.

## Environment note

The agent's shell tool currently fails with
`C:\Program Files\PowerShell\7\pwsh.EXE: The requested operation requires elevation (os error 740)`,
so running RPCS3, git, or compilers from this session is blocked until that is resolved. All
inventory above was gathered by read-only file inspection and GitHub HTTP requests.
