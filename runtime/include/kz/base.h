#pragma once

// Compile-time ISA guard: AVX1 + FMA3 only.
#if defined(__AVX2__) // AVX2-AUDIT-EXEMPT
#error "AVX2 is forbidden by this project's ISA policy"
#endif

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <immintrin.h>

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using s8 = std::int8_t;
using s16 = std::int16_t;
using s32 = std::int32_t;
using s64 = std::int64_t;

static constexpr u64 kGuestMemoryBytes = 1ull << 32; // 4 GB reservation
static constexpr u32 kCacheLine = 128;

inline u16 be16(const void* p) {
    const u8* b = static_cast<const u8*>(p);
    return u16((u16(b[0]) << 8) | b[1]);
}
inline u32 be32(const void* p) {
    const u8* b = static_cast<const u8*>(p);
    return (u32(b[0]) << 24) | (u32(b[1]) << 16) | (u32(b[2]) << 8) | b[3];
}
inline u64 be64(const void* p) {
    return (u64(be32(p)) << 32) | be32(static_cast<const u8*>(p) + 4);
}
inline void put_be32(void* p, u32 v) {
    u8* b = static_cast<u8*>(p);
    b[0] = u8(v >> 24); b[1] = u8(v >> 16); b[2] = u8(v >> 8); b[3] = u8(v);
}

// 128-bit vector helpers: VMX registers are stored fully byte-reversed so lane arithmetic
// is native; guest word 0 is host lane 3. No 256-bit types exist in this codebase.
inline __m128i load_be128(const void* p) {
    __m128i v = _mm_loadu_si128(static_cast<const __m128i*>(p));
    const __m128i b = _mm_setr_epi8(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
    return _mm_shuffle_epi8(v, b);
}
inline void store_be128(void* p, __m128i v) {
    const __m128i b = _mm_setr_epi8(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
    _mm_storeu_si128(static_cast<__m128i*>(p), _mm_shuffle_epi8(v, b));
}
