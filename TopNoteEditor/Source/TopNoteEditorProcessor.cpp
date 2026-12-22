#include "TopNoteEditorProcessor.h"
#include "TopNoteEditorEditor.h"

namespace
{
juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
template <typename T> T lim (T v, T a, T b) { return v < a ? a : v > b ? b : v; }
const char* const noteNames[12]{ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

// une y ordena intervalos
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
// las notas siempre en orden: las ligadas se tocan y las demas no se pisan
void tidy (std::vector<ned::Note>& v)
{
    for (size_t i = 1; i < v.size(); ++i)
    {
        auto& a = v[i - 1];
        auto& b = v[i];
        if (ned::linked (a, b) && ! a.cut)
        {
            if (std::abs (a.t1 - b.t0) > 0.01) b.t0 = a.t1;
        }
        else if (b.t0 < a.t1)
            b.t0 = a.t1;
        if (b.t1 < b.t0 + 64) b.t1 = b.t0 + 64;
    }
}
void asSung (ned::Note& q, int hop)
{
    q.shift = q.tune = q.formant = q.gainDb = q.airDb = 0;
    q.mod = q.drift = 1;
    q.glide = 0.5f;
    q.mute = q.hand = q.cut = false;
    q.t0 = std::max (0.0, q.s0 (hop));
    q.t1 = q.s1 (hop);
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
}

//==============================================================================
const std::array<int, 12>& TopNoteEditorProcessor::scaleMask (int scale)
{
    static const std::array<std::array<int, 12>, 12> m{ { { { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 } },
                                                          { { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1 } },
                                                          { { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0 } },
                                                          { { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 0, 1 } },
                                                          { { 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0 } },
                                                          { { 1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0 } },
                                                          { { 1, 0, 0, 1, 0, 1, 1, 1, 0, 0, 1, 0 } },
                                                          { { 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 1, 0 } },
                                                          { { 1, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0 } },
                                                          { { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0 } },
                                                          { { 1, 1, 0, 0, 1, 1, 0, 1, 1, 0, 1, 0 } },
                                                          { { 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 0, 1 } } } };
    return m[(size_t) juce::jlimit (0, 11, scale)];
}

juce::StringArray TopNoteEditorProcessor::scaleNames()
{
    return { U ("Cromática"), "Mayor",      "Menor",  U ("Menor armónica"), U ("Pentatónica mayor"), U ("Pentatónica menor"),
             "Blues",         U ("Dórica"), "Frigia", "Mixolidia",          "Frigia mayor",          U ("Menor melódica") };
}

juce::AudioProcessorValueTreeState::ParameterLayout TopNoteEditorProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    StringArray keys;
    for (auto* n : noteNames) keys.add (n);
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID{ "key", 1 }, "Tonalidad", keys, 0));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID{ "scale", 1 }, "Escala", scaleNames(), 0));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID{ "snap", 1 }, "Ajustar a la escala", true));
    return { ps.begin(), ps.end() };
}

TopNoteEditorProcessor::TopNoteEditorProcessor() :
    AudioProcessor (
        BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
    juce::Thread ("Top Note Editor"), apvts (*this, nullptr, "TopNoteEditor", createLayout())
{
    formats.registerBasicFormats();
    for (auto& r : rec) r.store (nullptr);
    startThread();
}

TopNoteEditorProcessor::~TopNoteEditorProcessor()
{
    cancelJob = true;
    armed = false;
    signalThreadShouldExit();
    notify();
    stopThread (4000);
    cancelPendingUpdate();
    clearRecording();
    delete incoming.exchange (nullptr);
    delete now;
    delete before;
    emptyTrash();
}

bool TopNoteEditorProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet(), in = l.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return in == out;
}

void TopNoteEditorProcessor::prepareToPlay (double sampleRate, int)
{
    if (std::abs (hostRate.exchange (sampleRate) - sampleRate) > 0.5)
    {
        wantRender = true;
        notify();
    } // otra frecuencia: lo que ya esta afinado se vuelve a preparar
    fadeLen = juce::jmax (1, (int) (sampleRate * 0.008));
    prevGain = 0.0f;
}

//==============================================================================
void TopNoteEditorProcessor::toTrash (Tape* t) noexcept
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
void TopNoteEditorProcessor::emptyTrash()
{
    int a, n, b, m;
    trashFifo.prepareToRead (trashFifo.getNumReady(), a, n, b, m);
    for (int i = 0; i < n; ++i) delete trash[(size_t) (a + i)];
    for (int i = 0; i < m; ++i) delete trash[(size_t) (b + i)];
    trashFifo.finishedRead (n + m);
}
void TopNoteEditorProcessor::readTape (const std::vector<BlockPtr>& v, int i, float& l, float& r) noexcept
{
    const size_t b = (size_t) (i >> blockBits), k = (size_t) (i & (blockSize - 1));
    if (i < 0 || b >= v.size() || v[b] == nullptr)
    {
        l = r = 0;
        return;
    }
    l = v[b]->ch[0][k];
    r = v[b]->ch[1].empty() ? l : v[b]->ch[1][k];
}
float TopNoteEditorProcessor::coverAt (const Tape& t, int i) const noexcept
{
    float w = 0;
    const float F = (float) fadeLen;
    for (const auto& q : t.cover)
        if (i >= q.first && i < q.second) w = juce::jmax (w, juce::jmin (1.0f, (float) juce::jmin (i - q.first + 1, q.second - i) / F));
    return w;
}

void TopNoteEditorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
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
    if (fadeLeft == 0)
        if (auto* t = incoming.exchange (nullptr))
        {
            before = now;
            now = t;
            fadeLeft = fadeLen;
        }

    // ---- TRANSFERIR: guarda lo que entra, anclado a la linea de tiempo; mientras tanto se oye la entrada tal cual ----
    if (armed.load())
    {
        recBusy.store (true);
        if (armed.load())
        {
            if (playing && n > 0)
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
                recAt.store (segB);
                playPos.store (now != nullptr ? (double) (pos - (juce::int64) now->start) * now->ratio : (double) (pos - segA));
            }
            else if (recCount.load() > (int) (hostRate.load() * 0.2) && ++quietBlocks == 4)
                recStopped.store (true); // el DAW se paro: la toma termina sola
        }
        recBusy.store (false);
        if (fadeLeft > 0)
        {
            fadeLeft = 0;
            toTrash (before);
            before = nullptr;
        }
        return;
    }
    if (now == nullptr) return;
    float* o0 = buffer.getWritePointer (0);
    float* o1 = outCh > 1 ? buffer.getWritePointer (1) : nullptr;
    const float step = 1.0f / (float) (0.012 * hostRate.load()), aim = original.load() ? 1.0f : 0.0f;
    // un momento de la toma: lo afinado o el original (A/B), y paso suave cuando llega audio nuevo
    auto sound = [&] (int idx, float& l, float& r)
    {
        readTape (now->wet, idx, l, r);
        if (fadeLeft > 0 && before != nullptr)
        {
            float a, b;
            readTape (before->wet, idx + (int) std::lround (now->start - before->start), a, b);
            const float w = (float) fadeLeft / (float) fadeLen;
            l += (a - l) * w;
            r += (b - r) * w;
        }
        if (abMix != aim) abMix = abMix < aim ? juce::jmin (aim, abMix + step) : juce::jmax (aim, abMix - step);
        if (abMix > 0)
        {
            float a, b;
            readTape (now->dry, idx, a, b);
            l += (a - l) * abMix;
            r += (b - r) * abMix;
        }
        if (fadeLeft > 0 && --fadeLeft == 0)
        {
            toTrash (before);
            before = nullptr;
        }
    };
    if (playing)
    {
        if (previewing.load())
        {
            previewing.store (false);
            prevGain = 0;
        }
        seekTo.store (-1.0);
        wantStop.store (false);
        const juce::int64 first = pos - (juce::int64) std::llround (now->start);
        playPos.store ((double) first * now->ratio);
        for (int i = 0; i < n; ++i)
        {
            const juce::int64 idx = first + i;
            float l = 0, r = 0;
            const bool in = idx >= 0 && idx < now->length;
            const float w = in ? coverAt (*now, (int) idx) : 0.0f;
            sound (in ? (int) idx : -1, l, r);
            if (w <= 0) continue;
            if (o1 != nullptr)
            {
                o0[i] += (l - o0[i]) * w;
                o1[i] += (r - o1[i]) * w;
            }
            else
                o0[i] += (0.5f * (l + r) - o0[i]) * w;
        }
        return;
    }
    // ---- escuchar dentro del plugin con el DAW parado ----
    const double sk = seekTo.exchange (-1.0);
    double next = -1.0;
    if (sk >= 0)
    {
        next = sk / now->ratio;
        previewing.store (true);
    }
    if (! previewing.load())
    {
        if (fadeLeft > 0)
        {
            fadeLeft = 0;
            toTrash (before);
            before = nullptr;
        }
        return;
    }
    const double until = seekUntil.load() / now->ratio, lf = loopFrom.load() / now->ratio, lt = loopTo.load() / now->ratio,
                 ramp = 0.004 * hostRate.load();
    const float g1 = (float) (1.0 / ramp);
    bool stop = wantStop.exchange (false);
    for (int i = 0; i < n; ++i)
    {
        if (next < 0 && ! stop)
        {
            if (until > 0)
            {
                if (prevPos >= until - ramp) stop = true;
            }
            else if (lf >= 0 && lt > lf + 2 * ramp && prevPos >= lt - ramp && prevPos < lt + 2 * ramp)
                next = lf;
            else if (prevPos >= now->length - ramp)
                stop = true;
        }
        const bool out = next >= 0 || stop;
        prevGain = out ? prevGain - g1 : juce::jmin (1.0f, prevGain + g1);
        if (prevGain <= 0)
        {
            prevGain = 0;
            if (next >= 0)
            {
                prevPos = next;
                next = -1;
            }
            else if (stop)
            {
                previewing.store (false);
                playPos.store (prevPos * now->ratio);
                break;
            }
        }
        float l = 0, r = 0;
        sound ((int) prevPos, l, r);
        if (o1 != nullptr)
        {
            o0[i] = l * prevGain;
            o1[i] = r * prevGain;
        }
        else
            o0[i] = 0.5f * (l + r) * prevGain;
        prevPos += 1.0;
    }
    if (next >= 0) { seekTo.store (next * now->ratio); }
    if (stop && previewing.load()) wantStop.store (true);
    playPos.store (prevPos * now->ratio);
}

void TopNoteEditorProcessor::startPreview (double from, double until)
{
    seekUntil.store (until);
    wantStop.store (false);
    seekTo.store (juce::jmax (0.0, from));
}
void TopNoteEditorProcessor::audition (double from, double to)
{
    if (hostPlaying.load() || armed.load()) return;
    audTo.store (to);
    audFrom.store (from);
}

//==============================================================================
void TopNoteEditorProcessor::say (const juce::String& s)
{
    notice = s;
    noticeCount.fetch_add (1);
}

void TopNoteEditorProcessor::clearRecording()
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

void TopNoteEditorProcessor::setTransfer (bool on)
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

void TopNoteEditorProcessor::finishTransfer()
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
        status.store (hasSource() ? Ready : Empty);
        say (U ("No llegó audio. Pulsa Transferir y dale play a la pista de voz en tu programa."));
        return;
    }
    const juce::int64 A = parts.front().first, B = parts.back().second;
    ned::Channels in (2, std::vector<float> ((size_t) (B - A), 0.0f));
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
        status.store (hasSource() ? Ready : Empty);
        say (U ("La pista sonó en silencio. Revisa que el plugin esté en la pista de la voz."));
        return;
    }
    if (diff < 1.0e-6f) in.pop_back(); // los dos lados iguales: la voz es mono
    if (! hasSource() || session.curve == nullptr)
    {
        auto t = std::make_shared<Take>();
        t->audio = std::make_shared<const ned::Channels> (std::move (in));
        t->rate = hr;
        t->origin = (double) A;
        for (auto& q : parts) t->cover.push_back ({ (int) (q.first - A), (int) (q.second - A) });
        t->name = "Voz";
        undoStack.clear();
        redoStack.clear();
        session.even = 0;
        startAnalysis (t, {}, nullptr);
        return;
    }

    // ---- se suma a la toma que ya habia: lo de fuera de esta parte se queda como estaba ----
    const auto old = session.take;
    const auto oldCurve = session.curve;
    const double f = old->rate / hr;
    if (std::abs (f - 1) > 1e-6) in = resample (in, hr, old->rate);
    const int H = oldCurve->hop, len = (int) in.front().size();
    const double na = std::round ((double) A * f);
    const int back = na < old->origin ? (int) std::ceil ((old->origin - na) / H) * H : 0;
    const double a0 = old->origin - back;
    const int at = (int) std::lround (na - a0), size = juce::jmax (back + old->size(), at + len);
    if (size > old->rate * 60 * 40)
    {
        say (U ("Esa parte está a más de 40 minutos de la otra. Usa otra copia del plugin para ella."));
        status.store (Ready);
        return;
    }
    beginEdit();
    auto t = std::make_shared<Take>();
    t->rate = old->rate;
    t->origin = a0;
    t->name = old->name;
    const size_t C = juce::jmax (old->audio->size(), in.size());
    ned::Channels mixd (C, std::vector<float> ((size_t) size, 0.0f));
    std::vector<std::pair<int, int>> fresh;
    for (auto& q : parts)
    {
        const int s0 = at + (int) std::lround ((double) (q.first - A) * f),
                  s1 = juce::jmin (at + len, at + (int) std::lround ((double) (q.second - A) * f));
        fresh.push_back ({ s0, s1 });
    }
    for (size_t ch = 0; ch < C; ++ch)
    {
        const auto& o = (*old->audio)[juce::jmin (ch, old->audio->size() - 1)];
        const auto& w = in[juce::jmin (ch, in.size() - 1)];
        std::copy (o.begin(), o.end(), mixd[ch].begin() + back);
        const int F = (int) (0.005 * t->rate);
        for (auto& q : fresh)
            for (int s = q.first; s < q.second; ++s)
            {
                const float e = juce::jmin (1.0f, (float) juce::jmin (s - q.first + 1, q.second - s) / (float) F);
                auto& d = mixd[ch][(size_t) s];
                d += (w[(size_t) (s - at)] - d) * e;
            }
    }
    t->audio = std::make_shared<const ned::Channels> (std::move (mixd));
    for (auto q : old->cover) t->cover.push_back ({ q.first + back, q.second + back });
    t->cover.insert (t->cover.end(), fresh.begin(), fresh.end());
    t->cover = joinRanges (t->cover);
    std::vector<ned::Note> keep;
    const double pad = 0.02 * t->rate;
    for (auto q : session.notes)
    {
        const double s0 = q.sc (H) + back, s1 = q.s1 (H) + back;
        bool hit = false;
        for (auto& r : fresh) hit = hit || (s1 > r.first - pad && s0 < r.second + pad);
        if (hit) continue;
        q.f0 += back / H;
        q.f1 += back / H;
        q.fc += back / H;
        q.t0 += back;
        q.t1 += back;
        keep.push_back (std::move (q));
    }
    auto kc = std::make_shared<ned::Curve> (*oldCurve);
    if (back > 0)
        for (auto* v : { &kc->midi, &kc->db, &kc->hf, &kc->mid, &kc->clear }) v->insert (v->begin(), (size_t) (back / H), 0.0f);
    startAnalysis (t, std::move (keep), kc);
}

ned::Channels TopNoteEditorProcessor::resample (const ned::Channels& in, double from, double to)
{
    // sinc de 48 puntos: sin brillo falso ni perdida de agudos
    const double r = from / to, cut = juce::jmin (1.0, 1.0 / r) * 0.96;
    const int T = 48, PH = 512;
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
    ned::Channels out;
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

bool TopNoteEditorProcessor::importFile (const juce::File& f)
{
    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples <= 0)
    {
        say (U ("No pude abrir ese archivo. Sirven WAV, AIFF, FLAC, MP3 y OGG."));
        return false;
    }
    if (r->lengthInSamples > (juce::int64) (r->sampleRate * 60 * 40))
    {
        say (U ("Ese archivo dura más de 40 minutos. Corta la parte que quieres afinar."));
        return false;
    }
    const int C = (int) juce::jmin<juce::uint32> (2, r->numChannels), N = (int) r->lengthInSamples;
    juce::AudioBuffer<float> b (C, N);
    r->read (&b, 0, N, 0, true, true);
    ned::Channels ch;
    for (int c = 0; c < C; ++c) ch.emplace_back (b.getReadPointer (c), b.getReadPointer (c) + N);
    if (C == 2)
    {
        float d = 0;
        for (int i = 0; i < N; ++i) d = juce::jmax (d, std::abs (ch[0][(size_t) i] - ch[1][(size_t) i]));
        if (d < 1.0e-6f) ch.pop_back();
    }
    loadTake (std::move (ch), r->sampleRate, 0.0, f.getFileNameWithoutExtension());
    return true;
}
void TopNoteEditorProcessor::loadBuffer (std::vector<float> mono, double rate, juce::int64 origin, const juce::String& name)
{
    ned::Channels c;
    c.push_back (std::move (mono));
    loadTake (std::move (c), rate, (double) origin, name);
}
void TopNoteEditorProcessor::loadTake (ned::Channels ch, double rate, double origin, const juce::String& name)
{
    stopPreview();
    if (hasSource()) beginEdit();
    auto t = std::make_shared<Take>();
    const int n = ch.empty() ? 0 : (int) ch.front().size();
    t->audio = std::make_shared<const ned::Channels> (std::move (ch));
    t->rate = rate;
    t->origin = origin;
    t->name = name;
    t->cover = { { 0, n } };
    session.even = 0;
    loopFrom.store (-1);
    loopTo.store (-1);
    startAnalysis (t, {}, nullptr);
}

void TopNoteEditorProcessor::startAnalysis (std::shared_ptr<const Take> t, std::vector<ned::Note> keep, std::shared_ptr<const ned::Curve> kc)
{
    {
        const juce::ScopedLock sl (jobLock);
        cancelJob = true;
        jobAnalysis = std::make_unique<Analysis> (Analysis{ std::move (t), std::move (keep), std::move (kc), algorithm });
        doneReady = false;
    }
    status.store (Analysing);
    progress.store (0.0f);
    notify();
}
void TopNoteEditorProcessor::reanalyse (int alg)
{
    const bool same = alg == algorithm;
    algorithm = alg;
    if (! hasSource())
    {
        const juce::ScopedLock sl (jobLock);
        if (jobAnalysis != nullptr)
            jobAnalysis->algorithm = alg;
        else if (status.load() == Analysing) {}
        return;
    }
    if (! same) beginEdit();
    startAnalysis (session.take, {}, nullptr);
}

void TopNoteEditorProcessor::handleAsyncUpdate()
{
    if (needFinish.exchange (false)) finishTransfer();
    std::shared_ptr<const Take> t;
    std::shared_ptr<const ned::Curve> c;
    std::vector<ned::Note> n;
    {
        const juce::ScopedLock sl (jobLock);
        if (! doneReady) return;
        doneReady = false;
        t = std::move (doneTake);
        c = std::move (doneCurve);
        n = std::move (doneNotes);
    }
    const bool first = session.take != t;
    session.take = t;
    session.curve = c;
    session.notes = std::move (n);
    guess = ned::guessKey (session.notes);
    status.store (armed.load() ? Recording : Ready);
    if (first && algorithm == ned::Melodic)
    {
        // el tono de la cancion se propone solo si nadie lo ha elegido todavia
        if (auto* sc = apvts.getParameter ("scale"))
            if (sc->getValue() < 0.001f && guess.sure > 0.35f && undoStack.empty())
            {
                auto* k = apvts.getParameter ("key");
                k->setValueNotifyingHost (k->convertTo0to1 ((float) guess.key));
                sc->setValueNotifyingHost (sc->convertTo0to1 (guess.minor ? 2.0f : 1.0f));
                say (U ("Tono detectado: ") + noteNames[guess.key] + (guess.minor ? " menor" : " mayor") + U (". Si no es, cámbialo arriba."));
            }
    }
    notesChanged();
}

bool TopNoteEditorProcessor::waitUntilIdle (int ms)
{
    const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) ms;
    while (juce::Time::getMillisecondCounter() < end)
    {
        handleAsyncUpdate();
        bool job;
        {
            const juce::ScopedLock sl (jobLock);
            job = jobAnalysis != nullptr || doneReady;
        }
        if (! job && ! busy.load() && ! wantRender.load() && ! needFinish.load() && status.load() != Analysing) return true;
        juce::Thread::sleep (5);
    }
    return false;
}

//==============================================================================
void TopNoteEditorProcessor::run()
{
    while (! threadShouldExit())
    {
        wait (60);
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
        std::unique_ptr<Analysis> job;
        {
            const juce::ScopedLock sl (jobLock);
            cancelJob = false;
            if (jobAnalysis != nullptr)
            {
                busy = true;
                job = std::move (jobAnalysis);
            }
        }
        if (threadShouldExit()) break;
        if (job != nullptr)
        {
            const auto& ch = *job->take->audio;
            std::vector<float> mono = ch.front();
            for (size_t k = 1; k < ch.size(); ++k)
                for (size_t i = 0; i < mono.size(); ++i) mono[i] += ch[k][i];
            if (ch.size() > 1)
                for (auto& v : mono) v /= (float) ch.size();
            auto c = std::make_shared<ned::Curve> (ned::analyse (mono.data(), (int) mono.size(), job->take->rate, &progress, &cancelJob));
            if (! cancelJob.load() && ! threadShouldExit())
            {
                if (job->keepCurve != nullptr)
                    for (auto& q : job->keep)
                        for (int f = q.f0; f <= q.f1 && f < c->frames() && f < job->keepCurve->frames(); ++f)
                        {
                            c->midi[(size_t) f] = job->keepCurve->midi[(size_t) f];
                            c->clear[(size_t) f] = job->keepCurve->clear[(size_t) f];
                        }
                auto found = ned::segment (*c, job->algorithm);
                auto all = job->keep;
                // lo nuevo entra con el mismo ajuste general que ya tenia la voz
                const ned::Note* like = nullptr;
                bool even = true;
                for (auto& q : job->keep)
                    if (q.pitched && ! q.hand)
                    {
                        if (like == nullptr) like = &q;
                        even = even && std::abs (q.tune - like->tune) + std::abs (q.drift - like->drift) + std::abs (q.mod - like->mod) +
                                               std::abs (q.glide - like->glide) <
                                           1.0e-3f;
                    }
                if (like != nullptr && even)
                    for (auto& q : found)
                        if (q.pitched)
                        {
                            q.tune = like->tune;
                            q.drift = like->drift;
                            q.mod = like->mod;
                            q.glide = like->glide;
                        }
                for (auto& q : found)
                {
                    bool hit = false;
                    for (auto& k : job->keep) hit = hit || (q.f1 >= k.fc && q.fc <= k.f1);
                    if (! hit) all.push_back (std::move (q));
                }
                std::sort (all.begin(), all.end(), [] (const ned::Note& a, const ned::Note& b) { return a.f0 < b.f0; });
                tidy (all);
                {
                    const juce::ScopedLock sl (jobLock);
                    if (jobAnalysis == nullptr)
                    {
                        doneTake = job->take;
                        doneCurve = c;
                        doneNotes = std::move (all);
                        doneReady = true;
                    }
                }
                triggerAsyncUpdate();
            }
            busy = false;
        }
        if (wantRender.load())
        {
            busy = true;
            wantRender = false;
            rendering = true;
            std::shared_ptr<const Take> t;
            std::shared_ptr<const ned::Curve> c;
            std::vector<ned::Note> n;
            int v;
            {
                const juce::ScopedLock sl (jobLock);
                t = jobTake;
                c = jobCurve;
                n = jobNotes;
                v = jobVersion;
            }
            if (t != nullptr && c != nullptr)
            {
                const juce::ScopedLock rl (renderLock);
                const bool fresh = t != renderTake || c != renderCurve;
                if (fresh)
                {
                    renderer.setSource (t->audio, c);
                    renderTake = t;
                    renderCurve = c;
                    renderedVersion = -1;
                }
                const auto ch = renderer.apply (n, &cancelJob, &renderProgress);
                if (! ch.cancelled)
                {
                    renderedVersion = v;
                    publish (*t, ch.a, ch.b, fresh);
                }
            }
            const double af = audFrom.exchange (-1.0);
            if (af >= 0 && ! hostPlaying.load()) startPreview (af, audTo.load());
            rendering = false;
            busy = false;
        }
        else if (! armed.load())
        {
            // con calma: el audio de la toma, comprimido sin perdida, listo para guardarse con el proyecto
            std::shared_ptr<const Take> t;
            {
                const juce::ScopedLock sl (saveLock);
                if (saved.take != nullptr && saved.take != packedOf) t = saved.take;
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

void TopNoteEditorProcessor::sendTape (std::unique_ptr<Tape> t) { delete incoming.exchange (t.release()); }

// Prepara el audio para el hilo de audio: solo se rehacen los bloques que cambiaron (se llama con renderLock)
void TopNoteEditorProcessor::publish (const Take& t, int from, int to, bool fresh)
{
    const double hr = hostRate.load(), ratio = t.rate / hr;
    const bool same = std::abs (ratio - 1) < 1e-9;
    if (draft == nullptr || std::abs (draftRate - hr) > 0.5) fresh = true;
    const auto& out = renderer.output();
    if (out.empty()) return;
    const int total = renderer.length(), len = (int) std::ceil (total / ratio);
    if (fresh)
    {
        draft = std::make_unique<Tape>();
        draftRate = hr;
        from = 0;
        to = total;
    }
    else if (to <= from)
        return;
    auto fill = [&] (std::vector<BlockPtr>& v, const ned::Channels& src, int a, int b)
    {
        const int N = (int) src.front().size(), blocks = (len + blockSize - 1) / blockSize;
        v.resize ((size_t) blocks);
        const int k0 = juce::jmax (0, a) >> blockBits, k1 = juce::jmin (blocks - 1, juce::jmax (0, b - 1) >> blockBits);
        for (int k = k0; k <= k1; ++k)
        {
            auto bl = std::make_shared<Block>();
            const int s0 = k << blockBits;
            for (size_t ch = 0; ch < src.size() && ch < 2; ++ch)
            {
                auto& d = bl->ch[ch];
                const auto& x = src[ch];
                d.assign ((size_t) blockSize, 0.0f);
                if (same)
                {
                    if (s0 < N) std::copy (x.begin() + s0, x.begin() + juce::jmin (N, s0 + blockSize), d.begin());
                    continue;
                }
                const int pad = 40, a0 = (int) std::floor (s0 * ratio) - pad, cnt = (int) std::ceil (blockSize * ratio) + 2 * pad + 2;
                const double fr = s0 * ratio - (a0 + pad);
                std::vector<float> part ((size_t) cnt, 0.0f);
                for (int i = 0; i < cnt; ++i)
                    if (a0 + i >= 0 && a0 + i < N) part[(size_t) i] = x[(size_t) (a0 + i)];
                static const auto tb = []
                {
                    std::vector<float> w (257 * 32);
                    for (int p = 0; p <= 256; ++p)
                    {
                        double s = 0;
                        for (int q = 0; q < 32; ++q)
                        {
                            const double e = q - 15 - p / 256.0, z = juce::MathConstants<double>::pi * e * 0.94,
                                         u = (std::abs (e) < 1e-9 ? 1.0 : std::sin (z) / z) *
                                             (0.5 + 0.5 * std::cos (juce::MathConstants<double>::pi * lim (e / 16, -1.0, 1.0)));
                            w[(size_t) (p * 32 + q)] = (float) u;
                            s += u;
                        }
                        for (int q = 0; q < 32; ++q) w[(size_t) (p * 32 + q)] /= (float) s;
                    }
                    return w;
                }();
                for (int i = 0; i < blockSize; ++i)
                {
                    const double u = pad + fr + i * ratio;
                    const int i0 = (int) u, p = (int) std::lround ((u - i0) * 256);
                    const float* w = &tb[(size_t) (p * 32)];
                    const float* z = &part[(size_t) (i0 - 15)];
                    float s = 0;
                    for (int q = 0; q < 32; ++q) s += w[q] * z[q];
                    d[(size_t) i] = s;
                }
            }
            v[(size_t) k] = std::move (bl);
        }
    };
    draft->start = std::round (t.origin / ratio);
    draft->ratio = ratio;
    draft->length = len;
    fill (draft->wet, out, (int) std::floor ((from - 24) / ratio), (int) std::ceil ((to + 24) / ratio));
    if (fresh) fill (draft->dry, *t.audio, 0, len);
    std::vector<std::pair<int, int>> cv;
    const int H = renderCurve->hop;
    for (auto& q : t.cover) cv.push_back ({ (int) (q.first / ratio), (int) (q.second / ratio) });
    {
        const juce::ScopedLock sl (jobLock);
        for (auto& q : jobNotes)
            if (std::abs (q.t0 - q.s0 (H)) > 1 || std::abs (q.t1 - q.s1 (H)) > 1)
                cv.push_back (
                    { juce::jmax (0, (int) ((q.t0 - (q.f0 - q.fc) * H) / ratio)), juce::jmin (len, (int) ((q.t1 + 0.12 * t.rate) / ratio)) });
    }
    draft->cover = joinRanges (cv);
    sendTape (std::make_unique<Tape> (*draft));
}

//==============================================================================
void TopNoteEditorProcessor::resolve()
{
    resolved = session.notes;
    double sum = 0, w = 0;
    if (session.even > 0)
        for (auto& q : resolved)
            if (q.pitched && q.level > -70.0f)
            {
                sum += q.level * q.len();
                w += q.len();
            }
    const float mean = w > 0 ? (float) (sum / w) : 0.0f;
    for (auto& q : resolved)
    {
        if (! q.pitched) continue;
        if (! q.hand) q.shift = q.tune > 0 ? q.tune * (snapPitch (q.center) - q.center) : 0.0f;
        if (session.even > 0 && q.level > -70.0f) q.gainDb = lim (q.gainDb + session.even * lim (mean - q.level, -12.0f, 12.0f), -60.0f, 18.0f);
    }
}
void TopNoteEditorProcessor::notesChanged()
{
    resolve();
    const int v = modelVersion.fetch_add (1) + 1;
    {
        const juce::ScopedLock sl (jobLock);
        jobTake = session.take;
        jobCurve = session.curve;
        jobNotes = resolved;
        jobVersion = v;
    }
    {
        const juce::ScopedLock sl (saveLock);
        saved = session;
    }
    wantRender = true;
    notify();
}
void TopNoteEditorProcessor::replaceNotes (std::vector<ned::Note> v)
{
    tidy (v);
    session.notes = std::move (v);
    notesChanged();
}
void TopNoteEditorProcessor::refreshScale()
{
    bool any = false;
    for (auto& q : session.notes) any = any || (q.pitched && ! q.hand && q.tune > 0);
    if (any)
        notesChanged();
    else
        modelVersion.fetch_add (0);
}

void TopNoteEditorProcessor::beginEdit()
{
    undoStack.push_back (session);
    if (undoStack.size() > 200) undoStack.erase (undoStack.begin());
    redoStack.clear();
}
void TopNoteEditorProcessor::dropEdit()
{
    if (! undoStack.empty()) undoStack.pop_back();
}
void TopNoteEditorProcessor::dropAnalysis()
{
    const juce::ScopedLock sl (jobLock);
    cancelJob = true;
    jobAnalysis = nullptr;
    doneReady = false;
}
void TopNoteEditorProcessor::undo()
{
    if (undoStack.empty()) return;
    dropAnalysis();
    redoStack.push_back (session);
    session = undoStack.back();
    undoStack.pop_back();
    status.store (hasSource() ? Ready : Empty);
    notesChanged();
}
void TopNoteEditorProcessor::redo()
{
    if (redoStack.empty()) return;
    dropAnalysis();
    undoStack.push_back (session);
    session = redoStack.back();
    redoStack.pop_back();
    status.store (hasSource() ? Ready : Empty);
    notesChanged();
}

float TopNoteEditorProcessor::snapPitch (float m) const
{
    const int scale = (int) apvts.getRawParameterValue ("scale")->load(), key = (int) apvts.getRawParameterValue ("key")->load();
    if (scale == 0) return std::round (m);
    const auto& mask = scaleMask (scale);
    float best = std::round (m), bd = 1e9f;
    for (int k = (int) std::floor (m) - 6; k <= (int) std::ceil (m) + 6; ++k)
        if (mask[(size_t) (((k - key) % 12 + 12) % 12)] && std::abs ((float) k - m) < bd)
        {
            bd = std::abs ((float) k - m);
            best = (float) k;
        }
    return best;
}
float TopNoteEditorProcessor::offPitch (float m) const { return std::abs (snapPitch (m) - m); }

std::vector<int> TopNoteEditorProcessor::targetsOf (const std::vector<int>& sel, bool pitchedOnly) const
{
    std::vector<int> r;
    const int n = (int) session.notes.size();
    if (sel.empty())
        for (int i = 0; i < n; ++i) r.push_back (i);
    else
        for (int i : sel)
            if (i >= 0 && i < n) r.push_back (i);
    if (pitchedOnly) r.erase (std::remove_if (r.begin(), r.end(), [this] (int i) { return ! session.notes[(size_t) i].pitched; }), r.end());
    return r;
}
void TopNoteEditorProcessor::tuneNotes (const std::vector<int>& sel, float tune, float drift, float vibrato, float glide)
{
    beginEdit();
    for (int i : targetsOf (sel, true))
    {
        auto& q = session.notes[(size_t) i];
        if (tune >= 0 && (! q.hand || ! sel.empty()))
        {
            q.tune = tune;
            q.hand = false;
        }
        if (drift >= 0) q.drift = drift;
        if (vibrato >= 0) q.mod = vibrato;
        if (glide >= 0) q.glide = glide;
    }
    notesChanged();
}
void TopNoteEditorProcessor::quantize (const std::vector<int>& sel, double beats, float amount)
{
    if (session.curve == nullptr) return;
    beginEdit();
    session.notes = ned::Timeline::quantize (session.notes, targetsOf (sel), beats * getRate() * 60.0 / juce::jmax (20.0, bpm.load()), getOrigin(),
                                             amount, *session.curve);
    tidy (session.notes);
    notesChanged();
}
void TopNoteEditorProcessor::restore (const std::vector<int>& sel)
{
    if (session.curve == nullptr) return;
    beginEdit();
    for (int i : targetsOf (sel)) asSung (session.notes[(size_t) i], session.curve->hop);
    if (sel.empty()) session.even = 0;
    auto& v = session.notes;
    for (int i : sel)
    {
        if (i > 0 && ned::linked (v[(size_t) i - 1], v[(size_t) i])) v[(size_t) i - 1].t1 = v[(size_t) i].t0;
        if (i + 1 < (int) v.size() && ned::linked (v[(size_t) i], v[(size_t) i + 1])) v[(size_t) i + 1].t0 = v[(size_t) i].t1;
    }
    tidy (v);
    notesChanged();
}

//==============================================================================
juce::File TopNoteEditorProcessor::exportFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Top Note Editor");
    d.createDirectory();
    return d;
}

ned::Channels TopNoteEditorProcessor::renderNow()
{
    if (! hasSource() || session.curve == nullptr) return {};
    const juce::ScopedLock rl (renderLock);
    bool fresh = false;
    if (session.take != renderTake || session.curve != renderCurve)
    {
        renderer.setSource (session.take->audio, session.curve);
        renderTake = session.take;
        renderCurve = session.curve;
        renderedVersion = -1;
        fresh = true;
    }
    if (renderedVersion != modelVersion.load())
    {
        const auto ch = renderer.apply (resolved);
        renderedVersion = modelVersion.load();
        if (ch.any() || fresh) publish (*session.take, ch.a, ch.b, fresh);
    }
    return renderer.output();
}

bool TopNoteEditorProcessor::exportWav (const juce::File& f)
{
    const auto out = renderNow();
    if (out.empty()) return false;
    const double rate = getRate(), org = getOrigin();
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
    if (os == nullptr)
    {
        say (U ("No pude guardar en esa carpeta."));
        return false;
    }
    juce::WavAudioFormat wav;
    auto* w = wav.createWriterFor (os.get(), rate, (unsigned int) out.size(), 24, {}, 0);
    if (w == nullptr) return false;
    os.release();
    std::unique_ptr<juce::AudioFormatWriter> writer (w);
    if (alignToSong && org > 0 && org < rate * 60 * 60)
    {
        const std::vector<float> z (65536, 0.0f);
        const float* pz[2]{ z.data(), z.data() };
        for (juce::int64 left = (juce::int64) org; left > 0; left -= 65536)
            writer->writeFromFloatArrays (pz, (int) out.size(), (int) juce::jmin ((juce::int64) 65536, left));
    } // silencio desde el compas 1
    const float* p[2]{ out[0].data(), out.back().data() };
    return writer->writeFromFloatArrays (p, (int) out.size(), (int) out[0].size());
}
juce::File TopNoteEditorProcessor::exportWav()
{
    const int v = modelVersion.load();
    auto f = exportFolder()
                 .getChildFile (juce::File::createLegalFileName (getSourceName()) + "_afinada_" + juce::Time::getCurrentTime().formatted ("%H%M%S") +
                                ".wav")
                 .getNonexistentSibling (false);
    if (! exportWav (f)) return {};
    lastExport = f;
    exportedVersion = v;
    exportedAlign = alignToSong;
    return f;
}
juce::File TopNoteEditorProcessor::dragFile()
{
    if (lastExport.existsAsFile() && exportedVersion == modelVersion.load() && exportedAlign == alignToSong) return lastExport;
    return exportWav();
}

bool TopNoteEditorProcessor::exportMidi (const juce::File& f) const
{
    if (! hasSource()) return false;
    juce::MidiMessageSequence s;
    const double beats = juce::jmax (20.0, bpm.load()) / 60.0 / getRate() * 960.0, org = alignToSong ? getOrigin() : 0.0;
    s.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (20.0, bpm.load()))));
    float top = -100;
    for (auto& q : resolved)
        if (q.pitched) top = juce::jmax (top, q.level);
    for (auto& q : resolved)
        if (q.pitched && ! q.mute)
        {
            const int n = juce::jlimit (0, 127, juce::roundToInt (q.target()));
            s.addEvent (
                juce::MidiMessage::noteOn (1, n, (juce::uint8) juce::jlimit (20, 127, juce::roundToInt (112 + (q.level + q.gainDb - top) * 2.4f))),
                (org + q.t0) * beats);
            s.addEvent (juce::MidiMessage::noteOff (1, n), (org + q.t1) * beats - 1);
        }
    s.updateMatchedPairs();
    juce::MidiFile m;
    m.setTicksPerQuarterNote (960);
    m.addTrack (s);
    f.deleteFile();
    juce::FileOutputStream os (f);
    return os.openedOk() && m.writeTo (os);
}

//==============================================================================
// El proyecto guarda la voz dentro (comprimida sin perdida): no depende de archivos sueltos
juce::MemoryBlock TopNoteEditorProcessor::encode (const Take& t)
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
std::shared_ptr<const TopNoteEditorProcessor::Take> TopNoteEditorProcessor::decode (const void* d, size_t n)
{
    juce::FlacAudioFormat flac;
    std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (d, n, false), true));
    if (r == nullptr || r->lengthInSamples <= 0) return nullptr;
    const int C = (int) juce::jmin<juce::uint32> (2, r->numChannels), N = (int) r->lengthInSamples;
    juce::AudioBuffer<float> b (C, N);
    r->read (&b, 0, N, 0, true, true);
    ned::Channels ch;
    for (int c = 0; c < C; ++c) ch.emplace_back (b.getReadPointer (c), b.getReadPointer (c) + N);
    auto t = std::make_shared<Take>();
    t->audio = std::make_shared<const ned::Channels> (std::move (ch));
    t->rate = r->sampleRate;
    t->cover = { { 0, N } };
    return t;
}

void TopNoteEditorProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    Session s;
    std::shared_ptr<const juce::MemoryBlock> audio;
    {
        const juce::ScopedLock sl (saveLock);
        s = saved;
        if (packedOf == s.take) audio = packed;
    }
    if (audio == nullptr && s.take != nullptr)
    {
        audio = std::make_shared<const juce::MemoryBlock> (encode (*s.take));
        const juce::ScopedLock sl (saveLock);
        packed = audio;
        packedOf = s.take;
    }
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("Session"), nullptr);
    juce::ValueTree v ("Session");
    v.setProperty ("version", 2, nullptr);
    v.setProperty ("algorithm", algorithm, nullptr);
    v.setProperty ("align", alignToSong, nullptr);
    v.setProperty ("even", s.even, nullptr);
    v.setProperty ("w", viewW, nullptr);
    v.setProperty ("h", viewH, nullptr);
    v.setProperty ("sol", solfege, nullptr);
    v.setProperty ("hear", hearMoves, nullptr);
    v.setProperty ("grid", gridIndex, nullptr);
    juce::MemoryBlock curve;
    if (s.take != nullptr)
    {
        v.setProperty ("origin", s.take->origin, nullptr);
        v.setProperty ("rate", s.take->rate, nullptr);
        v.setProperty ("name", s.take->name, nullptr);
        juce::String cv;
        for (auto& q : s.take->cover) cv << q.first << " " << q.second << " ";
        v.setProperty ("cover", cv, nullptr);
        for (const auto& q : s.notes)
        {
            juce::ValueTree n ("N");
            auto set = [&n] (const char* id, const juce::var& x) { n.setProperty (id, x, nullptr); };
            set ("a", q.f0);
            set ("b", q.f1);
            set ("f", q.fc);
            set ("p", q.pitched);
            set ("c", q.center);
            set ("t0", q.t0);
            set ("t1", q.t1);
            set ("sh", q.shift);
            set ("tu", q.tune);
            set ("mo", q.mod);
            set ("dr", q.drift);
            set ("gl", q.glide);
            set ("fo", q.formant);
            set ("g", q.gainDb);
            set ("ai", q.airDb);
            set ("m", q.mute);
            set ("h", q.hand);
            set ("x", q.cut);
            v.appendChild (n, nullptr);
        }
        if (s.curve != nullptr)
        {
            juce::MemoryOutputStream o (curve, false);
            o.writeInt (s.curve->hop);
            o.writeInt (s.curve->frames());
            for (int i = 0; i < s.curve->frames(); ++i)
                o.writeShort ((short) juce::jlimit (0, 32767, juce::roundToInt (s.curve->midi[(size_t) i] * 256.0f)));
            for (int i = 0; i < s.curve->frames(); ++i) o.writeByte ((char) juce::roundToInt (lim (s.curve->clear[(size_t) i], 0.0f, 1.0f) * 127.0f));
        }
    }
    state.appendChild (v, nullptr);
    juce::MemoryBlock head;
    {
        juce::MemoryOutputStream z (head, false);
        juce::GZIPCompressorOutputStream g (z, 6);
        state.writeToStream (g);
        g.flush();
    }
    juce::MemoryOutputStream o (dest, false);
    o.write ("TNE2", 4);
    Bytes::put (o, head);
    Bytes::put (o, curve);
    Bytes::put (o, audio != nullptr ? *audio : juce::MemoryBlock());
}

void TopNoteEditorProcessor::setStateInformation (const void* data, int size)
{
    if (size < 8) return;
    if (std::memcmp (data, "TNE2", 4) != 0) // proyectos de la version 1
    {
        auto xml = getXmlFromBinary (data, size);
        if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
        auto tree = juce::ValueTree::fromXml (*xml);
        const auto s = tree.getChildWithName ("Session").createCopy();
        tree.removeChild (tree.getChildWithName ("Session"), nullptr);
        apvts.replaceState (tree);
        if (s.isValid()) loadOldState (s);
        return;
    }
    juce::MemoryInputStream in (data, (size_t) size, false);
    in.skipNextBytes (4);
    juce::MemoryBlock head, curve, audio;
    if (! Bytes::get (in, head) || ! Bytes::get (in, curve) || ! Bytes::get (in, audio)) return;
    juce::MemoryInputStream hz (head, false);
    juce::GZIPDecompressorInputStream gz (hz);
    auto tree = juce::ValueTree::readFromStream (gz);
    if (! tree.hasType (apvts.state.getType())) return;
    const auto v = tree.getChildWithName ("Session").createCopy();
    tree.removeChild (tree.getChildWithName ("Session"), nullptr);
    apvts.replaceState (tree);
    if (! v.isValid()) return;
    algorithm = v.getProperty ("algorithm", 0);
    alignToSong = v.getProperty ("align", true);
    viewW = v.getProperty ("w", 1280);
    viewH = v.getProperty ("h", 800);
    solfege = v.getProperty ("sol", false);
    hearMoves = v.getProperty ("hear", true);
    gridIndex = v.getProperty ("grid", 0);
    dropAnalysis();
    undoStack.clear();
    redoStack.clear();
    session = {};
    session.even = (float) v.getProperty ("even", 0.0f);
    auto t0 = decode (audio.getData(), audio.getSize());
    if (t0 == nullptr)
    {
        status.store (Empty);
        notesChanged();
        return;
    }
    auto t = std::make_shared<Take> (*t0);
    t->rate = v.getProperty ("rate", t->rate);
    t->origin = v.getProperty ("origin", 0.0);
    t->name = v.getProperty ("name").toString();
    auto cv = juce::StringArray::fromTokens (v.getProperty ("cover").toString(), " ", "");
    cv.removeEmptyStrings();
    if (cv.size() >= 2)
    {
        t->cover.clear();
        for (int i = 0; i + 1 < cv.size(); i += 2) t->cover.push_back ({ cv[i].getIntValue(), cv[i + 1].getIntValue() });
    }
    session.take = t;
    {
        const juce::ScopedLock sl (saveLock);
        packed = std::make_shared<const juce::MemoryBlock> (audio);
        packedOf = t;
    }
    // el tono ya escuchado viaja en el proyecto: abre al momento y las notas quedan donde estaban aunque el motor cambie
    std::vector<float> mono = t->audio->front();
    for (size_t k = 1; k < t->audio->size(); ++k)
        for (size_t i = 0; i < mono.size(); ++i) mono[i] = 0.5f * (mono[i] + (*t->audio)[k][i]);
    juce::MemoryInputStream ci (curve, false);
    const int hop = curve.getSize() >= 8 ? ci.readInt() : 0, frames = curve.getSize() >= 8 ? ci.readInt() : 0;
    auto c = std::make_shared<ned::Curve> (ned::levels (mono.data(), (int) mono.size(), t->rate));
    const bool known = hop == c->hop && frames == c->frames() && curve.getSize() >= 8 + (size_t) frames * 3;
    if (! known)
    {
        startAnalysis (t, {}, nullptr);
        return;
    }
    for (int i = 0; i < frames; ++i) c->midi[(size_t) i] = (float) ci.readShort() / 256.0f;
    for (int i = 0; i < frames; ++i) c->clear[(size_t) i] = (float) ci.readByte() / 127.0f;
    session.curve = c;
    for (const auto& n : v)
    {
        ned::Note q;
        q.f0 = n["a"];
        q.f1 = n["b"];
        q.fc = n["f"];
        q.pitched = n["p"];
        if (q.f0 < 0 || q.f1 >= frames || q.f1 < q.f0) continue;
        ned::measure (q, *c);
        q.center = (float) n["c"];
        q.t0 = n["t0"];
        q.t1 = n["t1"];
        q.shift = (float) n["sh"];
        q.tune = (float) n["tu"];
        q.mod = (float) n["mo"];
        q.drift = (float) n["dr"];
        q.glide = (float) n["gl"];
        q.formant = (float) n["fo"];
        q.gainDb = (float) n["g"];
        q.airDb = (float) n["ai"];
        q.mute = n["m"];
        q.hand = n["h"];
        q.cut = n["x"];
        session.notes.push_back (std::move (q));
    }
    guess = ned::guessKey (session.notes);
    status.store (Ready);
    notesChanged();
}

// Los proyectos viejos guardaban la voz en un archivo aparte y las notas por muestras: se vuelve a escuchar y se pasan las ediciones
void TopNoteEditorProcessor::loadOldState (const juce::ValueTree& s)
{
    const juce::File f (s.getProperty ("file").toString());
    std::unique_ptr<juce::AudioFormatReader> r (f.existsAsFile() ? formats.createReaderFor (f) : nullptr);
    algorithm = s.getProperty ("algorithm", 0);
    alignToSong = s.getProperty ("align", true);
    if (r == nullptr)
    {
        if (s.getProperty ("file").toString().isNotEmpty()) say (U ("No encuentro el audio de esta toma en la computadora. Transfiérela otra vez."));
        return;
    }
    juce::AudioBuffer<float> b (1, (int) r->lengthInSamples);
    r->read (&b, 0, b.getNumSamples(), 0, true, false);
    auto t = std::make_shared<Take>();
    t->audio =
        std::make_shared<const ned::Channels> (ned::Channels{ std::vector<float> (b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples()) });
    t->rate = s.getProperty ("rate", r->sampleRate);
    t->origin = (double) s.getProperty ("origin");
    t->name = s.getProperty ("name").toString();
    t->cover = { { 0, t->size() } };
    auto c = std::make_shared<ned::Curve> (ned::analyse ((*t->audio)[0].data(), t->size(), t->rate));
    auto notes = ned::segment (*c, algorithm);
    const int H = c->hop;
    for (auto& q : notes)
    {
        const double s0 = q.s0 (H), s1 = q.s1 (H);
        juce::ValueTree best;
        double most = 0;
        for (const auto& n : s)
        {
            const double o = juce::jmin (s1, (double) (int) n["s1"]) - juce::jmax (s0, (double) (int) n["s0"]);
            if ((bool) n["v"] && o > most)
            {
                most = o;
                best = n;
            }
        }
        if (! best.isValid() || most < 0.3 * (s1 - s0)) continue;
        const float sh = (float) best["sh"];
        if (sh != 0 && q.pitched && (bool) best["p"])
        {
            q.shift = (float) best["c"] + sh - q.center;
            q.hand = true;
            if (std::abs (q.shift) > 40)
            {
                q.shift = 0;
                q.hand = false;
            }
        }
        q.mod = (float) best["mo"];
        q.drift = (float) best["dr"];
        q.formant = (float) best["fo"];
        q.gainDb = (float) best["g"];
        q.mute = best["m"];
        const double a0 = (int) best["s0"], a1 = (int) best["s1"], b0 = (int) best["t0"], b1 = (int) best["t1"];
        if (a1 > a0 && (a0 != b0 || a1 != b1))
        {
            const double k = (b1 - b0) / (a1 - a0);
            q.t0 = juce::jmax (0.0, b0 + (s0 - a0) * k);
            q.t1 = b0 + (s1 - a0) * k;
        }
    }
    tidy (notes);
    undoStack.clear();
    redoStack.clear();
    session = {};
    session.take = t;
    session.curve = c;
    session.notes = std::move (notes);
    guess = ned::guessKey (session.notes);
    status.store (Ready);
    notesChanged();
}

juce::AudioProcessorEditor* TopNoteEditorProcessor::createEditor() { return new TopNoteEditorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopNoteEditorProcessor(); }
