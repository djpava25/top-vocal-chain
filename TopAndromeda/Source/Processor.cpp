#include "Processor.h"
#include "Editor.h"

namespace andro
{
using tvc::dbToGain;
using tvc::gainToDb;

const char* pidName (int i)
{
    static const char* names[numPids] {
        "in_gain", "out_gain", "mix", "bypass", "mode",
        "tune_on", "tune_key", "tune_scale", "tune_mask", "tune_speed", "tune_amount", "tune_tol", "tune_formant",
        "eq_on",
        "comp_on", "comp_amt", "dyn_mode", "color", "deess_amt", "deess_freq",
        "tone_on", "tone_low", "tone_lowmid", "tone_himid", "tone_high", "tone_profile",
        "magic_on", "magic_amt", "char_type",
        "rev_on", "rev_amt", "rev_time", "rev_type", "rev_lowcut", "rev_hicut",
        "dly_on", "dly_amt", "dly_div", "dly_fb", "dly_lowcut", "dly_hicut" };
    return names[juce::jlimit (0, numPids - 1, i)];
}

namespace
{
    const char* eqFieldName (int f)
    {
        static const char* n[numEqFields] { "on", "type", "freq", "gain", "q" };
        return n[f];
    }

    // Filtro de una banda del EQ (lo usan el audio y la grafica)
    void makeBand (tvc::Biquad& b, double sr, int type, double f, double g, double q)
    {
        q = juce::jlimit (0.1, 18.0, q);
        f = juce::jlimit (10.0, sr * 0.49, f);
        switch (type)
        {
            case eqHighPass:  b.setHighPass (sr, f, q); break;
            case eqLowPass:   b.setLowPass (sr, f, q); break;
            case eqHighShelf: b.setHighShelf (sr, f, g); break;
            case eqLowShelf:  b.setLowShelf (sr, f, g); break;
            case eqNotch:
            {
                const double w0 = 2.0 * juce::MathConstants<double>::pi * f / sr;
                const double c = std::cos (w0), al = std::sin (w0) / (2.0 * q);
                b.setNormalised (1.0, -2.0 * c, 1.0, 1.0 + al, -2.0 * c, 1.0 - al);
                break;
            }
            default: b.setPeak (sr, f, q, g); break;
        }
    }

    float magnitudeDb (const tvc::Biquad& b, double freq, double sr)
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * freq / sr;
        const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
        const auto h = ((double) b.b0 + (double) b.b1 * z1 + (double) b.b2 * z2) / (1.0 + (double) b.a1 * z1 + (double) b.a2 * z2);
        return (float) (20.0 * std::log10 (std::max (1.0e-9, std::abs (h))));
    }

    // Nota permitida mas cercana segun la mascara de 12 notas
    int nearestAllowed (float midi, int mask)
    {
        const int centre = (int) std::round (midi);
        if ((mask & 0xfff) == 0) return centre;
        int best = centre; float bestD = 1000.0f;
        for (int n = centre - 7; n <= centre + 7; ++n)
            if (mask & (1 << (((n % 12) + 12) % 12)))
            {
                const float d = std::abs ((float) n - midi);
                if (d < bestD) { bestD = d; best = n; }
            }
        return best;
    }
    bool allowed (int note, int mask) { return (mask & (1 << (((note % 12) + 12) % 12))) != 0; }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout Processor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = [] (const char* id, const char* name, float def)
    { return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), NormalisableRange<float> (0.0f, 100.0f, 0.1f), def,
                                                    AudioParameterFloatAttributes().withLabel ("%")); };
    auto db = [] (const char* id, const char* name, float lo, float hi, float def)
    { return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), NormalisableRange<float> (lo, hi, 0.1f), def,
                                                    AudioParameterFloatAttributes().withLabel ("dB")); };
    auto hz = [] (const char* id, const char* name, float lo, float hi, float def)
    {
        NormalisableRange<float> r (lo, hi, 1.0f); r.setSkewForCentre (std::sqrt (lo * hi));
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), r, def, AudioParameterFloatAttributes().withLabel ("Hz"));
    };
    auto onOff = [] (const char* id, const char* name, bool def) { return std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, String::fromUTF8 (name), def); };
    auto choice = [] (const char* id, const char* name, const StringArray& c, int def) { return std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, String::fromUTF8 (name), c, def); };

    l.add (db ("in_gain", "Entrada", -24.0f, 24.0f, 0.0f), db ("out_gain", "Salida", -24.0f, 24.0f, 0.0f),
           pct ("mix", "Mezcla", 100.0f), onOff ("bypass", "Apagado", false), choice ("mode", "Modo", modeNames(), 0));

    // Afinacion
    {
        NormalisableRange<float> sp (0.0f, 200.0f, 0.1f); sp.setSkewForCentre (30.0f);
        l.add (onOff ("tune_on", "Afinaci\xc3\xb3n", true), choice ("tune_key", "Tonalidad", keyNames(), 0),
               choice ("tune_scale", "Escala", scaleNames(), 0),
               std::make_unique<AudioParameterInt> (ParameterID { "tune_mask", 1 }, "Notas", 0, 4095, maskFor (0, 0)),
               std::make_unique<AudioParameterFloat> (ParameterID { "tune_speed", 1 }, "Velocidad", sp, 20.0f, AudioParameterFloatAttributes().withLabel ("ms")),
               pct ("tune_amount", "Cantidad", 100.0f),
               std::make_unique<AudioParameterFloat> (ParameterID { "tune_tol", 1 }, "Tolerancia", NormalisableRange<float> (0.0f, 50.0f, 0.1f), 0.0f,
                                                      AudioParameterFloatAttributes().withLabel ("ct")),
               onOff ("tune_formant", "Conservar formantes", true));
    }

    // EQ de 8 bandas
    {
        struct Def { bool on; int type; float f, g, q; };
        static const Def d[numEqBands] { { true, eqHighPass, 80, 0, 0.71f }, { false, eqLowShelf, 150, 0, 0.71f }, { false, eqBell, 350, 0, 1.0f },
                                         { false, eqBell, 1000, 0, 1.0f }, { false, eqBell, 3500, 0, 1.0f }, { false, eqHighShelf, 10000, 0, 0.71f },
                                         { false, eqBell, 6000, 0, 2.0f }, { false, eqLowPass, 18000, 0, 0.71f } };
        l.add (onOff ("eq_on", "EQ", true));
        for (int b = 0; b < numEqBands; ++b)
        {
            const auto n = "EQ " + String (b + 1) + " ";
            NormalisableRange<float> fr (20.0f, 20000.0f, 1.0f); fr.setSkewForCentre (630.0f);
            NormalisableRange<float> qr (0.1f, 10.0f, 0.01f); qr.setSkewForCentre (1.0f);
            l.add (std::make_unique<AudioParameterBool> (ParameterID { eqId (b, "on"), 1 }, n + "activa", d[b].on),
                   std::make_unique<AudioParameterChoice> (ParameterID { eqId (b, "type"), 1 }, n + "tipo", eqTypeNames(), d[b].type),
                   std::make_unique<AudioParameterFloat> (ParameterID { eqId (b, "freq"), 1 }, n + "frecuencia", fr, d[b].f, AudioParameterFloatAttributes().withLabel ("Hz")),
                   std::make_unique<AudioParameterFloat> (ParameterID { eqId (b, "gain"), 1 }, n + "ganancia", NormalisableRange<float> (-18.0f, 18.0f, 0.1f), d[b].g,
                                                          AudioParameterFloatAttributes().withLabel ("dB")),
                   std::make_unique<AudioParameterFloat> (ParameterID { eqId (b, "q"), 1 }, n + "ancho Q", qr, d[b].q));
        }
    }

    // Dinamica
    l.add (onOff ("comp_on", "Compresi\xc3\xb3n activa", true), pct ("comp_amt", "Compresi\xc3\xb3n", 30.0f),
           choice ("dyn_mode", "Estilo de compresi\xc3\xb3n", dynModeNames(), 0),
           pct ("color", "Color", 15.0f), pct ("deess_amt", "De-esser", 30.0f), hz ("deess_freq", "Enfoque de-esser", 3000.0f, 12000.0f, 6500.0f));
    // Tono
    l.add (onOff ("tone_on", "Tono", true), db ("tone_low", "Graves", -12.0f, 12.0f, 0.0f), db ("tone_lowmid", "Medios graves", -12.0f, 12.0f, 0.0f),
           db ("tone_himid", "Medios agudos", -12.0f, 12.0f, 0.0f), db ("tone_high", "Agudos", -12.0f, 12.0f, 0.0f),
           choice ("tone_profile", "Perfil de tono", toneProfileNames(), 0));
    // Magia (caracter)
    l.add (onOff ("magic_on", "Magia activa", true), pct ("magic_amt", "Magia", 20.0f), choice ("char_type", "Tipo de magia", charTypeNames(), 0));
    // Espacio
    {
        NormalisableRange<float> rt (0.3f, 8.0f, 0.01f); rt.setSkewForCentre (1.8f);
        NormalisableRange<float> fb (0.0f, 90.0f, 0.1f);
        l.add (onOff ("rev_on", "Reverb activa", true), pct ("rev_amt", "Reverb", 12.0f),
               std::make_unique<AudioParameterFloat> (ParameterID { "rev_time", 1 }, "Tiempo de reverb", rt, 1.6f, AudioParameterFloatAttributes().withLabel ("s")),
               choice ("rev_type", "Tipo de reverb", revTypeNames(), 0),
               hz ("rev_lowcut", "Reverb corte graves", 20.0f, 1000.0f, 200.0f), hz ("rev_hicut", "Reverb corte agudos", 2000.0f, 20000.0f, 9000.0f),
               onOff ("dly_on", "Delay activo", true), pct ("dly_amt", "Delay", 0.0f), choice ("dly_div", "Delay divisi\xc3\xb3n", dlyDivNames(), 2),
               std::make_unique<AudioParameterFloat> (ParameterID { "dly_fb", 1 }, "Repeticiones", fb, 30.0f, AudioParameterFloatAttributes().withLabel ("%")),
               hz ("dly_lowcut", "Delay corte graves", 20.0f, 2000.0f, 300.0f), hz ("dly_hicut", "Delay corte agudos", 1000.0f, 20000.0f, 6000.0f));
    }
    return l;
}

//==============================================================================
Processor::Processor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "TOPANDROMEDA", createLayout())
{
    for (int i = 0; i < numPids; ++i)
    {
        params[(size_t) i] = apvts.getRawParameterValue (pidName (i));
        jassert (params[(size_t) i] != nullptr);
    }
    for (int b = 0; b < numEqBands; ++b)
        for (int f = 0; f < numEqFields; ++f)
        {
            eqParams[(size_t) b][(size_t) f] = apvts.getRawParameterValue (eqId (b, eqFieldName (f)));
            apvts.addParameterListener (eqId (b, eqFieldName (f)), this);
        }
    startTimerHz (10);
}

Processor::~Processor()
{
    stopTimer();
    for (int b = 0; b < numEqBands; ++b)
        for (int f = 0; f < numEqFields; ++f)
            apvts.removeParameterListener (eqId (b, eqFieldName (f)), this);
}

void Processor::parameterChanged (const juce::String&, float) { eqDirty.store (true); }

// En el hilo de la interfaz: avisa al DAW si la latencia cambio (Estudio <-> En vivo)
void Processor::timerCallback()
{
    const int l = latencyForHost.load();
    if (l != getLatencySamples()) setLatencySamples (l);
}

bool Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void Processor::setParam (const juce::String& id, float v)
{
    if (auto* prm = apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

int Processor::tuneLatency() const { return liveActive ? live.getLatency() : psola.getLatency(); }

void Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    prepared.store (false);
    if (! (sampleRate > 1000.0)) sampleRate = 44100.0;       // algunos DAW mandan 0 al escanear
    sr = sampleRate;
    chunk = juce::jlimit (32, 1024, samplesPerBlock > 0 ? samplesPerBlock : 512);
    mono.assign ((size_t) chunk, 0.0f);

    detector.setHopDivision (8);
    detector.prepare (sr);
    psola.configure (toptune::Psola::minFreq, 1.336, true);
    psola.setResync (true);
    psola.prepare (sr);
    live.prepare (sr);
    retune.prepare (sr);
    corrSemis = 0.0f; formantSm = 1.0f; samplesSinceEstimate = 0;
    liveActive = (int) get (pMode) == 1;

    for (auto& band : eq) for (auto& f : band) f.reset();
    eqDirty.store (true);
    for (auto& t : tone) for (auto& f : t) f.reset();
    for (auto& t : lastTone) t = -99.0f;
    for (auto& h : dsHp) { h.reset(); h.setIdentity(); }
    dsDet.reset(); dsEnvS = dsEnvA = dsGr = 0.0f; dsShelfGr = -1.0f; dsFocus = 0.0f;
    comp.prepare (sr);

    os.reset();
    os.initProcessing ((size_t) chunk);
    colour.prepare (sr * 2.0);
    character.prepare (sr * 2.0);

    delay.prepare (sr);
    reverb.prepare (sr);
    dlyActive = revActive = false;
    analysis.prepare (sr);

    for (auto* s : { &inGain, &outGain }) s->reset (sr, 0.05);
    inGain.setCurrentAndTargetValue (dbToGain (get (pInGain)));
    outGain.setCurrentAndTargetValue (dbToGain (get (pOutGain)));
    for (auto* s : { &wetMix, &procMix }) s->reset (sr, 0.03);
    wetMix.setCurrentAndTargetValue (get (pMix) * 0.01f);
    procMix.setCurrentAndTargetValue (get (pBypass) >= 0.5f ? 0.0f : 1.0f);

    // El anillo del original se reserva una sola vez con el tamano maximo (Estudio o En vivo)
    const int osLat = (int) std::round (os.getLatencyInSamples());
    const int maxLat = std::max (psola.getLatency(), live.getLatency()) + osLat;
    int size = 1;
    while (size < maxLat + chunk + 8) size <<= 1;
    dryRing.setSize (2, size);
    dryRing.clear();
    dryPos = 0;
    latency = tuneLatency() + osLat;
    latencyForHost.store (latency);
    setLatencySamples (latency);
    prepared.store (true);
}

void Processor::updateEq()
{
    for (int b = 0; b < numEqBands; ++b)
        for (int c = 0; c < 2; ++c)
        {
            if (eqGet (b, efOn) < 0.5f) { eq[b][c].setIdentity(); continue; }
            makeBand (eq[b][c], sr, (int) eqGet (b, efType), eqGet (b, efFreq), eqGet (b, efGain), eqGet (b, efQ));
        }
}

float Processor::bandMagnitudeDb (int b, double f) const
{
    tvc::Biquad t;
    makeBand (t, sr, (int) eqGet (b, efType), eqGet (b, efFreq), eqGet (b, efGain), eqGet (b, efQ));
    return magnitudeDb (t, f, sr);
}

float Processor::eqMagnitudeDb (double f) const
{
    float sum = 0.0f;
    for (int b = 0; b < numEqBands; ++b)
        if (eqGet (b, efOn) >= 0.5f) sum += bandMagnitudeDb (b, f);
    return sum;
}

//==============================================================================
void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numCh = std::min (2, buffer.getNumChannels());
    for (int c = numCh; c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);
    if (n == 0 || numCh == 0) return;
    // si el DAW procesa antes de preparar el plugin (pasa al escanear), el audio pasa tal cual
    if (! prepared.load()) return;

    float* L = buffer.getWritePointer (0);
    float* R = numCh > 1 ? buffer.getWritePointer (1) : nullptr;
    // Bloques grandes se procesan en trozos: nunca se reserva memoria en el hilo de audio
    for (int off = 0; off < n; off += chunk)
    {
        const int len = std::min (chunk, n - off);
        processChunk (L + off, R != nullptr ? R + off : nullptr, numCh, len);
    }
}

void Processor::processChunk (float* L, float* R, int numCh, int n)
{
    // Modo Estudio (natural) o En vivo (baja latencia)
    const bool wantLive = (int) get (pMode) == 1;
    if (wantLive != liveActive)
    {
        liveActive = wantLive; psola.reset(); live.reset();
        latency = tuneLatency() + (int) std::round (os.getLatencyInSamples());
        latencyForHost.store (latency);
    }

    // --- Original (para la mezcla y el apagado), alineado con la latencia
    const int ringSize = dryRing.getNumSamples();
    {
        auto* dl = dryRing.getWritePointer (0); auto* dr = dryRing.getWritePointer (1);
        int w = dryPos;
        for (int i = 0; i < n; ++i) { dl[w] = L[i]; dr[w] = R ? R[i] : L[i]; w = (w + 1) & (ringSize - 1); }
    }

    // --- Asistente: escucha la voz original
    for (int i = 0; i < n; ++i) mono[(size_t) i] = R ? 0.5f * (L[i] + R[i]) : L[i];
    analysis.push (mono.data(), n);

    // --- Entrada
    inGain.setTargetValue (dbToGain (get (pInGain)));
    float inPk = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = inGain.getNextValue();
        L[i] *= g; if (R) R[i] *= g;
        mono[(size_t) i] = R ? 0.5f * (L[i] + R[i]) : L[i];
        inPk = std::max (inPk, std::max (std::abs (L[i]), R ? std::abs (R[i]) : 0.0f));
    }
    meters.inDb.store (gainToDb (inPk));

    // --- AFINACION
    {
        const bool tuneOn = get (pTuneOn) >= 0.5f;
        const int mask = (int) get (pTuneMask);
        const float amount = get (pTuneAmount) * 0.01f;
        const float tol = get (pTuneTol) * 0.01f;
        const float speed = get (pTuneSpeed);
        const bool keepFormant = get (pTuneFormant) >= 0.5f;
        const float paramCoef = 1.0f - std::exp (-1.0f / (0.03f * (float) sr));
        retune.setLead (liveActive ? toptune::Retune::leadLiveMs : toptune::Retune::leadMs);
        const auto nearest = [] (float m, int mk) { return nearestAllowed (m, mk); };
        const auto isAllowed = [] (int nt, int mk) { return allowed (nt, mk); };

        for (int i = 0; i < n; ++i)
        {
            ++samplesSinceEstimate;
            if (detector.push (mono[(size_t) i]))
            {
                const double secs = samplesSinceEstimate / sr;
                const bool v = detector.isVoiced();
                const float hzv = detector.getFrequency();
                const float midi = v ? 69.0f + 12.0f * std::log2 (hzv / 440.0f) : 0.0f;
                retune.estimate (v, midi, detector.getConfidence(), samplesSinceEstimate);
                samplesSinceEstimate = 0;
                if (v) analysis.addPitch (midi, hzv, secs, detector.getConfidence());
            }
            const auto rt = retune.next (mask, speed, amount, tol, tuneOn, nearest, isAllowed);
            corrSemis = rt.corr;
            const float ratio = std::exp2 (corrSemis / 12.0f);
            formantSm += ((keepFormant ? 1.0f : ratio) - formantSm) * paramCoef;

            float r = R ? R[i] : 0.0f;
            if (liveActive) live.process (L[i], r, R != nullptr, rt.period, ratio);
            else            psola.process (L[i], r, R != nullptr, rt.period, ratio, formantSm);
            if (R) R[i] = r;

            if (i == n - 1)
            {
                meters.voiced.store (rt.voiced);
                meters.targetNote.store ((float) rt.note);
                if (rt.voiced) meters.sungMidi.store (rt.sung);
            }
        }
        meters.corrCents.store (corrSemis * 100.0f);
    }

    // --- EQ
    if (eqDirty.exchange (false)) updateEq();
    if (get (pEqOn) >= 0.5f)
        for (int c = 0; c < numCh; ++c)
        {
            float* x = c == 0 ? L : R;
            for (int i = 0; i < n; ++i)
            {
                float y = x[i];
                for (int b = 0; b < numEqBands; ++b) y = eq[b][c].process (y);
                x[i] = y;
            }
        }

    // --- DINAMICA: compresor + de-esser
    float maxGr = 0.0f, maxDs = 0.0f;
    if (get (pCompOn) >= 0.5f)
    {
        const float a = get (pCompAmt) * 0.01f;
        if (a > 0.001f)
        {
            struct M { int type; float r0, r1, att, rel, knee; };
            static const M modes[3] { { 4, 2.0f, 3.0f, 12.0f, 160.0f, 8.0f }, { 2, 3.0f, 5.0f, 3.0f, 80.0f, 4.0f }, { 5, 4.0f, 12.0f, 0.8f, 50.0f, 2.0f } };
            const auto& m = modes[juce::jlimit (0, 2, (int) get (pDynMode))];
            const float thr = -8.0f - 28.0f * a;
            comp.set (m.type, thr, m.r0 + m.r1 * a, m.att, m.rel, 0.0f, m.knee);
            const float makeup = juce::jlimit (0.0f, 12.0f, -0.55f * comp.staticGr (-10.0f));
            comp.set (m.type, thr, m.r0 + m.r1 * a, m.att, m.rel, makeup, m.knee);
            for (int i = 0; i < n; ++i)
            {
                const float l = L[i], r = R ? R[i] : l;
                const float g = comp.computeGain (l, r);
                L[i] = comp.colour (l * g);
                if (R) R[i] = comp.colour (r * g);
                maxGr = std::min (maxGr, comp.lastGr);
            }
        }
        const float dsAmt = get (pDeessAmt) * 0.01f;
        if (dsAmt > 0.001f)
        {
            const float f = std::min (get (pDeessFreq), (float) sr * 0.4f);
            const bool focusMoved = std::abs (f - dsFocus) > 1.0f;
            if (focusMoved) dsDet.setBandPass (sr, f, 1.4);
            dsFocus = f;
            const float aC = std::exp (-1.0f / (0.0008f * (float) sr)), rC = std::exp (-1.0f / (0.07f * (float) sr));
            for (int i = 0; i < n; ++i)
            {
                const float m = R ? 0.5f * (L[i] + R[i]) : L[i];
                const float s = std::abs (dsDet.process (m)), av = std::abs (m);
                dsEnvS = s + (s > dsEnvS ? aC : rC) * (dsEnvS - s);
                dsEnvA = av + (av > dsEnvA ? aC : rC) * (dsEnvA - av);
                const float over = gainToDb (dsEnvS + 1e-7f) - gainToDb (dsEnvA + 1e-7f) + 18.0f;
                const float target = juce::jlimit (0.0f, 14.0f * dsAmt, over * 2.0f * dsAmt);
                dsGr += (target - dsGr) * (target > dsGr ? 0.25f : 0.004f);
                maxDs = std::max (maxDs, dsGr);
                // estante de agudos dinamico: baja solo la zona de la "S"
                if ((i & 15) == 0 && (focusMoved || std::abs (dsGr - dsShelfGr) > 0.05f))
                {
                    dsShelfGr = dsGr;
                    for (auto& sh : dsHp) sh.setHighShelf (sr, f * 0.75, -dsGr);
                }
                L[i] = dsHp[0].process (L[i]);
                if (R) R[i] = dsHp[1].process (R[i]);
            }
        }
    }
    else comp.reset();
    meters.grDb.store (maxGr);
    meters.deessDb.store (-maxDs);

    // --- TONO: 4 bandas + perfil
    if (get (pToneOn) >= 0.5f)
    {
        const int prof = juce::jlimit (0, 3, (int) get (pToneProfile));
        float g[4] { get (pToneLow), get (pToneLowMid), get (pToneHiMid), get (pToneHigh) };
        bool any = false, changed = false;
        for (int k = 0; k < 4; ++k)
        {
            g[k] = juce::jlimit (-15.0f, 15.0f, g[k] + toneProfileOffset (prof, k));
            any = any || std::abs (g[k]) > 1.0e-3f;
            changed = changed || std::abs (g[k] - lastTone[k]) > 1.0e-4f;
        }
        if (changed)
        {
            for (int k = 0; k < 4; ++k) lastTone[k] = g[k];
            for (int c = 0; c < 2; ++c)
            {
                tone[0][c].setLowShelf (sr, toneFreqs[0], g[0]);
                tone[1][c].setPeak (sr, toneFreqs[1], 0.8, g[1]);
                tone[2][c].setPeak (sr, toneFreqs[2], 0.8, g[2]);
                tone[3][c].setHighShelf (sr, std::min (toneFreqs[3], sr * 0.4), g[3]);
            }
        }
        if (any)
            for (int c = 0; c < numCh; ++c)
            {
                float* x = c == 0 ? L : R;
                for (int i = 0; i < n; ++i)
                    x[i] = tone[3][c].process (tone[2][c].process (tone[1][c].process (tone[0][c].process (x[i]))));
            }
    }

    // --- COLOR (del compresor) + MAGIA, a 2x para que los armonicos no ensucien los agudos
    {
        const float colAmt = get (pCompOn) >= 0.5f ? get (pColor) * 0.01f : 0.0f;
        const float chAmt = get (pMagicOn) >= 0.5f ? get (pMagicAmt) * 0.01f : 0.0f;
        float* chans[2] { L, R };
        juce::dsp::AudioBlock<float> block (chans, (size_t) numCh, (size_t) n);
        auto up = os.processSamplesUp (block);
        if (colAmt > 0.001f || chAmt > 0.001f)
        {
            static const int types[3] { 1, 3, 4 };
            const int ct = juce::jlimit (0, 2, (int) get (pCharType));
            colour.set (1, colAmt * 9.0f, 0.4f, -colAmt * 2.0f);
            character.set (types[ct], chAmt * (ct == 2 ? 20.0f : 14.0f), ct == 0 ? 0.7f : 0.2f, -chAmt * (ct == 2 ? 5.0f : 3.0f));
            for (size_t c = 0; c < up.getNumChannels(); ++c)
            {
                float* x = up.getChannelPointer (c);
                for (size_t i = 0; i < up.getNumSamples(); ++i)
                {
                    float y = x[i];
                    if (colAmt > 0.001f) y = colour.process (y, (int) c);
                    if (chAmt > 0.001f)  y = character.process (y, (int) c);
                    x[i] = y;
                }
            }
        }
        os.processSamplesDown (block);
    }

    // --- ESPACIO: delay sincronizado al tempo + reverb
    {
        double bpm = 120.0;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto b = pos->getBpm()) bpm = juce::jlimit (40.0, 300.0, *b);
        static const double beats[3] { 0.25, 0.5, 1.0 };
        const float dMix = get (pDlyOn) >= 0.5f ? get (pDlyAmt) * 0.01f : 0.0f;
        if (dMix > 0.001f && ! dlyActive) delay.reset();
        dlyActive = dMix > 0.001f;
        if (dlyActive)
        {
            delay.set ((float) (60000.0 / bpm * beats[juce::jlimit (0, 2, (int) get (pDlyDiv))]), get (pDlyFb) * 0.01f, dMix,
                       get (pDlyHiCut), true, get (pDlyLowCut), 0.12f, 0.12f, 0.45f, 0.8f, 0);
            for (int i = 0; i < n; ++i)
            {
                float l = L[i], r = R ? R[i] : L[i];
                delay.process (l, r);
                L[i] = R ? l : 0.5f * (l + r);
                if (R) R[i] = r;
            }
        }
        const float rMix = get (pRevOn) >= 0.5f ? get (pRevAmt) * 0.01f : 0.0f;
        if (rMix > 0.001f && ! revActive) reverb.reset();
        revActive = rMix > 0.001f;
        if (revActive)
        {
            static const int fdnType[3] { 1, 0, 2 };
            static const float size[3] { 0.65f, 0.45f, 0.95f };
            const int t = juce::jlimit (0, 2, (int) get (pRevType));
            reverb.set (fdnType[t], 18.0f, get (pRevTime), size[t], 0.45f, 0.4f, 0.75f, get (pRevLowCut), get (pRevHiCut), 0.3f, 1.0f);
            for (int i = 0; i < n; ++i)
            {
                float wl, wr;
                reverb.process (L[i], R ? R[i] : L[i], wl, wr);
                if (R) { L[i] += wl * rMix; R[i] += wr * rMix; }
                else L[i] += 0.5f * (wl + wr) * rMix;
            }
        }
    }

    // --- SALIDA: volumen, mezcla con el original y apagado
    outGain.setTargetValue (dbToGain (get (pOutGain)));
    wetMix.setTargetValue (get (pMix) * 0.01f);
    procMix.setTargetValue (get (pBypass) >= 0.5f ? 0.0f : 1.0f);
    float outPk = 0.0f;
    {
        const auto* dl = dryRing.getReadPointer (0); const auto* dr = dryRing.getReadPointer (1);
        int rd = (dryPos - latency + ringSize) & (ringSize - 1);
        for (int i = 0; i < n; ++i)
        {
            const float og = outGain.getNextValue(), wm = wetMix.getNextValue(), pm = procMix.getNextValue();
            const float xl = dl[rd], xr = dr[rd];
            rd = (rd + 1) & (ringSize - 1);
            float l = xl + wm * (L[i] * og - xl);
            float r = xr + wm * ((R ? R[i] : L[i]) * og - xr);
            l = xl + pm * (l - xl);
            r = xr + pm * (r - xr);
            if (! std::isfinite (l)) l = 0.0f;
            if (! std::isfinite (r)) r = 0.0f;
            L[i] = R ? l : 0.5f * (l + r);
            if (R) R[i] = r;
            outPk = std::max (outPk, std::max (std::abs (L[i]), R ? std::abs (R[i]) : 0.0f));
        }
    }
    dryPos = (dryPos + n) & (ringSize - 1);
    meters.outDb.store (gainToDb (outPk));
    tapPost.push (L, R, n);
}

//==============================================================================
// Asistente
Processor::AssistState Processor::getAssistState() const
{
    if (analysis.isActive()) return AssistState::listening;
    if (analysis.isReady() && ! consumed) return AssistState::ready;
    return AssistState::idle;
}

void Processor::startListening()
{
    report = {};
    consumed = false;
    analysis.start();
}

void Processor::stopListening() { analysis.cancel(); }

juce::ValueTree Processor::captureParams() { return apvts.copyState(); }

void Processor::restoreParams (const juce::ValueTree& t)
{
    if (! t.isValid()) return;
    for (auto* prm : getParameters())
        if (auto* wp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            const auto node = t.getChildWithProperty ("id", wp->getParameterID());
            if (node.isValid())
                wp->setValueNotifyingHost (wp->convertTo0to1 ((float) node.getProperty ("value")));
        }
}

static void applyEqFromReport (Processor& pr, const tvc::VoiceAnalysis::Report& r)
{
    auto band = [&] (int b, bool on, int type, float f, float g, float q)
    {
        pr.setParam (eqId (b, "on"), on ? 1.0f : 0.0f);
        pr.setParam (eqId (b, "type"), (float) type);
        pr.setParam (eqId (b, "freq"), f);
        pr.setParam (eqId (b, "gain"), g);
        pr.setParam (eqId (b, "q"), q);
    };
    pr.setParam ("eq_on", 1.0f);
    band (0, true, eqHighPass, juce::jlimit (40.0f, 200.0f, r.lowCut), 0.0f, 0.71f);
    band (1, r.lowLabel != "Correctos", eqLowShelf, 160.0f, -2.0f, 0.71f);
    band (2, r.cutResonance, eqBell, r.midFreq, r.midGain, r.midQ);
    band (3, false, eqBell, 1000.0f, 0.0f, 1.0f);
    band (4, r.presGain > 0.4f, eqBell, 4000.0f, r.presGain, 0.9f);
    band (5, true, eqHighShelf, 11000.0f, r.presenceLabel == "Poca" ? 2.5f : 1.0f, 0.71f);
    band (6, false, eqBell, 6000.0f, 0.0f, 2.0f);
    band (7, false, eqLowPass, 18000.0f, 0.0f, 0.71f);
}

bool Processor::applyAssist()
{
    if (! analysis.isReady()) return false;
    consumed = true;
    report = analysis.computeReport();
    if (! report.valid) return false;

    undo.beginNewTransaction();
    if (! assisted.isValid() || showingOriginal) original = captureParams();
    setParam ("in_gain", juce::jlimit (-12.0f, 12.0f, report.inGain));
    applyEqFromReport (*this, report);
    setParam ("comp_on", 1.0f);
    setParam ("comp_amt", report.dynRange > 14.0f ? 50.0f : report.dynRange > 8.0f ? 38.0f : 26.0f);
    setParam ("dyn_mode", 0.0f);
    setParam ("color", 20.0f);
    setParam ("deess_freq", juce::jlimit (4000.0f, 10000.0f, report.sibHz));
    setParam ("deess_amt", report.sibLabel == "Alta" ? 65.0f : report.sibLabel == "Moderada" ? 45.0f : 25.0f);
    setParam ("tune_on", 1.0f);
    setParam ("tune_key", (float) report.keyRoot);
    setParam ("tune_scale", report.minor ? 1.0f : 0.0f);
    setParam ("tune_mask", (float) maskFor (report.keyRoot, report.minor ? 1 : 0));
    setParam ("tune_amount", 85.0f);
    setParam ("tune_speed", 25.0f);
    setParam ("tune_tol", 10.0f);
    setParam ("tone_on", 1.0f);
    setParam ("tone_low", 0.0f); setParam ("tone_lowmid", 0.0f); setParam ("tone_himid", 0.0f);
    setParam ("tone_high", report.presenceLabel == "Poca" ? 1.5f : 0.0f);
    setParam ("tone_profile", 0.0f);
    setParam ("magic_on", 1.0f); setParam ("char_type", 0.0f); setParam ("magic_amt", 20.0f);
    setParam ("rev_on", 1.0f); setParam ("rev_type", 0.0f); setParam ("rev_amt", 14.0f); setParam ("rev_time", 1.5f);
    setParam ("dly_on", 1.0f); setParam ("dly_div", 2.0f); setParam ("dly_amt", 7.0f); setParam ("dly_fb", 25.0f);
    assisted = captureParams();
    showingOriginal = false;
    currentPresetName = juce::String::fromUTF8 ("Asistida");
    return true;
}

void Processor::matchEqToVoice()
{
    if (report.valid) { undo.beginNewTransaction(); applyEqFromReport (*this, report); }
}

void Processor::showOriginal (bool toOriginal)
{
    if (! assisted.isValid() || toOriginal == showingOriginal) return;
    if (toOriginal) { assisted = captureParams(); restoreParams (original); }
    else            { restoreParams (assisted); }
    showingOriginal = toOriginal;
}

void Processor::resetAssist()
{
    if (assisted.isValid()) restoreParams (original);
    original = {}; assisted = {}; report = {};
    showingOriginal = false;
    analysis.cancel();
}

//==============================================================================
// Presets de fabrica
namespace
{
    struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> p {
            { "Estrella natural", { { "tune_amount", 60 }, { "tune_speed", 40 }, { "tune_tol", 15 }, { "comp_amt", 25 }, { "rev_amt", 10 } } },
            { "Pop luminoso", { { "tune_amount", 90 }, { "tune_speed", 20 }, { "comp_amt", 40 }, { "tone_himid", 2 }, { "tone_high", 2 },
                                { "char_type", 1 }, { "magic_amt", 25 }, { "rev_amt", 16 }, { "rev_time", 1.8f }, { "dly_amt", 10 } } },
            { "Trap en \xc3\xb3rbita", { { "tune_amount", 100 }, { "tune_speed", 5 }, { "comp_amt", 50 }, { "dyn_mode", 1 }, { "tone_himid", 2 },
                                         { "char_type", 2 }, { "magic_amt", 30 }, { "rev_type", 1 }, { "rev_amt", 8 },
                                         { "dly_div", 1 }, { "dly_amt", 12 }, { "dly_fb", 35 } } },
            { "Reguet\xc3\xb3n al frente", { { "tune_amount", 100 }, { "tune_speed", 10 }, { "comp_amt", 55 }, { "dyn_mode", 1 }, { "tone_low", 1 },
                                             { "tone_himid", 3 }, { "magic_amt", 25 }, { "rev_amt", 10 }, { "rev_time", 1.2f },
                                             { "dly_div", 1 }, { "dly_amt", 8 } } },
            { "R&B nebulosa", { { "tune_amount", 75 }, { "tune_speed", 35 }, { "tune_tol", 10 }, { "comp_amt", 35 }, { "tone_profile", 1 },
                                { "magic_amt", 30 }, { "rev_type", 2 }, { "rev_amt", 18 }, { "rev_time", 2.4f }, { "dly_amt", 12 } } },
            { "Rap seco", { { "tune_amount", 40 }, { "tune_speed", 60 }, { "comp_amt", 60 }, { "dyn_mode", 2 }, { "tone_himid", 2 },
                            { "char_type", 2 }, { "magic_amt", 25 }, { "rev_type", 1 }, { "rev_amt", 5 } } },
            { "Balada en el espacio", { { "tune_amount", 70 }, { "tune_speed", 45 }, { "tune_tol", 15 }, { "comp_amt", 30 }, { "tone_profile", 3 },
                                        { "rev_type", 2 }, { "rev_amt", 25 }, { "rev_time", 3.2f }, { "dly_amt", 15 }, { "dly_fb", 40 } } },
            { "Locuci\xc3\xb3n clara", { { "tune_on", 0 }, { "comp_amt", 45 }, { "eq1_freq", 90 }, { "tone_low", 1.5f }, { "tone_himid", 2 },
                                         { "deess_amt", 50 }, { "magic_amt", 10 }, { "rev_amt", 0 }, { "dly_amt", 0 } } },
            { "Afinaci\xc3\xb3n rob\xc3\xb3tica", { { "tune_amount", 100 }, { "tune_speed", 0 }, { "comp_amt", 45 }, { "dyn_mode", 1 },
                                                     { "tone_himid", 2 }, { "rev_amt", 12 }, { "dly_div", 1 }, { "dly_amt", 10 } } },
            { "Polvo estelar lo-fi", { { "tune_amount", 60 }, { "tune_speed", 50 }, { "comp_amt", 40 }, { "tone_high", -4 }, { "tone_himid", -2 },
                                       { "char_type", 2 }, { "magic_amt", 55 }, { "eq8_on", 1 }, { "eq8_freq", 7000 }, { "rev_type", 1 },
                                       { "rev_amt", 15 }, { "dly_div", 1 }, { "dly_amt", 15 } } },
            { "Coro supernova", { { "tune_amount", 100 }, { "tune_speed", 10 }, { "comp_amt", 50 }, { "dyn_mode", 1 }, { "char_type", 1 },
                                  { "magic_amt", 25 }, { "tone_profile", 3 }, { "rev_type", 2 }, { "rev_amt", 18 }, { "rev_time", 2.2f }, { "dly_amt", 12 } } },
            { "Eco de cometa", { { "tune_amount", 85 }, { "tune_speed", 20 }, { "comp_amt", 40 }, { "dly_div", 1 }, { "dly_amt", 22 },
                                 { "dly_fb", 45 }, { "rev_amt", 10 } } },
        };
        return p;
    }
}

int Processor::numFactoryPresets() { return (int) presets().size(); }
juce::String Processor::factoryPresetName (int i)
{
    return juce::String::fromUTF8 (presets()[(size_t) juce::jlimit (0, numFactoryPresets() - 1, i)].name);
}

void Processor::applyFactoryPreset (int i)
{
    i = juce::jlimit (0, numFactoryPresets() - 1, i);
    undo.beginNewTransaction();
    const int keepKey = (int) get (pTuneKey), keepScale = (int) get (pTuneScale), keepMask = (int) get (pTuneMask);
    const float keepMode = get (pMode), keepIn = get (pInGain), keepOut = get (pOutGain);
    for (auto* prm : getParameters())
        if (auto* wp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            wp->setValueNotifyingHost (wp->getDefaultValue());
    // la tonalidad, el modo y los volumenes son de la cancion, no del preset
    setParam ("tune_key", (float) keepKey); setParam ("tune_scale", (float) keepScale); setParam ("tune_mask", (float) keepMask);
    setParam ("mode", keepMode); setParam ("in_gain", keepIn); setParam ("out_gain", keepOut);
    for (const auto& [id, v] : presets()[(size_t) i].v) setParam (id, v);
    currentFactory = i;
    currentPresetName = factoryPresetName (i);
}

juce::File Processor::userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("AnalogHM").getChildFile ("Top Andromeda").getChildFile ("Presets");
}

bool Processor::saveUserPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    userPresetFolder().createDirectory();
    auto state = captureParams();
    state.setProperty ("presetName", name.trim(), nullptr);
    if (auto xml = state.createXml())
        if (xml->writeTo (userPresetFolder().getChildFile (clean + ".andro")))
        {
            currentPresetName = name.trim();
            return true;
        }
    return false;
}

bool Processor::loadUserPreset (const juce::File& f)
{
    if (auto xml = juce::XmlDocument::parse (f))
    {
        const auto t = juce::ValueTree::fromXml (*xml);
        if (! t.hasType (apvts.state.getType())) return false;
        undo.beginNewTransaction();
        restoreParams (t);
        currentPresetName = t.getProperty ("presetName", f.getFileNameWithoutExtension()).toString();
        return true;
    }
    return false;
}

void Processor::switchSlot (int s)
{
    s = juce::jlimit (0, 1, s);
    if (s == slot) return;
    slots[slot] = captureParams();
    slot = s;
    if (slots[s].isValid()) restoreParams (slots[s]);
    else slots[s] = captureParams();
}

//==============================================================================
void Processor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", currentPresetName, nullptr);
    state.setProperty ("uiScale", (double) uiScale.load(), nullptr);
    state.removeChild (state.getChildWithName ("ORIGINAL"), nullptr);
    state.removeChild (state.getChildWithName ("ASSISTED"), nullptr);
    if (original.isValid() && assisted.isValid())
    {
        juce::ValueTree o ("ORIGINAL"), a ("ASSISTED");
        o.appendChild (original.createCopy(), nullptr);
        a.appendChild (assisted.createCopy(), nullptr);
        state.appendChild (o, nullptr);
        state.appendChild (a, nullptr);
        state.setProperty ("showingOriginal", showingOriginal, nullptr);
    }
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (! t.hasType (apvts.state.getType())) return;
        const auto o = t.getChildWithName ("ORIGINAL"), a = t.getChildWithName ("ASSISTED");
        if (o.isValid() && a.isValid() && o.getNumChildren() > 0 && a.getNumChildren() > 0)
        {
            original = o.getChild (0).createCopy();
            assisted = a.getChild (0).createCopy();
            showingOriginal = (bool) t.getProperty ("showingOriginal", false);
        }
        currentPresetName = t.getProperty ("presetName", "Estrella natural").toString();
        uiScale.store (juce::jlimit (0.6f, 2.0f, (float) (double) t.getProperty ("uiScale", 1.0)));
        t.removeChild (o, nullptr);
        t.removeChild (a, nullptr);
        apvts.replaceState (t);
        eqDirty.store (true);
    }
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace andro

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new andro::Processor(); }
