// The few processor-specific pieces, for Intel and for ARM (Apple Silicon).
#pragma once
#include <cstdint>
#if defined(__aarch64__) || defined(_M_ARM64)
#include <arm_neon.h>
namespace engine {
struct F4 { float32x4_t v; F4(float32x4_t x) : v(x) {} explicit F4(float x) : v(vdupq_n_f32(x)) {} static F4 load(const float* p) { return vld1q_f32(p); } void store(float* p) const { vst1q_f32(p, v); } };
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
struct I4 { int32x4_t v; I4(int32x4_t x) : v(x) {} explicit I4(uint32_t x) : v(vreinterpretq_s32_u32(vdupq_n_u32(x))) {} static I4 load(const uint32_t* p) { return vreinterpretq_s32_u32(vld1q_u32(p)); } void store(uint32_t* p) const { vst1q_u32(p, vreinterpretq_u32_s32(v)); } };
inline I4 operator+(I4 a, I4 b) { return vaddq_s32(a.v, b.v); }
inline I4 operator-(I4 a, I4 b) { return vsubq_s32(a.v, b.v); }
inline F4 toFloat(I4 a) { return vcvtq_f32_s32(a.v); }
inline I4 toInt(F4 a) { return vcvtq_s32_f32(a.v); }
inline void cpuRelax() { __asm__ __volatile__("yield"); }
struct FlushDenormals { // tiny numbers become zero while this is alive; they are very slow otherwise
    uint64_t old; FlushDenormals() { __asm__ __volatile__("mrs %0, fpcr" : "=r"(old)); uint64_t on = old | (1ull << 24); __asm__ __volatile__("msr fpcr, %0" : : "r"(on)); }
    ~FlushDenormals() { __asm__ __volatile__("msr fpcr, %0" : : "r"(old)); }
};
}
#else
#include <emmintrin.h>
namespace engine {
struct F4 { __m128 v; F4(__m128 x) : v(x) {} explicit F4(float x) : v(_mm_set1_ps(x)) {} static F4 load(const float* p) { return _mm_loadu_ps(p); } void store(float* p) const { _mm_storeu_ps(p, v); } };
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
struct I4 { __m128i v; I4(__m128i x) : v(x) {} explicit I4(uint32_t x) : v(_mm_set1_epi32((int)x)) {} static I4 load(const uint32_t* p) { return _mm_loadu_si128((const __m128i*)p); } void store(uint32_t* p) const { _mm_storeu_si128((__m128i*)p, v); } };
inline I4 operator+(I4 a, I4 b) { return _mm_add_epi32(a.v, b.v); }
inline I4 operator-(I4 a, I4 b) { return _mm_sub_epi32(a.v, b.v); }
inline F4 toFloat(I4 a) { return _mm_cvtepi32_ps(a.v); }
inline I4 toInt(F4 a) { return _mm_cvttps_epi32(a.v); }
inline void cpuRelax() { _mm_pause(); }
struct FlushDenormals { unsigned old = _mm_getcsr(); FlushDenormals() { _mm_setcsr(old | 0x8040); } ~FlushDenormals() { _mm_setcsr(old); } };
}
#endif
