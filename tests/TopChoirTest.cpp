// Pruebas de Top Choir: armonias correctas en la tonalidad, octavas, estereo, archivo WAV y captura
#include "TopChoirProcessor.h"
#include "TopChoirEditor.h"
#include <cstdio>
#include <thread>

static int fails = 0;
static void report (const char* n, bool ok, const juce::String& info) { if (! ok) ++fails; std::printf ("%-44s %s  %s\n", n, info.toRawUTF8(), ok ? "OK" : "FALLO"); }
static const double SR = 44100.0;

// Voz sintetica: notas sostenidas A4 (440) y E4 (329.6), con armonicos tipo vocal
static juce::AudioBuffer<float> makeVoice (double secs)
{
    juce::AudioBuffer<float> b (1, (int) (SR * secs));
    double ph = 0;
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double t = i / SR;
        const double hz = t < secs * 0.5 ? 440.0 : 329.63;
        ph += hz / SR;
        double v = 0; for (int h = 1; h <= 12; ++h) v += std::sin (6.283185307 * h * ph) / h * (h == 3 ? 1.6 : 1.0);
        const double env = std::min (1.0, std::min (t * 20, (secs - t) * 20));
        b.setSample (0, i, (float) (0.15 * v * env));
    }
    return b;
}
// energia en una frecuencia (ventana Hann)
static double bandDb (const juce::AudioBuffer<float>& b, int ch, double hz, double t0, double t1)
{
    const int a = (int) (t0 * SR), e = (int) (t1 * SR);
    double re = 0, im = 0;
    for (int i = a; i < e; ++i) { const double w = 0.5 - 0.5 * std::cos (6.283185307 * (i - a) / (e - a)); const double ph = 6.283185307 * hz * i / SR; re += b.getSample (ch, i) * w * std::cos (ph); im += b.getSample (ch, i) * w * std::sin (ph); }
    return 20 * std::log10 (std::sqrt (re * re + im * im) / (e - a) + 1e-12);
}


// Frase cantada mas real: silabas "ri-qui-to" con consonantes (ruido corto), silencios, portamento entre notas,
// vibrato y notas que cruzan entre dos semitonos. Todo por debajo de 5 kHz: lo que salga arriba de 7 kHz en golpes es un clic.
static juce::AudioBuffer<float> makePhrase (double secs)
{
    juce::AudioBuffer<float> b (1, (int) (SR * secs));
    const double notes[] { 69, 69, 71, 72, 71, 69, 67, 69.45, 72, 74, 72, 69 };   // 69.45: a medio camino (vibrato cruza la frontera)
    const double syl = 0.26, gap = 0.05;
    double ph = 0, midiNow = notes[0];
    juce::Random rnd (99);
    tvc::Biquad noiseLp, noiseLp2, bodyLp, bodyLp2;
    noiseLp.setLowPass (SR, 1800, 0.707); noiseLp2.setLowPass (SR, 1800, 0.707); bodyLp.setLowPass (SR, 4000, 0.707); bodyLp2.setLowPass (SR, 4000, 0.707);
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double t = i / SR;
        const int k = (int) (t / syl);
        const double inSyl = t - k * syl;
        const double target = notes[(size_t) (k % 12)];
        midiNow += (target - midiNow) * (1.0 - std::exp (-1.0 / (SR * 0.025)));          // portamento
        const double midi = midiNow + 0.35 * std::sin (6.283185307 * 5.6 * t) * std::min (1.0, inSyl / 0.12);
        const double hz = 440.0 * std::pow (2.0, (midi - 69.0) / 12.0);
        ph += hz / SR;
        double v = 0; for (int h = 1; h <= 10; ++h) v += std::sin (6.283185307 * h * ph) / h * (h == 2 || h == 3 ? 1.4 : 1.0);
        double env = 0.0;
        if (inSyl > gap) env = std::min (1.0, std::min ((inSyl - gap) / 0.02, (syl - inSyl) / 0.03));
        double cons = 0.0;
        if (inSyl < gap && inSyl > 0.01) cons = 0.25 * (rnd.nextFloat() * 2.0 - 1.0);           // consonante
        const double fade = std::min (1.0, std::min (t / 0.05, (secs - t) / 0.05));
        b.setSample (0, i, (float) (fade * (bodyLp2.process (bodyLp.process ((float) (0.14 * v * env))) + noiseLp2.process (noiseLp.process ((float) cons)))));
    }
    return b;
}
// Cuenta golpes: tramos de 3 ms con energia arriba de 7 kHz mucho mayor que la de su alrededor
static std::vector<double> clickTimes;
static int countClicks (const juce::AudioBuffer<float>& b, int ch)
{
    clickTimes.clear();
    tvc::Biquad h1, h2; h1.setHighPass (SR, 7000, 0.707); h2.setHighPass (SR, 7000, 0.707);
    const int n = b.getNumSamples(), fr = (int) (SR * 0.003);
    std::vector<double> e ((size_t) (n / fr), 0.0);
    for (int i = 0; i < n; ++i) { const float y = h2.process (h1.process (b.getSample (ch, i))); if (i / fr < (int) e.size()) e[(size_t) (i / fr)] += y * y; }
    double full = 0; for (int i = 0; i < n; ++i) full += (double) b.getSample (ch, i) * b.getSample (ch, i);
    const double floorE = full / std::max (1, n) * fr * 1.0e-3;   // golpe audible: arriba de -30 dB del nivel medio
    int clicks = 0;
    for (size_t f = 0; f < e.size(); ++f)
    {
        std::vector<double> around;
        for (int d = -30; d <= 30; ++d) if (std::abs (d) > 2 && f + d < e.size()) around.push_back (e[(size_t) (f + d)]);
        if (around.empty()) continue;
        std::nth_element (around.begin(), around.begin() + (long) around.size() / 2, around.end());
        const double med = around[around.size() / 2];
        if (e[f] > floorE && e[f] > 6.0 * med) { ++clicks; clickTimes.push_back ((double) f * fr / SR); }
    }
    return clicks;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto voice = makeVoice (3.0);
    std::atomic<float> prog { 0 }; std::atomic<bool> cancel { false };
    if (argc > 1 && juce::String (argv[1]) == "--clicks")
    {
        const auto phrase = makePhrase (6.0);
        std::printf ("voz original: %d golpes\n", countClicks (phrase, 0));
        for (int model : { 3, 0, 6 })
        {
            choir::Settings s; s.key = 9; s.scale = 1; s.model = model; s.thirdUp = true; s.octDown = true;
            auto res = choir::renderParts (phrase, SR, s, prog, cancel);
            juce::String line = choir::models()[(size_t) model].name + juce::String (":");
            for (auto& st : res.stems) line << " " << st.tag << "=" << countClicks (st.audio, 0);
            std::printf ("%s\n", line.toRawUTF8());
            if (model == 3 && getenv ("CLICKDIAG"))
            {
                countClicks (res.stems[1].audio, 0);
                for (size_t q = 0; q < std::min<size_t> (40, clickTimes.size()); ++q) std::printf ("  %.4f (silaba %.3f)\n", clickTimes[q], std::fmod (clickTimes[q], 0.26));
            }
            if (argc > 2)
            {
                auto f = juce::File (argv[2]).getChildFile (juce::String (choir::models()[(size_t) model].name) + ".wav"); f.deleteFile();
                juce::WavAudioFormat wav; std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
                std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), SR, 2, 24, {}, 0)); os.release(); w->writeFromAudioSampleBuffer (res.mix, 0, res.mix.getNumSamples());
            }
        }
        return 0;
    }

    // 1. Tonalidad detectada (A mayor / F# menor relativa: raiz A o F#)
    {
        int root = -1; bool minor = false;
        const bool ok = choir::detectKey (voice, SR, root, minor);
        report ("Detecta la tonalidad", ok && (root == 9 || root == 4 || root == 6), juce::String::formatted ("raiz %d %s", root, minor ? "menor" : "mayor"));
    }
    // 2. Tercera arriba en La mayor: sobre A4 (440) -> C#5 (554.4); sobre E4 (329.6) -> G#4 (415.3)
    {
        choir::Settings s; s.key = 9; s.scale = 1; s.thirdUp = true; s.includeUnison = false; s.model = 3;
        auto out = choir::render (voice, SR, s, prog, cancel);
        const double cs = bandDb (out, 0, 554.37, 0.4, 1.3), wrong = bandDb (out, 0, 523.25, 0.4, 1.3);
        const double gs = bandDb (out, 0, 415.30, 1.9, 2.8), wrong2 = bandDb (out, 0, 392.0, 1.9, 2.8);
        report ("Tercera arriba (diatonica en La mayor)", cs > wrong + 15 && gs > wrong2 + 15,
                juce::String::formatted ("C#5 %.1f vs C5 %.1f dB | G#4 %.1f vs G4 %.1f dB", cs, wrong, gs, wrong2));
    }
    // 3. Quinta abajo y octava arriba
    {
        choir::Settings s; s.key = 9; s.scale = 1; s.fifthDown = true; s.octUp = true; s.includeUnison = false; s.model = 3;
        auto out = choir::render (voice, SR, s, prog, cancel);
        const double d5 = bandDb (out, 0, 293.66, 0.4, 1.3), oct = bandDb (out, 0, 880.0, 0.4, 1.3), off = bandDb (out, 0, 311.1, 0.4, 1.3);
        report ("Quinta abajo (D4) y octava arriba (A5)", d5 > off + 15 && oct > off + 10, juce::String::formatted ("D4 %.1f, A5 %.1f, D#4 %.1f dB", d5, oct, off));
    }
    // 4. Estereo vs mono y nivel
    {
        choir::Settings st; st.model = 0; choir::Settings mo = st; mo.stereo = false;
        auto a = choir::render (voice, SR, st, prog, cancel), b = choir::render (voice, SR, mo, prog, cancel);
        double dS = 0, dM = 0; for (int i = 0; i < a.getNumSamples(); ++i) { dS += std::abs (a.getSample (0, i) - a.getSample (1, i)); dM += std::abs (b.getSample (0, i) - b.getSample (1, i)); }
        const float pk = a.getMagnitude (0, 0, a.getNumSamples());
        bool finite = true; for (int i = 0; i < a.getNumSamples(); ++i) finite &= std::isfinite (a.getSample (0, i));
        report ("Coro estereo abierto / mono centrado", dS > 50 * dM + 1 && finite && pk < 0.75f && pk > 0.5f, juce::String::formatted ("dif L-R st %.1f, mono %.3f, pico %.2f", dS, dM, pk));
    }
    // 4b. Voces separadas: una parte por voz, mismo largo, y juntas suman exactamente el coro completo
    {
        choir::Settings s; s.key = 9; s.scale = 1; s.model = 3; s.thirdUp = true; s.octDown = true;
        auto res = choir::renderParts (voice, SR, s, prog, cancel);
        bool sameLen = res.stems.size() == 3;
        juce::AudioBuffer<float> sum (2, res.mix.getNumSamples()); sum.clear();
        for (auto& st : res.stems) { sameLen &= st.audio.getNumSamples() == res.mix.getNumSamples(); if (sameLen) for (int c = 0; c < 2; ++c) sum.addFrom (c, 0, st.audio, c, 0, sum.getNumSamples()); }
        float err = 0; if (sameLen) for (int c = 0; c < 2; ++c) for (int i = 0; i < sum.getNumSamples(); ++i) err = std::max (err, std::abs (sum.getSample (c, i) - res.mix.getSample (c, i)));
        const juce::String names = sameLen ? res.stems[0].name + ", " + res.stems[1].name + ", " + res.stems[2].name : juce::String ("?");
        report ("Partes separadas suman el coro", sameLen && err < 1.0e-4f && names == juce::String::fromUTF8 ("Unísono, Octava abajo, Tercera arriba"),
                names + juce::String::formatted (" | error %.2g", err));
        if (sameLen)
        {
            // la tercera esta en su parte y no en la del unisono
            const double inThird = bandDb (res.stems[2].audio, 0, 554.37, 0.4, 1.3), inUnison = bandDb (res.stems[0].audio, 0, 554.37, 0.4, 1.3);
            const double octInOwn = bandDb (res.stems[1].audio, 0, 220.0, 0.4, 1.3), octInThird = bandDb (res.stems[2].audio, 0, 220.0, 0.4, 1.3);
            report ("Cada voz va sola en su parte", inThird > inUnison + 20 && octInOwn > octInThird + 20,
                    juce::String::formatted ("C#5: tercera %.1f vs unisono %.1f | A3: octava %.1f vs tercera %.1f dB", inThird, inUnison, octInOwn, octInThird));
        }
    }
    // 4c. Modelo Concierto: mucha gente, parte del publico una octava abajo, murmullo en su propia parte
    {
        const int ci = choir::crowdModelIndex();
        choir::Settings s; s.key = 9; s.scale = 1; s.model = ci;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        auto res = choir::renderParts (voice, SR, s, prog, cancel);
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        choir::Settings u = s; u.model = 3;
        auto urb = choir::renderParts (voice, SR, u, prog, cancel);
        const bool two = res.stems.size() == 2 && res.stems[1].tag == "ambiente";
        bool finite = true; for (int i = 0; i < res.mix.getNumSamples(); ++i) finite &= std::isfinite (res.mix.getSample (0, i)) && std::isfinite (res.mix.getSample (1, i));
        const float pk = std::max (res.mix.getMagnitude (0, 0, res.mix.getNumSamples()), res.mix.getMagnitude (1, 0, res.mix.getNumSamples()));
        report ("Concierto: coro + ambiente, nivel correcto", ci >= 0 && choir::models()[(size_t) ci].voices >= 20 && two && finite && pk < 0.72f && pk > 0.6f,
                juce::String::formatted ("%d voces, %d partes, pico %.2f, %.1f s", ci >= 0 ? choir::models()[(size_t) ci].voices : 0, (int) res.stems.size(), pk, ms / 1000.0));
        // octava abajo del publico (A3) y la nota cantada (A4) relativa a la misma parte en un coro chico
        const double a3c = bandDb (res.stems[0].audio, 0, 220.0, 0.5, 1.3) - bandDb (res.stems[0].audio, 0, 440.0, 0.5, 1.3);
        const double a3u = bandDb (urb.stems[0].audio, 0, 220.0, 0.5, 1.3) - bandDb (urb.stems[0].audio, 0, 440.0, 0.5, 1.3);
        report ("Concierto: hombres y mujeres en octavas", a3c > a3u + 15, juce::String::formatted ("A3 relativo: concierto %.1f vs urbano %.1f dB", a3c, a3u));
        // publico desafinado y amplio: la nota se ensancha (energia a +/-30 cents frente al centro)
        auto spread = [] (const juce::AudioBuffer<float>& b) { return bandDb (b, 0, 440.0 * std::pow (2.0, 0.30 / 12.0), 0.5, 1.3) - bandDb (b, 0, 440.0, 0.5, 1.3); };
        report ("Concierto: afinacion de multitud", spread (res.stems[0].audio) > spread (urb.stems[0].audio) + 3,
                juce::String::formatted ("+30 cents: concierto %.1f vs urbano %.1f dB", spread (res.stems[0].audio), spread (urb.stems[0].audio)));
        if (two)
        {
            auto rmsOf = [] (const juce::AudioBuffer<float>& b) { double e = 0; for (int i = 0; i < b.getNumSamples(); ++i) e += b.getSample (0, i) * b.getSample (0, i); return 10 * std::log10 (e / b.getNumSamples() + 1e-20); };
            const double diff = rmsOf (res.stems[0].audio) - rmsOf (res.stems[1].audio);
            report ("Concierto: murmullo por debajo del canto", diff > 10 && diff < 25, juce::String::formatted ("%.1f dB", diff));
        }
    }
    // 4c2. Publico de personas distintas: hombres, mujeres, voces nasales y roncas, cada una con su timbre
    {
        const int ci = choir::crowdModelIndex();
        const auto cast = choir::crowdCast (ci, 0, true);
        bool kinds[6] {}; float fmin = 9, fmax = 0; int down = 0, up = 0, off = 0, vib = 0, late = 0;
        for (auto& p : cast) { kinds[p.kind] = true; fmin = std::min (fmin, p.formant); fmax = std::max (fmax, p.formant);
                               down += p.octave < 0; up += p.octave > 0; off += p.offKey != 0; vib += p.vibCents > 10; late += p.lateMs > 0; }
        int nk = 0; for (bool k : kinds) nk += k;
        const auto again = choir::crowdCast (ci, 0, true);
        const auto other = choir::crowdCast (ci, 1, false);
        const bool same = again.size() == cast.size() && again[3].formant == cast[3].formant;
        const bool differentPart = other.size() == cast.size() && other[0].formant != cast[0].formant;
        juce::String who; for (size_t i = 0; i < std::min<size_t> (6, cast.size()); ++i) who << choir::crowdKindName (cast[i].kind) << (i < 5 ? ", " : "");
        report ("Concierto: personas distintas, no copias", nk == 6 && fmax / fmin > 1.3f && down >= 3 && up >= 1 && off >= 2 && vib >= 3 && same && differentPart,
                juce::String::formatted ("%d tipos, garganta %.2f a %.2f, %d abajo, %d arriba, %d desafinan, %d vibrato, %d tarde | ", nk, fmin, fmax, down, up, off, vib, late) + who);
    }
    // 4d. Armonia estable: con vibrato que cruza entre dos notas no salta de intervalo en intervalo
    {
        const auto phrase = makePhrase (6.0);   // 12 silabas por vuelta (6 s = ~23 silabas, ~16 cambios reales de nota)
        const int j = choir::harmonyJumps (phrase, SR, 9, 1, 2);
        report ("Tercera estable con vibrato (sin temblor)", j <= 16, juce::String::formatted ("%d cambios de intervalo", j));
        choir::Settings s; s.key = 9; s.scale = 1; s.model = 0; s.thirdUp = true; s.octDown = true;
        auto res = choir::renderParts (phrase, SR, s, prog, cancel);
        int clicks = 0; for (auto& st : res.stems) clicks += countClicks (st.audio, 0) + countClicks (st.audio, 1);
        report ("Sin clics en el coro creado (frase cantada)", clicks == 0, juce::String::formatted ("%d golpes (voz original: %d)", clicks, countClicks (phrase, 0)));
        choir::Settings c = s; c.model = choir::crowdModelIndex(); c.thirdUp = false; c.octDown = false;
        auto crowd = choir::renderParts (phrase, SR, c, prog, cancel);
        int cc = 0; for (auto& st : crowd.stems) cc += countClicks (st.audio, 0) + countClicks (st.audio, 1);
        report ("Sin clics en el publico (frase cantada)", cc == 0, juce::String::formatted ("%d golpes", cc));
    }
    // 5. Plugin completo: carga WAV, crea voces y guarda el archivo
    {
        auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("voz_prueba.wav");
        tmp.deleteFile();
        { juce::WavAudioFormat wav; std::unique_ptr<juce::FileOutputStream> os (tmp.createOutputStream());
          std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), SR, 1, 24, {}, 0)); os.release(); w->writeFromAudioSampleBuffer (voice, 0, voice.getNumSamples()); }
        TopChoirProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512);
        const bool loaded = p.loadVoice (tmp);
        auto set = [&] (const char* id, float v) { auto* x = p.apvts.getParameter (id); x->setValueNotifyingHost (x->convertTo0to1 (v)); };
        set ("third_up", 1); set ("oct_down", 1);
        p.createVocals();
        for (int i = 0; i < 600 && p.isRendering(); ++i) juce::Thread::sleep (100);
        const auto f = p.getChoirFile();
        report ("Crea el coro y guarda el WAV", loaded && p.hasChoir() && f.existsAsFile() && f.getSize() > 10000, f.getFullPathName());
        {
            // cada parte en su propio WAV, del mismo largo que el coro
            const auto parts = p.getParts();
            juce::AudioFormatManager fm; fm.registerBasicFormats();
            std::unique_ptr<juce::AudioFormatReader> mr (fm.createReaderFor (f));
            bool ok = parts.size() == 3 && mr != nullptr;
            for (auto& pt : parts)
            {
                std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (pt.file));
                ok &= r != nullptr && mr != nullptr && r->lengthInSamples == mr->lengthInSamples && r->numChannels == 2;
            }
            report ("Guarda cada voz en su propio WAV", ok, parts.size() > 0 ? parts.front().file.getParentDirectory().getFileName() + juce::String::formatted (" (%d archivos)", (int) parts.size()) : juce::String ("sin partes"));
            // la sesion recuerda las partes
            juce::MemoryBlock mb; p.getStateInformation (mb);
            TopChoirProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
            report ("La sesion recuerda las voces separadas", q.getParts().size() == parts.size() && q.hasChoir(), juce::String::formatted ("%d partes", (int) q.getParts().size()));
        }
        // reproduccion a otra frecuencia de muestreo del DAW
        p.playing = true;
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; float mx = 0;
        for (int k = 0; k < 100; ++k) { b.clear(); p.processBlock (b, m); mx = std::max (mx, b.getMagnitude (0, 0, 512)); }
        report ("Se escucha desde el plugin", mx > 0.05f, juce::String::formatted ("pico %.2f", mx));
        {
            // mientras suena, la ventana y la sesion leen archivos y partes sin parar: el audio no debe cortarse
            std::atomic<bool> stop { false };
            std::thread ui ([&] { while (! stop) { auto ps = p.getParts(); auto cf = p.getChoirFile(); juce::MemoryBlock mb; p.getStateInformation (mb); } });
            const int before = p.droppedBlocks();
            p.playing = true; p.playPos = 0.0;
            for (int k = 0; k < 300 && p.playing.load(); ++k) { b.clear(); p.processBlock (b, m); }
            stop = true; ui.join();
            report ("Sin cortes al escuchar (ventana abierta)", p.droppedBlocks() == before, juce::String::formatted ("%d bloques cortados", p.droppedBlocks() - before));
        }
        {
            // empezar y parar con fundido: ni golpe al arrancar ni corte en seco al pausar
            juce::AudioBuffer<float> blk (2, 256);
            p.playing = false; for (int k = 0; k < 20; ++k) { blk.clear(); p.processBlock (blk, m); }
            p.playPos = 44100.0 * 0.6; p.playing = true;
            blk.clear(); p.processBlock (blk, m);
            const float firstStep = std::abs (blk.getSample (0, 0));
            for (int k = 0; k < 10; ++k) { blk.clear(); p.processBlock (blk, m); }
            const float lastBefore = blk.getSample (0, 255);
            float maxStep = 0, prevS = lastBefore;
            p.playing = false;
            for (int k = 0; k < 4; ++k) { blk.clear(); p.processBlock (blk, m); for (int i = 0; i < 256; ++i) { maxStep = std::max (maxStep, std::abs (blk.getSample (0, i) - prevS)); prevS = blk.getSample (0, i); } }
            report ("Empieza y para sin clic (fundido)", firstStep < 0.02f && maxStep < 0.08f && std::abs (prevS) < 1.0e-4f,
                    juce::String::formatted ("arranque %.3f, salto max al parar %.3f, final %.5f", firstStep, maxStep, std::abs (prevS)));
        }
        {
            // la ventana se agranda o achica a cualquier tamano y el panel se escala sin deformarse
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            ed->setSize (TopChoirEditor::W * 3 / 2, TopChoirEditor::H * 3 / 2);
            const float big = ed->getChildComponent (0)->getTransform().mat00;
            ed->setSize (TopChoirEditor::W * 3 / 5, TopChoirEditor::H * 3 / 5);
            const float small = ed->getChildComponent (0)->getTransform().mat00;
            report ("Ventana de cualquier tamano (se escala)", ed->isResizable() && std::abs (big - 1.5f) < 0.01f && std::abs (small - 0.6f) < 0.01f,
                    juce::String::formatted ("x%.2f y x%.2f", big, small));
        }
        if (argc > 2 && juce::String (argv[1]) == "--snapshot")
        {
            if (argc > 4) set ("model", (float) juce::String (argv[4]).getIntValue());   // --snapshot img.png 440 6 = modo Concierto
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            ed->setVisible (true);
            if (auto* te = dynamic_cast<TopChoirEditor*> (ed.get())) te->tickNow();
            if (argc > 3) ed->setSize (juce::String (argv[3]).getIntValue(), juce::String (argv[3]).getIntValue() * TopChoirEditor::H / TopChoirEditor::W);
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
            out.deleteFile(); juce::FileOutputStream os (out); juce::PNGImageFormat().writeImageToStream (img, os);
            std::printf ("snapshot -> %s\n", out.getFullPathName().toRawUTF8());
        }
        p.playing = false;
        for (auto& pt : p.getParts()) pt.file.deleteFile();
        if (! p.getParts().empty()) p.getParts().front().file.getParentDirectory().deleteRecursively();
        f.deleteFile(); tmp.deleteFile();
    }
    std::printf (fails == 0 ? "TODAS LAS PRUEBAS OK\n" : "%d FALLOS\n", fails);
    return fails;
}
