#!/usr/bin/env python3
"""Fail if any source or build file in the project uses AVX2 or 256-bit intrinsics.

ISA policy: AVX1 + FMA3 only (-mavx -mfma). FMA3 (_mm_fmadd_*) is allowed.
Documentation is skipped because it legitimately describes what is forbidden.
"""
import os
import re
import sys

FORBIDDEN = re.compile(
    r"(?i)(?:-mavx2|/arch:AVX2|-march=x86-64-v3|\b__AVX2__\b|"
    r"\b__m256(?:d|i)?\b|\b_mm256_\w+|\bymm\d*\b|\bv(?:add|sub|mul|and|or|xor)pd\b)"
)
EXTS = {".c", ".cc", ".cpp", ".cxx", ".h", ".hpp", ".hxx", ".inc", ".py", ".sh",
        ".cmake", ".txt", ".bat", ".cmd", ".k2x"}
SKIP_DIRS = {".git", "build", "generated", "gamedata", "reference", "doc", "docs"}


def main(root):
    root = os.path.abspath(root)
    self_path = os.path.abspath(__file__)
    hits = []
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = [d for d in dirnames if d not in SKIP_DIRS]
        for name in filenames:
            if os.path.splitext(name)[1].lower() not in EXTS:
                continue
            path = os.path.join(dirpath, name)
            if os.path.abspath(path) == self_path:
                continue  # this file contains the forbidden patterns as text
            try:
                with open(path, "r", encoding="utf-8", errors="replace") as f:
                    for lineno, line in enumerate(f, 1):
                        if "AVX2-AUDIT-EXEMPT" in line:
                            continue  # explicit compile-time guard lines only
                        if FORBIDDEN.search(line):
                            hits.append(f"{os.path.relpath(path, root)}:{lineno}: {line.strip()}")
            except OSError as e:
                print(f"warning: cannot read {path}: {e}", file=sys.stderr)
    if hits:
        print("AVX2 policy violation (AVX1 + FMA3 only):", file=sys.stderr)
        for h in hits:
            print("  " + h, file=sys.stderr)
        return 1
    print("AVX2 audit: clean (AVX1 + FMA3 baseline)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1] if len(sys.argv) > 1 else "."))
