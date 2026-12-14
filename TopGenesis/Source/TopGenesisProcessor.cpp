#include "TopGenesisProcessor.h"
#include "TopGenesisEditor.h"
#include <map>
#include <mutex>
#include <functional>
#include <algorithm>

namespace
{
struct Factory { const char* name; const char* text; int variation; };
const Factory kFactory[] {
    { "Inicio (sonido limpio)",          "",                                         0 },
    { "Reguet\xc3\xb3n \xc2\xb7 arpegio oscuro",   "arpegio oscuro para reggaeton",  0 },
    { "Reguet\xc3\xb3n \xc2\xb7 pluck perreo",     "pluck para perreo",              0 },
    { "Dembow \xc2\xb7 arpegio picante",           "arpegio agresivo de dembow",     0 },
    { "Trap \xc2\xb7 campana oscura",              "campana oscura para trap",       0 },
    { "Trap \xc2\xb7 808 deslizado",               "808 con slides para trap",       0 },
    { "Trap \xc2\xb7 pad triste",                  "pad triste espacial para trap",  0 },
    { "Salsa \xc2\xb7 piano montuno",              "piano para salsa",               0 },
    { "Salsa \xc2\xb7 montuno en menor",           "piano montuno de salsa en menor",0 },
    { "Merengue \xc2\xb7 piano",                   "piano para merengue",            0 },
    { "Merengue \xc2\xb7 acorde\xc3\xb3n t\xc3\xadpico", "acordeon de merengue tipico", 0 },
    { "Reggae \xc2\xb7 \xc3\xb3rgano skank",       "organo para reggae",             0 },
    { "Reggae \xc2\xb7 piano skank",               "piano para reggae",              0 },
    { "Reggae \xc2\xb7 dub con eco",               "organo dub con mucho eco",       0 },
    { "Bachata \xc2\xb7 requinto",                 "requinto de bachata",            0 },
    { "R&B \xc2\xb7 rhodes c\xc3\xa1lido",         "rhodes de rnb calido",           0 },
    { "Afro \xc2\xb7 marimba",                     "marimba afrobeat",               0 },
    { "Lo-fi \xc2\xb7 keys retro",                 "lofi keys retro",                0 },
    { "Synthwave \xc2\xb7 arpegio",                "arpegio synthwave ochentero",    0 },
    { "Galaxia \xc2\xb7 pad c\xc3\xb3smico",       "pad cosmico sonador muy ancho",  0 },
    { "Lead \xc2\xb7 brillante con vibrato",       "lead brillante con vibrato",     0 },
    { "Bajo \xc2\xb7 grave y c\xc3\xa1lido",       "bajo grave calido",              0 },
};
constexpr int kNumFactory = (int) (sizeof (kFactory) / sizeof (kFactory[0]));
}

TopGenesisProcessor::TopGenesisProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopGenesis", createLayout())
{
    for (int i = 0; i < kVoices; ++i) voices[(size_t) i].prepare (48000.0f, 1234u + 7919u * (juce::uint32) i);
    setCurrentProgram (1);
}

TopGenesisProcessor::TopGenesisProcessor (ForMeasure)
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopGenesis", createLayout())
{
}

// Toca el sonido a solas (sin host, a 120 bpm), mide su volumen y corrige el control VOLUMEN
// para que todos los sonidos salgan parejos. Lo corrige en un nivel interno, asi VOLUMEN queda en 0 dB para ti (unos -18 dB de energia en los golpes, picos por debajo de -1 dB).
gen::ai::Patch TopGenesisProcessor::autoLevel (const gen::ai::Patch& in, const std::string& key)
{
    static std::mutex m;
    static std::map<std::string, float> cache;
    float gainDb = 0.0f;
    bool found = false;
    {
        const std::lock_guard<std::mutex> lk (m);
        auto it = cache.find (key);
        if (it != cache.end()) { gainDb = it->second; found = true; }
    }
    if (! found)
    {
        TopGenesisProcessor t { ForMeasure {} };
        auto p = in; p.set ("volume", 0.0f); p.set ("trim", 0.0f);
        t.applyPatch (p);
        constexpr double fs = 48000.0; constexpr int bs = 480;
        t.prepareToPlay (fs, bs);
        std::vector<int> notes;
        if (p.get ("arpOn") > 0.5f) notes = { 57 };
        else if (p.get ("mono") > 0.5f) notes = { 45 };
        else notes = { 48, 60, 64, 67 };
        juce::AudioBuffer<float> buf (2, bs);
        std::vector<double> energies; float peak = 0;
        const int blocks = (int) (1.6 * fs) / bs, holdBlocks = (int) (1.2 * fs) / bs;
        double acc = 0; int accN = 0;
        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer mb;
            if (b == 0) for (int n : notes) mb.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
            if (b == holdBlocks) for (int n : notes) mb.addEvent (juce::MidiMessage::noteOff (1, n), 0);
            buf.clear();
            t.processBlock (buf, mb);
            for (int i = 0; i < bs; ++i)
            {
                const float l = buf.getSample (0, i), r = buf.getSample (1, i);
                peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
                acc += 0.5 * ((double) l * l + (double) r * r);
            }
            if (++accN == 10) { energies.push_back (acc / (10.0 * bs)); acc = 0; accN = 0; }   // ventanas de 100 ms
        }
        std::sort (energies.begin(), energies.end(), std::greater<double>());
        const size_t top = std::max<size_t> (1, energies.size() / 4);
        double e = 0; for (size_t i = 0; i < top; ++i) e += energies[i];
        const double loud = 10.0 * std::log10 (e / (double) top + 1e-12);
        gainDb = (float) juce::jlimit (-30.0, 24.0, -18.0 - loud);
        if (peak > 1e-6f) gainDb = std::min (gainDb, (float) (20.0 * std::log10 (0.85 / peak)));
        if (! std::isfinite (gainDb) || loud < -90.0) gainDb = 0.0f;
        const std::lock_guard<std::mutex> lk (m);
        cache[key] = gainDb;
    }
    auto out = in;
    out.set ("trim", gainDb);
    return out;
}

juce::AudioProcessorValueTreeState::ParameterLayout TopGenesisProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout L;
    for (auto& d : gen::params())
    {
        const juce::ParameterID pid (d.id, 1);
        if (d.isBool)
            L.add (std::make_unique<juce::AudioParameterBool> (pid, d.name, d.def > 0.5f));
        else if (! d.choices.empty())
        {
            juce::StringArray c; for (auto& s : d.choices) c.add (juce::String::fromUTF8 (s.c_str()));
            L.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name, c, (int) d.def));
        }
        else if (d.step >= 1)
            L.add (std::make_unique<juce::AudioParameterInt> (pid, d.name, (int) d.lo, (int) d.hi, (int) d.def));
        else
        {
            juce::NormalisableRange<float> r (d.lo, d.hi);
            if (d.centre > 0) r.setSkewForCentre (d.centre);
            L.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, r, d.def));
        }
    }
    return L;
}

bool TopGenesisProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono();
}

void TopGenesisProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    for (int i = 0; i < kVoices; ++i) { voices[(size_t) i].prepare ((float) sr, 1234u + 7919u * (juce::uint32) i); voices[(size_t) i].kill(); }
    chorus.prepare ((float) sr); delay.prepare ((float) sr); reverb.prepare ((float) sr);
    work.setSize (2, std::max (1, samplesPerBlock), false, false, true);
    arpNotes.clear(); held.clear(); pedalHeld.clear(); lastStep = -1; arpRunning = false; orderCounter = 0;
    keyboard.reset();
}

int TopGenesisProcessor::getNumPrograms() { return kNumFactory; }
const juce::String TopGenesisProcessor::getProgramName (int i) { return juce::String::fromUTF8 (kFactory[juce::jlimit (0, kNumFactory - 1, i)].name); }
void TopGenesisProcessor::setCurrentProgram (int i)
{
    currentProgram = juce::jlimit (0, kNumFactory - 1, i);
    custom = false;
    const auto& f = kFactory[currentProgram];
    if (currentProgram == 0)
    {
        applyPatch (gen::ai::Patch());
        const juce::ScopedLock sl (aiLock);
        ai = AiText(); ai.understood = juce::String::fromUTF8 ("Sonido limpio. Describe lo que quieres y pulsa CREAR.");
    }
    else
    {
        const auto r = gen::ai::interpret (f.text, (juce::uint32) f.variation);
        applyPatch (autoLevel (r.patch, std::string (f.text) + "#" + std::to_string (f.variation)));
        const juce::ScopedLock sl (aiLock);
        ai.text = juce::String::fromUTF8 (f.text); ai.variation = f.variation;
        ai.understood = juce::String::fromUTF8 (r.understood.c_str()); ai.made = juce::String::fromUTF8 (r.made.c_str()); ai.tip = juce::String::fromUTF8 (r.tip.c_str());
    }
    if (onPatchChanged) onPatchChanged();
}

void TopGenesisProcessor::applyPatch (const gen::ai::Patch& p)
{
    for (auto& kv : p.v)
        if (auto* prm = apvts.getParameter (kv.first))
            prm->setValueNotifyingHost (prm->convertTo0to1 (kv.second));
}

TopGenesisProcessor::AiText TopGenesisProcessor::create (const juce::String& description, bool newVersion)
{
    AiText out;
    {
        const juce::ScopedLock sl (aiLock);
        out.variation = newVersion ? ai.variation + 1 : 0;
    }
    const auto r = gen::ai::interpret (description.toStdString(), (juce::uint32) out.variation);
    applyPatch (autoLevel (r.patch, description.toStdString() + "#" + std::to_string (out.variation)));
    out.text = description;
    out.understood = juce::String::fromUTF8 (r.understood.c_str());
    out.made = juce::String::fromUTF8 (r.made.c_str());
    out.tip = juce::String::fromUTF8 (r.tip.c_str());
    if (newVersion) out.made = juce::String ("(") + juce::String::fromUTF8 ("versión ") + juce::String (out.variation + 1) + ") " + out.made;
    {
        const juce::ScopedLock sl (aiLock);
        ai = out;
    }
    custom = true;
    if (onPatchChanged) onPatchChanged();
    return out;
}

void TopGenesisProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    {
        const juce::ScopedLock sl (aiLock);
        st.setProperty ("aiText", ai.text, nullptr); st.setProperty ("aiUnderstood", ai.understood, nullptr);
        st.setProperty ("aiMade", ai.made, nullptr); st.setProperty ("aiTip", ai.tip, nullptr); st.setProperty ("aiVar", ai.variation, nullptr);
    }
    st.setProperty ("program", currentProgram, nullptr);
    st.setProperty ("custom", custom.load(), nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopGenesisProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto st = juce::ValueTree::fromXml (*xml);
            apvts.replaceState (st);
            const juce::ScopedLock sl (aiLock);
            ai.text = st.getProperty ("aiText").toString(); ai.understood = st.getProperty ("aiUnderstood").toString();
            ai.made = st.getProperty ("aiMade").toString(); ai.tip = st.getProperty ("aiTip").toString(); ai.variation = (int) st.getProperty ("aiVar", 0);
            currentProgram = juce::jlimit (0, kNumFactory - 1, (int) st.getProperty ("program", 0));
            custom = (bool) st.getProperty ("custom", false);
        }
    if (onPatchChanged) onPatchChanged();
}

//==============================================================================
void TopGenesisProcessor::readParams()
{
    vp.engine = (int) param ("engine"); vp.wave1 = (int) param ("wave1"); vp.wave2 = (int) param ("wave2");
    vp.mix2 = param ("mix2"); vp.semi2 = param ("semi2"); vp.detune = param ("detune"); vp.unison = (int) param ("unison");
    vp.sub = param ("sub"); vp.noise = param ("noise"); vp.pw = param ("pw"); vp.timbre = param ("timbre"); vp.body = param ("body");
    vp.fmRatio = gen::ratioValues()[juce::jlimit (0, 8, (int) param ("fmRatio"))];
    vp.cutoff = param ("cutoff"); vp.reso = param ("reso"); vp.ftype = (int) param ("ftype"); vp.fenv = param ("fenv"); vp.fkey = param ("fkey");
    vp.fA = param ("fA"); vp.fD = param ("fD"); vp.fS = param ("fS"); vp.fR = param ("fR");
    vp.aA = param ("aA"); vp.aD = param ("aD"); vp.aS = param ("aS"); vp.aR = param ("aR");
    vp.lfoDepth = juce::jlimit (0.0f, 1.0f, param ("lfoDepth") + modWheel * 0.5f);
    vp.lfoDest = modWheel > 0.02f && param ("lfoDepth") < 0.01f ? gen::kToPitch : (int) param ("lfoDest");
    vp.pitchAmt = param ("pitchAmt"); vp.pitchDec = param ("pitchDec"); vp.glide = param ("glide"); vp.velSens = param ("velSens");
    vp.width = param ("width"); vp.bend = bend;
}

int TopGenesisProcessor::pickVoice()
{
    for (int i = 0; i < kVoices; ++i) if (! voices[(size_t) i].active()) return i;
    // robar: la mas baja entre las que ya se soltaron; si no, la mas vieja
    int best = -1; float bv = 1e9f;
    for (int i = 0; i < kVoices; ++i) if (! voices[(size_t) i].held && voices[(size_t) i].amp.v < bv) { bv = voices[(size_t) i].amp.v; best = i; }
    if (best >= 0) return best;
    juce::uint64 oldest = ~(juce::uint64) 0;
    for (int i = 0; i < kVoices; ++i) if (voices[(size_t) i].age < oldest) { oldest = voices[(size_t) i].age; best = i; }
    return best < 0 ? 0 : best;
}

void TopGenesisProcessor::startVoice (int note, int key, float vel, bool legato)
{
    note = juce::jlimit (0, 127, note);
    const bool mono = param ("mono") > 0.5f;
    if (mono)
    {
        auto& v = voices[0];
        for (int i = 1; i < kVoices; ++i) if (voices[(size_t) i].active()) voices[(size_t) i].release (vp);
        v.start (note, key, vel, vp, legato && v.active() && v.amp.stage != gen::Adsr::Rel, stamp++);
        return;
    }
    // la misma nota otra vez: se reusa su voz (como una cuerda que se vuelve a tocar)
    for (int i = 0; i < kVoices; ++i)
        if (voices[(size_t) i].active() && voices[(size_t) i].note == note && ! voices[(size_t) i].held)
        { voices[(size_t) i].start (note, key, vel, vp, false, stamp++); return; }
    voices[(size_t) pickVoice()].start (note, key, vel, vp, false, stamp++);
}

void TopGenesisProcessor::releaseKey (int key)
{
    for (auto& v : voices)
        if (v.active() && v.key == key && v.held)
        {
            if (pedal && key < 1000) { v.sustained = true; continue; }
            v.release (vp);
        }
}

void TopGenesisProcessor::allOff()
{
    for (auto& v : voices) if (v.active()) v.release (vp);
    held.clear(); pedalHeld.clear(); arpNotes.clear();
}

std::vector<int> TopGenesisProcessor::heldPool() const
{
    std::vector<int> h = held;
    for (int k : pedalHeld) if (std::find (h.begin(), h.end(), k) == h.end()) h.push_back (k);
    const int oct = 12 * (int) param ("octave");
    for (auto& k : h) k += oct;
    std::sort (h.begin(), h.end());
    return gen::chordPool (h, (int) param ("chord"));
}

void TopGenesisProcessor::noteOn (int key, float vel)
{
    lastVel = vel;
    const bool wasEmpty = held.empty() && pedalHeld.empty();
    held.erase (std::remove (held.begin(), held.end(), key), held.end());
    pedalHeld.erase (std::remove (pedalHeld.begin(), pedalHeld.end(), key), pedalHeld.end());
    held.push_back (key);
    if (param ("arpOn") > 0.5f)
    {
        if (wasEmpty) { orderCounter = 0; if (! wasPlaying) { arpRunning = false; } }
        return;
    }
    const int oct = 12 * (int) param ("octave");
    if (param ("mono") > 0.5f) { startVoice (key + oct, key, vel, ! wasEmpty); return; }
    const int c = (int) param ("chord");
    for (int iv : gen::chordIntervals (c)) startVoice (key + oct + iv, key, vel, false);
}

void TopGenesisProcessor::noteOff (int key)
{
    held.erase (std::remove (held.begin(), held.end(), key), held.end());
    if (pedal) pedalHeld.push_back (key);
    if (param ("arpOn") > 0.5f) return;
    if (param ("mono") > 0.5f && ! held.empty())
    {
        // mono: vuelve a la ultima tecla que sigue apretada, ligado
        const int k = held.back();
        startVoice (k + 12 * (int) param ("octave"), k, lastVel, true);
        return;
    }
    releaseKey (key);
}

// un paso del arpegiador: suelta las notas que tocan y programa cuando se apagan
void TopGenesisProcessor::arpStep (long k, double stepSamples)
{
    const auto pool = heldPool();
    if (pool.empty()) return;
    const int pid = (int) param ("arpPattern");
    const auto& pat = gen::pattern (pid);
    const int L = (int) pat.s.size();
    const int si = (int) (((k % L) + L) % L);
    const int cycle = (int) (k / L);
    const auto& st = pat.s[(size_t) si];
    visStep.store (L == 1 ? (int) (((k % 16) + 16) % 16) : si); visPattern.store (pid);
    if (! st.on) return;
    const auto notes = gen::stepNotes (st, pool, (int) param ("arpMode"), (int) param ("arpOct"), orderCounter, cycle, arpRng);
    if (pid == gen::pFree || st.idx == gen::kOrder) ++orderCounter;
    const float vel = juce::jlimit (0.05f, 1.0f, lastVel * st.acc);
    const double gate = juce::jlimit (0.03, 1.0, (double) param ("arpGate") * st.len);
    const bool mono = param ("mono") > 0.5f;
    for (size_t i = 0; i < notes.size(); ++i)
    {
        if (mono && i > 0) break;
        const int id = 1000 + (arpIdCounter++ % 100000);
        startVoice (notes[i], id, vel, mono && gate >= 0.99);
        arpNotes.push_back ({ id, std::max (16.0, gate * stepSamples) });
    }
    visPulse.store (1.0f);
}

void TopGenesisProcessor::render (float* L, float* R, int n)
{
    // LFO global
    const double rate = param ("lfoRate");
    lfoPhase += rate * n / sr; lfoPhase -= std::floor (lfoPhase);
    vp.lfoValue = (float) std::sin (gen::kTwoPi * lfoPhase);
    for (auto& v : voices) v.render (L, R, n, vp);
}

void TopGenesisProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboard.processNextMidiBuffer (midi, 0, n, true);
    if (work.getNumSamples() < n) work.setSize (2, n, false, false, true);
    work.clear();
    float* L = work.getWritePointer (0);
    float* R = work.getWritePointer (1);
    readParams();

    // tempo y posicion de FL Studio
    double bpm = fallbackBpm, hostPpq = 0.0; bool playing = false, hasPpq = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 400.0, *b);
            if (auto q = pos->getPpqPosition()) { hostPpq = *q; hasPpq = true; }
            playing = pos->getIsPlaying();
        }
    const double ppqPerSample = bpm / 60.0 / sr;
    const bool arpOn = param ("arpOn") > 0.5f;
    const double stepQn = gen::rateQn()[juce::jlimit (0, 5, (int) param ("arpRate"))];
    const double swingOff = (double) param ("arpSwing") * 0.5 * stepQn;
    const double stepSamples = stepQn / ppqPerSample;

    if (playing && hasPpq)
    {
        if (! wasPlaying || std::abs (hostPpq - arpPpq) > 0.05) { lastStep = (long) std::floor (hostPpq / stepQn - 1e-6); }
        arpPpq = hostPpq; arpRunning = true;
    }
    wasPlaying = playing && hasPpq;
    if (stepQn != lastStepQn) { if (arpRunning) lastStep = (long) std::floor ((arpPpq - swingOff) / stepQn - 1e-6); lastStepQn = stepQn; }
    if (! arpOn && ! arpNotes.empty()) { for (auto& an : arpNotes) releaseKey (an.id); arpNotes.clear(); }

    auto stepStart = [&] (long k) { return (double) k * stepQn + ((k & 1) ? swingOff : 0.0); };
    auto midiIt = midi.cbegin();
    int pos = 0;
    while (pos < n)
    {
        // eventos en esta muestra: MIDI primero
        while (midiIt != midi.cend() && (*midiIt).samplePosition <= pos)
        {
            const auto m = (*midiIt).getMessage();
            if (m.isNoteOn()) noteOn (m.getNoteNumber(), m.getFloatVelocity());
            else if (m.isNoteOff()) noteOff (m.getNoteNumber());
            else if (m.isSustainPedalOn()) pedal = true;
            else if (m.isSustainPedalOff())
            {
                pedal = false; pedalHeld.clear();
                for (auto& v : voices) if (v.active() && v.sustained) { v.sustained = false; v.release (vp); }
            }
            else if (m.isPitchWheel()) { bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f; vp.bend = bend; }
            else if (m.isController() && m.getControllerNumber() == 1) modWheel = (float) m.getControllerValue() / 127.0f;
            else if (m.isAllNotesOff() || m.isAllSoundOff()) allOff();
            ++midiIt;
        }
        // arpegiador
        const bool haveNotes = ! held.empty() || ! pedalHeld.empty();
        if (arpOn && haveNotes)
        {
            if (! arpRunning) { arpRunning = true; arpPpq = 0.0; lastStep = -1; }
            long k = lastStep + 1;
            int guard = 0;
            while (stepStart (k) <= arpPpq + 1e-9 && guard++ < 3) { arpStep (k, stepSamples); lastStep = k; ++k; }
            if (stepStart (lastStep + 1) <= arpPpq) lastStep = (long) std::floor (arpPpq / stepQn);   // nunca disparar una rafaga
        }
        else if (! playing) arpRunning = false;
        for (auto it = arpNotes.begin(); it != arpNotes.end();)
            if (it->left <= 0.5) { releaseKey (it->id); it = arpNotes.erase (it); } else ++it;

        // hasta el proximo evento
        int end = std::min (n, pos + 32);
        if (midiIt != midi.cend()) end = std::min (end, std::max (pos + 1, (*midiIt).samplePosition));
        if (arpOn && haveNotes)
        {
            const double dt = (stepStart (lastStep + 1) - arpPpq) / ppqPerSample;
            end = std::min (end, pos + std::max (1, (int) std::ceil (dt - 1e-9)));
        }
        for (auto& an : arpNotes) end = std::min (end, pos + std::max (1, (int) std::ceil (an.left)));
        const int len = end - pos;
        render (L + pos, R + pos, len);
        arpPpq += len * ppqPerSample;
        for (auto& an : arpNotes) an.left -= len;
        pos = end;
    }

    // efectos
    const float drv = param ("drive");
    if (drv > 0.001f)
    {
        const float k = 1.0f + 9.0f * drv * drv, comp = 1.0f / std::pow (k, 0.75f);
        for (int i = 0; i < n; ++i) { L[i] = std::tanh (k * L[i]) * comp; R[i] = std::tanh (k * R[i]) * comp; }
    }
    chorus.process (L, R, n, param ("chorus"));
    const double dq = gen::delayQn()[juce::jlimit (0, 5, (int) param ("delayTime"))];
    delay.process (L, R, n, param ("delay"), (float) (dq * 60.0 / bpm), param ("delayFb"));
    reverb.process (L, R, n, param ("reverb"), param ("revSize"));
    const float side = param ("width") * 2.0f, gain = juce::Decibels::decibelsToGain (param ("volume") + param ("trim"));
    float peak = 0;
    for (int i = 0; i < n; ++i)
    {
        const float m = (L[i] + R[i]) * 0.5f, s = (L[i] - R[i]) * 0.5f * side;
        float l = (m + s) * gain, r = (m - s) * gain;
        auto soft = [] (float x) { const float a = std::abs (x); return a < 0.9f ? x : std::copysign (0.9f + 0.1f * std::tanh ((a - 0.9f) * 10.0f), x); };
        l = soft (l); r = soft (r);
        L[i] = l; R[i] = r; peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
    }
    if (buffer.getNumChannels() >= 2) { buffer.copyFrom (0, 0, L, n); buffer.copyFrom (1, 0, R, n); }
    else { buffer.copyFrom (0, 0, L, n); buffer.addFrom (0, 0, R, n); buffer.applyGain (0.5f); }

    // pantalla
    int sp = scopePos.load (std::memory_order_relaxed);
    for (int i = 0; i < n; i += 2) { scope[(size_t) sp].store ((L[i] + R[i]) * 0.5f, std::memory_order_relaxed); sp = (sp + 1) % kScope; }
    scopePos.store (sp, std::memory_order_relaxed);
    outPeak.store (std::max (peak, outPeak.load() * 0.9f));
    juce::uint64 lo = 0, hi = 0; int on = 0;
    for (auto& v : voices) if (v.active() && v.note >= 0) { ++on; if (v.note < 64) lo |= (juce::uint64) 1 << v.note; else hi |= (juce::uint64) 1 << (v.note - 64); }
    noteMaskLo.store (lo); noteMaskHi.store (hi); voicesOn.store (on);
}

juce::AudioProcessorEditor* TopGenesisProcessor::createEditor() { return new TopGenesisEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopGenesisProcessor(); }
