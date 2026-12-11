#include "TopEclipseProcessor.h"
#include "TopEclipseEditor.h"

using juce::String;
static String U (const char* s) { return String::fromUTF8 (s); }

namespace
{
struct Preset { const char* name; int genre; std::vector<std::pair<const char*, float>> v; };
const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p {
        { "Inicial",                               0, {} },
        { "Reguet\xc3\xb3n: voz al frente",        0, { { "amount", 85 }, { "target", 4 }, { "depth", 9 }, { "attack", 8 }, { "release", 140 }, { "low", 90 }, { "high", 9000 }, { "sides", 35 } } },
        { "Dembow: flow r\xc3\xa1pido",            1, { { "amount", 85 }, { "target", 3 }, { "depth", 8 }, { "attack", 5 }, { "release", 90 }, { "low", 100 }, { "high", 10000 }, { "sides", 25 } } },
        { "Bachata: guitarras abren paso",         2, { { "amount", 75 }, { "target", 5 }, { "depth", 7 }, { "attack", 12 }, { "release", 220 }, { "low", 150 }, { "high", 8000 }, { "sides", 50 } } },
        { "Trap latino: 808 pesado",               3, { { "amount", 90 }, { "target", 4 }, { "depth", 11 }, { "attack", 6 }, { "release", 120 }, { "low", 70 }, { "high", 10000 }, { "sides", 30 } } },
        { "Salsa y merengue: metales",             4, { { "amount", 75 }, { "target", 5 }, { "depth", 7 }, { "attack", 10 }, { "release", 180 }, { "low", 150 }, { "high", 8000 }, { "sides", 50 } } },
        { "Pop / balada: voz cristalina",          5, { { "amount", 80 }, { "target", 6 }, { "depth", 7 }, { "attack", 12 }, { "release", 220 }, { "low", 120 }, { "high", 10000 }, { "sides", 50 } } },
        { "R&B suave",                             6, { { "amount", 70 }, { "target", 4 }, { "depth", 6 }, { "attack", 15 }, { "release", 260 }, { "low", 100 }, { "high", 9000 }, { "sides", 40 } } },
        { "Afrobeat",                              7, { { "amount", 80 }, { "target", 4 }, { "depth", 7 }, { "attack", 8 }, { "release", 160 }, { "low", 100 }, { "high", 9000 }, { "sides", 40 } } },
        { "Sutil (casi no se nota)",               0, { { "amount", 55 }, { "target", 2 }, { "depth", 4 }, { "release", 250 }, { "smooth", 80 } } },
        { "Agresivo: voz en primera fila",         0, { { "amount", 100 }, { "target", 8 }, { "depth", 15 }, { "attack", 4 }, { "release", 110 }, { "sides", 60 } } },
        { "Coros y ad-libs sobre el beat",         0, { { "amount", 70 }, { "target", 3 }, { "depth", 6 }, { "attack", 10 }, { "release", 200 }, { "low", 200 }, { "sides", 20 } } },
        { "Solo medios (palabras)",                0, { { "amount", 85 }, { "target", 5 }, { "depth", 9 }, { "low", 300 }, { "high", 5000 } } },
    };
    return p;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout TopEclipseProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&ps] (const char* id, const String& name, NormalisableRange<float> r, float def, const String& unit)
    {
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto skew = [] (float lo, float hi, float centre) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; };
    F ("amount",  "Espacio",              { 0.0f, 100.0f, 0.1f }, 80.0f, "%");
    F ("target",  "Claridad",             { 0.0f, 12.0f, 0.1f }, 4.0f, "dB");
    F ("depth",   U ("Profundidad m\xc3\xa1x"), { 0.0f, 24.0f, 0.1f }, 9.0f, "dB");
    F ("attack",  "Ataque",               skew (1.0f, 50.0f, 10.0f), 8.0f, "ms");
    F ("release", U ("Liberaci\xc3\xb3n"), skew (20.0f, 800.0f, 160.0f), 150.0f, "ms");
    F ("low",     "Desde",                skew (20.0f, 1000.0f, 120.0f), 90.0f, "Hz");
    F ("high",    "Hasta",                skew (1000.0f, 20000.0f, 6000.0f), 10000.0f, "Hz");
    F ("sides",   "Lados",                { 0.0f, 100.0f, 0.1f }, 35.0f, "%");
    F ("smooth",  "Suavidad",             { 0.0f, 100.0f, 0.1f }, 50.0f, "%");
    F ("sens",    "Sensibilidad",         { -70.0f, -20.0f, 0.1f }, -50.0f, "dB");
    F ("out",     "Salida",               { -12.0f, 12.0f, 0.01f }, 0.0f, "dB");
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "power", 1 }, "Encendido", true));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "delta", 1 }, U ("Escuchar lo que se quita"), false));
    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "genre", 1 }, U ("G\xc3\xa9nero"), ecl::genreNames(), 0));
    return { ps.begin(), ps.end() };
}

TopEclipseProcessor::TopEclipseProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                        .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "TopEclipse", createLayout())
{
    engine.prepare (48000.0);
}

TopEclipseProcessor::~TopEclipseProcessor() { pool.removeAllJobs (true, 35000); }

bool TopEclipseProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet(), in = l.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in != out) return false;
    if (l.inputBuses.size() > 1)
    {
        const auto sc = l.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo()) return false;
    }
    return true;
}

void TopEclipseProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    engine.prepare (sampleRate);
    setLatencySamples (engine.latency());
    outGain.reset (sampleRate, 0.05);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p ("out")));
}

ecl::Params TopEclipseProcessor::params() const
{
    ecl::Params q;
    q.amount = p ("amount") * 0.01f; q.target = p ("target"); q.depth = p ("depth");
    q.attackMs = p ("attack"); q.releaseMs = p ("release");
    q.lowHz = p ("low"); q.highHz = p ("high");
    q.sides = p ("sides") * 0.01f; q.smooth = p ("smooth") * 0.01f; q.sensDb = p ("sens");
    q.power = p ("power") > 0.5f; q.delta = p ("delta") > 0.5f;
    return q;
}

void TopEclipseProcessor::run (juce::AudioBuffer<float>& buffer, bool bypassed)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    auto main = getBusBuffer (buffer, true, 0);
    const int numCh = juce::jmin (2, main.getNumChannels());
    if (numCh == 0 || n == 0) return;

    const float* scL = nullptr; const float* scR = nullptr;
    if (getBusCount (true) > 1)
        if (auto* bus = getBus (true, 1); bus != nullptr && bus->isEnabled() && bus->getNumberOfChannels() > 0)
        {
            auto sc = getBusBuffer (buffer, true, 1);
            if (sc.getNumChannels() > 0)
            {
                scL = sc.getReadPointer (0);
                scR = sc.getNumChannels() > 1 ? sc.getReadPointer (1) : nullptr;
                float pk = 0.0f;
                for (int c = 0; c < sc.getNumChannels(); ++c) pk = std::max (pk, sc.getMagnitude (c, 0, n));
                if (pk > 1.0e-5f) scSeen.store ((int) (sr * 3.0));
                else scSeen.store (std::max (0, scSeen.load() - n));
            }
        }
    if (scL == nullptr) scSeen.store (0);

    float ip = 0.0f;
    for (int c = 0; c < numCh; ++c) ip = std::max (ip, main.getMagnitude (c, 0, n));
    inDb.store (juce::Decibels::gainToDecibels (ip, -90.0f));

    auto q = params();
    if (bypassed) { q.power = false; q.delta = false; }
    engine.process (main.getWritePointer (0), numCh > 1 ? main.getWritePointer (1) : nullptr, scL, scR, n, q);

    outGain.setTargetValue (bypassed ? 1.0f : juce::Decibels::decibelsToGain (p ("out")));
    if (outGain.isSmoothing() || std::abs (outGain.getTargetValue() - 1.0f) > 1.0e-6f)
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = outGain.getNextValue();
            for (int c = 0; c < numCh; ++c) main.getWritePointer (c)[i] *= g;
        }
    }
    float op = 0.0f;
    for (int c = 0; c < numCh; ++c) op = std::max (op, main.getMagnitude (c, 0, n));
    outDb.store (juce::Decibels::gainToDecibels (op, -90.0f));
    // canales extra de salida (si los hubiera): en silencio
    for (int c = numCh; c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);
}

void TopEclipseProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { run (buffer, false); }
void TopEclipseProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { run (buffer, true); }

//==============================================================================
// COPILOTO IA
ecl::Advice TopEclipseProcessor::localAdvice() const
{
    return ecl::advise (ecl::Snapshot::from (engine), genre(), sidechainActive());
}

void TopEclipseProcessor::applySettings (const std::map<juce::String, float>& s)
{
    for (auto& [id, v] : s)
        if (auto* rp = apvts.getParameter (id))
        {
            if (id == "power" || id == "delta" || id == "genre") continue;
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->convertTo0to1 (ecl::clampSetting (id, v)));
            rp->endChangeGesture();
        }
}

static juce::File settingsFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Top Vocal Chain").getChildFile ("TopEclipse.settings");
}

juce::String TopEclipseProcessor::loadApiKey()
{
    if (auto xml = juce::XmlDocument::parse (settingsFile())) return xml->getStringAttribute ("apiKey");
    return {};
}

void TopEclipseProcessor::saveApiKey (const juce::String& key)
{
    auto f = settingsFile();
    f.getParentDirectory().createDirectory();
    juce::XmlElement x ("TopEclipseSettings");
    x.setAttribute ("apiKey", key.trim());
    x.writeTo (f);
}

juce::String TopEclipseProcessor::buildClaudeRequest (const ecl::Advice& a)
{
    const auto s = ecl::Snapshot::from (engine);
    juce::DynamicObject::Ptr cur = new juce::DynamicObject();
    for (auto* id : { "amount", "target", "depth", "attack", "release", "low", "high", "sides", "smooth", "sens", "out" })
        cur->setProperty (id, p (id));

    String info;
    info << U ("G\xc3\xa9nero: ") << ecl::genreNames()[genre()] << "\n";
    info << "Segundos de voz analizados: " << String (s.voiceSec, 1) << U ("; s\xc3\xadlabas por segundo: ") << String (s.onsetsPerSec, 1) << "\n";
    info << "Indice de claridad de la voz (0-100) sin el plugin: " << String (s.clarBefore, 0) << "; con el plugin: " << String (s.clarAfter, 0) << "\n";
    info << "Zonas donde el beat tapa la voz (frecuencia, instrumento probable, % del tiempo que se canta, dB que falta):\n";
    for (auto& z : a.zones)
        info << "- " << ecl::hzWords (z.hz) << ", " << z.who << ", " << String (z.pct, 0) << " %, " << String (z.deficit, 1) << " dB\n";
    if (a.zones.empty()) info << "- ninguna zona importante\n";
    info << "Voz menos beat por banda (dB, promedio cuando se canta): ";
    for (int b = 0; b < ecl::numBands; b += 3) info << ecl::hzWords (s.centre[(size_t) b]) << "=" << String (s.snr[(size_t) b], 0) << "; ";
    info << "\nAjustes actuales del plugin (JSON): " << juce::JSON::toString (juce::var (cur.get()), true) << "\n";

    const String system = U (
        "Eres un ingeniero de mezcla experto en m\xc3\xbasica latina (reguet\xc3\xb3n, dembow, bachata, trap latino, salsa). "
        "Ayudas a un productor que usa Top Eclipse en la pista del beat: el plugin escucha la voz por sidechain y baja en el beat "
        "solo las frecuencias que tapan la voz, solo mientras se canta. Responde en espa\xc3\xb1ol, muy sencillo, con 3 a 6 consejos cortos "
        "(qu\xc3\xa9 instrumento choca, qu\xc3\xa9 cambiar en el plugin y qu\xc3\xa9 cambiar en la mezcla). "
        "Par\xc3\xa1metros v\xc3\xa1lidos y rangos: amount 0..100 (Espacio, %), target 0..12 (Claridad: dB que la voz debe quedar sobre el beat), "
        "depth 0..24 (corte m\xc3\xa1ximo en dB), attack 1..50 ms, release 20..800 ms, low 20..1000 Hz y high 1000..20000 Hz (rango donde act\xc3\xba" "a), "
        "sides 0..100 (cu\xc3\xa1nto corte reciben los lados del beat), smooth 0..100 (suavidad entre bandas), sens -70..-20 dBFS (nivel m\xc3\xadnimo de voz), out -12..12 dB. "
        "Devuelve SOLO un JSON con esta forma: {\"consejos\": [\"...\"], \"ajustes\": {\"id\": valor}}. En 'ajustes' pon solo lo que conviene cambiar.");

    juce::DynamicObject::Ptr msg = new juce::DynamicObject();
    msg->setProperty ("role", "user");
    msg->setProperty ("content", info + U ("\xc2\xbfQu\xc3\xa9 me recomiendas para que la voz se entienda mejor sobre este beat?"));
    juce::DynamicObject::Ptr body = new juce::DynamicObject();
    body->setProperty ("model", "claude-sonnet-5-5");
    body->setProperty ("max_tokens", 1024);
    body->setProperty ("system", system);
    body->setProperty ("messages", juce::Array<juce::var> { juce::var (msg.get()) });
    return juce::JSON::toString (juce::var (body.get()), true);
}

bool TopEclipseProcessor::parseClaudeReply (const juce::String& body, juce::String& text, std::map<juce::String, float>& settings)
{
    const auto v = juce::JSON::parse (body);
    String reply;
    if (auto* content = v.getProperty ("content", {}).getArray())
        for (auto& block : *content)
            if (block.getProperty ("type", {}).toString() == "text") reply << block.getProperty ("text", {}).toString();
    if (reply.isEmpty())
    {
        const auto err = v.getProperty ("error", {}).getProperty ("message", {}).toString();
        text = err.isNotEmpty() ? "Error de la API: " + err : String (U ("Respuesta vac\xc3\xad" "a de la API."));
        return false;
    }
    const int a = reply.indexOfChar ('{'), b = reply.lastIndexOfChar ('}');
    const auto j = (a >= 0 && b > a) ? juce::JSON::parse (reply.substring (a, b + 1)) : juce::var();
    juce::StringArray tips;
    if (auto* arr = j.getProperty ("consejos", {}).getArray())
        for (auto& t : *arr) tips.add (t.toString());
    if (auto* obj = j.getProperty ("ajustes", {}).getDynamicObject())
        for (auto& pr : obj->getProperties())
            if (pr.value.isDouble() || pr.value.isInt() || pr.value.isInt64())
                settings[pr.name.toString()] = ecl::clampSetting (pr.name.toString(), (float) (double) pr.value);
    text = tips.isEmpty() ? reply.trim() : "- " + tips.joinIntoString ("\n- ");
    return true;
}

void TopEclipseProcessor::askClaude()
{
    if (askState.load() == AskState::running) return;
    const auto key = loadApiKey();
    if (key.isEmpty())
    {
        const juce::ScopedLock sl (claudeLock);
        claudeText = U ("Falta tu clave de API. Pulsa Clave API y pega la clave que creaste en console.anthropic.com.");
        claudeSettings.clear();
        askState.store (AskState::error);
        return;
    }
    const auto request = buildClaudeRequest (localAdvice());
    askState.store (AskState::running);
    pool.addJob ([this, key, request]
    {
        int status = 0;
        const String headers = "x-api-key: " + key + "\r\nanthropic-version: 2023-06-01\r\ncontent-type: application/json";
        auto url = juce::URL ("https://api.anthropic.com/v1/messages").withPOSTData (request);
        auto stream = url.createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData)
                                                 .withExtraHeaders (headers)
                                                 .withConnectionTimeoutMs (30000)
                                                 .withStatusCode (&status));
        String text; std::map<juce::String, float> settings;
        bool ok = false;
        if (stream == nullptr) text = U ("No se pudo conectar con Claude. Revisa tu internet.");
        else
        {
            ok = parseClaudeReply (stream->readEntireStreamAsString(), text, settings);
            if (status == 401) { ok = false; text = U ("La clave de API no es v\xc3\xa1lida. Pulsa Clave API y vuelve a pegarla."); }
        }
        const juce::ScopedLock sl (claudeLock);
        claudeText = text; claudeSettings = settings;
        askState.store (ok ? AskState::done : AskState::error);
    });
}

juce::String TopEclipseProcessor::getClaudeText() { const juce::ScopedLock sl (claudeLock); return claudeText; }
std::map<juce::String, float> TopEclipseProcessor::getClaudeSettings() { const juce::ScopedLock sl (claudeLock); return claudeSettings; }

//==============================================================================
int TopEclipseProcessor::getNumPrograms() { return (int) presets().size(); }

const juce::String TopEclipseProcessor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, (int) presets().size()) ? U (presets()[(size_t) i].name) : String();
}

void TopEclipseProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size())) return;
    currentProgram = index;
    const auto& pr = presets()[(size_t) index];
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            const auto id = rp->getParameterID();
            if (id == "power" || id == "delta") continue;
            float v = rp->convertFrom0to1 (rp->getDefaultValue());
            if (id == "genre") v = (float) pr.genre;
            for (auto& [k, val] : pr.v) if (id == k) v = val;
            rp->setValueNotifyingHost (rp->convertTo0to1 (v));
        }
}

void TopEclipseProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void TopEclipseProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0));
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* TopEclipseProcessor::createEditor() { return new TopEclipseEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopEclipseProcessor(); }
