// Pruebas de Top Final Rack: rack apagado = senal original (solo el retraso informado), latencia exacta, cada equipo
// hace lo que dice, el limitador nunca pasa del techo (ni en true peak), el empuje sube la sonoridad, igualar volumen
// iguala, los presets no rompen nada y el estado se guarda.
#include "TopFinalRackProcessor.h"
#include "TopFinalRackEditor.h"
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-62s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); std::fflush (stdout); }
static double SR = 48000.0;
static const double TWO_PI = 6.283185307179586;
static const int BS = 512;
static void setP (TopFinalRackProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); jassert (q != nullptr); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float dbAmp (double d) { return (float) std::pow (10.0, d / 20.0); }
using Setup = std::function<void (TopFinalRackProcessor&)>;
using Gen = std::function<float (int, int)>;
static const std::vector<std::pair<const char*, float>> allOff { { "p_in", 0 }, { "e_in", 0 }, { "c_in", 0 }, { "t_in", 0 }, { "k_in", 0 }, { "l_in", 0 } };
static Setup with (std::vector<std::pair<const char*, float>> v, bool startOff = false)
{
    if (startOff) v.insert (v.begin(), allOff.begin(), allOff.end());
    return [v] (TopFinalRackProcessor& p) { for (auto& [id, x] : v) setP (p, id, x); };
}

struct Run
{
    TopFinalRackProcessor& p; std::vector<float> L, R;
    explicit Run (TopFinalRackProcessor& pp) : p (pp) { p.setPlayConfigDetails (2, 2, SR, BS); p.prepareToPlay (SR, BS); }
    void go (double secs, const Gen& gen)
    {
        juce::AudioBuffer<float> b (2, BS);
        const int nb = (int) (secs * SR / BS);
        for (int k = 0; k < nb; ++k)
        {
            const int i0 = (int) L.size();
            for (int i = 0; i < BS; ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, gen (i0 + i, c));
            juce::MidiBuffer m; p.processBlock (b, m);
            for (int i = 0; i < BS; ++i) { L.push_back (b.getSample (0, i)); R.push_back (b.getSample (1, i)); }
        }
    }
};
static Gen sine (double hz, float amp) { return [=] (int i, int) { return amp * (float) std::sin (TWO_PI * hz * i / SR); }; }
// "cancion" sintetica: bombo 808 largo, caja, hi-hat, bajo y acordes (estereo)
static float noiseAt (int i, int seed) { uint32_t h = (uint32_t) i * 2654435761u + (uint32_t) seed * 40503u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return (float) (h & 0xffff) / 32768.0f - 1.0f; }
static Gen song (float gainDb = 0.0f)
{
    const float g = dbAmp (gainDb);
    return [=] (int i, int c)
    {
        const double t = i / SR, beat = 0.5, tb = std::fmod (t, beat), tb2 = std::fmod (t + 0.25, beat);
        const double kickF = 48.0 + 120.0 * std::exp (-tb * 40.0);
        static thread_local double ph = 0; (void) ph;
        const double kick = 0.85 * std::sin (TWO_PI * (48.0 * tb + 120.0 / 40.0 * (1.0 - std::exp (-tb * 40.0)))) * std::exp (-tb * 3.0); (void) kickF;
        const double snare = (std::fmod (t + 0.5, 1.0) < 0.15 ? 1.0 : 0.0) * 0.5 * noiseAt (i, 3) * std::exp (-std::fmod (t + 0.5, 1.0) * 25.0);
        const double hat = 0.12 * noiseAt (i, 7 + c) * std::exp (-tb2 * 60.0) * (noiseAt (i - 1, 7 + c) > -2 ? 1.0 : 0.0);
        const double bass = 0.25 * std::sin (TWO_PI * 55.0 * t) + 0.08 * std::sin (TWO_PI * 110.0 * t);
        const double chord = 0.08 * (std::sin (TWO_PI * 261.6 * t + c) + std::sin (TWO_PI * 329.6 * t + 2 * c) + std::sin (TWO_PI * 392.0 * t + 0.5 * c));
        const double vox = 0.10 * std::sin (TWO_PI * 880.0 * t + 3.0 * std::sin (TWO_PI * 5.0 * t)) * (0.6 + 0.4 * std::sin (TWO_PI * 0.7 * t));
        return (float) (g * 0.55 * (kick + snare + hat + bass + chord + vox));
    };
}
static double comp (const std::vector<float>& x, double hz, double t0, double t1)
{
    double re = 0, im = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (TWO_PI * (i - a) / (b - a)); re += x[(size_t) i] * w * std::cos (TWO_PI * hz * i / SR); im += x[(size_t) i] * w * std::sin (TWO_PI * hz * i / SR); }
    return std::sqrt (re * re + im * im) / (b - a) * 4;
}
static double level (const std::vector<float>& x, double hz, double t0, double t1) { return 20 * std::log10 (comp (x, hz, t0, t1) + 1e-15); }
static double gainAt (Setup s, double hz, double inDb, bool right = false, Gen gen = {})
{
    TopFinalRackProcessor p; if (s) s (p); Run r (p);
    r.go (1.5, gen ? gen : sine (hz, dbAmp (inDb)));
    return level (right ? r.R : r.L, hz, 1.0, 1.45) - inDb;
}
static bool finite (const std::vector<float>& x, float& peak) { peak = 0; for (float v : x) { if (! std::isfinite (v)) return false; peak = std::max (peak, std::abs (v)); } return true; }
static float truePeakDb (const std::vector<float>& L, const std::vector<float>& R, size_t from = 0)
{
    tmeter::TruePeak a, b; a.prepare(); b.prepare(); float pk = 0;
    for (size_t i = 0; i < L.size(); ++i) { const float x = a.process (L[i]), y = b.process (R[i]); if (i >= from) pk = std::max ({ pk, x, y }); }
    return 20.0f * std::log10 (pk + 1e-12f);
}
static float lufs (const std::vector<float>& L, const std::vector<float>& R, size_t from = 0)
{
    tmeter::Meter m; m.prepare (SR);
    m.process (L.data() + from, R.data() + from, (int) (L.size() - from), true);
    return m.integrated.load();
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopFinalRackProcessor p;
        if (argc > 3) p.setCurrentProgram (juce::String (argv[3]).getIntValue());
        p.setPlayConfigDetails (2, 2, SR, BS); p.prepareToPlay (SR, BS);
        { Run r (p); r.go (4.0, song (-4)); }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        if (argc > 4) ed->setSize ((int) (ed->getWidth() * juce::String (argv[4]).getFloatValue()), (int) (ed->getHeight() * juce::String (argv[4]).getFloatValue()));
        
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const juce::File f { juce::String (argv[2]) };
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s (%d x %d)\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
        return 0;
    }
    if (argc > 1 && juce::String (argv[1]) == "--sr") SR = juce::String (argv[2]).getDoubleValue();

    // ---------------------------------------------------------------- latencia y rack apagado
    int lat = 0;
    {
        TopFinalRackProcessor p; with ({ { "rackIn", 0 } }) (p); Run r (p); lat = p.getLatencySamples();
        auto g = song (-6); r.go (2.0, g);
        double err = 0; for (size_t i = (size_t) lat; i < r.L.size(); ++i) err = std::max (err, (double) std::abs (r.L[i] - g ((int) (i - (size_t) lat), 0)));
        report ("Rack apagado = mezcla original (solo la latencia)", err < 1e-6, "lat " + juce::String (lat) + " muestras, err " + juce::String (err, 9));
    }
    {
        TopFinalRackProcessor p; with ({}, true) (p); Run r (p);
        r.go (1.0, [] (int i, int) { return i == 2000 ? 0.5f : 0.0f; });
        size_t pk = 0; for (size_t i = 0; i < r.L.size(); ++i) if (std::abs (r.L[i]) > std::abs (r.L[pk])) pk = i;
        report ("Latencia informada = retraso real (equipos apagados)", (int) pk - 2000 == lat, "pico en " + juce::String ((int) pk - 2000));
    }
    // ---------------------------------------------------------------- neutral
    {
        const double g1 = gainAt (with ({ { "p_in", 0 }, { "e_in", 0 }, { "c_in", 0 }, { "t_in", 0 }, { "k_in", 0 } }), 1000, -20);
        report ("Solo limitador sin empuje: 1 kHz a -20 dB sin cambio", std::abs (g1) < 0.05, juce::String (g1, 3) + " dB");
        const double g2 = gainAt ({}, 1000, -20);
        report ("Inicio: 1 kHz a -20 dB casi sin cambio", std::abs (g2) < 0.6, juce::String (g2, 3) + " dB");
        const double g3 = gainAt ({}, 60, -20), g4 = gainAt ({}, 12000, -20);
        report ("Inicio: respuesta casi plana (60 Hz y 12 kHz)", std::abs (g3 - g2) < 1.0 && std::abs (g4 - g2) < 0.8, juce::String (g3 - g2, 2) + " / " + juce::String (g4 - g2, 2) + " dB");
    }
    // ---------------------------------------------------------------- PREP-1
    {
        auto side = [] (double hz) { return Gen ([hz] (int i, int c) { const float s = 0.1f * (float) std::sin (TWO_PI * hz * i / SR); return c == 0 ? s : -s; }); };
        auto sideLevel = [&] (double hz, Setup st)
        {
            TopFinalRackProcessor p; st (p); Run r (p); r.go (1.5, side (hz));
            std::vector<float> S (r.L.size()); for (size_t i = 0; i < S.size(); ++i) S[i] = 0.5f * (r.L[i] - r.R[i]);
            return level (S, hz, 1.0, 1.45) - 20 * std::log10 (0.1);
        };
        const auto st = with ({ { "p_in", 1 }, { "p_mono", 120 } }, true);
        const double lo = sideLevel (40, st), hi = sideLevel (1000, st);
        report ("PREP-1: graves en mono quita el Side a 40 Hz", lo < -18.0, juce::String (lo, 1) + " dB");
        report ("PREP-1: el Side a 1 kHz queda igual", std::abs (hi) < 0.3, juce::String (hi, 2) + " dB");
        const double w = sideLevel (1000, with ({ { "p_in", 1 }, { "p_width", 150 } }, true));
        report ("PREP-1: ancho 150 % sube el Side +3.5 dB", std::abs (w - 3.52) < 0.3, juce::String (w, 2) + " dB");
    }
    // ---------------------------------------------------------------- PEQ-2
    {
        const auto base = std::vector<std::pair<const char*, float>> { { "e_in", 1 }, { "e_tube", 0 } };
        auto st = [&] (std::vector<std::pair<const char*, float>> x) { auto v = base; v.insert (v.end(), x.begin(), x.end()); return with (v, true); };
        const double b60 = gainAt (st ({ { "e_lf", 2 }, { "e_lb", 5 } }), 40, -24);
        report ("PEQ-2: BOOST 5 a 60 Hz sube los graves", b60 > 4.0, juce::String (b60, 2) + " dB a 40 Hz");
        const double dipB = gainAt (st ({ { "e_lf", 2 }, { "e_lb", 5 }, { "e_la", 4 } }), 160, -24), lowB = gainAt (st ({ { "e_lf", 2 }, { "e_lb", 5 }, { "e_la", 4 } }), 25, -24);
        report ("PEQ-2: BOOST + ATTEN = subida abajo y cuenca encima", lowB > 0.5 && dipB < -1.0, juce::String (lowB, 2) + " dB a 25 Hz, " + juce::String (dipB, 2) + " dB a 160 Hz");
        const double hb = gainAt (st ({ { "e_hf", 4 }, { "e_hb", 4 } }), 10000, -24);
        report ("PEQ-2: campana de agudos +4 a 10 kHz", std::abs (hb - 4.0) < 0.4, juce::String (hb, 2) + " dB");
        const double ha = gainAt (st ({ { "e_haf", 1 }, { "e_ha", 5 } }), 18000, -24);
        report ("PEQ-2: ATTEN de agudos baja arriba", ha < -3.0, juce::String (ha, 2) + " dB a 18 kHz");
        const double tubeLo = gainAt (with ({ { "e_in", 1 }, { "e_tube", 10 } }, true), 1000, -30);
        report ("PEQ-2: TUBO al maximo no cambia el volumen en nivel bajo", std::abs (tubeLo) < 0.3, juce::String (tubeLo, 2) + " dB");
        TopFinalRackProcessor p; with ({ { "e_in", 1 }, { "e_tube", 10 } }, true) (p); Run r (p); r.go (1.5, sine (200, dbAmp (-3)));
        const double h2 = level (r.L, 400, 1.0, 1.45) - level (r.L, 200, 1.0, 1.45);
        report ("PEQ-2: TUBO alto da 2do armonico", h2 > -55 && h2 < -15, juce::String (h2, 1) + " dB");
    }
    // ---------------------------------------------------------------- BC-2
    {
        const auto c = [] (float thr, float lvl, float sc, double hz = 1000) { return gainAt (with ({ { "c_in", 1 }, { "c_thr", thr }, { "c_sc", sc }, { "c_ratio", 1 } }, true), hz, lvl); };
        const double g0 = c (-10, -20, 20), g1 = c (-10, -2, 20);
        report ("BC-2: debajo del umbral no comprime", std::abs (g0) < 0.1, juce::String (g0, 2) + " dB");
        report ("BC-2: 8 dB sobre el umbral a 2:1 baja ~3-4 dB", g1 < -2.5 && g1 > -5.5, juce::String (g1, 2) + " dB");
        const double s0 = c (-20, -6, 20, 45), s1 = c (-20, -6, 200, 45);
        report ("BC-2: filtro de cadena lateral: el 808 no manda", s1 > s0 + 4.0, juce::String (s0, 2) + " -> " + juce::String (s1, 2) + " dB");
    }
    // ---------------------------------------------------------------- TM-30
    {
        auto h3 = [] (float lvl, float bias)
        {
            TopFinalRackProcessor p; with ({ { "t_in", 1 }, { "t_lvl", lvl }, { "t_bias", bias } }, true) (p); Run r (p); r.go (1.5, sine (300, dbAmp (-6)));
            return level (r.L, 900, 1.0, 1.45) - level (r.L, 300, 1.0, 1.45);
        };
        const double a = h3 (0, 0), b = h3 (10, 0), sub = h3 (6, -100), over = h3 (6, 100);
        report ("TM-30: mas NIVEL = mas 3er armonico", b > a + 6.0, juce::String (a, 1) + " -> " + juce::String (b, 1) + " dB");
        report ("TM-30: sub-bias distorsiona mas que sobre-bias", sub > over + 2.0, juce::String (sub, 1) + " / " + juce::String (over, 1) + " dB");
        const double lo = gainAt (with ({ { "t_in", 1 }, { "t_lvl", 10 } }, true), 100, -3), hi = gainAt (with ({ { "t_in", 1 }, { "t_lvl", 10 } }, true), 10000, -3);
        report ("TM-30: los agudos se comprimen antes que los graves", hi < lo - 0.5, juce::String (lo, 2) + " dB a 100 Hz, " + juce::String (hi, 2) + " dB a 10 kHz");
        const double b15 = gainAt (with ({ { "t_in", 1 }, { "t_spd", 0 }, { "t_lvl", -6 } }, true), 48, -30), b30 = gainAt (with ({ { "t_in", 1 }, { "t_spd", 1 }, { "t_lvl", -6 } }, true), 85, -30);
        report ("TM-30: golpe de cabeza (15 ips a 48 Hz, 30 ips a 85 Hz)", b15 > 0.8 && b30 > 0.4, juce::String (b15, 2) + " / " + juce::String (b30, 2) + " dB");
    }
    // ---------------------------------------------------------------- limitador y techo
    auto loudRun = [] (Setup s, float inDb, double secs = 6.0)
    {
        auto p = std::make_unique<TopFinalRackProcessor>(); if (s) s (*p); auto r = std::make_unique<Run> (*p); r->go (secs, song (inDb));
        return std::make_pair (std::move (p), std::move (r));
    };
    {
        struct Case { const char* n; std::vector<std::pair<const char*, float>> v; };
        const std::vector<Case> cases {
            { "Golpe, empuje +12", { { "l_push", 12 } } },
            { "Transparente, empuje +12", { { "l_push", 12 }, { "l_style", 0 } } },
            { "Denso, empuje +18, ataque 0.5 ms", { { "l_push", 18 }, { "l_style", 2 }, { "l_att", 0.5f } } },
            { "Ataque 5 ms, soltado 1 s, enlace 0", { { "l_push", 12 }, { "l_att", 5 }, { "l_rel", 1000 }, { "l_link", 0 } } },
            { "Techo -0.3, todo encendido, nivel cinta +8", { { "l_push", 14 }, { "l_ceil", -0.3f }, { "t_lvl", 8 } } },
            { "Sin recortador, empuje +15", { { "l_push", 15 }, { "k_in", 0 } } } };
        for (auto& cs : cases)
        {
            auto [p, r] = loudRun (with (cs.v), -2);
            const float ceil = p->param ("l_ceil");
            float pk; const bool fin = finite (r->L, pk);
            const float tp = truePeakDb (r->L, r->R, (size_t) SR);
            const float sp = 20.0f * std::log10 (pk);
            report ((juce::String ("LM-4 techo (") + cs.n + ")").toRawUTF8(), fin && tp <= ceil + 0.1f && sp <= ceil + 0.01f,
                    "TP " + juce::String (tp, 2) + " / pico " + juce::String (sp, 2) + " dB (techo " + juce::String (ceil, 1) + ")");
        }
        float last = -100; bool mono = true; juce::String info;
        for (float push : { 0.0f, 4.0f, 8.0f, 12.0f })
        {
            auto [p, r] = loudRun (with ({ { "l_push", push } }), -8);
            const float l = lufs (r->L, r->R, (size_t) SR);
            info << juce::String (l, 1) << " ";
            if (l < last + 1.0f) mono = false;
            last = l;
        }
        report ("LM-4: mas EMPUJE = mas sonoridad (LUFS)", mono, info);
        // reparto: con REPARTO 0 el recortador hace casi todo y el limitador casi nada
        {
            auto [p, r] = loudRun (with ({ { "l_push", 10 }, { "k_rep", 0 } }), -4, 4.0);
            const float g0 = p->limGr.load();
            auto [p2, r2] = loudRun (with ({ { "l_push", 10 }, { "k_rep", 6 } }), -4, 4.0);
            const float g6 = p2->limGr.load();
            report ("CL-1: REPARTO 0 deja poco al limitador, 6 le deja mas", g0 < 0.7f && g6 > g0 + 1.0f, juce::String (g0, 2) + " / " + juce::String (g6, 2) + " dB de GR");
        }
    }
    // ---------------------------------------------------------------- igualar volumen y ajustar al objetivo
    {
        auto [p, r] = loudRun (with ({ { "l_push", 10 }, { "o_match", 1 } }), -10, 10.0);
        const float li = lufs (r->L, r->R, (size_t) (6 * SR));
        std::vector<float> L, R; auto g = song (-10); for (size_t i = (size_t) (6 * SR); i < r->L.size(); ++i) { L.push_back (g ((int) i, 0)); R.push_back (g ((int) i, 1)); }
        const float lo = lufs (L, R);
        report ("IGUALAR: el master suena tan fuerte como la mezcla", std::abs (li - lo) < 1.0f, juce::String (li, 1) + " vs " + juce::String (lo, 1) + " LUFS");
    }
    {
        TopFinalRackProcessor p; with ({ { "o_target", 2 } }) (p); Run r (p); r.go (8.0, song (-10));
        const float before = p.outMeter.integrated.load();
        const float moved = p.nudgeToTarget();
        Run r2 (p); r2.go (8.0, song (-10));
        const float after = p.outMeter.integrated.load();
        moved == moved ? (void) 0 : (void) 0;
        Run r3 (p); p.nudgeToTarget(); r3.go (8.0, song (-10));
        const float after2 = p.outMeter.integrated.load();
        report ("AJUSTAR acerca la sonoridad al objetivo (-9)", std::abs (after2 + 9.0f) < std::abs (before + 9.0f) && std::abs (after2 + 9.0f) < 1.0f,
                juce::String (before, 1) + " -> " + juce::String (after, 1) + " -> " + juce::String (after2, 1) + " LUFS (empuje " + juce::String (p.param ("l_push"), 1) + " dB)");
    }
    // ---------------------------------------------------------------- presets
    {
        TopFinalRackProcessor q;
        for (int k = 0; k < q.getNumPrograms(); ++k)
        {
            auto [p, r] = loudRun ([k] (TopFinalRackProcessor& x) { x.setCurrentProgram (k); }, -8, 5.0);
            float pk; const bool fin = finite (r->L, pk);
            const float tp = truePeakDb (r->L, r->R, (size_t) SR), l = lufs (r->L, r->R, (size_t) SR);
            const float ceil = p->param ("l_ceil");
            const bool limOn = p->param ("l_in") > 0.5f;
            report (("Preset " + p->getProgramName (k)).toRawUTF8(), fin && (! limOn || tp <= ceil + 0.1f), juce::String (l, 1) + " LUFS, TP " + juce::String (tp, 2));
        }
    }
    // ---------------------------------------------------------------- estado
    {
        TopFinalRackProcessor a; a.setCurrentProgram (1); setP (a, "l_push", 9.3f);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        TopFinalRackProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        report ("El estado se guarda y se recupera", std::abs (b.param ("l_push") - 9.3f) < 0.05f && b.getCurrentProgram() == 1, juce::String (b.param ("l_push"), 2));
    }
    // ---------------------------------------------------------------- consumo
    {
        TopFinalRackProcessor p; p.setCurrentProgram (1); Run r (p);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        r.go (10.0, song (-6));
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        report ("Consumo (10 s de audio)", true, juce::String (ms / 100.0, 1) + " % de un nucleo");
    }
    {
        TopFinalRackProcessor p; p.setPlayConfigDetails (2, 2, SR, BS); p.prepareToPlay (SR, BS);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        ed.reset();
        report ("Abrir y cerrar la ventana", true, juce::String (ms, 0) + " ms");
    }
    std::printf ("\n%s (%d fallos)\n", fails == 0 ? "TODO OK" : "HAY FALLOS", fails);
    return fails == 0 ? 0 : 1;
}
