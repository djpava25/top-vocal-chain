#pragma once
// Sonoridad ponderada K (ITU-R BS.1770) promediada en unos segundos: sirve para acomodar los presets a la pista y para
// que COMPENSAR iguale lo que entra con lo que sale.
#include <atomic>
#include <cmath>
#include "Nivelador.h"

namespace t3a
{
class Sonoridad
{
public:
    void prepara (double fs)
    {
        const double K = std::tan (kPi * 1681.974450955533 / fs), Q = 0.7071752369554196, Vh = std::pow (10.0, 3.999843853973347 / 20.0), Vb = std::pow (Vh, 0.4996667741545416), a0 = 1 + K / Q + K * K;
        pre.pon ({ (Vh + Vb * K / Q + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0 }, true);
        const double k = std::tan (kPi * 38.13547087602444 / fs), q = 0.5003270373238773, b0 = 1 + k / q + k * k; rlb.pon ({ 1, -2, 1, 2 * (k * k - 1) / b0, (1 - k / q + k * k) / b0 }, true);
        a = 1.0 - std::exp (-1.0 / (0.050 * fs)); b = 1.0 - std::exp (-1.0 / (2.5 * fs)); limpia();
    }
    void limpia() { pre.limpia(); rlb.limpia(); corta = larga = peso = 0; lufs = -100.0f; }
    // solo cuentan los momentos en que la entrada suena: los silencios no bajan la medida
    inline double energia (V2 x) { const V2 y = rlb.paso (pre.paso (x)); const V2 q = y * y; corta += (q.l() + q.r() - corta) * a; return corta; }
    inline void suma (double e, bool suena) { if (suena) { larga += (e - larga) * b; peso += (1.0 - peso) * b; } }
    void publica() { lufs.store (peso > 0.12 ? (float) (-0.691 + 10.0 * std::log10 (std::max (1.0e-12, larga / peso))) : -100.0f, std::memory_order_relaxed); }
    std::atomic<float> lufs { -100.0f };
private:
    Bicuad pre, rlb; double a = 0.001, b = 0.0001, corta = 0, larga = 0, peso = 0;
};
} // namespace t3a
