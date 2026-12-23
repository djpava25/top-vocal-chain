#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TopCapsulaProcessor.h"
#include "CapsulaArt.h"

// La ventana: un gabinete de maravillas con nueve microfonos. El elegido esta en el nicho grande, en su plato giratorio:
// se gira (angulo), se acerca o se aleja (la regla de laton) y se enciende por dentro con la voz.
namespace capui
{
struct Ctx { TopCapsulaProcessor& proc; Art& art; };

class Look : public juce::LookAndFeel_V4
{
public:
    explicit Look (Art&);
    void drawPopupMenuBackground (juce::Graphics&, int, int) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool, bool, bool, const juce::String&, const juce::String&,
                            const juce::Drawable*, const juce::Colour*) override;
    juce::Font getPopupMenuFont() override { return art.fm (15.0f); }
    void getIdealPopupMenuItemSize (const juce::String&, bool, int, int&, int&) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;

private:
    juce::TextLayout globo (const juce::String&) const;
    Art& art;
};

// un parametro atado a una pieza de la ventana
class Atado
{
public:
    Atado (Ctx& c, const char* id, std::function<void()> alCambiar)
        : param (*c.proc.apvts.getParameter (id)), att (param, [this, alCambiar] (float v) { valor = v; alCambiar(); }) {}
    void empieza() { att.sendInitialUpdate(); }
    float norma() const { return param.convertTo0to1 (valor); }
    void abre() { att.beginGesture(); }
    void pon01 (float v) { att.setValueAsPartOfGesture (param.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, v))); }
    void cierra() { att.endGesture(); }
    void deUnaVez (float v) { att.setValueAsCompleteGesture (v); }
    float defecto() const { return param.convertFrom0to1 (param.getDefaultValue()); }
    juce::RangedAudioParameter& param;
    float valor = 0;

private:
    juce::ParameterAttachment att;
};

// Perilla de relojero: roseton torneado, aro de marfil y manecilla de acero azul
class Perilla : public juce::Component, public juce::SettableTooltipClient
{
public:
    Perilla (Ctx&, const char* id, juce::Point<float> centro, float radio, std::function<juce::String (float)> texto);
    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { encima = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { encima = false; repaint(); }
    Atado p;

private:
    Ctx& cx; juce::Point<float> c; float r; std::function<juce::String (float)> texto;
    bool encima = false, agarrada = false; float v0 = 0; juce::Point<float> ultimo;
};

// El nicho grande con el microfono elegido
class Nicho : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Nicho (Ctx&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void tick (float seg);
    void alInstante();                       // termina de una vez el cambio de microfono (al abrir y en las pruebas)
    int decodificados = 0;                   // para las pruebas: cuantas vistas se han abierto

private:
    void carga (int m, int v, float s);
    void compone (juce::Rectangle<int>);
    int vistaDe (float grados) const { return juce::jlimit (0, Art::vistas - 1, juce::roundToInt (grados / 6.0f)); }
    Ctx& cx; Atado ang, dist, mic;
    juce::Image base, brillo, cuadro; juce::Rectangle<int> zona;       // zona: donde alumbra la capsula
    int micVisto = -1, vista = -1, micMeta = -1; float sc = 0, luz = 0, tono = 1;
    int fase = 0; float t = 0;                                         // 0 quieto, 1 saliendo, 2 entrando
    float ang0 = 0, dist0 = 0; int modo = 0;
};

// La regla de laton: distancia de la boca al microfono
class Regla : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Regla (Ctx&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { p.cierra(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { p.deUnaVez (p.defecto()); }
    static float x01 (float x) { return (x - 24.0f) / 332.0f; }
    static float xDe (float n) { return 24.0f + 332.0f * n; }
    Atado p;

private:
    Ctx& cx; float agarre = 0;
};

// La hoja de calibracion: con que grabaste, como suena y las curvas
class Ficha : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Ficha (Ctx&);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void tick();
    static juce::Rectangle<float> grafica() { return { 48.0f, 66.0f, 448.0f, 136.0f }; }
    static constexpr float dbTop = 12.0f, dbBot = -18.0f;
    static float xHz (float f) { const auto g = grafica(); return g.getX() + g.getWidth() * std::log (f / 20.0f) / std::log (1000.0f); }
    static float yDb (float d) { const auto g = grafica(); return g.getY() + g.getHeight() * (dbTop - d) / (dbTop - dbBot); }

private:
    void curvas();
    Ctx& cx; cap::Settings visto; bool hecho = false; float satVista = -1;
    juce::Path tuyo, elegido, total; float cursor = -1; int zona = 0;
    juce::Rectangle<float> campoFuente() const { return { 26.0f, 12.0f, 214.0f, 42.0f }; }
    juce::Rectangle<float> aviso() const { return { 60.0f, 217.0f, 398.0f, 18.0f }; }
};

// La esfera del angulo, con el diagrama polar del patron
class Esfera : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Esfera (Ctx&);
    void paint (juce::Graphics&) override;
    bool hitTest (int, int) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { ang.cierra(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { ang.deUnaVez (0.0f); }
    static constexpr float R = 74.0f;

private:
    void apunta (const juce::MouseEvent&);
    Ctx& cx; Atado ang, mic, pat; float signo = 1;
};

// Botones de esmalte: cardioide, omni y ocho
class Patrones : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Patrones (Ctx&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { encima = -1; repaint(); }

private:
    int cual (juce::Point<float>) const;
    Ctx& cx; Atado pat, mic; int encima = -1;
};

// El estante: los nueve microfonos, cada uno en su nicho; el elegido con la lampara encendida
class Estante : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Estante (Ctx&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { encima = -1; }
    void tick (float seg);
    static juce::Rectangle<float> nicho (int i) { return { 24.0f + 132.875f * (float) i, 562.0f, 123.5f, 150.0f }; }

private:
    int cual (juce::Point<float>) const;
    Ctx& cx; Atado mic; std::array<float, cap::numProfiles> luz {}; int encima = -1;
};

// Joya que se enciende: nivelar y encendido
class Joya : public juce::Component, public juce::SettableTooltipClient
{
public:
    Joya (Ctx&, const char* id, juce::Point<float> centro, float radio);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { p.deUnaVez (p.valor > 0.5f ? 0.0f : 1.0f); }

private:
    Ctx& cx; Atado p; juce::Point<float> c; float r;
};

class Presets : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Presets (Ctx&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { encima = 0; repaint(); }
    void tick();
    std::function<void (int)> tamano;        // cambia el tamano de la ventana (en %)

private:
    Ctx& cx; int visto = -1, encima = 0;
};

// todo el gabinete, en medidas de diseno (1240 x 760); la ventana lo escala
class Gabinete : public juce::Component
{
public:
    explicit Gabinete (Ctx);
    void paint (juce::Graphics&) override;
    void tick (float seg);
    Ctx cx;
    Presets presets; Joya nivelar, encendido; Nicho nicho; Regla regla; Ficha ficha; Esfera esfera; Patrones patrones; Estante estante;
    Perilla cantidad, electronica, correccion, graves, salida;

private:
    void placa (float sc);
    juce::Image fijo; float hecha = 0; bool nuevo = true;
};
} // namespace capui

class TopCapsulaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TopCapsulaEditor (TopCapsulaProcessor&);
    ~TopCapsulaEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;
    void tickNow (float seg = 1.0f / 30.0f) { stopTimer(); gabinete.tick (seg); }
    static constexpr int W = capui::W, H = capui::H;

private:
    void timerCallback() override;
    TopCapsulaProcessor& proc;
    capui::Art art;
    capui::Look look;
    capui::Gabinete gabinete;
    juce::TooltipWindow globos;
    juce::uint32 antes = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopCapsulaEditor)
};
