// The few processor-specific pieces, for Intel and for ARM (Apple Silicon).
#pragma once
#include <cstdint>
#if defined(__aarch64__) || defined(_M_ARM64)
#include <arm_neon.h>
namespace engine {
struct F4 { float32x4_t v; F4() = default; F4(float32x4_t x) : v(x) {} explicit F4(float x) : v(vdupq_n_f32(x)) {} static F4 load(const float* p) { return vld1q_f32(p); } static F4 of(float a, float b, float c, float d) { const float t[4] = {a, b, c, d}; return vld1q_f32(t); } void store(float* p) const { vst1q_f32(p, v); } };
inline F4 operator+(F4 a, F4 b) { return vaddq_f32(a.v, b.v); }
inline F4 operator-(F4 a, F4 b) { return vsubq_f32(a.v, b.v); }
inline F4 operator*(F4 a, F4 b) { return vmulq_f32(a.v, b.v); }
inline F4 operator/(F4 a, F4 b) { return vdivq_f32(a.v, b.v); }
inline F4 min4(F4 a, F4 b) { return vminq_f32(a.v, b.v); }
inline F4 max4(F4 a, F4 b) { return vmaxq_f32(a.v, b.v); }
inline F4 abs4(F4 a) { return vabsq_f32(a.v); }
inline F4 pickPositive(F4 x, F4 yes, F4 no) { return vbslq_f32(vcgtq_f32(x.v, vdupq_n_f32(0)), yes.v, no.v); }
inline F4 withSign(F4 size, F4 sign) { return vbslq_f32(vdupq_n_u32(0x80000000u), sign.v, size.v); }
inline F4 pair4(float a, float b) { const float t[4] = {a, b, 0, 0}; return vld1q_f32(t); }
inline void unpair4(F4 x, float& a, float& b) { a = vgetq_lane_f32(x.v, 0); b = vgetq_lane_f32(x.v, 1); }
struct I4 { int32x4_t v; I4(int32x4_t x) : v(x) {} explicit I4(uint32_t x) : v(vreinterpretq_s32_u32(vdupq_n_u32(x))) {} static I4 load(const uint32_t* p) { return vreinterpretq_s32_u32(vld1q_u32(p)); } static I4 of(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { const uint32_t t[4] = {a, b, c, d}; return load(t); } void store(uint32_t* p) const { vst1q_u32(p, vreinterpretq_u32_s32(v)); } };
inline I4 operator+(I4 a, I4 b) { return vaddq_s32(a.v, b.v); }
inline I4 operator-(I4 a, I4 b) { return vsubq_s32(a.v, b.v); }
inline F4 toFloat(I4 a) { return vcvtq_f32_s32(a.v); }
inline I4 toInt(F4 a) { return vcvtq_s32_f32(a.v); }
inline I4 operator&(I4 a, I4 b) { return vandq_s32(a.v, b.v); }
inline F4 floor4(F4 a) { return vrndmq_f32(a.v); }
inline void turn4(F4& a, F4& b, F4& c, F4& d) { // rows into columns
    const float32x4x2_t p = vtrnq_f32(a.v, b.v), q = vtrnq_f32(c.v, d.v);
    a = vcombine_f32(vget_low_f32(p.val[0]), vget_low_f32(q.val[0])); b = vcombine_f32(vget_low_f32(p.val[1]), vget_low_f32(q.val[1])); c = vcombine_f32(vget_high_f32(p.val[0]), vget_high_f32(q.val[0])); d = vcombine_f32(vget_high_f32(p.val[1]), vget_high_f32(q.val[1]));
}
inline void cpuRelax() { __asm__ __volatile__("yield"); }
struct FlushDenormals { // tiny numbers become zero while this is alive; they are very slow otherwise
    uint64_t old; FlushDenormals() { __asm__ __volatile__("mrs %0, fpcr" : "=r"(old)); uint64_t on = old | (1ull << 24); __asm__ __volatile__("msr fpcr, %0" : : "r"(on)); }
    ~FlushDenormals() { __asm__ __volatile__("msr fpcr, %0" : : "r"(old)); }
};
}
#else
#include <emmintrin.h>
namespace engine {
struct F4 { __m128 v; F4() = default; F4(__m128 x) : v(x) {} explicit F4(float x) : v(_mm_set1_ps(x)) {} static F4 load(const float* p) { return _mm_loadu_ps(p); } static F4 of(float a, float b, float c, float d) { return _mm_setr_ps(a, b, c, d); } /* four numbers from four places: writing them one by one and loading them together makes the processor wait */ void store(float* p) const { _mm_storeu_ps(p, v); } };
inline F4 operator+(F4 a, F4 b) { return _mm_add_ps(a.v, b.v); }
inline F4 operator-(F4 a, F4 b) { return _mm_sub_ps(a.v, b.v); }
inline F4 operator*(F4 a, F4 b) { return _mm_mul_ps(a.v, b.v); }
inline F4 operator/(F4 a, F4 b) { return _mm_div_ps(a.v, b.v); }
inline F4 min4(F4 a, F4 b) { return _mm_min_ps(a.v, b.v); }
inline F4 max4(F4 a, F4 b) { return _mm_max_ps(a.v, b.v); }
inline F4 abs4(F4 a) { return _mm_andnot_ps(_mm_set1_ps(-0.f), a.v); }
inline F4 pickPositive(F4 x, F4 yes, F4 no) { const __m128 m = _mm_cmpgt_ps(x.v, _mm_setzero_ps()); return _mm_or_ps(_mm_and_ps(m, yes.v), _mm_andnot_ps(m, no.v)); }
inline F4 withSign(F4 size, F4 sign) { const __m128 m = _mm_set1_ps(-0.f); return _mm_or_ps(_mm_and_ps(m, sign.v), _mm_andnot_ps(m, size.v)); }
inline F4 pair4(float a, float b) { return _mm_unpacklo_ps(_mm_set_ss(a), _mm_set_ss(b)); }
inline void unpair4(F4 x, float& a, float& b) { a = _mm_cvtss_f32(x.v); b = _mm_cvtss_f32(_mm_shuffle_ps(x.v, x.v, 1)); }
struct I4 { __m128i v; I4(__m128i x) : v(x) {} explicit I4(uint32_t x) : v(_mm_set1_epi32((int)x)) {} static I4 load(const uint32_t* p) { return _mm_loadu_si128((const __m128i*)p); } static I4 of(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { return _mm_setr_epi32((int)a, (int)b, (int)c, (int)d); } void store(uint32_t* p) const { _mm_storeu_si128((__m128i*)p, v); } };
inline I4 operator+(I4 a, I4 b) { return _mm_add_epi32(a.v, b.v); }
inline I4 operator-(I4 a, I4 b) { return _mm_sub_epi32(a.v, b.v); }
inline F4 toFloat(I4 a) { return _mm_cvtepi32_ps(a.v); }
inline I4 toInt(F4 a) { return _mm_cvttps_epi32(a.v); }
inline I4 operator&(I4 a, I4 b) { return _mm_and_si128(a.v, b.v); }
inline F4 floor4(F4 a) { const __m128 t = _mm_cvtepi32_ps(_mm_cvttps_epi32(a.v)); return _mm_sub_ps(t, _mm_and_ps(_mm_cmpgt_ps(t, a.v), _mm_set1_ps(1))); } // for numbers under two thousand million
inline void turn4(F4& a, F4& b, F4& c, F4& d) { // rows into columns
    const __m128 p = _mm_unpacklo_ps(a.v, b.v), q = _mm_unpackhi_ps(a.v, b.v), r = _mm_unpacklo_ps(c.v, d.v), s = _mm_unpackhi_ps(c.v, d.v);
    a = _mm_movelh_ps(p, r); b = _mm_movehl_ps(r, p); c = _mm_movelh_ps(q, s); d = _mm_movehl_ps(s, q);
}
inline void cpuRelax() { _mm_pause(); }
struct FlushDenormals { unsigned old = _mm_getcsr(); FlushDenormals() { _mm_setcsr(old | 0x8040); } ~FlushDenormals() { _mm_setcsr(old); } };
}
#endif
namespace engine {
// Two fours at once, for loops in which every sample waits for the one before: the processor does the second one while the first one waits.
struct F8 { F4 a, b; F8(F4 x, F4 y) : a(x), b(y) {} explicit F8(float x) : a(x), b(x) {} static F8 load(const float* p) { return {F4::load(p), F4::load(p + 4)}; } void store(float* p) const { a.store(p); b.store(p + 4); } };
inline F8 operator+(F8 x, F8 y) { return {x.a + y.a, x.b + y.b}; }
inline F8 operator-(F8 x, F8 y) { return {x.a - y.a, x.b - y.b}; }
inline F8 operator*(F8 x, F8 y) { return {x.a * y.a, x.b * y.b}; }
inline F8 operator/(F8 x, F8 y) { return {x.a / y.a, x.b / y.b}; }
inline F8 min4(F8 x, F8 y) { return {min4(x.a, y.a), min4(x.b, y.b)}; }
inline F8 max4(F8 x, F8 y) { return {max4(x.a, y.a), max4(x.b, y.b)}; }
inline F8 abs4(F8 x) { return {abs4(x.a), abs4(x.b)}; }
inline F8 pickPositive(F8 x, F8 yes, F8 no) { return {pickPositive(x.a, yes.a, no.a), pickPositive(x.b, yes.b, no.b)}; }
inline F8 withSign(F8 size, F8 sign) { return {withSign(size.a, sign.a), withSign(size.b, sign.b)}; }
// Sums of many fours, one four for each sample: the first of a four with the first of all others and so on, and at the end the four of each sample together.
inline void addTo(F4& sum, F4 x) { sum = sum + x; }
inline void addTo(F4& sum, F8 x) { sum = sum + x.a + x.b; }
inline void across(F4* x, float* sum, int n) { for (int i = 0; i < n; i += 4) { turn4(x[i], x[i + 1], x[i + 2], x[i + 3]); (x[i] + x[i + 1] + x[i + 2] + x[i + 3]).store(sum + i); } } // x and sum have room for fours of samples
}
