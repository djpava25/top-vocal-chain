#include "TopFinalRackProcessor.h"
#include "Presets.h"
#if ! TFR_SIN_VENTANA
 #include "TopFinalRackEditor.h"
#endif

namespace
{
    using juce::String;
    String U (const char* s) { return String::fromUTF8 (s); }
    String U (const std::string& s) { return String::fromUTF8 (s.c_str()); }
    String dbText (float v) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; }
    bool esDeEspacio (const String& id) { return id.length() > 3 && id[0] == 's' && id[2] == '_'; }
    int espacioDe (const String& id) { return (int) id[1] - (int) '1'; }
}

// ============================================================================================ controles de los espacios
ParamEspacio::ParamEspacio (TopFinalRackProcessor& p, int e, int c)
    : juce::RangedAudioParameter (juce::ParameterID { TopFinalRackProcessor::idCtl (e, c), 1 }, "Espacio " + String (e + 1) + " control " + String (c + 1)), espacio (e), control (c), proc (p) {}
const tfr::Control& ParamEspacio::ficha() const { return tfr::ficha (proc.tipo (espacio)).c[(size_t) control]; }
float ParamEspacio::getDefaultValue() const { const auto& c = ficha(); return c.forma == tfr::Control::nada ? 0.0f : (float) c.inicial(); }
String ParamEspacio::getName (int max) const
{
    const auto& c = ficha(); String s = String (espacio + 1) + " ";
    s << (c.forma == tfr::Control::nada ? U ("(libre) ") + String (control + 1) : U (tfr::ficha (proc.tipo (espacio)).nombre) + " " + U (c.nombre)); return s.substring (0, max);
}
String ParamEspacio::getText (float x, int) const { const auto& c = ficha(); return c.forma == tfr::Control::nada ? String ("-") : U (c.texto (x)); }
float ParamEspacio::getValueForText (const String& t) const
{
    const auto& c = ficha(); const auto s = t.trim();
    if (c.forma == tfr::Control::lista) { for (int k = 0; k < c.pasos(); ++k) if (U (c.opcion (k)).equalsIgnoreCase (s)) return (float) c.norma (k); for (int k = 0; k < c.pasos(); ++k) if (U (c.opcion (k)).startsWithIgnoreCase (s)) return (float) c.norma (k); return getValue(); }
    if (s.startsWithIgnoreCase ("off")) return c.forma == tfr::Control::limite ? 1.0f : 0.0f;
    if (! s.containsAnyOf ("0123456789")) return getDefaultValue();
    double v = s.retainCharacters ("0123456789.,-").replaceCharacter (',', '.').getDoubleValue(); const String u (c.unidad);
    if (s.containsIgnoreCase ("k") && (u == "Hz" || c.forma == tfr::Control::corte)) v *= 1000.0; if (u == "%") v *= 0.01; if (u == "LR" && s.startsWithIgnoreCase ("L")) v = -std::abs (v); return (float) c.norma (v);
}
int ParamEspacio::getNumSteps() const { const auto& c = ficha(); return c.forma == tfr::Control::lista ? c.pasos() : juce::AudioProcessor::getDefaultNumParameterSteps(); }
bool ParamEspacio::isDiscrete() const { return ficha().forma == tfr::Control::lista; }

// ============================================================================================ textos fijos
float TopFinalRackProcessor::targetLufs (int k) { static const float t[5] { -14, -11, -9, -8, -6 }; return t[juce::jlimit (0, 4, k)]; }
const juce::StringArray& TopFinalRackProcessor::targetNames() { static const juce::StringArray n { "-14 Streaming", "-11 Pop", "-9 Urbano", "-8 Urbano fuerte", "-6 Club" }; return n; }
double TopFinalRackProcessor::calDb (int k) { static const double c[7] { -20, -18, -16, -14, -12, -10, -8 }; return c[juce::jlimit (0, 6, k)]; }
const juce::StringArray& TopFinalRackProcessor::calNames() { static const juce::StringArray n { "-20 dBFS", "-18 dBFS", "-16 dBFS", "-14 dBFS", "-12 dBFS", "-10 dBFS", "-8 dBFS" }; return n; }

juce::AudioProcessorValueTreeState::ParameterLayout TopFinalRackProcessor::crea()
{
    using namespace juce; for (auto& t : tipoAhora) t = 0;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto F = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, std::function<String (float, int)> txt) { ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, U (name), r, def, AudioParameterFloatAttributes().withStringFromValueFunction (txt))); };
    auto C = [&] (const String& id, const String& name, StringArray items, int def, bool automatiza = true) { ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def, AudioParameterChoiceAttributes().withAutomatable (automatiza))); };
    auto B = [&] (const String& id, const String& name, bool def) { ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto dB = [] (float v, int) { return dbText (v); }; auto pct = [] (float v, int) { return String (v, 0) + " %"; };
    B ("rackIn", "Rack encendido", true); C ("cal", "Calibre: 0 VU", calNames(), 3);
    B ("k_in", "Recortador encendido", true);
    F ("k_rep", "Reparto", { 0.0f, 6.0f, 0.1f }, 2.0f, [] (float v, int) { return String (v, 1) + " dB"; }); F ("k_knee", "Rodilla", { 0.0f, 100.0f, 1.0f }, 40.0f, pct);
    B ("l_in", "Limitador encendido", true); F ("l_push", "Empuje", { 0.0f, 24.0f, 0.1f }, 0.0f, dB); { NormalisableRange<float> r (-3.0f, -0.1f, 0.1f); r.setSkewForCentre (-1.0f); F ("l_ceil", "Techo", r, -1.0f, [] (float v, int) { return String (v, 1) + " dBTP"; }); }
    F ("l_att", "Ataque", { 0.5f, 5.0f, 0.1f }, 1.5f, [] (float v, int) { return String (v, 1) + " ms"; }); { NormalisableRange<float> r (10.0f, 1000.0f); r.setSkewForCentre (100.0f); F ("l_rel", "Soltado", r, 120.0f, [] (float v, int) { return String (v, 0) + " ms"; }); }
    F ("l_link", "Enlace", { 0.0f, 100.0f, 1.0f }, 80.0f, pct); C ("l_style", "Estilo", { "Claro", "Golpe", "Denso" }, 1);
    B ("o_match", "Igualar volumen", false); C ("o_dither", "Dither", { "Apagado", "24 bits", "16 bits" }, 0); C ("o_target", "Objetivo", targetNames(), 2);
    StringArray tipos; tipos.add (U ("(vacío)")); for (int t = 1; t < tfr::kTipos; ++t) tipos.add (U (tfr::ficha (t).nombre) + "  " + U (tfr::ficha (t).titulo));
    for (int e = 0; e < tfr::kEspacios; ++e)
    {
        const String n ("Espacio " + String (e + 1)); C (idTipo (e), n + " aparato", tipos, 0, false); B (idOn (e), n + " encendido", true);
        for (int c = 0; c < tfr::kControles; ++c) { auto p = std::make_unique<ParamEspacio> (*this, e, c); ctl[(size_t) e][(size_t) c] = p.get(); ps.push_back (std::move (p)); }
    }
    return { ps.begin(), ps.end() };
}

TopFinalRackProcessor::TopFinalRackProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TopFinalRack", crea())
{
    for (int e = 0; e < tfr::kEspacios; ++e) { pTipo[(size_t) e] = apvts.getRawParameterValue (idTipo (e)); pOn[(size_t) e] = apvts.getRawParameterValue (idOn (e)); apvts.addParameterListener (idTipo (e), this); }
    tfr::TablaValvula::ax7(); tfr::TablaValvula::linea(); tfr::TablaValvula::pent(); tfr::Remoto::una();      // las curvas se calculan aqui, no tocando
    setCurrentProgram (0);
}
TopFinalRackProcessor::~TopFinalRackProcessor() { for (int e = 0; e < tfr::kEspacios; ++e) apvts.removeParameterListener (idTipo (e), this); cancelPendingUpdate(); }

void TopFinalRackProcessor::parameterChanged (const String& id, float v) { if (esDeEspacio (id)) { tipoAhora[(size_t) espacioDe (id)] = juce::jlimit (0, tfr::kTipos - 1, (int) std::lround (v)); triggerAsyncUpdate(); } }
void TopFinalRackProcessor::handleAsyncUpdate() { updateHostDisplay (ChangeDetails().withParameterInfoChanged (true)); }

bool TopFinalRackProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void TopFinalRackProcessor::setParam (const String& id, float v, bool gesto)
{
    if (auto* r = apvts.getParameter (id)) { const float n = r->convertTo0to1 (v); if (gesto) r->beginChangeGesture(); r->setValueNotifyingHost (n); if (gesto) r->endChangeGesture(); }
}

// ============================================================================================ el rack
void TopFinalRackProcessor::tipoDirecto (int e, int t)
{
    if (auto* p = apvts.getParameter (idTipo (e))) p->setValueNotifyingHost (p->convertTo0to1 ((float) t));
    const auto& f_ = tfr::ficha (t); for (int c = 0; c < tfr::kControles; ++c) { const auto& k = f_.c[(size_t) c]; ctl[(size_t) e][(size_t) c]->setValueNotifyingHost (k.forma == tfr::Control::nada ? 0.0f : (float) k.inicial()); }
}
void TopFinalRackProcessor::ponAparato (int e, int t) { recuerda(); Quieto q (quietos); tipoDirecto (e, t); setParam (idOn (e), 1.0f, false); if (enSolo (e)) soloM = 0; }
void TopFinalRackProcessor::cambia (int a, int b_) { if (a == b_) return; mueve (a, b_); if (std::abs (a - b_) > 1) mueve (b_ > a ? b_ - 1 : b_ + 1, a); }
void TopFinalRackProcessor::mueve (int de, int a)
{
    if (de == a || ! juce::isPositiveAndBelow (de, tfr::kEspacios) || ! juce::isPositiveAndBelow (a, tfr::kEspacios)) return;
    recuerda();
    struct E { float tipo, on; std::array<float, tfr::kControles> n; bool cand, solo_; }; std::vector<E> v;
    for (int e = 0; e < tfr::kEspacios; ++e) { E x; x.tipo = pTipo[(size_t) e]->load(); x.on = pOn[(size_t) e]->load(); for (int c = 0; c < tfr::kControles; ++c) x.n[(size_t) c] = ctl[(size_t) e][(size_t) c]->getValue(); x.cand = candado (e); x.solo_ = enSolo (e); v.push_back (x); }
    const E m = v[(size_t) de]; v.erase (v.begin() + de); v.insert (v.begin() + a, m);
    Quieto q (quietos); int cs = 0, ss = 0;
    for (int e = 0; e < tfr::kEspacios; ++e)
    {
        const auto& x = v[(size_t) e]; if (x.cand) cs |= 1 << e; if (x.solo_) ss |= 1 << e;
        if (e < std::min (de, a) || e > std::max (de, a)) continue;
        setParam (idTipo (e), x.tipo, false); setParam (idOn (e), x.on, false); for (int c = 0; c < tfr::kControles; ++c) if (ctl[(size_t) e][(size_t) c]->getValue() != x.n[(size_t) c]) ctl[(size_t) e][(size_t) c]->setValueNotifyingHost (x.n[(size_t) c]);
    }
    candados = cs; soloM = ss;
}

juce::ValueTree TopFinalRackProcessor::foto() const { auto t = const_cast<juce::AudioProcessorValueTreeState&> (apvts).copyState(); return t; }
void TopFinalRackProcessor::aplica (const juce::ValueTree& t, bool resp)
{
    Quieto q (quietos);
    for (int vuelta = 0; vuelta < 2; ++vuelta)      // primero los aparatos, luego sus perillas
        for (const auto& c : t)
        {
            const auto id = c.getProperty ("id").toString(); if (! c.hasProperty ("value") || id == "rackIn" || id == "o_match") continue; const bool esTipo = id.endsWith ("_type"); if (esTipo != (vuelta == 0)) continue;
            if (resp && esDeEspacio (id) && candado (espacioDe (id))) continue;
            if (auto* p = apvts.getParameter (id)) { const float n = p->convertTo0to1 ((float) (double) c.getProperty ("value")); if (n != p->getValue()) p->setValueNotifyingHost (n); }
        }
}
void TopFinalRackProcessor::eligeAB (bool b_) { if (b_ == enB) return; auto ahora = foto(); if (otro.isValid()) aplica (otro, false); otro = ahora; enB = b_; }
void TopFinalRackProcessor::copiaAB() { otro = foto(); }
void TopFinalRackProcessor::deshace() { if (! atras.isValid()) return; const auto ahora = foto(); const auto n = presetActual; aplica (atras, false); presetActual = atrasNombre; atras = ahora; atrasNombre = n; }

// ============================================================================================ presets
juce::File TopFinalRackProcessor::carpetaPresets() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("AnalogHM").getChildFile ("Top Final Rack").getChildFile ("Presets"); }
std::vector<TopFinalRackProcessor::Entrada> TopFinalRackProcessor::listaPresets() const
{
    std::vector<Entrada> v; int k = 0; for (auto& p : tfr::presetsFabrica()) v.push_back ({ U (p.nombre), U (p.grupo), {}, k++ });
    auto fs = carpetaPresets().findChildFiles (juce::File::findFiles, false, "*.hmrack"); fs.sort(); for (auto& f_ : fs) v.push_back ({ f_.getFileNameWithoutExtension(), U ("MIS PRESETS"), f_, -1 }); return v;
}
bool TopFinalRackProcessor::carga (const Entrada& e)
{
    recuerda();
    if (e.fabrica >= 0)
    {
        // los de fabrica se hicieron con una mezcla de -17 LUFS y 0 VU en -14: si la que suena es otra, se acomodan a ella.
        // Sin haber sonado nada, se supone que la mezcla es la del calibre que ya estaba puesto.
        setCurrentProgram (e.fabrica); const int k = calibreIdeal(); const float extra = (k >= 0 ? mezclaLufs() : (float) calDb (i ("cal")) - 3.0f) + 17.0f, empuje = f ("l_push");
        if (k >= 0) setParam ("cal", (float) k); if (empuje > 0.05f && std::abs (extra) > 0.05f) setParam ("l_push", juce::jlimit (0.0f, 24.0f, empuje - extra)); return k >= 0 && std::abs (extra) > 1.5f;
    }
    if (auto xml = juce::parseXML (e.archivo)) { auto t = juce::ValueTree::fromXml (*xml); if (t.hasType (apvts.state.getType())) { aplica (t, true); presetActual = e.nombre; } }
    return false;
}
bool TopFinalRackProcessor::guarda (const String& nombre, juce::File& f_)
{
    const auto limpio = juce::File::createLegalFileName (nombre.trim()); if (limpio.isEmpty()) return false;
    carpetaPresets().createDirectory(); f_ = carpetaPresets().getChildFile (limpio + ".hmrack"); auto t = foto(); t.setProperty ("nombre", limpio, nullptr); if (auto xml = t.createXml()) if (xml->writeTo (f_)) { presetActual = limpio; return true; } return false;
}
int TopFinalRackProcessor::getNumPrograms() { return (int) tfr::presetsFabrica().size(); }
const String TopFinalRackProcessor::getProgramName (int k) { return juce::isPositiveAndBelow (k, getNumPrograms()) ? U (tfr::presetsFabrica()[(size_t) k].nombre) : String(); }
void TopFinalRackProcessor::setCurrentProgram (int k)
{
    if (! juce::isPositiveAndBelow (k, getNumPrograms())) return;
    programa = k; const auto& P = tfr::presetsFabrica()[(size_t) k]; presetActual = U (P.nombre); Quieto q (quietos);
    for (const char* id : { "k_in", "k_rep", "k_knee", "l_in", "l_push", "l_ceil", "l_att", "l_rel", "l_link", "l_style", "o_dither", "o_target" }) if (auto* r = apvts.getParameter (id)) r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& [id, v] : P.fin) setParam (id, (float) v, false);
    // los espacios con candado se quedan; los aparatos del preset ocupan los demas en orden
    size_t n = 0;
    for (int e = 0; e < tfr::kEspacios; ++e)
    {
        if (candado (e)) continue;
        if (n >= P.rack.size()) { tipoDirecto (e, 0); continue; }
        const auto& a = P.rack[n++]; tipoDirecto (e, a.tipo); setParam (idOn (e), a.on ? 1.0f : 0.0f, false); for (auto& [c, v] : a.v) ctl[(size_t) e][(size_t) c]->setValueNotifyingHost ((float) tfr::ficha (a.tipo).c[(size_t) c].norma (v));
    }
}

// ============================================================================================ guardar y abrir
void TopFinalRackProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = foto(); st.setProperty ("version", 2, nullptr); st.setProperty ("program", programa, nullptr); st.setProperty ("preset", presetActual, nullptr);
    st.setProperty ("uiScale", (double) uiScale.load(), nullptr); st.setProperty ("uiEspacios", uiEspacios.load(), nullptr); st.setProperty ("uiBiblioteca", uiBiblioteca.load(), nullptr); st.setProperty ("candados", candados.load(), nullptr); st.setProperty ("enB", enB, nullptr);
    if (otro.isValid()) { juce::ValueTree o ("OTRO"); o.appendChild (otro.createCopy(), nullptr); st.appendChild (o, nullptr); }
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void TopFinalRackProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto t = juce::ValueTree::fromXml (*xml); if (! t.isValid() || ! t.hasType (apvts.state.getType())) return;
        if ((int) t.getProperty ("version", 1) < 2) t = deV1 (t);
        programa = juce::jlimit (0, getNumPrograms() - 1, (int) t.getProperty ("program", 0)); presetActual = t.getProperty ("preset", "").toString(); uiScale = (float) (double) t.getProperty ("uiScale", 0.0); uiEspacios = (int) t.getProperty ("uiEspacios", 0); uiBiblioteca = (bool) t.getProperty ("uiBiblioteca", true); candados = (int) t.getProperty ("candados", 0); enB = (bool) t.getProperty ("enB", false); soloM = 0;
        if (auto o = t.getChildWithName ("OTRO"); o.isValid()) { otro = o.getChild (0).createCopy(); t.removeChild (o, nullptr); } else otro = {};
        { Quieto q (quietos); apvts.replaceState (t);
          for (auto* x : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (x)) { const float n = r->convertTo0to1 (apvts.getRawParameterValue (r->paramID)->load()); if (n != r->getValue()) r->setValueNotifyingHost (n); }      // las palancas guardan 0.6 o 1 segun el anfitrion: se dejan en su sitio
          for (int e = 0; e < tfr::kEspacios; ++e) tipoAhora[(size_t) e] = juce::jlimit (0, tfr::kTipos - 1, (int) std::lround (pTipo[(size_t) e]->load())); }
        triggerAsyncUpdate();
    }
}
// los proyectos hechos con la version 1 (rack fijo) se abren con los mismos aparatos en el mismo orden
juce::ValueTree TopFinalRackProcessor::deV1 (const juce::ValueTree& v)
{
    std::map<String, float> m; for (const auto& c : v) if (c.hasProperty ("id")) m[c.getProperty ("id").toString()] = (float) (double) c.getProperty ("value");
    auto g = [&m] (const char* id, float d) { auto it = m.find (id); return it == m.end() ? d : it->second; };
    juce::ValueTree t (v.getType()); t.setProperty ("version", 2, nullptr); t.setProperty ("program", 0, nullptr); t.setProperty ("preset", U ("Proyecto anterior"), nullptr); t.setProperty ("uiScale", 0.0, nullptr);
    auto pon = [&t] (const String& id, float x) { juce::ValueTree p ("PARAM"); p.setProperty ("id", id, nullptr); p.setProperty ("value", x, nullptr); t.appendChild (p, nullptr); };
    for (auto [id, d] : { std::pair<const char*, float> { "rackIn", 1 }, { "k_in", 1 }, { "k_rep", 2 }, { "k_knee", 40 }, { "l_in", 1 }, { "l_push", 0 }, { "l_ceil", -1 }, { "l_att", 1.5f }, { "l_rel", 120 }, { "l_link", 80 }, { "l_style", 1 }, { "o_match", 0 }, { "o_dither", 0 }, { "o_target", 2 } }) pon (id, g (id, d));
    int e = 0; auto mete = [&] (int tipo, bool on, std::initializer_list<std::pair<int, float>> vals)
    {
        const auto& f_ = tfr::ficha (tipo); pon (idTipo (e), (float) tipo); pon (idOn (e), on ? 1.0f : 0.0f); std::array<float, tfr::kControles> n {}; for (int c = 0; c < tfr::kControles; ++c) n[(size_t) c] = f_.c[(size_t) c].forma == tfr::Control::nada ? 0.0f : (float) f_.c[(size_t) c].inicial();
        for (auto [c, x] : vals) n[(size_t) c] = (float) f_.c[(size_t) c].norma (x); for (int c = 0; c < tfr::kControles; ++c) pon (idCtl (e, c), n[(size_t) c]); ++e;
    };
    const float mono = g ("p_mono", 20), sc = g ("c_sc", 90); static const float mf[5] { 300, 700, 1500, 3000, 5000 };
    mete (tfr::tMid, g ("p_in", 1) > 0.5f, { { 0, g ("p_trim", 0) }, { 2, mono <= 20.5f ? 0.0f : mono }, { 3, g ("p_width", 100) * 0.01f }, { 6, 0 } });
    mete (tfr::tPeq, g ("e_in", 1) > 0.5f, { { 0, g ("e_lf", 2) }, { 1, g ("e_lb", 0) * 0.62f }, { 2, g ("e_la", 0) * 0.75f }, { 3, g ("e_hf", 4) }, { 4, g ("e_hbw", 5) }, { 5, g ("e_hb", 0) * 0.75f }, { 6, g ("e_haf", 2) }, { 7, g ("e_ha", 0) * 0.55f }, { 8, g ("e_tube", 3) } });
    if (std::abs (g ("e_mg", 0)) > 0.05f) mete (tfr::tSeq, g ("e_in", 1) > 0.5f, { { 3, juce::jlimit (600.0f, 9000.0f, mf[juce::jlimit (0, 4, (int) g ("e_mf", 2))]) }, { 4, g ("e_mg", 0) }, { 5, 0.8f } });
    mete (tfr::tBus, g ("c_in", 1) > 0.5f, { { 0, g ("c_thr", -10) }, { 1, g ("c_ratio", 1) }, { 2, g ("c_att", 4) }, { 3, g ("c_rel", 4) }, { 4, sc <= 20.5f ? 0.0f : std::max (40.0f, sc) }, { 5, g ("c_mk", 0) }, { 6, g ("c_mix", 100) * 0.01f } });
    mete (tfr::tCin, g ("t_in", 1) > 0.5f, { { 0, g ("t_lvl", 0) }, { 2, g ("t_spd", 1) > 0.5f ? 2.0f : 1.0f }, { 4, g ("t_bias", 0) * 0.01f } });
    while (e < tfr::kEspacios) mete (0, true, {});
    return t;
}

// ============================================================================================ audio
void TopFinalRackProcessor::leeParametros()
{
    if (quietos.load() > 0) return;
    motor.calibre (calDb (i ("cal"))); motor.solo (soloM.load());
    for (int e = 0; e < tfr::kEspacios; ++e)
    {
        auto& c = cache[(size_t) e]; const int t = tipoAhora[(size_t) e].load(); const auto& f_ = tfr::ficha (t); const bool nuevo = t != c.tipo; c.tipo = t;
        for (int k = 0; k < tfr::kControles; ++k) { const float n = ctl[(size_t) e][(size_t) k]->getValue(); if (nuevo || n != c.n[(size_t) k]) { c.n[(size_t) k] = n; c.real[(size_t) k] = (float) f_.c[(size_t) k].real (n); } }
        motor.espacio (e, t, pOn[(size_t) e]->load() > 0.5f, c.real);
    }
    const bool limOn = b ("l_in"); tfr::lim::Params l; l.pushDb = limOn ? f ("l_push") : 0.0; l.ceilDb = limOn ? f ("l_ceil") : 0.0; l.attMs = f ("l_att"); l.relMs = f ("l_rel"); l.link = f ("l_link") * 0.01; l.style = i ("l_style");
    tfr::clip::Params k; k.shareDb = f ("k_rep"); k.knee = f ("k_knee") * 0.01; motor.final (b ("k_in"), k, limOn, l); guard.setCeiling (limOn ? tfr::dbToGain (f ("l_ceil")) : 1.0e6);
    rackRamp.pon (b ("rackIn")); match = b ("o_match"); matchRamp.pon (match); ditherBits = i ("o_dither") == 1 ? 24 : (i ("o_dither") == 2 ? 16 : 0);
}

void TopFinalRackProcessor::prepareToPlay (double sr, int block)
{
    if (! (sr > 1000.0)) sr = 44100.0;
    maxBlock = std::max (1, block); factor = sr < 80000 ? 4 : (sr < 160000 ? 2 : 1);
    os = std::make_unique<juce::dsp::Oversampling<float>> ((size_t) 2, (size_t) (factor == 4 ? 2 : factor == 2 ? 1 : 0), juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true); os->initProcessing ((size_t) maxBlock);
    trabajo.assign ((size_t) (maxBlock * factor), tfr::V2 (0.0)); motor.prepara (sr, factor); guard.prepare (sr);
    latency = (int) std::lround (os->getLatencyInSamples()) + motor.demoraInterna() / factor + guard.latency(); setLatencySamples (latency);
    rackRamp.prepara (sr, 30); matchRamp.prepara (sr, 30); for (auto& c : cache) c.tipo = -1; leeParametros(); rackRamp.salta (rackRamp.to > 0.5); matchRamp.salta (matchRamp.to > 0.5);
    dry.setSize (2, maxBlock); for (auto& d : delay) d.assign ((size_t) std::max (1, latency), 0.0f); delayPos = 0;
    inMeter.prepare (sr); outMeter.prepare (sr); matchGain = 1.0; matchCoef = 1.0 - std::exp (-1.0 / (0.6 * sr)); prepared = true;
}

// lo fuerte que va la mezcla: la medida entera, pero sin dejarse enganar por una intro floja
float TopFinalRackProcessor::mezclaLufs() const { const float I = inMeter.integrated.load(), s = inMeter.stMax.load(); return I > -60.0f ? std::max (I, s - 2.5f) : s; }
// un tono a 0 VU tiene su energia 3 dB por debajo de su pico: por eso el calibre es LUFS + 3
int TopFinalRackProcessor::calibreIdeal() const
{
    const float l = mezclaLufs(); if (l < -60.0f || inMeter.histCount.load() < 30) return -1;
    int mejor = 0; for (int k = 1; k < calNames().size(); ++k) if (std::abs (calDb (k) - (l + 3.0)) < std::abs (calDb (mejor) - (l + 3.0))) mejor = k; return mejor;
}
// El rack esta hecho para una mezcla 3 dB por debajo del calibre. Si la que suena va a otro volumen, se mueve el calibre
// para que los aparatos trabajen igual, y EMPUJE lo mismo al reves para que el final salga igual de fuerte.
bool TopFinalRackProcessor::ajustaAMezcla()
{
    const int k = calibreIdeal(), ahora = i ("cal"); if (k < 0 || k == ahora) return false;
    const float empuje = f ("l_push"), extra = mezclaLufs() - ((float) calDb (ahora) - 3.0f); setParam ("cal", (float) k); if (empuje > 0.05f) setParam ("l_push", juce::jlimit (0.0f, 24.0f, empuje - extra)); return true;
}
float TopFinalRackProcessor::nudgeToTarget()
{
    const float I = outMeter.integrated.load(); if (! (I > -70.0f)) return std::numeric_limits<float>::quiet_NaN();
    const float tgt = targetLufs ((int) std::lround (param ("o_target"))), push = param ("l_push"), np = juce::jlimit (0.0f, 24.0f, push + (tgt - I));
    setParam ("l_push", np); if (param ("l_in") < 0.5f) setParam ("l_in", 1.0f); resetMeters = true; return np - push;
}

void TopFinalRackProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), chs = std::min ({ 2, getTotalNumInputChannels(), buffer.getNumChannels() });
    for (int c = chs; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (! prepared || n == 0 || chs == 0) return;
    if (n > maxBlock) { maxBlock = n; os->initProcessing ((size_t) n); dry.setSize (2, n, false, false, true); trabajo.assign ((size_t) (n * factor), tfr::V2 (0.0)); }
    if (resetMeters.exchange (false)) { inMeter.reset(); outMeter.reset(); }

    inMeter.process (buffer.getReadPointer (0), chs > 1 ? buffer.getReadPointer (1) : nullptr, n, true);
    float pin[2] { 0, 0 }; for (int c = 0; c < chs; ++c) pin[c] = buffer.getMagnitude (c, 0, n); if (chs == 1) pin[1] = pin[0];

    // copia seca con la misma latencia: el apagado general no cambia de tiempo
    for (int c = 0; c < chs; ++c)
    {
        auto* x = buffer.getReadPointer (c); auto* d = dry.getWritePointer (c); auto& dl = delay[(size_t) c]; int pos = delayPos;
        for (int k = 0; k < n; ++k) { if (latency > 0) { d[k] = dl[(size_t) pos]; dl[(size_t) pos] = x[k]; if (++pos >= latency) pos = 0; } else d[k] = x[k]; }
    }
    if (latency > 0) delayPos = (delayPos + n) % latency;

    leeParametros(); bool mal = false;
    {
        juce::dsp::AudioBlock<float> blk (buffer.getArrayOfWritePointers(), (size_t) chs, (size_t) n); auto up = os->processSamplesUp (blk);
        float* p0 = up.getChannelPointer (0); float* p1 = chs > 1 ? up.getChannelPointer (1) : p0; const int N = (int) up.getNumSamples(); auto* w = trabajo.data();
        for (int k = 0; k < N; ++k) w[k] = tfr::V2 ((double) p0[k], (double) p1[k]);
        motor.procesa (w, N);
        for (int k = 0; k < N; ++k) { double a = w[k].l(), c = w[k].r(); if (! std::isfinite (a + c)) { a = c = 0; mal = true; } p0[k] = (float) a; if (chs > 1) p1[k] = (float) c; }
        os->processSamplesDown (blk);
    }
    const float gClip = (float) motor.recorteDb(), gLim = (float) motor.limiteDb(); if (mal) { motor.limpia(); guard.reset(); }
    {   // a la frecuencia original: guardia de true peak y dither
        float* L = buffer.getWritePointer (0); float* R = chs > 1 ? buffer.getWritePointer (1) : nullptr; double v[2];
        for (int k = 0; k < n; ++k) { v[0] = L[k]; v[1] = R != nullptr ? R[k] : v[0]; guard.process (v); if (ditherBits > 0) { v[0] = dither[0].process (v[0], ditherBits); v[1] = dither[1].process (v[1], ditherBits); } L[k] = (float) v[0]; if (R != nullptr) R[k] = (float) v[1]; }
    }
    const float gGuard = (float) guard.takeGrDb();
    outMeter.process (buffer.getReadPointer (0), chs > 1 ? buffer.getReadPointer (1) : nullptr, n, true);
    float pout[2] { 0, 0 }; for (int c = 0; c < chs; ++c) pout[c] = buffer.getMagnitude (c, 0, n); if (chs == 1) pout[1] = pout[0];

    {   // IGUALAR: baja el master a la sonoridad de la mezcla, para juzgar el sonido y no el volumen
        const float si = inMeter.shortTerm.load(), so = outMeter.shortTerm.load(); const double want = (si > -70.0f && so > -70.0f) ? tfr::dbToGain (juce::jlimit (-30.0, 6.0, (double) (si - so))) : 1.0;
        for (int k = 0; k < n; ++k) { matchGain += (want - matchGain) * matchCoef; const float g = (float) (1.0 + (matchGain - 1.0) * matchRamp.paso()); for (int c = 0; c < chs; ++c) buffer.getWritePointer (c)[k] *= g; }
        matchDb = match ? (float) tfr::gainToDb (matchGain) : 0.0f;
    }
    if (! (rackRamp.v == 1.0 && rackRamp.to == 1.0)) for (int k = 0; k < n; ++k) { const float a = (float) rackRamp.paso(); for (int c = 0; c < chs; ++c) { auto* y = buffer.getWritePointer (c); y[k] = dry.getSample (c, k) + (y[k] - dry.getSample (c, k)) * a; } }

    const float sr = (float) getSampleRate(), caida = std::exp (-(float) n / (0.30f * sr + 1.0f)); const float vals[] { pin[0], pin[1], pout[0], pout[1], 0.0f, gClip, gLim, gGuard };
    for (int k = 0; k < 8; ++k) hold[k] = std::max (vals[k], hold[k] * caida); inPk[0] = hold[0]; inPk[1] = hold[1]; outPk[0] = hold[2]; outPk[1] = hold[3]; clipDb = hold[5]; limGr = hold[6]; guardGr = hold[7]; sonando = std::max (hold[0], hold[1]) > 0.0006f;
}

#if TFR_SIN_VENTANA
juce::AudioProcessorEditor* TopFinalRackProcessor::createEditor() { return new juce::GenericAudioProcessorEditor (*this); }
#else
juce::AudioProcessorEditor* TopFinalRackProcessor::createEditor() { return new TopFinalRackEditor (*this); }
#endif
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TopFinalRackProcessor(); }
