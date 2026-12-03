#include "TopMixCheckProcessor.h"
#include "TopMixCheckEditor.h"

namespace
{
    // metas listas: sonoridad integrada, tolerancia, limite de true peak y perfil de balance tonal
    struct Target { const char* es; const char* en; float lufs, tol, tp; int profile; };
    const std::vector<Target>& targets()
    {
        static const std::vector<Target> t {
            { "Streaming (Spotify / YouTube) -14", "Streaming (Spotify / YouTube) -14", -14.0f, 1.0f, -1.0f, 2 },
            { "Apple Music -16", "Apple Music -16", -16.0f, 1.0f, -1.0f, 2 },
            { "Reggaetón / urbano -7", "Reggaeton / urban -7", -7.0f, 1.0f, -1.0f, 0 },
            { "Trap / hip-hop -8", "Trap / hip-hop -8", -8.0f, 1.0f, -1.0f, 1 },
            { "Pop comercial -9", "Commercial pop -9", -9.0f, 1.0f, -1.0f, 2 },
            { "Electrónica / club -6", "Electronic / club -6", -6.0f, 1.0f, -1.0f, 4 },
            { "Rock -9", "Rock -9", -9.0f, 1.0f, -1.0f, 3 },
            { "Acústico / balada -12", "Acoustic / ballad -12", -12.0f, 1.5f, -1.0f, 5 },
            { "Podcast / voz -16", "Podcast / voice -16", -16.0f, 1.0f, -1.5f, 6 },
            { "Cine y TV (EBU R128) -23", "Film & TV (EBU R128) -23", -23.0f, 1.0f, -1.0f, 2 } };
        return t;
    }
    juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
}

juce::AudioProcessorValueTreeState::ParameterLayout TopMixCheckProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "target", 1 }, "Meta (LUFS)", NormalisableRange<float> (-30.0f, -4.0f, 0.1f), -14.0f,
                                                         AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " LUFS"; })));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "tol", 1 }, "Tolerancia", NormalisableRange<float> (0.5f, 4.0f, 0.1f), 1.0f,
                                                         AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String::fromUTF8 ("±") + String (v, 1) + " LU"; })));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "tpLimit", 1 }, U ("Límite true peak"), NormalisableRange<float> (-3.0f, 0.0f, 0.1f), -1.0f,
                                                         AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dBTP"; })));
    StringArray prof;
    for (auto& p : tmc::profiles()) prof.add (U (p.es));
    prof.add ("Mi referencia");
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "profile", 1 }, U ("Referencia tonal"), prof, 2));
    return { ps.begin(), ps.end() };
}

TopMixCheckProcessor::TopMixCheckProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopMixCheck", createLayout())
{
    for (int b = 0; b < tmc::numBands; ++b) { relShort[(size_t) b] = -100.0f; relLong[(size_t) b] = -100.0f; bandWidth[(size_t) b] = 0.0f; bandCorr[(size_t) b] = 1.0f; }
}

bool TopMixCheckProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void TopMixCheckProcessor::prepareToPlay (double sr, int)
{
    fs = sr > 1000.0 ? sr : 48000.0;
    meter.prepare (fs);
    bands.prepare (fs);
    wCoef = 1.0 - std::exp (-1.0 / (0.3 * fs));
    doReset();
}

void TopMixCheckProcessor::doReset()
{
    meter.reset(); bands.reset();
    events.clear(); dismissedUpTo = 0; clips = 0;
    lr = l2 = r2 = 0; inClip[0] = inClip[1] = false;
    lastTp = lastClip = -100; tHigh = tLow = tPhase = tBass = tBal = tPsr = 0; tOkHigh = tOkPhase = tOkBass = tOkBal = tOkPsr = tOkLow = 0;
    fHigh = fLow = fPhase = fBass = fBal = fPsr = false;
    bandClock = 0; silentFor = 0; measured = 0; measuredSecs = 0.0f;
    bandState.fill (0);
}

void TopMixCheckProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), chs = buffer.getNumChannels();
    if (n == 0 || chs == 0) return;
    if (resetReq.exchange (false)) doReset();
    const float* L = buffer.getReadPointer (0);
    const float* R = chs > 1 ? buffer.getReadPointer (1) : nullptr;
    const double dt = (double) n / fs;

    // ¿esta sonando? (si el programa no dice, se mide siempre)
    bool play = true; double pos = -1.0;
    if (auto* ph = getPlayHead())
        if (auto p = ph->getPosition())
        {
            play = p->getIsPlaying();
            if (auto t = p->getTimeInSeconds()) pos = *t;
        }
    float pk = 0.0f;
    for (int c = 0; c < std::min (2, chs); ++c) pk = std::max (pk, buffer.getMagnitude (c, 0, n));
    silentFor = pk < 1.0e-5f ? silentFor + dt : 0.0;
    const bool sig = silentFor < 1.0;
    playing = play; signal = sig;
    const bool measure = play && sig;
    if (measure) { measured += dt; measuredSecs = (float) measured; }
    const float t = pos >= 0.0 ? (float) pos : (float) measured;
    songTime = t;

    meter.process (L, R, n, play);
    const bool cap = capturing.load();
    bands.process (L, R, n, measure, cap && sig);
    if (cap) captureSecs = (float) ((double) bands.capturedSamples() / fs);

    // clips (cada vez que una muestra toca 0 dBFS cuenta una vez) + anchura total + osciloscopio
    int w = scopePos.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        const float x0 = L[i], x1 = R != nullptr ? R[i] : L[i];
        const float a = std::max (std::abs (x0), std::abs (x1));
        const bool over = a >= 0.99997f;
        if (over && ! inClip[0] && play)
        {
            ++clips;
            if (t - lastClip > 1.0f) { events.push (tmc::evClip, t, 20.0f * std::log10 (a)); lastClip = t; }
        }
        inClip[0] = over;
        lr += (x0 * x1 - lr) * wCoef; l2 += (x0 * x0 - l2) * wCoef; r2 += (x1 * x1 - r2) * wCoef;
        scopeL[(size_t) w] = x0; scopeR[(size_t) w] = x1; w = (w + 1) & (scopeSize - 1);
    }
    scopePos.store (w, std::memory_order_release);
    {
        const double m = l2 + r2 + 2 * lr, s = l2 + r2 - 2 * lr;
        width = m > 1e-14 ? (float) (100.0 * std::sqrt (std::max (0.0, s) / m)) : (s > 1e-14 ? 400.0f : 0.0f);
    }
    // bandas
    const auto rs = tmc::Bands::relative (bands.shortTerm()), rl = tmc::Bands::relative (bands.longTerm());
    for (int b = 0; b < tmc::numBands; ++b)
    {
        relShort[(size_t) b] = rs[(size_t) b];
        relLong[(size_t) b] = bands.measuredSamples() > (long long) (2.0 * fs) ? rl[(size_t) b] : rs[(size_t) b];
        bandWidth[(size_t) b] = tmc::Bands::width (bands.shortTerm()[(size_t) b]);
        bandCorr[(size_t) b] = tmc::Bands::corr (bands.shortTerm()[(size_t) b]);
    }
    if (measure) checkEvents (dt, t);
}

// ------------------------------------------------------------------------------------------------------------
// avisos: cada uno se dispara una vez por "salida de rango" y se vuelve a armar cuando todo vuelve a la normalidad
void TopMixCheckProcessor::checkEvents (double dtd, float t)
{
    const float dt = (float) dtd;
    const float S = meter.shortTerm.load(), tgt = target(), tl = tol();
    // true peak sobre el limite
    const float tpNow = std::max (meter.tpCur[0].load(), meter.tpCur[1].load());
    if (tpNow > tpLimit() && t - lastTp > 1.0f) { events.push (tmc::evTruePeak, t, tpNow); lastTp = t; }
    auto sustained = [dt] (bool cond, float& on, float& ok, bool& fired, float need, float rearm) -> bool
    {
        if (cond) { on += dt; ok = 0; } else { on = 0; ok += dt; if (ok >= rearm) fired = false; }
        if (! fired && on >= need) { fired = true; return true; }
        return false;
    };
    if (measured > 3.0)
    {
        if (sustained (S > tgt + tl, tHigh, tOkHigh, fHigh, 2.0f, 1.0f)) events.push (tmc::evLoudHigh, t, S);
        if (sustained (S < tgt - tl - 3.0f && S > -60.0f, tLow, tOkLow, fLow, 8.0f, 2.0f)) events.push (tmc::evLoudLow, t, S);
        const float psr = meter.tpRecent.load() - S;
        if (sustained (psr < 6.0f && S > -40.0f, tPsr, tOkPsr, fPsr, 5.0f, 3.0f)) events.push (tmc::evPsrLow, t, psr);
    }
    const float corr = meter.correlation.load();
    if (sustained (corr < -0.3f, tPhase, tOkPhase, fPhase, 0.5f, 1.0f)) events.push (tmc::evPhase, t, corr);
    const float bc = bandCorr[0].load();
    if (sustained (bc < 0.3f && relShort[0].load() > -20.0f, tBass, tOkBass, fBass, 1.0f, 2.0f)) events.push (tmc::evBassWide, t, bc);
    const float bal = meter.balance.load(), balDb = 10.0f * std::log10 ((1.0f + bal + 1e-6f) / (1.0f - bal + 1e-6f));
    if (sustained (std::abs (balDb) > 1.5f, tBal, tOkBal, fBal, 3.0f, 2.0f)) events.push (tmc::evBalance, t, balDb);
    // balance tonal (promedio largo): se revisa cada 5 s despues de 10 s medidos
    bandClock += dtd;
    if (measured > 10.0 && bandClock >= 5.0)
    {
        bandClock = 0;
        const auto c = refCenter(), tlr = refTol();
        for (int b = 0; b < tmc::numBands; ++b)
        {
            const float d = relLong[(size_t) b].load() - c[(size_t) b];
            const int st = d > tlr[(size_t) b] ? 1 : d < -tlr[(size_t) b] ? -1 : 0;
            if (st != bandState[(size_t) b] && st != 0) events.push (st > 0 ? tmc::evBandHigh : tmc::evBandLow, t, d, b);
            bandState[(size_t) b] = st;
        }
    }
}

// ------------------------------------------------------------------------------------------------------------
// referencia
bool TopMixCheckProcessor::usingCapturedRef() const { return profile() == tmc::numProfiles && hasRef; }
std::array<float, tmc::numBands> TopMixCheckProcessor::refCenter() const
{
    if (usingCapturedRef()) return refBands;
    static std::array<std::array<float, tmc::numBands>, tmc::numProfiles> cache = []
    {
        std::array<std::array<float, tmc::numBands>, tmc::numProfiles> c {};
        for (int i = 0; i < tmc::numProfiles; ++i) c[(size_t) i] = tmc::modelBands (tmc::profiles()[(size_t) i].m);
        return c;
    }();
    return cache[(size_t) juce::jlimit (0, tmc::numProfiles - 1, profile())];
}
std::array<float, tmc::numBands> TopMixCheckProcessor::refTol() const
{
    if (usingCapturedRef()) return { 2.5f, 2.0f, 2.5f, 3.0f };
    return tmc::profiles()[(size_t) juce::jlimit (0, tmc::numProfiles - 1, profile())].tol;
}
void TopMixCheckProcessor::startCapture() { bands.clearCapture(); captureSecs = 0.0f; capturing = true; }
void TopMixCheckProcessor::stopCapture()
{
    capturing = false;
    if (bands.capturedSamples() < (long long) (2.0 * fs)) return;          // muy poco audio: no se guarda
    refBands = tmc::Bands::relative (bands.captured());
    hasRef = true;
    refLufs = meter.integrated.load();
    if (auto* p = apvts.getParameter ("profile")) p->setValueNotifyingHost (p->convertTo0to1 ((float) tmc::numProfiles));
}
void TopMixCheckProcessor::setRefCurve (const std::vector<float>& relDb) { refCurve = relDb; }

// ------------------------------------------------------------------------------------------------------------
int TopMixCheckProcessor::getNumPrograms() { return (int) targets().size(); }
const juce::String TopMixCheckProcessor::getProgramName (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return {};
    return U (lang.load() == 1 ? targets()[(size_t) i].en : targets()[(size_t) i].es);
}
void TopMixCheckProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return;
    currentProgram = i;
    const auto& t = targets()[(size_t) i];
    auto set = [this] (const char* id, float v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    set ("target", t.lufs); set ("tol", t.tol); set ("tpLimit", t.tp);
    if (! usingCapturedRef()) set ("profile", (float) t.profile);
}

void TopMixCheckProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("program", currentProgram, nullptr);
    st.setProperty ("view", view.load(), nullptr);
    st.setProperty ("lang", lang.load(), nullptr);
    st.setProperty ("spec", specMode.load(), nullptr);
    st.setProperty ("hasRef", hasRef, nullptr);
    st.setProperty ("refLufs", refLufs, nullptr);
    juce::String rb; for (float v : refBands) rb << juce::String (v, 3) << " ";
    st.setProperty ("refBands", rb.trim(), nullptr);
    juce::String rc; for (float v : refCurve) rc << juce::String (v, 2) << " ";
    st.setProperty ("refCurve", rc.trim(), nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopMixCheckProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml);
        if (! t.isValid() || ! t.hasType (apvts.state.getType())) return;
        currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) t.getProperty ("program", 0));
        view = juce::jlimit (0, 2, (int) t.getProperty ("view", 1));
        lang = juce::jlimit (0, 1, (int) t.getProperty ("lang", 0));
        specMode = juce::jlimit (0, 1, (int) t.getProperty ("spec", 0));
        hasRef = (bool) t.getProperty ("hasRef", false);
        refLufs = (float) t.getProperty ("refLufs", -100.0f);
        juce::StringArray rb; rb.addTokens (t.getProperty ("refBands").toString(), " ", "");
        for (int b = 0; b < tmc::numBands && b < rb.size(); ++b) refBands[(size_t) b] = rb[b].getFloatValue();
        if (rb.size() < tmc::numBands) hasRef = false;
        juce::StringArray rc; rc.addTokens (t.getProperty ("refCurve").toString(), " ", "");
        refCurve.clear(); for (auto& s : rc) if (s.isNotEmpty()) refCurve.push_back (s.getFloatValue());
        apvts.replaceState (t);
    }
}
juce::AudioProcessorEditor* TopMixCheckProcessor::createEditor() { return new TopMixCheckEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopMixCheckProcessor(); }
