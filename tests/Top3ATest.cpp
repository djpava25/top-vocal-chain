// Pruebas de la Top 3A 2: el aparato contra las cifras publicadas de un nivelador optico de estado solido, y el plugin
// como lo usa un anfitrion.
//   Top3ATest                        -> todas las pruebas
//   Top3ATest --foto f.png N escala  -> foto de la ventana con el preset N
//   Top3ATest --pasa e.f32 s.f32 N [parametro=valor ...]
#include "Top3AProcessor.h"
#include "Presets.h"
#include <chrono>
#include <complex>
#include <cstdarg>
#include <cstdio>
#include <functional>

using cd = std::complex<double>; using juce::String;
static int fallos = 0, hechas = 0;
static void ok (bool b, const char* fmt, ...) { char t[400]; va_list a; va_start (a, fmt); std::vsnprintf (t, sizeof t, fmt, a); va_end (a); ++hechas; if (! b) ++fallos; std::printf ("%s %s\n", b ? "  ok  " : " FALLA", t); std::fflush (stdout); }
static double dB (double g) { return t3a::gainToDb (g); }
constexpr double PI = 3.14159265358979323846;

// ------------------------------------------------------------------ banco: tono puro directo al motor, en dBu
constexpr double FS = 192000;
static double vp (double dbu) { return 1.0954451 * std::pow (10.0, dbu / 20.0); }      // V de pico
struct Aparato
{
    t3a::Nivelador n; t3a::Ajustes a; double fs;
    explicit Aparato (double gan = 3.75, double red = 0, bool lim = false, double enf = 0, double graves = 0, double rate = FS) : fs (rate) { a.ganancia = gan; a.reduccion = red; a.limita = lim; a.enfasis = enf; a.graves = graves; a.cal = dB (t3a::kVU); n.prepara (fs); n.pon (a, true); }      // cal: 1.0 = 1 V
    double pasa (double v) { t3a::V2 x (v); n.procesa (&x, 1); return x.l(); }
    double gr() const { return n.reduccionDb().l(); }
};
struct Tono { double db, thd, h2, h3, gr; };
static Tono tono (Aparato& e, double hz, double dbu, double calienta = 1.0, double dura = 0.10)
{
    const int per = (int) std::lround (e.fs / hz), n0 = (int) (calienta * e.fs / per) * per, M = std::max (1, (int) std::ceil (dura * e.fs / per)) * per; const double A = vp (dbu); for (int i = 0; i < n0; ++i) e.pasa (A * std::sin (2 * PI * (i % per) / per)); std::vector<double> y ((size_t) M); for (auto i = 0; i < M; ++i) y[(size_t) i] = e.pasa (A * std::sin (2 * PI * (i % per) / per));
    auto h = [&] (int k) { cd s = 0; for (int i = 0; i < M; ++i) s += y[(size_t) i] * std::polar (1.0, -2 * PI * k * (i % per) / per); return 2 * std::abs (s) / M; }; const double h1 = h (1); double t = 0; for (int k = 2; k <= 9 && hz * k < 90000; ++k) t += h (k) * h (k); return { dB (h1 / A), 100 * std::sqrt (t) / h1, 100 * h (2) / h1, 100 * h (3) / h1, e.gr() };
}
struct Tiempos { double gr, a50, a90, s50, s90, a5s; };
static Tiempos escalon (double red, double dbu, double seg, bool lim = false)
{
    Aparato e (3.75, red, lim); const int na = (int) (seg * FS); std::vector<float> g ((size_t) na); const double A = vp (dbu); for (int i = 0; i < na; ++i) { e.pasa (A * std::sin (2 * PI * 1000 * i / FS)); g[(size_t) i] = (float) e.gr(); } Tiempos t { g.back(), 0, 0, 0, 0, 0 }; for (int i = 0; i < na && t.a90 == 0; ++i) { if (t.a50 == 0 && g[(size_t) i] >= 0.5 * t.gr) t.a50 = (i + 1) / FS * 1000; if (g[(size_t) i] >= 0.9 * t.gr) t.a90 = (i + 1) / FS * 1000; }
    for (int i = 0; i < (int) (5 * FS); ++i) { e.pasa (0); const double q = e.gr(), ms = (i + 1) / FS * 1000; if (t.s50 == 0 && q <= 0.5 * t.gr) t.s50 = ms; if (t.s90 == 0 && q <= 0.1 * t.gr) t.s90 = ms; t.a5s = q; } if (t.s90 == 0) t.s90 = 9999; return t;
}

static void aparato()
{
    std::printf ("\n== el camino de la senal\n");
    { Aparato e; const double r = tono (e, 1000, 4).db; double lo = 0, hi = 0; for (double f : { 20., 30., 50., 100., 5000., 10000., 15000., 20000. }) { Aparato q; const double d = tono (q, f, 4).db - r; lo = std::min (lo, d); hi = std::max (hi, d); } ok (std::abs (r) < 0.1, "GANANCIA en 3.75 es ganancia unidad (%.2f dB)", r); ok (lo > -0.5 && hi < 0.5, "respuesta de 20 Hz a 20 kHz dentro de +-0.5 dB (%.2f a %+.2f)", lo, hi); }
    { Aparato a, b, c; const auto t4 = tono (a, 1000, 4), t20 = tono (b, 1000, 20), t30 = tono (c, 30, 12); ok (t4.thd < 0.05, "limpio a nivel normal: %.3f %% a +4 dBu", t4.thd); ok (t20.thd > 0.1 && t20.thd < 1.0, "entrada al tope (+20 dBu): %.2f %%", t20.thd); ok (t30.thd > 0.05 && t30.thd < 0.5, "el hierro se nota abajo: %.2f %% en 30 Hz contra %.3f %% en 1 kHz", t30.thd, t4.thd); }
    { double en24 = 0, en28 = 0, s24 = 0, s28 = 0; for (double g = 7; g < 9.6; g += 0.05) { Aparato e (g); const auto t = tono (e, 1000, 4, 0.2, 0.05); const double s = 4 + t.db; if (s <= 24.05) { en24 = t.thd; s24 = s; } if (en28 == 0 && s >= 27.5) { en28 = t.thd; s28 = s; } } ok (en24 < 0.5, "amplificador de linea: %.2f %% con %+.1f dBu de salida", en24, s24); ok (en28 > 4, "y arriba del techo se rompe de verdad: %.1f %% con %+.1f dBu", en28, s28); }

    std::printf ("\n== la celula\n");
    { Aparato e (3.75, 10); const auto t = tono (e, 1000, -10, 3); ok (t.gr > 0.6 && t.gr < 1.6, "umbral con REDUCCION en 10: %.2f dB con -10 dBu", t.gr); Aparato q (3.75, 0); ok (tono (q, 1000, 20).gr < 0.01, "con REDUCCION en 0 no comprime nada"); }
    for (int l = 0; l < 2; ++l) { double s[5] {}, gr = 0; int k = 0; for (double d : { -20., 0., 5., 10., 15. }) { Aparato e (3.75, 10, l == 1); const auto t = tono (e, 1000, d, 3); s[k++] = d + t.db; gr = t.gr; } const double r1 = 5 / (s[2] - s[1]), r2 = 10 / std::max (0.01, s[4] - s[2]); if (l == 0) ok (r1 > 2.4 && r1 < 4 && r2 > 2.4 && r2 < 4, "COMP: %.1f:1 y %.1f:1 mas arriba (%.0f dB de reduccion)", r1, r2, gr); else ok (r2 > 20 && s[4] > s[1] - 0.6, "LIMIT: %.1f:1 al principio y %.0f:1 en lo hondo (%.0f dB de reduccion)", r1, r2, gr); }
    { Aparato e (3.75, 10, true); const auto t = tono (e, 1000, 20, 3); ok (t.gr > 26 && t.gr < 40, "reduccion maxima: %.0f dB", t.gr); }
    { const auto f = escalon (8, 16, 2), s = escalon (5, 10, 2), g = escalon (6, 12, 0.03), l = escalon (6, 12, 20); ok (f.a50 < 1.5, "pico fuerte: la mitad de %.0f dB en %.2f ms", f.gr, f.a50); ok (s.a90 > 30 && s.a90 < 160, "senal normal: %.1f dB, el 90 %% en %.0f ms", s.gr, s.a90);
      ok (g.s50 > 35 && g.s50 < 85, "despues de un golpe corto suelta la mitad en %.0f ms", g.s50); ok (l.s50 > g.s50 * 1.8, "despues de 20 s comprimiendo tarda mas: %.0f ms", l.s50); ok (l.s90 > g.s90 * 3, "y la cola se alarga: 90 %% en %.1f s contra %.2f s", l.s90 / 1000, g.s90 / 1000); ok (l.a5s > 0.2 && l.a5s < 1.5, "a los 5 s aun recuerda %.2f dB", l.a5s); }
    { double red = 0; for (double lo = 0, hi = 10; hi - lo > 0.01;) { red = 0.5 * (lo + hi); Aparato e (3.75, red); (tono (e, 50, 14, 2, 0.05).gr < 15 ? lo : hi) = red; } Aparato e (3.75, red), q (3.75, red); const auto t = tono (e, 50, 14, 3, 0.4), u = tono (q, 1000, 14, 3); ok (t.thd < 0.9, "50 Hz con %.0f dB de reduccion: %.2f %%", t.gr, t.thd); ok (u.thd > 0.05 && u.thd < 0.4 && u.h2 > 0.04 && u.h3 > 0.04, "1 kHz igual: %.2f %%, con 2do (%.2f) y 3er armonico (%.2f)", u.thd, u.h2, u.h3); }
    { double g[3][3]; int i = 0; for (double enf : { 0., 5., 10. }) { int j = 0; for (double hz : { 100., 1000., 15000. }) { Aparato e (3.75, 5.8, false, enf); g[i][j++] = tono (e, hz, 10, 2).gr; } ++i; } ok (g[0][2] < g[0][1] && g[0][2] > g[0][1] * 0.5, "plano: los agudos comprimen algo menos (%.1f dB en 1 kHz, %.1f en 15 kHz)", g[0][1], g[0][2]); ok (g[2][2] - g[2][1] > 6 && std::abs (g[2][0] - g[0][0]) < 0.3, "ENFASIS al tope: %.1f dB en 15 kHz contra %.1f en 1 kHz, y los graves igual", g[2][2], g[2][1]); }
    { Aparato a (3.75, 6), b (3.75, 6, false, 0, 200); const double x = tono (a, 55, 10, 2).gr, y = tono (b, 55, 10, 2).gr; ok (y < x * 0.35, "GRAVES S/C en 200 Hz: un 808 en 55 Hz baja %.1f dB en vez de %.1f", y, x); Aparato c (3.75, 6, false, 0, 200); ok (std::abs (tono (c, 2000, 10, 2).gr - x) < 0.6, "y las voces comprimen lo mismo"); }
    { Aparato a (3, 6), b (6, 6); const double x = tono (a, 1000, 10, 2).gr, y = tono (b, 1000, 10, 2).gr; ok (std::abs (x - y) < 1e-3, "mover GANANCIA no cambia la compresion (%.3f y %.3f dB)", x, y); }
    { auto lado = [] (bool enl) { Aparato e (3.75, 7); e.a.enlace = enl; e.n.pon (e.a, true); t3a::V2 m (0.0); for (int i = 0; i < (int) (2 * FS); ++i) { t3a::V2 x (vp (12) * std::sin (2 * PI * 1000 * i / FS), vp (-20) * std::sin (2 * PI * 700 * i / FS)); e.n.procesa (&x, 1); m = e.n.reduccionDb(); } return m; }; const auto c = lado (true), d = lado (false); ok (std::abs (c.l() - c.r()) < 0.05 && c.l() > 3, "ENLACE: los dos canales bajan igual (%.1f y %.1f dB)", c.l(), c.r()); ok (d.r() < 0.05 && d.l() > c.l(), "DUAL: cada uno a lo suyo (%.1f y %.1f dB)", d.l(), d.r()); }
}

// ================================================================== el plugin
static juce::AudioBuffer<float> corre (Top3AProcessor& p, const juce::AudioBuffer<float>& x, double fs, int bloque = 512, bool prepara = true)
{
    juce::AudioBuffer<float> y (x); if (prepara) { p.setPlayConfigDetails (x.getNumChannels(), x.getNumChannels(), fs, bloque); p.prepareToPlay (fs, bloque); } juce::MidiBuffer m; for (int i = 0; i < y.getNumSamples(); i += bloque) { juce::AudioBuffer<float> t (y.getArrayOfWritePointers(), y.getNumChannels(), i, std::min (bloque, y.getNumSamples() - i)); p.processBlock (t, m); } return y;
}
static juce::AudioBuffer<float> seno (double fs, double hz, double dbfs, double seg, int canales = 2) { const int n = (int) (fs * seg); juce::AudioBuffer<float> b (canales, n); for (int i = 0; i < n; ++i) for (int c = 0; c < canales; ++c) b.setSample (c, i, (float) (std::pow (10.0, dbfs / 20) * std::sin (2 * PI * hz * i / fs))); return b; }
// frase cantada sintetica: vocales con vibrato, consonantes de ruido y silabas de fuerza distinta
static juce::AudioBuffer<float> voz (double fs, double seg, float lufs)
{
    const int n = (int) (fs * seg); juce::AudioBuffer<float> b (2, n); juce::Random r (9); double fase = 0, z1[3] {}, z2[3] {}; static const double F[4][3] { { 700, 1200, 2600 }, { 400, 1900, 2600 }, { 320, 800, 2500 }, { 550, 950, 2500 } }, nota[8] { 196, 220, 233, 262, 233, 220, 196, 175 }, fuerza[8] { 0.35, 1.0, 0.5, 0.9, 0.3, 0.7, 1.0, 0.25 };
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs, u = std::fmod (t, 0.34); const int s = (int) (t / 0.34) % 8; const double f0 = nota[s] * (1 + 0.012 * std::sin (2 * PI * 5.5 * t)), env = fuerza[s] * std::min (1.0, u / 0.02) * std::exp (-std::max (0.0, u - 0.20) * 22); fase += f0 / fs; fase -= std::floor (fase); double x = (fase < 0.4 ? 1 - std::cos (PI * fase / 0.4) : (fase < 0.55 ? 2 * std::cos (PI * 0.5 * (fase - 0.4) / 0.15) : 0)) - 0.62 + 0.03 * (r.nextDouble() * 2 - 1), y = 0; const auto& v = F[s % 4];
        for (int k = 0; k < 3; ++k) { const double bw = 70 + 40 * k, R = std::exp (-PI * bw / fs), q = 2 * R * std::cos (2 * PI * v[k] / fs), o = (1 - R) * x * 6 + q * z1[k] - R * R * z2[k]; z2[k] = z1[k]; z1[k] = o; y += o * (k == 0 ? 1.0 : 0.6); } y = y * env + (u < 0.045 ? 0.10 * fuerza[s] * (r.nextDouble() * 2 - 1) : 0); b.setSample (0, i, (float) y); b.setSample (1, i, (float) y);
    }
    t3a::Sonoridad m; m.prepara (fs); for (int i = 0; i < n; ++i) { const double e = m.energia (t3a::V2 (b.getSample (0, i))); m.suma (e, e > 2e-6); } m.publica(); b.applyGain ((float) std::pow (10.0, (lufs - m.lufs.load()) / 20.0)); return b;
}
static double sonoridad (const juce::AudioBuffer<float>& b, double fs, int desde) { double e = 0; t3a::Sonoridad m; m.prepara (fs); long c = 0; for (int i = 0; i < b.getNumSamples(); ++i) { const double q = m.energia (t3a::V2 (b.getSample (0, i), b.getSample (b.getNumChannels() - 1, i))); if (i >= desde) { e += q; ++c; } } return -0.691 + 10 * std::log10 (std::max (1e-12, e / (double) c)); }
static bool finito (const juce::AudioBuffer<float>& b) { for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false; return true; }

static void plugin()
{
    std::printf ("\n== el plugin en un anfitrion\n");
    { Top3AProcessor p; p.setParam ("power", 0); const auto x = voz (48000, 2, -18); const auto y = corre (p, x, 48000); const int L = p.getLatencySamples(); double e = 0; for (int i = L; i < x.getNumSamples(); ++i) e = std::max (e, (double) std::abs (y.getSample (0, i) - x.getSample (0, i - L))); ok (e == 0, "POWER en OFF deja pasar la pista intacta (latencia %d)", L); p.setParam ("power", 1); p.setParam ("mix", 0); const auto z = corre (p, x, 48000); e = 0; for (int i = L; i < x.getNumSamples(); ++i) e = std::max (e, (double) std::abs (z.getSample (0, i) - x.getSample (0, i - L))); ok (e < 1e-6, "MEZCLA en 0 tambien (error %.1e)", e); }
    { Top3AProcessor p; p.setParam ("peak", 0); p.setParam ("gain", 3.75f); p.setParam ("mix", 50); const auto x = seno (48000, 1000, -20, 1); const auto y = corre (p, x, 48000); double a = 0, b = 0; for (int i = 24000; i < 48000; ++i) { a += (double) x.getSample (0, i) * x.getSample (0, i); b += (double) y.getSample (0, i) * y.getSample (0, i); } ok (std::abs (10 * std::log10 (b / a)) < 0.05, "a media mezcla las dos senales van en fase (%.3f dB)", 10 * std::log10 (b / a)); }
    { double g[6]; int k = 0; for (double fs : { 44100., 48000., 88200., 96000., 176400., 192000. }) { Top3AProcessor p; p.setParam ("peak", 6); const auto x = seno (fs, 1000, -8, 1.5); corre (p, x, fs); g[k++] = p.grDb.load(); } double lo = 1e9, hi = 0; for (double v : g) { lo = std::min (lo, v); hi = std::max (hi, v); } ok (hi - lo < 0.15 && lo > 3, "comprime igual de 44.1 a 192 kHz (%.2f a %.2f dB)", lo, hi); }
    { const auto x = voz (48000, 2, -16); Top3AProcessor a, b; a.setParam ("peak", 6); b.setParam ("peak", 6); const auto y = corre (a, x, 48000, 512); b.setPlayConfigDetails (2, 2, 48000, 512); b.prepareToPlay (48000, 512); juce::AudioBuffer<float> z (x); juce::MidiBuffer m; juce::Random r (3); for (int i = 0; i < z.getNumSamples();) { const int n = std::min (1 + r.nextInt (700), z.getNumSamples() - i); juce::AudioBuffer<float> t (z.getArrayOfWritePointers(), 2, i, n); b.processBlock (t, m); i += n; } double e = 0; for (int i = 0; i < x.getNumSamples(); ++i) e = std::max (e, (double) std::abs (y.getSample (0, i) - z.getSample (0, i))); ok (e < 1e-6, "da igual el tamano del bloque, incluso mas grande de lo avisado (%.1e)", e); }
    { Top3AProcessor p; p.setParam ("peak", 6); const auto x = seno (48000, 1000, -8, 1.5, 1); const auto y = corre (p, x, 48000); ok (finito (y) && p.grDb.load() > 3, "en mono funciona (%.1f dB)", (double) p.grDb.load()); }
    { Top3AProcessor p; p.setParam ("peak", 7); auto x = voz (48000, 1, -10); x.setSample (0, 20000, std::numeric_limits<float>::quiet_NaN()); x.setSample (1, 21000, 1.0e20f); const auto y = corre (p, x, 48000); const auto z = corre (p, voz (48000, 2, -16), 48000, 512, false); ok (finito (y) && finito (z) && z.getMagnitude (48000, 48000) > 0.05f, "una muestra rota no lo deja mudo"); }
    { // aliasing: un tono de 15 kHz a fondo no puede devolver silbidos abajo
      Top3AProcessor p; p.setParam ("peak", 6); p.setParam ("gain", 5.5f); const double hz = 15000.0 / 48000 * 48000; const auto x = seno (48000, hz, -10, 3); const auto y = corre (p, x, 48000); const int N = 48000, o = 90000; double peor = 0, f0 = 0; auto en = [&] (double f) { cd s = 0; for (int i = 0; i < N; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * PI * i / N); s += (double) y.getSample (0, o + i) * w * std::polar (1.0, -2 * PI * f * i / 48000); } return std::abs (s); }; f0 = en (hz); for (double f : { 3000., 6000., 9000., 12000., 18000., 21000., 1000., 2000., 4500., 7500. }) peor = std::max (peor, en (f)); ok (dB (peor / f0) < -90, "aliasing por debajo de %.0f dB", dB (peor / f0)); }
    { Top3AProcessor p; p.setParam ("peak", 6.5f); const auto x = voz (48000, 10, -18); const auto t0 = std::chrono::steady_clock::now(); corre (p, x, 48000); const double c = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() * 10; ok (c < 25, "gasta %.1f %% de un nucleo en estereo a 48 kHz", c); }

    std::printf ("\n== presets, comparar y guardar\n");
    const auto v18 = voz (48000, 6, -18), v30 = voz (48000, 6, -30);
    { double a = 0, b = 0; for (int k = 0; k < 2; ++k) { Top3AProcessor p; corre (p, k ? v30 : v18, 48000); const auto l = p.listaPresets(); int q = 0; for (size_t i = 0; i < l.size(); ++i) if (l[i].nombre == "Voz rap al frente") q = (int) i; const bool aj = p.carga (l[(size_t) q]); double m = 0; int c = 0; juce::MidiBuffer mm; auto z = k ? v30 : v18; for (int i = 0; i + 512 <= z.getNumSamples(); i += 512) { juce::AudioBuffer<float> t (z.getArrayOfWritePointers(), 2, i, 512); p.processBlock (t, mm); if (i > 96000) { m += p.grDb.load(); ++c; } } (k ? b : a) = m / c; if (k) ok (aj, "avisa que se acomodo a la pista"); } ok (std::abs (a - b) < 0.8 && a > 2, "un preset comprime lo mismo una voz a -18 que a -30 LUFS (%.1f y %.1f dB)", a, b); }
    { Top3AProcessor p; p.setParam ("peak", 7); p.setParam ("gain", 3); corre (p, v18, 48000); float d = 0; const auto r = p.compensa (d); const auto y = corre (p, v18, 48000); const double a = sonoridad (v18, 48000, 96000), b = sonoridad (y, 48000, 96000); ok (r == Top3AProcessor::Compensa::hecho && std::abs (a - b) < 0.4, "COMPENSAR subio %.1f dB: entra a %.1f y sale a %.1f LUFS", d, a, b); p.deshace (false); ok (std::abs (p.param ("gain") - 3) < 0.01, "y se puede deshacer"); { Top3AProcessor w; w.setParam ("peak", 0); w.setParam ("gain", 3.75f); corre (w, v18, 48000); w.setParam ("peak", 7); corre (w, v18, 48000, 512, false); float c = 0; w.compensa (c); const auto z = corre (w, v18, 48000, 512, false); const double q1 = sonoridad (v18, 48000, 48000), q2 = sonoridad (z, 48000, 48000); ok (std::abs (q1 - q2) < 0.5, "mide con los controles como estan ahora: entra a %.1f y sale a %.1f", q1, q2); } Top3AProcessor q; float e = 0; ok (q.compensa (e) == Top3AProcessor::Compensa::sinSenal, "sin musica no toca nada"); }
    { int malos = 0; String peores; for (int k = 0; k < (int) t3a::presetsFabrica().size(); ++k) { Top3AProcessor p; p.setCurrentProgram (k); const auto y = corre (p, v18, 48000); const double d = sonoridad (y, 48000, 96000) - sonoridad (v18, 48000, 96000); if (! finito (y) || std::abs (d) > 9) { ++malos; peores << p.getProgramName (k) << " " << String (d, 1) << "; "; } } ok (malos == 0, "los %d presets suenan a un volumen razonable %s", (int) t3a::presetsFabrica().size(), peores.toRawUTF8()); }
    { Top3AProcessor p; p.setParam ("peak", 6); p.copiaAB(); p.eligeAB (true); p.setParam ("peak", 2); p.eligeAB (false); const float a = p.param ("peak"); p.eligeAB (true); ok (std::abs (a - 6) < 0.01 && std::abs (p.param ("peak") - 2) < 0.01, "A y B guardan cada uno lo suyo"); juce::MemoryBlock mb; p.getStateInformation (mb); Top3AProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); q.eligeAB (false); ok (std::abs (q.param ("peak") - 6) < 0.01, "y se guardan los dos en el proyecto"); }
    { Top3AProcessor p; p.setParam ("peak", 3); p.recuerda(); p.setParam ("peak", 5); p.recuerda(); p.setParam ("peak", 8); p.deshace (false); const float a = p.param ("peak"); p.deshace (false); const float b = p.param ("peak"); p.deshace (true); ok (std::abs (a - 5) < 0.01 && std::abs (b - 3) < 0.01 && std::abs (p.param ("peak") - 5) < 0.01, "deshacer y rehacer varios pasos"); }
    { // un proyecto hecho con la version 1: mismos nombres de parametro, sin calibre
      struct C { float red; double dbfs, viejo; }; double peor = 0; for (C c : { C { 5, -14, 4.63 }, C { 8, -8, 11.38 }, C { 6, -12, 6.82 } }) { juce::ValueTree t ("Top3A"); auto pon = [&t] (const char* id, double v) { juce::ValueTree q ("PARAM"); q.setProperty ("id", id, nullptr); q.setProperty ("value", v, nullptr); t.appendChild (q, nullptr); }; pon ("gain", 4); pon ("peak", c.red); pon ("mode", 0); pon ("emph", 0); pon ("mix", 100); pon ("meter", 0); pon ("power", 1); t.setProperty ("program", 0, nullptr); juce::MemoryBlock mb; if (auto x = t.createXml()) juce::AudioProcessor::copyXmlToBinary (*x, mb); Top3AProcessor p; p.setStateInformation (mb.getData(), (int) mb.getSize()); corre (p, seno (48000, 1000, c.dbfs, 3), 48000); std::printf ("      perilla %.0f: antes %.1f dB, ahora %.1f\n", (double) c.red, c.viejo, (double) p.grDb.load()); peor = std::max (peor, std::abs ((double) p.grDb.load() - c.viejo)); if (c.red == 5) ok (Top3AProcessor::calDb ((int) p.param ("cal")) == -20 && std::abs (p.param ("gain") - 4) < 0.01, "un proyecto viejo abre con su calibre de entonces"); } ok (peor < 1.3, "y sigue comprimiendo casi lo mismo (diferencia de %.1f dB como mucho)", peor); }
    { Top3AProcessor p; for (auto* q : p.getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q)) r->setValueNotifyingHost (r->convertTo0to1 (r->convertFrom0to1 (0.63f))); juce::MemoryBlock mb; p.getStateInformation (mb); Top3AProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); bool igual = true; for (int i = 0; i < p.getParameters().size(); ++i) igual = igual && std::abs (p.getParameters()[i]->getValue() - q.getParameters()[i]->getValue()) < 1e-4f; ok (igual, "guardar y abrir deja los %d controles donde estaban", p.getParameters().size()); }
}

#if ! T3A_SIN_VENTANA
#include "Top3AEditor.h"
// ------------------------------------------------------------------ la ventana
static void suena (Top3AProcessor& p, double seg, float lufs = -18) { static std::map<int, juce::AudioBuffer<float>> xs; auto& x = xs[(int) lufs]; if (x.getNumSamples() == 0) x = voz (48000, 8.16, lufs); static int pos = 0; juce::MidiBuffer m; juce::AudioBuffer<float> t (2, 512); for (int k = 0; k < std::max (1, (int) (seg * 48000 / 512)); ++k) { if (pos + 512 > x.getNumSamples()) pos = 0; for (int c = 0; c < 2; ++c) t.copyFrom (c, 0, x, c, pos, 512); pos += 512; p.processBlock (t, m); } }
static bool guardaFoto (juce::Component& c, const juce::File& f, float esc) { const auto im = c.createComponentSnapshot (c.getLocalBounds(), true, esc); f.deleteFile(); juce::FileOutputStream o (f); return o.openedOk() && juce::PNGImageFormat().writeImageToStream (im, o); }
// ---- un raton de mentira: mismas llamadas que haria el sistema
static juce::MouseEvent raton (juce::Component& c, juce::Point<float> p, juce::Point<float> baja, int clics, bool movio, int mods = juce::ModifierKeys::leftButtonModifier) { const auto t = juce::Time::getCurrentTime(); return { juce::Desktop::getInstance().getMainMouseSource(), p, juce::ModifierKeys (mods), juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, &c, &c, t, baja, t, clics, movio }; }
static void clic (juce::Component& v, float x, float y, int clics = 1) { auto* c = v.getComponentAt (juce::Point<float> (x, y).toInt()); if (c == nullptr) return; juce::Component::SafePointer<juce::Component> s (c); const auto q = c->getLocalPoint (&v, juce::Point<float> (x, y)); c->mouseMove (raton (*c, q, q, 0, false, 0)); if (clics == 0) return; if (s) c->mouseDown (raton (*c, q, q, clics, false)); if (s && clics == 2) c->mouseDoubleClick (raton (*c, q, q, clics, false)); if (s) c->mouseUp (raton (*c, q, q, clics, false)); }
static void arrastra (juce::Component& v, juce::Point<float> a, juce::Point<float> b, int pasos = 12) { auto* c = v.getComponentAt (a.toInt()); if (c == nullptr) return; const auto q = c->getLocalPoint (&v, a); c->mouseMove (raton (*c, q, q, 0, false, 0)); c->mouseDown (raton (*c, q, q, 1, false)); for (int i = 1; i <= pasos; ++i) c->mouseDrag (raton (*c, c->getLocalPoint (&v, a + (b - a) * ((float) i / (float) pasos)), q, 1, true)); c->mouseUp (raton (*c, c->getLocalPoint (&v, b), q, 1, true)); }
static void rueda (juce::Component& v, float x, float y, float d) { auto* c = v.getComponentAt (juce::Point<float> (x, y).toInt()); if (c == nullptr) return; const auto q = c->getLocalPoint (&v, juce::Point<float> (x, y)); juce::MouseWheelDetails w {}; w.deltaY = d; c->mouseWheelMove (raton (*c, q, q, 0, false, 0), w); }

static void ventana()
{
    std::printf ("\n== la ventana, con un raton de mentira\n");
    Top3AProcessor p; p.uiScale = 1.0f; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); std::unique_ptr<Top3AEditor> ed (dynamic_cast<Top3AEditor*> (p.createEditor())); ed->setVisible (true); auto& v = *ed; ok (v.getWidth() == 1040 && v.getHeight() == 452, "mide %d x %d al 100 %%", v.getWidth(), v.getHeight());
    int cuantas = 0, mudas = 0; const float by = Top3AEditor::altoBarra; const auto& F = Arte::panel ("frente");
    for (int i = 0; i < F.n; ++i)
    {
        const auto& it = F.items[i]; if (it.q != arte::qPerilla && it.q != arte::qPalanca) continue; ++cuantas; const char* id = Top3AEditor::ids[it.p]; const float a = p.param (id);
        if (it.q == arte::qPerilla) { arrastra (v, { it.x, by + it.y }, { it.x, by + it.y - 60 }); const float b = p.param (id); arrastra (v, { it.x, by + it.y }, { it.x, by + it.y + 100 }); const float c = p.param (id); if (! (c < b)) { ++mudas; std::printf ("      %s no responde (%.2f %.2f %.2f)\n", id, a, b, c); } clic (v, it.x, by + it.y, 2); if (std::abs (p.param (id) - p.apvts.getParameter (id)->convertFrom0to1 (p.apvts.getParameter (id)->getDefaultValue())) > 0.02f) { ++mudas; std::printf ("      %s: el doble clic no vuelve a fabrica\n", id); } }
        else { clic (v, it.x, by + it.y); const float b = p.param (id); clic (v, it.x, by + it.y); if (b == a || p.param (id) != a) { ++mudas; std::printf ("      %s no cambia\n", id); } }
    }
    ok (cuantas == 9 && mudas == 0, "los %d controles del frente responden al raton", cuantas);
    { const float a = p.param ("peak"); rueda (v, 826, by + 136, 0.3f); ok (p.param ("peak") > a, "la rueda tambien mueve las perillas"); clic (v, 30, 26); ok (true, "deshacer desde la barra no rompe nada"); }
    { p.setParam ("peak", 4); clic (v, 934, by + 306); ok (p.param ("power") < 0.5f, "la palanca POWER lo apaga"); clic (v, 934, by + 306); ok (p.param ("power") > 0.5f, "y lo enciende"); }
    { const String n0 = p.presetActual; clic (v, 404, 34); const String n1 = p.presetActual; clic (v, 404, 18); ok (n1 != n0 && p.presetActual == n0, "las flechas pasan de preset (%s)", n1.toRawUTF8()); clic (v, 612, 26); const bool b = p.enB; clic (v, 536, 26); ok (b && ! p.enB, "las teclas A y B"); }
    { p.setParam ("peak", 7); p.setParam ("gain", 3); clic (v, 850, 26); const bool espera = p.param ("gain") == 3.0f; for (int k = 0; k < 120; ++k) { suena (p, 0.033); v.fotoFija (1); } const float a = p.param ("gain"); ok (espera && a > 4, "COMPENSAR espera a que suene algo y sube GANANCIA de 3.0 a %.1f", a); }
    { // la aguja y la luz siguen a la musica
      p.setParam ("peak", 6); auto foto = [&] { return v.createComponentSnapshot (v.getLocalBounds(), true, 1.0f); }; juce::MidiBuffer m; for (int k = 0; k < 90; ++k) { juce::AudioBuffer<float> z (2, 1600); z.clear(); p.processBlock (z, m); v.fotoFija (1); } const auto q = foto(); const auto x = seno (48000, 500, -8, 1.2); for (int k = 0; k < 36; ++k) { juce::AudioBuffer<float> t (2, 1600); for (int c = 0; c < 2; ++c) t.copyFrom (c, 0, x, c, k * 1600, 1600); p.processBlock (t, m); v.fotoFija (1); } const auto w = foto();
      auto cambia = [&] (juce::Rectangle<int> r) { double s = 0; for (int y = r.getY(); y < r.getBottom(); ++y) for (int i = r.getX(); i < r.getRight(); ++i) { const auto a = q.getPixelAt (i, y), b = w.getPixelAt (i, y); s += std::abs (a.getRed() - b.getRed()) + std::abs (a.getGreen() - b.getGreen()) + std::abs (a.getBlue() - b.getBlue()); } return s / (r.getWidth() * r.getHeight() * 3); }; const double ag = cambia ({ 380, (int) by + 60, 280, 100 }), luz = cambia ({ 484, (int) by + 270, 72, 72 }), chapa = cambia ({ 100, (int) by + 370, 200, 20 }); ok (ag > 1.0, "la aguja se mueve con la compresion"); ok (luz > 12, "el ojo se enciende (%.0f niveles de brillo)", luz); ok (chapa < 0.5, "y lo demas se queda quieto"); }
    { clic (v, 214, by + 136, 0); v.fotoFija (40); const auto im = v.createComponentSnapshot (v.getLocalBounds(), true, 1.0f); bool hay = false; for (auto* c : v.getChildren()) hay = hay || (c->isVisible() && ! dynamic_cast<PanelFoto*> (c) && c->getHeight() > 50); ok (hay, "al dejar el raton encima sale la explicacion"); clic (v, 520, by + 380, 0); v.fotoFija (1); hay = false; for (auto* c : v.getChildren()) hay = hay || (c->isVisible() && ! dynamic_cast<PanelFoto*> (c)); ok (! hay, "y se quita al salir"); }
    { p.uiScale = 1.5f; v.tamano(); const bool g = v.getWidth() == 1560; p.uiScale = 0.75f; v.tamano(); ok (g && v.getWidth() == 780, "cambia de tamano (150 %% y 75 %%)"); p.uiScale = 1.0f; v.tamano(); }
    { auto pinta = [&] { const auto t0 = std::chrono::steady_clock::now(); const auto im = v.createComponentSnapshot (v.getLocalBounds(), true, 1.0f); return std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count(); }; const double t1 = pinta(); double t2 = 1e9; for (int k = 0; k < 5; ++k) t2 = std::min (t2, pinta()); std::printf ("      pintar entera: %.0f ms la primera vez, %.1f ms despues\n", t1, t2); ok (t2 < 90, "repintar toda la ventana cuesta %.1f ms", t2); }
    ed.reset(); ok (true, "se cierra sin quejas");
}
static int foto (int argc, char** argv)      // --foto archivo preset escala [on 0/1] [silencio 0/1]
{
    const juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : "ventana.png"); const int n = argc > 3 ? String (argv[3]).getIntValue() : 0; const float esc = argc > 4 ? String (argv[4]).getFloatValue() : 1.0f;
    Top3AProcessor p; p.uiScale = 1.0f; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); const auto l = p.listaPresets(); p.carga (l[(size_t) juce::jlimit (0, (int) l.size() - 1, n)]); if (argc > 5 && argv[5][0] == '0') p.setParam ("power", 0); const bool calla = argc > 6 && argv[6][0] == '1';
    std::unique_ptr<Top3AEditor> ed (dynamic_cast<Top3AEditor*> (p.createEditor())); ed->setVisible (true); for (int k = 0; k < 75; ++k) { if (! calla) suena (p, 0.033); ed->fotoFija (1); } const bool b = guardaFoto (*ed, f, esc); std::printf ("%s %dx%d %s  GR %.1f\n", f.getFullPathName().toRawUTF8(), ed->getWidth(), ed->getHeight(), b ? "ok" : "FALLA", (double) p.grDb.load()); return b ? 0 : 1;
}
#endif
// --pasa entrada.f32 salida.f32 preset [parametro=valor ...] : estereo intercalado a 48 kHz, para escuchar
static int pasaArchivo (int argc, char** argv)
{
    if (argc < 5) return 1; juce::MemoryBlock mb; juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]).loadFileAsData (mb); const int n = (int) (mb.getSize() / 8); const auto* d = static_cast<const float*> (mb.getData()); juce::AudioBuffer<float> x (2, n); for (int i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) x.setSample (c, i, d[i * 2 + c]);
    Top3AProcessor p; p.setCurrentProgram (String (argv[4]).getIntValue()); for (int k = 5; k < argc; ++k) { const String a (argv[k]); p.setParam (a.upToFirstOccurrenceOf ("=", false, false), a.fromFirstOccurrenceOf ("=", false, false).getFloatValue()); } p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); const int lat = p.getLatencySamples(); juce::AudioBuffer<float> z (2, n + lat); z.clear(); for (int c = 0; c < 2; ++c) z.copyFrom (c, 0, x, c, 0, n);
    juce::MidiBuffer m; double s = 0, mx = 0; int q = 0; for (int i = 0; i < n + lat; i += 64) { juce::AudioBuffer<float> t (z.getArrayOfWritePointers(), 2, i, std::min (64, n + lat - i)); p.processBlock (t, m); const double g = p.grDb.load(); if (g > 0.3) { s += g; ++q; } mx = std::max (mx, g); }
    juce::MemoryOutputStream o; for (int i = lat; i < n + lat; ++i) for (int c = 0; c < 2; ++c) o.writeFloat (z.getSample (c, i)); juce::File::getCurrentWorkingDirectory().getChildFile (argv[3]).replaceWithData (o.getData(), o.getDataSize()); std::printf ("%-28s baja %.1f dB de media y %.1f como mucho; entra a %.1f y sale a %.1f LUFS\n", p.presetActual.toRawUTF8(), q ? s / q : 0.0, mx, sonoridad (x, 48000, 0), sonoridad (z, 48000, 0)); return 0;
}
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
   #if ! T3A_SIN_VENTANA
    if (argc > 1 && String (argv[1]) == "--foto") return foto (argc, argv);
    if (argc > 1 && String (argv[1]) == "--ventana") { ventana(); std::printf ("\n%d pruebas, %d fallos\n", hechas, fallos); return fallos == 0 ? 0 : 1; }
   #endif
    if (argc > 1 && String (argv[1]) == "--pasa") return pasaArchivo (argc, argv);
    aparato(); plugin();
   #if ! T3A_SIN_VENTANA
    ventana();
   #endif
    std::printf ("\n%d pruebas, %d fallos\n", hechas, fallos); return fallos == 0 ? 0 : 1;
}
