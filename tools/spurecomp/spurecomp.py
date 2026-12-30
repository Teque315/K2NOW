#!/usr/bin/env python3
"""SPU static recompiler scaffolding (Phase 2).

Scans the player's own decrypted EBOOT.elf for embedded SPU ELF programs, lists their
sizes and entry points, and emits C++ translation skeletons.

ISA policy: AVX1 + FMA3 only. No AVX2 / 256-bit intrinsics. Extended-range SPU float
(fma/fms/fnms/dfma) is translated to the exact scalar or 128-bit path (TODO in emitter).
"""
import argparse, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import spu_isa  # noqa: E402

ELF_MAGIC = b"\x7fELF"
EM_SPU = 23

def find_spu_elfs(blob):
    start = 0
    while True:
        off = blob.find(ELF_MAGIC, start)
        if off < 0 or off + 52 > len(blob):
            return
        start = off + 4
        if blob[off + 4] != 1 or blob[off + 5] != 2:
            continue
        e_type, e_machine, _ = struct.unpack_from(">HHI", blob, off + 16)
        e_entry, e_phoff, _, _ = struct.unpack_from(">IIII", blob, off + 24)
        _, e_phentsize, e_phnum = struct.unpack_from(">HHH", blob, off + 40)
        if e_machine != EM_SPU or e_phnum == 0 or e_phentsize < 32:
            continue
        if e_phoff + e_phnum * e_phentsize > len(blob) - off:
            continue
        ls_size = 0; valid = True; segs = []
        for i in range(e_phnum):
            p_type, p_off, p_va, p_paddr, p_filesz, p_memsz, p_flags, p_align = \
                struct.unpack_from(">IIIIIIII", blob, off + e_phoff + i * e_phentsize)
            if p_off + p_filesz > len(blob) - off:
                valid = False; break
            ls_size = max(ls_size, p_va + p_memsz)
            segs.append((p_off, p_va, p_filesz, p_memsz, p_flags))
        if valid:
            yield {"off": off, "type": e_type, "entry": e_entry, "ls_size": ls_size, "segs": segs}

def emit_spu_program(out, prog, index, blob):
    name = f"spu_prog_{index:02d}"
    out.write(f"// {name}: file_off=0x{prog['off']:08X} entry=0x{prog['entry']:08X} ls=0x{prog['ls_size']:X}\n")
    out.write(f"static void {name}(unsigned char* ls, unsigned int entry) {{\n")
    out.write("    (void)ls; (void)entry;\n")
    # emit a small decode sketch from first executable segment
    count = 0
    for p_off, p_va, p_filesz, p_memsz, p_flags in prog["segs"]:
        if not (p_flags & 1) or p_filesz < 4:
            continue
        for k in range(0, min(p_filesz, 256), 4):
            word, = struct.unpack_from(">I", blob, prog["off"] + p_off + k)
            ins = spu_isa.decode(word, p_va + k)
            if ins:
                nm, form, rt, ra, rb, rc, imm = ins
                out.write(f"    // {p_va+k:05X}: {word:08X} {nm} rt={rt} ra={ra} rb={rb} rc={rc} imm={imm}\n")
            else:
                out.write(f"    // {p_va+k:05X}: {word:08X} ?\n")
            count += 1
            if count >= 64: break
        break
    out.write("    // TODO: full SPU translation (AVX1+FMA3 only; no 256-bit intrinsics)\n")
    out.write("}\n\n")
    return name

def main(argv=None):
    ap = argparse.ArgumentParser(description="SPU static recompiler scaffolding (AVX1 + FMA3)")
    ap.add_argument("eboot", nargs="?")
    ap.add_argument("outdir", nargs="?")
    ap.add_argument("--jobs", type=int, default=1)
    args = ap.parse_args(argv)
    if not args.eboot:
        ap.print_help(); return 0
    with open(args.eboot, "rb") as f: blob = f.read()
    if blob[:4] != ELF_MAGIC or blob[5] != 2:
        print("error: not a big-endian ELF; Killzone-2-running-natively-on-Windows never decrypts game files", file=sys.stderr); return 1
    progs = list(find_spu_elfs(blob))
    print(f"found {len(progs)} embedded SPU ELF programs")
    for idx, p in enumerate(progs):
        print(f"  [{idx:02d}] file_off=0x{p['off']:08X} type={p['type']} entry=0x{p['entry']:08X} LS=0x{p['ls_size']:05X}")
    if args.outdir:
        os.makedirs(args.outdir, exist_ok=True)
        names = []
        with open(os.path.join(args.outdir, "spu_programs.cpp"), "w", newline="\n") as out:
            out.write('#include <cstdint>\n// Generated SPU skeletons. AVX1+FMA3 only; no AVX2/256-bit intrinsics.\n\n')
            for i, p in enumerate(progs):
                names.append(emit_spu_program(out, p, i, blob))
            out.write("struct SpuProg { unsigned entry; unsigned ls_size; void (*run)(unsigned char*, unsigned); };\n")
            out.write("extern const SpuProg kSpuPrograms[] = {\n")
            for i, (p, n) in enumerate(zip(progs, names)):
                out.write(f"  {{0x{p['entry']:X}u, 0x{p['ls_size']:X}u, {n}}},\n")
            out.write("};\n")
            out.write(f"extern const unsigned kSpuProgramCount = {len(names)};\n")
        with open(os.path.join(args.outdir, "CMakeLists.txt"), "w", newline="\n") as f:
            f.write("cmake_minimum_required(VERSION 3.20)\nproject(kz_spu CXX)\nset(CMAKE_CXX_STANDARD 20)\n")
            f.write("add_library(kz_spu STATIC spu_programs.cpp)\n")
            f.write("target_compile_options(kz_spu PRIVATE -O2 -mavx -mfma -fno-strict-aliasing -Wno-unused-parameter)\n")
        print(f"wrote {os.path.join(args.outdir,'spu_programs.cpp')} and CMakeLists.txt")
    return 0

if __name__ == "__main__":
    sys.exit(main())
