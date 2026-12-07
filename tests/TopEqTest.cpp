// Pruebas de Top EQ-1A
#include "TopEqProcessor.h"
#include "TopEqEditor.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-48s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 48000.0, TWO_PI = 6.283185307179586;
static void setP (TopEqProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static std::vector<float> run (TopEqProcessor& p, double hz, float amp = 0.05f, double secs = 0.8)
{
    p.setPlayConfigDetails (2, 2, SR, 512); p.prepareToPlay (SR, 512);
    juce::AudioBuffer<float> b (2, 512); std::vector<float> out; double ph = 0;
    for (int blk = 0; blk < (int) (SR * secs / 512); ++blk)
    {
        for (int i = 0; i < 512; ++i) { const float v = amp * (float) std::sin (ph); ph += TWO_PI * hz / SR; b.setSample (0, i, v); b.setSample (1, i, v); }
        juce::MidiBuffer m; p.processBlock (b, m);
        for (int i = 0; i < 512; ++i) out.push_back (b.getSample (0, i));
    }
    return out;
}
static float level (const std::vector<float>& x, double hz)
{
    double re = 0, im = 0; const int a = (int) (0.45 * SR), b = (int) (0.75 * SR);
    for (int i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (TWO_PI * (i - a) / (b - a)); re += x[(size_t) i] * w * std::cos (TWO_PI * hz * i / SR); im += x[(size_t) i] * w * std::sin (TWO_PI * hz * i / SR); }
    return (float) (20 * std::log10 (std::sqrt (re * re + im * im) / (b - a) * 4 + 1e-12));
}
template <typename F> static float with (F setup, double hz, float amp = 0.05f)
{ TopEqProcessor p; setup (p); return level (run (p, hz, amp), hz) - 20.0f * std::log10 (amp); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    // --render entrada.f32 salida.f32 [sr=48000] [id=valor ...]: estereo intercalado float32 (para comparar con mediciones)
    if (argc > 3 && juce::String (argv[1]) == "--render")
    {
        juce::MemoryBlock mb; if (! juce::File (argv[2]).loadFileAsData (mb)) { std::printf ("no se pudo leer %s\n", argv[2]); return 1; }
        const int len = (int) (mb.getSize() / 8); auto* src = static_cast<const float*> (mb.getData());
        TopEqProcessor p; double sr = SR;
        for (int a = 4; a < argc; ++a)
        {
            auto kv = juce::StringArray::fromTokens (argv[a], "=", "");
            if (kv.size() == 2) { if (kv[0] == "sr") sr = kv[1].getDoubleValue(); else setP (p, kv[0], kv[1].getFloatValue()); }
        }
        p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512);
        const int L = p.getLatencySamples();
        std::vector<float> out ((size_t) len * 2, 0.0f); juce::AudioBuffer<float> b (2, 512);
        for (int pos = 0; pos < len + L; pos += 512)
        {
            b.clear();
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) if (pos + i < len) b.setSample (c, i, src[(size_t) (pos + i) * 2 + (size_t) c]);
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) { const int o = pos + i - L; if (o >= 0 && o < len) out[(size_t) o * 2 + (size_t) c] = b.getSample (c, i); }
        }
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[3])); f.deleteFile();
        f.replaceWithData (out.data(), out.size() * sizeof (float));
        std::printf ("render -> %s (latencia %d)\n", f.getFullPathName().toRawUTF8(), L);
        return 0;
    }
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopEqProcessor p; p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 5); run (p, 100, 0.3f, 0.2);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true); if (argc > 4) ed->setSize (TopEqEditor::W, TopEqEditor::H);
        if (auto* te = dynamic_cast<TopEqEditor*> (ed.get())) { te->tickNow(); if (argc > 5) te->demoPill(); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }
    // 1. todo en 0 = la referencia medida: +0.785 dB parejo, paso alto de 1er orden en 5 Hz, agudos planos
    {
        const float g = teq::refGainDb; float worst = 0;
        const float lo = with ([] (TopEqProcessor&) {}, 20) - g, hi = with ([] (TopEqProcessor&) {}, 20000) - g;
        for (double hz : { 100.0, 1000.0, 5000.0, 15000.0 }) worst = std::max (worst, std::abs (with ([] (TopEqProcessor&) {}, hz) - g));
        report ("Todo en 0 = referencia (+0.785 dB, plano)", worst < 0.05f && std::abs (lo + 0.25f) < 0.1f && std::abs (hi) < 0.05f,
                juce::String::formatted ("100 Hz-15 kHz +-%.2f dB, 20 Hz %.2f, 20 kHz %.2f dB (sobre +%.2f)", worst, lo, hi, g));
    }
    // 2. curvas medidas en la referencia (render con una perilla movida, relativo a "todo en 0").
    //    En A4-A7 quedo LOW ATTEN en 5 con CPS 60 (asi se exportaron); el ajuste lo incluye.
    {
        struct Ref { const char* name; float k[8]; float db[14]; };
        static const double fq[14] { 30, 60, 100, 200, 500, 1000, 2000, 3000, 5000, 8000, 10000, 12000, 16000, 20000 };
        static const Ref refs[] {
            { "A2 graves +5 (100)",      { 3, 5, 0, 0, 5, 0, 4, 1 },      { 8.51f, 8.43f, 8.27f, 7.56f, 4.95f, 2.47f, 1.02f, 0.65f, 0.45f, 0.37f, 0.36f, 0.35f, 0.34f, 0.33f } },
            { "A3 graves -5 (100)",      { 3, 0, 5, 0, 5, 0, 4, 1 },      { -7.40f, -7.38f, -7.36f, -7.23f, -6.45f, -4.81f, -2.65f, -1.72f, -1.06f, -0.79f, -0.73f, -0.69f, -0.66f, -0.64f } },
            { "A4 graves +10/-5 (60)",   { 2, 10, 5, 0, 5, 0, 4, 1 },     { 15.38f, 13.27f, 10.49f, 5.28f, -2.02f, -3.00f, -1.28f, -0.70f, -0.36f, -0.23f, -0.20f, -0.18f, -0.17f, -0.16f } },
            { "A5 agudos +5 (10k, BW 5)", { 2, 0, 5, 5, 5, 0, 4, 1 },     { -7.33f, -7.29f, -7.20f, -6.80f, -5.00f, -2.66f, -0.68f, 0.26f, 1.46f, 2.38f, 2.61f, 2.65f, 2.32f, 1.71f } },
            { "A6 agudos +10 SHARP",     { 2, 0, 5, 10, 0, 0, 4, 1 },     { -7.33f, -7.28f, -7.19f, -6.77f, -4.80f, -1.92f, 1.69f, 4.47f, 9.39f, 16.90f, 20.51f, 18.20f, 12.21f, 9.03f } },
            { "A7 agudos -5 (10k)",      { 2, 0, 5, 0, 5, 5, 4, 1 },      { -7.33f, -7.29f, -7.21f, -6.83f, -5.17f, -3.32f, -2.72f, -3.14f, -3.91f, -4.44f, -4.59f, -4.68f, -4.77f, -4.81f } },
            { "Prueba del usuario (voz)", { 3, 3.2f, 3.2f, 5.3f, 10, 0, 4, 1 }, { 3.42f, 3.40f, 3.35f, 3.11f, 1.82f, -0.28f, -1.14f, -0.30f, 1.19f, 2.19f, 2.44f, 2.53f, 2.40f, 1.95f } } };
        for (auto& r : refs)
        {
            teq::Settings t; t.lowFreq = (int) r.k[0]; t.lowBoost = r.k[1]; t.lowAtten = r.k[2]; t.highBoost = r.k[3]; t.bandwidth = r.k[4]; t.highAtten = r.k[5]; t.highFreq = (int) r.k[6]; t.attFreq = (int) r.k[7];
            float worst = 0, at = 0;
            for (int i = 0; i < 14; ++i) { const float e = std::abs (teq::responseDb (t, fq[i]) - r.db[i]); if (e > worst) { worst = e; at = (float) fq[i]; } }
            report ((juce::String ("Referencia: ") + r.name).toRawUTF8(), worst < 0.7f, juce::String::formatted ("error max %.2f dB (en %d Hz)", worst, (int) at));
        }
    }
    // 3. el truco de graves y los maximos salen del mismo circuito (posiciones no medidas)
    {
        teq::Settings b; b.lowBoost = 10; float mb = 99, Mb = 0, ma = 0, Ma = -99;
        for (int f = 0; f < 4; ++f) { b.lowFreq = f; const float v = teq::responseDb (b, teq::lowFreqs()[f]); mb = std::min (mb, v); Mb = std::max (Mb, v); }
        teq::Settings a; a.lowAtten = 10;
        for (int f = 0; f < 4; ++f) { a.lowFreq = f; const float v = teq::responseDb (a, teq::lowFreqs()[f]); ma = std::min (ma, v); Ma = std::max (Ma, v); }
        report ("Maximos parejos en las 4 CPS", Mb - mb < 1.0f && Ma - ma < 1.0f && mb > 13.0f && ma < -14.5f, juce::String::formatted ("boost %.1f a %.1f, atten %.1f a %.1f dB", mb, Mb, Ma, ma));
        teq::Settings h; h.highBoost = 10; h.bandwidth = 0; float hs = 99, hx = 0;
        for (int f = 0; f < 7; ++f) { h.highFreq = f; const float v = teq::responseDb (h, teq::highFreqs()[f]); hs = std::min (hs, v); hx = std::max (hx, v); }
        report ("HIGH BOOST SHARP parejo en las 7 KCS", hx - hs < 3.5f && hs > 19.0f, juce::String::formatted ("%.1f a %.1f dB", hs, hx));
        teq::Settings s; s.lowBoost = 10; s.lowAtten = 10; s.lowFreq = 2;
        float dip = 0, at = 0; for (double f = 100; f < 5000; f *= 1.02) { const float v = teq::responseDb (s, f); if (v < dip) { dip = v; at = (float) f; } }
        report ("Truco 10/10 a 60 Hz (hueco cerca de 600)", dip < -4.0f && dip > -6.0f && at > 450 && at < 750, juce::String::formatted ("hueco %.1f dB en %d Hz", dip, (int) at));
        // y el audio real coincide con el circuito
        const float bb = with ([] (TopEqProcessor& p) { setP (p, "lowBoost", 10); setP (p, "lowAtten", 10); setP (p, "lowFreq", 2); }, 550);
        report ("Audio = circuito (550 Hz)", std::abs (bb - teq::refGainDb - teq::responseDb (s, 550)) < 0.3f, juce::String::formatted ("audio %.2f, circuito %.2f dB", bb - teq::refGainDb, teq::responseDb (s, 550)));
        const float hf = with ([] (TopEqProcessor& p) { setP (p, "highBoost", 10); setP (p, "bandwidth", 0); setP (p, "highFreq", 6); }, 16000);
        teq::Settings r; r.highBoost = 10; r.bandwidth = 0; r.highFreq = 6;
        report ("Audio = circuito (16 kHz SHARP)", std::abs (hf - teq::refGainDb - teq::responseDb (r, 16000)) < 1.0f, juce::String::formatted ("audio %.2f, circuito %.2f dB", hf - teq::refGainDb, teq::responseDb (r, 16000)));
    }
    // 4. etapa de salida: limpia como la referencia con DRIVE en 0; el DRIVE agrega el color de valvula
    {
        auto harm = [] (float drive, float dbfs, double hz)
        {
            TopEqProcessor p; setP (p, "drive", drive); const float amp = std::pow (10.0f, dbfs / 20.0f);
            auto o = run (p, hz, amp, 0.8); const float f1 = level (o, hz); double e = 0;
            for (int k = 2; k <= 7; ++k) e += std::pow (10.0, (level (o, hz * k) - f1) / 10.0);
            return std::make_tuple ((float) (100.0 * std::sqrt (e)), level (o, hz * 2) - f1, level (o, hz * 3) - f1);
        };
        const auto [t1, h2, h3] = harm (0, -12, 1000);
        report ("DRIVE 0: armonicos como la referencia (-91.5/-84.6)", std::abs (h2 + 91.5f) < 1.5f && std::abs (h3 + 84.6f) < 1.5f, juce::String::formatted ("1 kHz -12 dBFS: H2 %.1f, H3 %.1f dB", h2, h3));
        const auto [t2, b2, b3] = harm (0, -12, 100);
        report ("DRIVE 0: igual en el grave (sin trafos)", std::abs (b2 - h2) < 1.0f && std::abs (b3 - h3) < 1.0f, juce::String::formatted ("100 Hz: H2 %.1f, H3 %.1f dB", b2, b3));
        const auto [t3, c2, c3] = harm (0, -3.8f, 1000);
        report ("DRIVE 0: el 3ro crece 2 dB por dB (polinomio)", std::abs ((c3 - h3) - 2.0f * 8.2f) < 1.5f, juce::String::formatted ("+8.2 dB de nivel: H3 %+.1f dB", c3 - h3));
        const auto [td, d2, d3] = harm (12, -12, 1000);
        report ("DRIVE +12: color de valvula", td > 0.3f && d2 > -60.0f, juce::String::formatted ("THD %.2f%% (H2 %.1f, H3 %.1f dB)", td, d2, d3));
        const auto [tl, l2, l3] = harm (12, -12, 40);
        report ("DRIVE +12: trafo con mas color en el grave", tl > td, juce::String::formatted ("40 Hz %.2f%% vs 1 kHz %.2f%%", tl, td));
        TopEqProcessor p; setP (p, "highBoost", 10); setP (p, "highFreq", 6); setP (p, "bandwidth", 0); setP (p, "drive", 12);
        auto o = run (p, 7000, 0.5f, 0.8); const float f1 = level (o, 7000); float worst = -200; double wf = 0;
        for (double f = 300; f < 20000; f += 100)
        {
            bool h = false; for (int k = 1; k < 3; ++k) if (std::abs (f - 7000.0 * k) < 250) h = true;
            if (! h) { const float v = level (o, f) - f1; if (v > worst) { worst = v; wf = f; } }
        }
        report ("Saturacion fuerte sin aliasing (8x)", worst < -70, juce::String::formatted ("peor componente %.1f dB en %d Hz (salida %.1f dBFS)", worst, (int) wf, f1));
        const float dl = with ([] (TopEqProcessor& q) { setP (q, "drive", 12); }, 1000, 0.01f) - with ([] (TopEqProcessor&) {}, 1000, 0.01f);
        report ("DRIVE no cambia el volumen", std::abs (dl) < 0.2f, juce::String::formatted ("%+.2f dB", dl));
    }
    // 5. mover perillas sin clicks ni inestabilidad
    {
        TopEqProcessor p; p.setPlayConfigDetails (2, 2, SR, 256); p.prepareToPlay (SR, 256);
        juce::AudioBuffer<float> b (2, 256); float mx = 0, jump = 0, prev = 0;
        for (int blk = 0; blk < 400; ++blk)
        {
            setP (p, "lowBoost", 5.0f + 5.0f * (float) std::sin (blk * 0.05)); setP (p, "highBoost", 5.0f + 5.0f * (float) std::sin (blk * 0.07));
            setP (p, "bandwidth", 5.0f + 5.0f * (float) std::sin (blk * 0.03)); if (blk % 60 == 0) setP (p, "highFreq", (float) ((blk / 60) % 7));
            for (int i = 0; i < 256; ++i) { const float v = 0.2f * (float) std::sin (TWO_PI * 220 * (blk * 256 + i) / SR); b.setSample (0, i, v); b.setSample (1, i, v); }
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int i = 0; i < 256; ++i) { const float v = b.getSample (0, i); mx = std::max (mx, std::abs (v)); jump = std::max (jump, std::abs (v - prev)); prev = v; }
        }
        report ("Perillas en movimiento: estable y sin saltos", std::isfinite (mx) && mx < 2.0f && jump < 0.15f, juce::String::formatted ("pico %.2f, salto max %.3f", mx, jump));
    }
    // salida, switch IN, presets, estado
    {
        const float o6 = with ([] (TopEqProcessor& p) { setP (p, "out", 6); }, 1000) - with ([] (TopEqProcessor&) {}, 1000);
        report ("Output +6 dB", std::abs (o6 - 6) < 0.1f, juce::String (o6, 2) + " dB");
        TopEqProcessor p; setP (p, "power", 0); setP (p, "lowBoost", 10); setP (p, "highBoost", 10);
        auto o = run (p, 440, 0.3f); const int L = p.getLatencySamples(); double err = 0;
        for (int i = 20000; i < 30000; ++i) err = std::max (err, std::abs ((double) o[(size_t) i] - 0.3 * std::sin (TWO_PI * 440 * (i - L) / SR)));
        report ("IN apagado = senal original", err < 1e-4, "error " + juce::String (err, 6) + ", latencia " + juce::String (L));
        bool ok = true;
        for (int i = 0; i < p.getNumPrograms(); ++i)
        {
            TopEqProcessor q; q.setCurrentProgram (i); auto r = run (q, 200, 0.3f, 0.3);
            for (float v : r) if (! std::isfinite (v) || std::abs (v) > 2.0f) ok = false;
        }
        report ("Presets estables", ok, juce::String (p.getNumPrograms()) + " presets");
        TopEqProcessor a; setP (a, "lowBoost", 7); setP (a, "highFreq", 6);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        TopEqProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        report ("Guardar/cargar estado", std::abs (b.apvts.getRawParameterValue ("lowBoost")->load() - 7) < 0.01f && (int) b.apvts.getRawParameterValue ("highFreq")->load() == 6, "");
        std::unique_ptr<juce::AudioProcessorEditor> ed (a.createEditor()); ed->setSize (1560, 560);
        report ("Editor escalable", ed->getWidth() == 1560, "");
    }
    std::printf (fails == 0 ? "TODAS LAS PRUEBAS OK\n" : "FALLARON %d\n", fails);
    return fails == 0 ? 0 : 1;
}
