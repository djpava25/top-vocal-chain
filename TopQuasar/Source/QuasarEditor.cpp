#include "QuasarEditor.h"
#include <complex>

namespace qz
{
namespace
{
    const juce::Colour stageColour[8] { col::cyan, col::violet, col::amber, col::cyan, col::red, juce::Colour (0xffbfe9ff), col::violet, col::green };

    juce::String fmt (double v, const juce::String& unit)
    {
        if (unit == "Hz") return v >= 1000.0 ? juce::String (v / 1000.0, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        if (unit == "dB") return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB";
        if (unit == "st") return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " st";
        if (unit == "ms") return juce::String (juce::roundToInt (v)) + " ms";
        if (unit == "%")  return juce::String (juce::roundToInt (v)) + " %";
        if (unit == "pan") { const int p = juce::roundToInt (v); return p == 0 ? juce::String ("Centro") : (p < 0 ? "I " + juce::String (-p) : "D " + juce::String (p)); }
        if (unit == "gate") return v <= -79.5 ? juce::String ("Apagada") : juce::String (juce::roundToInt (v)) + " dB";
        if (unit == "hp") return v <= 21.0 ? juce::String ("Apagado") : juce::String (juce::roundToInt (v)) + " Hz";
        if (unit == "lp") return v >= 19900.0 ? juce::String ("Apagado") : juce::String (v / 1000.0, 1) + " kHz";
        return juce::String (v, 2);
    }
    double meterPos (float pk) { return juce::jlimit (0.0, 1.0, (juce::Decibels::gainToDecibels (pk, -60.0f) + 60.0) / 60.0); }
    void drawMeter (juce::Graphics& g, juce::Rectangle<float> r, float level)
    {
        g.setColour (col::screen); g.fillRoundedRectangle (r.expanded (3.0f), 4.0f);
        const int n = 30;
        const float h = r.getHeight() / n;
        for (int i = 0; i < n; ++i)
        {
            const float lv = (float) (i + 1) / n;
            const auto c = lv > 0.93f ? col::red : lv > 0.78f ? col::amber : col::cyan;
            g.setColour (c.withAlpha (level >= lv - 0.5f / n ? 0.95f : 0.13f));
            g.fillRect (r.getX(), r.getBottom() - (i + 1) * h + 1.0f, r.getWidth(), h - 1.6f);
        }
    }
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& name, const juce::String& unit, juce::Colour accent)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 92, 15);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour (juce::Slider::textBoxTextColourId, col::text);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setInterceptsMouseClicks (false, false);
    label.setMinimumHorizontalScale (0.75f);
    addAndMakeVisible (label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
    slider.textFromValueFunction = [unit] (double v) { return fmt (v, unit); };
    slider.valueFromTextFunction = [unit] (const juce::String& t)
    {
        const auto x = t.trim();
        if (x.startsWithIgnoreCase ("apag")) return unit == "lp" ? 1.0e9 : -1.0e9;    // el rango lo recorta
        if (unit == "pan")
        {
            const double p = x.retainCharacters ("0123456789.").getDoubleValue();
            return x.startsWithIgnoreCase ("i") || x.startsWithChar ('-') ? -p : p;
        }
        const double v = t.retainCharacters ("0123456789.-").getDoubleValue();
        return t.containsIgnoreCase ("k") ? v * 1000.0 : v;
    };
    slider.updateText();
}
void Knob::resized()
{
    label.setBounds (0, 0, getWidth(), 14);
    slider.setBounds (0, 13, getWidth(), getHeight() - 13);
}

Pick::Pick (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& name)
{
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
        box.addItemList (c->choices, 1);
    addAndMakeVisible (box);
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, box);
}
void Pick::resized()
{
    label.setBounds (0, 0, getWidth(), 15);
    box.setBounds (2, 18, getWidth() - 4, 28);
}

Switch::Switch (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& name, juce::Colour accent, bool led)
    : juce::TextButton (name)
{
    setClickingTogglesState (true);
    setColour (juce::TextButton::buttonOnColourId, accent);
    if (led) getProperties().set ("led", true);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, id, *this);
}

//==============================================================================
StageCard::StageCard (Processor& p, int i, const char* powerId, const char* macroId, const juce::String& macroName, const juce::String& unit)
    : power (p.apvts, powerId, {}, stageColour[i], true), macro (p.apvts, macroId, macroName, unit, stageColour[i]), index (i)
{
    addAndMakeVisible (power);
    addAndMakeVisible (macro);
    macro.slider.addMouseListener (this, false);
}
void StageCard::resized()
{
    power.setBounds (getWidth() - 26, 5, 20, 20);
    macro.setBounds (6, 36, getWidth() - 12, getHeight() - 40);
}
void StageCard::mouseDown (const juce::MouseEvent&) { if (onSelect) onSelect (index); }
void StageCard::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const auto c = stageColour[index];
    g.setGradientFill (juce::ColourGradient (juce::Colour (selected ? 0xff30344a : 0xff2a2d36), 0.0f, 0.0f,
                                             juce::Colour (selected ? 0xff171a2b : 0xff1a1c23), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 8.0f);
    if (selected) { g.setColour (c.withAlpha (0.16f)); g.fillRoundedRectangle (r, 8.0f); }
    g.setColour (selected ? c : juce::Colour (0xff3b3f4c));
    g.drawRoundedRectangle (r, 8.0f, selected ? 1.6f : 1.0f);
    g.setColour (c.withAlpha (0.9f)); g.setFont (font (10.0f, true));
    g.drawText (juce::String (index + 1), 8, 6, 14, 16, juce::Justification::centredLeft);
    g.setColour (power.getToggleState() ? col::text : col::dim); g.setFont (font (11.5f, true));
    g.drawFittedText (stageNames()[index], 19, 6, getWidth() - 46, 16, juce::Justification::centredLeft, 1, 0.8f);
    auto bar = juce::Rectangle<float> (9.0f, 27.0f, r.getWidth() - 16.0f, 3.0f);
    g.setColour (col::screen); g.fillRoundedRectangle (bar, 1.5f);
    g.setColour (c); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, activity)), 1.5f);
}

//==============================================================================
Visor::Visor (Processor& p) : proc (p)
{
    spec.fill (0.0f); grHist.fill (0.0f);
    stars = juce::Image (juce::Image::ARGB, 992, 284, true);
    juce::Graphics g (stars);
    juce::Random rnd (2408);
    for (int i = 0; i < 420; ++i)
    {
        const float x = rnd.nextFloat() * 992.0f, y = rnd.nextFloat() * 284.0f, s = 0.4f + std::pow (rnd.nextFloat(), 3.0f) * 1.8f;
        g.setColour (juce::Colours::white.withAlpha (0.08f + rnd.nextFloat() * 0.3f));
        g.fillEllipse (x, y, s, s);
    }
    for (int i = 0; i < 2; ++i)
    {
        const float cx = i == 0 ? 250.0f : 760.0f, cy = i == 0 ? 60.0f : 250.0f, rad = 260.0f;
        g.setGradientFill (juce::ColourGradient ((i == 0 ? col::violet : col::cyan).withAlpha (0.10f), cx, cy,
                                                 juce::Colours::transparentBlack, cx + rad, cy, true));
        g.fillEllipse (cx - rad, cy - rad, 2.0f * rad, 2.0f * rad);
    }
}

void Visor::tick()
{
    // espectro de la salida (bandas en escala logaritmica)
    fftData.fill (0.0f);
    proc.tap.read (fftData.data(), fftSize);
    for (int i = 0; i < fftSize; ++i)
        fftData[(size_t) i] *= 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) (fftSize - 1));
    fft.performFrequencyOnlyForwardTransform (fftData.data());
    const double sr = proc.sampleRateNow();
    for (int b = 0; b < bins; ++b)
    {
        const double f0 = 20.0 * std::pow (1000.0, (double) b / bins), f1 = 20.0 * std::pow (1000.0, (double) (b + 1) / bins);
        const int k0 = juce::jlimit (1, fftSize / 2 - 1, (int) (f0 * fftSize / sr)), k1 = juce::jlimit (k0, fftSize / 2 - 1, (int) (f1 * fftSize / sr));
        float m = 0.0f;
        for (int k = k0; k <= k1; ++k) m = juce::jmax (m, fftData[(size_t) k]);
        const float db = juce::Decibels::gainToDecibels (m * 4.0f / (float) fftSize, -90.0f);
        const float v = juce::jlimit (0.0f, 1.0f, (db + 84.0f + 3.0f * (float) std::log2 (juce::jmax (20.0, f0) / 1000.0)) / 84.0f);
        spec[(size_t) b] = v > spec[(size_t) b] ? v : spec[(size_t) b] * 0.86f;
    }
    grHist[(size_t) grPos] = proc.chain.meters.gr.load();
    grPos = (grPos + 1) % (int) grHist.size();

    const auto& tm = proc.chain.tuneMeters (proc.directNow());
    if (tm.voiced.load()) centreNote += (tm.inMidi.load() - centreNote) * 0.04f;
    repaint();
}

void Visor::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::screen); g.fillRoundedRectangle (r, 12.0f);
    g.drawImageAt (stars, 0, 0);
    switch (stage)
    {
        case 0: paintTune (g); break;
        case 1: paintHarmony (g); break;
        case 2: paintPreamp (g); break;
        case 3: paintEq (g); break;
        case 4: paintControl (g); break;
        case 5: paintAir (g); break;
        case 6: paintSpace (g); break;
        default: paintFx (g); break;
    }
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.05f), 0.0f, 0.0f, juce::Colours::transparentWhite, 0.0f, 90.0f, false));
    g.fillRoundedRectangle (r.withHeight (90.0f), 12.0f);
    g.setColour (col::screenEdge); g.drawRoundedRectangle (r.reduced (1.0f), 12.0f, 2.0f);
}

juce::Rectangle<float> Visor::keyRect (int k) const
{
    const float w = 760.0f / 12.0f;
    return { 48.0f + k * w + 1.5f, 238.0f, w - 3.0f, 34.0f };
}

void Visor::paintTune (juce::Graphics& g)
{
    const juce::Rectangle<float> plot (48.0f, 14.0f, 760.0f, 214.0f);
    const auto p = proc.readParams();
    const float span = 14.0f, lo = centreNote - span * 0.5f;
    auto yOf = [&] (float m) { return plot.getBottom() - (m - lo) / span * plot.getHeight(); };
    for (int n = (int) std::floor (lo); n <= (int) std::ceil (lo + span); ++n)
    {
        const float y = yOf ((float) n);
        if (y < plot.getY() || y > plot.getBottom()) continue;
        const bool in = inMask (n, p.tune.mask);
        if (in) { g.setColour (col::cyan.withAlpha (0.06f)); g.fillRect (plot.getX(), y - plot.getHeight() / span * 0.5f + 1.0f, plot.getWidth(), plot.getHeight() / span - 2.0f); }
        g.setColour (juce::Colours::white.withAlpha (in ? 0.16f : 0.05f));
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        g.setColour (in ? col::text.withAlpha (0.8f) : col::dim.withAlpha (0.45f)); g.setFont (font (10.0f));
        g.drawText (noteName (n), 8, (int) y - 7, 36, 14, juce::Justification::centredRight);
    }
    const auto& tm = proc.chain.tuneMeters (p.direct);
    const int head = tm.histPos.load(), N = TuneMeters::historySize;
    juce::Path in, out;
    bool penIn = false, penOut = false;
    for (int i = 0; i < N; ++i)
    {
        const int k = (head + 1 + i) % N;
        const float x = plot.getX() + plot.getWidth() * (float) i / (float) (N - 1);
        const float a = tm.inHist[k].load(), b = tm.outHist[k].load();
        if (a > 0.0f) { const float y = juce::jlimit (plot.getY(), plot.getBottom(), yOf (a)); if (penIn) in.lineTo (x, y); else in.startNewSubPath (x, y); penIn = true; } else penIn = false;
        if (b > 0.0f) { const float y = juce::jlimit (plot.getY(), plot.getBottom(), yOf (b)); if (penOut) out.lineTo (x, y); else out.startNewSubPath (x, y); penOut = true; } else penOut = false;
    }
    g.setColour (juce::Colours::white.withAlpha (0.38f)); g.strokePath (in, juce::PathStrokeType (1.3f));
    g.setColour (col::cyan.withAlpha (0.22f)); g.strokePath (out, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved));
    g.setColour (col::cyan); g.strokePath (out, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved));

    // lectura grande a la derecha
    const bool v = tm.voiced.load();
    const int target = tm.target.load();
    g.setColour (col::dim); g.setFont (font (11.0f, true));
    g.drawText ("NOTA", 826, 24, 150, 16, juce::Justification::centred);
    g.setColour (v ? col::cyan : col::dim); g.setFont (font (58.0f, true));
    g.drawText (v ? noteName (target) : juce::String ("--"), 826, 42, 150, 66, juce::Justification::centred);
    const float cents = v && target >= 0 ? juce::jlimit (-50.0f, 50.0f, (tm.inMidi.load() - (float) target) * 100.0f) : 0.0f;
    const juce::Rectangle<float> bar (836.0f, 122.0f, 130.0f, 6.0f);
    g.setColour (col::screenEdge); g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.5f)); g.fillRect (bar.getCentreX() - 0.5f, bar.getY() - 4.0f, 1.0f, 14.0f);
    g.setColour (std::abs (cents) < 8.0f ? col::green : col::amber);
    if (v) g.fillEllipse (bar.getCentreX() + cents / 50.0f * 62.0f - 5.0f, bar.getY() - 2.0f, 10.0f, 10.0f);
    g.setColour (col::text); g.setFont (font (12.0f));
    g.drawText (v ? "Cantaste " + juce::String (juce::roundToInt (cents)) + " cents" : juce::String ("Canta para ver la nota"), 820, 136, 166, 18, juce::Justification::centred);
    g.setColour (col::dim); g.setFont (font (11.0f));
    g.drawFittedText ("Gris: lo que cantas\nCian: lo que sale", 826, 168, 150, 34, juce::Justification::centred, 2);
    g.drawFittedText (p.direct ? "Modo directo: para grabar" : "Modo estudio: para mezclar", 826, 206, 150, 18, juce::Justification::centred, 1);

    for (int k = 0; k < 12; ++k)
    {
        const auto kr = keyRect (k);
        const bool on = inMask (k, p.tune.mask);
        g.setColour (on ? col::cyan.withAlpha (0.28f) : juce::Colour (0xff151927)); g.fillRoundedRectangle (kr, 4.0f);
        g.setColour (on ? col::cyan : col::screenEdge.brighter (0.3f)); g.drawRoundedRectangle (kr, 4.0f, 1.0f);
        g.setColour (on ? col::text : col::dim); g.setFont (font (12.0f, true));
        g.drawText (keyNames()[k], kr, juce::Justification::centred);
    }
    g.setColour (col::dim); g.setFont (font (10.5f));
    g.drawFittedText ("Toca una nota para quitarla o ponerla", 826, 242, 150, 28, juce::Justification::centred, 2);
}

void Visor::paintHarmony (juce::Graphics& g)
{
    const auto p = proc.readParams();
    const auto& tm = proc.chain.tuneMeters (p.direct);
    const float cx = 496.0f, cy = 150.0f;
    for (int i = 1; i <= 3; ++i)
    {
        g.setColour (col::violet.withAlpha (0.14f));
        g.drawEllipse (cx - 130.0f * i, cy - 46.0f * i, 260.0f * i, 92.0f * i, 1.0f);
    }
    g.setColour (col::dim); g.setFont (font (11.0f, true));
    g.drawText ("IZQUIERDA", 20, 136, 90, 16, juce::Justification::centredLeft);
    g.drawText ("DERECHA", 882, 136, 90, 16, juce::Justification::centredRight);

    const int lead = tm.voiced.load() ? tm.target.load() : -1;
    auto orb = [&] (float x, float y, float rad, juce::Colour c, const juce::String& top, const juce::String& bottom, bool lit)
    {
        g.setGradientFill (juce::ColourGradient (c.withAlpha (lit ? 0.55f : 0.14f), x, y, c.withAlpha (0.0f), x + rad * 2.2f, y, true));
        g.fillEllipse (x - rad * 2.2f, y - rad * 2.2f, rad * 4.4f, rad * 4.4f);
        g.setColour (juce::Colour (0xff101427)); g.fillEllipse (x - rad, y - rad, rad * 2.0f, rad * 2.0f);
        g.setColour (c.withAlpha (lit ? 1.0f : 0.4f)); g.drawEllipse (x - rad, y - rad, rad * 2.0f, rad * 2.0f, 2.0f);
        g.setColour (col::text.withAlpha (lit ? 1.0f : 0.5f)); g.setFont (font (rad * 0.62f, true));
        g.drawText (top, juce::Rectangle<float> (x - rad, y - rad * 0.55f, rad * 2.0f, rad * 0.75f), juce::Justification::centred);
        g.setFont (font (11.0f)); g.setColour (col::dim);
        g.drawText (bottom, juce::Rectangle<float> (x - 70.0f, y + rad + 3.0f, 140.0f, 15.0f), juce::Justification::centred);
    };
    for (int k = 0; k < numVoices; ++k)
    {
        const auto& v = p.tune.voice[(size_t) k];
        const bool on = p.tune.harmonyOn && v.level > 0.001 && p.tune.harmonyLevel > 0.001;
        const int semis = lead >= 0 ? intervalSemis (lead, v.interval, p.tune.harmonyMask) : intervalSemis (60, v.interval, 0xAB5);
        const float x = cx + (float) v.pan * 370.0f + (std::abs (v.pan) < 0.2 ? (k == 0 ? -110.0f : 110.0f) : 0.0f);
        const float y = cy - (float) semis * 7.0f;
        g.setColour ((k == 0 ? col::violet : col::amber).withAlpha (on ? 0.5f : 0.15f));
        g.drawLine (cx, cy, x, y, 1.2f);
        orb (x, y, 20.0f + 20.0f * (float) (v.level * p.tune.harmonyLevel), k == 0 ? col::violet : col::amber,
             lead >= 0 ? noteName (lead + semis) : juce::String (k == 0 ? "A" : "B"), intervalNames()[v.interval], on);
    }
    orb (cx, cy, 40.0f, col::cyan, lead >= 0 ? noteName (lead) : juce::String ("TU"), "Voz principal", true);
    g.setColour (col::text); g.setFont (font (13.0f, true));
    g.drawText (keyNames()[juce::roundToInt (proc.value ("tune_key"))] + " " + scaleNames()[juce::roundToInt (proc.value ("tune_scale"))],
                20, 14, 300, 18, juce::Justification::centredLeft);
    g.setColour (col::dim); g.setFont (font (11.0f));
    g.drawText (p.tune.harmonyOn ? "Las voces siguen tu tonalidad" : "Coros apagados: enciende la etapa 2", 20, 32, 340, 16, juce::Justification::centredLeft);
}

void Visor::updatePreampCurve()
{
    const int colour = juce::roundToInt (proc.value ("pre_color"));
    const float drive = proc.value ("pre_drive") * 0.01f;
    const double key = colour * 1000.0 + drive * 100.0;
    if (key == preKey) return;
    preKey = key;
    tvc::PreampStage st;
    st.prepare (96000.0);
    st.set (colourType (colour), drive * 24.0f, 0.5f, drive * 3.0f);
    const int period = 240;
    std::array<float, 240> out {};
    for (int i = 0; i < period * 30; ++i)
    {
        const float x = 0.7f * std::sin (juce::MathConstants<float>::twoPi * (float) i / (float) period);
        const float y = st.process (x, 0);
        if (i >= period * 29) { out[(size_t) (i % period)] = y; preCurve[(size_t) (i % period)] = { x, y }; }
    }
    float first = 1.0e-9f;
    for (int h = 1; h <= 8; ++h)
    {
        float re = 0.0f, im = 0.0f;
        for (int i = 0; i < period; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) (h * i) / (float) period;
            re += out[(size_t) i] * std::cos (a); im += out[(size_t) i] * std::sin (a);
        }
        const float m = std::sqrt (re * re + im * im);
        if (h == 1) first = juce::jmax (m, 1.0e-9f);
        preHarm[(size_t) (h - 1)] = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (m / first, -80.0f) + 80.0f) / 80.0f);
    }
}

void Visor::paintPreamp (juce::Graphics& g)
{
    updatePreampCurve();
    const juce::Rectangle<float> sq (60.0f, 24.0f, 236.0f, 236.0f);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawRect (sq); g.drawLine (sq.getX(), sq.getCentreY(), sq.getRight(), sq.getCentreY()); g.drawLine (sq.getCentreX(), sq.getY(), sq.getCentreX(), sq.getBottom());
    g.drawLine (sq.getX(), sq.getBottom(), sq.getRight(), sq.getY());
    juce::Path c;
    for (size_t i = 0; i <= preCurve.size(); ++i)
    {
        const auto pt = preCurve[i % preCurve.size()];
        const float x = sq.getCentreX() + pt.x * sq.getWidth() * 0.62f, y = sq.getCentreY() - juce::jlimit (-0.8f, 0.8f, pt.y) * sq.getHeight() * 0.62f;
        if (i == 0) c.startNewSubPath (x, y); else c.lineTo (x, y);
    }
    g.setColour (col::amber.withAlpha (0.25f)); g.strokePath (c, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved));
    g.setColour (col::amber); g.strokePath (c, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved));

    for (int h = 0; h < 8; ++h)
    {
        const float x = 420.0f + h * 62.0f, height = preHarm[(size_t) h] * 190.0f;
        g.setColour (col::screenEdge); g.fillRoundedRectangle (x, 50.0f, 30.0f, 190.0f, 4.0f);
        g.setGradientFill (juce::ColourGradient (col::amber, x, 50.0f, col::violet, x, 240.0f, false));
        g.fillRoundedRectangle (x, 240.0f - height, 30.0f, height, 4.0f);
        g.setColour (col::dim); g.setFont (font (11.0f));
        g.drawText (h == 0 ? juce::String ("Voz") : juce::String (h + 1), (int) x - 10, 246, 50, 16, juce::Justification::centred);
    }
    g.setColour (col::text); g.setFont (font (14.0f, true));
    g.drawText (juce::String (u8 ("Color ")) + colourNames()[juce::roundToInt (proc.value ("pre_color"))], 420, 18, 300, 20, juce::Justification::centredLeft);
    g.setColour (col::dim); g.setFont (font (11.0f));
    g.drawText (u8 ("arm\xc3\xb3nicos que a\xc3\xb1""ade"), 640, 20, 270, 16, juce::Justification::centredRight);
}

juce::Rectangle<float> Visor::eqArea() const { return { 40.0f, 16.0f, 912.0f, 244.0f }; }
float Visor::eqX (double f) const { const auto a = eqArea(); return a.getX() + a.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); }
double Visor::eqF (float x) const { const auto a = eqArea(); return 20.0 * std::pow (1000.0, (double) juce::jlimit (0.0f, 1.0f, (x - a.getX()) / a.getWidth())); }
float Visor::eqY (double db) const { const auto a = eqArea(); return a.getCentreY() - (float) (db / 18.0) * a.getHeight() * 0.5f; }

juce::Point<float> Visor::eqPoint (int i) const
{
    if (i == 0) return { eqX (juce::jmax (20.0f, proc.value ("eq_hp"))), eqY (0.0) };
    if (i == 6) return { eqX (proc.value ("eq_lp")), eqY (0.0) };
    const juce::String n (i);
    return { eqX (proc.value (("eq" + n + "_f").toRawUTF8())), eqY (proc.value (("eq" + n + "_g").toRawUTF8())) };
}

void Visor::drawSpectrum (juce::Graphics& g, juce::Rectangle<float> a, float f0, float f1, juce::Colour c)
{
    juce::Path s;
    s.startNewSubPath (a.getX(), a.getBottom());
    for (int b = 0; b < bins; ++b)
    {
        const double f = 20.0 * std::pow (1000.0, (b + 0.5) / bins);
        if (f < f0 || f > f1) continue;
        const float x = a.getX() + a.getWidth() * (float) (std::log (f / f0) / std::log (f1 / f0));
        s.lineTo (x, a.getBottom() - spec[(size_t) b] * a.getHeight());
    }
    s.lineTo (a.getRight(), a.getBottom());
    s.closeSubPath();
    g.setGradientFill (juce::ColourGradient (c.withAlpha (0.34f), 0.0f, a.getY(), c.withAlpha (0.03f), 0.0f, a.getBottom(), false));
    g.fillPath (s);
}

void Visor::paintEq (juce::Graphics& g)
{
    const auto a = eqArea();
    drawSpectrum (g, a, 20.0f, 20000.0f, col::violet);
    g.setFont (font (10.0f));
    for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
    {
        g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawVerticalLine ((int) eqX (f), a.getY(), a.getBottom());
        g.setColour (col::dim); g.drawText (f >= 1000.0 ? juce::String (f / 1000.0, 0) + "k" : juce::String ((int) f), (int) eqX (f) - 20, (int) a.getBottom() + 4, 40, 12, juce::Justification::centred);
    }
    for (int db : { -12, -6, 0, 6, 12 })
    {
        g.setColour (juce::Colours::white.withAlpha (db == 0 ? 0.18f : 0.07f)); g.drawHorizontalLine ((int) eqY (db), a.getX(), a.getRight());
        g.setColour (col::dim); g.drawText ((db > 0 ? "+" : "") + juce::String (db), 6, (int) eqY (db) - 6, 30, 12, juce::Justification::centredRight);
    }
    const auto p = proc.readParams();
    const double sr = proc.sampleRateNow();
    juce::Path curve;
    for (int i = 0; i <= 320; ++i)
    {
        const double f = 20.0 * std::pow (1000.0, i / 320.0);
        const float y = juce::jlimit (a.getY(), a.getBottom(), eqY (p.eqOn ? Chain::eqResponseDb (p, juce::jmin (f, sr * 0.49), sr) : 0.0));
        if (i == 0) curve.startNewSubPath (eqX (f), y); else curve.lineTo (eqX (f), y);
    }
    g.setColour (col::cyan.withAlpha (0.22f)); g.strokePath (curve, juce::PathStrokeType (6.0f));
    g.setColour (col::cyan); g.strokePath (curve, juce::PathStrokeType (2.0f));
    for (int i = 0; i < 7; ++i)
    {
        const auto pt = eqPoint (i);
        const auto c = (i == 0 || i == 6) ? col::amber : col::cyan;
        g.setColour (juce::Colour (0xff0d1122)); g.fillEllipse (pt.x - 10.0f, pt.y - 10.0f, 20.0f, 20.0f);
        g.setColour (c); g.drawEllipse (pt.x - 10.0f, pt.y - 10.0f, 20.0f, 20.0f, dragPoint == i ? 3.0f : 1.6f);
        g.setFont (font (10.0f, true));
        g.drawText (i == 0 ? "C" : i == 6 ? "A" : juce::String (i), (int) pt.x - 10, (int) pt.y - 7, 20, 14, juce::Justification::centred);
    }
    g.setColour (col::dim); g.setFont (font (10.5f));
    g.drawText ("Arrastra los puntos. Rueda del mouse: ancho. Doble clic: a cero.", 500, 20, 446, 14, juce::Justification::centredRight);
}

void Visor::paintControl (juce::Graphics& g)
{
    const auto p = proc.readParams();
    // curva de compresion (entrada -> salida)
    const juce::Rectangle<float> sq (50.0f, 26.0f, 230.0f, 230.0f);
    const int mode = compMode (p.comp);
    const auto& d = v3x::kDyn[mode];
    const float pct = p.compAmt * compRange;
    const float tA = d.a.thr + v3x::Dynamics::interp (v3x::kCompDA, pct), tB = d.b.thr + v3x::Dynamics::interp (v3x::kCompDB, pct);
    g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawRect (sq);
    for (int i = 1; i < 4; ++i)
    {
        g.drawVerticalLine ((int) (sq.getX() + sq.getWidth() * i / 4), sq.getY(), sq.getBottom());
        g.drawHorizontalLine ((int) (sq.getY() + sq.getHeight() * i / 4), sq.getX(), sq.getRight());
    }
    g.drawLine (sq.getX(), sq.getBottom(), sq.getRight(), sq.getY());
    juce::Path c;
    for (int i = 0; i <= 120; ++i)
    {
        const float in = -60.0f + i * 0.5f;
        const float ga = v3x::Dynamics::gc (in, tA, d.a.ratio, d.a.knee);
        const float out = in - (p.compOn ? ga + v3x::Dynamics::gc (in - ga, tB, d.b.ratio, d.b.knee) : 0.0f);
        const float x = sq.getX() + sq.getWidth() * i / 120.0f, y = sq.getBottom() - juce::jlimit (0.0f, 1.0f, (out + 60.0f) / 60.0f) * sq.getHeight();
        if (i == 0) c.startNewSubPath (x, y); else c.lineTo (x, y);
    }
    g.setColour (col::red.withAlpha (0.25f)); g.strokePath (c, juce::PathStrokeType (6.0f));
    g.setColour (col::red); g.strokePath (c, juce::PathStrokeType (2.0f));
    g.setColour (col::text); g.setFont (font (13.0f, true));
    g.drawText (compNames()[p.comp], (int) sq.getX() + 8, (int) sq.getY() + 6, 150, 16, juce::Justification::centredLeft);

    // historia de la reduccion
    const juce::Rectangle<float> h (320.0f, 26.0f, 530.0f, 230.0f);
    g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawRect (h);
    juce::Path gr;
    gr.startNewSubPath (h.getX(), h.getY());
    const int N = (int) grHist.size();
    for (int i = 0; i < N; ++i)
        gr.lineTo (h.getX() + h.getWidth() * (float) i / (float) (N - 1), h.getY() + juce::jlimit (0.0f, 1.0f, grHist[(size_t) ((grPos + i) % N)] / 24.0f) * h.getHeight());
    gr.lineTo (h.getRight(), h.getY()); gr.closeSubPath();
    g.setColour (col::red.withAlpha (0.35f)); g.fillPath (gr);
    g.setColour (col::dim); g.setFont (font (10.5f));
    for (int db : { 6, 12, 18 }) g.drawText ("-" + juce::String (db) + " dB", (int) h.getRight() - 48, (int) (h.getY() + h.getHeight() * db / 24.0f) - 6, 44, 12, juce::Justification::centredRight);
    g.drawText (u8 ("Cu\xc3\xa1nto baja el compresor"), (int) h.getX() + 8, (int) h.getBottom() - 20, 220, 14, juce::Justification::centredLeft);

    auto vbar = [&] (float x, float v, const juce::String& name, juce::Colour cl)
    {
        g.setColour (col::screenEdge); g.fillRoundedRectangle (x, 40.0f, 18.0f, 190.0f, 4.0f);
        g.setColour (cl); g.fillRoundedRectangle (x, 40.0f, 18.0f, 190.0f * juce::jlimit (0.0f, 1.0f, v), 4.0f);
        g.setColour (col::dim); g.setFont (font (10.5f));
        g.drawText (name, (int) x - 18, 238, 54, 14, juce::Justification::centred);
    };
    vbar (874.0f, proc.chain.meters.deess.load() / 16.0f, "De-ess", col::amber);
    vbar (932.0f, -proc.chain.meters.gate.load() / 40.0f, "Puerta", col::violet);
}

void Visor::paintAir (juce::Graphics& g)
{
    const juce::Rectangle<float> a (40.0f, 20.0f, 912.0f, 240.0f);
    drawSpectrum (g, a, 1000.0f, 20000.0f, juce::Colour (0xffbfe9ff));
    const auto p = proc.readParams();
    auto xOf = [&] (double f) { return a.getX() + a.getWidth() * (float) (std::log (f / 1000.0) / std::log (20.0)); };
    g.setFont (font (10.0f));
    for (double f : { 2000.0, 5000.0, 10000.0, 16000.0 })
    {
        g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawVerticalLine ((int) xOf (f), a.getY(), a.getBottom());
        g.setColour (col::dim); g.drawText (juce::String (f / 1000.0, 0) + "k", (int) xOf (f) - 20, (int) a.getBottom() + 4, 40, 12, juce::Justification::centred);
    }
    tvc::Biquad shelf;
    const double sr = proc.sampleRateNow();
    shelf.setHighShelf (sr, juce::jmin ((double) p.airFreq, sr * 0.45), p.airOn ? p.shine : 0.0f);
    juce::Path c;
    for (int i = 0; i <= 200; ++i)
    {
        const double f = 1000.0 * std::pow (20.0, i / 200.0), w = juce::MathConstants<double>::twoPi * juce::jmin (f, sr * 0.49) / sr;
        const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
        const auto h = ((double) shelf.b0 + (double) shelf.b1 * z1 + (double) shelf.b2 * z2) / (1.0 + (double) shelf.a1 * z1 + (double) shelf.a2 * z2);
        const float y = a.getCentreY() - (float) (20.0 * std::log10 (std::abs (h) + 1.0e-9)) / 12.0f * a.getHeight() * 0.42f;
        if (i == 0) c.startNewSubPath (xOf (f), y); else c.lineTo (xOf (f), y);
    }
    g.setColour (juce::Colour (0xffbfe9ff)); g.strokePath (c, juce::PathStrokeType (2.0f));
    // la seda: destellos sobre los agudos
    if (p.airOn && p.silk > 0.001f)
    {
        juce::Random rnd (99);
        const int count = (int) (p.silk * 140.0f);
        for (int i = 0; i < count; ++i)
        {
            const float x = xOf (8000.0) + rnd.nextFloat() * (a.getRight() - xOf (8000.0)), y = a.getY() + 30.0f + rnd.nextFloat() * (a.getHeight() - 60.0f);
            const float s = 1.0f + rnd.nextFloat() * 2.6f;
            g.setColour (juce::Colours::white.withAlpha (0.2f + rnd.nextFloat() * 0.5f));
            g.fillEllipse (x, y, s, s);
        }
    }
    g.setColour (col::text); g.setFont (font (13.0f, true));
    g.drawText (u8 ("Seda: brillo nuevo arriba. Destello: sube lo que ya est\xc3\xa1."), 56, 26, 460, 18, juce::Justification::centredLeft);
}

void Visor::paintSpace (juce::Graphics& g)
{
    const auto p = proc.readParams();
    const juce::Rectangle<float> a (50.0f, 30.0f, 890.0f, 220.0f);
    const double seconds = 4.0;
    auto xOf = [&] (double t) { return a.getX() + a.getWidth() * (float) (t / seconds); };
    g.setFont (font (10.0f));
    for (int s = 0; s <= 4; ++s)
    {
        g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawVerticalLine ((int) xOf (s), a.getY(), a.getBottom());
        g.setColour (col::dim); g.drawText (juce::String (s) + " s", (int) xOf (s) - 20, (int) a.getBottom() + 6, 40, 12, juce::Justification::centred);
    }
    g.setColour (col::cyan); g.fillRect (xOf (0.0), a.getBottom() - a.getHeight(), 3.0f, a.getHeight());
    if (p.spaceOn && p.revAmt > 0.001f)
    {
        const auto& m = v3x::kRev[roomMode (p.room)];
        const double rt = juce::jlimit (0.1, 30.0, (double) m.rt[1] * 0.3 * std::pow (6.7, (double) p.revLen));
        juce::Path tail;
        tail.startNewSubPath (xOf (0.02), a.getBottom());
        for (int i = 0; i <= 200; ++i)
        {
            const double t = 0.02 + i / 200.0 * (seconds - 0.02);
            tail.lineTo (xOf (t), a.getBottom() - a.getHeight() * (float) (std::sqrt (p.revAmt) * std::pow (10.0, -1.5 * t / rt)));
        }
        tail.lineTo (xOf (seconds), a.getBottom()); tail.closeSubPath();
        g.setGradientFill (juce::ColourGradient (col::violet.withAlpha (0.55f), a.getX(), 0.0f, col::violet.withAlpha (0.05f), a.getRight(), 0.0f, false));
        g.fillPath (tail);
        g.setColour (col::text); g.setFont (font (13.0f, true));
        g.drawText (roomNames()[p.room] + "  " + juce::String (rt, 1) + " s", 560, 36, 370, 18, juce::Justification::centredRight);
    }
    if (p.spaceOn && p.dlyAmt > 0.001f)
    {
        const double step = juce::jmin (2.2, 60.0 / juce::jmax (40.0, p.bpm) * divBeats (p.dlyDiv));
        float amp = std::sqrt (p.dlyAmt);
        for (int k = 1; k * step < seconds && amp > 0.02f && k < 40; ++k)
        {
            const float x = xOf (k * step), h = a.getHeight() * amp;
            const bool left = k % 2 == 1;
            const auto c = ! p.dlyPing ? col::cyan : left ? col::cyan : col::amber;
            g.setColour (c.withAlpha (0.35f)); g.fillRoundedRectangle (x - 4.0f, a.getBottom() - h, 8.0f, h, 3.0f);
            g.setColour (c); g.fillEllipse (x - 6.0f, a.getBottom() - h - 6.0f, 12.0f, 12.0f);
            amp *= p.dlyFb * 0.9f;
        }
        g.setColour (col::cyan); g.setFont (font (12.0f));
        g.drawText ("Eco " + divNames()[p.dlyDiv] + " a " + juce::String (juce::roundToInt (p.bpm)) + " BPM", 560, 56, 370, 16, juce::Justification::centredRight);
    }
    g.setColour (col::dim); g.setFont (font (11.0f));
    g.drawText (u8 ("Tu voz"), 58, 34, 80, 14, juce::Justification::centredLeft);
}

void Visor::paintFx (juce::Graphics& g)
{
    const auto p = proc.readParams();
    const float y = 140.0f;
    g.setColour (col::green.withAlpha (p.fxOn ? 0.6f : 0.2f)); g.drawLine (60.0f, y, 930.0f, y, 2.0f);
    auto end = [&] (float x, const juce::String& t)
    {
        g.setColour (juce::Colour (0xff101427)); g.fillEllipse (x - 34.0f, y - 34.0f, 68.0f, 68.0f);
        g.setColour (col::cyan); g.drawEllipse (x - 34.0f, y - 34.0f, 68.0f, 68.0f, 1.6f);
        g.setColour (col::text); g.setFont (font (13.0f, true)); g.drawText (t, (int) x - 34, (int) y - 9, 68, 18, juce::Justification::centred);
    };
    end (68.0f, "VOZ");
    end (924.0f, "SALE");
    for (int k = 0; k < numFxSlots; ++k)
    {
        const auto& f = p.fx[(size_t) k];
        const bool on = p.fxOn && f.type != fxNone;
        const juce::Rectangle<float> r (160.0f + k * 236.0f, 66.0f, 196.0f, 148.0f);
        g.setColour (juce::Colour (0xff101427)); g.fillRoundedRectangle (r, 14.0f);
        if (on) { g.setColour (col::green.withAlpha (0.10f + 0.18f * f.amt)); g.fillRoundedRectangle (r, 14.0f); }
        g.setColour (on ? col::green : col::screenEdge.brighter (0.4f)); g.drawRoundedRectangle (r, 14.0f, 1.6f);
        g.setColour (col::dim); g.setFont (font (11.0f, true));
        g.drawText ("ESPACIO " + juce::String (k + 1), r.withHeight (22.0f).translated (0.0f, 10.0f), juce::Justification::centred);
        g.setColour (on ? col::text : col::dim); g.setFont (font (22.0f, true));
        g.drawFittedText (fxNames()[f.type], r.toNearestInt().reduced (8, 40), juce::Justification::centred, 2);
        auto bar = juce::Rectangle<float> (r.getX() + 24.0f, r.getBottom() - 26.0f, r.getWidth() - 48.0f, 6.0f);
        g.setColour (col::screenEdge); g.fillRoundedRectangle (bar, 3.0f);
        g.setColour (col::green.withAlpha (on ? 1.0f : 0.25f)); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * f.amt), 3.0f);
    }
    g.setColour (col::dim); g.setFont (font (11.0f));
    g.drawText (u8 ("La voz pasa por los tres espacios en orden. Elige una combinaci\xc3\xb3n lista abajo."), 200, 236, 592, 16, juce::Justification::centred);
}

void Visor::mouseDown (const juce::MouseEvent& e)
{
    const auto pos = e.position;
    if (stage == 0)
    {
        for (int k = 0; k < 12; ++k)
            if (keyRect (k).contains (pos))
            {
                int mask = proc.readParams().tune.mask ^ (1 << k);
                if (mask == 0) return;
                proc.setValue ("tune_mask", (float) mask);
                proc.setValue ("tune_custom", 1.0f);
                repaint();
                return;
            }
    }
    if (stage == 3)
    {
        dragPoint = -1;
        float best = 18.0f;
        for (int i = 0; i < 7; ++i)
        {
            const float d = eqPoint (i).getDistanceFrom (pos);
            if (d < best) { best = d; dragPoint = i; }
        }
        if (dragPoint >= 0)
        {
            const juce::String n (dragPoint);
            auto begin = [this] (const juce::String& id) { if (auto* prm = proc.apvts.getParameter (id)) prm->beginChangeGesture(); };
            if (dragPoint == 0) begin ("eq_hp");
            else if (dragPoint == 6) begin ("eq_lp");
            else { begin ("eq" + n + "_f"); begin ("eq" + n + "_g"); }
        }
    }
}

void Visor::mouseDrag (const juce::MouseEvent& e)
{
    if (stage != 3 || dragPoint < 0) return;
    auto set = [this] (const juce::String& id, float v)
    {
        if (auto* prm = proc.apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    const float f = (float) eqF (e.position.x);
    const auto a = eqArea();
    const float db = juce::jlimit (-15.0f, 15.0f, (a.getCentreY() - e.position.y) / (a.getHeight() * 0.5f) * 18.0f);
    const juce::String n (dragPoint);
    if (dragPoint == 0) set ("eq_hp", f);
    else if (dragPoint == 6) set ("eq_lp", f);
    else { set ("eq" + n + "_f", f); set ("eq" + n + "_g", db); }
}

void Visor::mouseUp (const juce::MouseEvent&)
{
    if (dragPoint < 0) return;
    const juce::String n (dragPoint);
    auto stop = [this] (const juce::String& id) { if (auto* prm = proc.apvts.getParameter (id)) prm->endChangeGesture(); };
    if (dragPoint == 0) stop ("eq_hp");
    else if (dragPoint == 6) stop ("eq_lp");
    else { stop ("eq" + n + "_f"); stop ("eq" + n + "_g"); }
    dragPoint = -1;
}

void Visor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (stage != 3) return;
    for (int i = 0; i < 7; ++i)
        if (eqPoint (i).getDistanceFrom (e.position) < 18.0f)
        {
            if (i == 0) proc.setValue ("eq_hp", 20.0f);
            else if (i == 6) proc.setValue ("eq_lp", 20000.0f);
            else proc.setValue ("eq" + juce::String (i) + "_g", 0.0f);
            return;
        }
}

void Visor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (stage != 3) return;
    for (int i = 2; i <= 4; ++i)
        if (eqPoint (i).getDistanceFrom (e.position) < 24.0f)
        {
            const juce::String id = "eq" + juce::String (i) + "_q";
            proc.setValue (id, juce::jlimit (0.3f, 8.0f, proc.value (id.toRawUTF8()) * (w.deltaY > 0 ? 1.12f : 0.89f)));
            return;
        }
}

//==============================================================================
Editor::Editor (Processor& p) : juce::AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (panel);
    panel.setBounds (0, 0, uiW, uiH);
    panel.painter = [this] (juce::Graphics& g) { paintPanel (g); };
    buildBackground();
    buildHeader();

    inKnob = std::make_unique<Knob> (proc.apvts, "in_gain", "Entrada", "dB", col::cyan);
    outKnob = std::make_unique<Knob> (proc.apvts, "out_gain", "Salida", "dB", col::cyan);
    mixKnob = std::make_unique<Knob> (proc.apvts, "mix", "Mezcla", "%", col::violet);
    safetyBtn = std::make_unique<Switch> (proc.apvts, "safety", "Protegido", col::green);
    panel.addAndMakeVisible (*inKnob); inKnob->setBounds (8, 306, 90, 98);
    panel.addAndMakeVisible (*outKnob); outKnob->setBounds (1102, 262, 90, 90);
    panel.addAndMakeVisible (*mixKnob); mixKnob->setBounds (1102, 356, 90, 90);
    panel.addAndMakeVisible (*safetyBtn); safetyBtn->setBounds (1108, 460, 78, 26);

    visor = std::make_unique<Visor> (proc);
    panel.addAndMakeVisible (*visor);
    visor->setBounds (104, 72, 992, 284);

    struct C { const char* power; const char* macro; const char* name; const char* unit; };
    static const C defs[8] { { "tune_on", "tune_speed", "Velocidad", "ms" }, { "har_on", "har_level", "Nivel", "%" },
                             { "pre_on", "pre_drive", "Empuje", "%" }, { "eq_on", "eq4_g", "Presencia", "dB" },
                             { "comp_on", "comp_amt", "Compresi\xc3\xb3n", "%" }, { "air_on", "air_silk", "Seda", "%" },
                             { "sp_on", "rev_amt", "Reverb", "%" }, { "fx_on", "fx_mix", "Cantidad", "%" } };
    for (int i = 0; i < 8; ++i)
    {
        cards[(size_t) i] = std::make_unique<StageCard> (proc, i, defs[i].power, defs[i].macro, u8 (defs[i].name), juce::String (defs[i].unit));
        cards[(size_t) i]->onSelect = [this] (int k) { selectStage (k); };
        panel.addAndMakeVisible (*cards[(size_t) i]);
        cards[(size_t) i]->setBounds (104 + i * 124 + (i * 4) / 7, 364, 120, 136);
    }
    buildDrawer();
    selectStage (proc.uiStage.load());

    setResizable (true, true);
    setResizeLimits (uiW * 3 / 5, uiH * 3 / 5, uiW * 2, uiH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) uiW / uiH);
    float s = proc.uiScale.load();
    if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        if (d->userArea.getHeight() > 0 && d->userArea.getHeight() < 840) s = juce::jmin (s, 0.85f);
    setSize (juce::roundToInt (uiW * s), juce::roundToInt (uiH * s));
    startTimerHz (30);
}

Editor::~Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Editor::resized()
{
    const float s = (float) getWidth() / (float) uiW;
    panel.setTransform (juce::AffineTransform::scale (s));
    panel.setBounds (0, 0, uiW, uiH);
    proc.uiScale.store (s);
}

void Editor::paint (juce::Graphics& g) { g.fillAll (col::chassisLow); }

void Editor::buildBackground()
{
    background = juce::Image (juce::Image::RGB, uiW * 2, uiH * 2, false);
    juce::Graphics g (background);
    g.addTransform (juce::AffineTransform::scale (2.0f));
    g.setGradientFill (juce::ColourGradient (col::chassisTop, 0.0f, 0.0f, col::chassisLow, 0.0f, (float) uiH, false));
    g.fillRect (0, 0, uiW, uiH);
    juce::Random rnd (77);
    for (int i = 0; i < 2600; ++i)   // metal cepillado
    {
        const float x = rnd.nextFloat() * uiW, y = rnd.nextFloat() * uiH, w = 30.0f + rnd.nextFloat() * 220.0f;
        g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.012f + rnd.nextFloat() * 0.03f));
        g.fillRect (x - w * 0.5f, y, w, 0.6f);
    }
    auto plate = [&] (juce::Rectangle<float> r)
    {
        g.setColour (juce::Colours::black.withAlpha (0.28f)); g.fillRoundedRectangle (r, 9.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawRoundedRectangle (r, 9.0f, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawRoundedRectangle (r.translated (0.0f, 1.2f), 9.0f, 1.0f);
    };
    plate ({ 8.0f, 72.0f, 88.0f, 428.0f });
    plate ({ 1104.0f, 72.0f, 88.0f, 428.0f });
    plate ({ 8.0f, 508.0f, 1184.0f, 244.0f });
    g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRect (0, 60, uiW, 2);
    g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillRect (0, 62, uiW, 1);
    auto screw = [&] (float x, float y)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb9bcc4), x - 4.0f, y - 4.0f, juce::Colour (0xff33363f), x + 4.0f, y + 4.0f, false));
        g.fillEllipse (x - 5.0f, y - 5.0f, 10.0f, 10.0f);
        g.setColour (juce::Colour (0xff1a1c22));
        g.drawLine (x - 3.0f, y - 1.5f, x + 3.0f, y + 1.5f, 1.4f);
        g.drawLine (x - 1.5f, y + 3.0f, x + 1.5f, y - 3.0f, 1.4f);
    };
    for (float x : { 10.0f, 1190.0f }) { screw (x, 10.0f); screw (x, 52.0f); }
    g.setColour (col::dim); g.setFont (font (11.0f, true));
    g.drawText ("A N A L O G H M", 26, 9, 200, 14, juce::Justification::centredLeft);
    g.setColour (col::text); g.setFont (font (27.0f, true));
    g.drawText ("TOP QUASAR", 24, 22, 220, 32, juce::Justification::centredLeft);
    g.setColour (col::cyan.withAlpha (0.9f)); g.fillRect (26, 54, 176, 2);
    g.setColour (col::dim); g.setFont (font (10.5f));
    g.drawFittedText ("ESTUDIO\nDE VOZ", 212, 20, 90, 30, juce::Justification::centredLeft, 2);
    g.setFont (font (10.5f, true));
    g.drawText ("ENTRADA", 8, 80, 88, 14, juce::Justification::centred);
    g.drawText ("SALIDA", 1104, 80, 88, 14, juce::Justification::centred);
}

void Editor::paintPanel (juce::Graphics& g)
{
    g.drawImage (background, juce::Rectangle<float> (0.0f, 0.0f, (float) uiW, (float) uiH));
    // linea de senal que une las etapas
    g.setColour (col::cyan.withAlpha (0.35f)); g.fillRect (100, 431, 1000, 2);
    drawMeter (g, { 45.0f, 102.0f, 14.0f, 192.0f }, inMeter);
    drawMeter (g, { 1141.0f, 102.0f, 14.0f, 152.0f }, outMeter);
    // conexion de la etapa elegida con su cajon
    if (current >= 0)
    {
        const auto c = cards[(size_t) current]->getBounds();
        g.setColour (stageColour[current]);
        g.fillRect (c.getX() + 14, 503, c.getWidth() - 28, 3);
        g.fillRect (c.getCentreX() - 1, c.getBottom(), 2, 3);
        g.setFont (font (13.0f, true));
        g.drawText (juce::String (current + 1) + "  " + stageNames()[current], 24, 515, 300, 18, juce::Justification::centredLeft);
    }
}

void Editor::fillPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    juce::String group;
    const auto& list = proc.presets();
    for (int i = 0; i < (int) list.size(); ++i)
    {
        const auto gname = juce::String::fromUTF8 (list[(size_t) i].group);
        if (gname != group) { group = gname; presetBox.addSectionHeading (group); }
        presetBox.addItem (juce::String::fromUTF8 (list[(size_t) i].name), i + 1);
    }
}

void Editor::buildHeader()
{
    fillPresetBox();
    presetBox.setTextWhenNothingSelected (proc.presetName);
    for (auto* c : std::initializer_list<juce::Component*> { &prevBtn, &presetBox, &nextBtn, &saveBtn, &loadBtn, &aBtn, &bBtn })
        panel.addAndMakeVisible (*c);
    prevBtn.setBounds (330, 17, 30, 28);
    presetBox.setBounds (364, 17, 320, 28);
    nextBtn.setBounds (688, 17, 30, 28);
    saveBtn.setBounds (728, 17, 74, 28);
    loadBtn.setBounds (806, 17, 62, 28);
    aBtn.setBounds (884, 17, 30, 28);
    bBtn.setBounds (916, 17, 30, 28);

    const int count = (int) proc.presets().size();
    presetBox.onChange = [this]
    {
        const int i = presetBox.getSelectedId() - 1;
        if (i >= 0 && i != proc.presetIndex) { proc.applyPreset (i); lastPreset = i; }
    };
    prevBtn.onClick = [this, count] { presetBox.setSelectedId ((juce::jmax (0, proc.presetIndex) + count - 1) % count + 1); };
    nextBtn.onClick = [this, count] { presetBox.setSelectedId ((proc.presetIndex + 1) % count + 1); };
    saveBtn.onClick = [this]
    {
        Processor::userFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Guardar preset", Processor::userFolder().getChildFile ("Mi voz.tqp"), "*.tqp");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (f != juce::File() && proc.saveUserPreset (f.withFileExtension ("tqp"))) lastPreset = -2;
                              });
    };
    loadBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Abrir preset", Processor::userFolder(), "*.tqp");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (f.existsAsFile() && proc.loadUserPreset (f)) lastPreset = -2;
                              });
    };
    for (auto* b : { &aBtn, &bBtn })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (1001);
        b->setColour (juce::TextButton::buttonOnColourId, col::amber);
    }
    (proc.slot() == 0 ? aBtn : bBtn).setToggleState (true, juce::dontSendNotification);
    aBtn.onClick = [this] { proc.switchSlot (0); };
    bBtn.onClick = [this] { proc.switchSlot (1); };

    directBtn = std::make_unique<Switch> (proc.apvts, "direct", "DIRECTO", col::green);
    bypassBtn = std::make_unique<Switch> (proc.apvts, "bypass", "APAGAR", col::red);
    panel.addAndMakeVisible (*directBtn); directBtn->setBounds (986, 17, 92, 28);
    panel.addAndMakeVisible (*bypassBtn); bypassBtn->setBounds (1086, 17, 88, 28);
}

void Editor::place (int stage, juce::Component& c, int x, int y, int w, int h)
{
    juce::ignoreUnused (stage);
    panel.addChildComponent (c);
    c.setBounds (x, y, w, h);
}

void Editor::buildDrawer()
{
    auto& s = proc.apvts;
    auto add = [this] (int stage, std::unique_ptr<juce::Component> c, int x, int y, int w, int h)
    {
        place (stage, *c, x, y, w, h);
        drawer.emplace_back (stage, std::move (c));
    };
    auto knob = [&] (int st, const char* id, const char* name, const char* unit, int x, int y, int w = 100, int h = 100)
    { add (st, std::make_unique<Knob> (s, id, u8 (name), unit, stageColour[st]), x, y, w, h); };
    auto pick = [&] (int st, const char* id, const char* name, int x, int y, int w = 170)
    { add (st, std::make_unique<Pick> (s, id, u8 (name)), x, y, w, 48); };
    auto sw = [&] (int st, const char* id, const char* name, int x, int y, int w = 150)
    { add (st, std::make_unique<Switch> (s, id, u8 (name), stageColour[st]), x, y, w, 30); };

    const int r1 = 540, r2 = 644;
    // 1 afinacion
    pick (0, "tune_key", "Tonalidad", 24, r1 + 18, 110);
    pick (0, "tune_scale", "Escala", 144, r1 + 18, 180);
    sw (0, "tune_custom", "Notas a mano", 26, r2 + 24, 150);
    knob (0, "tune_speed", "Velocidad", "ms", 350, r1 + 40);
    knob (0, "tune_amount", "Cantidad", "%", 466, r1 + 40);
    knob (0, "tune_human", "Humano", "%", 582, r1 + 40);
    knob (0, "tune_flex", "Margen", "%", 698, r1 + 40);
    knob (0, "tune_vibrato", "Vibrato", "%", 814, r1 + 40);
    knob (0, "tune_formant", "Formante", "st", 930, r1 + 40);
    // 2 coros
    pick (1, "har_a_int", "Voz A", 24, r1 + 10);
    knob (1, "har_a_lvl", "Nivel A", "%", 204, r1);
    knob (1, "har_a_pan", "Paneo A", "pan", 310, r1);
    pick (1, "har_b_int", "Voz B", 24, r2 + 10);
    knob (1, "har_b_lvl", "Nivel B", "%", 204, r2);
    knob (1, "har_b_pan", "Paneo B", "pan", 310, r2);
    knob (1, "har_level", "Nivel coros", "%", 470, r1 + 40);
    knob (1, "har_spread", "Humanizar", "%", 586, r1 + 40);
    knob (1, "dbl_mix", "Doble", "%", 750, r1 + 40);
    knob (1, "dbl_width", "Ancho doble", "%", 866, r1 + 40);
    // 3 previo
    pick (2, "pre_color", "Color", 60, r1 + 60, 220);
    knob (2, "pre_drive", "Empuje", "%", 360, r1 + 24, 130, 150);
    knob (2, "pre_body", "Cuerpo", "dB", 540, r1 + 24, 130, 150);
    knob (2, "pre_bright", "Brillo", "dB", 720, r1 + 24, 130, 150);
    // 4 tono
    {
        const int top = 534, mid = 606, low = 678;
        knob (3, "eq_hp", "Corte graves", "hp", 60, mid, 100, 72);
        knob (3, "eq1_g", "1 Graves", "dB", 230, top, 100, 72);
        knob (3, "eq1_f", "Frecuencia", "Hz", 230, mid, 100, 72);
        const char* names[3][3] { { "2 Cuerpo", "eq2_g", "eq2_f" }, { "3 Medios", "eq3_g", "eq3_f" }, { "4 Presencia", "eq4_g", "eq4_f" } };
        const char* qs[3] { "eq2_q", "eq3_q", "eq4_q" };
        for (int b = 0; b < 3; ++b)
        {
            const int x = 390 + b * 160;
            knob (3, names[b][1], names[b][0], "dB", x, top, 100, 72);
            knob (3, names[b][2], "Frecuencia", "Hz", x, mid, 100, 72);
            knob (3, qs[b], "Ancho", "q", x, low, 100, 72);
        }
        knob (3, "eq5_g", "5 Brillo", "dB", 870, top, 100, 72);
        knob (3, "eq5_f", "Frecuencia", "Hz", 870, mid, 100, 72);
        knob (3, "eq_lp", "Corte agudos", "lp", 1040, mid, 100, 72);
    }
    // 5 control
    pick (4, "comp_char", "Car\xc3\xa1""cter", 24, r1 + 24);
    knob (4, "comp_amt", "Compresi\xc3\xb3n", "%", 220, r1 + 30, 120, 130);
    knob (4, "comp_color", "Claro / oscuro", "%", 360, r1 + 40);
    knob (4, "ds_amt", "De-esser", "%", 540, r1 + 40);
    knob (4, "ds_freq", "Zona de la S", "Hz", 656, r1 + 40);
    knob (4, "tape", "Cinta", "%", 850, r1 + 40);
    knob (4, "gate", "Puerta", "gate", 1010, r1 + 40);
    // 6 aire
    knob (5, "air_silk", "Seda", "%", 340, r1 + 24, 130, 150);
    knob (5, "air_shine", "Destello", "dB", 530, r1 + 24, 130, 150);
    knob (5, "air_freq", "Altura", "Hz", 720, r1 + 24, 130, 150);
    // 7 espacio
    pick (6, "rev_room", "Sala", 24, r1 + 10);
    knob (6, "rev_amt", "Reverb", "%", 210, r1);
    knob (6, "rev_len", "Largo", "%", 320, r1);
    knob (6, "rev_tone", "Color", "%", 430, r1);
    pick (6, "dly_div", "Tiempo del eco", 24, r2 + 10);
    knob (6, "dly_amt", "Eco", "%", 210, r2);
    knob (6, "dly_fb", "Repeticiones", "%", 320, r2);
    sw (6, "dly_ping", "Ida y vuelta", 436, r2 + 40, 110);
    knob (6, "duck", "Agacharse", "%", 640, r1 + 40);
    knob (6, "sp_width", "Ancho", "%", 760, r1 + 40);
    // 8 efectos
    for (int k = 0; k < 3; ++k)
    {
        static const char* types[3] { "fx1_type", "fx2_type", "fx3_type" };
        static const char* amts[3] { "fx1_amt", "fx2_amt", "fx3_amt" };
        const int x = 40 + k * 250;
        add (7, std::make_unique<Pick> (s, types[k], "Espacio " + juce::String (k + 1)), x, r1 + 10, 180, 48);
        knob (7, amts[k], "Cantidad", "%", x + 40, r2 - 8);
    }
    {
        auto list = std::make_unique<juce::ComboBox>();
        for (int i = 0; i < (int) fxCombos().size(); ++i) list->addItem (juce::String::fromUTF8 (fxCombos()[(size_t) i].name), i + 1);
        list->setTextWhenNothingSelected ("Combinaciones listas");
        auto* raw = list.get();
        raw->onChange = [this, raw] { if (raw->getSelectedId() > 0) proc.applyFxCombo (raw->getSelectedId() - 1); };
        add (7, std::move (list), 820, r1 + 30, 230, 30);
        knob (7, "fx_mix", "Todo", "%", 1070, r1 + 40);
    }
}

void Editor::selectStage (int k)
{
    k = juce::jlimit (0, 7, k);
    if (k == current) return;
    current = k;
    proc.uiStage.store (k);
    visor->stage = k;
    for (int i = 0; i < 8; ++i) { cards[(size_t) i]->selected = i == k; cards[(size_t) i]->repaint(); }
    for (auto& d : drawer) d.second->setVisible (d.first == k);
    visor->repaint();
    panel.repaint();
}

void Editor::timerCallback()
{
    const auto& m = proc.chain.meters;
    const float in = (float) meterPos (m.inPk.load()), out = (float) meterPos (m.outPk.load());
    inMeter = in > inMeter ? in : inMeter * 0.9f;
    outMeter = out > outMeter ? out : outMeter * 0.9f;
    panel.repaint (38, 96, 28, 204);
    panel.repaint (1134, 96, 28, 164);

    const auto p = proc.readParams();
    const bool voiced = proc.chain.tuneMeters (p.direct).voiced.load();
    const float live = inMeter > 0.15f ? 1.0f : 0.0f;
    const float act[8] { p.tuneOn && voiced ? 1.0f : 0.0f,
                         p.tune.harmonyOn && voiced ? (float) p.tune.harmonyLevel : 0.0f,
                         p.preOn ? inMeter * (0.4f + p.drive * 0.6f) : 0.0f,
                         p.eqOn ? inMeter : 0.0f,
                         m.gr.load() / 14.0f,
                         p.airOn ? live * (0.3f + p.silk * 0.7f) : 0.0f,
                         p.spaceOn ? outMeter * juce::jmax (p.revAmt, p.dlyAmt) * 1.6f : 0.0f,
                         p.fxOn && (p.fx[0].type + p.fx[1].type + p.fx[2].type) > 0 ? outMeter : 0.0f };
    for (int i = 0; i < 8; ++i)
    {
        cards[(size_t) i]->activity = act[i];
        cards[(size_t) i]->repaint (0, 24, cards[(size_t) i]->getWidth(), 10);
    }
    if (lastPreset != proc.presetIndex)
    {
        lastPreset = proc.presetIndex;
        if (proc.presetIndex >= 0) presetBox.setSelectedId (proc.presetIndex + 1, juce::dontSendNotification);
        else { presetBox.setSelectedId (0, juce::dontSendNotification); presetBox.setText (proc.presetName, juce::dontSendNotification); }
    }
    visor->tick();
}
} // namespace qz
