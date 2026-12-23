#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Paneles.h"

// Las fotos del rack. Viven solo mientras la ventana esta abierta y se guardan ya reducidas al tamano exacto de la
// pantalla: dibujar es copiar pixeles, sin recalcular nada.
class Arte
{
public:
    Arte();
    static juce::Image lee (const juce::String& archivo);                    // JPEG o PNG de los recursos
    static const arte::Panel& panel (const juce::String& id);

    // foto de un frente con sus palancas en la posicion pedida. w, h en pixeles de pantalla. leds: con las barras encendidas
    static juce::Image compone (const arte::Panel&, bool encendido, const std::vector<int>& estados, bool leds, int w, int h);

    // un cuadro de una secuencia, colocado sobre la rejilla de pixeles de la foto: devuelve la imagen y donde va
    struct Pieza { juce::Image im; int x = 0, y = 0; };
    const Pieza& perilla (int tira, float x, float y, float r, float fisico, int cuadro);
    const Pieza& cuadro (const juce::String& archivo, arte::Rect donde, float fisico, int k);
    const juce::Image& mini (const juce::String& id, int alto);
    int cuadros (const juce::String& archivo);
    void olvida() { piezas.clear(); }

    juce::Font letra (float alto, int peso = 6) const;                       // 5 fina, 6 normal, 7 titulo
    juce::Font pantalla (float alto) const;
    static juce::Image remuestrea (const juce::Image& src, float sx, float sy, float sw, float sh, int dw, int dh);

private:
    struct Bloque { const char* d = nullptr; int n = 0, w = 0, h = 0; const juce::uint32* pos = nullptr; };
    const Bloque& bloque (const juce::String& archivo);
    juce::Image abre (const Bloque&, int k) const;
    std::map<juce::String, Bloque> bloques; std::map<juce::String, Pieza> piezas; std::map<juce::String, juce::Image> minis;
    juce::Typeface::Ptr f5, f6, f7, fp;
};
