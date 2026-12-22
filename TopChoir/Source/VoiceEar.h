#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

#if defined(__SSE2__) || defined(_M_X64) || defined(_M_AMD64)
#include <emmintrin.h>
#define EAR_SSE 1
#elif defined(__ARM_NEON) || defined(_M_ARM64)
#include <arm_neon.h>
#define EAR_NEON 1
#endif

// EL OIDO del coro (sin JUCE): tono, volumen, notas, silabas, consonantes, tonalidad y marcas de cada ciclo de la voz.
// Es el mismo oido de Top Note Editor 2.
namespace ear
{
constexpr double pi = 3.14159265358979323846;
template <typename T> T lim (T v, T a, T b) { return v < a ? a : v > b ? b : v; }
inline double ease (double u)
{
    u = lim (u, 0.0, 1.0);
    return u * u * (3.0 - 2.0 * u);
}
inline double hzOf (double m) { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); }

// producto punto (es donde se va casi todo el trabajo)
inline float dot (const float* a, const float* b, int n) noexcept
{
    int i = 0;
    float s = 0.0f;
#if EAR_SSE
    __m128 u = _mm_setzero_ps(), v = _mm_setzero_ps();
    for (; i + 8 <= n; i += 8)
    {
        u = _mm_add_ps (u, _mm_mul_ps (_mm_loadu_ps (a + i), _mm_loadu_ps (b + i)));
        v = _mm_add_ps (v, _mm_mul_ps (_mm_loadu_ps (a + i + 4), _mm_loadu_ps (b + i + 4)));
    }
    alignas (16) float t[4];
    _mm_store_ps (t, _mm_add_ps (u, v));
    s = t[0] + t[1] + t[2] + t[3];
#elif EAR_NEON
    float32x4_t u = vdupq_n_f32 (0), v = vdupq_n_f32 (0);
    for (; i + 8 <= n; i += 8)
    {
        u = vmlaq_f32 (u, vld1q_f32 (a + i), vld1q_f32 (b + i));
        v = vmlaq_f32 (v, vld1q_f32 (a + i + 4), vld1q_f32 (b + i + 4));
    }
    u = vaddq_f32 (u, v);
    float t[4];
    vst1q_f32 (t, u);
    s = t[0] + t[1] + t[2] + t[3];
#endif
    for (; i < n; ++i) s += a[i] * b[i];
    return s;
}

// Lo que el motor oyo: un valor cada 'hop' muestras
struct Curve
{
    double sr = 44100.0;
    int hop = 220, n = 0;
    std::vector<float> midi;    // tono en semitonos MIDI con decimales; 0 = sin tono
    std::vector<float> db;      // volumen
    std::vector<float> hf, mid; // energia por encima de 5 kHz y de 350 Hz (consonantes y silabas)
    std::vector<float> clear;   // 0..1: que tan clara es la nota
    float top = -120.0f;        // volumen del momento mas fuerte
    int frames() const { return (int) midi.size(); }
    float midiAt (double sample) const;
    float dbAt (double sample) const;
};

struct Note
{
    int f0 = 0, f1 = 0;                             // primer y ultimo cuadro del cuerpo (incluidos)
    int fc = 0;                                     // cuadro donde empieza la consonante que va pegada delante
    bool pitched = true;                            // false = soplo, consonante suelta o golpe
    float center = 60.0f;                           // tono detectado
    float level = -100.0f;                          // volumen medido
    float wobble = 0.0f;                            // cuanto vibra (semitonos)
    std::shared_ptr<const std::vector<float>> slow; // movimiento lento del tono, un valor por cuadro

    double t0 = 0, t1 = 0; // donde suena ahora (muestras de la toma)
    float shift = 0.0f;    // semitonos (con centesimas)
    float tune = 0.0f;     // 0..1: cuanto se acerca sola a la nota de la escala (lo usa el plugin para calcular 'shift')
    float mod = 1.0f;      // vibrato (0..2)
    float drift = 1.0f;    // deriva (0..2)
    float glide = 0.5f;    // paso a la nota siguiente si esta ligada: 0 = seco, 1 = largo
    float formant = 0.0f;  // timbre (semitonos)
    float gainDb = 0.0f;
    float airDb = 0.0f; // volumen de su consonante
    bool mute = false;
    bool hand = false; // afinada a mano: los ajustes generales la respetan
    bool cut = false;  // separada a proposito de la nota siguiente

    float target() const { return center + shift; }
    double s0 (int hop) const { return (f0 - 0.5) * hop; }
    double s1 (int hop) const { return (f1 + 0.5) * hop; }
    double sc (int hop) const { return fc < f0 ? (double) fc * hop : s0 (hop); }
    int len() const { return f1 - f0 + 1; }
};

Curve analyse (const float* mono, int n, double sr, std::atomic<float>* progress = nullptr, const std::atomic<bool>* cancel = nullptr);
Curve levels (const float* mono, int n, double sr);
std::vector<Note> segment (const Curve&);
void measure (Note&, const Curve&);
// true si a y b son dos notas ligadas de la misma frase (sin corte)
bool linked (const Note& a, const Note& b);

struct KeyGuess
{
    int key = 0;
    bool minor = false;
    float sure = 0.0f;
};
KeyGuess guessKey (const std::vector<Note>&);

// Cuanto se mueve el tono en cada cuadro de unas notas ligadas (lo mismo se dibuja y se oye)
struct Path
{
    int a = 0;
    std::vector<float> move, form;
};
Path pathOf (const Curve&, const Note* notes, int count);

// una marca por ciclo de la voz en el tramo a..b (cuadros), siempre en el mismo punto de la onda
std::vector<double> epochs (const float* x, int N, const Curve& c, int a, int b, double limA, double limB);
} // namespace ear
