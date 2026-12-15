// Pruebas de Top Orbit: transparencia, suma plana de las bandas, ancho (mono y doble), expansor de mono
// compatible con mono, Gravedad, solo, encendido, escudo de fase, giro, paneo, recuperar lados, medidores por
// banda, presets, estado e interfaz. Modo --snapshot <png> [modo radar] [ancho de ventana].
#include "TopOrbitProcessor.h"
#include "TopOrbitEditor.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-52s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static void setP (TopOrbitProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static const double SR = 48000.0;
using Vec = std::vector<float>;
struct St { Vec l, r; };
static constexpr double twoPi = juce::MathConstants<double>::twoPi;

static std::unique_ptr<TopOrbitProcessor> make (std::initializer_list<std::pair<const char*, float>> v)
{
    auto p = std::make_unique<TopOrbitProcessor>();
    for (auto& [id, val] : v) setP (*p, id, val);
    p->setPlayConfigDetails (2, 2, SR, 512);
    p->prepareToPlay (SR, 512);
    return p;
}
static St run (TopOrbitProcessor& p, const St& x)
{
    St y { Vec (x.l.size()), Vec (x.l.size()) };
    juce::AudioBuffer<float> b (2, 512);
    for (size_t pos = 0; pos < x.l.size(); pos += 512)
    {
        const int n = (int) std::min<size_t> (512, x.l.size() - pos);
        b.setSize (2, n, false, false, true);
        for (int i = 0; i < n; ++i) { b.setSample (0, i, x.l[pos + (size_t) i]); b.setSample (1, i, x.r[pos + (size_t) i]); }
        juce::MidiBuffer m; p.processBlock (b, m);
        for (int i = 0; i < n; ++i) { y.l[pos + (size_t) i] = b.getSample (0, i); y.r[pos + (size_t) i] = b.getSample (1, i); }
    }
    return y;
}
static Vec sine (double f, double db, double sec)
{
    Vec x ((size_t) (sec * SR)); const double a = std::pow (10.0, db / 20.0);
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (a * std::sin (twoPi * f * (double) i / SR));
    return x;
}
static Vec noise (double db, double sec, int seed)
{
    juce::Random r (seed); Vec x ((size_t) (sec * SR)); const double a = std::pow (10.0, db / 20.0);
    for (auto& v : x) v = (float) (a * (r.nextFloat() * 2.0f - 1.0f));
    return x;
}
static double tone (const Vec& x, double f, double from = 0.5, double len = 0.4)
{
    const int i0 = (int) (from * SR), n = (int) (len * SR); double re = 0, im = 0, ws = 0;
    for (int i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (twoPi * i / (n - 1)); ws += w;
        re += x[(size_t) (i0 + i)] * w * std::cos (twoPi * f * (i0 + i) / SR); im += x[(size_t) (i0 + i)] * w * std::sin (twoPi * f * (i0 + i) / SR);
    }
    return 2.0 * std::sqrt (re * re + im * im) / ws;
}
static double db (double v) { return 20.0 * std::log10 (v + 1e-15); }
static double maxDiff (const Vec& a, const Vec& b, double from = 0.0)
{ double m = 0; for (size_t i = (size_t) (from * SR); i < a.size(); ++i) m = std::max (m, (double) std::abs (a[i] - b[i])); return m; }
static double corr (const Vec& a, const Vec& b, double from = 0.3)
{
    double ab = 0, aa = 0, bb = 0;
    for (size_t i = (size_t) (from * SR); i < a.size(); ++i) { ab += (double) a[i] * b[i]; aa += (double) a[i] * a[i]; bb += (double) b[i] * b[i]; }
    return ab / std::sqrt (aa * bb + 1e-30);
}

static int snapshot (const char* path, int mode, int widthPx)
{
    auto p = make ({ { "bands", 2 }, { "x1", 180 }, { "x2", 2500 }, { "w1", -100 }, { "w2", 20 }, { "w3", 60 }, { "stz", 1 }, { "stzamt", 45 }, { "gravity", 1 },
                     { "pan2", -15 }, { "rot3", 12 }, { "rec", 40 } });
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto* e = dynamic_cast<TopOrbitEditor*> (ed.get());
    e->setScopeMode (mode);
    St x { noise (-14, 1.5, 3), noise (-14, 1.5, 3) };
    const auto s2 = noise (-22, 1.5, 9);
    const auto t = sine (110, -10, 1.5);
    for (size_t i = 0; i < x.l.size(); ++i) { x.l[i] += s2[i] + t[i]; x.r[i] += -0.6f * s2[i] + t[i]; }
    juce::AudioBuffer<float> b (2, 512);
    for (size_t pos = 0; pos + 512 <= x.l.size(); pos += 512)
    {
        for (int i = 0; i < 512; ++i) { b.setSample (0, i, x.l[pos + (size_t) i]); b.setSample (1, i, x.r[pos + (size_t) i]); }
        juce::MidiBuffer m; p->processBlock (b, m); e->tickNow();
    }
    const int wpx = widthPx > 0 ? widthPx : TopOrbitEditor::baseW;
    ed->setSize (wpx, wpx * TopOrbitEditor::baseH / TopOrbitEditor::baseW);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    {
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < 20; ++i) { e->tickNow(); ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); }
        std::printf ("cuadro de la interfaz: %.1f ms\n", (juce::Time::getMillisecondCounterHiRes() - t0) / 20.0);
    }
    juce::File f (path); f.deleteFile(); juce::FileOutputStream fo (f); juce::PNGImageFormat().writeImageToStream (img, fo);
    std::printf ("captura %s\n", path);
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc >= 3 && juce::String (argv[1]) == "--snapshot") return snapshot (argv[2], argc >= 4 ? juce::String (argv[3]).getIntValue() : 0, argc >= 5 ? juce::String (argv[4]).getIntValue() : 0);

    const St st { noise (-12, 1.0, 1), noise (-12, 1.0, 2) };

    // 1. Inicial = transparente (muestra por muestra)
    {
        auto p = make ({}); auto y = run (*p, st);
        const double d = std::max (maxDiff (y.l, st.l), maxDiff (y.r, st.r));
        report ("Inicial: sale igual que entra", d < 1.0e-6, juce::String::formatted ("dif max %.2e", d));
    }
    // 2. 4 bandas con ancho 0: la suma es plana y la imagen no cambia (tono solo en L se queda en L)
    {
        double worst = 0, leak = -200;
        for (double f : { 60.0, 180.0, 700.0, 1500.0, 4000.0, 7000.0, 12000.0 })
        {
            auto p = make ({ { "bands", 3 }, { "x1", 150 }, { "x2", 1500 }, { "x3", 7000 } });
            auto x = sine (f, -6, 1.0); St in { x, Vec (x.size(), 0.0f) };
            auto y = run (*p, in);
            worst = std::max (worst, std::abs (db (tone (y.l, f) / tone (in.l, f))));
            leak = std::max (leak, db (tone (y.r, f) / tone (in.l, f)));
        }
        report ("4 bandas en 0: suma plana", worst < 0.05, juce::String::formatted ("desvio max %.3f dB", worst));
        report ("4 bandas en 0: L no se cuela en R", leak < -80, juce::String::formatted ("fuga %.0f dB", leak));
    }
    // 3. Ancho -100 en todas = mono exacto
    {
        auto p = make ({ { "bands", 2 }, { "w1", -100 }, { "w2", -100 }, { "w3", -100 } });
        auto y = run (*p, st);
        report ("Ancho -100 en todo = mono (L = R)", maxDiff (y.l, y.r, 0.2) < 1.0e-4, juce::String::formatted ("dif L-R %.2e", maxDiff (y.l, y.r, 0.2)));
    }
    // 4. Ancho +100 = el doble de lados (tono solo en L: L x1.5, R = -0.5)
    {
        auto p = make ({ { "w1", 100 }, { "shield", 0 } });
        auto x = sine (1000, -12, 1.0); St in { x, Vec (x.size(), 0.0f) };
        auto y = run (*p, in);
        const double gl = tone (y.l, 1000) / tone (x, 1000), gr = tone (y.r, 1000) / tone (x, 1000);
        report ("Ancho +100 = lados al doble", std::abs (gl - 1.5) < 0.01 && std::abs (gr - 0.5) < 0.01, juce::String::formatted ("L x%.3f, R x%.3f", gl, gr));
    }
    // 5. Ancho por banda: en 3 bandas, +60 solo arriba abre los agudos y deja los graves igual
    {
        auto p = make ({ { "bands", 1 }, { "x1", 1000 }, { "w2", 60 }, { "shield", 0 } });
        St in { sine (100, -12, 1.0), Vec ((size_t) SR, 0.0f) };
        auto lo = run (*p, in);
        auto q = make ({ { "bands", 1 }, { "x1", 1000 }, { "w2", 60 }, { "shield", 0 } });
        St in2 { sine (8000, -12, 1.0), Vec ((size_t) SR, 0.0f) };
        auto hi = run (*q, in2);
        const double rl = db (tone (lo.r, 100) / tone (in.l, 100)), rh = tone (hi.r, 8000) / tone (in2.l, 8000);
        report ("Ancho por banda: solo cambian los agudos", rl < -35 && std::abs (rh - 0.3) < 0.02, juce::String::formatted ("graves en R %.0f dB, agudos R x%.3f", rl, rh));
    }
    // 6. Expansor de mono: abre una fuente mono y la suma en mono no cambia (Cometa y Nebulosa)
    for (int mode = 0; mode < 2; ++mode)
    {
        auto p = make ({ { "stz", 1 }, { "stzmode", (float) mode }, { "stzamt", 80 } });
        const auto m = noise (-12, 1.0, 5); St in { m, m };
        auto y = run (*p, in);
        double dsum = 0;
        for (size_t i = 0; i < m.size(); ++i) dsum = std::max (dsum, (double) std::abs (0.5f * (y.l[i] + y.r[i]) - m[i]));
        const double c = corr (y.l, y.r);
        report (mode == 0 ? "Cometa: abre el mono" : "Nebulosa: abre el mono", c < 0.75, juce::String::formatted ("correlacion %.2f", c));
        report (mode == 0 ? "Cometa: suma en mono intacta" : "Nebulosa: suma en mono intacta", dsum < 1.0e-5, juce::String::formatted ("dif %.2e", dsum));
    }
    // 7. Gravedad: los graves quedan en mono, los agudos no se tocan
    {
        auto p = make ({ { "gravity", 1 }, { "gravhz", 120 } });
        St in { sine (40, -12, 1.0), Vec ((size_t) SR, 0.0f) };
        auto y = run (*p, in);
        const double sep = db (tone (y.l, 40) - tone (y.r, 40) + 1e-12) - db (tone (in.l, 40));
        auto q = make ({ { "gravity", 1 }, { "gravhz", 120 } });
        St in2 { sine (3000, -12, 1.0), Vec ((size_t) SR, 0.0f) };
        auto z = run (*q, in2);
        const double keep = db (tone (z.r, 3000) / tone (in2.l, 3000));
        report ("Gravedad: 40 Hz queda casi mono", sep < -20, juce::String::formatted ("diferencia L-R %.0f dB", sep));
        report ("Gravedad: 3 kHz sigue en un lado", keep < -40, juce::String::formatted ("fuga a R %.0f dB", keep));
    }
    // 8. Solo de banda
    {
        auto p = make ({ { "bands", 1 }, { "x1", 1000 }, { "solo2", 1 } });
        auto x = sine (100, -12, 1.0); St in { x, x };
        auto y = run (*p, in);
        auto q = make ({ { "bands", 1 }, { "x1", 1000 }, { "solo2", 1 } });
        auto x2 = sine (6000, -12, 1.0); St in2 { x2, x2 };
        auto z = run (*q, in2);
        const double cut = db (tone (y.l, 100) / tone (x, 100)), pass = db (tone (z.l, 6000) / tone (x2, 6000));
        report ("Solo banda 2: graves fuera, agudos pasan", cut < -30 && std::abs (pass) < 0.2, juce::String::formatted ("100 Hz %.0f dB, 6 kHz %+.2f dB", cut, pass));
    }
    // 9. Banda apagada = sin cambios en esa banda
    {
        auto p = make ({ { "w1", -100 }, { "on1", 0 } });
        auto y = run (*p, st);
        report ("Banda apagada: no cambia nada", std::max (maxDiff (y.l, st.l), maxDiff (y.r, st.r)) < 1.0e-6, "");
    }
    // 10. Encendido apagado = transparente aunque todo este movido
    {
        auto p = make ({ { "bands", 3 }, { "w1", 80 }, { "stz", 1 }, { "gravity", 1 }, { "out", 6 }, { "power", 0 } });
        auto y = run (*p, st);
        report ("Apagado: sale igual que entra", std::max (maxDiff (y.l, st.l), maxDiff (y.r, st.r)) < 1.0e-6, "");
    }
    // 11. Salida
    {
        auto p = make ({ { "out", -6 } });
        auto x = sine (1000, -12, 1.0); auto y = run (*p, { x, x });
        const double g = db (tone (y.l, 1000) / tone (x, 1000));
        report ("Salida -6 dB", std::abs (g + 6.0) < 0.05, juce::String::formatted ("%+.2f dB", g));
    }
    // 12. Medidores: correlacion +1 en mono, negativa con L = -R
    {
        auto p = make ({}); auto m = noise (-12, 0.6, 4); run (*p, { m, m });
        const float c1 = p->correlation.load();
        Vec inv (m.size()); for (size_t i = 0; i < m.size(); ++i) inv[i] = -m[i];
        auto q = make ({}); run (*q, { m, inv });
        const float c2 = q->correlation.load();
        report ("Correlacion: mono +1, invertido -1", c1 > 0.99f && c2 < -0.99f, juce::String::formatted ("%+.2f / %+.2f", c1, c2));
    }
    // 13. Presets y estado
    {
        auto p = make ({});
        bool ok = true;
        for (int i = 0; i < p->getNumPrograms(); ++i)
        {
            p->setCurrentProgram (i);
            auto y = run (*p, st);
            for (size_t k = 0; k < y.l.size(); ++k) if (! std::isfinite (y.l[k]) || std::abs (y.l[k]) > 4.0f) { ok = false; break; }
        }
        report ("Presets cargan y suenan sin problemas", ok, juce::String (p->getNumPrograms()) + " presets");
        p->setCurrentProgram (3);
        juce::MemoryBlock mb; p->getStateInformation (mb);
        auto q = make ({}); q->setStateInformation (mb.getData(), (int) mb.getSize());
        const bool same = q->getCurrentProgram() == 3 && std::abs (q->apvts.getRawParameterValue ("w4")->load() - 25.0f) < 0.01f
                          && (int) q->apvts.getRawParameterValue ("bands")->load() == 3;
        report ("Estado se guarda y se recupera", same, juce::String::formatted ("prog %d w4 %.1f bandas %d", q->getCurrentProgram(), q->apvts.getRawParameterValue ("w4")->load(), (int) q->apvts.getRawParameterValue ("bands")->load()));
    }
    // 15. Escudo de fase: ruido estereo independiente (correlacion 0) con ancho +100
    {
        const St ind { noise (-12, 2.0, 21), noise (-12, 2.0, 22) };
        auto off = make ({ { "w1", 100 }, { "shield", 0 } }); auto a = run (*off, ind);
        auto on = make ({ { "w1", 100 }, { "shield", 1 } }); auto b = run (*on, ind);
        const double ca = corr (a.l, a.r, 0.5), cb = corr (b.l, b.r, 0.5);
        report ("Escudo apagado: +100 se va de fase", ca < -0.5, juce::String::formatted ("correlacion %+.2f", ca));
        report ("Escudo Proteger: no deja bajar de 0", cb > -0.03, juce::String::formatted ("correlacion %+.2f, quita %.0f %%", cb, 100.0f * on->shieldCut[0].load()));
        // material sano (correlacion alta): el escudo no frena el ancho
        Vec c = noise (-12, 2.0, 23), a1 = noise (-22, 2.0, 24), a2 = noise (-22, 2.0, 25);
        St healthy { Vec (c.size()), Vec (c.size()) };
        for (size_t i = 0; i < c.size(); ++i) { healthy.l[i] = c[i] + a1[i]; healthy.r[i] = c[i] + a2[i]; }
        auto h0 = make ({ { "w1", 100 }, { "shield", 0 } }); auto y0 = run (*h0, healthy);
        auto h1 = make ({ { "w1", 100 }, { "shield", 1 } }); auto y1 = run (*h1, healthy);
        const double d = std::max (maxDiff (y0.l, y1.l, 0.5), maxDiff (y0.r, y1.r, 0.5));
        report ("Escudo: con material sano no toca nada", d < 1.0e-4, juce::String::formatted ("dif %.1e, correlacion %+.2f", d, corr (y1.l, y1.r, 0.5)));
        // Corregir: lo que ya llega fuera de fase se cierra solo; Proteger lo deja igual
        Vec n = noise (-12, 2.0, 26), k = noise (-22, 2.0, 27);
        St bad { n, Vec (n.size()) };
        for (size_t i = 0; i < n.size(); ++i) bad.r[i] = -0.8f * n[i] + k[i];
        auto pr = make ({ { "shield", 1 } }); auto yp = run (*pr, bad);
        auto co = make ({ { "shield", 2 } }); auto yc = run (*co, bad);
        const double cp = corr (yp.l, yp.r, 1.0), cc = corr (yc.l, yc.r, 1.0);
        report ("Escudo Corregir: arregla lo que llega en contra", cp < -0.8 && cc > 0.0, juce::String::formatted ("Proteger %+.2f, Corregir %+.2f", cp, cc));
    }
    // 16. Giro: un tono al centro con giro +45 queda todo a la derecha (sin perder energia)
    {
        auto x = sine (1000, -12, 1.0);
        auto p = make ({ { "rot1", 45 } }); auto y = run (*p, { x, x });
        auto q = make ({ { "rot1", -45 } }); auto z = run (*q, { x, x });
        const double l = db (tone (y.l, 1000) / tone (x, 1000)), r = tone (y.r, 1000) / tone (x, 1000), zr = db (tone (z.r, 1000) / tone (x, 1000));
        report ("Giro +45: centro a la derecha, -45 a la izquierda", l < -60 && std::abs (r - std::sqrt (2.0)) < 0.01 && zr < -60,
                juce::String::formatted ("L %.0f dB, R x%.3f; con -45 R %.0f dB", l, r, zr));
    }
    // 17. Paneo (balance): +100 apaga L, -50 baja R a 0.707
    {
        auto x = sine (1000, -12, 1.0);
        auto p = make ({ { "pan1", 100 } }); auto y = run (*p, { x, x });
        auto q = make ({ { "pan1", -50 } }); auto z = run (*q, { x, x });
        const double l = db (tone (y.l, 1000) / tone (x, 1000)), r = tone (y.r, 1000) / tone (x, 1000), zr = tone (z.r, 1000) / tone (x, 1000), zl = tone (z.l, 1000) / tone (x, 1000);
        report ("Paneo: +100 apaga L, -50 baja R", l < -80 && std::abs (r - 1.0) < 0.005 && std::abs (zr - 0.7071) < 0.005 && std::abs (zl - 1.0) < 0.005,
                juce::String::formatted ("L %.0f dB, R x%.3f; -50: L x%.3f R x%.3f", l, r, zl, zr));
    }
    // 18. Recuperar lados: al llevar a mono un sonido ancho no se pierde volumen
    {
        const St ind { noise (-12, 2.0, 31), noise (-12, 2.0, 32) };
        auto rms = [] (const Vec& v) { double e = 0; for (size_t i = (size_t) (0.5 * SR); i < v.size(); ++i) e += (double) v[i] * v[i]; return 10.0 * std::log10 (e / (double) (v.size() - (size_t) (0.5 * SR))); };
        auto p = make ({ { "w1", -100 } }); auto a = run (*p, ind);
        auto q = make ({ { "w1", -100 }, { "rec", 100 } }); auto b = run (*q, ind);
        const double ref = rms (ind.l), la = rms (a.l) - ref, lb = rms (b.l) - ref;
        report ("Recuperar lados: mono sin perder volumen", la < -2.5 && std::abs (lb) < 1.0 && maxDiff (b.l, b.r, 0.2) < 1.0e-4,
                juce::String::formatted ("sin recuperar %+.1f dB, con 100 %% %+.1f dB, L = R", la, lb));
        auto r0 = make ({ { "rec", 100 } }); auto c = run (*r0, st);
        report ("Recuperar lados: sin estrechar no cambia nada", std::max (maxDiff (c.l, st.l), maxDiff (c.r, st.r)) < 1.0e-6, "");
    }
    // 19. Medidores por banda: correlacion +1 con mono y -1 invertido
    {
        auto m = noise (-12, 0.8, 41); Vec inv (m.size()); for (size_t i = 0; i < m.size(); ++i) inv[i] = -m[i];
        auto p = make ({ { "bands", 1 } }); run (*p, { m, m });
        auto q = make ({ { "bands", 1 }, { "shield", 0 } }); run (*q, { m, inv });
        const float a0 = p->bandCorr[0].load(), a1 = p->bandCorr[1].load(), b0 = q->bandCorr[0].load(), b1 = q->bandCorr[1].load();
        report ("Medidor por banda: mono +1, invertido -1", a0 > 0.99f && a1 > 0.99f && b0 < -0.99f && b1 < -0.99f, juce::String::formatted ("%+.2f %+.2f / %+.2f %+.2f", a0, a1, b0, b1));
    }
    // 14. Interfaz: se crea y se actualiza sin fallar en los 3 modos del radar
    {
        auto p = make ({ { "bands", 3 } });
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        auto* e = dynamic_cast<TopOrbitEditor*> (ed.get());
        for (int m = 0; m < 3; ++m) { e->setScopeMode (m); run (*p, st); e->tickNow(); ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); }
        report ("Interfaz se dibuja (Puntos, Rayos, Lissajous)", e != nullptr, "");
        // la ventana se agranda y se achica sin deformarse y recuerda el tamano
        ed->setSize (TopOrbitEditor::baseW * 2, TopOrbitEditor::baseH * 2); const float big = ed->getChildComponent (0)->getTransform().mat00;
        ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        ed->setSize (TopOrbitEditor::baseW * 2 / 5, TopOrbitEditor::baseH * 2 / 5); const float small = ed->getChildComponent (0)->getTransform().mat00;
        ed->setSize (TopOrbitEditor::baseW * 3 / 2, TopOrbitEditor::baseH * 3 / 2);
        std::unique_ptr<juce::AudioProcessorEditor> ed2 (p->createEditor());
        report ("Ventana de cualquier tamano (se escala y lo recuerda)", ed->isResizable() && std::abs (big - 2.0f) < 0.01f && std::abs (small - 0.4f) < 0.01f && ed2->getWidth() == TopOrbitEditor::baseW * 3 / 2,
                juce::String::formatted ("x%.2f, x%.2f, reabre a %d px", big, small, ed2->getWidth()));
    }

    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODO OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
