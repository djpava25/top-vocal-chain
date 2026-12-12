#include "TopChoirProcessor.h"
#include "TopChoirEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout TopChoirProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto addB = [&ps] (const char* id, const char* name, bool def) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto addC = [&ps] (const char* id, const char* name, const StringArray& c, int def) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, c, def)); };
    addC ("model", "Modelo de coro", choir::modelNames(), 0);
    addC ("mic", "Microfono", choir::micNames(), 0);
    addC ("key", "Tonalidad", StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 9);
    addC ("scale", "Escala", StringArray { "Cromatica", "Mayor", "Menor" }, 1);
    addB ("oct_up", "Octava arriba", false);
    addB ("oct_down", "Octava abajo", false);
    addB ("third_up", "Tercera arriba", false);
    addB ("third_down", "Tercera abajo", false);
    addB ("fifth_up", "Quinta arriba", false);
    addB ("fifth_down", "Quinta abajo", false);
    addB ("stereo", "Estereo", true);
    addB ("unison", "Unisono", true);
    return { ps.begin(), ps.end() };
}

TopChoirProcessor::TopChoirProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopChoir", createLayout())
{
    formats.registerBasicFormats();
}

TopChoirProcessor::~TopChoirProcessor()
{
    cancel = true;
    pool.removeAllJobs (true, 60000);
}

bool TopChoirProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet(), in = l.getMainInputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && in == out;
}

void TopChoirProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    hostRate = sampleRate;
    tmp.assign ((size_t) blockCap * 8 + 64, 0.0f);
    for (auto& o : outTmp) o.assign ((size_t) blockCap, 0.0f);
    for (auto& i : interp) i.reset();
    fade = 0.0f;
    juce::ignoreUnused (samplesPerBlock);
}

juce::File TopChoirProcessor::outputFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Top Choir");
}

bool TopChoirProcessor::loadVoice (const juce::File& f)
{
    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples <= 0 || r->lengthInSamples > (juce::int64) (r->sampleRate * 60 * 10)) return false;
    juce::AudioBuffer<float> b ((int) std::min<juce::uint32> (2, r->numChannels), (int) r->lengthInSamples);
    r->read (&b, 0, b.getNumSamples(), 0, true, true);
    playing = false;
    juce::AudioBuffer<float> oldVoice, oldChoir;   // se liberan fuera del lock
    {
        const juce::ScopedLock sl (lock);
        choirReady = false;
        voiceRate = r->sampleRate;
        std::swap (voice, b); oldVoice = std::move (b);
        std::swap (choirBuf, oldChoir);
        playPos = 0.0;
    }
    { const juce::ScopedLock sl (metaLock); voiceFile = f; choirFile = juce::File(); parts.clear(); }
    voiceLoaded = true;
    return true;
}

void TopChoirProcessor::clearAll()
{
    cancel = true;
    playing = false;
    juce::AudioBuffer<float> oldVoice, oldChoir;   // se liberan fuera del lock
    {
        const juce::ScopedLock sl (lock);
        voiceLoaded = false; choirReady = false;
        std::swap (voice, oldVoice); std::swap (choirBuf, oldChoir);
    }
    { const juce::ScopedLock sl (metaLock); voiceFile = juce::File(); choirFile = juce::File(); parts.clear(); }
}

bool TopChoirProcessor::autoDetectKey()
{
    if (! hasVoice()) return false;
    int root = 0; bool minor = false;
    if (! choir::detectKey (voice, voiceRate, root, minor)) return false;
    auto set = [this] (const char* id, float v) { auto* x = apvts.getParameter (id); x->setValueNotifyingHost (x->convertTo0to1 (v)); };
    set ("key", (float) root); set ("scale", minor ? 2.0f : 1.0f);
    return true;
}

choir::Settings TopChoirProcessor::currentSettings() const
{
    choir::Settings s;
    s.model = (int) p ("model"); s.mic = (int) p ("mic"); s.key = (int) p ("key");
    const int sc = (int) p ("scale"); s.scale = sc == 2 ? 2 : sc;   // 0 cromatica, 1 mayor, 2 menor natural
    s.octUp = p ("oct_up") > 0.5f; s.octDown = p ("oct_down") > 0.5f;
    s.thirdUp = p ("third_up") > 0.5f; s.thirdDown = p ("third_down") > 0.5f;
    s.fifthUp = p ("fifth_up") > 0.5f; s.fifthDown = p ("fifth_down") > 0.5f;
    s.stereo = p ("stereo") > 0.5f; s.includeUnison = p ("unison") > 0.5f;
    return s;
}

void TopChoirProcessor::createVocals()
{
    if (! hasVoice() || rendering.load()) return;
    cancel = false; rendering = true; progress = 0.0f; playing = false;
    const auto settings = currentSettings();
    // copia de la voz aqui (hilo de la ventana, el mismo que la carga): el hilo de audio no tiene que esperar
    auto srcPtr = std::make_shared<juce::AudioBuffer<float>>();
    srcPtr->makeCopyOf (voice);
    const double sr = voiceRate;
    const juce::File vf = getVoiceFile();
    pool.addJob ([this, settings, srcPtr, sr, vf]
    {
        const auto& src = *srcPtr;
        auto res = choir::renderParts (src, sr, settings, progress, cancel);
        auto& out = res.mix;
        if (cancel.load() || out.getNumSamples() == 0) { rendering = false; return; }
        const int ch = settings.stereo ? 2 : 1;
        auto writeWav = [sr, ch] (const juce::File& file, juce::AudioBuffer<float>& b)
        {
            auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream());
            if (stream == nullptr) return false;
            juce::WavAudioFormat wav;
            auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), sr, (unsigned) ch, 24, {}, 0));
            if (w == nullptr) return false;
            stream.release();
            if (ch == 1) { b.addFrom (0, 0, b, 1, 0, b.getNumSamples()); b.applyGain (0, 0, b.getNumSamples(), 0.5f); }
            return w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
        };
        // guardar WAV 24 bit: el coro completo y, en una carpeta al lado, cada parte por separado
        auto folder = outputFolder(); folder.createDirectory();
        juce::String name = vf.getFileNameWithoutExtension() + "_coro_" + choir::models()[(size_t) settings.model].name;
        auto file = folder.getNonexistentChildFile (name, ".wav");
        std::vector<Part> newParts;
        if (! res.stems.empty())
        {
            auto partsDir = folder.getChildFile (file.getFileNameWithoutExtension() + "_partes");
            partsDir.createDirectory();
            int k = 1;
            for (auto& st : res.stems)
            {
                auto pf = partsDir.getChildFile (juce::String (k++).paddedLeft ('0', 2) + "_" + file.getFileNameWithoutExtension() + "_" + st.tag + ".wav");
                pf.deleteFile();
                if (writeWav (pf, st.audio)) newParts.push_back ({ st.name, pf });
            }
        }
        writeWav (file, out);
        {
            const juce::ScopedLock sl (lock);
            std::swap (choirBuf, out);   // el coro anterior queda en 'out' y se libera fuera del lock
            playPos = 0.0;
        }
        { const juce::ScopedLock sl (metaLock); choirFile = file; parts = std::move (newParts); }
        choirReady = true;
        rendering = false;
    });
}

void TopChoirProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const bool want = playing.load();
    if (! want && fade <= 0.0f) return;   // sin reproducir: el audio de la pista pasa tal cual
    const int total = buffer.getNumSamples(), chans = std::min (2, buffer.getNumChannels());
    const float step = (float) (1.0 / (0.008 * hostRate));   // fundido de 8 ms al empezar y al parar
    const juce::ScopedTryLock sl (lock);
    const bool locked = sl.isLocked();
    if (! locked) ++dropped;
    const bool useChoir = locked && choirReady.load() && choirBuf.getNumSamples() > 0;
    const auto* src = ! locked ? nullptr : useChoir ? &choirBuf : &voice;
    const bool haveSrc = src != nullptr && src->getNumSamples() > 0;
    const double ratio = voiceRate / hostRate;   // reproducir con la velocidad correcta aunque el DAW use otra frecuencia
    bool ended = false;

    for (int off = 0; off < total; off += blockCap)
    {
        const int n = std::min (blockCap, total - off);
        // 1) el coro (o la voz) de este tramo, a la frecuencia del DAW
        for (auto& o : outTmp) std::fill (o.begin(), o.begin() + n, 0.0f);
        if (haveSrc && ! ended)
        {
            const double start = playPos.load();
            const int needed = (int) std::ceil (n * ratio) + 8;
            int used = 0;
            if ((int) tmp.size() >= needed)
            {
                for (int c = 0; c < chans; ++c)
                {
                    const int sc = std::min (c, src->getNumChannels() - 1);
                    for (int i = 0; i < needed; ++i)
                    {
                        const int idx = (int) start + i;
                        float v = idx < src->getNumSamples() ? src->getSample (sc, idx) : 0.0f;
                        if (useChoir && mixLead.load() && idx < voice.getNumSamples()) v += 0.8f * voice.getSample (std::min (c, voice.getNumChannels() - 1), idx);
                        tmp[(size_t) i] = v;
                    }
                    used = interp[c].process (ratio, tmp.data(), outTmp[c].data(), n);
                }
            }
            const double next = start + used;
            playPos = next;
            if (next >= src->getNumSamples()) { ended = true; playing = false; playPos = 0.0; }
        }
        // 2) mezcla con fundido: nunca hay un salto brusco entre el audio de la pista y el coro
        const bool on = playing.load() && haveSrc;
        for (int i = 0; i < n; ++i)
        {
            fade = on ? std::min (1.0f, fade + step) : std::max (0.0f, fade - step);
            for (int c = 0; c < chans; ++c)
            {
                float* d = buffer.getWritePointer (c, off);
                d[i] = d[i] * (1.0f - fade) + outTmp[c][(size_t) i] * fade;
            }
        }
    }
    if (buffer.getNumChannels() > 2 && fade > 0.0f) for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, total);
    if (fade <= 0.0f && ! playing.load()) for (auto& i : interp) i.reset();
}

void TopChoirProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("voiceFile", voiceFile.getFullPathName(), nullptr);
    state.setProperty ("choirFile", getChoirFile().getFullPathName(), nullptr);
    {
        juce::StringArray names, files;
        for (auto& pt : getParts()) { names.add (pt.name); files.add (pt.file.getFullPathName()); }
        state.setProperty ("partNames", names.joinIntoString ("\n"), nullptr);
        state.setProperty ("partFiles", files.joinIntoString ("\n"), nullptr);
    }
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void TopChoirProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            apvts.replaceState (tree);
            const juce::File vf (tree.getProperty ("voiceFile").toString());
            if (vf.existsAsFile()) loadVoice (vf);
            const juce::File cf (tree.getProperty ("choirFile").toString());
            if (cf.existsAsFile())
                if (std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (cf)); r != nullptr)
                {
                    juce::AudioBuffer<float> b ((int) std::min<juce::uint32> (2, r->numChannels), (int) r->lengthInSamples);
                    r->read (&b, 0, b.getNumSamples(), 0, true, true);
                    { const juce::ScopedLock sl (lock); std::swap (choirBuf, b); }
                    choirReady = true;
                    const juce::ScopedLock ml (metaLock);
                    choirFile = cf;
                    const auto names = juce::StringArray::fromLines (tree.getProperty ("partNames").toString());
                    const auto files = juce::StringArray::fromLines (tree.getProperty ("partFiles").toString());
                    parts.clear();
                    for (int i = 0; i < std::min (names.size(), files.size()); ++i)
                        if (juce::File (files[i]).existsAsFile()) parts.push_back ({ names[i], juce::File (files[i]) });
                }
        }
}

juce::AudioProcessorEditor* TopChoirProcessor::createEditor() { return new TopChoirEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopChoirProcessor(); }
