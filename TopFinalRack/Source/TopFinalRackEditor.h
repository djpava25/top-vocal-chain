#pragma once
#include "TopFinalRackProcessor.h"
#include "interfaz/PanelFoto.h"

// La ventana: biblioteca a la izquierda, los espacios en el centro y la salida fija a la derecha.
class TopFinalRackEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopFinalRackEditor (TopFinalRackProcessor&);
    ~TopFinalRackEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void fotoFija (int cuadros);                     // para las pruebas: deja las agujas quietas en su sitio

    struct Estilo;
    class Biblioteca; class Campo; class Pie; class Hueco; class Mapa; class Globo; class Fantasma; class Dialogo;
    struct EspacioUI { std::unique_ptr<PanelFoto> cab, panel, pie; std::unique_ptr<Campo> campo; std::unique_ptr<Pie> rotulo; std::unique_ptr<Hueco> hueco; int tipo = -1; };

    // acciones que piden los componentes
    void menuAparato (int espacio, juce::Component& donde);
    void anade (int tipo);
    void arrastra (int desdeEspacio, int tipo, juce::Point<int> enVentana, bool suelta);
    void ve (int primero_);
    void colocaTodo();
    void tamano();                                   // recalcula la ventana con la escala y los espacios elegidos
    void aviso (const juce::String&);
    TopFinalRackProcessor& proc;
    Arte arte;
    int primero = 0, visibles = 4; bool biblio = true; float s = 1.0f; double reloj = 0;      // milisegundos de ventana abierta
    static juce::Colour colorDe (int tipo);
    juce::Rectangle<int> R (float x, float y, float w, float h) const { return juce::Rectangle<int>::leftTopRightBottom (juce::roundToInt (x * s), juce::roundToInt (y * s), juce::roundToInt ((x + w) * s), juce::roundToInt ((y + h) * s)); }
    float xEspacios() const { return biblio ? 196.0f : 28.0f; }
    float ancho() const { return xEspacios() + 236.0f * (float) visibles + 300.0f + 28.0f; }
    static constexpr float alto = 760.0f;

private:
    void timerCallback() override;
    void rehaz (int e);
    PanelFoto::Fuente fuenteEspacio (int e);
    PanelFoto::Fuente fuenteFinal();
    void ayuda (PanelFoto&, int e, int p, juce::Rectangle<int> z, bool moviendo);
    void menuControl (int e, int p, juce::Point<int> pantalla);
    void menuPresets(); void menuAjustes(); void menuCalibre(); bool calibreRaro() const; void pasaPreset (int d); void ponPreset (const TopFinalRackProcessor::Entrada&); void guardaPreset();
    void pantallaPreset (juce::Graphics&, juce::Rectangle<float>); void pantallaFinal (juce::Graphics&, juce::Rectangle<float>, float luz);
    juce::RangedAudioParameter* par (int e, int p) const;
    std::unique_ptr<Estilo> estilo;
    std::unique_ptr<PanelFoto> barraIzq, barraMed, barraDer, latIzq, latDer, estante, fin, rielFin, rielInfin;
    std::unique_ptr<Biblioteca> biblioteca; std::unique_ptr<Mapa> mapa; std::unique_ptr<Globo> globo; std::unique_ptr<Fantasma> fantasma; std::unique_ptr<Dialogo> dialogo;
    std::array<EspacioUI, tfr::kEspacios> esp;
    std::array<uint32_t, tfr::kEspacios> ultimoScope {};
    bool avisado = false; juce::String textoAviso; double finAviso = 0, tPrevio = 0; juce::String firmaPantalla;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopFinalRackEditor)
};
