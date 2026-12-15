#include "TopOrbitProcessor.h"
#include "TopOrbitEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout TopOrbitProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto addF = [&ps] (const String& id, const String& name, NormalisableRange<float> r, float def, String unit, int decimals)
    {
        auto toText = [unit, decimals] (float v, int) { return String (v, decimals) + (unit.isNotEmpty() ? " " + unit : String()); };
        auto fromText = [] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue(); };
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                          AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction (toText).withValueFromStringFunction (fromText)));
    };
    auto addB = [&ps] (const String& id, const String& name, bool def)
    { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto hz = [] (float lo, float hi, float centre) { NormalisableRange<float> r (lo, hi, 0.1f); r.setSkewForCentre (centre); return r; };

    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "bands", 1 }, "Bandas", StringArray { "1", "2", "3", "4" }, 0));
    addF ("x1", "Corte 1", hz (30.0f, 15000.0f, 700.0f), 150.0f, "Hz", 0);
    addF ("x2", "Corte 2", hz (30.0f, 15000.0f, 700.0f), 1500.0f, "Hz", 0);
    addF ("x3", "Corte 3", hz (30.0f, 15000.0f, 700.0f), 7000.0f, "Hz", 0);
    for (int b = 0; b < orb::maxBands; ++b)
    {
        const String n (b + 1);
        addF (bandId ("w", b), "Ancho " + n, { -100.0f, 100.0f, 0.1f }, 0.0f, "", 0);
        addB (bandId ("on", b), "Banda " + n + " activa", true);
        addB (bandId ("solo", b), "Solo " + n, false);
        addF (bandId ("pan", b), "Paneo " + n, { -100.0f, 100.0f, 0.1f }, 0.0f, "", 0);
        addF (bandId ("rot", b), "Giro " + n, { -45.0f, 45.0f, 0.1f }, 0.0f, String::fromUTF8 ("\xc2\xb0"), 0);
    }
    addB ("link", "Unir bandas", false);
    addB ("stz", "Expansor de mono", false);
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "stzmode", 1 }, "Modo del expansor", StringArray { "Cometa", "Nebulosa" }, 1));
    addF ("stzamt", "Cantidad del expansor", { 0.0f, 100.0f, 0.1f }, 40.0f, "%", 0);
    addB ("gravity", "Gravedad", false);
    addF ("gravhz", "Frecuencia de Gravedad", hz (40.0f, 400.0f, 120.0f), 120.0f, "Hz", 0);
    addF ("out", "Salida", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB", 1);
    addB ("power", "Encendido", true);
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "shield", 1 }, "Escudo de fase", StringArray { "Apagado", "Proteger", "Corregir" }, 1));
    addF ("rec", "Recuperar lados", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0);
    return { ps.begin(), ps.end() };
}

TopOrbitProcessor::TopOrbitProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "TopOrbit", createLayout())
{
    for (auto& s : scopeL) s.store (0.0f);
    for (auto& s : scopeR) s.store (0.0f);
    for (auto& w : bandWidth) w.store (0.0f);
    for (auto& w : bandCorr) w.store (1.0f);
    for (auto& w : bandLevel) w.store (-90.0f);
    for (auto& w : shieldCut) w.store (0.0f);
}

bool TopOrbitProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo()) return false;
    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

orb::Settings TopOrbitProcessor::settings() const
{
    orb::Settings s;
    s.bands = juce::jlimit (1, orb::maxBands, 1 + (int) p ("bands"));
    for (int k = 0; k < orb::maxBands - 1; ++k) s.xover[(size_t) k] = p ("x" + juce::String (k + 1));
    // los cortes siempre en orden y separados al menos un tercio de octava
    for (int k = 1; k < orb::maxBands - 1; ++k) s.xover[(size_t) k] = std::max (s.xover[(size_t) k], s.xover[(size_t) k - 1] * 1.26f);
    for (int b = 0; b < orb::maxBands; ++b)
    {
        s.width[(size_t) b] = p (bandId ("w", b));
        s.on[(size_t) b] = p (bandId ("on", b)) > 0.5f;
        s.solo[(size_t) b] = p (bandId ("solo", b)) > 0.5f;
        s.pan[(size_t) b] = p (bandId ("pan", b));
        s.rot[(size_t) b] = p (bandId ("rot", b));
    }
    s.shield = juce::jlimit (0, 2, (int) p ("shield"));
    s.recover = p ("rec");
    s.stereoize = p ("stz") > 0.5f;
    s.stzMode = juce::jlimit (0, 1, (int) p ("stzmode"));
    s.stzAmount = p ("stzamt");
    s.gravity = p ("gravity") > 0.5f;
    s.gravityHz = p ("gravhz");
    s.outDb = p ("out");
    return s;
}

void TopOrbitProcessor::prepareToPlay (double sampleRate_, int samplesPerBlock)
{
    sr = sampleRate_ > 1000.0 ? sampleRate_ : 44100.0;
    sampleRate.store (sr);
    maxBlock = std::max (1, samplesPerBlock);
    splitter.prepare (sr, maxBlock); splitter.reset();
    gravity.prepare (sr, maxBlock); gravity.reset();
    nebula.prepare (sr); recNeb.prepare (sr, true); recNeb.reset();
    for (auto& sh : shields) sh.prepare (sr);
    stzHp.setLow (140.0, sr); stzHp.reset();
    stzLp.setLow (9000.0, sr); stzLp.reset();
    cometLen = std::max (1, (int) std::round (0.011 * sr));     // Cometa: 11 ms de retardo
    cometLine.assign ((size_t) cometLen, 0.0f); cometPos = 0;

    const auto s = settings();
    xoverNow = s.xover; splitter.setCutoffs (xoverNow);
    gravity.setCutoff (s.gravityHz);
    for (int b = 0; b < orb::maxBands; ++b)
    {
        widthR[(size_t) b].reset (sr, 0.04, 1.0f); gainR[(size_t) b].reset (sr, 0.02, 1.0f);
        rotR[(size_t) b].reset (sr, 0.04, s.rot[(size_t) b]); panR[(size_t) b].reset (sr, 0.04, s.pan[(size_t) b]);
        updateRot (b, s.rot[(size_t) b]); updatePan (b, s.pan[(size_t) b]);
    }
    stzR.reset (sr, 0.05, 0.0f); outR.reset (sr, 0.05, 1.0f); recR.reset (sr, 0.05, s.recover * 0.01f);
    powerR.reset (sr, 0.03, p ("power") > 0.5f ? 1.0f : 0.0f);
    gravR.reset (sr, 0.05, s.gravity ? 1.0f : 0.0f);
    lastBands = s.bands;
    cLR = cLL = cRR = 0.0; bM.fill (0.0); bS.fill (0.0); outAcc = 0.0;
    bLL.fill (0.0); bRR.fill (0.0); bLR.fill (0.0);
    prepared = true;
}

void TopOrbitProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int inChs = std::min (getTotalNumInputChannels(), buffer.getNumChannels());
    if (! prepared || n == 0 || buffer.getNumChannels() < 2) return;
    if (inChs == 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);     // entrada mono: se procesa como estereo

    const auto s = settings();
    if (s.bands != lastBands) { splitter.reset(); lastBands = s.bands; }
    // los cortes se mueven suave (sin clicks al arrastrar)
    bool moved = false;
    for (int k = 0; k < orb::maxBands - 1; ++k)
    {
        auto& c = xoverNow[(size_t) k]; const float t = s.xover[(size_t) k];
        if (std::abs (t - c) > 0.01f) { c = std::abs (t / c - 1.0f) < 0.002f ? t : c * std::pow (t / c, 0.35f); moved = true; }
    }
    if (moved) splitter.setCutoffs (xoverNow);
    gravity.setCutoff (s.gravityHz);

    bool anySolo = false;
    for (int b = 0; b < s.bands; ++b) anySolo = anySolo || s.solo[(size_t) b];
    for (int b = 0; b < orb::maxBands; ++b)
    {
        const bool active = b < s.bands && s.on[(size_t) b];
        widthR[(size_t) b].set (active ? 1.0f + s.width[(size_t) b] * 0.01f : 1.0f);
        gainR[(size_t) b].set (anySolo && ! s.solo[(size_t) b] ? 0.0f : 1.0f);
    }
    const float stzGain = s.stereoize ? s.stzAmount * 0.01f * (s.stzMode == 0 ? 0.8f : 0.9f) : 0.0f;
    stzR.set (stzGain);
    outR.set (juce::Decibels::decibelsToGain (s.outDb));
    powerR.set (p ("power") > 0.5f ? 1.0f : 0.0f);
    gravR.set (s.gravity ? 1.0f : 0.0f);
    recR.set (s.recover * 0.01f);
    for (int b = 0; b < orb::maxBands; ++b) { rotR[(size_t) b].set (s.rot[(size_t) b]); panR[(size_t) b].set (s.pan[(size_t) b]); }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    const double mA = 1.0 - std::exp (-1.0 / (0.3 * sr));
    int sp = scopePos.load (std::memory_order_relaxed);
    float bands[orb::maxBands][2];

    for (int i = 0; i < n; ++i)
    {
        const float l = L[i], r = R[i];
        float m = 0.5f * (l + r), sd = 0.5f * (l - r);

        // 1. expansor de mono: crea Lados a partir del Medio (la suma en mono no cambia)
        const float g = stzR.next();
        double dec;
        if (s.stzMode == 0)
        {
            dec = cometLine[(size_t) cometPos]; cometLine[(size_t) cometPos] = m;
            if (++cometPos >= cometLen) cometPos = 0;
            dec = stzLp.lp (dec);
            nebula.process (m);            // mantiene la otra cadena al dia para cambiar de modo sin saltos
        }
        else
        {
            dec = nebula.process (m);      // el Medio con la fase girada distinto en cada frecuencia
            cometLine[(size_t) cometPos] = m; if (++cometPos >= cometLen) cometPos = 0;
        }
        dec = stzHp.hp (dec);
        sd += g * (float) dec;

        // 2. gravedad: graves en mono
        float mg = m, sg = sd;
        gravity.process (mg, sg);
        const float gv = gravR.next();
        m += gv * (mg - m); sd += gv * (sg - sd);

        // 3. bandas: ancho (con escudo de fase), giro y paneo
        float mo = 0.0f, so = 0.0f, lost = 0.0f;
        if (s.bands == 1) { bands[0][0] = m; bands[0][1] = sd; }
        else splitter.split (m, sd, s.bands, bands);
        for (int b = 0; b < orb::maxBands; ++b)
        {
            const size_t ub = (size_t) b;
            const float wu = widthR[ub].next(), gg = gainR[ub].next();
            if (rotR[ub].left > 0) updateRot (b, rotR[ub].next());
            if (panR[ub].left > 0) updatePan (b, panR[ub].next());
            if (b >= s.bands) continue;
            const float im = bands[b][0], is = bands[b][1];
            const float w = wu * shields[ub].process (im, is, wu, s.on[ub] ? s.shield : 0);
            if (w < 1.0f) lost += gg * (1.0f - w) * is;          // lo que se quita de los lados (para Recuperar)
            float bm = gg * im, bs = gg * w * is;
            const float rm = rotC[ub] * bm + rotS[ub] * bs, rs = rotC[ub] * bs - rotS[ub] * bm;   // giro en M/S
            const float bl = (rm + rs) * panL[ub], br = (rm - rs) * panRt[ub];                  // paneo (balance)
            bm = 0.5f * (bl + br); bs = 0.5f * (bl - br);
            mo += bm; so += bs;
            bM[ub] += mA * ((double) bm * bm - bM[ub]);
            bS[ub] += mA * ((double) bs * bs - bS[ub]);
            bLL[ub] += mA * ((double) bl * bl - bLL[ub]); bRR[ub] += mA * ((double) br * br - bRR[ub]); bLR[ub] += mA * ((double) bl * br - bLR[ub]);
        }
        // 4. recuperar lados: lo quitado vuelve al centro con la fase girada (se oye tambien en mono)
        const float rg = recR.next();
        const float back = (float) recNeb.process (lost);
        mo += rg * back;

        // 5. salida y encendido
        const float og = outR.next(), pw = powerR.next();
        const float yl = (mo + so) * og, yr = (mo - so) * og;
        const float ol = l + pw * (yl - l), orr = r + pw * (yr - r);
        L[i] = ol; R[i] = orr;

        cLR += mA * ((double) ol * orr - cLR); cLL += mA * ((double) ol * ol - cLL); cRR += mA * ((double) orr * orr - cRR);
        outAcc += mA * (0.5 * ((double) ol * ol + (double) orr * orr) - outAcc);
        scopeL[(size_t) sp].store (ol, std::memory_order_relaxed);
        scopeR[(size_t) sp].store (orr, std::memory_order_relaxed);
        if (++sp >= orb::scopeSize) sp = 0;
    }
    scopePos.store (sp, std::memory_order_release);

    const double e = cLL + cRR;
    if (e > 1.0e-9) { correlation.store ((float) juce::jlimit (-1.0, 1.0, cLR / std::sqrt (std::max (cLL * cRR, 1.0e-30)))); balance.store ((float) ((cRR - cLL) / e)); }
    else { correlation.store (1.0f); balance.store (0.0f); }
    outDb.store ((float) (10.0 * std::log10 (std::max (2.0 * outAcc, 1e-12))));
    for (int b = 0; b < orb::maxBands; ++b)
    {
        const size_t ub = (size_t) b;
        const double t = bM[ub] + bS[ub];
        bandWidth[ub].store (t > 1.0e-10 ? (float) (bS[ub] / t) : 0.0f);
        const double ee = bLL[ub] * bRR[ub];
        bandCorr[ub].store (ee > 1.0e-20 ? (float) juce::jlimit (-1.0, 1.0, bLR[ub] / std::sqrt (ee)) : 1.0f);
        bandLevel[ub].store ((float) (10.0 * std::log10 (std::max (0.5 * (bLL[ub] + bRR[ub]), 1.0e-12))));
        shieldCut[ub].store (b < s.bands ? 1.0f - shields[ub].g : 0.0f);
    }
}

void TopOrbitProcessor::updateRot (int b, float deg)
{
    const float a = deg * juce::MathConstants<float>::pi / 180.0f;
    rotC[(size_t) b] = std::cos (a); rotS[(size_t) b] = std::sin (a);
}
void TopOrbitProcessor::updatePan (int b, float v)
{
    // balance: el lado hacia donde se panea queda igual, el otro baja con curva de coseno
    const float p = juce::jlimit (-1.0f, 1.0f, v * 0.01f), h = juce::MathConstants<float>::halfPi;
    panL[(size_t) b] = p > 0.0f ? std::cos (p * h) : 1.0f;
    panRt[(size_t) b] = p < 0.0f ? std::cos (-p * h) : 1.0f;
}

//==============================================================================
struct OrbPreset { const char* name; std::vector<std::pair<const char*, float>> v; };
static const std::vector<OrbPreset>& presets()
{
    static const std::vector<OrbPreset> list {
        { "Inicial",                       { } },
        { "Voz principal centrada",        { { "bands", 2 }, { "x1", 250 }, { "x2", 4000 }, { "w1", -100 }, { "w2", -40 }, { "w3", 15 } } },
        { "Coros envolventes",             { { "bands", 2 }, { "x1", 300 }, { "x2", 3500 }, { "w1", -60 }, { "w2", 45 }, { "w3", 60 }, { "stz", 1 }, { "stzamt", 30 } } },
        { "Master ancho y seguro",         { { "bands", 3 }, { "x1", 140 }, { "x2", 900 }, { "x3", 6000 }, { "w1", -100 }, { "w2", 0 }, { "w3", 12 }, { "w4", 25 } } },
        { "Graves en mono",                { { "gravity", 1 }, { "gravhz", 120 } } },
        { "Pad gigante",                   { { "bands", 1 }, { "x1", 200 }, { "w1", -50 }, { "w2", 70 }, { "stz", 1 }, { "stzamt", 55 }, { "gravity", 1 }, { "gravhz", 160 } } },
        { "Mono a estereo (Nebulosa)",     { { "stz", 1 }, { "stzmode", 1 }, { "stzamt", 60 }, { "gravity", 1 } } },
        { "Guitarra doblada (Cometa)",     { { "stz", 1 }, { "stzmode", 0 }, { "stzamt", 50 }, { "gravity", 1 }, { "gravhz", 150 } } },
        { "Brillo abierto",                { { "bands", 1 }, { "x1", 5000 }, { "w2", 45 } } },
        { "Estrechar agudos",              { { "bands", 1 }, { "x1", 6000 }, { "w2", -50 } } },
        { "Bateria con aire",              { { "bands", 2 }, { "x1", 180 }, { "x2", 5000 }, { "w1", -100 }, { "w2", 10 }, { "w3", 35 } } },
        { "Revisar en mono",               { { "w1", -100 }, { "w2", -100 }, { "w3", -100 }, { "w4", -100 } } },
        { "Estrechar sin perder volumen",  { { "bands", 2 }, { "x1", 250 }, { "x2", 4000 }, { "w1", -100 }, { "w2", -60 }, { "w3", -30 }, { "rec", 70 } } },
        { "Mezcla ancha protegida",        { { "bands", 3 }, { "x1", 150 }, { "x2", 1000 }, { "x3", 6000 }, { "w1", -100 }, { "w2", 15 }, { "w3", 35 }, { "w4", 50 }, { "shield", 2 } } },
        { "Agudos girados a la derecha",   { { "bands", 1 }, { "x1", 5000 }, { "rot2", 15 } } },
    };
    return list;
}
int TopOrbitProcessor::getNumPrograms() { return (int) presets().size(); }
const juce::String TopOrbitProcessor::getProgramName (int i)
{ return juce::isPositiveAndBelow (i, (int) presets().size()) ? juce::String::fromUTF8 (presets()[(size_t) i].name) : juce::String(); }
void TopOrbitProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size())) return;
    currentProgram = index;
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (rp->getParameterID() != "power") rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [id, val] : presets()[(size_t) index].v)
        if (auto* rp = apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (val));
}

void TopOrbitProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}
void TopOrbitProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* TopOrbitProcessor::createEditor() { return new TopOrbitEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopOrbitProcessor(); }
