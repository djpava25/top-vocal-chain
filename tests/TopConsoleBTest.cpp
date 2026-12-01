// Pruebas de Top Console B 2.0: transparencia, preamp, filtros, EQ (B / marron / negro), compresor B y E, de-esser,
// gate, expansor, routing al sidechain, sidechain externo, fader VCA (armonicos y recorte), ruido, variacion,
// cut, HQ, presets y estado. Los valores esperados salen de las especificaciones publicadas del hardware.
#include "TopConsoleBProcessor.h"
#include "TopConsoleBEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-46s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 44100.0;
using Stereo = std::pair<std::vector<float>, std::vector<float>>;

static void setP (TopConsoleBProcessor& p, const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static Stereo run (TopConsoleBProcessor& p, const Stereo& in, const Stereo* sc = nullptr)
{
    p.prepareToPlay (SR, 512);
    const int ch = p.getTotalNumInputChannels();
    juce::AudioBuffer<float> b (std::max (2, ch), 512);
    Stereo out;
    for (size_t pos = 0; pos + 512 <= in.first.size(); pos += 512)
    {
        b.clear();
        for (int i = 0; i < 512; ++i)
        {
            b.setSample (0, i, in.first[pos + (size_t) i]); b.setSample (1, i, in.second[pos + (size_t) i]);
            if (sc != nullptr && ch >= 4) { b.setSample (2, i, sc->first[pos + (size_t) i]); b.setSample (3, i, sc->second[pos + (size_t) i]); }
        }
        juce::MidiBuffer m; p.processBlock (b, m);
        for (int i = 0; i < 512; ++i) { out.first.push_back (b.getSample (0, i)); out.second.push_back (b.getSample (1, i)); }
    }
    return out;
}
static Stereo sine (double hz, float amp, double secs)
{
    Stereo s;
    for (int i = 0; i < (int) (SR * secs); ++i) { const float v = amp * (float) std::sin (6.283185307 * hz * i / SR); s.first.push_back (v); s.second.push_back (v); }
    return s;
}
static float tone (const std::vector<float>& x, double hz, double t0, double t1)
{
    double re = 0, im = 0; const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (int i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (6.283185307 * (i - a) / (b - a)); re += x[(size_t) i] * w * std::cos (6.283185307 * hz * i / SR); im += x[(size_t) i] * w * std::sin (6.283185307 * hz * i / SR); }
    return (float) (20 * std::log10 (std::sqrt (re * re + im * im) / (b - a) * 4 + 1e-12));
}
static float rms (const std::vector<float>& x, double t0, double t1)
{
    double e = 0; int n = 0;
    for (int i = (int) (t0 * SR); i < (int) (t1 * SR) && i < (int) x.size(); ++i) { e += (double) x[(size_t) i] * x[(size_t) i]; ++n; }
    return (float) (10 * std::log10 (e / std::max (1, n) + 1e-14));
}
// respuesta analogica de una campana (para comparar la curva digital cerca de 20 kHz)
static float analogPeak (double f, double f0, double Q, double dB)
{
    const double A = std::pow (10.0, dB / 40.0); const std::complex<double> s (0, f / f0);
    return (float) (20 * std::log10 (std::abs ((s * s + s * (A / Q) + 1.0) / (s * s + s / (A * Q) + 1.0))));
}
static float shelf1High (double f, double f0, double dB)
{
    const double r = std::pow (10.0, dB / 40.0); const std::complex<double> s (0, f / f0);
    return (float) (20 * std::log10 (std::abs ((r * s + 1.0) / (s / r + 1.0))));
}
// senal armada por tramos: { duracion, amplitud, Hz, caida en s (0 = sin caida) }
struct Part { double len; float amp; double hz; double decay = 0; };
static Stereo seq (const std::vector<Part>& parts)
{
    Stereo s;
    for (const auto& pt : parts)
        for (int i = 0; i < (int) (pt.len * SR); ++i)
        {
            const double t = i / SR;
            const float v = pt.amp * (float) (std::sin (6.283185307 * pt.hz * t) * (pt.decay > 0 ? std::exp (-t / pt.decay) : 1.0));
            s.first.push_back (v); s.second.push_back (v);
        }
    while (s.first.size() % 512 != 0) { s.first.push_back (0); s.second.push_back (0); }
    return s;
}
static float peakDb (const std::vector<float>& x, double t0, double t1)
{
    float m = 0; for (int i = (int) (t0 * SR); i < (int) (t1 * SR) && i < (int) x.size(); ++i) m = std::max (m, std::abs (x[(size_t) i]));
    return tcb::g2dB (m);
}
static double onsetOf (const std::vector<float>& x, double from = 0)
{
    for (size_t i = (size_t) (from * SR); i < x.size(); ++i) if (std::abs (x[i]) > 1.0e-3f) return (double) i / SR;
    return from;
}
// golpe: pico de los primeros ms comparado con el pico del sonido ya sostenido
static float punch (const std::vector<float>& x, double from, double ms, double startMs = 0)
{
    const double on = onsetOf (x, from);
    return peakDb (x, on + startMs / 1000.0, on + ms / 1000.0) - peakDb (x, on + 0.25, on + 0.35);
}
struct FakeHead : juce::AudioPlayHead
{
    double bpm = 120;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setIsPlaying (true); return i; }
};
static float diff (TopConsoleBProcessor& p, double hz, float amp = 0.1f)
{
    auto in = sine (hz, amp, 1.0);
    return tone (run (p, in).first, hz, 0.4, 0.9) - tone (in.first, hz, 0.4, 0.9);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    // --render entrada.wav salida.wav preset [motor]: pasa un archivo por el plugin (para escuchar presets)
    if (argc > 4 && juce::String (argv[1]) == "--render")
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (juce::File (argv[2])));
        if (rd == nullptr) { std::printf ("no pude leer %s\n", argv[2]); return 1; }
        const int len = (int) rd->lengthInSamples;
        juce::AudioBuffer<float> in (2, len); rd->read (&in, 0, len, 0, true, true);
        TopConsoleBProcessor p; p.setCurrentProgram (juce::String (argv[4]).getIntValue());
        for (int k = 5; k < argc; ++k)          // ajustes extra: id=valor (o solo un numero = motor)
        {
            const juce::String arg (argv[k]);
            if (arg.containsChar ('=')) setP (p, arg.upToFirstOccurrenceOf ("=", false, false), arg.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
            else setP (p, "motor", arg.getFloatValue());
        }
        p.prepareToPlay (rd->sampleRate, 512);
        juce::AudioBuffer<float> blk (2, 512); juce::MidiBuffer m;
        p.processBlock (blk, m);                                  // fija la latencia del motor elegido
        p.prepareToPlay (rd->sampleRate, 512);
        const int lat = p.getLatencySamples();
        juce::AudioBuffer<float> out (2, len);
        for (int pos = 0; pos < len + lat; pos += 512)
        {
            blk.clear();
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) if (pos + i < len) blk.setSample (c, i, in.getSample (c, pos + i));
            p.processBlock (blk, m);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) { const int o = pos + i - lat; if (o >= 0 && o < len) out.setSample (c, o, blk.getSample (c, i)); }
        }
        juce::File f (argv[3]); f.deleteFile();
        std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), rd->sampleRate, 2, 32, {}, 0));
        if (w == nullptr) return 1;
        os.release();
        w->writeFromAudioSampleBuffer (out, 0, len);
        std::printf ("%s -> %s (preset %s: %s, latencia %d)\n", argv[2], argv[3], argv[4], p.getProgramName (p.getCurrentProgram()).toRawUTF8(), lat);
        return 0;
    }
    if (argc > 1 && juce::String (argv[1]) == "--bench")       // uso de CPU: motor clasico y Motor HM
    {
        for (int motor = 0; motor < 2; ++motor)
        {
            TopConsoleBProcessor p; p.setCurrentProgram (motor ? 17 : 12);
            p.prepareToPlay (48000, 512);
            juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; juce::Random r;
            const int blocks = 48000 * 20 / 512;
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            for (int k = 0; k < blocks; ++k)
            {
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, (r.nextFloat() - 0.5f) * 0.4f);
                p.processBlock (b, m);
            }
            const double sec = (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0;
            std::printf ("%s: 20 s de audio en %.3f s (%.2f %% de un nucleo)\n", motor ? "Motor HM" : "Clasico", sec, 100.0 * sec / 20.0);
        }
        return 0;
    }
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        TopConsoleBProcessor p;
        p.setCurrentProgram (argc > 3 ? juce::String (argv[3]).getIntValue() : 2);
        juce::Random r (3); Stereo n; for (int i = 0; i < 44100; ++i) { const float v = (r.nextFloat() - 0.5f) * 0.4f; n.first.push_back (v); n.second.push_back (v); }
        run (p, n);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        if (auto* te = dynamic_cast<TopConsoleBEditor*> (ed.get())) for (int i = 0; i < 10; ++i) te->tickNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("snapshot -> %s\n", f.getFullPathName().toRawUTF8());
        return 0;
    }

    // 1. por defecto: canal limpio, solo el color minimo del VCA (como el aparato a nivel de linea)
    {
        TopConsoleBProcessor p; auto in = sine (440, 0.2f, 1.0);
        auto out = run (p, in);
        const float lv = tone (out.first, 440, 0.4, 0.9) - tone (in.first, 440, 0.4, 0.9);
        const float h2 = tone (out.first, 880, 0.4, 0.9) - tone (out.first, 440, 0.4, 0.9), h3 = tone (out.first, 1320, 0.4, 0.9) - tone (out.first, 440, 0.4, 0.9);
        report ("Por defecto: casi transparente", std::abs (lv) < 0.02f && h2 < -50.0f && h3 < -70.0f,
                juce::String (lv, 3) + " dB, 2o " + juce::String (h2, 1) + " / 3o " + juce::String (h3, 1) + " dB");
    }
    // 2. preamp: armonicos con volumen compensado
    {
        TopConsoleBProcessor p; setP (p, "drive", 100);
        auto in = sine (100, 0.3f, 1.0);
        auto o = run (p, in);
        const float h3 = tone (o.first, 300, 0.4, 0.9) - tone (o.first, 100, 0.4, 0.9), h2 = tone (o.first, 200, 0.4, 0.9) - tone (o.first, 100, 0.4, 0.9);
        const float lv = rms (o.first, 0.4, 0.9) - rms (in.first, 0.4, 0.9);
        report ("Preamp: armonicos y nivel parecido", std::max (h2, h3) > -40 && std::abs (lv) < 2.5f, "2o " + juce::String (h2, 1) + " / 3o " + juce::String (h3, 1) + " dB, nivel " + juce::String (lv, 1));
    }
    // 2b. el transformador satura primero los graves
    {
        TopConsoleBProcessor a; setP (a, "drive", 35);
        const auto lo = run (a, sine (60, 0.3f, 1.0));
        TopConsoleBProcessor b; setP (b, "drive", 35);
        const auto hi = run (b, sine (1000, 0.3f, 1.0));
        const float d60 = tone (lo.first, 180, 0.4, 0.9) - tone (lo.first, 60, 0.4, 0.9), d1k = tone (hi.first, 3000, 0.4, 0.9) - tone (hi.first, 1000, 0.4, 0.9);
        report ("Preamp: mas distorsion en graves", d60 > d1k + 6.0f, "3o en 60 Hz " + juce::String (d60, 1) + " / en 1 kHz " + juce::String (d1k, 1) + " dB");
    }
    // 2c. el DRIVE se oye: color que crece paso a paso con el volumen igualado (voz sintetica con vocales y consonantes)
    {
        juce::Random r (11); Stereo v;
        for (int i = 0; i < (int) (SR * 2.0); ++i)
        {
            const double t = i / SR, env = 0.5 + 0.5 * std::sin (6.283185307 * 3.0 * t);
            const float s1 = (float) (env * (0.12 * std::sin (6.283185307 * 180 * t) + 0.06 * std::sin (6.283185307 * 360 * t) + 0.03 * std::sin (6.283185307 * 720 * t)
                                     + 0.015 * std::sin (6.283185307 * 2600 * t)) + 0.004 * (r.nextFloat() - 0.5f));
            v.first.push_back (s1); v.second.push_back (s1);
        }
        auto colour = [&v] (float drv)
        {
            TopConsoleBProcessor q; setP (q, "drive", drv);
            const auto o = run (q, v);
            // armonicos nuevos: energia en 540 Hz (3o de 180 que no existe en la entrada) relativa a la fundamental
            return std::make_pair (tone (o.first, 540, 0.8, 1.8) - tone (o.first, 180, 0.8, 1.8), rms (o.first, 0.8, 1.8) - rms (v.first, 0.8, 1.8));
        };
        const auto c30 = colour (30), c60 = colour (60), c100 = colour (100);
        report ("DRIVE: el color se oye y crece paso a paso", c30.first > -50.0f && c60.first > c30.first + 6.0f && c100.first > c60.first + 4.0f
                && std::abs (c30.second) < 1.0f && std::abs (c60.second) < 1.5f && std::abs (c100.second) < 2.5f,
                "3er armonico 30/60/100: " + juce::String (c30.first, 1) + " / " + juce::String (c60.first, 1) + " / " + juce::String (c100.first, 1)
                + " dB; volumen " + juce::String (c30.second, 1) + " / " + juce::String (c60.second, 1) + " / " + juce::String (c100.second, 1));
    }
    // 3. filtros
    {
        TopConsoleBProcessor a; setP (a, "hpf", 200); setP (a, "eq_type", 2);
        report ("HPF negro 200 Hz: 18 dB/oct", diff (a, 50) < -32.0f, juce::String (diff (a, 50), 1) + " dB en 50 Hz");
        TopConsoleBProcessor a2; setP (a2, "hpf", 200);
        const float d12 = diff (a2, 50);
        report ("HPF B 200 Hz: 12 dB/oct", d12 < -20.0f && d12 > -28.0f, juce::String (d12, 1) + " dB en 50 Hz");
        TopConsoleBProcessor b; setP (b, "lpf", 4000);
        report ("LPF 4 kHz", diff (b, 12000) < -15.0f, juce::String (diff (b, 12000), 1) + " dB en 12 kHz");
        TopConsoleBProcessor c; setP (c, "hpf", 200); setP (c, "filt_in", 0);
        report ("FILT IN apagado", std::abs (diff (c, 50)) < 0.05f, juce::String (diff (c, 50), 2) + " dB");
    }
    // 4. EQ
    {
        TopConsoleBProcessor a; setP (a, "lmf_g", 10); setP (a, "lmf_f", 1000); setP (a, "lmf_q", 1);
        report ("LMF +10 dB en 1 kHz", std::abs (diff (a, 1000) - 10) < 0.3f, juce::String (diff (a, 1000), 2) + " dB");
        TopConsoleBProcessor b; setP (b, "hmf_g", -12); setP (b, "hmf_f", 3000); setP (b, "hmf_q", 2);
        report ("HMF -12 dB en 3 kHz", std::abs (diff (b, 3000) + 12) < 0.3f, juce::String (diff (b, 3000), 2) + " dB");
        TopConsoleBProcessor c; setP (c, "lf_g", 8); setP (c, "lf_f", 100);
        report ("LF shelf +8 dB", diff (c, 40) > 6.5f, juce::String (diff (c, 40), 1) + " dB en 40 Hz");
        TopConsoleBProcessor d; setP (d, "lf_g", 8); setP (d, "lf_f", 100); setP (d, "lf_bell", 1);
        report ("LF en campana: no sube los subgraves", diff (d, 25) < diff (c, 25) - 3.0f, juce::String (diff (d, 25), 1) + " dB en 25 Hz");
        TopConsoleBProcessor e; setP (e, "hf_g", 10); setP (e, "hf_f", 8000); setP (e, "eq_type", 2);
        report ("HF shelf negro +10 dB (12 dB/oct)", diff (e, 15000) > 8.5f, juce::String (diff (e, 15000), 1) + " dB en 15 kHz");
        TopConsoleBProcessor e2; setP (e2, "hf_g", 10); setP (e2, "hf_f", 8000);
        const float sB = diff (e2, 15000), sB4 = diff (e2, 4000), aB = shelf1High (15000, 8000, 10), aB4 = shelf1High (4000, 8000, 10);
        report ("HF shelf B +10 dB (6 dB/oct, como el analogico)", std::abs (sB - aB) < 0.4f && std::abs (sB4 - aB4) < 0.3f,
                juce::String (sB, 1) + " dB en 15 kHz (analogico " + juce::String (aB, 1) + "), " + juce::String (sB4, 1) + " en 4 kHz (" + juce::String (aB4, 1) + ")");
    }
    // 4b. tipos de EQ: rangos, Q, campanas y curva cerca de 20 kHz
    {
        TopConsoleBProcessor a; setP (a, "lmf_g", 18); setP (a, "lmf_f", 1000); setP (a, "eq_type", 2);
        TopConsoleBProcessor b; setP (b, "lmf_g", 18); setP (b, "lmf_f", 1000);
        const float gn = diff (a, 1000), gb = diff (b, 1000);
        report ("Negro +-18 dB, B y marron +-15 dB", std::abs (gn - 18) < 0.3f && std::abs (gb - 15) < 0.3f, juce::String (gn, 2) + " / " + juce::String (gb, 2) + " dB");
        TopConsoleBProcessor c; setP (c, "hmf_g", 12); setP (c, "hmf_f", 2000); setP (c, "hmf_q", 4); setP (c, "eq_type", 2);
        TopConsoleBProcessor d; setP (d, "hmf_g", 12); setP (d, "hmf_f", 2000); setP (d, "hmf_q", 4);
        const float qn = diff (c, 2600), qb = diff (d, 2600);
        report ("Q hasta 4 solo en negro", qn < qb - 2.0f, juce::String (qn, 1) + " vs " + juce::String (qb, 1) + " dB en 2.6 kHz");
        TopConsoleBProcessor e; setP (e, "lmf_g", 10); setP (e, "lmf_f", 1000);
        TopConsoleBProcessor f; setP (f, "lmf_g", -10); setP (f, "lmf_f", 1000);
        const float up = diff (e, 1500), dn = diff (f, 1500);
        report ("Q constante: el corte es espejo del realce", std::abs (up + dn) < 0.3f, juce::String (up, 2) + " / " + juce::String (dn, 2) + " dB");
        TopConsoleBProcessor g; setP (g, "lf_g", 12); setP (g, "lf_f", 200); setP (g, "lf_bell", 1);
        TopConsoleBProcessor h; setP (h, "lf_g", 12); setP (h, "lf_f", 200); setP (h, "lf_bell", 1); setP (h, "eq_type", 2);
        const float bB = diff (g, 100), bN = diff (h, 100), eB = analogPeak (100, 200, 0.8, 12), eN = analogPeak (100, 200, 1.3, 12);
        report ("Campana Q 0.8 (B) y 1.3 (negro)", std::abs (bB - eB) < 0.4f && std::abs (bN - eN) < 0.4f,
                juce::String (bB, 1) + " (esperado " + juce::String (eB, 1) + "), " + juce::String (bN, 1) + " (" + juce::String (eN, 1) + ")");
        TopConsoleBProcessor k; setP (k, "hf_g", 12); setP (k, "hf_f", 16000); setP (k, "hf_bell", 1); setP (k, "eq_type", 2);
        const float at16 = diff (k, 16000), at20 = diff (k, 20000), an20 = analogPeak (20000, 16000, 1.3, 12);
        report ("Campana en 16 kHz sin aplastarse", std::abs (at16 - 12) < 0.5f && std::abs (at20 - an20) < 1.5f,
                juce::String (at16, 1) + " dB en 16k, " + juce::String (at20, 1) + " en 20k (analogico " + juce::String (an20, 1) + ")");
    }
    // 5. compresor, de-esser
    {
        TopConsoleBProcessor a; setP (a, "c_ratio", 4); setP (a, "c_thr", -30);
        auto in = sine (200, 0.5f, 1.5);
        auto o = run (a, in);
        const float d = tone (o.first, 200, 1.0, 1.4) - tone (in.first, 200, 1.0, 1.4);
        report ("Compresor 4:1 comprime", d < -10.0f && a.compGr() > 10.0f, juce::String (d, 1) + " dB, GR " + juce::String (a.compGr(), 1));
        TopConsoleBProcessor b; setP (b, "c_ratio", 8); setP (b, "c_thr", -30);
        const float dInf = tone (run (b, in).first, 200, 1.0, 1.4) - tone (in.first, 200, 1.0, 1.4);
        report ("Ratio infinito limita mas", dInf < d - 3.0f, juce::String (dInf, 1) + " dB");
        // de-esser: una "s" fuerte baja todo, una voz grave no
        TopConsoleBProcessor c; setP (c, "c_ratio", 9); setP (c, "c_thr", -30);
        auto ess = sine (7000, 0.3f, 1.0), low = sine (300, 0.3f, 1.0);
        const float de = tone (run (c, ess).first, 7000, 0.5, 0.9) - tone (ess.first, 7000, 0.5, 0.9);
        TopConsoleBProcessor c2; setP (c2, "c_ratio", 9); setP (c2, "c_thr", -30);
        const float dl = tone (run (c2, low).first, 300, 0.5, 0.9) - tone (low.first, 300, 0.5, 0.9);
        report ("Modo ds: baja la sibilancia, no la voz", de < -4.0f && dl > -1.0f, juce::String (de, 1) + " dB en 7k, " + juce::String (dl, 2) + " dB en 300");
    }
    // 5b. dinamica E: ratio real, rodilla, ataque segun el programa, release log/lineal, make-up
    {
        auto lvlOut = [] (float amp, std::function<void (TopConsoleBProcessor&)> cfg)
        {
            TopConsoleBProcessor p; cfg (p);
            return tone (run (p, sine (200, amp, 1.5)).first, 200, 1.0, 1.4);
        };
        auto e4 = [] (TopConsoleBProcessor& p) { setP (p, "dyn_type", 1); setP (p, "c_ratio_e", 4); setP (p, "c_thr", -36); };
        const float o1 = lvlOut (0.1f, e4), o2 = lvlOut (0.316f, e4);
        report ("E: ratio 4:1 real (10 dB -> 2.5 dB)", std::abs ((o2 - o1) - 2.5f) < 0.5f, juce::String (o2 - o1, 2) + " dB");
        tcb::Params pe; pe.dynType = tcb::DynE; pe.ratioE = 4; pe.thr = -20;
        auto grAt = [] (tcb::Params q, float amp)
        {
            tcb::CompressorE c; c.prepare (SR);
            for (int i = 0; i < (int) SR; ++i) { const float v = amp * (float) std::sin (6.283185307 * 200 * i / SR); c.step (v, v, q); }
            return c.gr;
        };
        tcb::Params hk = pe; hk.hardKnee = true;
        const float soft = grAt (pe, 0.1f), hard = grAt (hk, 0.1f);
        report ("E: rodilla suave / dura en el umbral", soft > 0.6f && soft < 1.6f && hard < 0.4f, juce::String (soft, 2) + " / " + juce::String (hard, 2) + " dB");
        tcb::Params lr = hk; lr.ratioE = 100; lr.linRel = true;
        tcb::Params nr = hk; nr.ratioE = 100;
        const float gLin = grAt (lr, 0.4f), gNor = grAt (nr, 0.4f);
        report ("E: LIN REL sube el umbral 6 dB", std::abs ((gNor - gLin) - 6.0f) < 0.6f, juce::String (gNor, 1) + " vs " + juce::String (gLin, 1) + " dB");
        // ataque: tiempo hasta el 90 % de la reduccion
        auto attackMs = [] (tcb::Params q, float from, float to)
        {
            tcb::CompressorE c; c.prepare (SR);
            for (int i = 0; i < (int) (SR * 0.5); ++i) { const float v = from * (float) std::sin (6.283185307 * 1000 * i / SR); c.step (v, v, q); }
            const float g0 = c.gr; float gEnd = g0;
            { tcb::CompressorE c2 = c; for (int i = 0; i < (int) (SR * 0.5); ++i) { const float v = to * (float) std::sin (6.283185307 * 1000 * i / SR); c2.step (v, v, q); } gEnd = c2.gr; }
            for (int i = 0; i < (int) (SR * 0.5); ++i)
            {
                const float v = to * (float) std::sin (6.283185307 * 1000 * i / SR); c.step (v, v, q);
                if (c.gr - g0 >= 0.9f * (gEnd - g0)) return 1000.0f * (float) i / (float) SR;
            }
            return 999.0f;
        };
        tcb::Params at = hk; at.ratioE = 100; at.thr = -30;
        tcb::Params af = at; af.fast = true;
        const float big = attackMs (at, 0.0316f, 0.316f), small = attackMs (at, 0.0316f, 0.05f), fast = attackMs (af, 0.0316f, 0.316f);
        report ("E: ataque segun el programa (3-30 ms)", big < 10.0f && small > 12.0f && small < 60.0f,
                "golpe de 20 dB " + juce::String (big, 1) + " ms, cambio de 4 dB " + juce::String (small, 1) + " ms");
        report ("E: ataque rapido (3 ms para 20 dB)", fast < 7.0f, juce::String (fast, 1) + " ms");
        // release: 20 dB de reduccion y silencio; release 1 s
        auto relLeft = [] (tcb::Params q)
        {
            tcb::CompressorE c; c.prepare (SR);
            for (int i = 0; i < (int) (SR * 0.5); ++i) { const float v = 0.316f * (float) std::sin (6.283185307 * 1000 * i / SR); c.step (v, v, q); }
            const float g0 = c.gr;
            for (int i = 0; i < (int) (SR * 0.5); ++i) c.step (0, 0, q);
            return std::make_pair (g0, c.gr);
        };
        tcb::Params rl = at; rl.rel = 1.0f; rl.thr = -30;
        tcb::Params rn = rl; rn.linRel = true; rn.thr = -36;     // con LIN el umbral sube 6 dB: lo compenso para partir de 20 dB
        const auto lg = relLeft (rl), ln = relLeft (rn);
        report ("E: release log y lineal", lg.second < lg.first * 0.35f && std::abs (ln.second - (ln.first - 10.0f)) < 1.5f,
                "log " + juce::String (lg.first, 1) + " -> " + juce::String (lg.second, 1) + " dB, lineal " + juce::String (ln.first, 1) + " -> " + juce::String (ln.second, 1));
        // make-up automatico: bajar el umbral 15 dB no hunde el volumen
        auto thrDrop = [&lvlOut] (int type)
        {
            auto a = [type] (TopConsoleBProcessor& p) { setP (p, "dyn_type", (float) type); setP (p, "c_ratio", 4); setP (p, "c_ratio_e", 4); setP (p, "c_thr", -20); };
            auto b = [type] (TopConsoleBProcessor& p) { setP (p, "dyn_type", (float) type); setP (p, "c_ratio", 4); setP (p, "c_ratio_e", 4); setP (p, "c_thr", -35); };
            return lvlOut (0.5f, b) - lvlOut (0.5f, a);
        };
        const float mB = thrDrop (0), mE = thrDrop (1);
        report ("Make-up automatico (B y E)", mB > -8.0f && mE > -8.0f && mB < -1.0f && mE < -1.0f,
                "bajar el umbral 15 dB: B " + juce::String (mB, 1) + " / E " + juce::String (mE, 1) + " dB (sin make-up seria -11)");
    }
    // 6. gate y expansor
    {
        TopConsoleBProcessor a; setP (a, "g_range", 40); setP (a, "g_thr", -30);
        auto quiet = sine (500, 0.005f, 1.0);
        const float dg = tone (run (a, quiet).first, 500, 0.5, 0.9) - tone (quiet.first, 500, 0.5, 0.9);
        report ("Gate cierra debajo del umbral", dg < -35.0f, juce::String (dg, 1) + " dB");
        TopConsoleBProcessor b; setP (b, "g_range", 40); setP (b, "g_thr", -30);
        auto loud = sine (500, 0.3f, 1.0);
        const float dl = tone (run (b, loud).first, 500, 0.5, 0.9) - tone (loud.first, 500, 0.5, 0.9);
        report ("Gate abierto con senal fuerte", std::abs (dl) < 0.2f, juce::String (dl, 2) + " dB");
        TopConsoleBProcessor c; setP (c, "g_range", 40); setP (c, "g_thr", -30); setP (c, "g_exp", 1);
        auto mid = sine (500, 0.01f, 1.0);   // -40 dBFS pico: 10 dB debajo del umbral
        const float de = tone (run (c, mid).first, 500, 0.5, 0.9) - tone (mid.first, 500, 0.5, 0.9);
        report ("Expansor: baja proporcional", de < -5.0f && de > -20.0f, juce::String (de, 1) + " dB");
    }
    // 7. routing al sidechain
    {
        // EQ en el sidechain: el audio no cambia de tono, pero el compresor reacciona a los graves realzados
        TopConsoleBProcessor a; setP (a, "lf_g", 12); setP (a, "lf_f", 200); setP (a, "eq_sc", 1);
        report ("EQ S/C: el EQ sale del audio", std::abs (diff (a, 60)) < 0.05f, juce::String (diff (a, 60), 2) + " dB en 60 Hz");
        TopConsoleBProcessor b; setP (b, "c_ratio", 4); setP (b, "c_thr", -20); setP (b, "hpf", 300); setP (b, "filt_sc", 1);
        const float dlow = diff (b, 60, 0.3f);
        TopConsoleBProcessor c; setP (c, "c_ratio", 4); setP (c, "c_thr", -20);
        const float dlow2 = diff (c, 60, 0.3f);
        report ("Filtros S/C: los graves no disparan", dlow > dlow2 + 6.0f, juce::String (dlow, 1) + " dB vs " + juce::String (dlow2, 1));
        TopConsoleBProcessor d;
        if (auto* bus = d.getBus (true, 1)) bus->enable (true);
        setP (d, "c_ratio", 6); setP (d, "c_thr", -30); setP (d, "ext_sc", 1);
        auto main = sine (1000, 0.05f, 2.0), key = sine (60, 0.6f, 2.0);
        for (size_t i = 0; i < (size_t) SR; ++i) { key.first[i] = 0; key.second[i] = 0; }
        auto o = run (d, main, &key);
        const float drop = tone (o.first, 1000, 0.4, 0.9) - tone (o.first, 1000, 1.5, 1.9);
        report ("Sidechain externo", d.getTotalNumInputChannels() == 4 && drop > 10.0f, juce::String (drop, 1) + " dB de compresion");
        TopConsoleBProcessor e; setP (e, "c_ratio", 6); setP (e, "c_thr", -30); setP (e, "hmf_g", -12); setP (e, "hmf_f", 1000); setP (e, "dyn_pre", 1);
        report ("Dinamica antes del EQ", std::isfinite (diff (e, 1000, 0.3f)), juce::String (diff (e, 1000, 0.3f), 1) + " dB");
    }
    // 8. fader VCA, trim, cut, fase
    {
        TopConsoleBProcessor a; setP (a, "fader", -10);
        report ("Fader -10 dB", std::abs (diff (a, 1000) + 10) < 0.1f, juce::String (diff (a, 1000), 2) + " dB");
        TopConsoleBProcessor b; setP (b, "fader", 12);
        auto in = sine (200, 0.25f, 1.0);
        auto o = run (b, in);
        const float h3 = tone (o.first, 600, 0.4, 0.9) - tone (o.first, 200, 0.4, 0.9);
        report ("Fader alto: saturacion VCA", h3 > -55.0f, "3er armonico " + juce::String (h3, 1) + " dB");
        TopConsoleBProcessor c; setP (c, "out_trim", 6); setP (c, "in_trim", -6);
        report ("Trims de entrada y salida", std::abs (diff (c, 1000)) < 0.1f, juce::String (diff (c, 1000), 2) + " dB");
        TopConsoleBProcessor d; setP (d, "cut", 1);
        report ("Cut silencia", diff (d, 1000) < -80.0f, "");
        TopConsoleBProcessor e; setP (e, "phase", 1);
        auto oe = run (e, in);
        double xy = 0, xx = 0; for (size_t i = 20000; i < 40000; ++i) { xy += (double) oe.first[i] * in.first[i]; xx += (double) in.first[i] * in.first[i]; }
        report ("Fase invertida", std::abs (xy / xx + 1.0) < 0.01, juce::String (xy / xx, 4));
    }
    // 8b. VCA: armonicos segun el nivel y recorte a +26 dBu
    {
        TopConsoleBProcessor a;
        const auto o = run (a, sine (1000, 0.1259f, 1.0));     // 0 dBu
        const float h2 = tone (o.first, 2000, 0.4, 0.9) - tone (o.first, 1000, 0.4, 0.9), h3 = tone (o.first, 3000, 0.4, 0.9) - tone (o.first, 1000, 0.4, 0.9);
        report ("VCA a 0 dBu: 2o cerca de -60 dB", h2 > -64.0f && h2 < -56.0f && h3 < -75.0f, "2o " + juce::String (h2, 1) + " / 3o " + juce::String (h3, 1) + " dB");
        // misma salida (+12 dBu): con el fader en 0 o empujado +12
        TopConsoleBProcessor b; const auto ob = run (b, sine (1000, 0.5f, 1.0));
        TopConsoleBProcessor c; setP (c, "fader", 12); const auto oc = run (c, sine (1000, 0.1259f, 1.0));
        auto hh = [] (const Stereo& x, double f) { return tone (x.first, f, 0.4, 0.9) - tone (x.first, 1000, 0.4, 0.9); };
        report ("VCA empujado: menos pares, mas impares", hh (oc, 2000) < hh (ob, 2000) - 6.0f && hh (oc, 3000) > hh (ob, 3000) + 6.0f,
                "2o " + juce::String (hh (ob, 2000), 1) + " -> " + juce::String (hh (oc, 2000), 1) + ", 3o " + juce::String (hh (ob, 3000), 1) + " -> " + juce::String (hh (oc, 3000), 1));
        TopConsoleBProcessor d; setP (d, "fader", 12); const auto od = run (d, sine (200, 1.0f, 1.0));
        float pk = 0; for (size_t i = 20000; i < 40000; ++i) pk = std::max (pk, std::abs (od.first[i]));
        report ("VCA recorta en +26 dBu", pk < 2.6f && pk > 2.3f, "pico " + juce::String (tcb::g2dB (pk) + 18.0f, 1) + " dBu");
    }
    // 8c. ruido de consola y variacion analogica
    {
        TopConsoleBProcessor a; setP (a, "noise", 1);
        Stereo z; z.first.assign (44544, 0.0f); z.second = z.first;
        const float n = rms (run (a, z).first, 0.3, 0.9) + 18.0f;    // en dBu
        TopConsoleBProcessor b; const float n0 = rms (run (b, z).first, 0.3, 0.9);
        report ("Ruido de consola cerca de -94 dBu", n > -97.0f && n < -91.0f && n0 < -130.0f, juce::String (n, 1) + " dBu");
        TopConsoleBProcessor c; setP (c, "tol", 1); setP (c, "lmf_g", 10); setP (c, "lmf_f", 1000);
        const auto oc = run (c, sine (1300, 0.1f, 1.0));
        const float dl = tone (oc.first, 1300, 0.4, 0.9) - tone (oc.second, 1300, 0.4, 0.9);
        TopConsoleBProcessor d; setP (d, "lmf_g", 10); setP (d, "lmf_f", 1000);
        const auto od = run (d, sine (1300, 0.1f, 1.0));
        const float dl0 = tone (od.first, 1300, 0.4, 0.9) - tone (od.second, 1300, 0.4, 0.9);
        report ("VAR: L y R un poco distintos", std::abs (dl) > 0.05f && std::abs (dl) < 1.0f && std::abs (dl0) < 0.001f, juce::String (dl, 2) + " dB entre L y R");
    }
    // 9. HQ
    {
        TopConsoleBProcessor p; setP (p, "hq", 1); setP (p, "drive", 60);
        auto in = sine (1000, 0.2f, 1.0);
        auto o = run (p, in);
        const float d = tone (o.first, 1000, 0.4, 0.9) - tone (in.first, 1000, 0.4, 0.9);
        report ("HQ: oversampling con latencia", p.getLatencySamples() > 0 && std::abs (d) < 1.5f, "latencia " + juce::String (p.getLatencySamples()) + ", " + juce::String (d, 2) + " dB");
    }
    // 9b. funciones nuevas de la interfaz
    {
        TopConsoleBProcessor a; setP (a, "power", 0); setP (a, "drive", 100); setP (a, "lmf_g", 12);
        auto in = sine (440, 0.2f, 1.0); auto o = run (a, in);
        float err = 0; for (size_t i = 0; i < o.first.size(); ++i) err = std::max (err, std::abs (o.first[i] - in.first[i]));
        report ("Power apagado: bypass", err < 1e-6f, "");
        Stereo st = sine (500, 0.2f, 1.0); for (auto& v : st.second) v = 0;     // solo canal izquierdo
        TopConsoleBProcessor b; setP (b, "mono", 1);
        auto ob = run (b, st);
        report ("Mono suma los canales", std::abs (tone (ob.first, 500, 0.4, 0.9) - tone (ob.second, 500, 0.4, 0.9)) < 0.1f, "");
        TopConsoleBProcessor c; setP (c, "width", 2);
        auto oc = run (c, st);
        report ("Width 2: lado opuesto en contrafase", tone (oc.second, 500, 0.4, 0.9) > tone (st.first, 500, 0.4, 0.9) - 7.0f, juce::String (tone (oc.second, 500, 0.4, 0.9), 1) + " dB en R");
        TopConsoleBProcessor d; setP (d, "pan", 1);
        auto od = run (d, sine (500, 0.2f, 1.0));
        report ("Pan a la derecha", tone (od.first, 500, 0.4, 0.9) < -80.0f && tone (od.second, 500, 0.4, 0.9) > -20.0f, "");
        TopConsoleBProcessor e; setP (e, "c_ratio", 6); setP (e, "c_thr", -30); setP (e, "c_mix", 0);
        report ("Mix 0%: sin compresion", std::abs (diff (e, 200, 0.5f)) < 0.1f, juce::String (diff (e, 200, 0.5f), 2) + " dB");
        TopConsoleBProcessor e2; setP (e2, "c_ratio", 6); setP (e2, "c_thr", -30); setP (e2, "c_mix", 50);
        const float half = diff (e2, 200, 0.5f);
        report ("Mix 50%: compresion paralela", half < -2.0f && half > -6.5f, juce::String (half, 2) + " dB");
        TopConsoleBProcessor f; setP (f, "listen", 1); setP (f, "hpf", 300); setP (f, "filt_sc", 1);
        report ("Listen S/C: se oye el sidechain filtrado", diff (f, 60) < -20.0f, juce::String (diff (f, 60), 1) + " dB en 60 Hz");
        TopConsoleBProcessor g; setP (g, "pre_in", 0); setP (g, "drive", 100);
        report ("Pre apagado: sin color", std::abs (diff (g, 100, 0.3f)) < 0.05f, "");
    }
    // 11. MOTOR HM
    {
        TopConsoleBProcessor lat; setP (lat, "motor", 1); run (lat, sine (100, 0.1f, 0.1));
        report ("HM: latencia de 4 ms informada al DAW", lat.getLatencySamples() == 176, juce::String (lat.getLatencySamples()) + " muestras");
        TopConsoleBProcessor hq; setP (hq, "motor", 1); setP (hq, "hq", 1); setP (hq, "drive", 60); setP (hq, "g_range", 30); setP (hq, "g_thr", -40);
        const auto ohq = run (hq, sine (1000, 0.2f, 1.0));
        const float dhq = tone (ohq.first, 1000, 0.4, 0.9) - tone (sine (1000, 0.2f, 1.0).first, 1000, 0.4, 0.9);
        report ("HM con HQ: latencia sumada y sonido estable", hq.getLatencySamples() == 179 && std::abs (dhq) < 2.0f,
                juce::String (hq.getLatencySamples()) + " muestras, " + juce::String (dhq, 2) + " dB");
        // preamp: el golpe pasa limpio
        const auto hit = seq ({ { 0.3, 0.0f, 100 }, { 0.6, 0.5f, 150 } });
        TopConsoleBProcessor a; setP (a, "drive", 100); setP (a, "motor", 1);
        TopConsoleBProcessor b; setP (b, "drive", 100);
        const float pHm = punch (run (a, hit).first, 0.2, 4), pCl = punch (run (b, hit).first, 0.2, 4);
        report ("HM preamp: el golpe pasa limpio", pHm > pCl + 1.0f, "golpe " + juce::String (pHm, 2) + " dB vs clasico " + juce::String (pCl, 2));
        // preamp: armonicos que equilibran el brillo
        TopConsoleBProcessor c; setP (c, "drive", 50); setP (c, "motor", 1);
        const auto oc = run (c, sine (200, 0.3f, 1.0));
        TopConsoleBProcessor d; setP (d, "drive", 50); setP (d, "motor", 1);
        const auto od = run (d, sine (3000, 0.3f, 1.0));
        const float dark = tone (oc.first, 600, 0.4, 0.9) - tone (oc.first, 400, 0.4, 0.9), bright = tone (od.first, 6000, 0.4, 0.9) - tone (od.first, 9000, 0.4, 0.9);
        report ("HM preamp: oscuro -> impares, brillante -> pares", dark > 3.0f && bright > 3.0f,
                "200 Hz: 3o sobre 2o " + juce::String (dark, 1) + " dB; 3 kHz: 2o sobre 3o " + juce::String (bright, 1) + " dB");
        // EQ vivo
        auto eqRun = [] (float g, const Stereo& in, double t0, double t1)
        {
            TopConsoleBProcessor q; setP (q, "motor", 1); setP (q, "lmf_g", g); setP (q, "lmf_f", 1000);
            return tone (run (q, in).first, 1000, t0, t1) - tone (in.first, 1000, t0, t1);
        };
        const auto steady = sine (1000, 0.1f, 2.5);
        const auto spike = seq ({ { 1.5, 0.02f, 1000 }, { 0.6, 0.2f, 1000 } });
        const float cutSteady = eqRun (-12, steady, 1.5, 2.3), cutSpike = eqRun (-12, spike, 1.52, 1.62);
        report ("HM EQ vivo: el corte se hace hondo con la resonancia", cutSteady > -7.0f && cutSteady < -2.0f && cutSpike < -9.0f,
                "sonido parejo " + juce::String (cutSteady, 1) + " dB, cuando salta " + juce::String (cutSpike, 1) + " dB");
        const float boostSteady = eqRun (12, steady, 1.5, 2.3), boostSpike = eqRun (12, spike, 1.52, 1.62);
        report ("HM EQ vivo: el realce se aparta si la zona ya viene fuerte", boostSteady > 10.5f && boostSpike < 8.0f,
                "parejo +" + juce::String (boostSteady, 1) + " dB, cuando salta +" + juce::String (boostSpike, 1));
        // compresor: oye como el oido
        auto compD = [] (int motor, double hz)
        {
            TopConsoleBProcessor q; setP (q, "motor", (float) motor); setP (q, "dyn_type", 1); setP (q, "c_ratio_e", 4); setP (q, "c_thr", -30);
            const auto in = sine (hz, 0.3f, 1.5);
            return tone (run (q, in).first, hz, 1.0, 1.4) - tone (in.first, hz, 1.0, 1.4);
        };
        const float hm60 = compD (1, 60), hm2k = compD (1, 2000), cl60 = compD (0, 60), cl2k = compD (0, 2000);
        report ("HM compresor: los graves no lo disparan de mas", (hm60 - hm2k) > 4.0f && std::abs (cl60 - cl2k) < 1.0f,
                "60 Hz " + juce::String (hm60, 1) + " / 2 kHz " + juce::String (hm2k, 1) + " dB (clasico " + juce::String (cl60, 1) + " / " + juce::String (cl2k, 1) + ")");
        // compresor: deja pasar el golpe
        const auto burst = seq ({ { 0.3, 0.0f, 1000 }, { 0.6, 0.3f, 1000 } });
        TopConsoleBProcessor e; setP (e, "motor", 1); setP (e, "dyn_type", 1); setP (e, "c_ratio_e", 4); setP (e, "c_thr", -30);
        TopConsoleBProcessor f; setP (f, "dyn_type", 1); setP (f, "c_ratio_e", 4); setP (f, "c_thr", -30);
        const float gHm = punch (run (e, burst).first, 0.2, 8, 3), gCl = punch (run (f, burst).first, 0.2, 8, 3);
        report ("HM compresor: deja pasar el golpe", gHm > gCl + 3.0f, "golpe +" + juce::String (gHm, 1) + " dB vs clasico +" + juce::String (gCl, 1));
        // compresor: release al tempo
        const float r120 = tcb::hm::Compressor::tempoRelease (0.3f, 120), r90 = tcb::hm::Compressor::tempoRelease (1.0f, 90), r0 = tcb::hm::Compressor::tempoRelease (0.3f, 0);
        auto relProbe = [] (double bpm)
        {
            FakeHead head; head.bpm = bpm;
            TopConsoleBProcessor q; q.setPlayHead (&head);
            setP (q, "motor", 1); setP (q, "dyn_type", 1); setP (q, "c_ratio_e", 8); setP (q, "c_thr", -30); setP (q, "c_rel", 1.0f);
            const auto in = seq ({ { 1.0, 0.5f, 500 }, { 1.0, 0.003f, 500 } });
            return tone (run (q, in).first, 500, 1.35, 1.45);
        };
        const float l120 = relProbe (120), l90 = relProbe (90);
        report ("HM compresor: suelta al tempo de la cancion", std::abs (r120 - 0.25f) < 0.001f && std::abs (r90 - 1.3333f) < 0.001f && std::abs (r0 - 0.3f) < 0.001f && l90 < l120 - 0.8f,
                "120 BPM: 1/8 = " + juce::String (r120, 3) + " s; release 1 s a 90 BPM = " + juce::String (r90, 3) + " s; nivel tras soltar " + juce::String (l120, 1) + " vs " + juce::String (l90, 1) + " dB");
        // gate: reconoce el instrumento
        std::vector<Part> pr;
        for (int i = 0; i < 8; ++i) { pr.push_back ({ 0.06, 0.5f, 200 }); pr.push_back ({ 0.19, 0.0f, 200 }); }
        const double bleedStart = 8 * 0.25;
        for (int i = 0; i < 4; ++i) { pr.push_back ({ 0.06, 0.1f, 7500 }); pr.push_back ({ 0.19, 0.0f, 200 }); }
        const double lastStart = bleedStart + 4 * 0.25;
        pr.push_back ({ 0.06, 0.5f, 200 }); pr.push_back ({ 0.2, 0.0f, 200 });
        const auto gin = seq (pr);
        auto gateRun = [&gin] (int motor)
        {
            TopConsoleBProcessor q; setP (q, "motor", (float) motor); setP (q, "g_range", 40); setP (q, "g_thr", -30); setP (q, "g_rel", 0.1f);
            return run (q, gin);
        };
        const auto gHmOut = gateRun (1), gClOut = gateRun (0);
        auto bleed = [&] (const Stereo& o) { float worst = -200; for (int i = 0; i < 4; ++i) { const double t = bleedStart + i * 0.25 + 0.015; worst = std::max (worst, rms (o.first, t, t + 0.04) - rms (gin.first, t, t + 0.04)); } return worst; };
        const float bHm = bleed (gHmOut), bCl = bleed (gClOut);
        const float real = rms (gHmOut.first, lastStart + 0.015, lastStart + 0.055) - rms (gin.first, lastStart + 0.015, lastStart + 0.055);
        report ("HM gate: no abre con lo que se cuela de otro instrumento", bHm < -25.0f && bCl > -3.0f && real > -1.0f,
                "lo que se cuela: " + juce::String (bHm, 1) + " dB (clasico " + juce::String (bCl, 1) + "), golpe real " + juce::String (real, 1) + " dB");
        // gate: cierra siguiendo la cola
        const auto tail = seq ({ { 0.2, 0.0f, 300 }, { 0.8, 0.5f, 300, 0.05 } });
        auto tailRun = [&tail] (int motor)
        {
            TopConsoleBProcessor q; setP (q, "motor", (float) motor); setP (q, "g_range", 40); setP (q, "g_thr", -30); setP (q, "g_rel", 2.0f);
            const auto o = run (q, tail);
            return rms (o.first, 0.42, 0.55) - rms (tail.first, 0.42, 0.55);
        };
        const float tHm = tailRun (1), tCl = tailRun (0);
        report ("HM gate: cierra siguiendo la cola del golpe", tHm < tCl - 5.0f, "cola: " + juce::String (tHm, 1) + " dB vs clasico " + juce::String (tCl, 1));
    }
    // 10. presets y estado
    {
        bool ok = true; juce::String bad;
        juce::Random r (5); Stereo n; for (int i = 0; i < 66150; ++i) { const float v = (r.nextFloat() - 0.5f) * 0.3f; n.first.push_back (v); n.second.push_back (v); }
        TopConsoleBProcessor p;
        for (int i = 0; i < p.getNumPrograms(); ++i)
        {
            TopConsoleBProcessor q; q.setCurrentProgram (i);
            auto o = run (q, n);
            float mx = 0; bool fin = true; for (float v : o.first) { mx = std::max (mx, std::abs (v)); fin = fin && std::isfinite (v); }
            if (! fin || mx > 2.0f || mx < 0.01f) { ok = false; bad << q.getProgramName (i) << " "; }
        }
        report ("Presets estables", ok, juce::String (p.getNumPrograms()) + " presets " + bad);
        p.setCurrentProgram (4);
        juce::MemoryBlock mb; p.getStateInformation (mb);
        TopConsoleBProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        report ("Estado se guarda", std::abs (q.apvts.getRawParameterValue ("lmf_f")->load() - 350) < 1 && q.getCurrentProgram() == 4, "");
    }
    std::printf (fails == 0 ? "TODAS LAS PRUEBAS OK\n" : "%d PRUEBAS FALLARON\n", fails);
    return fails == 0 ? 0 : 1;
}
