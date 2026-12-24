#include "QuasarProcessor.h"
#include "QuasarEditor.h"

namespace qz
{
#define QZ_PARAMS(X) \
    X(in_gain) X(out_gain) X(mix) X(bypass) X(direct) X(safety) \
    X(tune_on) X(tune_key) X(tune_scale) X(tune_custom) X(tune_mask) X(tune_speed) X(tune_amount) X(tune_human) X(tune_flex) X(tune_vibrato) X(tune_formant) \
    X(har_on) X(har_level) X(har_a_int) X(har_a_lvl) X(har_a_pan) X(har_b_int) X(har_b_lvl) X(har_b_pan) X(har_spread) X(dbl_mix) X(dbl_width) \
    X(pre_on) X(pre_color) X(pre_drive) X(pre_body) X(pre_bright) \
    X(eq_on) X(eq_hp) X(eq_lp) X(eq1_f) X(eq1_g) X(eq2_f) X(eq2_g) X(eq2_q) X(eq3_f) X(eq3_g) X(eq3_q) X(eq4_f) X(eq4_g) X(eq4_q) X(eq5_f) X(eq5_g) \
    X(gate) X(comp_on) X(comp_char) X(comp_amt) X(comp_color) X(ds_amt) X(ds_freq) X(tape) \
    X(air_on) X(air_silk) X(air_shine) X(air_freq) \
    X(fx_on) X(fx_mix) X(fx1_type) X(fx1_amt) X(fx2_type) X(fx2_amt) X(fx3_type) X(fx3_amt) \
    X(sp_on) X(rev_room) X(rev_amt) X(rev_len) X(rev_tone) X(dly_amt) X(dly_div) X(dly_fb) X(dly_ping) X(duck) X(sp_width)

struct Processor::Raw
{
#define QZ_DECL(id) std::atomic<float>* id = nullptr;
    QZ_PARAMS (QZ_DECL)
#undef QZ_DECL
};

juce::AudioProcessorValueTreeState::ParameterLayout Processor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&l] (std::unique_ptr<RangedAudioParameter> p) { l.add (std::move (p)); };
    auto flt = [&] (const char* id, const char* name, float lo, float hi, float def, const char* unit, float centre = 0.0f, float step = 0.1f)
    {
        NormalisableRange<float> r (lo, hi, step);
        if (centre > lo && centre < hi) r.setSkewForCentre (centre);
        add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), r, def,
                                                    AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto pct = [&] (const char* id, const char* name, float def) { flt (id, name, 0.0f, 100.0f, def, "%"); };
    auto onOff = [&] (const char* id, const char* name, bool def) { add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, String::fromUTF8 (name), def)); };
    auto choice = [&] (const char* id, const char* name, const StringArray& c, int def) { add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, String::fromUTF8 (name), c, def)); };

    flt ("in_gain", "Entrada", -24.0f, 24.0f, 0.0f, "dB");
    flt ("out_gain", "Salida", -24.0f, 24.0f, 0.0f, "dB");
    pct ("mix", "Mezcla", 100.0f);
    onOff ("bypass", "Apagado", false);
    onOff ("direct", "Modo directo (grabar)", false);
    onOff ("safety", "Protecci\xc3\xb3n de salida", true);

    onOff ("tune_on", "Afinaci\xc3\xb3n", true);
    choice ("tune_key", "Tonalidad", keyNames(), 0);
    choice ("tune_scale", "Escala", scaleNames(), 0);
    onOff ("tune_custom", "Notas a mano", false);
    add (std::make_unique<AudioParameterInt> (ParameterID { "tune_mask", 1 }, "Notas", 0, 4095, maskFor (0, 0)));
    flt ("tune_speed", "Velocidad", 0.0f, 200.0f, 25.0f, "ms", 35.0f);
    pct ("tune_amount", "Cantidad", 100.0f);
    pct ("tune_human", "Humano", 20.0f);
    pct ("tune_flex", "Margen", 0.0f);
    pct ("tune_vibrato", "Vibrato", 0.0f);
    flt ("tune_formant", "Formante", -7.0f, 7.0f, 0.0f, "st");

    onOff ("har_on", "Coros", false);
    pct ("har_level", "Nivel de coros", 75.0f);
    choice ("har_a_int", "Voz A intervalo", intervalNames(), 1);
    pct ("har_a_lvl", "Voz A nivel", 70.0f);
    flt ("har_a_pan", "Voz A paneo", -100.0f, 100.0f, -45.0f, "", 0.0f, 1.0f);
    choice ("har_b_int", "Voz B intervalo", intervalNames(), 5);
    pct ("har_b_lvl", "Voz B nivel", 55.0f);
    flt ("har_b_pan", "Voz B paneo", -100.0f, 100.0f, 45.0f, "", 0.0f, 1.0f);
    pct ("har_spread", "Humanizar coros", 40.0f);
    pct ("dbl_mix", "Doble", 0.0f);
    pct ("dbl_width", "Doble ancho", 100.0f);

    onOff ("pre_on", "Previo", true);
    choice ("pre_color", "Color del previo", colourNames(), 1);
    pct ("pre_drive", "Empuje", 20.0f);
    flt ("pre_body", "Cuerpo", -12.0f, 12.0f, 0.0f, "dB");
    flt ("pre_bright", "Brillo del previo", -12.0f, 12.0f, 0.0f, "dB");

    onOff ("eq_on", "Tono (EQ)", true);
    flt ("eq_hp", "Corte de graves", 20.0f, 400.0f, 80.0f, "Hz", 100.0f, 1.0f);
    flt ("eq_lp", "Corte de agudos", 3000.0f, 20000.0f, 20000.0f, "Hz", 9000.0f, 1.0f);
    flt ("eq1_f", "Graves frecuencia", 60.0f, 300.0f, 110.0f, "Hz", 130.0f, 1.0f);
    flt ("eq1_g", "Graves", -15.0f, 15.0f, 0.0f, "dB");
    flt ("eq2_f", "Cuerpo frecuencia", 150.0f, 900.0f, 320.0f, "Hz", 350.0f, 1.0f);
    flt ("eq2_g", "Cuerpo", -15.0f, 15.0f, 0.0f, "dB");
    flt ("eq2_q", "Cuerpo ancho", 0.3f, 8.0f, 1.0f, "", 1.2f, 0.01f);
    flt ("eq3_f", "Medios frecuencia", 500.0f, 4000.0f, 1200.0f, "Hz", 1400.0f, 1.0f);
    flt ("eq3_g", "Medios", -15.0f, 15.0f, 0.0f, "dB");
    flt ("eq3_q", "Medios ancho", 0.3f, 8.0f, 0.9f, "", 1.2f, 0.01f);
    flt ("eq4_f", "Presencia frecuencia", 1500.0f, 9000.0f, 4200.0f, "Hz", 3800.0f, 1.0f);
    flt ("eq4_g", "Presencia", -15.0f, 15.0f, 0.0f, "dB");
    flt ("eq4_q", "Presencia ancho", 0.3f, 8.0f, 0.9f, "", 1.2f, 0.01f);
    flt ("eq5_f", "Brillo frecuencia", 5000.0f, 18000.0f, 10500.0f, "Hz", 9500.0f, 1.0f);
    flt ("eq5_g", "Brillo", -15.0f, 15.0f, 0.0f, "dB");

    flt ("gate", "Puerta", -80.0f, -20.0f, -80.0f, "dB");
    onOff ("comp_on", "Compresor", true);
    choice ("comp_char", "Car\xc3\xa1""cter del compresor", compNames(), 0);
    pct ("comp_amt", "Compresi\xc3\xb3n", 45.0f);
    pct ("comp_color", "Color del compresor", 50.0f);
    pct ("ds_amt", "De-esser", 30.0f);
    flt ("ds_freq", "De-esser frecuencia", 4000.0f, 14000.0f, 8000.0f, "Hz", 7500.0f, 1.0f);
    pct ("tape", "Cinta", 0.0f);

    onOff ("air_on", "Aire", true);
    pct ("air_silk", "Seda", 20.0f);
    flt ("air_shine", "Destello", 0.0f, 10.0f, 1.0f, "dB");
    flt ("air_freq", "Altura del aire", 5000.0f, 18000.0f, 11000.0f, "Hz", 10000.0f, 1.0f);

    onOff ("fx_on", "Efectos", true);
    pct ("fx_mix", "Cantidad de efectos", 100.0f);
    choice ("fx1_type", "Efecto 1", fxNames(), 0); pct ("fx1_amt", "Efecto 1 cantidad", 50.0f);
    choice ("fx2_type", "Efecto 2", fxNames(), 0); pct ("fx2_amt", "Efecto 2 cantidad", 50.0f);
    choice ("fx3_type", "Efecto 3", fxNames(), 0); pct ("fx3_amt", "Efecto 3 cantidad", 50.0f);

    onOff ("sp_on", "Espacio", true);
    choice ("rev_room", "Sala", roomNames(), 0);
    pct ("rev_amt", "Reverb", 15.0f);
    pct ("rev_len", "Largo de la cola", 50.0f);
    pct ("rev_tone", "Color de la cola", 50.0f);
    pct ("dly_amt", "Eco", 0.0f);
    choice ("dly_div", "Tiempo del eco", divNames(), 4);
    pct ("dly_fb", "Repeticiones", 30.0f);
    onOff ("dly_ping", "Eco ida y vuelta", false);
    pct ("duck", "Agacharse al cantar", 40.0f);
    pct ("sp_width", "Ancho del espacio", 100.0f);
    return l;
}

Processor::Processor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TOPQUASAR", createLayout()),
      factory (buildPresets()),
      raw (std::make_unique<Raw>())
{
#define QZ_GET(id) raw->id = apvts.getRawParameterValue (#id); jassert (raw->id != nullptr);
    QZ_PARAMS (QZ_GET)
#undef QZ_GET
    startTimerHz (10);
}

Processor::~Processor() { stopTimer(); }

float Processor::value (const char* id) const
{
    if (auto* p = apvts.getRawParameterValue (id)) return p->load();
    return 0.0f;
}

void Processor::setValue (const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

Params Processor::readParams() const noexcept
{
    const auto& r = *raw;
    auto f = [] (const std::atomic<float>* a) { return a->load (std::memory_order_relaxed); };
    auto b = [&] (const std::atomic<float>* a) { return f (a) > 0.5f; };
    auto i = [&] (const std::atomic<float>* a) { return juce::roundToInt (f (a)); };
    auto pc = [&] (const std::atomic<float>* a) { return f (a) * 0.01f; };

    Params p;
    p.inGain = f (r.in_gain); p.outGain = f (r.out_gain); p.mix = pc (r.mix);
    p.bypass = b (r.bypass); p.direct = b (r.direct); p.safety = b (r.safety);

    p.tuneOn = b (r.tune_on);
    const int key = i (r.tune_key), scale = i (r.tune_scale);
    p.tune.mask = b (r.tune_custom) ? i (r.tune_mask) : maskFor (key, scale);
    p.tune.harmonyMask = harmonyMaskFor (key, scale);
    p.tune.speedMs = f (r.tune_speed); p.tune.amount = pc (r.tune_amount); p.tune.human = pc (r.tune_human);
    p.tune.flex = pc (r.tune_flex); p.tune.vibrato = pc (r.tune_vibrato); p.tune.formant = f (r.tune_formant);
    p.tune.harmonyOn = b (r.har_on); p.tune.harmonyLevel = pc (r.har_level); p.tune.spread = pc (r.har_spread);
    p.tune.voice[0] = { i (r.har_a_int), pc (r.har_a_lvl), pc (r.har_a_pan) };
    p.tune.voice[1] = { i (r.har_b_int), pc (r.har_b_lvl), pc (r.har_b_pan) };
    p.tune.dblMix = pc (r.dbl_mix); p.tune.dblWidth = pc (r.dbl_width);

    p.preOn = b (r.pre_on); p.colour = i (r.pre_color); p.drive = pc (r.pre_drive); p.body = f (r.pre_body); p.bright = f (r.pre_bright);

    p.eqOn = b (r.eq_on); p.hp = f (r.eq_hp); p.lp = f (r.eq_lp);
    p.eq[0] = { f (r.eq1_f), f (r.eq1_g), 0.7f };
    p.eq[1] = { f (r.eq2_f), f (r.eq2_g), f (r.eq2_q) };
    p.eq[2] = { f (r.eq3_f), f (r.eq3_g), f (r.eq3_q) };
    p.eq[3] = { f (r.eq4_f), f (r.eq4_g), f (r.eq4_q) };
    p.eq[4] = { f (r.eq5_f), f (r.eq5_g), 0.7f };

    p.gate = f (r.gate); p.compOn = b (r.comp_on); p.comp = i (r.comp_char); p.compAmt = pc (r.comp_amt); p.compColour = pc (r.comp_color);
    p.deess = pc (r.ds_amt); p.deessFreq = f (r.ds_freq); p.tape = pc (r.tape);

    p.airOn = b (r.air_on); p.silk = pc (r.air_silk); p.shine = f (r.air_shine); p.airFreq = f (r.air_freq);

    p.fxOn = b (r.fx_on); p.fxMix = pc (r.fx_mix);
    p.fx[0] = { i (r.fx1_type), pc (r.fx1_amt) };
    p.fx[1] = { i (r.fx2_type), pc (r.fx2_amt) };
    p.fx[2] = { i (r.fx3_type), pc (r.fx3_amt) };

    p.spaceOn = b (r.sp_on); p.room = i (r.rev_room); p.revAmt = pc (r.rev_amt); p.revLen = pc (r.rev_len); p.revTone = pc (r.rev_tone);
    p.dlyAmt = pc (r.dly_amt); p.dlyDiv = i (r.dly_div); p.dlyFb = pc (r.dly_fb); p.dlyPing = b (r.dly_ping);
    p.duck = pc (r.duck); p.width = pc (r.sp_width);

    p.bpm = bpm.load();
    return p;
}

bool Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void Processor::prepareToPlay (double sampleRate, int)
{
    prepared.store (false);
    if (! (sampleRate > 1000.0)) sampleRate = 44100.0;     // algunos DAW mandan 0 al escanear
    sr.store (sampleRate);
    chain.prepare (sampleRate);
    setLatencySamples (chain.latency (value ("direct") > 0.5f));
    prepared.store (true);
}

// en el hilo de la interfaz: avisa al DAW cuando cambia la latencia (modo directo)
void Processor::timerCallback()
{
    if (! prepared.load()) return;
    const int l = chain.latency (value ("direct") > 0.5f);
    if (l != getLatencySamples()) setLatencySamples (l);
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numCh = std::min (2, buffer.getNumChannels());
    for (int c = numCh; c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);
    if (n == 0 || numCh == 0 || ! prepared.load()) return;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto t = pos->getBpm())
                bpm.store (juce::jlimit (40.0, 300.0, *t));

    float* L = buffer.getWritePointer (0);
    float* R = numCh > 1 ? buffer.getWritePointer (1) : nullptr;
    const Params p = readParams();
    chain.process (L, R, n, p);
    tap.push (L, R, n);
}

//==============================================================================
void Processor::applyPreset (int index)
{
    if (index < 0 || index >= (int) factory.size()) return;
    static const char* keep[] { "tune_key", "tune_scale", "tune_custom", "tune_mask", "direct", "bypass", "in_gain", "out_gain" };
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            const auto id = rp->getParameterID();
            bool skip = false;
            for (auto* k : keep) skip = skip || id == k;
            if (skip) continue;
            float v = rp->getDefaultValue();
            for (const auto& kv : factory[(size_t) index].values)
                if (id == kv.first) { v = rp->convertTo0to1 (kv.second); break; }
            rp->setValueNotifyingHost (v);
        }
    presetIndex = index;
    presetName = juce::String::fromUTF8 (factory[(size_t) index].name);
}

void Processor::applyFxCombo (int index)
{
    const auto& c = fxCombos();
    if (index < 0 || index >= (int) c.size()) return;
    setValue ("fx_on", 1.0f);
    setValue ("fx_mix", 100.0f);
    for (int k = 0; k < numFxSlots; ++k)
    {
        const juce::String n (k + 1);
        setValue ("fx" + n + "_type", (float) c[(size_t) index].type[k]);
        setValue ("fx" + n + "_amt", (float) c[(size_t) index].amt[k]);
    }
}

juce::File Processor::userFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("AnalogHM").getChildFile ("Top Quasar").getChildFile ("Presets");
}

bool Processor::saveUserPreset (const juce::File& f)
{
    if (auto xml = apvts.copyState().createXml())
    {
        f.getParentDirectory().createDirectory();
        if (xml->writeTo (f)) { presetName = f.getFileNameWithoutExtension(); presetIndex = -1; return true; }
    }
    return false;
}

bool Processor::loadUserPreset (const juce::File& f)
{
    if (auto xml = juce::XmlDocument::parse (f))
        if (xml->hasTagName (apvts.state.getType().toString()))
        {
            restoreParams (juce::ValueTree::fromXml (*xml));
            presetName = f.getFileNameWithoutExtension(); presetIndex = -1;
            return true;
        }
    return false;
}

void Processor::restoreParams (const juce::ValueTree& t)
{
    if (! t.isValid()) return;
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            const auto node = t.getChildWithProperty ("id", rp->getParameterID());
            if (node.isValid())
                rp->setValueNotifyingHost (rp->convertTo0to1 ((float) node.getProperty ("value")));
        }
}

void Processor::switchSlot (int newSlot)
{
    newSlot = juce::jlimit (0, 1, newSlot);
    if (newSlot == currentSlot) return;
    slots[currentSlot] = apvts.copyState();
    currentSlot = newSlot;
    if (slots[currentSlot].isValid()) restoreParams (slots[currentSlot]);
}

void Processor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", presetName, nullptr);
    state.setProperty ("presetIndex", presetIndex, nullptr);
    state.setProperty ("stage", uiStage.load(), nullptr);
    state.setProperty ("uiScale", uiScale.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType().toString()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            presetName = state.getProperty ("preset", presetName).toString();
            presetIndex = (int) state.getProperty ("presetIndex", presetIndex);
            uiStage.store (juce::jlimit (0, 7, (int) state.getProperty ("stage", 0)));
            uiScale.store (juce::jlimit (0.6f, 2.0f, (float) state.getProperty ("uiScale", 1.0f)));
            apvts.replaceState (state);
        }
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace qz

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new qz::Processor(); }
