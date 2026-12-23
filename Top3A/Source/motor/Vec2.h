#pragma once
// Par estereo (izquierda, derecha) en un solo registro, y matematica rapida para trabajar a 176-192 kHz por dentro.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
 #include <emmintrin.h>
 #define T3A_SSE 1
#elif defined(__aarch64__) || defined(_M_ARM64)
 #include <arm_neon.h>
 #define T3A_NEON 1
#endif

namespace t3a
{
constexpr double kPi = 3.14159265358979323846;
inline double dbToGain (double db) { return std::pow (10.0, db / 20.0); }
inline double gainToDb (double g) { return 20.0 * std::log10 (std::max (g, 1.0e-12)); }
inline double clampd (double v, double lo, double hi) { return std::min (hi, std::max (lo, v)); }

struct V2
{
#if T3A_SSE
    __m128d v;
    V2() = default;
    V2 (__m128d q) : v (q) {}
    V2 (double a) : v (_mm_set1_pd (a)) {}
    V2 (double a, double b) : v (_mm_set_pd (b, a)) {}
    double l() const { return _mm_cvtsd_f64 (v); }
    double r() const { return _mm_cvtsd_f64 (_mm_unpackhi_pd (v, v)); }
    friend V2 operator+ (V2 a, V2 b) { return _mm_add_pd (a.v, b.v); }
    friend V2 operator- (V2 a, V2 b) { return _mm_sub_pd (a.v, b.v); }
    friend V2 operator* (V2 a, V2 b) { return _mm_mul_pd (a.v, b.v); }
    friend V2 operator/ (V2 a, V2 b) { return _mm_div_pd (a.v, b.v); }
    friend V2 vmin (V2 a, V2 b) { return _mm_min_pd (a.v, b.v); }
    friend V2 vmax (V2 a, V2 b) { return _mm_max_pd (a.v, b.v); }
    friend V2 vabs (V2 a) { return _mm_andnot_pd (_mm_set1_pd (-0.0), a.v); }
    friend V2 vsqrt (V2 a) { return _mm_sqrt_pd (a.v); }
#elif T3A_NEON
    float64x2_t v;
    V2() = default;
    V2 (float64x2_t q) : v (q) {}
    V2 (double a) : v (vdupq_n_f64 (a)) {}
    V2 (double a, double b) : v (vcombine_f64 (vdup_n_f64 (a), vdup_n_f64 (b))) {}
    double l() const { return vgetq_lane_f64 (v, 0); }
    double r() const { return vgetq_lane_f64 (v, 1); }
    friend V2 operator+ (V2 a, V2 b) { return vaddq_f64 (a.v, b.v); }
    friend V2 operator- (V2 a, V2 b) { return vsubq_f64 (a.v, b.v); }
    friend V2 operator* (V2 a, V2 b) { return vmulq_f64 (a.v, b.v); }
    friend V2 operator/ (V2 a, V2 b) { return vdivq_f64 (a.v, b.v); }
    friend V2 vmin (V2 a, V2 b) { return vminq_f64 (a.v, b.v); }
    friend V2 vmax (V2 a, V2 b) { return vmaxq_f64 (a.v, b.v); }
    friend V2 vabs (V2 a) { return vabsq_f64 (a.v); }
    friend V2 vsqrt (V2 a) { return vsqrtq_f64 (a.v); }
#else
    double a_, b_;
    V2() = default;
    V2 (double a) : a_ (a), b_ (a) {}
    V2 (double a, double b) : a_ (a), b_ (b) {}
    double l() const { return a_; }
    double r() const { return b_; }
    friend V2 operator+ (V2 a, V2 b) { return { a.a_ + b.a_, a.b_ + b.b_ }; }
    friend V2 operator- (V2 a, V2 b) { return { a.a_ - b.a_, a.b_ - b.b_ }; }
    friend V2 operator* (V2 a, V2 b) { return { a.a_ * b.a_, a.b_ * b.b_ }; }
    friend V2 operator/ (V2 a, V2 b) { return { a.a_ / b.a_, a.b_ / b.b_ }; }
    friend V2 vmin (V2 a, V2 b) { return { std::min (a.a_, b.a_), std::min (a.b_, b.b_) }; }
    friend V2 vmax (V2 a, V2 b) { return { std::max (a.a_, b.a_), std::max (a.b_, b.b_) }; }
    friend V2 vabs (V2 a) { return { std::abs (a.a_), std::abs (a.b_) }; }
    friend V2 vsqrt (V2 a) { return { std::sqrt (a.a_), std::sqrt (a.b_) }; }
#endif
    V2& operator+= (V2 b) { *this = *this + b; return *this; }
    V2& operator-= (V2 b) { *this = *this - b; return *this; }
    V2& operator*= (V2 b) { *this = *this * b; return *this; }
    friend V2 operator- (V2 a) { return V2 (0.0) - a; }
    V2 swapped() const { return { r(), l() }; }
    double top() const { return std::max (l(), r()); }
};
inline V2 vclamp (V2 x, V2 lo, V2 hi) { return vmin (hi, vmax (lo, x)); }

// e^x y log2 con error relativo de 1e-7: de sobra para una ganancia, y diez veces mas baratos que los de la libreria
inline double fexp2 (double x)
{
    x = clampd (x, -1000.0, 1000.0);
    const double f0 = std::floor (x + 0.5); const double f = x - f0;
    const double p = 1.0 + f * (0.69314718056 + f * (0.24022650696 + f * (0.05550410866 + f * (0.00961812911 + f * (0.00133335581 + f * (0.00015403530 + f * 0.0000152527))))));
    uint64_t b = (uint64_t) ((int64_t) f0 + 1023) << 52; double s; std::memcpy (&s, &b, 8); return p * s;
}
inline double fexp (double x) { return fexp2 (x * 1.4426950408889634); }
inline double fdb (double db) { return fexp2 (db * 0.16609640474436813); }          // dB -> ganancia
inline double flog2 (double x)
{
    uint64_t b; x = std::max (x, 1.0e-300); std::memcpy (&b, &x, 8);
    int e = (int) (b >> 52) - 1023; b = (b & 0x000fffffffffffffull) | 0x3ff0000000000000ull; double m; std::memcpy (&m, &b, 8);
    if (m > 1.4142135623730951) { m *= 0.5; ++e; }
    const double t = (m - 1.0) / (m + 1.0), t2 = t * t;
    return e + t * (2.8853900817779268 + t2 * (0.9617966939259756 + t2 * (0.5770780163555854 + t2 * (0.4121985831111324 + t2 * 0.32059889797532520))));
}
inline double fgdb (double g) { return 6.020599913279624 * flog2 (g); }              // ganancia -> dB
inline double ftanh (double x)
{
    x = clampd (x, -4.95, 4.95); const double q = x * x;
    return x * (135135.0 + q * (17325.0 + q * (378.0 + q))) / (135135.0 + q * (62370.0 + q * (3150.0 + q * 28.0)));
}
inline V2 vtanh (V2 x)
{
    x = vclamp (x, -4.95, 4.95); const V2 q = x * x;
    return x * (V2 (135135.0) + q * (V2 (17325.0) + q * (V2 (378.0) + q))) / (V2 (135135.0) + q * (V2 (62370.0) + q * (V2 (3150.0) + q * V2 (28.0))));
}
} // namespace t3a
