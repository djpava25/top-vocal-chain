#include "Top3AProcessor.h"
#include "Presets.h"
#if ! T3A_SIN_VENTANA
 #include "Top3AEditor.h"
#endif
using juce::String;
static String U (const char* t) { return String::fromUTF8 (t); }

juce::AudioProcessorValueTreeState::ParameterLayout Top3AProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps; using Texto = std::function<String (float, int)>;
    auto F = [&ps] (const char* id, const char* name, float lo, float hi, float d, float st, const char* unit, Texto t = {})
    { auto a = AudioParameterFloatAttributes().withLabel (unit); if (t) a = a.withStringFromValueFunction (t); ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, U (name), NormalisableRange<float> (lo, hi, st), d, a)); };
    auto C = [&ps] (const char* id, const char* name, StringArray items, int d, bool autom = true) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, U (name), items, d, AudioParameterChoiceAttributes().withAutomatable (autom))); };
    auto B = [&ps] (const char* id, const char* name, bool d, const char* si, const char* no) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, U (name), d, AudioParameterBoolAttributes().withStringFromValueFunction ([si, no] (bool b, int) { return U (b ? si : no); }))); };
    // los de siempre, con el mismo identificador que en la version 1
    F ("gain", "Ganancia", 0, 10, 4.0f, 0.01f, "", [] (float v, int) { const double db = t3a::gainToDb (t3a::ganLin (v)); return String (v, 1) + (v < 0.02f ? U ("  (cerrada)") : "  (" + String (db >= 0 ? "+" : "") + String (db, 1) + " dB)"); });
    F ("peak", U ("Reducción").toRawUTF8(), 0, 10, 4.0f, 0.01f, "", [] (float v, int) { return String (v, 1); });
    C ("mode", "Modo", { "COMP", "LIMIT" }, 0);
    F ("emph", "Énfasis HF", 0, 10, 0.0f, 0.01f, "", [] (float v, int) { return v < 0.05f ? String ("plano") : "+" + String (t3a::enfasisDb (v), 1) + " dB a 15 kHz"; });
    F ("mix", "Mezcla", 0, 100, 100.0f, 0.1f, "%", [] (float v, int) { return String (roundToInt (v)) + " %"; });
    C ("meter", "Medidor", { "GR", "SALIDA" }, 0);
    B ("power", "Power", true, "ON", "OFF");
    // los nuevos
    F ("schp", "Graves S/C", 0, 300, 0.0f, 1.0f, "", [] (float v, int) { return v < 5.0f ? U ("todo el grave") : "desde " + String (roundToInt (v)) + " Hz"; });
    F ("trim", "Trim", -24, 24, 0.0f, 0.1f, "", [] (float v, int) { return String (v > 0.04f ? "+" : "") + String (std::abs (v) < 0.05f ? 0.0f : v, 1) + " dB"; });
    B ("link", "Enlace estéreo", true, "ESTÉREO", "DUAL");
    C ("cal", "0 VU", calNames(), 3, false);
    return { ps.begin(), ps.end() };
}
const juce::StringArray& Top3AProcessor::calNames() { static const juce::StringArray s { "-28 dBFS", "-24 dBFS", "-20 dBFS", "-18 dBFS", "-16 dBFS", "-14 dBFS", "-12 dBFS" }; return s; }
double Top3AProcessor::calDb (int i) { static const double d[] { -28, -24, -20, -18, -16, -14, -12 }; return d[juce::jlimit (0, 6, i)]; }

Top3AProcessor::Top3AProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Top3A", createLayout()) {}

bool Top3AProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}
void Top3AProcessor::setParam (const String& id, float v, bool gesto)
{
    if (auto* r = apvts.getParameter (id)) { const float n = r->convertTo0to1 (v); if (gesto) r->beginChangeGesture(); r->setValueNotifyingHost (n); if (gesto) r->endChangeGesture(); }
}
t3a::Ajustes Top3AProcessor::ajustes() const
{
    t3a::Ajustes a; a.ganancia = param ("gain"); a.reduccion = param ("peak"); a.enfasis = param ("emph"); a.graves = param ("schp"); a.limita = param ("mode") > 0.5f; a.enlace = param ("link") > 0.5f; a.cal = calDb ((int) std::lround (param ("cal"))); return a;
}

// ============================================================================================ audio
void Top3AProcessor::prepareToPlay (double sr, int block)
{
    if (! (sr > 1000.0)) sr = 44100.0;
    maxBlock = std::max (64, block); factor = sr < 80000 ? 4 : (sr < 160000 ? 2 : 1);      // por dentro siempre va a 176-192 kHz
    using OS = juce::dsp::Oversampling<float>; os = std::make_unique<OS> ((size_t) 2); os->clearOversamplingStages();
    if (factor >= 2) os->addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.06f, -110.0f, 0.06f, -110.0f); if (factor == 4) os->addOversamplingStage (OS::filterHalfBandFIREquiripple, 0.20f, -100.0f, 0.20f, -100.0f); if (factor == 1) os->addDummyOversamplingStage();
    os->setUsingIntegerLatency (true); os->initProcessing ((size_t) maxBlock); os->reset(); latency = (int) std::lround (os->getLatencyInSamples()); setLatencySamples (latency);
    trabajo.assign ((size_t) (maxBlock * factor), t3a::V2 (0.0)); motor.prepara (sr * factor); motor.pon (ajustes(), true); motor.limpia();
    dry.setSize (2, maxBlock); for (auto& d : delay) d.assign ((size_t) std::max (1, latency), 0.0f); delayPos = 0;
    mezcla.reset (sr, 0.05); prendido.reset (sr, 0.03); mezcla.setCurrentAndTargetValue (param ("mix") * 0.01f); prendido.setCurrentAndTargetValue (param ("power") > 0.5f ? 1.0f : 0.0f); trim.prepara (sr, 15); trim.pon (t3a::dbToGain (param ("trim")), true);
    rect = 0; rectA = 1.0 - std::exp (-1.0 / (0.010 * sr)); entra.prepara (sr); sale.prepara (sr); difCoef = 1.0 - std::exp (-1.0 / (3.0 * sr)); difPeso = 0; difLista = false; dormido = false; preparado = true;
}

// copia seca con la misma demora que el camino procesado: MEZCLA y POWER no cambian de tiempo
void Top3AProcessor::seca (const juce::AudioBuffer<float>& b, int chs, int n)
{
    for (int c = 0; c < chs; ++c)
    {
        auto* x = b.getReadPointer (c); auto* d = dry.getWritePointer (c); auto& dl = delay[(size_t) c]; int pos = delayPos;
        for (int i = 0; i < n; ++i) { if (latency > 0) { d[i] = dl[(size_t) pos]; dl[(size_t) pos] = x[i]; if (++pos >= latency) pos = 0; } else d[i] = x[i]; }
    }
    if (latency > 0) delayPos = (delayPos + n) % latency;
}
void Top3AProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    const int tot = b.getNumSamples(), chs = std::min ({ 2, getTotalNumInputChannels(), b.getNumChannels() }); for (int c = chs; c < b.getNumChannels(); ++c) b.clear (c, 0, tot); if (! preparado || tot == 0 || chs == 0) return;
    for (int i = 0; i < tot; i += maxBlock) { const int n = std::min (maxBlock, tot - i); juce::AudioBuffer<float> t (b.getArrayOfWritePointers(), chs, i, n); seca (t, chs, n); for (int c = 0; c < chs; ++c) t.copyFrom (c, 0, dry, c, 0, n); } dormido = true; grDb = 0.0f; vu = 0.0f; luz = 0.0f;
}
void Top3AProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int tot = buffer.getNumSamples(), chs = std::min ({ 2, getTotalNumInputChannels(), buffer.getNumChannels() });
    for (int c = chs; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, tot);
    if (! preparado || tot == 0 || chs == 0) return;
    for (int c = 0; c < chs; ++c) { auto* x = buffer.getWritePointer (c); for (int i = 0; i < tot; ++i) if (! (std::abs (x[i]) < 64.0f)) x[i] = std::isfinite (x[i]) ? juce::jlimit (-64.0f, 64.0f, x[i]) : 0.0f; }      // lo que llegue roto de otro plugin se queda aqui
    float pk = 0; for (int i = 0; i < tot; i += maxBlock) { juce::AudioBuffer<float> t (buffer.getArrayOfWritePointers(), chs, i, std::min (maxBlock, tot - i)); pk = std::max (pk, tramo (t, chs, t.getNumSamples())); }      // por trozos: un bloque mas grande de lo avisado no pide memoria ni corta el sonido
    pico = pk;
}
float Top3AProcessor::tramo (juce::AudioBuffer<float>& buffer, int chs, int n)
{
    seca (buffer, chs, n);

    const bool on = param ("power") > 0.5f; prendido.setTargetValue (on ? 1.0f : 0.0f); mezcla.setTargetValue (param ("mix") * 0.01f); trim.pon (t3a::dbToGain (param ("trim")));
    if (! on && ! prendido.isSmoothing())
    {   // apagado del todo: solo pasa la senal seca y no gasta procesador
        for (int c = 0; c < chs; ++c) buffer.copyFrom (c, 0, dry, c, 0, n); mezcla.skip (n); dormido = true; grDb = 0.0f; vu = 0.0f; luz = 0.0f; return buffer.getMagnitude (0, n);
    }
    if (dormido) { dormido = false; os->reset(); motor.limpia(); motor.pon (ajustes(), true); trim.v = trim.to; } else motor.pon (ajustes());

    if (const auto a = ajustes(); ! (a == medido) || trimMedido != param ("trim")) { medido = a; trimMedido = param ("trim"); difA = difB = difPeso = 0; }

    bool mal = false; const double kv = t3a::kVU / t3a::dbToGain (calDb ((int) std::lround (param ("cal"))));
    {
        juce::dsp::AudioBlock<float> blk (buffer.getArrayOfWritePointers(), (size_t) chs, (size_t) n); auto up = os->processSamplesUp (blk);
        float* p0 = up.getChannelPointer (0); float* p1 = chs > 1 ? up.getChannelPointer (1) : p0; const int N = (int) up.getNumSamples(); auto* w = trabajo.data();
        for (int k = 0; k < N; ++k) w[k] = t3a::V2 ((double) p0[k], (double) p1[k]);
        motor.procesa (w, N);
        for (int k = 0; k < N; ++k) { double a = w[k].l(), c = w[k].r(); if (! std::isfinite (a + c)) { a = c = 0; mal = true; } p0[k] = (float) a; if (chs > 1) p1[k] = (float) c; }
        os->processSamplesDown (blk);
    }
    if (mal) { motor.limpia(); os->reset(); }

    float* y0 = buffer.getWritePointer (0); float* y1 = chs > 1 ? buffer.getWritePointer (1) : nullptr; const float* d0 = dry.getReadPointer (0); const float* d1 = dry.getReadPointer (chs > 1 ? 1 : 0); float pk = 0;
    for (int i = 0; i < n; ++i)
    {
        const t3a::V2 d ((double) d0[i], (double) d1[i]), a ((double) y0[i], (double) (y1 != nullptr ? y1[i] : y0[i])), h = a * t3a::V2 (trim.paso()); rect += (0.5 * (std::abs (a.l()) + std::abs (a.r())) - rect) * rectA;
        const double ed = entra.energia (d), eh = sale.energia (h); const bool suena = ed > 2.0e-6; entra.suma (ed, suena); if (suena) { difA += (ed - difA) * difCoef; difB += (eh - difB) * difCoef; difPeso += (1.0 - difPeso) * difCoef; }      // -57 LUFS
        const double m = mezcla.getNextValue(), p = prendido.getNextValue(); const t3a::V2 z = d + (d + (h - d) * t3a::V2 (m) - d) * t3a::V2 (p); y0[i] = (float) z.l(); if (y1 != nullptr) y1[i] = (float) z.r(); pk = std::max (pk, (float) vabs (z).top());
    }
    entra.publica(); difLista = difPeso > 0.35; difDb = (float) (10.0 * std::log10 (std::max (1.0e-12, difA) / std::max (1.0e-12, difB)));      // lista con 1.3 s de musica
    const auto r = motor.reduccionDb(), b = motor.luz(); grDb = (float) (0.5 * (r.l() + r.r())); luz = (float) b.top(); vu = (float) (rect * kv * 1.5707963 / t3a::kVU); return pk;
}

// ============================================================================================ calibre y compensacion
int Top3AProcessor::calibreIdeal() const
{
    const float l = entra.lufs.load(); if (l < -60.0f) return -1; int mejor = 0; for (int k = 1; k < calNames().size(); ++k) if (std::abs (calDb (k) - l) < std::abs (calDb (mejor) - l)) mejor = k; return mejor;
}
Top3AProcessor::Compensa Top3AProcessor::compensa (float& db)
{
    db = 0; if (! difLista.load()) return Compensa::sinSenal; db = difDb.load(); if (std::abs (db) < 0.15f) return Compensa::igual; if (std::abs (db) > 60.0f) return Compensa::sinSenal;
    recuerda(); const double quiere = t3a::ganLin (param ("gain")) * t3a::dbToGain (db), k = t3a::ganPerilla (quiere); const float puesto = (float) t3a::clampd (k, 0.3, 10.0), falta = (float) t3a::gainToDb (quiere / t3a::ganLin (puesto));
    difLista = false; setParam ("gain", puesto); if (std::abs (falta) > 0.05f) setParam ("trim", juce::jlimit (-24.0f, 24.0f, param ("trim") + falta)); return Compensa::hecho;
}

// ============================================================================================ A/B y deshacer
void Top3AProcessor::aplica (const juce::ValueTree& t)
{
    for (const auto& c : t) { const auto id = c.getProperty ("id").toString(); if (! c.hasProperty ("value") || id == "power" || id == "meter") continue; if (auto* p = apvts.getParameter (id)) { const float n = p->convertTo0to1 ((float) (double) c.getProperty ("value")); if (std::abs (n - p->getValue()) > 1.0e-7f) p->setValueNotifyingHost (n); } }
}
bool Top3AProcessor::iguales (const juce::ValueTree& a, const juce::ValueTree& b)
{
    for (const auto& c : a) { const auto id = c.getProperty ("id"); if (id.toString() == "power" || id.toString() == "meter") continue; const auto o = b.getChildWithProperty ("id", id); if (! o.isValid() || std::abs ((double) o.getProperty ("value") - (double) c.getProperty ("value")) > 1.0e-6) return false; } return true;
}
void Top3AProcessor::eligeAB (bool b) { if (b == enB) return; auto ahora = foto(); if (otro.isValid()) aplica (otro); otro = ahora; enB = b; }
void Top3AProcessor::copiaAB() { otro = foto(); }
void Top3AProcessor::recuerda() { if (! atras.empty() && iguales (atras.back().t, foto())) return; atras.push_back ({ foto(), presetActual }); if (atras.size() > 80) atras.erase (atras.begin()); adelante.clear(); }
void Top3AProcessor::olvidaSiIgual() { if (! atras.empty() && iguales (atras.back().t, foto())) atras.pop_back(); }
void Top3AProcessor::deshace (bool rehacer)
{
    auto& de = rehacer ? adelante : atras; auto& a = rehacer ? atras : adelante; if (de.empty()) return; const Foto f = de.back(); de.pop_back(); a.push_back ({ foto(), presetActual }); aplica (f.t); presetActual = f.nombre;
}

// ============================================================================================ presets
juce::File Top3AProcessor::carpetaPresets() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("AnalogHM").getChildFile ("Top 3A").getChildFile ("Presets"); }
std::vector<Top3AProcessor::Entrada> Top3AProcessor::listaPresets() const
{
    std::vector<Entrada> v; for (const char* g : { "GENERAL", "VOZ", "BAJO", "INSTRUMENTOS", "BATERÍA" }) { int k = 0; for (auto& p : t3a::presetsFabrica()) { if (U (p.grupo) == U (g)) v.push_back ({ U (p.nombre), U (g), {}, k }); ++k; } }
    auto fs = carpetaPresets().findChildFiles (juce::File::findFiles, false, "*.hm3a"); fs.sort(); for (auto& f : fs) v.push_back ({ f.getFileNameWithoutExtension(), U ("MIS PRESETS"), f, -1 }); return v;
}
bool Top3AProcessor::carga (const Entrada& e)
{
    recuerda();
    if (e.fabrica >= 0)
    {   // los de fabrica estan hechos para una pista igual de fuerte que el calibre: si la que suena es otra, se mueve el calibre y, lo que falte, REDUCCION
        setCurrentProgram (e.fabrica); const float l = entra.lufs.load(), antes = l - (float) calDb ((int) std::lround (param ("cal"))); if (l < -60.0f) return false; setParam ("cal", (float) calibreIdeal(), false); const float d = l - (float) calDb ((int) std::lround (param ("cal")));
        const double lin = t3a::redLin (param ("peak")) * t3a::dbToGain (-d); setParam ("peak", (float) juce::jlimit (0.3, 10.0, 10.0 * std::log (1.0 + std::min (1.0, lin) * 3.68) / std::log (4.68)), false); return std::abs (antes) > 1.5f;
    }
    if (auto xml = juce::parseXML (e.archivo)) { auto t = juce::ValueTree::fromXml (*xml); if (t.hasType (apvts.state.getType())) { aplica (t); presetActual = e.nombre; } }
    return false;
}
bool Top3AProcessor::guarda (const String& nombre)
{
    const auto limpio = juce::File::createLegalFileName (nombre.trim()); if (limpio.isEmpty()) return false; carpetaPresets().createDirectory(); auto t = foto(); t.setProperty ("version", 2, nullptr);
    if (auto xml = t.createXml()) if (xml->writeTo (carpetaPresets().getChildFile (limpio + ".hm3a"))) { presetActual = limpio; return true; } return false;
}
int Top3AProcessor::getNumPrograms() { return (int) t3a::presetsFabrica().size(); }
const String Top3AProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? U (t3a::presetsFabrica()[(size_t) i].nombre) : String(); }
void Top3AProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return; programa = i; const auto& p = t3a::presetsFabrica()[(size_t) i]; presetActual = U (p.nombre);
    for (const char* id : { "gain", "peak", "mode", "emph", "mix", "schp", "trim", "link" })      // calibre, medidor y encendido no son del preset
    { float v = 0; bool esta = false; for (auto& [k, x] : p.v) if (std::strcmp (k, id) == 0) { v = x; esta = true; } if (auto* r = apvts.getParameter (id)) r->setValueNotifyingHost (esta ? r->convertTo0to1 (v) : r->getDefaultValue()); }
}

// ============================================================================================ guardar y abrir
void Top3AProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = foto(); st.setProperty ("version", 2, nullptr); st.setProperty ("program", programa, nullptr); st.setProperty ("preset", presetActual, nullptr); st.setProperty ("uiScale", (double) uiScale.load(), nullptr); st.setProperty ("enB", enB, nullptr);
    if (otro.isValid()) { juce::ValueTree o ("OTRO"); o.appendChild (otro.createCopy(), nullptr); st.appendChild (o, nullptr); }
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
// Proyectos de la version 1: el calibre de entonces era 0 VU en -20, y la celula nueva muerde casi 4 dB antes con la
// misma perilla. Se corrige REDUCCION para que la pista siga comprimiendo lo mismo que cuando se mezclo.
juce::ValueTree Top3AProcessor::deV1 (juce::ValueTree t)
{
    auto pon = [&t] (const char* id, double v) { auto c = t.getChildWithProperty ("id", id); if (! c.isValid()) { c = juce::ValueTree ("PARAM"); c.setProperty ("id", id, nullptr); t.appendChild (c, nullptr); } c.setProperty ("value", v, nullptr); };
    if (auto c = t.getChildWithProperty ("id", "peak"); c.isValid()) { const double lin = t3a::redLin ((double) c.getProperty ("value")) * t3a::dbToGain (-3.8); c.setProperty ("value", 10.0 * std::log (1.0 + lin * 3.68) / std::log (4.68), nullptr); }
    pon ("cal", 2); pon ("schp", 0); pon ("trim", 0); pon ("link", 1); t.setProperty ("version", 2, nullptr); return t;
}
void Top3AProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return; if ((int) t.getProperty ("version", 1) < 2) t = deV1 (t);
        programa = juce::jlimit (0, getNumPrograms() - 1, (int) t.getProperty ("program", 0)); presetActual = t.getProperty ("preset", getProgramName (programa)).toString(); uiScale = (float) (double) t.getProperty ("uiScale", 0.0); enB = (bool) t.getProperty ("enB", false);
        if (auto o = t.getChildWithName ("OTRO"); o.isValid()) { otro = o.getChild (0).createCopy(); t.removeChild (o, nullptr); } else otro = {};
        apvts.replaceState (t); atras.clear(); adelante.clear();
        for (auto* x : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (x)) { const float n = r->convertTo0to1 (apvts.getRawParameterValue (r->paramID)->load()); if (n != r->getValue()) r->setValueNotifyingHost (n); }      // las palancas guardan 0.6 o 1 segun el anfitrion: se dejan en su sitio
    }
}

#if T3A_SIN_VENTANA
juce::AudioProcessorEditor* Top3AProcessor::createEditor() { return new juce::GenericAudioProcessorEditor (*this); }
#else
juce::AudioProcessorEditor* Top3AProcessor::createEditor() { return new Top3AEditor (*this); }
#endif
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Top3AProcessor(); }
