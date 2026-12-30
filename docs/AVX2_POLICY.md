# AVX2 Policy (set in stone)

This project targets **AVX1 + FMA3 only** (`-mavx -mfma`).

## Forbidden
- `-march=x86-64-v3`, `-mavx2`, `/arch:AVX2`
- `__AVX2__`, `__m256` / `__m256d` / `__m256i`, `_mm256_*`, `ymm` registers
- Any 256-bit intrinsic or AVX2-only instruction path

## Allowed
- SSE/SSE2/SSE3/SSSE3/SSE4.1/SSE4.2, AVX1, FMA3
- 128-bit intrinsics (`__m128`/`__m128i`/`__m128d`) and scalar code
- FMA3 intrinsics such as `_mm_fmadd_ps` / `_mm_fmadd_sd` (128-bit)

## Verification
Run before committing/building releases:

```powershell
python tools/check_no_avx2.py .
```

The script must report: `AVX2 audit: clean (AVX1 + FMA3 baseline)`.
