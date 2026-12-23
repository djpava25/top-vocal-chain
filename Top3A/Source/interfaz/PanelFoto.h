#pragma once
#include "Arte.h"
#include <functional>

// Un frente vivo: la foto, y encima lo que se mueve. Las perillas son fotos de la misma perilla girada; la aguja y los
// textos se dibujan. Solo repinta el trocito que cambia.
class PanelFoto : public juce::Component
{
public:
    struct Fuente      // de donde salen los valores y a donde van
    {
        std::function<float (int)> valor;                                   // control -> 0..1
        std::function<void (int, float, int)> mueve;                         // control, valor, fase (0 empieza, 1 mueve, 2 suelta)
        std::function<float (int)> fabrica;
        std::function<bool()> encendido; std::function<void()> alterna;
        std::function<float (int)> aguja;                                    // medidor -> tension (1 = 0 VU)
        std::function<juce::String (int)> rotulo;                            // texto de un boton
        std::function<void (int, juce::Graphics&, juce::Rectangle<float>, float)> pantalla;
        std::function<void (int, juce::Rectangle<int>, bool)> ayuda;         // control bajo el raton (-1 ninguno, -2 -3 las pantallas, -9 la celula), donde, y si se esta moviendo
        std::function<void (int, juce::Point<int>)> menu;                    // boton derecho
        std::function<void (int)> pulsa;                                     // botones momentaneos y pantallas (-1, -2)
        std::function<float()> brillo;                                       // 0..1, cuanto alumbra la celula
    };
    PanelFoto (Arte&, const arte::Panel&, Fuente);
    ~PanelFoto() override { if (agarrado >= 0 && panel.items[agarrado].q == arte::qPerilla) f.mueve (panel.items[agarrado].p, 0, 2); }      // si se cierra la ventana a medio giro, el gesto termina
    void paint (juce::Graphics&) override;
    void resized() override { foto[0] = foto[1] = {}; }
    void anima (double seg);                                                 // unas 30 veces por segundo
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    float escala() const { return (float) getWidth() / panel.w; }
    static void icono (juce::Graphics&, const juce::String& cual, juce::Rectangle<float>, juce::Colour);
    juce::Rectangle<int> zona (const arte::Item&) const;
    const arte::Panel& panel;

private:
    struct Aguja { double x = 0, v = 0; float dib = -999; };
    int bajo (juce::Point<float>) const;
    void prepara (float pf);
    std::vector<int> estados() const;
    void pintaAguja (juce::Graphics&, const arte::Item&, const Aguja&, juce::Colour, float grosor);
    void pintaCelula (juce::Graphics&, const arte::Item&, float pf);
    static float angulo (float v);
    Arte& arte_; Fuente f; juce::Image foto[2]; float fis = 0, luz = 1, cel = 0, celDib = -1; std::vector<int> estDib; std::vector<float> valDib; Aguja ag;
    int agarrado = -1, encima = -1; float valIni = 0, acum = 0; juce::Point<float> ult; bool movio = false; float ruedaAcum = 0;
};
