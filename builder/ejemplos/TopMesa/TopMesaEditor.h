#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopMesaProcessor.h"

// ================================================================================
// LookAndFeel personalizado para perillas rotativas
// ================================================================================
class TopMesaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TopMesaLookAndFeel() = default;

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
        auto centre = bounds.getCentre();

        // Circulo de fondo
        g.setColour (juce::Colour (0xff1a1d22));
        g.fillEllipse (bounds);
        g.setColour (juce::Colour (0xff3a4048));
        g.drawEllipse (bounds, 1.0f);

        // Riel del arco
        juce::Path backgroundArc;
        backgroundArc.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0.0f,
                                     rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff2a2f36));
        g.strokePath (backgroundArc, juce::PathStrokeType (6.0f));

        // Arco de valor con color de acento
        auto accent = slider.getProperties().contains ("accent")
                        ? juce::Colour ((juce::uint32) (juce::int64) slider.getProperties()["accent"])
                        : juce::Colour (0xffe8dcc2);
        
        bool bipolar = slider.getProperties().contains ("bipolar") && slider.getProperties()["bipolar"];
        auto centreAngle = (rotaryStartAngle + rotaryEndAngle) / 2.0f;
        auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        juce::Path valueArc;
        if (bipolar)
        {
            // Arco desde el centro hasta el valor
            if (angle >= centreAngle)
                valueArc.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0.0f, centreAngle, angle, true);
            else
                valueArc.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0.0f, angle, centreAngle, true);
        }
        else
        {
            // Arco desde el inicio hasta el valor
            valueArc.addCentredArc (centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0.0f, rotaryStartAngle, angle, true);
        }
        g.setColour (accent);
        g.strokePath (valueArc, juce::PathStrokeType (6.0f));

        // Linea indicadora (marfil)
        auto lineLength = radius - 10.0f;
        auto indicatorAngle = angle;
        auto x1 = centre.x + std::sin (indicatorAngle) * (radius - 14.0f);
        auto y1 = centre.y - std::cos (indicatorAngle) * (radius - 14.0f);
        auto x2 = centre.x + std::sin (indicatorAngle) * lineLength;
        auto y2 = centre.y - std::cos (indicatorAngle) * lineLength;
        g.setColour (juce::Colour (0xffe8dcc2));
        g.drawLine (x1, y1, x2, y2, 2.0f);
    }
};

// ================================================================================
// Componente medidor vertical
// ================================================================================
class VerticalMeter : public juce::Component
{
public:
    VerticalMeter (const juce::String& name) : labelText (name) {}

    void setLevel (float newLevel) { targetLevel = newLevel; }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        auto labelArea = bounds.removeFromBottom (14.0f);

        // Riel oscuro
        g.setColour (juce::Colour (0xff101114));
        g.fillRect (bounds);

        // Nivel mostrado con caida suave
        auto levelDb = juce::Decibels::gainToDecibels (juce::jmax (displayLevel, 0.00001f));
        levelDb = juce::jlimit (-60.0f, 6.0f, levelDb);
        auto y = juce::jmap (levelDb, -60.0f, 6.0f, bounds.getBottom(), bounds.getY());

        // Color de la barra
        juce::Colour barColour = juce::Colour (0xff7fbf7f); // verde
        if (levelDb > 0.0f) barColour = juce::Colour (0xfff44336); // rojo
        else if (levelDb > -6.0f) barColour = juce::Colour (0xffffb347); // ambar

        g.setColour (barColour);
        g.fillRect (bounds.getX(), y, bounds.getWidth(), bounds.getBottom() - y);

        // Etiqueta
        g.setColour (juce::Colour (0xff9a9ca3));
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawText (labelText, labelArea.toNearestInt(), juce::Justification::centred);
    }

    void updateSmoothing()
    {
        displayLevel = juce::jmax (targetLevel, displayLevel * 0.85f);
        repaint();
    }

    void resized() override
    {
        // La etiqueta se dibuja en paint()
    }

private:
    juce::String labelText;
    float targetLevel = 0.0f;
    float displayLevel = 0.0f;
};

// ================================================================================
// LED SAT redondo
// ================================================================================
class SatLed : public juce::Component
{
public:
    SatLed() {}

    void setSatPeak (float peak) { satPeak = peak; }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced (4.0f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
        auto centre = bounds.getCentre();

        // Brillo proporcional a satPeak (apagado < 0.5, pleno >= 1.5)
        float brightness = juce::jlimit (0.0f, 1.0f, (satPeak - 0.5f) / 1.0f);
        juce::Colour ledColour = juce::Colour (0xffffb347).withAlpha (brightness);

        g.setColour (ledColour);
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        // Borde tenue
        g.setColour (juce::Colour (0xff3a4048));
        g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.0f);
    }

private:
    float satPeak = 0.0f;
};

// ================================================================================
// Editor principal
// ================================================================================
class TopMesaEditor : public juce::AudioProcessorEditor,
                      public juce::Timer
{
public:
    TopMesaEditor (TopMesaProcessor&);
    ~TopMesaEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    TopMesaProcessor& processor;
    TopMesaLookAndFeel lnf;

    // Titulos de columna (miembros para evitar new en resized)
    juce::Label titleIn  { {}, "ENTRADA" };
    juce::Label titleHpf { {}, "FILTRO" };
    juce::Label titleLo  { {}, "GRAVES" };
    juce::Label titleMid { {}, "MEDIOS" };
    juce::Label titleHi  { {}, "AGUDOS" };

    // Controles
    juce::Slider inputSlider;
    juce::Label inputLabel { {}, "Nivel" };

    juce::Slider hpfFreqSlider;
    juce::Label hpfFreqLabel { {}, "Frec" };
    juce::Label hpfTextLabel { {}, "12 dB/oct" };

    juce::Slider loFreqSlider;
    juce::Label loFreqLabel { {}, "Frec" };
    juce::Slider loGainSlider;
    juce::Label loGainLabel { {}, "Ganancia" };

    juce::Slider midFreqSlider;
    juce::Label midFreqLabel { {}, "Frec" };
    juce::Slider midGainSlider;
    juce::Label midGainLabel { {}, "Ganancia" };
    juce::Slider midQSlider;
    juce::Label midQLabel { {}, "Ancho Q" };

    juce::Slider hiFreqSlider;
    juce::Label hiFreqLabel { {}, "Frec" };
    juce::Slider hiGainSlider;
    juce::Label hiGainLabel { {}, "Ganancia" };

    // Botones
    juce::TextButton eqOnButton { "EQ IN" };
    juce::TextButton hpfOnButton { "IN" };
    juce::TextButton loBellButton { "SHELF" };
    juce::TextButton hiBellButton { "SHELF" };

    // Medidores y LED
    VerticalMeter inMeter { "Entrada" };
    VerticalMeter outMeter { "Salida" };
    SatLed satLed;

    // Attachments (declarados despues de los controles)
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hpfFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> loFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> loGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midQAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hiFreqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hiGainAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> eqOnAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> hpfOnAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> loBellAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> hiBellAttachment;

    // Rectangulos de columna para separadores
    std::array<juce::Rectangle<int>, 5> columnBounds;

    // Funciones de formato para cajas de texto
    static juce::String gainToText (double value)
    {
        return (value > 0.0 ? "+" : "") + juce::String (value, 1) + " dB";
    }
    static double textToGain (const juce::String& text)
    {
        return text.replace ("dB", "").replace ("+", "").getDoubleValue();
    }
    static juce::String freqToText (double value)
    {
        if (value < 1000.0)
            return juce::String (juce::roundToInt (value)) + " Hz";
        return juce::String (value / 1000.0, 1) + " kHz";
    }
    static double textToFreq (const juce::String& text)
    {
        auto t = text.replace ("Hz", "").replace ("kHz", "").replace ("k", "").trim();
        double v = t.getDoubleValue();
        if (text.containsIgnoreCase ("k"))
            v *= 1000.0;
        return v;
    }
    static juce::String qToText (double value)
    {
        return juce::String (value, 2);
    }
    static double textToQ (const juce::String& text)
    {
        return text.getDoubleValue();
    }

    void setupSlider (juce::Slider& slider, const juce::Colour& accent);
    void setupLabel (juce::Label& label);
    void setupButton (juce::TextButton& button, const juce::Colour& accent);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopMesaEditor)
};
