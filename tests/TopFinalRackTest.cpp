// Pruebas del Top Final Rack 2: cada aparato contra los numeros de su tipo de circuito, y el rack como lo usa un anfitrion.
//   TopFinalRackTest                      -> todas las pruebas
//   TopFinalRackTest --foto f.png N esc   -> foto de la ventana con el preset N
#include "TopFinalRackProcessor.h"
#include <chrono>
#include <thread>
#include <complex>
#include <cstdarg>
#include <cstdio>

using namespace tfr; using cd = std::complex<double>;
static int fallos = 0, hechas = 0;
static void ok (bool b, const char* fmt, ...) { char t[400]; va_list a; va_start (a, fmt); std::vsnprintf (t, sizeof t, fmt, a); va_end (a); ++hechas; if (! b) ++fallos; std::printf ("%s %s\n", b ? "  ok  " : " FALLA", t); }

// ------------------------------------------------------------------ instrumentos
constexpr double FS = 192000;
struct Tono { double g = 0, h[8] {}; };
static std::unique_ptr<Aparato> haz (int t)
{
    std::unique_ptr<Aparato> a;
    switch (t) { case tMid: a = std::make_unique<MatrizMS>(); break; case tPeq: a = std::make_unique<PasivoValvulas>(); break; case tLcr: a = std::make_unique<Bobinas>(); break; case tSeq: a = std::make_unique<Parametrico>(); break; case tBax: a = std::make_unique<RepisasAnchas>(); break; case tBus: a = std::make_unique<BusVCA>(); break; case tVmu: a = std::make_unique<VariMu>(); break; case tOpt: a = std::make_unique<Optico>(); break; case tDbr: a = std::make_unique<PuenteDiodos>(); break; case tCin: a = std::make_unique<Cinta>(); break; case tTub: a = std::make_unique<Armonicos>(); break; default: a = std::make_unique<TresBandas>(); }
    a->escala (8.7); a->prepara (FS, 48000); return a;
}
static std::unique_ptr<Aparato> con (int t, std::initializer_list<std::pair<int, double>> v)
{
    auto a = haz (t); std::array<float, 14> r {}; for (int i = 0; i < kControles; ++i) r[(size_t) i] = (float) ficha (t).c[(size_t) i].real (ficha (t).c[(size_t) i].inicial()); for (auto& [i, x] : v) r[(size_t) i] = (float) x; a->pon (r.data(), true); return a;
}
static Tono mide (Aparato& a, double hz, double A, double calienta = 0.4, double dura = 0.1, double rel = 1.0, int canal = 0)
{
    const int per = (int) std::round (FS / hz), M = std::max (1, (int) std::round (dura * FS / per)) * per, tot = ((int) (calienta * FS) / per + 1) * per + M; std::vector<double> y ((size_t) tot); std::vector<V2> x (128); long t = 0;
    for (int i = 0; i < tot; i += 128) { const int n = std::min (128, tot - i); for (int k = 0; k < n; ++k) { const double v = A * std::sin (2 * kPi * (double) ((t++) % per) / per); x[(size_t) k] = V2 (v, v * rel); } a.procesa (x.data(), n); for (int k = 0; k < n; ++k) y[(size_t) (i + k)] = canal == 0 ? x[(size_t) k].l() : x[(size_t) k].r(); }
    Tono r; for (int h = 1; h <= 7; ++h) { cd s = 0; for (int i = 0; i < M; ++i) s += y[(size_t) (tot - M + i)] * std::polar (1.0, -2 * kPi * h * i / per); const double m = std::abs (s) * 2 / M; if (h == 1) { r.g = gainToDb (m / A); r.h[1] = m; } else r.h[h] = gainToDb (m / r.h[1]); } return r;
}
static double dBu (double d) { return 1.0954 * dbToGain (d); }
struct Tiempos { double gr, ataque, suelta50, suelta90; };
static Tiempos escalon (Aparato& a, double bajo, double alto, double dura, double espera = 9.0)
{
    const int per = 96; std::vector<double> g; auto corre = [&] (double A, double seg) { std::vector<V2> x ((size_t) per); for (int k = 0; k < (int) (seg * FS / per); ++k) { for (int i = 0; i < per; ++i) x[(size_t) i] = V2 (A * std::sin (2 * kPi * i / per)); a.procesa (x.data(), per); double p = 0; for (auto& q : x) p = std::max (p, std::abs (q.l())); g.push_back (gainToDb (p / A)); } };
    corre (dBu (bajo), 1.0); const size_t i0 = g.size(); corre (dBu (alto), dura); const size_t i1 = g.size(); corre (dBu (bajo), espera); const double g0 = g[i0 - 1], g1 = g[i1 - 1]; Tiempos r { g0 - g1, -1, -1, -1 };
    for (size_t i = i0; i < i1; ++i) if (g[i] <= g0 + (g1 - g0) * 0.632) { r.ataque = (double) (i - i0) * per / FS * 1000; break; }
    for (size_t i = i1 + 6; i < g.size(); ++i) { if (r.suelta50 < 0 && g[i] >= g1 + (g0 - g1) * 0.5) r.suelta50 = (double) (i - i1) * per / FS * 1000; if (g[i] >= g1 + (g0 - g1) * 0.9) { r.suelta90 = (double) (i - i1) * per / FS * 1000; break; } } return r;
}

// ------------------------------------------------------------------ musica de prueba: dembow sintetico con 808, caja, platillos y colchon
static juce::AudioBuffer<float> dembow (double fs, double seg, float pico)
{
    const int n = (int) (fs * seg); juce::AudioBuffer<float> b (2, n); b.clear(); const double paso = 60.0 / 95.0 / 4.0; juce::Random r (5); double lp = 0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs; const int s = (int) (t / paso) % 16; const double u = std::fmod (t, paso); double v = 0;
        if (s % 4 == 0) v += 0.95 * std::sin (2 * kPi * (48 * u + 70 * (1 - std::exp (-u * 38)) / 38)) * std::exp (-u * 9);
        const double b8 = std::fmod (t, paso * 8); v += 0.55 * std::sin (2 * kPi * 49 * b8 + 0.9 * std::sin (2 * kPi * 49 * b8)) * std::exp (-b8 * 1.6);
        double l = v, q = v; if (s == 3 || s == 6 || s == 11 || s == 14) { const double c = (r.nextDouble() * 2 - 1) * std::exp (-u * 42) * 0.62; l += c; q += c * 0.94; }
        const double h = (r.nextDouble() * 2 - 1); lp += (h - lp) * 0.55; const double hh = (h - lp) * std::exp (-u * 95) * 0.24; l += hh * 0.8; q += hh * 1.1;
        for (double f : { 220.0, 277.2, 329.6, 440.0 }) { l += 0.055 * std::sin (2 * kPi * f * t); q += 0.055 * std::sin (2 * kPi * f * 1.0035 * t + 0.6); } b.setSample (0, i, (float) l); b.setSample (1, i, (float) q);
    }
    b.applyGain (pico / b.getMagnitude (0, n)); return b;
}
static juce::AudioBuffer<float> pasa (TopFinalRackProcessor& p, const juce::AudioBuffer<float>& x, double fs, int bloque = 512, std::function<void (int)> en = {})
{
    juce::AudioBuffer<float> y (x); p.setPlayConfigDetails (2, 2, fs, bloque); p.prepareToPlay (fs, bloque); juce::MidiBuffer m; for (int i = 0; i < y.getNumSamples(); i += bloque) { if (en) en (i / bloque); juce::AudioBuffer<float> t (y.getArrayOfWritePointers(), 2, i, std::min (bloque, y.getNumSamples() - i)); p.processBlock (t, m); } return y;
}
static double picoReal (const juce::AudioBuffer<float>& b)
{
    double m = 0; for (int c = 0; c < 2; ++c) { const float* x = b.getReadPointer (c); for (int i = 16; i < b.getNumSamples() - 16; ++i) for (int f = 0; f < 8; ++f) { double s = 0; for (int k = -15; k <= 16; ++k) { const double t = k - f / 8.0; s += x[i + k] * (std::abs (t) < 1e-9 ? 1.0 : std::sin (kPi * t) / (kPi * t) * (0.5 + 0.5 * std::cos (kPi * t / 16.5))); } m = std::max (m, std::abs (s)); } } return gainToDb (m);
}
static bool finito (const juce::AudioBuffer<float>& b) { for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false; return true; }
static void vacia (TopFinalRackProcessor& p) { for (int e = 0; e < kEspacios; ++e) p.ponAparato (e, 0); p.setParam ("k_in", 0); p.setParam ("l_in", 0); }

// ================================================================== 1. aparatos
static void aparatos()
{
    std::printf ("\n== PEQ-2: el circuito contra su propia ecuacion y contra los datos del equipo clasico\n");
    {
        double peor = 0; for (double hz : { 30.0, 60.0, 200.0, 1000.0, 5000.0, 10000.0, 16000.0 })
        {
            const float v[14] { 2, 5, 4, 4, 3, 6, 1, 3, 0, 0 }; double A[5][5], B[5], C[5], D; PasivoValvulas::arma (v, 0, A, B, C, D); cd M[5][6]; for (int i = 0; i < 5; ++i) { for (int j = 0; j < 5; ++j) M[i][j] = (i == j ? cd (0, 2 * kPi * hz) : cd (0)) - A[i][j]; M[i][5] = B[i]; }
            for (int c = 0; c < 5; ++c) { int p = c; for (int i = c; i < 5; ++i) if (std::abs (M[i][c]) > std::abs (M[p][c])) p = i; std::swap (M[p], M[c]); for (int i = 0; i < 5; ++i) if (i != c) { const cd f = M[i][c] / M[c][c]; for (int j = c; j < 6; ++j) M[i][j] -= f * M[c][j]; } } cd y = D; for (int i = 0; i < 5; ++i) y += C[i] * M[i][5] / M[i][i];
            const auto a = con (tPeq, { { 0, 2 }, { 1, 5 }, { 2, 4 }, { 3, 4 }, { 4, 3 }, { 5, 6 }, { 6, 1 }, { 7, 3 }, { 8, 0 } }); peor = std::max (peor, std::abs (mide (*a, hz, 0.05).g - gainToDb (std::abs (y) * 15.4882)));
        }
        ok (peor < 0.5, "la red suena igual que su ecuacion analogica: error maximo %.2f dB (30 Hz-16 kHz)", peor);
        const double b10 = mide (*con (tPeq, { { 0, 2 }, { 1, 10 } }), 20, 0.05).g, c10 = mide (*con (tPeq, { { 0, 2 }, { 2, 10 } }), 20, 0.05).g, h10 = mide (*con (tPeq, { { 5, 10 }, { 4, 0 } }), 10000, 0.05).g, hc = mide (*con (tPeq, { { 7, 10 }, { 6, 1 } }), 20000, 0.05).g;
        ok (b10 > 13 && b10 < 17, "realce de graves al maximo: %+.1f dB (equipo: 13.5 a 16)", b10); ok (c10 < -17 && c10 > -22, "atenuador de graves al maximo: %+.1f dB (equipo: -17.5 a -20)", c10); ok (h10 > 17 && h10 < 21, "realce de agudos fino al maximo: %+.1f dB (equipo: 18)", h10); ok (hc < -15 && hc > -20, "atenuador de agudos: %+.1f dB (equipo: -16 a -20)", hc);
        const double lo = mide (*con (tPeq, { { 0, 1 }, { 1, 7 }, { 2, 5 } }), 30, 0.05).g, me = mide (*con (tPeq, { { 0, 1 }, { 1, 7 }, { 2, 5 } }), 330, 0.05).g; ok (lo > 6 && me < -2.5, "truco de graves: %+.1f dB a 30 Hz y %+.1f dB a 330 Hz a la vez", lo, me);
    }
    std::printf ("\n== LCR-3: bandas en paralelo\n");
    {
        const double una = mide (*con (tLcr, { { 3, 6 }, { 4, 4 } }), 1000, 0.05).g, dos = mide (*con (tLcr, { { 3, 6 }, { 4, 4 }, { 0, 6 }, { 1, 2 }, { 9, 0 } }), 1000, 0.05).g; ok (std::abs (una - 6) < 0.3, "+6 dB a 1 kHz da %+.2f", una); ok (dos > 7 && dos < 10.5, "dos realces de +6 en el mismo sitio dan %+.1f dB, no 12", dos);
        const double a3 = mide (*con (tLcr, { { 3, 3 }, { 4, 4 } }), 400, 0.05).g / 3, a12 = mide (*con (tLcr, { { 3, 12 }, { 4, 4 } }), 400, 0.05).g / 12; ok (a3 > a12 * 1.08, "la campana se estrecha al subir (%.2f contra %.2f de la ganancia a 400 Hz)", a3, a12); ok (std::abs (mide (*con (tLcr, {}), 1000, 0.05).g) < 0.1, "plano es plano");
    }
    std::printf ("\n== SEQ-4 y BAX-2\n");
    {
        ok (std::abs (mide (*con (tSeq, { { 3, 2500 }, { 4, 4 }, { 5, 2 } }), 2500, 0.05).g - 4) < 0.15, "campana de +4 a 2.5 kHz exacta"); ok (mide (*con (tSeq, {}), 1000, dBu (4)).h[2] < -65, "limpio a 0 VU: 2do armonico por debajo de -65 dB");
        const double m = mide (*con (tBax, { { 3, 4 }, { 4, 5 } }), 4800, 0.05).g; ok (std::abs (m - 2) < 0.2, "repisa: la mitad de los dB cae en su frecuencia (%+.2f de +4)", m);
        auto a = con (tBax, { { 3, 5 }, { 4, 0 }, { 6, 0 } }); std::vector<V2> x (128); double e = 0; long t = 0; for (int b = 0; b < 400; ++b) { for (auto& q : x) q = V2 (std::sin (0.2 * (double) t++)); a->procesa (x.data(), 128); if (b > 300) for (int i = 0; i < 128; ++i) e = std::max (e, std::abs (x[(size_t) i].l() - std::sin (0.2 * (double) (t - 128 + i)))); } ok (e < 1e-6, "modo LADOS no toca el centro (diferencia %.1e)", e);
    }
    std::printf ("\n== Compresores: relacion, ataque y soltado\n");
    {
        auto pend = [] (int t, std::initializer_list<std::pair<int, double>> v, double a, double b) { const double g1 = mide (*con (t, v), 1000, dBu (a), 2.0).g, g2 = mide (*con (t, v), 1000, dBu (b), 2.0).g; return (b - a) / (b - a + g2 - g1); };
        const double r2 = pend (tBus, { { 0, -18 }, { 1, 1 } }, 8, 16), r4 = pend (tBus, { { 0, -18 }, { 1, 2 } }, 8, 16), r10 = pend (tBus, { { 0, -18 }, { 1, 3 } }, 8, 16); ok (r2 > 1.8 && r2 < 3.2 && r4 > 3.2 && r4 < 5.2 && r10 > 6, "BC-2: relaciones medidas %.1f, %.1f y %.1f a 1 para 2:1, 4:1 y 10:1", r2, r4, r10);
        const double lab[6] { 0.1, 0.3, 1, 3, 10, 30 }; bool at = true; char s[120] = ""; for (int i = 2; i < 6; ++i) { const auto q = escalon (*con (tBus, { { 0, -18 }, { 1, 2 }, { 2, i }, { 3, 1 } }), -10, 10, 1.0, 1.0); at = at && q.ataque > lab[i] * 0.6 && q.ataque < lab[i] * 1.8; std::snprintf (s + std::strlen (s), 30, "%.1f ", q.ataque); } ok (at, "BC-2: ataques de 1, 3, 10 y 30 ms medidos en %sms", s);
        const auto c = escalon (*con (tBus, { { 0, -18 }, { 1, 2 }, { 2, 3 }, { 3, 4 } }), -10, 10, 0.05), l = escalon (*con (tBus, { { 0, -18 }, { 1, 2 }, { 2, 3 }, { 3, 4 } }), -10, 10, 5.0); ok (c.suelta50 < 80 && l.suelta50 > 1200, "BC-2 AUTO: un golpe suelta en %.0f ms y lo sostenido en %.0f ms", c.suelta50, l.suelta50);
        const double v1 = pend (tVmu, { { 1, 7 }, { 6, 1 }, { 8, 0 } }, 4, 8), v2 = pend (tVmu, { { 1, 7 }, { 6, 1 }, { 8, 0 } }, 14, 20), vl = pend (tVmu, { { 1, 7 }, { 6, 0 }, { 8, 0 } }, 8, 16); ok (v1 > 1.3 && v1 < v2 && vl > 3.5, "VMU-2: comprime %.1f:1 al empezar y %.1f:1 apretando; limita %.1f:1", v1, v2, vl);
        const double h1 = mide (*con (tVmu, { { 1, 7 } }), 1000, dBu (4), 1.0).h[3], h2 = mide (*con (tVmu, { { 1, 7 }, { 0, 12 } }), 1000, dBu (4), 1.0).h[3]; ok (h2 > h1 + 6, "VMU-2: con +12 dB de ENTRADA la valvula aprieta y se calienta (3er armonico de %.0f a %.0f dB)", h1, h2);
        const auto o1 = escalon (*con (tOpt, { { 0, 6 }, { 7, 0 } }), -12, 12, 0.05), o2 = escalon (*con (tOpt, { { 0, 6 }, { 7, 0 } }), -12, 12, 8.0); ok (o1.suelta50 > 40 && o1.suelta50 < 130 && o2.suelta90 > o1.suelta90 * 2.5, "OPT-2: mitad en %.0f ms, y el 90 %% en %.0f ms (golpe) o %.0f ms (sostenido)", o1.suelta50, o1.suelta90, o2.suelta90);
        const double lb[5] { 1.5, 2, 3, 4, 6 }; bool rd = true; s[0] = 0; for (int i = 0; i < 5; ++i) { const double r = pend (tDbr, { { 0, -20 }, { 1, i }, { 6, 0 } }, 0, 10); rd = rd && r > lb[i] * 0.72 && r < lb[i] * 1.3; std::snprintf (s + std::strlen (s), 30, "%.1f ", r); } ok (rd, "DBR-2: relaciones 1.5, 2, 3, 4 y 6 medidas como en el manual del equipo: %s", s);
        const auto d1 = escalon (*con (tDbr, { { 0, -4 }, { 1, 2 }, { 2, 1 }, { 3, 1 }, { 6, 0 } }), -12, 12, 1.0, 2.0), d0 = escalon (*con (tDbr, { { 0, -4 }, { 1, 2 }, { 2, 0 }, { 3, 1 }, { 6, 0 } }), -12, 12, 1.0, 2.0); ok (d1.ataque > 1.8 && d1.ataque < 4.2 && d0.ataque > 4.8 && d0.ataque < 7.6, "DBR-2: ataque %.1f y %.1f ms (equipo: 3 y 6 ms, +-1)", d1.ataque, d0.ataque);
        const double dh = mide (*con (tDbr, { { 0, -10 }, { 1, 2 }, { 6, 0 } }), 1000, dBu (12), 1.0).h[3]; ok (dh > -75 && dh < -45, "DBR-2: 3er armonico de los diodos en %.0f dB (0.2 a 0.45 %% como maximo en el equipo)", dh);
        ok (mide (*con (tMul, { { 0, 130 }, { 1, 4000 }, { 2, 0 }, { 3, 0 }, { 4, 0 } }), 1000, 0.05).g > -0.05 && std::abs (mide (*con (tMul, { { 2, 0 }, { 3, 0 }, { 4, 0 } }), 130, 0.05).g) < 0.1, "MB-3: las tres bandas suman plano");
    }
    std::printf ("\n== TM-30: cinta\n");
    {
        const double mol[3] { 9, 11, 13.5 }; for (int k = 0; k < 3; ++k) { const double h = mide (*con (tCin, { { 3, k }, { 7, 0 } }), 1000, kVU * dbToGain (mol[k]), 0.5).h[3]; ok (h > -34 && h < -27, "cinta %c: 3er armonico %.1f dB (3 %% = -30.5) a +%.1f dB sobre 0 VU", 'A' + k, h, mol[k]); }
        const double g50 = mide (*con (tCin, { { 2, 1 }, { 7, 0 } }), 50, 0.3).g, g100 = mide (*con (tCin, { { 2, 2 }, { 7, 0 } }), 100, 0.3).g, g25 = mide (*con (tCin, { { 2, 2 }, { 7, 0 } }), 25, 0.3).g; ok (g50 > 1.2 && g50 < 2.5 && g100 > 0.7 && g100 < 1.8 && g25 < -3, "joroba del cabezal: %+.1f dB a 50 Hz (15 ips), %+.1f dB a 100 Hz (30 ips) y %+.1f dB a 25 Hz", g50, g100, g25);
        const double hf0 = mide (*con (tCin, { { 2, 1 }, { 3, 0 }, { 7, 0 } }), 10000, kVU * dbToGain (-10)).g, hf9 = mide (*con (tCin, { { 2, 1 }, { 3, 0 }, { 7, 0 } }), 10000, kVU * dbToGain (9)).g; ok (hf0 - hf9 > 1.5, "los agudos se comprimen antes: 10 kHz pierde %.1f dB mas a +9 VU", hf0 - hf9);
    }
    std::printf ("\n== TUB-3 y transformadores\n");
    {
        const auto t = mide (*con (tTub, { { 0, 5 } }), 1000, dBu (4)), p = mide (*con (tTub, { { 0, 0 }, { 1, 8 } }), 1000, dBu (12)); ok (t.h[2] > t.h[3] + 15, "triodo: manda el 2do armonico (%.0f contra %.0f dB)", t.h[2], t.h[3]); ok (p.h[3] > p.h[2], "pentodo: manda el 3ro (%.0f contra %.0f dB)", p.h[3], p.h[2]);
        double q[3]; for (int k = 0; k < 3; ++k) q[k] = mide (*con (tOpt, { { 0, 0 }, { 3, k }, { 4, 6 } }), 40, dBu (8)).h[3]; ok (q[0] < q[1] && q[1] < q[2], "nucleos a 40 Hz: niquel %.0f, hierro %.0f, acero %.0f dB de 3er armonico", q[0], q[1], q[2]);
        const double a = mide (*con (tOpt, { { 0, 0 }, { 3, 2 }, { 4, 6 } }), 40, dBu (8)).h[3], b = mide (*con (tOpt, { { 0, 0 }, { 3, 2 }, { 4, 6 } }), 400, dBu (8)).h[3]; ok (a > b + 25, "el hierro satura los graves, no los medios (%.0f contra %.0f dB)", a, b);
    }
}

// ================================================================== 2. el rack
// lo que queda por encima de unos 7 kHz: en un tono de 110 Hz, solo un chasquido llega ahi
static double roce (const juce::AudioBuffer<float>& y, int desde) { double z[4] {}, m = 0; const double w = 1 - std::exp (-2 * kPi * 7000 / 48000.0); for (int i = desde; i < y.getNumSamples(); ++i) { double v = y.getSample (0, i); for (auto& q : z) { q += (v - q) * w; v -= q; } m = std::max (m, std::abs (v)); } return m; }
static void rack()
{
    const double fs = 48000; std::printf ("\n== El rack\n"); const auto x = dembow (fs, 6.0, 0.7f);
    for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
    {
        TopFinalRackProcessor p; vacia (p); for (int k = 0; k < 2; ++k)
        {
            if (k == 1) { p.ponAparato (1, tCin); p.ponAparato (4, tCin); for (int e : { 1, 4 }) p.setParam (TopFinalRackProcessor::idCtl (e, 7), 0); }
            juce::AudioBuffer<float> i (2, (int) (sr * 0.5)); i.clear(); const int en = (int) (sr * 0.2); for (int q = 0; q < 200; ++q) for (int c = 0; c < 2; ++c) i.setSample (c, en + q, (float) (0.1 * std::sin (2 * kPi * 2000 * q / sr) * (0.5 - 0.5 * std::cos (2 * kPi * q / 200.0)))); const auto y = pasa (p, i, sr); double mejor = -1; int d = 0; for (int L = 0; L < 2600; ++L) { double s = 0; for (int q = 0; q < 200; ++q) s += i.getSample (0, en + q) * y.getSample (0, en + q + L); if (s > mejor) { mejor = s; d = L; } }
            ok (std::abs (d - p.getLatencySamples()) <= (k == 0 ? 0 : (int) std::ceil (sr * 0.00004)), "%.0f Hz, %s: latencia declarada %d, medida %d", sr, k == 0 ? "vacio" : "con dos cintas", p.getLatencySamples(), d);
        }
    }
    {
        TopFinalRackProcessor p; vacia (p); const auto v = pasa (p, x, fs); p.ponAparato (0, tMid); p.setParam (TopFinalRackProcessor::idCtl (0, 6), 0); p.ponAparato (2, tBax); const auto z = pasa (p, x, fs); double e = 0, s = 0; for (int i = 24000; i < x.getNumSamples(); ++i) { e += std::pow (z.getSample (0, i) - v.getSample (0, i), 2.0); s += std::pow (v.getSample (0, i), 2.0); }
        ok (10 * std::log10 (e / s + 1e-20) < -110, "MS-1 y BAX-2 en neutro no cambian nada: %.0f dB de diferencia con el rack vacio", 10 * std::log10 (e / s + 1e-20));
    }
    {   // lo que doblan las valvulas, los diodos y la cinta por encima de 24 kHz no puede volver como pitidos
        TopFinalRackProcessor p; p.setCurrentProgram (3); const double f = 14100; juce::AudioBuffer<float> x (2, 96000); for (int i = 0; i < 96000; ++i) for (int c = 0; c < 2; ++c) x.setSample (c, i, (float) (0.4 * std::sin (2 * kPi * f * i / 48000))); const auto y = pasa (p, x, 48000);
        constexpr int N = 32768; juce::dsp::FFT fft (15); std::vector<float> z ((size_t) N * 2, 0.0f); for (int i = 0; i < N; ++i) { const double q = 2 * kPi * i / N; z[(size_t) i] = y.getSample (0, 60000 + i) * (float) (0.42 - 0.5 * std::cos (q) + 0.08 * std::cos (2 * q)); } fft.performFrequencyOnlyForwardTransform (z.data());
        const float top = *std::max_element (z.begin(), z.begin() + N / 2); float peor = 0; int donde = 0; for (int k = 40; k < N / 2; ++k) { const double hz = k * 48000.0 / N; bool arm = false; for (int h = 1; h <= 3; ++h) arm = arm || std::abs (hz - h * f) < 260; if (! arm && z[(size_t) k] > peor) { peor = z[(size_t) k]; donde = (int) hz; } } const double db = gainToDb (peor / top); ok (db < -85, "14.1 kHz a -8 dBFS por el preset mas cargado: lo que no es armonico queda en %.0f dB (%d Hz)", db, donde);
    }
    {   // cambiar, apagar, mover y solo mientras suena
        TopFinalRackProcessor p; p.setCurrentProgram (3); juce::AudioBuffer<float> g (2, 48000 * 7); for (int i = 0; i < g.getNumSamples(); ++i) for (int c = 0; c < 2; ++c) g.setSample (c, i, (float) (0.25 * std::sin (2 * kPi * 110 * i / fs)));
        const auto y = pasa (p, g, fs, 256, [&] (int b) { if (b == 200) p.ponAparato (1, tLcr); if (b == 300) p.setParam (TopFinalRackProcessor::idOn (2), 0); if (b == 380) p.setParam (TopFinalRackProcessor::idOn (2), 1); if (b == 460) p.mueve (0, 3); if (b == 560) p.solo (1); if (b == 640) p.solo (1); if (b == 720) p.setCurrentProgram (5); if (b == 850) p.eligeAB (true); if (b == 950) p.setParam ("cal", 5); if (b == 1030) p.setParam ("rackIn", 0); if (b == 1080) p.setParam ("rackIn", 1); if (b == 1150) p.ponAparato (3, 0); });
        double suelo = 0; for (int k : { 3, 5 }) { p.solo (0); p.solo (0); p.setCurrentProgram (k); p.setParam ("cal", 5); suelo = std::max (suelo, roce (pasa (p, g, fs, 256), 48000)); }
        const double r = roce (y, 48000); ok (finito (y) && r < std::max (0.010, suelo * 1.35), "poner, quitar, mover, solo, A/B y presets mientras suena: sin chasquidos (%.4f, y %.4f sin tocar nada)", r, suelo);
    }
    {   // perillas girando
        TopFinalRackProcessor p; bool bien = true; double peor = 0; juce::String cual; juce::AudioBuffer<float> t (2, 48000 * 3); for (int i = 0; i < t.getNumSamples(); ++i) for (int c = 0; c < 2; ++c) t.setSample (c, i, (float) (0.25 * std::sin (2 * kPi * 110 * i / fs)));
        for (int k = 1; k < kTipos; ++k) for (int c = 0; c < kControles; ++c)
        {
            const auto& q = ficha (k).c[(size_t) c]; if (q.forma == Control::nada || (k == tCin && c == 8)) continue; vacia (p); p.ponAparato (0, k); const auto id = TopFinalRackProcessor::idCtl (0, c); const auto y = pasa (p, t, fs, 256, [&] (int b) { if (b > 190) p.setParam (id, (float) (0.5 - 0.5 * std::cos ((b - 190) * (q.pasos() > 0 ? 0.03 : 0.10)))); });
            const double m = roce (y, 48000); if (m > peor) { peor = m; cual = juce::String::fromUTF8 (ficha (k).nombre) + " " + juce::String::fromUTF8 (q.nombre); } if (m > 0.012) { bien = false; std::printf ("        %s %s: %.4f\n", ficha (k).nombre, q.nombre, m); }
        }
        ok (bien, "ninguna perilla hace ruido al girar (peor: %s, %.4f)", cual.toRawUTF8(), peor);
    }
    std::printf ("\n== Guardar, A/B, candados y proyectos de la version 1\n");
    {
        TopFinalRackProcessor p; p.setCurrentProgram (4); p.setParam (TopFinalRackProcessor::idCtl (1, 1), 0.777f); p.candado (2, true); p.eligeAB (true); p.setCurrentProgram (8); juce::MemoryBlock m; p.getStateInformation (m); TopFinalRackProcessor q; q.setStateInformation (m.getData(), (int) m.getSize()); bool igual = true; for (int i = 0; i < p.getParameters().size(); ++i) igual = igual && std::abs (p.getParameters()[i]->getValue() - q.getParameters()[i]->getValue()) < 1e-6f; ok (igual && q.enB && q.candado (2), "el proyecto se abre identico (%d parametros)", p.getParameters().size());
        q.eligeAB (false); p.eligeAB (false); igual = true; for (int i = 0; i < p.getParameters().size(); ++i) igual = igual && std::abs (p.getParameters()[i]->getValue() - q.getParameters()[i]->getValue()) < 1e-6f; ok (igual && std::abs (q.getParameters().getFirst()->getValue() - 1) < 1e-6, "la otra letra (A) tambien se guardo");
        const int t2 = p.tipo (2); p.setCurrentProgram (12); ok (p.tipo (2) == t2, "el espacio con candado no cambia al cargar un preset"); p.candado (2, false);
        p.setCurrentProgram (3); std::vector<int> a; for (int e = 0; e < 5; ++e) a.push_back (p.tipo (e)); p.mueve (0, 3); ok (p.tipo (0) == a[1] && p.tipo (3) == a[0] && p.tipo (4) == a[4], "mover un aparato conserva el orden de los demas");
        juce::ValueTree v ("TopFinalRack"); auto pon = [&v] (const char* id, double x_) { juce::ValueTree c ("PARAM"); c.setProperty ("id", id, nullptr); c.setProperty ("value", x_, nullptr); v.appendChild (c, nullptr); }; for (auto [id, x_] : { std::pair<const char*, double> { "rackIn", 1 }, { "p_in", 1 }, { "p_mono", 110 }, { "e_in", 1 }, { "e_lf", 2 }, { "e_lb", 3 }, { "e_mf", 3 }, { "e_mg", 1 }, { "c_in", 0 }, { "c_thr", -14 }, { "c_ratio", 1 }, { "t_in", 1 }, { "t_lvl", 2 }, { "t_spd", 0 }, { "l_push", 8 }, { "l_in", 1 }, { "o_target", 3 } }) pon (id, x_);
        juce::MemoryBlock mb; if (auto xml = v.createXml()) juce::AudioProcessor::copyXmlToBinary (*xml, mb); TopFinalRackProcessor o; o.setStateInformation (mb.getData(), (int) mb.getSize()); ok (o.tipo (0) == tMid && o.tipo (1) == tPeq && o.tipo (2) == tSeq && o.tipo (3) == tBus && o.tipo (4) == tCin && std::abs (o.param ("l_push") - 8) < 0.01 && o.param ("s4_on") < 0.5f, "un proyecto de la version 1 se abre con sus aparatos: %s %s %s %s %s", ficha (o.tipo (0)).nombre, ficha (o.tipo (1)).nombre, ficha (o.tipo (2)).nombre, ficha (o.tipo (3)).nombre, ficha (o.tipo (4)).nombre);
        ok (o.getParameters()[17]->getName (60).isNotEmpty(), "los controles toman el nombre del aparato: \"%s\" = %s", o.apvts.getParameter ("s2_p2")->getName (60).toRawUTF8(), o.apvts.getParameter ("s2_p2")->getCurrentValueAsText().toRawUTF8());
    }
    std::printf ("\n== Presets de fabrica con musica\n");
    {
        TopFinalRackProcessor p; const auto m = dembow (fs, 10.0, 0.89f); tmeter::Meter e; e.prepare (fs); e.process (m.getReadPointer (0), m.getReadPointer (1), m.getNumSamples(), true); std::printf ("        mezcla de prueba: %.1f LUFS\n", (double) e.integrated.load());
        for (int k = 0; k < p.getNumPrograms(); ++k)
        {
            p.setCurrentProgram (k); const auto y = pasa (p, m, fs); juce::AudioBuffer<float> c (2, y.getNumSamples() - 96000); for (int q = 0; q < 2; ++q) c.copyFrom (q, 0, y, q, 96000, c.getNumSamples()); tmeter::Meter s; s.prepare (fs); s.process (c.getReadPointer (0), c.getReadPointer (1), c.getNumSamples(), true); const double tp = picoReal (c), techo = p.param ("l_in") > 0.5f ? p.param ("l_ceil") : 99; juce::String ap; for (int q = 0; q < kEspacios; ++q) if (p.tipo (q)) ap << ficha (p.tipo (q)).nombre << " ";
            ok (finito (y) && tp < techo + 0.02, "%-28s %6.1f LUFS  pico real %+.2f dB  limita %4.1f dB  [%s]", p.getProgramName (k).toRawUTF8(), (double) s.integrated.load(), tp, (double) p.limGr.load(), ap.trim().toRawUTF8());
        }
    }
    {
        TopFinalRackProcessor p; p.setCurrentProgram (3); p.setParam ("l_push", 18); const auto y = pasa (p, dembow (fs, 6.0, 1.0f), fs); const double tp = picoReal (y); ok (tp < p.param ("l_ceil") + 0.02, "a lo bruto (+18 dB): pico real %+.2f dB con techo %.1f", tp, (double) p.param ("l_ceil"));
        juce::AudioBuffer<float> z (2, 48000 * 4); z.clear(); for (int i = 0; i < 24000; ++i) for (int c = 0; c < 2; ++c) z.setSample (c, i, x.getSample (c, i)); const auto s = pasa (p, z, fs); ok (s.getMagnitude (48000 * 3, 48000) < 1e-4f, "despues de parar queda en silencio (%.1e)", (double) s.getMagnitude (48000 * 3, 48000));
    }
    {   // la misma mezcla floja, normal y caliente: el preset se acomoda solo al cargarlo
        const auto l = TopFinalRackProcessor().listaPresets(); std::array<double, 3> v {}, gr {}; juce::String t; int q = 0;
        for (double g : { -8.0, 0.0, 8.0 })
        {
            TopFinalRackProcessor p; auto x = dembow (48000, 14, 0.7f); x.applyGain ((float) dbToGain (g)); int n = 0; const auto y = pasa (p, x, 48000, 512, [&] (int b) { if (b == 480) p.carga (l[3]); if (b > 800) { gr[(size_t) q] += p.motor.agujas[2].m[0].exchange (0); ++n; } }); gr[(size_t) q] /= n;
            tmeter::Meter s; s.prepare (48000); s.process (y.getReadPointer (0) + 48000 * 7, y.getReadPointer (1) + 48000 * 7, 48000 * 7, true); v[(size_t) q] = s.integrated.load(); t << juce::String (v[(size_t) q], 1) << " LUFS (0 VU en " << juce::String (TopFinalRackProcessor::calDb ((int) p.param ("cal")), 0) << ", EMPUJE " << juce::String (p.param ("l_push"), 1) << ")  "; ++q;
        }
        ok (std::abs (v[0] - v[1]) < 1.6 && std::abs (v[2] - v[1]) < 1.6 && std::abs (gr[0] - gr[2]) < 1.5, "mezcla floja, normal y caliente (16 dB de diferencia) con el mismo preset: %s", t.toRawUTF8());
    }
    std::printf ("\n== Consumo\n");
    {
        const auto m = dembow (fs, 8.0, 0.8f); for (int n : { 0, 4, 8 }) { TopFinalRackProcessor p; vacia (p); p.setParam ("k_in", 1); p.setParam ("l_in", 1); const int o[8] { tPeq, tBus, tVmu, tCin, tLcr, tTub, tDbr, tMul }; for (int i = 0; i < n; ++i) p.ponAparato (i, o[i]); p.setPlayConfigDetails (2, 2, fs, 512); p.prepareToPlay (fs, 512); juce::AudioBuffer<float> y (m); juce::MidiBuffer mm; const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i + 512 <= y.getNumSamples(); i += 512) { juce::AudioBuffer<float> t (y.getArrayOfWritePointers(), 2, i, 512); p.processBlock (t, mm); } const double c = 100 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 8.0; ok (c < 40, "%d aparatos + salida: %.1f %% de un nucleo a 48 kHz", n, c); }
    }
}

#if ! TFR_SIN_VENTANA
#include "TopFinalRackEditor.h"
// ------------------------------------------------------------------ la ventana
static void suena (TopFinalRackProcessor& p, double seg, double fs = 48000) { static const auto x = dembow (48000, 12, 0.7f); static int pos = 0; juce::MidiBuffer m; juce::AudioBuffer<float> t (2, 512); for (int k = 0; k < (int) (seg * fs / 512); ++k) { if (pos + 512 > x.getNumSamples()) pos = 0; for (int c = 0; c < 2; ++c) t.copyFrom (c, 0, x, c, pos, 512); pos += 512; p.processBlock (t, m); } }
static bool guardaFoto (juce::Component& c, const juce::File& f, float esc) { const auto im = c.createComponentSnapshot (c.getLocalBounds(), true, esc); f.deleteFile(); juce::FileOutputStream o (f); return o.openedOk() && juce::PNGImageFormat().writeImageToStream (im, o); }
// ---- un raton de mentira: mismas llamadas que haria el sistema
static juce::MouseEvent raton (juce::Component& c, juce::Point<float> p, juce::Point<float> baja, int clics, bool movio, int mods = juce::ModifierKeys::leftButtonModifier) { const auto t = juce::Time::getCurrentTime(); return { juce::Desktop::getInstance().getMainMouseSource(), p, juce::ModifierKeys (mods), juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, &c, &c, t, baja, t, clics, movio }; }
static void clic (juce::Component& v, float x, float y, int clics = 1) { auto* c = v.getComponentAt (juce::Point<float> (x, y).toInt()); if (c == nullptr) return; juce::Component::SafePointer<juce::Component> s (c); const auto q = c->getLocalPoint (&v, juce::Point<float> (x, y)); c->mouseMove (raton (*c, q, q, 0, false, 0)); if (clics == 0) return; if (s) c->mouseDown (raton (*c, q, q, clics, false)); if (s && clics == 2) c->mouseDoubleClick (raton (*c, q, q, clics, false)); if (s) c->mouseUp (raton (*c, q, q, clics, false)); }
static void arrastra (juce::Component& v, juce::Point<float> a, juce::Point<float> b, int pasos = 12) { auto* c = v.getComponentAt (a.toInt()); if (c == nullptr) return; const auto q = c->getLocalPoint (&v, a); c->mouseMove (raton (*c, q, q, 0, false, 0)); c->mouseDown (raton (*c, q, q, 1, false)); for (int i = 1; i <= pasos; ++i) c->mouseDrag (raton (*c, c->getLocalPoint (&v, a + (b - a) * ((float) i / (float) pasos)), q, 1, true)); c->mouseUp (raton (*c, c->getLocalPoint (&v, b), q, 1, true)); }
static void rueda (juce::Component& v, float x, float y, float d) { auto* c = v.getComponentAt (juce::Point<float> (x, y).toInt()); if (c == nullptr) return; const auto q = c->getLocalPoint (&v, juce::Point<float> (x, y)); juce::MouseWheelDetails w {}; w.deltaY = d; c->mouseWheelMove (raton (*c, q, q, 0, false, 0), w); }

static void ventana()
{
    std::printf ("\n--- ventana ---\n");
    TopFinalRackProcessor p; p.uiScale = 1.0f; p.uiEspacios = 4; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); const auto l = p.listaPresets(); p.carga (l[1]); std::unique_ptr<TopFinalRackEditor> ed (dynamic_cast<TopFinalRackEditor*> (p.createEditor())); ed->setVisible (true); auto& v = *ed; auto paso = [&] { v.fotoFija (1); };
    const float x0 = 196, y0 = 84; ok (v.getWidth() == 1468 && v.getHeight() == 760, "ventana de 4 espacios: %d x %d", v.getWidth(), v.getHeight());
    clic (v, 73, 165); paso(); ok (p.tipo (0) == tPeq, "un clic en la biblioteca pone el PEQ-2 en el primer espacio libre"); clic (v, 73, 165, 2); ok (p.tipo (1) == 0, "el segundo clic de un doble clic no pone otro");
    arrastra (v, { 151, 165 }, { x0 + 236 * 2 + 100, 300 }); paso(); ok (p.tipo (2) == tLcr, "arrastrar de la biblioteca al espacio 3 pone el LCR-3");
    arrastra (v, { 73, 465 }, { x0 + 236 + 80, 400 }); paso(); ok (p.tipo (1) == tBus, "y el BC-2 en el 2");
    auto val = [&] (int e, int c) { return p.ctl[(size_t) e][(size_t) c]->getValue(); }; const float a0 = val (0, 1); arrastra (v, { x0 + 118, y0 + 212 }, { x0 + 118, y0 + 152 }); ok (val (0, 1) > a0 + 0.2f, "arrastrar hacia arriba sube la perilla: %.2f -> %.2f", a0, val (0, 1)); clic (v, x0 + 118, y0 + 212, 2); ok (std::abs (val (0, 1) - p.ctl[0][1]->getDefaultValue()) < 1e-4, "doble clic la devuelve a fabrica");
    const float b0 = val (0, 5); rueda (v, x0 + 188, y0 + 322, 0.25f); ok (val (0, 5) > b0, "la rueda del raton la mueve"); const float d0 = val (0, 0); rueda (v, x0 + 48, y0 + 212, 0.2f); ok (std::abs (val (0, 0) - d0) > 0.3f, "en un selector, la rueda salta de paso en paso");
    clic (v, x0 + 178, y0 + 560); ok (p.param ("s1_on") < 0.5f, "la palanca ON/OFF del aparato lo apaga"); clic (v, x0 + 178, y0 + 560); ok (p.param ("s1_on") > 0.5f, "y lo enciende");
    clic (v, x0 + 20, 69); ok (p.param ("s1_on") < 0.5f, "el boton de arriba tambien"); clic (v, x0 + 20, 69); clic (v, x0 + 178, 69); ok (p.enSolo (0), "S lo deja solo"); clic (v, x0 + 178, 69); clic (v, x0 + 201, 69); ok (p.candado (0) && ! p.enSolo (0), "candado puesto y solo quitado");
    arrastra (v, { x0 + 90, 69 }, { x0 + 236 * 3 + 90, 400 }); paso(); ok (p.tipo (3) == tPeq && p.tipo (0) == tBus && p.tipo (1) == tLcr && p.candado (3), "arrastrar por el nombre cambia el orden, con su candado"); p.deshace(); paso(); ok (p.tipo (0) == tPeq && p.tipo (1) == tBus && p.tipo (2) == tLcr, "y se puede deshacer");
    clic (v, x0 + 236 * 2 + 224, 69); paso(); ok (p.tipo (2) == 0, "la X lo quita"); for (int e = 0; e < kEspacios; ++e) p.candado (e, false);
    const float X = (float) v.getWidth(); clic (v, X - 572 + 120, 27); ok (p.enB, "boton B"); clic (v, X - 572 + 40, 27); ok (! p.enB, "boton A"); clic (v, X - 572 + 330, 27); ok (p.param ("rackIn") < 0.5f, "RACK ON lo apaga entero"); clic (v, X - 572 + 330, 27); clic (v, X - 572 + 398, 27); ok (p.param ("o_match") > 0.5f, "IGUALAR"); clic (v, X - 572 + 398, 27);
    const auto n0 = p.presetActual; clic (v, 531, 36); paso(); ok (p.presetActual != n0, "flecha: preset siguiente (%s)", p.presetActual.toRawUTF8()); clic (v, 531, 18); ok (p.presetActual == n0, "flecha: vuelve al anterior");
    const float xf = x0 + 236 * 4, e0 = p.param ("l_push"); arrastra (v, { xf + 86, y0 + 326 }, { xf + 86, y0 + 276 }); ok (p.param ("l_push") > e0 + 2, "EMPUJE sube a %.1f dB", p.param ("l_push")); clic (v, xf + 176, y0 + 570); ok (p.param ("k_in") > 0.5f, "palanca CLIP");
    clic (v, 218, 27); ok (v.getWidth() == 1468 - 168, "ocultar la biblioteca encoge la ventana a %d", v.getWidth()); clic (v, 218, 27); clic (v, xf + 62 + 28 * 7 + 10, 742); ok (v.primero == 4, "el mapa lleva al espacio 8 (se ven del 5 al 8)");
    // todas las perillas de todos los aparatos responden y dicen algo
    int mudas = 0, total = 0; v.ve (0); for (int t = 1; t < kTipos; ++t) { p.ponAparato (0, t); paso(); const auto& P = Arte::panel (ficha (t).clave); std::array<bool, kControles> visto {}; for (int i = 0; i < P.n; ++i) { const auto& it = P.items[i]; if (it.q != arte::qPerilla && it.q != arte::qPalanca) continue; visto[(size_t) it.p] = true; ++total; const float antes = val (0, it.p); if (it.q == arte::qPalanca) clic (v, x0 + it.x, y0 + it.y - 6); else arrastra (v, { x0 + it.x, y0 + it.y }, { x0 + it.x, y0 + it.y + (antes > 0.5f ? 90.0f : -90.0f) }); if (std::abs (val (0, it.p) - antes) < 0.02f) { if (it.q == arte::qPalanca) clic (v, x0 + it.x, y0 + it.y + 8); if (std::abs (val (0, it.p) - antes) < 0.02f) { ++mudas; std::printf ("      muda: %s control %d\n", ficha (t).nombre, it.p); } } } for (int c = 0; c < kControles; ++c) if (ficha (t).c[(size_t) c].forma != Control::nada && ! visto[(size_t) c]) { ++mudas; std::printf ("      sin perilla: %s control %d %s\n", ficha (t).nombre, c, ficha (t).c[(size_t) c].nombre); } } ok (mudas == 0, "los %d controles de los 12 aparatos se mueven con el raton (%d fallan)", total, mudas);
    // pasar el raton por una perilla no puede tocar el dibujo de las demas
    { p.ponAparato (0, tCin); v.fotoFija (30); const auto antes = v.createComponentSnapshot (v.getLocalBounds(), true, 1.0f); const auto& P = Arte::panel ("cin"); for (int i = 0; i < P.n; ++i) if (P.items[i].q == arte::qPerilla) { clic (v, x0 + P.items[i].x, y0 + P.items[i].y, 0); break; } const auto luego = v.createComponentSnapshot (v.getLocalBounds(), true, 1.0f); int malos = 0; for (int y = (int) y0 + 380; y < (int) y0 + 630; ++y) for (int x = (int) x0 + 4; x < (int) x0 + 232; ++x) if (antes.getPixelAt (x, y) != luego.getPixelAt (x, y)) ++malos; ok (malos == 0, "con el raton sobre una perilla, las otras se ven igual (%d pixeles distintos)", malos); }
    // abrir y cerrar muchas veces, a distintos tamanos, con musica sonando
    for (int k = 0; k < 24; ++k) { ed.reset(); p.uiScale = 0.6f + 0.06f * (float) (k % 12); p.uiEspacios = 3 + k % 4; p.carga (l[(size_t) k % l.size()]); suena (p, 0.05); ed.reset (dynamic_cast<TopFinalRackEditor*> (p.createEditor())); ed->fotoFija (2); juce::Image im (juce::Image::ARGB, 64, 64, true); juce::Graphics g (im); ed->paintEntireComponent (g, true); } ok (true, "24 veces abierta y cerrada con distintos tamanos y presets");
    // cuanto cuesta pintarla
    ed.reset(); p.uiScale = 1.0f; p.uiEspacios = 4; p.carga (l[3]); ed.reset (dynamic_cast<TopFinalRackEditor*> (p.createEditor())); auto pinta = [&] { const auto t0 = std::chrono::steady_clock::now(); const auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); return std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count(); }; const double t1 = pinta(); double t2 = 1e9; for (int k = 0; k < 5; ++k) t2 = std::min (t2, pinta()); std::printf ("      pintar entera: %.0f ms la primera vez, %.1f ms despues\n", t1, t2); ok (t2 < 120, "repintar toda la ventana cuesta %.1f ms", t2);
}
static int foto (int argc, char** argv)      // --foto archivo preset escala [espacios] [primero] [on 0/1]
{
    const juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : "ventana.png"); const int n = argc > 3 ? juce::String (argv[3]).getIntValue() : 0; const float esc = argc > 4 ? juce::String (argv[4]).getFloatValue() : 1.0f;
    TopFinalRackProcessor p; p.uiScale = 1.0f; p.uiEspacios = argc > 5 ? juce::String (argv[5]).getIntValue() : 4; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); const auto l = p.listaPresets(); p.carga (l[(size_t) juce::jlimit (0, (int) l.size() - 1, n % 100)]); if (n >= 100) for (int e = 0; e < kEspacios; ++e) p.ponAparato (e, e + 1 + (n - 100) * 4);      // 100 y 101: la exposicion de aparatos
    if (argc > 7 && argv[7][0] == '0') p.setParam ("rackIn", 0); suena (p, 6);
    std::unique_ptr<TopFinalRackEditor> ed (dynamic_cast<TopFinalRackEditor*> (p.createEditor())); ed->setVisible (true); if (argc > 6) ed->ve (juce::String (argv[6]).getIntValue()); for (int k = 0; k < 45; ++k) { suena (p, 0.033); ed->fotoFija (1); } for (int e = 0; e < kEspacios; ++e) { suena (p, 0.05); std::printf ("%s %.2f  ", ficha (p.tipo (e)).nombre, (double) p.motor.agujas[(size_t) e].m[0].load()); } std::printf ("\n"); const bool b = guardaFoto (*ed, f, esc); std::printf ("%s %dx%d %s\n", f.getFullPathName().toRawUTF8(), ed->getWidth(), ed->getHeight(), b ? "ok" : "FALLA"); return b ? 0 : 1;
}
#endif
// --pasa entrada.f32 salida.f32 preset [parametro=valor ...] : estereo intercalado a 48 kHz, para escuchar los presets
static int pasaArchivo (int argc, char** argv)
{
    if (argc < 5) return 1; juce::MemoryBlock mb; juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]).loadFileAsData (mb); const int n = (int) (mb.getSize() / 8); const auto* d = static_cast<const float*> (mb.getData()); juce::AudioBuffer<float> x (2, n); for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) x.setSample (c, i, d[i * 2 + c]);
    TopFinalRackProcessor p; const auto l = p.listaPresets(); p.carga (l[(size_t) juce::jlimit (0, (int) l.size() - 1, juce::String (argv[4]).getIntValue())]); for (int k = 5; k < argc; ++k) { const juce::String a (argv[k]); p.setParam (a.upToFirstOccurrenceOf ("=", false, false), a.fromFirstOccurrenceOf ("=", false, false).getFloatValue()); }
    std::array<double, kEspacios> gr {}, mx {}; int q = 0; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); const int lat = p.getLatencySamples(); juce::AudioBuffer<float> z (2, n + lat); z.clear(); for (int c = 0; c < 2; ++c) z.copyFrom (c, 0, x, c, 0, n); std::array<double, 2> rec {}; const auto y = pasa (p, z, 48000, 512, [&] (int) { ++q; for (int e = 0; e < kEspacios; ++e) { const float v = p.motor.agujas[(size_t) e].m[0].exchange (0); gr[(size_t) e] += v; mx[(size_t) e] = std::max (mx[(size_t) e], (double) v); } rec[0] = std::max (rec[0], (double) p.clipDb.load()); rec[1] = std::max (rec[1], (double) p.limGr.load()); });
    juce::MemoryOutputStream o; for (int i = lat; i < n + lat; ++i) for (int c = 0; c < 2; ++c) o.writeFloat (y.getSample (c, i)); juce::File::getCurrentWorkingDirectory().getChildFile (argv[3]).replaceWithData (o.getData(), o.getDataSize()); std::printf ("%-26s", p.presetActual.toRawUTF8()); for (int e = 0; e < kEspacios; ++e) if (p.tipo (e)) std::printf (" %s %.1f/%.1f", ficha (p.tipo (e)).nombre, gr[(size_t) e] / q, mx[(size_t) e]); std::printf ("  recorta %.1f limita %.1f\n", rec[0], rec[1]); return 0;
}
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
   #if ! TFR_SIN_VENTANA
    if (argc > 1 && juce::String (argv[1]) == "--foto") return foto (argc, argv);
    if (argc > 1 && juce::String (argv[1]) == "--ventana") { ventana(); std::printf ("\n%d pruebas, %d fallos\n", hechas, fallos); return fallos == 0 ? 0 : 1; }
   #endif
    if (argc > 1 && juce::String (argv[1]) == "--pasa") return pasaArchivo (argc, argv);
    aparatos(); rack();
   #if ! TFR_SIN_VENTANA
    ventana();
   #endif
    std::printf ("\n%d pruebas, %d fallos\n", hechas, fallos); return fallos == 0 ? 0 : 1;
}
