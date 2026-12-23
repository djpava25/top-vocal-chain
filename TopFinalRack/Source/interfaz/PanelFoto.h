#pragma once
#include "Arte.h"
#include <functional>

// Un frente vivo: la foto, y encima lo que se mueve. Las perillas son fotos de la misma perilla girada; las agujas, la
// pantalla del osciloscopio y los textos se dibujan. Solo repinta el trocito que cambia.
class PanelFoto : public juce::Component
{
public:
    struct Fuente      // de donde salen los valores y a donde van
    {
        std::function<float (int)> valor;                                   // control -> 0..1
        std::function<void (int, float, int)> mueve;                         // control, valor, fase (0 empieza, 1 mueve, 2 suelta)
        std::function<float (int)> fabrica;
        std::function<bool()> encendido; std::function<void()> alterna;
        std::function<float (int)> aguja;                                    // medidor -> valor (dB de compresion, VU lineal, 0..1)
        std::function<int (float*, float*, int)> puntos;                     // osciloscopio
        std::function<juce::String (int)> rotulo;                            // texto de un boton
        std::function<void (juce::Graphics&, juce::Rectangle<float>, float)> pantalla;
        std::function<void (int, juce::Rectangle<int>, bool)> ayuda;         // control bajo el raton (-1 ninguno, -2 la pantalla), donde, y si se esta moviendo
        std::function<void (int, juce::Point<int>)> menu;                    // boton derecho
        std::function<void (int)> pulsa;                                     // botones momentaneos y pantalla (-1)
        std::function<bool()> gira;                                          // la cinta corre?
        std::function<float()> brillo;                                       // 0..1, cuanto trabajan las valvulas
    };
    PanelFoto (Arte&, const arte::Panel&, Fuente);
    ~PanelFoto() override { if (agarrado >= 0 && panel.items[agarrado].q == arte::qPerilla) f.mueve (panel.items[agarrado].p, 0, 2); }      // si cambian el aparato a medio giro, el gesto se cierra
    void paint (juce::Graphics&) override;
    void resized() override { foto[0] = foto[1] = fotoLed = {}; }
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
    void pintaScope (juce::Graphics&, const arte::Item&);
    static float angulo (int escala, float v);
    Arte& arte_; Fuente f; juce::Image foto[2], fotoLed, scope; float fis = 0, luz = 1, luzDib = 1, giro = 0, vel = 0, tibio = 0, tibioDib = -1; std::vector<int> estDib; std::vector<float> valDib; std::array<Aguja, 4> ag; std::array<float, 4> nivel {}; std::array<int, 4> nivelDib {}; int cuadroOjo = 0, cuadroCar = 0; double ojo = 0;
    int agarrado = -1, encima = -1; float valIni = 0, acum = 0; juce::Point<float> ult; bool movio = false; float ruedaAcum = 0;
};
