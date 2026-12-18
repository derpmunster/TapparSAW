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
inline void cpuRelax() { _mm_pause(); }
struct FlushDenormals { unsigned old = _mm_getcsr(); FlushDenormals() { _mm_setcsr(old | 0x8040); } ~FlushDenormals() { _mm_setcsr(old); } };
}
#endif
