// Pruebas de Top Mix Check: el audio pasa sin cambios, sonoridad EBU, true peak, clips, bandas, anchura y
// correlacion, avisos, captura de referencia, metas, estado, ventana y CPU.
#include "TopMixCheckProcessor.h"
#include "TopMixCheckEditor.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-72s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 48000.0, TWO_PI = 6.283185307179586;
static const int BS = 512;
static void setP (TopMixCheckProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
using Gen = std::function<void (int i, float& l, float& r)>;
static void run (TopMixCheckProcessor& p, double secs, Gen g, bool* same = nullptr)
{
    juce::AudioBuffer<float> b (2, BS), c (2, BS);
    static int base = 0;
    const int nb = (int) (secs * SR / BS);
    for (int k = 0; k < nb; ++k)
    {
        for (int i = 0; i < BS; ++i) { float l, r; g (base + i, l, r); b.setSample (0, i, l); b.setSample (1, i, r); }
        c.makeCopyOf (b);
        juce::MidiBuffer m; p.processBlock (b, m);
        if (same != nullptr) for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < BS; ++i) if (b.getSample (ch, i) != c.getSample (ch, i)) *same = false;
        base += BS;
    }
}
static void prep (TopMixCheckProcessor& p) { p.setPlayConfigDetails (2, 2, SR, BS); p.prepareToPlay (SR, BS); }
static int countEvents (TopMixCheckProcessor& p, int type) { int n = 0; for (int i = 0; i < p.events.written(); ++i) if (p.events.at (i).type == type) ++n; return n; }
struct Pink
{
    juce::Random r; double b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
    explicit Pink (int seed) : r (seed) {}
    float next()
    {
        const double w = r.nextFloat() * 2.0 - 1.0;          // filtro de Paul Kellet (rosa)
        b0 = 0.99886 * b0 + w * 0.0555179; b1 = 0.99332 * b1 + w * 0.0750759; b2 = 0.96900 * b2 + w * 0.1538520;
        b3 = 0.86650 * b3 + w * 0.3104856; b4 = 0.55000 * b4 + w * 0.5329522; b5 = -0.7616 * b5 - w * 0.0168980;
        const double y = b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362; b6 = w * 0.115926;
        return (float) (y * 0.11);
    }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopMixCheckProcessor p; prep (p);
        p.view = argc > 3 ? juce::String (argv[3]).getIntValue() : 1;
        p.lang = argc > 4 ? juce::String (argv[4]).getIntValue() : 0;
        p.setCurrentProgram (2);
        Pink pk (3), pk2 (4);
        // "mezcla" de prueba: rosa + bajo a 55 Hz + un poco de ancho, un pico al final
        run (p, 14.0, [&] (int i, float& l, float& r)
        {
            // mezcla de prueba: graves fuertes (55 Hz + 110 Hz), medios rosados, poco brillo, algo de ancho
            const float bass = 0.30f * (float) std::sin (TWO_PI * 55.0 * i / SR) * (0.6f + 0.4f * (float) std::sin (TWO_PI * 2.0 * i / SR)) + 0.08f * (float) std::sin (TWO_PI * 110.0 * i / SR);
            static double lp = 0, lp2 = 0; const double a0 = pk.next() * 0.9; lp += (a0 - lp) * 0.35; lp2 += (lp - lp2) * 0.5;
            const float a = (float) lp2, s = pk2.next() * 0.18f;
            l = juce::jlimit (-0.98f, 0.98f, a + s + bass); r = juce::jlimit (-0.98f, 0.98f, a - s + bass);
        });
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        if (auto* te = dynamic_cast<TopMixCheckEditor*> (ed.get())) { te->tickNow(); te->setNativeScale(); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s (%dx%d)\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
        return 0;
    }
    // ---------------------------------------------------------------- 1. el audio no cambia
    {
        TopMixCheckProcessor p; prep (p); bool same = true; juce::Random r (1);
        run (p, 2.0, [&] (int, float& l, float& rr) { l = r.nextFloat() * 2 - 1; rr = r.nextFloat() * 2 - 1; }, &same);
        report ("el audio pasa sin ningun cambio (bit a bit)", same, same ? "identico" : "cambio");
    }
    // ---------------------------------------------------------------- 2. sonoridad EBU Tech 3341 (caso 1)
    {
        TopMixCheckProcessor p; prep (p);
        const float a = std::pow (10.0f, -23.0f / 20.0f);
        run (p, 20.0, [&] (int i, float& l, float& r) { l = r = a * (float) std::sin (TWO_PI * 1000.0 * i / SR); });
        const float I = p.meter.integrated.load(), S = p.meter.shortTerm.load(), M = p.meter.momentary.load();
        report ("seno 1 kHz -23 dBFS en L y R = -23.0 LUFS (I, S y M)", std::abs (I + 23.0f) < 0.1f && std::abs (S + 23.0f) < 0.1f && std::abs (M + 23.0f) < 0.1f,
                "I " + juce::String (I, 2) + ", S " + juce::String (S, 2) + ", M " + juce::String (M, 2));
    }
    // ---------------------------------------------------------------- 3. true peak y pico de muestra
    {
        TopMixCheckProcessor p; prep (p);
        run (p, 1.0, [] (int i, float& l, float& r) { l = r = (float) std::sin (TWO_PI * 12000.0 * i / SR + 0.785398); });
        const float tp = p.meter.tpMax.load(), sp = p.meter.peakMax[0].load();
        report ("seno a fs/4 con fase 45: pico -3.0 dBFS, true peak 0 dBTP", std::abs (sp + 3.01f) < 0.05f && std::abs (tp) < 0.4f, "pico " + juce::String (sp, 2) + ", TP " + juce::String (tp, 2));
        report ("aviso: true peak sobre el limite (-1 dBTP)", countEvents (p, tmc::evTruePeak) >= 1, juce::String (countEvents (p, tmc::evTruePeak)) + " avisos");
    }
    // ---------------------------------------------------------------- 4. clips
    {
        TopMixCheckProcessor p; prep (p);
        run (p, 3.0, [] (int i, float& l, float& r) { const int k = i % (int) (0.5 * SR); l = r = (k < 20) ? 1.0f : 0.3f * (float) std::sin (TWO_PI * 200.0 * i / SR); });
        report ("clips: 6 toques a 0 dBFS en 3 s = 6 clips", p.clips.load() == 6, juce::String (p.clips.load()) + " clips, " + juce::String (countEvents (p, tmc::evClip)) + " avisos");
    }
    // ---------------------------------------------------------------- 5. bandas
    {
        const double freqs[] { 55.0, 700.0, 4000.0, 12000.0 };
        bool ok = true; juce::String info;
        for (int b = 0; b < tmc::numBands; ++b)
        {
            TopMixCheckProcessor p; prep (p);
            run (p, 4.0, [&] (int i, float& l, float& r) { l = r = 0.3f * (float) std::sin (TWO_PI * freqs[b] * i / SR); });
            float others = -200; for (int k = 0; k < tmc::numBands; ++k) if (k != b) others = std::max (others, p.relShort[(size_t) k].load());
            ok &= p.relShort[(size_t) b].load() > -0.3f && others < -15.0f;
            info << juce::String (freqs[b], 0) << " Hz: " << juce::String (p.relShort[(size_t) b].load(), 2) << " (otras " << juce::String (others, 0) << ") ";
        }
        report ("cada tono cae en su banda (graves, medios, m. altos, brillo)", ok, info);
        TopMixCheckProcessor p; prep (p); Pink pk (7);
        run (p, 12.0, [&] (int, float& l, float& r) { l = r = pk.next(); });
        juce::String pi; bool pok = true; const auto expect = tmc::modelBands ({ 0.0f, 0.0f, 60.0f, 1.0f, 1.0e9f, 0.0f });
        for (int b = 0; b < tmc::numBands; ++b) { pi << juce::String (p.relLong[(size_t) b].load(), 2) << " (" << juce::String (expect[(size_t) b], 2) << ") "; pok &= std::abs (p.relLong[(size_t) b].load() - expect[(size_t) b]) < 0.5f; }
        report ("ruido rosa: cada banda contra el resto igual que la teoria", pok, pi);
        const auto u = tmc::modelBands (tmc::profiles()[0].m);
        report ("perfil urbano: +4.4 / -4.5 / -23.2 / -31.6 dB", std::abs (u[0] - 4.38f) < 0.15f && std::abs (u[1] + 4.51f) < 0.15f && std::abs (u[2] + 23.22f) < 0.2f && std::abs (u[3] + 31.62f) < 0.2f,
                juce::String (u[0], 1) + " " + juce::String (u[1], 1) + " " + juce::String (u[2], 1) + " " + juce::String (u[3], 1));
    }
    // ---------------------------------------------------------------- 6. estereo
    {
        TopMixCheckProcessor m; prep (m); Pink a (11);
        run (m, 3.0, [&] (int, float& l, float& r) { l = r = a.next(); });
        report ("mono: anchura 0%, correlacion +1", m.width.load() < 1.0f && m.meter.correlation.load() > 0.99f, juce::String (m.width.load(), 1) + "%, " + juce::String (m.meter.correlation.load(), 2));
        TopMixCheckProcessor u; prep (u); Pink b1 (12), b2 (13);
        run (u, 3.0, [&] (int, float& l, float& r) { l = b1.next(); r = b2.next(); });
        report ("L y R sin relacion: anchura ~100%, correlacion ~0", std::abs (u.width.load() - 100.0f) < 12.0f && std::abs (u.meter.correlation.load()) < 0.12f,
                juce::String (u.width.load(), 1) + "%, " + juce::String (u.meter.correlation.load(), 2));
        TopMixCheckProcessor x; prep (x); Pink c1 (14);
        run (x, 3.0, [&] (int, float& l, float& r) { l = c1.next(); r = -l; });
        report ("fase invertida: correlacion -1 y aviso de fase", x.meter.correlation.load() < -0.98f && countEvents (x, tmc::evPhase) == 1,
                juce::String (x.meter.correlation.load(), 2) + ", avisos " + juce::String (countEvents (x, tmc::evPhase)));
        TopMixCheckProcessor y; prep (y); Pink d1 (15), d2 (16);
        run (y, 4.0, [&] (int i, float& l, float& r) { const float bs = 0.4f * (float) std::sin (TWO_PI * 50.0 * i / SR); const float s1 = 0.8f * d1.next(); l = s1 + bs; r = s1 - bs * 0.9f; (void) d2; });
        report ("graves fuera de fase: correlacion de graves baja y aviso", y.bandCorr[0].load() < 0.0f && countEvents (y, tmc::evBassWide) == 1 && y.bandCorr[1].load() > 0.9f,
                "graves " + juce::String (y.bandCorr[0].load(), 2) + ", medios " + juce::String (y.bandCorr[1].load(), 2));
        TopMixCheckProcessor z; prep (z); Pink e1 (17);
        run (z, 5.0, [&] (int, float& l, float& r) { const float v = e1.next(); l = v; r = 0.7f * v; });
        const float bal = z.meter.balance.load(), balDb = 10.0f * std::log10 ((1.0f + bal) / (1.0f - bal));
        report ("balance: R 3.1 dB abajo y aviso", std::abs (balDb + 3.1f) < 0.2f && countEvents (z, tmc::evBalance) == 1, juce::String (balDb, 2) + " dB");
    }
    // ---------------------------------------------------------------- 7. sonoridad sobre la meta, PSR y bandas
    {
        TopMixCheckProcessor p; prep (p); p.setCurrentProgram (0); Pink a (21);   // meta -14
        run (p, 8.0, [&] (int, float& l, float& r) { l = r = juce::jlimit (-0.7f, 0.7f, a.next() * 3.2f); });
        report ("sonoridad sobre la meta: aviso (meta -14)", countEvents (p, tmc::evLoudHigh) == 1, "S " + juce::String (p.meter.shortTerm.load(), 1) + " LUFS");
        report ("muy comprimido (PSR bajo): aviso", countEvents (p, tmc::evPsrLow) == 1, "PSR " + juce::String (p.meter.tpRecent.load() - p.meter.shortTerm.load(), 1) + " dB");
        TopMixCheckProcessor q; prep (q); q.setCurrentProgram (0); Pink b (22);  // perfil pop
        run (q, 16.0, [&] (int i, float& l, float& r) { l = r = 0.1f * b.next() + 0.35f * (float) std::sin (TWO_PI * 60.0 * i / SR); });
        int hi = 0; for (int i = 0; i < q.events.written(); ++i) { const auto e = q.events.at (i); if (e.type == tmc::evBandHigh && e.band == 0) ++hi; }
        report ("balance tonal: demasiados graves contra la referencia pop = aviso", hi == 1, "graves " + juce::String (q.relLong[0].load() - q.refCenter()[0], 1) + " dB");
    }
    // ---------------------------------------------------------------- 8. captura de referencia
    {
        TopMixCheckProcessor p; prep (p); Pink a (31);
        p.startCapture();
        run (p, 6.0, [&] (int, float& l, float& r) { l = r = a.next(); });
        p.stopCapture();
        const bool usesRef = p.usingCapturedRef();
        p.requestReset();
        run (p, 8.0, [&] (int, float& l, float& r) { l = r = a.next(); });
        float md = 0; for (int b = 0; b < tmc::numBands; ++b) md = std::max (md, std::abs (p.relLong[(size_t) b].load() - p.refCenter()[(size_t) b]));
        report ("captura: la cancion de referencia queda como meta tonal (desvio ~0)", usesRef && md < 0.6f, "desvio max " + juce::String (md, 2) + " dB");
    }
    // ---------------------------------------------------------------- 9. reiniciar, metas, estado
    {
        TopMixCheckProcessor p; prep (p); Pink a (41);
        run (p, 4.0, [&] (int, float& l, float& r) { l = r = a.next(); });
        p.requestReset(); run (p, 0.05, [] (int, float& l, float& r) { l = r = 0.0f; });
        report ("REINICIAR borra integrado, clips y avisos", p.meter.integrated.load() < -100.0f && p.clips.load() == 0 && p.events.written() == 0, "I " + juce::String (p.meter.integrated.load(), 0));
        p.setCurrentProgram (2);
        report ("meta Reggaeton: -7 LUFS, -1 dBTP, perfil urbano", std::abs (p.target() + 7.0f) < 0.01f && std::abs (p.tpLimit() + 1.0f) < 0.01f && p.profile() == 0, "ok");
        p.view = 2; p.lang = 1; p.specMode = 1;
        juce::MemoryBlock mb; p.getStateInformation (mb);
        TopMixCheckProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        report ("estado: meta, vista, idioma y espectro se recuperan", std::abs (q.target() + 7.0f) < 0.01f && q.view.load() == 2 && q.lang.load() == 1 && q.specMode.load() == 1, "ok");
        TopMixCheckProcessor c; prep (c); Pink b (42); c.startCapture(); run (c, 4.0, [&] (int, float& l, float& r) { l = r = b.next(); }); c.stopCapture();
        c.setRefCurve (std::vector<float> (60, -10.0f));
        juce::MemoryBlock mc; c.getStateInformation (mc);
        TopMixCheckProcessor d; d.setStateInformation (mc.getData(), (int) mc.getSize());
        report ("estado: la referencia capturada se guarda con el proyecto", d.usingCapturedRef() && std::abs (d.refCenter()[1] - c.refCenter()[1]) < 0.01f && d.refCurve.size() == 60, "ok");
    }
    // ---------------------------------------------------------------- 10. CPU y ventana
    {
        TopMixCheckProcessor p; prep (p); Pink a (51), b (52);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        run (p, 30.0, [&] (int, float& l, float& r) { l = a.next(); r = b.next(); });
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        report ("CPU: 30 s de audio estereo", ms < 1500.0, juce::String (30000.0 / ms, 0) + "x tiempo real");
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        report ("la ventana abre", ed != nullptr && ed->getWidth() > 0, juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight()));
        p.view = 2;
        std::unique_ptr<juce::AudioProcessorEditor> e2 (p.createEditor());
        if (auto* te = dynamic_cast<TopMixCheckEditor*> (e2.get())) te->setNativeScale();
        e2->setVisible (true);
        juce::Image img (juce::Image::ARGB, e2->getWidth(), e2->getHeight(), true);
        { juce::Graphics g0 (img); e2->paintEntireComponent (g0, true); }
        const auto t1 = juce::Time::getMillisecondCounterHiRes();
        for (int k = 0; k < 10; ++k) { juce::Graphics g1 (img); e2->paintEntireComponent (g1, true); }
        const double per = (juce::Time::getMillisecondCounterHiRes() - t1) / 10.0;
        report ("pantalla completa (vista precision, 1500x892): tiempo de dibujo", per < 33.0, juce::String (per, 1) + " ms por cuadro");
        // un cuadro normal: solo las pantallas
        juce::RectangleList<int> panels;
        for (auto r : { juce::Rectangle<int> (52, 74, 1396, 350), juce::Rectangle<int> (52, 436, 1396, 52), juce::Rectangle<int> (52, 500, 1396, 378) }) panels.add (r);
        const auto t2 = juce::Time::getMillisecondCounterHiRes();
        for (int k = 0; k < 10; ++k) { juce::Graphics g2 (img); g2.reduceClipRegion (panels); e2->paintEntireComponent (g2, true); }
        const double per2 = (juce::Time::getMillisecondCounterHiRes() - t2) / 10.0;
        report ("cuadro normal (solo pantallas, dibujo por software; Direct2D/CoreGraphics van mas rapido)", per2 < 25.0, juce::String (per2, 1) + " ms por cuadro");
    }
    std::printf (fails == 0 ? "TODO OK (0 fallos)\n" : "FALLOS: %d\n", fails);
    return fails == 0 ? 0 : 1;
}
