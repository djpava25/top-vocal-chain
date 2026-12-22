#include "TopChoirProcessor.h"
#include "TopChoirEditor.h"

using choir::numParts;

namespace
{
juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
template <typename T> T lim (T v, T a, T b) { return v < a ? a : v > b ? b : v; }
const char* const noteNames[12]{ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
float gainOf (float db) { return db <= -59.9f ? 0.0f : std::pow (10.0f, db / 20.0f); }

template <typename P> std::vector<P> joinRanges (std::vector<P> v)
{
    std::sort (v.begin(), v.end());
    std::vector<P> o;
    for (const auto& q : v)
    {
        if (q.second <= q.first) continue;
        if (! o.empty() && q.first <= o.back().second)
            o.back().second = std::max (o.back().second, q.second);
        else
            o.push_back (q);
    }
    return o;
}
struct Bytes
{
    static void put (juce::MemoryOutputStream& o, const juce::MemoryBlock& b)
    {
        o.writeInt64 ((juce::int64) b.getSize());
        o.write (b.getData(), b.getSize());
    }
    static bool get (juce::MemoryInputStream& i, juce::MemoryBlock& b)
    {
        const auto n = i.readInt64();
        if (n < 0 || n > i.getNumBytesRemaining()) return false;
        b.reset();
        return n == 0 || i.readIntoMemoryBlock (b, (juce::pointer_sized_int) n) == (size_t) n;
    }
};
constexpr int sincTaps = 32, sincPhases = 256;
std::vector<float> sincTable (double cut)
{
    std::vector<float> w ((size_t) ((sincPhases + 1) * sincTaps));
    for (int p = 0; p <= sincPhases; ++p)
    {
        double s = 0;
        for (int q = 0; q < sincTaps; ++q)
        {
            const double e = q - (sincTaps / 2 - 1) - (double) p / sincPhases, z = juce::MathConstants<double>::pi * e * cut,
                         u = (std::abs (e) < 1e-9 ? 1.0 : std::sin (z) / z) *
                             (0.5 + 0.5 * std::cos (juce::MathConstants<double>::pi * lim (e / (sincTaps / 2), -1.0, 1.0)));
            w[(size_t) (p * sincTaps + q)] = (float) u;
            s += u;
        }
        for (int q = 0; q < sincTaps; ++q) w[(size_t) (p * sincTaps + q)] /= (float) s;
    }
    return w;
}
// las perillas que obligan a cantar de nuevo; las demas actuan al momento
bool needsVoices (const juce::String& id)
{
    static const char* const ids[]{ "model",      "key",     "scale", "unison",  "oct_up", "oct_down", "third_up", "third_down", "fifth_up",
                                    "fifth_down", "singers", "loose", "vibrato", "effort", "gender",   "tune",     "hall" };
    for (auto* i : ids)
        if (id == i) return true;
    return false;
}
const char* const allIds[]{ "model",      "mic",       "key",        "scale",       "unison",      "oct_up",        "oct_down",    "third_up",
                            "third_down", "fifth_up",  "fifth_down", "stereo",      "singers",     "loose",         "vibrato",     "effort",
                            "gender",     "tune",      "hall",       "room",        "width",       "bright",        "lead",        "lead_on",
                            "choir",      "lv_unison", "lv_oct_up",  "lv_oct_down", "lv_third_up", "lv_third_down", "lv_fifth_up", "lv_fifth_down" };
}

const char* TopChoirProcessor::partParam (int p)
{
    static const char* const ids[numParts]{ "unison", "oct_up", "oct_down", "third_up", "third_down", "fifth_up", "fifth_down" };
    return ids[lim (p, 0, (int) numParts - 1)];
}
const char* TopChoirProcessor::levelParam (int p)
{
    static const char* const ids[numParts]{ "lv_unison", "lv_oct_up", "lv_oct_down", "lv_third_up", "lv_third_down", "lv_fifth_up", "lv_fifth_down" };
    return ids[lim (p, 0, (int) numParts - 1)];
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout TopChoirProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto flag = [&ps] (const char* id, const String& name, bool def)
    { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID{ id, 1 }, name, def)); };
    auto pick = [&ps] (const char* id, const String& name, const StringArray& c, int def)
    { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID{ id, 1 }, name, c, def)); };
    auto knob = [&ps] (const char* id, const String& name, float a, float b, float def, const char* unit)
    {
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID{ id, 1 }, name, NormalisableRange<float> (a, b, 0.0f), def,
                                                             AudioParameterFloatAttributes().withLabel (unit)));
    };
    StringArray styles, mics, keys, halls;
    for (auto& s : choir::styles()) styles.add (s.name);
    for (auto* m : choir::micNames()) mics.add (m);
    for (auto* n : noteNames) keys.add (n);
    for (auto& h : choir::halls()) halls.add (h.name);
    const auto& himno = choir::styles()[7];
    pick ("model", "Estilo", styles, 7);
    pick ("mic", "Microfono", mics, 1);
    pick ("key", "Tonalidad", keys, 0);
    pick ("scale", "Escala", { "Cromatica", "Mayor", "Menor" }, 0);
    flag ("oct_up", "Octava arriba", false);
    flag ("oct_down", "Octava abajo", false);
    flag ("third_up", "Tercera arriba", false);
    flag ("third_down", "Tercera abajo", false);
    flag ("fifth_up", "Quinta arriba", false);
    flag ("fifth_down", "Quinta abajo", false);
    flag ("stereo", "Estereo", true);
    flag ("unison", "Unisono", true);
    ps.push_back (std::make_unique<AudioParameterInt> (ParameterID{ "singers", 1 }, "Cantantes", 2, choir::maxSingers, himno.singers));
    knob ("loose", "Soltura", 0, 100, himno.loose * 100, "%");
    knob ("vibrato", "Vibrato", 0, 100, himno.vibrato * 100, "%");
    knob ("effort", "Fuerza", 0, 100, himno.effort * 100, "%");
    knob ("gender", "Hombres y mujeres", -100, 100, himno.gender * 100, "");
    knob ("tune", "Afinacion", 0, 100, himno.tune * 100, "%");
    pick ("hall", "Lugar", halls, himno.hall);
    knob ("room", "Sala", 0, 100, himno.room * 100, "%");
    knob ("width", "Ancho", 0, 150, 100, "%");
    knob ("bright", "Brillo", -100, 100, himno.bright * 100, "");
    knob ("lead", "Tu voz", -60, 6, 0, "dB");
    flag ("lead_on", "Oir tu voz", true);
    knob ("choir", "Coro", -60, 6, 0, "dB");
    for (int p = 0; p < numParts; ++p)
        knob (levelParam (p), "Volumen " + U (choir::partInfo (p).name).toLowerCase().replace (U ("í"), "i").replace (U ("ú"), "u"), -24, 6, 0, "dB");
    return { ps.begin(), ps.end() };
}

TopChoirProcessor::TopChoirProcessor() :
    AudioProcessor (
        BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
    juce::Thread ("Top Choir"), apvts (*this, nullptr, "TopChoir", createLayout())
{
    formats.registerBasicFormats();
    const float n = std::numeric_limits<float>::quiet_NaN();
    spots.fill ({ n, n });
    for (auto& r : rec) r.store (nullptr);
    for (auto* id : allIds) apvts.addParameterListener (id, this);
    mixAt = mixNow();
    startThread();
}

TopChoirProcessor::~TopChoirProcessor()
{
    for (auto* id : allIds) apvts.removeParameterListener (id, this);
    cancelListen = true;
    stale = true;
    armed = false;
    signalThreadShouldExit();
    notify();
    stopThread (20000);
    cancelPendingUpdate();
    clearRecording();
    delete incoming.exchange (nullptr);
    delete now;
    delete before;
    emptyTrash();
}

bool TopChoirProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet(), in = l.getMainInputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && in == out;
}

void TopChoirProcessor::parameterChanged (const juce::String& id, float)
{
    // puede venir del hilo de audio: aqui solo se avisa
    if (needsVoices (id))
        stale = true;
    else if (id.startsWith ("lv_"))
        levelsMoved = true;
    soundVersion.fetch_add (1);
}
void TopChoirProcessor::setValue (const char* id, float v)
{
    if (auto* p = apvts.getParameter (id))
    {
        const float x = p->convertTo0to1 (v);
        if (std::abs (x - p->getValue()) > 1.0e-6f) p->setValueNotifyingHost (x);
    }
}
void TopChoirProcessor::applyStyle (int i)
{
    const auto& s = choir::styles()[(size_t) lim (i, 0, (int) choir::styles().size() - 1)];
    setValue ("model", (float) i);
    setValue ("singers", (float) s.singers);
    setValue ("loose", s.loose * 100);
    setValue ("vibrato", s.vibrato * 100);
    setValue ("effort", s.effort * 100);
    setValue ("gender", s.gender * 100);
    setValue ("tune", s.tune * 100);
    setValue ("hall", (float) s.hall);
    setValue ("room", s.room * 100);
    setValue ("bright", s.bright * 100);
}

void TopChoirProcessor::prepareToPlay (double sampleRate, int)
{
    hostRate = sampleRate;
    fadeLen = juce::jmax (1, (int) (sampleRate * 0.020));
    for (auto& t : tmp) t.assign ((size_t) chunk, 0.0f);
    for (auto& t : raw) t.assign ((size_t) (chunk * 8 + sincTaps + 8), 0.0f);
    if (sinc.empty()) sinc = sincTable (0.94);
    desk.prepare (sampleRate);
    deskIdle = true;
    prevGain = 0;
    flow = 0;
}

//==============================================================================
// La cancion puede cambiar de frecuencia con el coro ya cantado (al abrir un proyecto pasa siempre): la nota y el sitio se recalculan aqui
void TopChoirProcessor::fit (Tape* t, double hr) noexcept
{
    if (t == nullptr || t->voice == nullptr || std::abs (t->rate - hr) < 1.0e-6) return;
    t->rate = hr;
    t->ratio = t->voice->rate / hr;
    t->start = std::round (t->voice->origin / t->ratio);
}
void TopChoirProcessor::toTrash (Tape* t) noexcept
{
    if (t == nullptr) return;
    int a, n, b, m;
    trashFifo.prepareToWrite (1, a, n, b, m);
    if (n > 0)
    {
        trash[(size_t) a] = t;
        trashFifo.finishedWrite (1);
    }
}
void TopChoirProcessor::emptyTrash()
{
    int a, n, b, m;
    trashFifo.prepareToRead (trashFifo.getNumReady(), a, n, b, m);
    for (int i = 0; i < n; ++i) delete trash[(size_t) (a + i)];
    for (int i = 0; i < m; ++i) delete trash[(size_t) (b + i)];
    trashFifo.finishedRead (n + m);
}

std::array<float, numParts> TopChoirProcessor::partGains() const
{
    std::array<float, numParts> g;
    for (int p = 0; p < numParts; ++p) g[(size_t) p] = value (partParam (p)) > 0.5f ? gainOf (value (levelParam (p))) : 0.0f;
    return g;
}
TopChoirProcessor::Mix TopChoirProcessor::mixNow() const
{
    Mix m;
    m.part = partGains();
    m.hall = 0.011f * value ("room");
    m.lead = value ("lead_on") > 0.5f ? gainOf (value ("lead")) : 0.0f;
    m.choir = gainOf (value ("choir"));
    return m;
}
choir::Desk::Set TopChoirProcessor::deskNow (const choir::Desk::Set& base) const
{
    auto d = base;
    d.bright = value ("bright") / 100.0f;
    d.mic = (int) value ("mic");
    d.width = value ("stereo") > 0.5f ? value ("width") / 100.0f : 0.0f;
    return d;
}

// suma lo que canta el coro (y la voz guia) desde la muestra 'first' de la cinta, a la frecuencia del DAW
void TopChoirProcessor::read (const Tape& t, double first, int n, const Mix& a, const Mix& b, float* l, float* r, float* gl, float* gr) noexcept
{
    const double pos = first * t.ratio;
    const bool same = std::abs (t.ratio - 1.0) < 1e-9 && std::abs (pos - std::round (pos)) < 1e-6;
    const juce::int64 from = same ? (juce::int64) std::llround (pos) : (juce::int64) std::floor (pos) - (sincTaps / 2 - 1);
    const int m = same ? n : juce::jmin ((int) raw[0].size(), (int) std::ceil (n * t.ratio) + sincTaps + 2);
    float* x[4]{ same ? l : raw[0].data(), same ? r : raw[1].data(), same ? gl : raw[2].data(), same ? gr : raw[3].data() };
    for (auto* q : x) std::fill (q, q + m, 0.0f);
    const float inv = 1.0f / (float) m;
    for (const auto& k : t.takes)
    {
        if (k == nullptr || k->at >= from + m || k->at + k->length <= from) continue;
        const int i0 = (int) juce::jmax ((juce::int64) 0, k->at - from), i1 = (int) juce::jmin ((juce::int64) m, k->at + k->length - from),
                  off = (int) (from - k->at);
        for (size_t p = 0; p < numParts; ++p)
        {
            const auto& q = k->part[p];
            if (q.l.empty() || (a.part[p] <= 0 && b.part[p] <= 0)) continue;
            const float g0 = a.part[p], gs = (b.part[p] - a.part[p]) * inv;
            const float *sl = q.l.data() + off, *sr = q.r.data() + off;
            for (int i = i0; i < i1; ++i)
            {
                const float g = g0 + gs * (float) i;
                x[0][i] += g * sl[i];
                x[1][i] += g * sr[i];
            }
        }
    }
    if (t.hall != nullptr && (a.hall > 0 || b.hall > 0))
    {
        const int N = (int) t.hall->l.size(), i0 = (int) juce::jlimit ((juce::int64) 0, (juce::int64) m, -from),
                  i1 = (int) juce::jlimit ((juce::int64) 0, (juce::int64) m, (juce::int64) N - from);
        const float gs = (b.hall - a.hall) * inv;
        for (int i = i0; i < i1; ++i)
        {
            const float g = a.hall + gs * (float) i;
            x[0][i] += g * t.hall->l[(size_t) (from + i)];
            x[1][i] += g * t.hall->r[(size_t) (from + i)];
        }
    }
    if (t.voice != nullptr && t.voice->size() > 0)
    {
        const auto &vl = t.voice->audio->front(), &vr = t.voice->audio->back();
        const int i0 = (int) juce::jlimit ((juce::int64) 0, (juce::int64) m, -from),
                  i1 = (int) juce::jlimit ((juce::int64) 0, (juce::int64) m, (juce::int64) vl.size() - from);
        for (int i = i0; i < i1; ++i)
        {
            x[2][i] = vl[(size_t) (from + i)];
            x[3][i] = vr[(size_t) (from + i)];
        }
    }
    if (same) return;
    float* out[4]{ l, r, gl, gr };
    for (int i = 0; i < n; ++i)
    {
        const double u = pos + i * t.ratio - (double) from;
        const int i0 = (int) u, p = (int) std::lround ((u - i0) * sincPhases), s = i0 - (sincTaps / 2 - 1);
        const float* w = &sinc[(size_t) (p * sincTaps)];
        for (int c = 0; c < 4; ++c)
        {
            float v = 0;
            if (s >= 0 && s + sincTaps <= m)
                for (int q = 0; q < sincTaps; ++q) v += w[q] * x[c][s + q];
            out[c][i] = v;
        }
    }
}

void TopChoirProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), inCh = getTotalNumInputChannels(), outCh = juce::jmin (2, getTotalNumOutputChannels());
    for (int ch = inCh; ch < getTotalNumOutputChannels(); ++ch) buffer.clear (ch, 0, n);
    bool playing = false;
    juce::int64 pos = 0;
    if (auto* ph = getPlayHead())
        if (auto p = ph->getPosition())
        {
            playing = p->getIsPlaying();
            if (auto t = p->getTimeInSamples()) pos = *t;
            if (auto b = p->getBpm()) bpm.store (*b);
            if (auto ts = p->getTimeSignature()) sigNum.store (ts->numerator);
        }
    hostPlaying.store (playing);
    hostPos.store ((double) pos);
    // al exportar la cancion el DAW no va en tiempo real: si el coro aun se esta cantando se espera, para que no falte en el archivo
    if (! isNonRealtime() || ! playing)
        waited = 0;
    else if (follow.load() && ! armed.load() && status.load() != Empty)
        for (; waited < 45000 && (stale.load() || busy.load()); ++waited) juce::Thread::sleep (2);
    if (fadeLeft == 0)
        if (auto* t = incoming.exchange (nullptr))
        {
            before = now;
            now = t;
            fadeLeft = fadeLen;
        }
    fit (now, hostRate.load());
    fit (before, hostRate.load());
    if (n == 0 || tmp[0].empty()) return;

    // ---- TRANSFERIR: guarda lo que entra, anclado a la linea de tiempo; mientras tanto se oye la entrada tal cual ----
    if (armed.load())
    {
        recBusy.store (true);
        if (armed.load())
        {
            if (playing)
            {
                quietBlocks = 0;
                juce::int64 base = recBase.load();
                if (base == std::numeric_limits<juce::int64>::min())
                {
                    base = pos - (juce::int64) (recSlots / 2) * recSize;
                    recBase.store (base);
                }
                if (pos != segB)
                {
                    if (segB > segA)
                    {
                        int a, c, b, m;
                        segFifo.prepareToWrite (1, a, c, b, m);
                        if (c > 0)
                        {
                            segs[(size_t) a] = { segA, segB };
                            segFifo.finishedWrite (1);
                        }
                    }
                    segA = pos;
                }
                const float* l = inCh > 0 ? buffer.getReadPointer (0) : nullptr;
                const float* r = inCh > 1 ? buffer.getReadPointer (1) : l;
                for (int i = 0; i < n && l != nullptr;)
                {
                    const juce::int64 k = pos + i - base;
                    const int slot = (int) (k >> recBits), at = (int) (k & (recSize - 1)), m = juce::jmin (n - i, recSize - at);
                    if (k < 0 || slot >= recSlots) break;
                    auto* c = rec[(size_t) slot].load();
                    if (c == nullptr)
                        for (int q = recSlots - 8; q < recSlots; ++q)
                            if (q != slot && (c = rec[(size_t) q].exchange (nullptr)) != nullptr)
                            {
                                rec[(size_t) slot].store (c);
                                break;
                            } // las ultimas 8 casillas son la reserva
                    if (c != nullptr)
                    {
                        std::copy (l + i, l + i + m, c->l.begin() + at);
                        std::copy (r + i, r + i + m, c->r.begin() + at);
                    }
                    i += m;
                }
                segB = pos + n;
                recCount.fetch_add (n);
                playPos.store (now != nullptr && now->voice != nullptr ? (double) (pos - (juce::int64) now->start) * now->ratio
                                                                       : (double) (pos - segA));
            }
            else if (recCount.load() > (int) (hostRate.load() * 0.2) && ++quietBlocks == 4)
                recStopped.store (true); // el DAW se paro: la toma termina sola
        }
        recBusy.store (false);
        return;
    }
    if (now == nullptr) return;

    const Mix want = mixNow();
    const float ease = 1.0f - std::exp (-(float) chunk / (0.025f * (float) hostRate.load()));
    float* o0 = buffer.getWritePointer (0);
    float* o1 = outCh > 1 ? buffer.getWritePointer (1) : nullptr;
    const bool along = playing && follow.load() && now->voice != nullptr;
    if (playing)
    {
        previewing.store (false);
        prevGain = 0;
        seekTo.store (-1.0);
        wantStop.store (false);
    }
    const double sk = playing ? -1.0 : seekTo.exchange (-1.0);
    double next = -1.0;
    if (sk >= 0)
    {
        next = sk / now->ratio;
        previewing.store (true);
    }
    const bool solo = ! playing && previewing.load();
    if (! along && ! solo && flow <= 0)
    {
        // nada que hacer: la pista pasa tal cual
        mixAt = want;
        if (fadeLeft > 0)
        {
            fadeLeft = 0;
            toTrash (before);
            before = nullptr;
        }
        if (! deskIdle)
        {
            desk.reset();
            deskIdle = true;
        }
        return;
    }
    desk.set (deskNow (now->desk));
    if (deskIdle)
    {
        desk.reset();
        deskIdle = false;
    }
    bool stop = wantStop.exchange (false);
    const double end = now->length / now->ratio, lf = loopFrom.load() / now->ratio, lt = loopTo.load() / now->ratio;
    const float ramp = (float) (0.004 * hostRate.load()), g1 = 1.0f / ramp, flowStep = 1.0f / (0.012f * (float) hostRate.load());
    float top = 0;
    for (int done = 0; done < n;)
    {
        const int m = juce::jmin (chunk, n - done);
        Mix to = mixAt;
        for (size_t p = 0; p < numParts; ++p) to.part[p] += ease * (want.part[p] - to.part[p]);
        to.hall += ease * (want.hall - to.hall);
        to.lead += ease * (want.lead - to.lead);
        to.choir += ease * (want.choir - to.choir);
        const double first = playing ? (double) (pos + done) - now->start : prevPos;
        float *cl = tmp[0].data(), *cr = tmp[1].data(), *gl = tmp[2].data(), *gr = tmp[3].data();
        read (*now, first, m, mixAt, to, cl, cr, gl, gr);
        const float trim = now->trim;
        for (int i = 0; i < m; ++i)
        {
            cl[i] *= trim;
            cr[i] *= trim;
        }
        if (fadeLeft > 0)
        {
            if (before != nullptr)
            {
                float *bl = tmp[4].data(), *br = tmp[5].data(), *hl = tmp[6].data(), *hr = tmp[7].data();
                read (*before, first + now->start - before->start, m, mixAt, to, bl, br, hl, hr);
                for (int i = 0; i < m; ++i)
                {
                    const float w = (float) juce::jmax (0, fadeLeft - i) / (float) fadeLen;
                    cl[i] += (bl[i] * before->trim - cl[i]) * w;
                    cr[i] += (br[i] * before->trim - cr[i]) * w;
                    gl[i] += (hl[i] - gl[i]) * w;
                    gr[i] += (hr[i] - gr[i]) * w;
                }
            }
            fadeLeft = juce::jmax (0, fadeLeft - m);
            if (fadeLeft == 0)
            {
                toTrash (before);
                before = nullptr;
            }
        }
        desk.process (cl, cr, m);
        const float cs = (to.choir - mixAt.choir) / (float) m, ls = (to.lead - mixAt.lead) / (float) m;
        float *a = o0 + done, *b = o1 != nullptr ? o1 + done : nullptr;
        for (int i = 0; i < m; ++i)
        {
            const float c = (mixAt.choir + cs * (float) i) * now->back, g = mixAt.lead + ls * (float) i;
            float L = cl[i] * c, R = cr[i] * c;
            top = juce::jmax (top, std::abs (L), std::abs (R));
            if (playing)
            {
                // con la cancion: tu pista sigue sonando (a su volumen) y encima va el coro
                flow = along ? juce::jmin (1.0f, flow + flowStep) : juce::jmax (0.0f, flow - flowStep);
                if (b != nullptr)
                {
                    a[i] = a[i] * (1 + (g - 1) * flow) + L * flow;
                    b[i] = b[i] * (1 + (g - 1) * flow) + R * flow;
                }
                else
                    a[i] = a[i] * (1 + (g - 1) * flow) + 0.5f * (L + R) * flow;
                continue;
            }
            // dentro del plugin, con el DAW parado
            flow = juce::jmax (0.0f, flow - flowStep);
            if (next < 0 && ! stop)
            {
                if (lf >= 0 && lt > lf + 2 * ramp && prevPos >= lt - ramp && prevPos < lt + 2 * ramp)
                    next = lf;
                else if (prevPos >= end - ramp)
                    stop = true;
            }
            prevGain = next >= 0 || stop ? prevGain - g1 : juce::jmin (1.0f, prevGain + g1);
            if (prevGain <= 0)
            {
                prevGain = 0;
                if (next >= 0)
                {
                    prevPos = next - 1; // la proxima muestra ya sale de alli
                    next = -1;
                }
                else if (stop)
                {
                    previewing.store (false);
                    stop = false;
                }
            }
            if (solo)
            {
                const float k = prevGain;
                if (b != nullptr)
                {
                    a[i] = (gl[i] * g + L) * k;
                    b[i] = (gr[i] * g + R) * k;
                }
                else
                    a[i] = 0.5f * (gl[i] * g + L + gr[i] * g + R) * k;
            }
            prevPos += 1.0;
        }
        mixAt = to;
        done += m;
    }
    if (next >= 0) seekTo.store (next * now->ratio);
    if (stop && previewing.load()) wantStop.store (true);
    playPos.store ((playing ? (double) (pos + n) - now->start : prevPos) * now->ratio);
    meter.store (juce::jmax (top, meter.load() * 0.86f));
}

void TopChoirProcessor::startPreview (double from)
{
    wantStop.store (false);
    seekTo.store (juce::jmax (0.0, from));
}

//==============================================================================
void TopChoirProcessor::say (const juce::String& s)
{
    notice = s;
    noticeCount.fetch_add (1);
}

void TopChoirProcessor::clearRecording()
{
    for (auto& r : rec) delete r.exchange (nullptr);
    int a, n, b, m;
    segFifo.prepareToRead (segFifo.getNumReady(), a, n, b, m);
    segFifo.finishedRead (n + m);
    segA = 0;
    segB = -1;
    recCount.store (0);
    quietBlocks = 0;
    recBase.store (std::numeric_limits<juce::int64>::min());
    recStopped.store (false);
}

void TopChoirProcessor::setTransfer (bool on)
{
    if (on == armed.load()) return;
    if (! on)
    {
        finishTransfer();
        return;
    }
    stopPreview();
    clearRecording();
    for (int q = recSlots - 8; q < recSlots; ++q)
    {
        auto* c = new RecChunk();
        c->l.assign ((size_t) recSize, 0.0f);
        c->r.assign ((size_t) recSize, 0.0f);
        rec[(size_t) q].store (c);
    }
    armed.store (true);
    status.store (Recording);
}

void TopChoirProcessor::finishTransfer()
{
    if (! armed.exchange (false)) return;
    for (int i = 0; i < 300 && recBusy.load(); ++i) juce::Thread::sleep (1);
    using R = std::pair<juce::int64, juce::int64>;
    std::vector<R> parts;
    int a, n, b, m;
    segFifo.prepareToRead (segFifo.getNumReady(), a, n, b, m);
    for (int i = 0; i < n; ++i) parts.push_back (segs[(size_t) (a + i)]);
    for (int i = 0; i < m; ++i) parts.push_back (segs[(size_t) (b + i)]);
    segFifo.finishedRead (n + m);
    if (segB > segA) parts.push_back ({ segA, segB });
    parts = joinRanges (parts);
    juce::int64 sum = 0;
    for (auto& q : parts) sum += q.second - q.first;
    const double hr = hostRate.load();
    const juce::int64 base = recBase.load();
    if (sum < (juce::int64) (hr * 0.2))
    {
        clearRecording();
        status.store (hasVoice() ? Ready : Empty);
        say (U ("No llegó audio. Pulsa Transferir y dale play a la pista de voz en tu programa."));
        return;
    }
    const juce::int64 A = parts.front().first, B = parts.back().second;
    Channels in (2, std::vector<float> ((size_t) (B - A), 0.0f));
    float peak = 0, diff = 0;
    for (const auto& q : parts)
        for (juce::int64 p = q.first; p < q.second;)
        {
            const juce::int64 k = p - base;
            const int slot = (int) (k >> recBits), at = (int) (k & (recSize - 1)),
                      cnt = (int) juce::jmin (q.second - p, (juce::int64) (recSize - at));
            if (k < 0 || slot >= recSlots) break;
            if (auto* c = rec[(size_t) slot].load())
                for (int i = 0; i < cnt; ++i)
                {
                    const float l = c->l[(size_t) (at + i)], r = c->r[(size_t) (at + i)];
                    in[0][(size_t) (p - A + i)] = l;
                    in[1][(size_t) (p - A + i)] = r;
                    peak = juce::jmax (peak, std::abs (l), std::abs (r));
                    diff = juce::jmax (diff, std::abs (l - r));
                }
            p += cnt;
        }
    clearRecording();
    if (peak < 1.0e-4f)
    {
        status.store (hasVoice() ? Ready : Empty);
        say (U ("La pista sonó en silencio. Revisa que el plugin esté en la pista de la voz."));
        return;
    }
    if (diff < 1.0e-6f) in.pop_back(); // los dos lados iguales: la voz es mono
    // el motor trabaja a 44.1 o 48 kHz
    const double rate = hr >= 32000 && hr <= 50000 ? hr : 48000.0, f = rate / hr;
    if (! choir::same (rate, hr)) in = resample (in, hr, rate);
    auto t = std::make_shared<Voice>();
    t->rate = rate;
    t->name = "Voz";
    const auto old = voice;
    if (old == nullptr || old->size() == 0 || ! follow.load() || std::abs (old->rate - rate) > 0.5 ||
        std::abs ((double) A * f - old->origin) > rate * 60 * 20)
    {
        newVoice = true;
        t->audio = std::make_shared<const Channels> (std::move (in));
        t->origin = (double) A * f;
        for (auto& q : parts) t->cover.push_back ({ (int) ((double) (q.first - A) * f), (int) ((double) (q.second - A) * f) });
        follow = true;
        setVoice (t);
        return;
    }
    // ---- se suma a lo que ya habia: transferir el segundo coro no borra el primero ----
    const int len = (int) in.front().size();
    const double na = std::round ((double) A * f), a0 = juce::jmin (na, old->origin);
    const int back = (int) (old->origin - a0), at = (int) (na - a0), size = juce::jmax (back + old->size(), at + len);
    t->origin = a0;
    t->name = old->name;
    const size_t C = juce::jmax (old->audio->size(), in.size());
    Channels mixd (C, std::vector<float> ((size_t) size, 0.0f));
    std::vector<std::pair<int, int>> fresh;
    for (auto& q : parts)
        fresh.push_back ({ at + (int) ((double) (q.first - A) * f), juce::jmin (at + len, at + (int) ((double) (q.second - A) * f)) });
    for (size_t ch = 0; ch < C; ++ch)
    {
        const auto& o = (*old->audio)[juce::jmin (ch, old->audio->size() - 1)];
        const auto& w = in[juce::jmin (ch, in.size() - 1)];
        std::copy (o.begin(), o.end(), mixd[ch].begin() + back);
        const int F = (int) (0.005 * rate);
        for (auto& q : fresh)
            for (int s = q.first; s < q.second; ++s)
            {
                const float e = juce::jmin (1.0f, (float) juce::jmin (s - q.first + 1, q.second - s) / (float) F);
                auto& d = mixd[ch][(size_t) s];
                d += (w[(size_t) (s - at)] - d) * e;
            }
    }
    t->audio = std::make_shared<const Channels> (std::move (mixd));
    for (auto q : old->cover) t->cover.push_back ({ q.first + back, q.second + back });
    t->cover.insert (t->cover.end(), fresh.begin(), fresh.end());
    t->cover = joinRanges (t->cover);
    setVoice (t);
}

TopChoirProcessor::Channels TopChoirProcessor::resample (const Channels& in, double from, double to)
{
    // sinc de 48 puntos: sin brillo falso ni perdida de agudos
    const double r = from / to, cut = juce::jmin (1.0, 1.0 / r) * 0.96;
    const int T = r > 1.5 ? 96 : 48, PH = 512;
    std::vector<float> tb ((size_t) ((PH + 1) * T));
    for (int p = 0; p <= PH; ++p)
    {
        double s = 0;
        for (int k = 0; k < T; ++k)
        {
            const double d = k - (T / 2 - 1) - (double) p / PH,
                         w = 0.5 + 0.5 * std::cos (juce::MathConstants<double>::pi * lim (d / (T / 2), -1.0, 1.0)),
                         x = juce::MathConstants<double>::pi * d * cut, v = (std::abs (d) < 1e-9 ? 1.0 : std::sin (x) / x) * w;
            tb[(size_t) (p * T + k)] = (float) v;
            s += v;
        }
        for (int k = 0; k < T; ++k) tb[(size_t) (p * T + k)] /= (float) s;
    }
    Channels out;
    for (const auto& x : in)
    {
        const int N = (int) x.size(), M = (int) std::floor (N / r);
        std::vector<float> y ((size_t) M);
        for (int i = 0; i < M; ++i)
        {
            const double u = i * r;
            const int k0 = (int) std::floor (u);
            const double ph = (u - k0) * PH;
            const int p = juce::jmin (PH - 1, (int) ph);
            const float z = (float) (ph - p);
            const float* a = &tb[(size_t) (p * T)];
            const float* b = a + T;
            float v = 0;
            const int s = k0 - (T / 2 - 1);
            for (int k = 0; k < T; ++k)
                if (s + k >= 0 && s + k < N) v += (a[k] + (b[k] - a[k]) * z) * x[(size_t) (s + k)];
            y[(size_t) i] = v;
        }
        out.push_back (std::move (y));
    }
    return out;
}

bool TopChoirProcessor::importFile (const juce::File& f)
{
    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples <= 0)
    {
        say (U ("No pude abrir ese archivo. Sirven WAV, AIFF, FLAC, MP3 y OGG."));
        return false;
    }
    if (r->lengthInSamples > (juce::int64) (r->sampleRate * 60 * 15))
    {
        say (U ("Ese archivo dura más de 15 minutos. Corta la parte que quieres con coro."));
        return false;
    }
    const int C = (int) juce::jmin<juce::uint32> (2, r->numChannels), N = (int) r->lengthInSamples;
    juce::AudioBuffer<float> b (C, N);
    r->read (&b, 0, N, 0, true, true);
    Channels ch;
    for (int c = 0; c < C; ++c) ch.emplace_back (b.getReadPointer (c), b.getReadPointer (c) + N);
    if (C == 2)
    {
        float d = 0;
        for (int i = 0; i < N; ++i) d = juce::jmax (d, std::abs (ch[0][(size_t) i] - ch[1][(size_t) i]));
        if (d < 1.0e-6f) ch.pop_back();
    }
    if (b.getMagnitude (0, N) < 1.0e-4f)
    {
        say (U ("Ese archivo está en silencio."));
        return false;
    }
    loadVoice (std::move (ch), r->sampleRate, 0.0, f.getFileNameWithoutExtension(), false);
    return true;
}
void TopChoirProcessor::loadVoice (Channels ch, double rate, double origin, const juce::String& name, bool withSong)
{
    stopPreview();
    if (rate < 32000 || rate > 50000)
    {
        ch = resample (ch, rate, 48000.0);
        origin *= 48000.0 / rate;
        rate = 48000.0;
    }
    auto t = std::make_shared<Voice>();
    const int n = ch.empty() ? 0 : (int) ch.front().size();
    t->audio = std::make_shared<const Channels> (std::move (ch));
    t->rate = rate;
    t->origin = origin;
    t->name = name;
    t->cover = { { 0, n } };
    follow = withSong;
    loopFrom.store (-1);
    loopTo.store (-1);
    playPos.store (0);
    newVoice = true;
    setVoice (t);
}
void TopChoirProcessor::setVoice (std::shared_ptr<const Voice> v)
{
    voice = v;
    {
        const juce::ScopedLock sl (saveLock);
        savedVoice = v;
    }
    {
        const juce::ScopedLock sl (jobLock);
        cancelListen = true;
        stale = true;
        jobVoice = std::move (v);
        jobListen = true;
        heardReady = false;
    }
    status.store (Listening);
    progress.store (0.0f);
    notify();
}
void TopChoirProcessor::clearVoice()
{
    stopPreview();
    voice = nullptr;
    {
        const juce::ScopedLock sl (saveLock);
        savedVoice = nullptr;
    }
    {
        const juce::ScopedLock sl (jobLock);
        cancelListen = true;
        stale = true;
        jobVoice = nullptr;
        jobListen = true;
        heardReady = false;
    }
    status.store (Empty);
    notify();
}
void TopChoirProcessor::setFollow (bool on)
{
    if (on && voice != nullptr && voice->name != "Voz" && ! follow.load())
    {
        // vino de un archivo: se coloca donde esta el cursor de la cancion
        auto t = std::make_shared<Voice> (*voice);
        t->origin = std::round (hostPos.load() * t->rate / hostRate.load());
        voice = t;
        {
            const juce::ScopedLock sl (saveLock);
            if (packedOf == savedVoice) packedOf = t; // el audio es el mismo
            savedVoice = t;
        }
        const juce::ScopedLock sl (jobLock);
        jobVoice = t; // sin volver a escuchar: solo cambia el sitio
    }
    follow = on;
    levelsMoved = true;
    notify();
}

//==============================================================================
choir::Settings TopChoirProcessor::settingsNow() const
{
    choir::Settings s;
    s.style = (int) value ("model");
    s.key = (int) value ("key");
    s.scale = (int) value ("scale");
    for (int p = 0; p < numParts; ++p) s.part[(size_t) p] = value (partParam (p)) > 0.5f;
    s.singers = (int) std::lround (value ("singers"));
    s.loose = value ("loose") / 100.0f;
    s.vibrato = value ("vibrato") / 100.0f;
    s.effort = value ("effort") / 100.0f;
    s.gender = value ("gender") / 100.0f;
    s.tune = value ("tune") / 100.0f;
    s.hall = (int) value ("hall");
    const juce::ScopedLock sl (jobLock);
    s.people = (uint32_t) peopleSeed;
    s.spot = spots;
    return s;
}
std::shared_ptr<const TopChoirProcessor::Show> TopChoirProcessor::getShow() const
{
    const juce::ScopedLock sl (jobLock);
    return show;
}
float TopChoirProcessor::levelOf (const Show& s, int singer, double sample) const
{
    if (s.lead == nullptr || singer < 0) return 0;
    float v = 0;
    for (const auto& t : s.takes)
    {
        if (t == nullptr || sample < t->at || sample >= t->at + t->length || singer >= (int) t->level.size()) continue;
        const auto& l = t->level[(size_t) singer];
        const size_t f = (size_t) ((sample - t->at) / s.lead->hop);
        if (f < l.size()) v = juce::jmax (v, l[f]);
    }
    return v;
}
void TopChoirProcessor::moveSinger (int i, float x, float z)
{
    if (i < 0 || i >= choir::maxSingers) return;
    {
        const juce::ScopedLock sl (jobLock);
        spots[(size_t) i] = { lim (x, -1.0f, 1.0f), lim (z, 0.0f, 1.0f) };
    }
    stale = true;
    soundVersion.fetch_add (1);
}
void TopChoirProcessor::sendHome (int i)
{
    const float n = std::numeric_limits<float>::quiet_NaN();
    {
        const juce::ScopedLock sl (jobLock);
        if (i < 0)
            spots.fill ({ n, n });
        else if (i < choir::maxSingers)
            spots[(size_t) i] = { n, n };
    }
    stale = true;
    soundVersion.fetch_add (1);
}
bool TopChoirProcessor::anyMoved() const
{
    const juce::ScopedLock sl (jobLock);
    for (auto& s : spots)
        if (! std::isnan (s.first)) return true;
    return false;
}
void TopChoirProcessor::otherPeople (int step)
{
    {
        const juce::ScopedLock sl (jobLock);
        peopleSeed = juce::jmax (1, peopleSeed + step);
    }
    stale = true;
    soundVersion.fetch_add (1);
}
int TopChoirProcessor::people() const
{
    const juce::ScopedLock sl (jobLock);
    return peopleSeed;
}
int TopChoirProcessor::threadsToUse() const
{
    const int c = juce::SystemStats::getNumCpus();
    return c <= 4 ? juce::jmax (1, c - 1) : juce::jmin (10, c - 2);
}

void TopChoirProcessor::handleAsyncUpdate()
{
    if (needFinish.exchange (false)) finishTransfer();
    std::shared_ptr<const choir::Lead> L;
    {
        const juce::ScopedLock sl (jobLock);
        if (! heardReady) return;
        heardReady = false;
        if (show != nullptr) L = show->lead;
    }
    if (armed.load()) return;
    status.store (hasVoice() ? Ready : Empty);
    if (L == nullptr) return;
    guess = L->key;
    if (keyIsAuto()) useVoiceKey();
    const bool fresh = std::exchange (newVoice, false);
    if (L->notes.empty())
        say (U ("No encuentro notas cantadas en ese audio. El coro sale mejor con una voz sola y limpia."));
    else if (fresh && L->alone < 0.93f)
        say (U ("Esa pista parece traer varias voces o mucho efecto. El coro sale mejor con una voz sola y seca."));
}

bool TopChoirProcessor::keyIsAuto() const
{
    const juce::ScopedLock sl (jobLock);
    return keyFromVoice;
}
void TopChoirProcessor::useVoiceKey()
{
    {
        const juce::ScopedLock sl (jobLock);
        keyFromVoice = true;
    }
    settingKey = true;
    setValue ("key", (float) guess.key);
    setValue ("scale", guess.sure > 0.2f ? (guess.minor ? 2.0f : 1.0f) : 0.0f);
    settingKey = false;
    stale = true;
}
void TopChoirProcessor::keyTouched()
{
    if (settingKey || ! hasVoice() || status.load() != Ready) return;
    const int scale = guess.sure > 0.2f ? (guess.minor ? 2 : 1) : 0;
    if ((int) value ("key") == guess.key && (int) value ("scale") == scale) return;
    const juce::ScopedLock sl (jobLock);
    keyFromVoice = false;
    stale = true;
}

bool TopChoirProcessor::waitUntilIdle (int ms)
{
    const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) ms;
    int calm = 0;
    while (juce::Time::getMillisecondCounter() < end)
    {
        handleAsyncUpdate();
        bool job;
        {
            const juce::ScopedLock sl (jobLock);
            job = jobListen || heardReady;
        }
        if (! job && ! busy.load() && ! stale.load() && ! levelsMoved.load() && ! needFinish.load() && ! wantFiles.load() &&
            status.load() != Listening)
        {
            if (++calm > 2) return true;
        }
        else
            calm = 0;
        juce::Thread::sleep (5);
    }
    return false;
}

//==============================================================================
void TopChoirProcessor::run()
{
    while (! threadShouldExit())
    {
        wait (30);
        if (threadShouldExit()) break;
        emptyTrash();
        if (armed.load())
            for (int q = recSlots - 8; q < recSlots; ++q)
                if (rec[(size_t) q].load() == nullptr)
                {
                    auto* c = new RecChunk();
                    c->l.assign ((size_t) recSize, 0.0f);
                    c->r.assign ((size_t) recSize, 0.0f);
                    RecChunk* none = nullptr;
                    if (! rec[(size_t) q].compare_exchange_strong (none, c)) delete c;
                }
        if (recStopped.exchange (false))
        {
            needFinish = true;
            triggerAsyncUpdate();
        }
        bool work = false;
        {
            const juce::ScopedLock sl (jobLock);
            if (jobListen)
            {
                cancelListen = false;
                busy = true;
                work = true;
            }
        }
        if (work) listenJob();
        if (threadShouldExit()) break;
        if (lead != nullptr && heardVoice != nullptr)
        {
            busy = true;
            {
                // el sitio en la cancion pudo cambiar sin que cambie el audio
                const juce::ScopedLock sl (jobLock);
                if (! jobListen && jobVoice != nullptr && jobVoice->audio == heardVoice->audio) heardVoice = jobVoice;
            }
            const bool lv = levelsMoved.exchange (false);
            if (stale.exchange (false))
            {
                const auto s = settingsNow();
                if (! everSung || ! (s == sung)) singJob (s, true);
            }
            else if (lv)
                singJob (sung, false);
            busy = stale.load() || levelsMoved.load();
        }
        else
        {
            stale = false;
            levelsMoved = false;
            busy = false;
        }
        if (threadShouldExit()) break;
        if (wantFiles.load() && ! stale.load() && ! levelsMoved.load())
        {
            wantFiles = false;
            busy = true;
            exporting = true;
            if (! filesReady())
            {
                const int v = soundVersion.load();
                {
                    // los que nadie uso se borran: no se llena la carpeta
                    const juce::ScopedLock sl (fileLock);
                    if (! filesUsed)
                    {
                        files.mix.deleteFile();
                        for (auto& p : files.parts) p.second.deleteFile();
                    }
                    files = {};
                }
                auto f = writeFiles (exportFolder(), fileBase());
                f.version = v;
                const juce::ScopedLock sl (fileLock);
                files = f;
                filesUsed = false;
            }
            exporting = false;
            busy = false;
        }
        if (! armed.load() && ! stale.load())
        {
            // con calma: la voz, comprimida sin perdida, lista para guardarse con el proyecto
            std::shared_ptr<const Voice> t;
            {
                const juce::ScopedLock sl (saveLock);
                if (savedVoice != nullptr && savedVoice != packedOf) t = savedVoice;
            }
            if (t != nullptr)
            {
                auto b = std::make_shared<const juce::MemoryBlock> (encode (*t));
                const juce::ScopedLock sl (saveLock);
                packed = b;
                packedOf = t;
            }
        }
    }
}

void TopChoirProcessor::listenJob()
{
    std::shared_ptr<const Voice> v;
    {
        const juce::ScopedLock sl (jobLock);
        v = jobVoice;
        jobListen = false;
    }
    std::shared_ptr<const choir::Lead> L;
    if (v != nullptr && v->size() > 0)
    {
        const auto& ch = *v->audio;
        std::vector<float> mono = ch.front();
        for (size_t k = 1; k < ch.size(); ++k)
            for (size_t i = 0; i < mono.size(); ++i) mono[i] += ch[k][i];
        if (ch.size() > 1)
            for (auto& s : mono) s /= (float) ch.size();
        L = choir::listen (mono.data(), (int) mono.size(), v->rate, &progress, &cancelListen);
        if (L == nullptr || cancelListen.load() || threadShouldExit()) return; // ya hay otra voz esperando
    }
    lead = L;
    heardVoice = v;
    everSung = false;
    takes.clear();
    hallTape = nullptr;
    castNow = {};
    {
        const juce::ScopedLock sl (jobLock);
        auto s = std::make_shared<Show>();
        s->voice = v;
        s->lead = L;
        show = s;
        heardReady = true;
    }
    showVersion.fetch_add (1);
    stale = true;
    if (L == nullptr) delete incoming.exchange (new Tape()); // silencio
    triggerAsyncUpdate();
}

void TopChoirProcessor::singJob (const choir::Settings& asked, bool voices)
{
    auto s = asked;
    const auto L = lead;
    if (keyIsAuto())
    {
        s.key = L->key.key;
        s.scale = L->key.sure > 0.2f ? (L->key.minor ? 2 : 1) : 0;
    }
    if (voices && everSung && s == sung) return;
    singing = true;
    const int n = (int) L->pieces.size();
    if (voices)
    {
        castNow = choir::cast (s, *L);
        takes.resize ((size_t) n);
        // primero lo que se esta oyendo
        std::vector<int> order;
        for (int k = 0; k < n; ++k) order.push_back (k);
        const double at = juce::jmax (0.0, playPos.load()) / L->hop;
        std::sort (order.begin(), order.end(),
                   [&] (int a, int b)
                   {
                       auto far = [&] (int k)
                       {
                           const auto& p = L->pieces[(size_t) k];
                           return at < p.a ? p.a - at : at > p.b ? 1.0e6 + at - p.b : 0.0;
                       };
                       return far (a) < far (b);
                   });
        for (int j = 0; j < n; ++j)
        {
            const int k = order[(size_t) j];
            // el primer pedazo siempre se termina, para que se oiga el cambio aunque la perilla siga moviendose
            auto t = choir::sing (*L, s, castNow, k, threadsToUse(), j == 0 ? nullptr : &stale);
            if (threadShouldExit() || cancelListen.load())
            {
                singing = false;
                return;
            }
            if (j > 0 && stale.load())
            {
                everSung = false;
                singing = false;
                return;
            }
            takes[(size_t) k] = std::make_shared<const choir::Take> (std::move (t));
            progress = (float) (j + 1) / (float) n;
            sung = s;
            publish (false);
        }
        sung = s;
        everSung = true;
    }
    // el color y la sala se hacen con el coro entero
    const auto g = partGains();
    std::vector<const choir::Take*> all;
    for (auto& t : takes)
        if (t != nullptr && t->length > 0) all.push_back (t.get());
    const auto& S = choir::styles()[(size_t) sung.style];
    if (! all.empty())
    {
        deskBase.tone = choir::toneFor (S, choir::measure (all, L->sr, g));
        if (hallKind != sung.hall || std::abs (hallRate - L->sr) > 0.5)
        {
            hall.prepare (L->sr, sung.hall, 1.0f);
            hallKind = sung.hall;
            hallRate = L->sr;
        }
        const int size = L->n + choir::spill (L->sr);
        std::vector<float> l ((size_t) size, 0.0f), r ((size_t) size, 0.0f);
        for (auto* t : all)
            for (size_t p = 0; p < numParts; ++p)
            {
                const auto& q = t->part[p];
                if (q.l.empty() || g[p] <= 0) continue;
                const int i0 = juce::jmax (0, -t->at), i1 = juce::jmin (t->length, size - t->at);
                for (int i = i0; i < i1; ++i)
                {
                    l[(size_t) (t->at + i)] += g[p] * q.l[(size_t) i];
                    r[(size_t) (t->at + i)] += g[p] * q.r[(size_t) i];
                }
            }
        auto w = std::make_shared<choir::Stereo>();
        w->l.assign ((size_t) (size + hall.tail()), 0.0f);
        w->r.assign ((size_t) (size + hall.tail()), 0.0f);
        hall.run (l.data(), r.data(), size, w->l.data(), w->r.data(), &stale);
        if (! stale.load())
        {
            hallTape = w;
            hallGains = g;
        }
    }
    deskBase.glue = S.glue;
    deskBase.heat = S.heat;
    publish (true);
    singing = false;
}

void TopChoirProcessor::publish (bool complete)
{
    const double hr = hostRate.load();
    auto t = std::make_unique<Tape>();
    t->voice = heardVoice;
    t->takes = takes;
    t->hall = hallTape;
    t->desk = deskBase;
    const auto& S = choir::styles()[(size_t) lim (sung.style, 0, (int) choir::styles().size() - 1)];
    t->desk.glue = S.glue;
    t->desk.heat = S.heat;
    t->trim = choir::trimFor (*lead);
    t->back = lim (1.0f / t->trim, 0.1f, 8.0f); // el coro sale tan fuerte como tu voz
    fit (t.get(), hr);
    t->length = lead->n + choir::spill (lead->sr) + (hallTape != nullptr ? (int) (lead->sr * choir::halls()[(size_t) sung.hall].seconds * 0.8) : 0);
    delete incoming.exchange (t.release());
    {
        auto s = std::make_shared<Show>();
        s->voice = heardVoice;
        s->lead = lead;
        s->settings = sung;
        s->cast = castNow;
        s->home = choir::places (sung, castNow);
        s->takes = takes;
        s->complete = complete;
        const juce::ScopedLock sl (jobLock);
        show = s;
    }
    soundVersion.fetch_add (1);
    showVersion.fetch_add (1);
}

//==============================================================================
juce::File TopChoirProcessor::exportFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Top Choir");
    d.createDirectory();
    return d;
}
juce::String TopChoirProcessor::fileBase() const
{
    const auto s = getShow();
    const juce::String name = s != nullptr && s->voice != nullptr ? s->voice->name : juce::String ("Voz");
    return juce::File::createLegalFileName (name).substring (0, 60) + "_coro_" + choir::styles()[(size_t) (int) value ("model")].name + "_" +
           juce::Time::getCurrentTime().formatted ("%H%M%S");
}
void TopChoirProcessor::prepareFiles()
{
    if (! hasVoice() || filesReady()) return;
    wantFiles = true;
    notify();
}
bool TopChoirProcessor::filesReady() const
{
    const juce::ScopedLock sl (fileLock);
    return files.version == soundVersion.load() && files.mix.existsAsFile();
}
TopChoirProcessor::Files TopChoirProcessor::getFiles() const
{
    const juce::ScopedLock sl (fileLock);
    return files;
}
void TopChoirProcessor::keepFiles()
{
    const juce::ScopedLock sl (fileLock);
    filesUsed = true;
}

namespace
{
struct Wav
{
    std::unique_ptr<juce::AudioFormatWriter> w;
    // 24 bits; si el coro pasa de 0 dB, 32 flotante para que no se recorte
    Wav (const juce::File& f, double rate, int channels, juce::int64 silence, bool hot)
    {
        f.deleteFile();
        std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
        if (os == nullptr) return;
        juce::WavAudioFormat wav;
        w.reset (wav.createWriterFor (os.get(), rate, (unsigned int) channels, hot ? 32 : 24, {}, 0));
        if (w == nullptr) return;
        os.release();
        const std::vector<float> z (65536, 0.0f);
        const float* pz[2]{ z.data(), z.data() };
        for (juce::int64 left = silence; left > 0; left -= 65536)
            w->writeFromFloatArrays (pz, channels, (int) juce::jmin ((juce::int64) 65536, left));
    }
    bool ok() const { return w != nullptr; }
    void put (const float* l, const float* r, int n)
    {
        const float* p[2]{ l, r };
        if (w != nullptr && n > 0) w->writeFromFloatArrays (p, (int) w->getNumChannels(), n);
    }
};
}

// El coro completo y cada parte, igual que suenan. Todos duran lo mismo y las partes suman el coro.
TopChoirProcessor::Files TopChoirProcessor::writeFiles (const juce::File& folder, const juce::String& base)
{
    Files out;
    const auto s = getShow();
    if (s == nullptr || s->lead == nullptr || s->cast.singers.empty()) return out;
    const auto& L = *s->lead;
    const Mix mix = mixNow();
    choir::Desk::Set ds;
    {
        std::vector<const choir::Take*> all;
        for (auto& t : s->takes)
            if (t != nullptr && t->length > 0) all.push_back (t.get());
        if (all.empty()) return out;
        const auto& S = choir::styles()[(size_t) s->settings.style];
        ds.tone = choir::toneFor (S, choir::measure (all, L.sr, mix.part));
        ds.glue = S.glue;
        ds.heat = S.heat;
        ds = deskNow (ds);
    }
    choir::Hall room;
    room.prepare (L.sr, s->settings.hall, 1.0f);
    const float trim = choir::trimFor (L), back = lim (1.0f / trim, 0.1f, 8.0f) * mix.choir;
    const int size = L.n + choir::spill (L.sr), total = size + room.tail();
    std::vector<int> parts;
    std::vector<choir::Stereo> audio;
    for (int p = 0; p < numParts; ++p)
    {
        bool any = false;
        for (auto& t : s->takes) any = any || (t != nullptr && ! t->part[(size_t) p].l.empty());
        if (! any || mix.part[(size_t) p] <= 0) continue;
        std::vector<float> l ((size_t) size, 0.0f), r ((size_t) size, 0.0f);
        for (auto& t : s->takes)
        {
            if (t == nullptr || t->part[(size_t) p].l.empty()) continue;
            const auto& q = t->part[(size_t) p];
            const int i0 = juce::jmax (0, -t->at), i1 = juce::jmin (t->length, size - t->at);
            for (int i = i0; i < i1; ++i)
            {
                l[(size_t) (t->at + i)] += mix.part[(size_t) p] * trim * q.l[(size_t) i];
                r[(size_t) (t->at + i)] += mix.part[(size_t) p] * trim * q.r[(size_t) i];
            }
        }
        choir::Stereo x;
        x.l.assign ((size_t) total, 0.0f);
        x.r.assign ((size_t) total, 0.0f);
        if (mix.hall > 0)
        {
            room.run (l.data(), r.data(), size, x.l.data(), x.r.data());
            for (int i = 0; i < total; ++i)
            {
                x.l[(size_t) i] *= mix.hall;
                x.r[(size_t) i] *= mix.hall;
            }
        }
        for (int i = 0; i < size; ++i)
        {
            x.l[(size_t) i] += l[(size_t) i];
            x.r[(size_t) i] += r[(size_t) i];
        }
        parts.push_back (p);
        audio.push_back (std::move (x));
    }
    if (parts.empty()) return out;
    choir::Desk d;
    d.set (ds);
    d.prepare (L.sr);
    std::vector<std::pair<float*, float*>> st;
    for (auto& a : audio) st.push_back ({ a.l.data(), a.r.data() });
    d.processStems (st, total);
    choir::Stereo sum;
    sum.l.assign ((size_t) total, 0.0f);
    sum.r.assign ((size_t) total, 0.0f);
    int last = 0;
    float peak = 0;
    for (auto& a : audio)
        for (int i = 0; i < total; ++i)
        {
            a.l[(size_t) i] *= back;
            a.r[(size_t) i] *= back;
            sum.l[(size_t) i] += a.l[(size_t) i];
            sum.r[(size_t) i] += a.r[(size_t) i];
            peak = juce::jmax (peak, std::abs (a.l[(size_t) i]), std::abs (a.r[(size_t) i]));
        }
    for (int i = 0; i < total; ++i)
    {
        const float x = juce::jmax (std::abs (sum.l[(size_t) i]), std::abs (sum.r[(size_t) i]));
        if (x > 3.0e-5f) last = i;
        peak = juce::jmax (peak, x);
    }
    const int len = juce::jmin (total, last + (int) (0.05 * L.sr));
    const int fade = juce::jmin (len, (int) (0.04 * L.sr));
    const int ch = value ("stereo") > 0.5f ? 2 : 1;
    const juce::int64 lead0 =
        alignToSong && follow.load() && s->voice->origin > 0 && s->voice->origin < s->voice->rate * 3600 ? (juce::int64) s->voice->origin : 0;
    auto save = [&] (const juce::File& f, choir::Stereo& a)
    {
        for (int i = 0; i < fade; ++i)
        {
            const float w = (float) i / (float) fade;
            a.l[(size_t) (len - 1 - i)] *= w;
            a.r[(size_t) (len - 1 - i)] *= w;
        }
        Wav w (f, L.sr, ch, lead0, peak > 0.99f);
        w.put (a.l.data(), a.r.data(), len);
        return w.ok();
    };
    folder.createDirectory();
    out.mix = folder.getChildFile (base + ".wav").getNonexistentSibling (false);
    if (! save (out.mix, sum)) return {};
    for (size_t k = 0; k < parts.size(); ++k)
    {
        const auto f = folder.getChildFile (out.mix.getFileNameWithoutExtension() + "_" + choir::partInfo (parts[k]).tag + ".wav");
        if (save (f, audio[k])) out.parts.push_back ({ parts[k], f });
    }
    return out;
}

// Cada persona por separado: en mono y sin sala, para el que quiera mezclarlas a su gusto
std::vector<juce::File> TopChoirProcessor::writeSingers (const juce::File& folder, const juce::String& base)
{
    std::vector<juce::File> out;
    const auto s = getShow();
    if (s == nullptr || s->lead == nullptr || s->cast.singers.empty()) return out;
    const auto& L = *s->lead;
    static const char* const kinds[6]{ "bajo", "baritono", "tenor", "contralto", "mezzo", "soprano" };
    auto dir = folder.getChildFile (base + "_cantantes").getNonexistentSibling (false);
    dir.createDirectory();
    const juce::int64 lead0 =
        alignToSong && follow.load() && s->voice->origin > 0 && s->voice->origin < s->voice->rate * 3600 ? (juce::int64) s->voice->origin : 0;
    struct Pen
    {
        std::unique_ptr<Wav> w;
        std::vector<float> pend;
        int from = 0; // muestra que toca escribir
        std::mutex m;
    };
    std::vector<std::unique_ptr<Pen>> pens;
    for (size_t i = 0; i < s->cast.singers.size(); ++i)
    {
        const auto& q = s->cast.singers[i];
        const auto f = dir.getChildFile (juce::String ((int) i + 1).paddedLeft ('0', 2) + "_" + choir::partInfo (q.part).tag + "_" +
                                         kinds[lim (q.kind, 0, 5)] + ".wav");
        auto p = std::make_unique<Pen>();
        p->w = std::make_unique<Wav> (f, L.sr, 1, lead0, true);
        if (! p->w->ok()) return {};
        out.push_back (f);
        pens.push_back (std::move (p));
    }
    const float g = 0.7f;
    auto flush = [&] (Pen& p, int upTo)
    {
        const int n = juce::jmax (0, upTo - p.from);
        if ((int) p.pend.size() < n) p.pend.resize ((size_t) n, 0.0f);
        p.w->put (p.pend.data(), p.pend.data(), n);
        p.pend.erase (p.pend.begin(), p.pend.begin() + n);
        p.from += n;
    };
    const choir::Each each = [&] (int i, int at, const std::vector<float>& v)
    {
        auto& p = *pens[(size_t) i];
        const int need = at + (int) v.size() - p.from;
        if ((int) p.pend.size() < need) p.pend.resize ((size_t) need, 0.0f);
        for (int k = juce::jmax (0, p.from - at); k < (int) v.size(); ++k) p.pend[(size_t) (at + k - p.from)] += g * v[(size_t) k];
    };
    const int size = L.n + choir::spill (L.sr);
    for (int k = 0; k < (int) L.pieces.size(); ++k)
    {
        const int at = juce::jmax (0, L.pieces[(size_t) k].a * L.hop - L.early());
        for (auto& p : pens) flush (*p, at);
        choir::sing (L, s->settings, s->cast, k, threadsToUse(), nullptr, &each);
    }
    for (auto& p : pens) flush (*p, size);
    return out;
}

//==============================================================================
// El proyecto guarda la voz dentro (comprimida sin perdida): no depende de archivos sueltos
juce::MemoryBlock TopChoirProcessor::encode (const Voice& t)
{
    juce::MemoryBlock b;
    if (t.size() == 0) return b;
    juce::FlacAudioFormat flac;
    auto* os = new juce::MemoryOutputStream (b, false);
    auto* w = flac.createWriterFor (os, t.rate, (unsigned int) t.audio->size(), 24, {}, 4);
    if (w == nullptr)
    {
        delete os;
        return {};
    }
    std::unique_ptr<juce::AudioFormatWriter> writer (w);
    const float* p[2]{ (*t.audio)[0].data(), t.audio->back().data() };
    writer->writeFromFloatArrays (p, (int) t.audio->size(), t.size());
    writer.reset();
    return b;
}
std::shared_ptr<const TopChoirProcessor::Voice> TopChoirProcessor::decode (const void* d, size_t n)
{
    if (n == 0) return nullptr;
    juce::FlacAudioFormat flac;
    std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (d, n, false), true));
    if (r == nullptr || r->lengthInSamples <= 0) return nullptr;
    const int C = (int) juce::jmin<juce::uint32> (2, r->numChannels), N = (int) r->lengthInSamples;
    juce::AudioBuffer<float> b (C, N);
    r->read (&b, 0, N, 0, true, true);
    Channels ch;
    for (int c = 0; c < C; ++c) ch.emplace_back (b.getReadPointer (c), b.getReadPointer (c) + N);
    auto t = std::make_shared<Voice>();
    t->audio = std::make_shared<const Channels> (std::move (ch));
    t->rate = r->sampleRate;
    t->cover = { { 0, N } };
    return t;
}

void TopChoirProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    std::shared_ptr<const Voice> v;
    std::shared_ptr<const juce::MemoryBlock> audio;
    {
        const juce::ScopedLock sl (saveLock);
        v = savedVoice;
        if (packedOf == v) audio = packed;
    }
    if (v != nullptr && audio == nullptr)
    {
        audio = std::make_shared<const juce::MemoryBlock> (encode (*v));
        const juce::ScopedLock sl (saveLock);
        packed = audio;
        packedOf = v;
    }
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("Session"), nullptr);
    juce::ValueTree t ("Session");
    t.setProperty ("version", 2, nullptr);
    t.setProperty ("align", alignToSong, nullptr);
    t.setProperty ("follow", follow.load(), nullptr);
    t.setProperty ("w", viewW, nullptr);
    t.setProperty ("h", viewH, nullptr);
    {
        const juce::ScopedLock sl (jobLock);
        t.setProperty ("autokey", keyFromVoice, nullptr);
        t.setProperty ("people", peopleSeed, nullptr);
        juce::String sp;
        for (int i = 0; i < choir::maxSingers; ++i)
            if (! std::isnan (spots[(size_t) i].first)) sp << i << " " << spots[(size_t) i].first << " " << spots[(size_t) i].second << " ";
        t.setProperty ("spots", sp, nullptr);
    }
    if (v != nullptr)
    {
        t.setProperty ("origin", v->origin, nullptr);
        t.setProperty ("rate", v->rate, nullptr);
        t.setProperty ("name", v->name, nullptr);
        juce::String cv;
        for (auto& q : v->cover) cv << q.first << " " << q.second << " ";
        t.setProperty ("cover", cv, nullptr);
    }
    state.appendChild (t, nullptr);
    juce::MemoryBlock head;
    {
        juce::MemoryOutputStream z (head, false);
        juce::GZIPCompressorOutputStream g (z, 6);
        state.writeToStream (g);
        g.flush();
    }
    juce::MemoryOutputStream o (dest, false);
    o.write ("TCH2", 4);
    Bytes::put (o, head);
    Bytes::put (o, audio != nullptr ? *audio : juce::MemoryBlock());
}

void TopChoirProcessor::setStateInformation (const void* data, int size)
{
    if (size < 8) return;
    if (std::memcmp (data, "TCH2", 4) != 0) // proyectos de la version 1
    {
        auto xml = getXmlFromBinary (data, size);
        if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
        loadOldState (juce::ValueTree::fromXml (*xml));
        return;
    }
    juce::MemoryInputStream in (data, (size_t) size, false);
    in.skipNextBytes (4);
    juce::MemoryBlock head, audio;
    if (! Bytes::get (in, head) || ! Bytes::get (in, audio)) return;
    juce::MemoryInputStream hz (head, false);
    juce::GZIPDecompressorInputStream gz (hz);
    auto tree = juce::ValueTree::readFromStream (gz);
    if (! tree.hasType (apvts.state.getType())) return;
    const auto s = tree.getChildWithName ("Session").createCopy();
    tree.removeChild (tree.getChildWithName ("Session"), nullptr);
    apvts.replaceState (tree);
    if (! s.isValid()) return;
    alignToSong = s.getProperty ("align", true);
    viewW = s.getProperty ("w", 1280);
    viewH = s.getProperty ("h", 800);
    {
        const juce::ScopedLock sl (jobLock);
        keyFromVoice = s.getProperty ("autokey", true);
        peopleSeed = juce::jmax (1, (int) s.getProperty ("people", 1));
        const float n = std::numeric_limits<float>::quiet_NaN();
        spots.fill ({ n, n });
        auto sp = juce::StringArray::fromTokens (s.getProperty ("spots").toString(), " ", "");
        sp.removeEmptyStrings();
        for (int i = 0; i + 2 < sp.size(); i += 3)
            if (const int k = sp[i].getIntValue(); k >= 0 && k < choir::maxSingers)
                spots[(size_t) k] = { lim (sp[i + 1].getFloatValue(), -1.0f, 1.0f), lim (sp[i + 2].getFloatValue(), 0.0f, 1.0f) };
    }
    stale = true;
    auto t0 = decode (audio.getData(), audio.getSize());
    if (t0 == nullptr)
    {
        clearVoice();
        return;
    }
    auto t = std::make_shared<Voice> (*t0);
    t->rate = s.getProperty ("rate", t->rate);
    t->origin = s.getProperty ("origin", 0.0);
    t->name = s.getProperty ("name", "Voz").toString();
    auto cv = juce::StringArray::fromTokens (s.getProperty ("cover").toString(), " ", "");
    cv.removeEmptyStrings();
    if (cv.size() >= 2)
    {
        t->cover.clear();
        for (int i = 0; i + 1 < cv.size(); i += 2) t->cover.push_back ({ cv[i].getIntValue(), cv[i + 1].getIntValue() });
    }
    newVoice = false;
    follow = (bool) s.getProperty ("follow", true);
    setVoice (t);
    const juce::ScopedLock sl (saveLock);
    packed = std::make_shared<const juce::MemoryBlock> (audio);
    packedOf = t;
}

// Los proyectos viejos guardaban la voz en un archivo aparte: se abre y el coro se vuelve a cantar con el motor nuevo
void TopChoirProcessor::loadOldState (const juce::ValueTree& old)
{
    auto tree = old.createCopy();
    const juce::File f (tree.getProperty ("voiceFile").toString());
    for (auto* p : { "voiceFile", "choirFile", "partNames", "partFiles", "uiScale" }) tree.removeProperty (p, nullptr);
    apvts.replaceState (tree);
    const int style = (int) value ("model");
    // cuanta gente ponia cada modelo por parte
    static const int per[7]{ 6, 4, 8, 3, 8, 10, 24 };
    int parts = 0;
    for (int p = 0; p < numParts; ++p) parts += value (partParam (p)) > 0.5f ? 1 : 0;
    applyStyle (style);
    if (style < 7) setValue ("singers", (float) lim (per[style] * juce::jmax (1, parts), 2, choir::maxSingers));
    {
        const juce::ScopedLock sl (jobLock);
        keyFromVoice = false;
    }
    if (f.existsAsFile())
        importFile (f);
    else if (f.getFullPathName().isNotEmpty())
        say (U ("No encuentro la voz de este proyecto en la computadora. Transfiérela o suéltala otra vez."));
}

juce::AudioProcessorEditor* TopChoirProcessor::createEditor() { return new TopChoirEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopChoirProcessor(); }
