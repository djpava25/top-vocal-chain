#pragma once
#include "Top3AProcessor.h"
#include "interfaz/PanelFoto.h"

// La ventana: una barra con lo del plugin (presets, A/B, calibre) y debajo el aparato.
class Top3AEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Top3AEditor (Top3AProcessor&);
    ~Top3AEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0b0b0c)); }
    void resized() override;
    void fotoFija (int cuadros);                     // para las pruebas: hace pasar el tiempo sin reloj
    void tamano();                                   // recalcula la ventana con la escala elegida
    void aviso (const juce::String&);
    static constexpr float ancho = 1040.0f, altoBarra = 52.0f, alto = 452.0f;
    static const char* const ids[9];                 // control del frente -> parametro

    struct Estilo; class Globo; class Dialogo;
    Top3AProcessor& proc; Arte arte; float s = 1.0f; double reloj = 0;      // milisegundos de ventana abierta
private:
    void timerCallback() override;
    void avanza (double dt);
    juce::RangedAudioParameter* par (int p) const { return p >= 0 && p < 9 ? proc.apvts.getParameter (ids[p]) : nullptr; }
    static bool alReves (int p) { return p == 2 || p == 3; }                // GR y COMP van con la palanca arriba
    PanelFoto::Fuente fuenteFrente(); PanelFoto::Fuente fuenteBarra();
    void menuControl (int p, juce::Point<int>); void menuPresets(); void menuCalibre(); void menuAjustes(); void pasaPreset (int d); void ponPreset (const Top3AProcessor::Entrada&); void guardaPreset(); bool compensa();
    void dialogo (const juce::String& titulo, const juce::String& boton, const juce::String& inicial, std::function<void (juce::String)>);
    void pantalla (int cual, juce::Graphics&, juce::Rectangle<float>);
    juce::Rectangle<int> enPantalla (float x, float y, float w, float h) const { return localAreaToGlobal (juce::Rectangle<float> (x * s, y * s, w * s, h * s).toNearestInt()); }
    std::unique_ptr<Estilo> estilo; std::unique_ptr<PanelFoto> barra, frente; std::unique_ptr<Globo> globo; std::unique_ptr<Dialogo> dial;
    juce::String textoAviso; double finAviso = 0, tPrevio = 0, finCompensa = 0, finEspera = 0; float grVisto = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Top3AEditor)
};
