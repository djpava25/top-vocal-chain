#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <vector>

// Imagenes y letras del gabinete. Todo es arte propio, modelado y renderizado en 3D para este plugin.
// Vive con la ventana: al cerrarla no queda nada guardado.
namespace capui
{
constexpr int W = 1240, H = 760;                       // tamano de diseno de la ventana

inline juce::String u8 (const char* t) { return juce::String::fromUTF8 (t); }

namespace tinta
{
const juce::Colour sepia (0xff2b1a0f), sepiaClara (0xff7d6345), papel (0xfff0e5c8), azul (0xff2f5f86), rojo (0xffb3261a),
    laton (0xffe7c27a), latonOscuro (0xff3a2509), marfil (0xfff3e9d2), menta (0xff39d9c0), noche (0xff0b0705);
}

// reduce (o agranda) una imagen: al achicar promedia el area de cada pixel, para que la malla y el guilloche no hagan muare
juce::Image escala (const juce::Image& src, juce::Rectangle<int> from, int w, int h);

struct Art
{
    Art();
    // letras
    juce::Typeface::Ptr titulo, versal, media, fuerte;
    juce::Font ft (float px) const { return juce::Font (juce::FontOptions (titulo).withPointHeight (px)); }
    juce::Font fv (float px) const { return juce::Font (juce::FontOptions (versal).withPointHeight (px)); }
    juce::Font fm (float px) const { return juce::Font (juce::FontOptions (media).withPointHeight (px)); }
    juce::Font fb (float px) const { return juce::Font (juce::FontOptions (fuerte).withPointHeight (px)); }

    // el gabinete, ya al tamano de la pantalla: luces apagadas y encendidas
    const juce::Image& mueble (float scale);
    const juce::Image& encendido (float scale);         // misma medida; solo tiene sentido en los nichos y los botones

    // microfonos: cada uno trae 16 vistas (0 a 90 grados cada 6) y, aparte, lo que alumbra su capsula.
    // La de frente viene completa; de las demas solo viene el recuadro del microfono, que se pone encima.
    static constexpr int vistas = 16;
    juce::Image vista (int mic, int cual);
    juce::Image brillo (int mic, int cual) const;
    juce::Image aguja, cursor;                          // la manecilla de acero azul y el cursor de la regla

private:
    juce::Image trozo (int mic, int i) const;
    juce::Image entera; int deQuien = -1;               // la vista de frente del microfono en uso
    juce::Image fondo, luces;
    float hecho = 0;
};
}
