#include "PanelFoto.h"
using namespace arte;

PanelFoto::PanelFoto (Arte& a, const Panel& p, Fuente fu) : panel (p), arte_ (a), f (std::move (fu)) { valDib.assign ((size_t) p.n, -1.0f); luz = f.encendido && ! f.encendido() ? 0.0f : 1.0f; estDib = estados(); setOpaque (true); }

std::vector<int> PanelFoto::estados() const
{
    std::vector<int> v; for (int i = 0; i < panel.n; ++i) { const auto& it = panel.items[i]; if (it.q == qPalanca) v.push_back (juce::roundToInt (f.valor (it.p) * (float) (it.pasos - 1))); else if (it.q == qBoton) v.push_back ((agarrado == i || f.valor (it.p) > 0.5f) ? 1 : 0); } return v;
}
juce::Rectangle<int> PanelFoto::zona (const Item& it) const
{
    const float s = escala(); juce::Rectangle<float> r;
    if (it.q == qPerilla) r = { it.x - it.r * 1.32f, it.y - it.r * 1.32f, it.r * 2.64f, it.r * 2.90f }; else if (it.q == qAguja || it.q == qPantalla) r = { it.x, it.y, it.w, it.h }; else r = { it.caja.x, it.caja.y, it.caja.w, it.caja.h };
    return (r * s).getSmallestIntegerContainer();
}
void PanelFoto::prepara (float pf)
{
    const float n = (float) getWidth() * pf / panel.w; if (std::abs (n - fis) > 1.0e-4f) { fis = n; foto[0] = foto[1] = {}; }
}

float PanelFoto::angulo (float v) { return juce::jlimit (-47.5f, 47.5f, -46.0f + 92.0f * std::max (0.0f, v) * 0.70795f); }      // la aguja sigue a la tension; v = 1 es 0 VU
void PanelFoto::pintaAguja (juce::Graphics& g, const Item& it, const Aguja& a, juce::Colour c, float gr)
{
    const float s = escala(), an = juce::degreesToRadians ((float) a.x), px = it.px * s, py = it.py * s, L = it.largo * s; auto traza = [&] (float dx, float dy, juce::Colour q, float w) { juce::Path p; p.addTriangle (-w * 0.75f, 0, w * 0.75f, 0, w * 0.28f, -L); p.addTriangle (-w * 0.75f, 0, w * 0.28f, -L, -w * 0.28f, -L); g.setColour (q); g.fillPath (p, juce::AffineTransform::rotation (an).translated (px + dx, py + dy)); };
    traza (5.0f * s, 6.5f * s, juce::Colours::black.withAlpha (0.10f), gr * 3.0f); traza (3.4f * s, 4.6f * s, juce::Colours::black.withAlpha (0.16f), gr * 1.7f); traza (0, 0, c, gr);
}
// el ojo: fotos del anillo con distinta luz, mezcladas segun lo que alumbra ahora, y el resplandor que cae alrededor
void PanelFoto::pintaCelula (juce::Graphics& g, const Item& it, float pf)
{
    const float s = escala(), e = cel * luzCelula[std::size (luzCelula) - 1]; int k = 0; while (k < (int) std::size (luzCelula) - 2 && e > luzCelula[k + 1]) ++k; const float f1 = juce::jlimit (0.0f, 1.0f, (e - luzCelula[k]) / (luzCelula[k + 1] - luzCelula[k]));
    auto pon = [&] (int n, float al) { const auto& p = arte_.cuadro (juce::String (panel.id) + "_el.bin", it.caja, fis, n); g.setOpacity (al); g.drawImageTransformed (p.im, juce::AffineTransform::translation ((float) p.x, (float) p.y).scaled (1.0f / pf)); g.setOpacity (1.0f); };
    if (k > 0) pon (k, luz); if (f1 > 0.004f) pon (k + 1, f1 * luz);
    const auto c = juce::Point<float> (it.x * s, it.y * s); const float R = it.caja.w * 0.5f * s, al = 0.34f * std::pow (cel, 0.8f) * luz; if (al < 0.004f) return;
    juce::ColourGradient d (juce::Colour (0xff35f0c4).withAlpha (al), c, juce::Colour (0x0035f0c4), { c.x + R, c.y }, true); d.addColour (0.45, juce::Colour (0xff2fe4bb).withAlpha (al * 0.75f)); d.addColour (0.72, juce::Colour (0xff2ad8b0).withAlpha (al * 0.26f)); g.setGradientFill (d); g.fillEllipse (juce::Rectangle<float> (R * 2, R * 2).withCentre (c));
}

void PanelFoto::paint (juce::Graphics& g)
{
    prepara (g.getInternalContext().getPhysicalPixelScaleFactor()); const float s = escala(), pf = fis / s; const int W = juce::roundToInt ((float) getWidth() * pf), H = juce::roundToInt ((float) getHeight() * pf); const auto inv = juce::AffineTransform::scale (1.0f / pf);
    auto pide = [&] (int on) -> juce::Image& { if (! foto[on].isValid()) foto[on] = Arte::compone (panel, on == 1, estDib, W, H); return foto[on]; };
    g.setOpacity (1.0f); if (luz < 0.999f) g.drawImageTransformed (pide (0), inv);      // el color de lo anterior tambien cambia la opacidad de las fotos: se repone antes de cada una
    if (luz > 0.001f) { g.setOpacity (luz); g.drawImageTransformed (pide (1), inv); g.setOpacity (1.0f); }
    const auto clip = g.getClipBounds();
    for (int i = 0; i < panel.n; ++i)
    {
        const auto& it = panel.items[i]; const auto z = zona (it); if (! clip.intersects (z)) continue;
        switch (it.q)
        {
            case qPerilla:
            {
                const auto& t = tiras[it.tira]; const float an = -it.ang + 2 * it.ang * valDib[(size_t) i]; const int k = juce::jlimit (0, t.cuadros - 1, juce::roundToInt ((an + 150.0f) / 300.0f * (float) (t.cuadros - 1))); const auto& p = arte_.perilla (it.tira, it.x, it.y, it.r, fis, k); g.setOpacity (1.0f); g.drawImageTransformed (p.im, juce::AffineTransform::translation ((float) p.x, (float) p.y).scaled (1.0f / pf));
                if (i == encima || i == agarrado) { g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillEllipse (juce::Rectangle<float> (it.r * 1.5f * s, it.r * 1.5f * s).withCentre ({ it.x * s, (it.y + it.r * 0.18f) * s })); } break;
            }
            case qAguja:
            {
                juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (z.reduced (1)); pintaAguja (g, it, ag, juce::Colour (0xff140e0a), 2.1f * s);
                // reflejo del vidrio, por delante de la aguja
                juce::Path p; const auto r = z.toFloat(); p.addQuadrilateral (r.getX(), r.getY(), r.getX() + r.getWidth() * 0.46f, r.getY(), r.getX() + r.getWidth() * 0.22f, r.getBottom(), r.getX(), r.getBottom()); g.setGradientFill ({ juce::Colours::white.withAlpha (0.10f), r.getTopLeft(), juce::Colours::white.withAlpha (0.015f), { r.getX() + r.getWidth() * 0.34f, r.getBottom() }, false }); g.fillPath (p); break;
            }
            case qCelula: if (luz > 0.01f) pintaCelula (g, it, pf); break;
            case qBoton: { const auto t = f.rotulo ? f.rotulo (it.p) : juce::String(); if (t.isNotEmpty()) { const bool a = agarrado == i || f.valor (it.p) > 0.5f; const auto col = a ? juce::Colour (0xffffa766) : (i == encima ? juce::Colours::white : juce::Colour (0xffcfcec8)); const auto r = juce::Rectangle<float> (it.w * s, it.h * s).withCentre ({ it.x * s, (it.y + (a ? 0.4f : -0.6f)) * s }); if (a) { g.setColour (juce::Colour (0x1cffa766)); g.fillRoundedRectangle (r, 3.0f * s); } if (t.startsWithChar ('@')) icono (g, t.substring (1), r, col); else { g.setFont (arte_.letra (std::min (12.6f, it.h * 0.52f) * s)); g.setColour (col); g.drawText (t, r, juce::Justification::centred, false); } } break; }
            case qPantalla: if (f.pantalla) { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (z); f.pantalla (it.p, g, z.toFloat(), luz); } break;
            case qPalanca: case qEncendido: break;
        }
    }
}

void PanelFoto::anima (double dt)
{
    // encendido: las luces tardan un momento, como en un equipo de verdad
    const float meta = f.encendido && ! f.encendido() ? 0.0f : 1.0f; if (std::abs (luz - meta) > 1.0e-4f) { const float d = (float) dt / (meta > 0.5f ? 0.45f : 0.22f); luz = meta > luz ? std::min (meta, luz + d) : std::max (meta, luz - d); repaint(); }
    const auto e = estados(); if (e != estDib) { estDib = e; foto[0] = foto[1] = {}; repaint(); }
    for (int i = 0; i < panel.n; ++i)
    {
        const auto& it = panel.items[i];
        if (it.q == qPerilla) { const float v = f.valor (it.p); if (std::abs (v - valDib[(size_t) i]) > 0.0008f) { valDib[(size_t) i] = v; repaint (zona (it)); } }
        else if (it.q == qAguja)
        {   // la aguja tiene masa y resorte: llega en unos 300 ms y se pasa un pelo
            const float to = angulo (luz > 0.5f && f.aguja ? f.aguja (it.p) : 0.0f); const double w = 17.0, z = 0.78; for (int q = 0; q < 4; ++q) { const double h = std::min (0.02, dt * 0.25); ag.v += h * (w * w * (to - ag.x) - 2 * z * w * ag.v); ag.x += h * ag.v; } if (std::abs (ag.x - ag.dib) > 0.06) { ag.dib = (float) ag.x; repaint (zona (it)); }
        }
        else if (it.q == qCelula) { const float to = f.brillo && luz > 0.5f ? juce::jlimit (0.0f, 1.0f, f.brillo()) : 0.0f; cel += (to - cel) * (to > cel ? 0.85f : (float) std::min (1.0, dt * 11.0)); if (std::abs (cel - celDib) > 0.010f || (cel < 0.004f && celDib > 0.0f)) { if (cel < 0.004f) cel = 0; celDib = cel; repaint (zona (it)); } }
        else if (it.q == qPantalla && f.pantalla) repaint (zona (it));
    }
}

// ------------------------------------------------------------------ raton
int PanelFoto::bajo (juce::Point<float> p) const
{
    const float s = escala(); const auto q = p / s; int mejor = -1; float d = 1.0e9f;
    for (int i = 0; i < panel.n; ++i)
    {
        const auto& it = panel.items[i];
        if (it.q == qPerilla) { const float e = q.getDistanceFrom ({ it.x, it.y + it.r * 0.12f }) / (it.r * 1.45f); if (e < 1.0f && e < d) { d = e; mejor = i; } }
        else if (it.q == qPalanca || it.q == qBoton || it.q == qEncendido) { if (juce::Rectangle<float> (it.caja.x, it.caja.y, it.caja.w, it.caja.h).contains (q) && d > 0.9f) { d = 0.9f; mejor = i; } }
        else if (it.q == qPantalla && f.pulsa) { if (juce::Rectangle<float> (it.x, it.y, it.w, it.h).contains (q) && mejor < 0) mejor = i; }
        else if (it.q == qCelula) { if (mejor < 0 && q.getDistanceFrom ({ it.x, it.y }) < it.r * 1.2f) mejor = i; }      // solo para explicarla
    }
    return mejor;
}
void PanelFoto::mouseMove (const juce::MouseEvent& e)
{
    const int k = bajo (e.position); if (k == encima) return; if (encima >= 0) repaint (zona (panel.items[encima])); encima = k; if (k >= 0) repaint (zona (panel.items[k]));
    const auto q = k >= 0 ? panel.items[k].q : qCelula; setMouseCursor (k < 0 || q == qCelula ? juce::MouseCursor::NormalCursor : (q == qPerilla ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::PointingHandCursor)); if (f.ayuda) f.ayuda (k >= 0 && (q == qPerilla || q == qPalanca || q == qBoton) ? panel.items[k].p : (q == qPantalla ? -2 - panel.items[k].p : (k >= 0 ? -9 : -1)), k >= 0 ? zona (panel.items[k]) : juce::Rectangle<int>(), false);
}
void PanelFoto::mouseExit (const juce::MouseEvent&) { if (encima >= 0) repaint (zona (panel.items[encima])); encima = -1; if (f.ayuda) f.ayuda (-1, {}, false); }
void PanelFoto::mouseDown (const juce::MouseEvent& e)
{
    const int k = bajo (e.position); agarrado = -1; movio = false; if (k < 0) { if (e.mods.isPopupMenu() && f.menu) f.menu (-1, e.getScreenPosition()); return; } const auto& it = panel.items[k];
    if (e.mods.isPopupMenu()) { if (f.menu) f.menu (it.q == qEncendido || it.q == qPantalla ? -1 : it.p, e.getScreenPosition()); return; }
    if (it.q == qEncendido) { if (f.alterna) f.alterna(); return; } if (it.q == qPantalla) { if (f.pulsa) f.pulsa (-1 - it.p); return; }
    if (it.q == qPalanca) { const int n = it.pasos; int v = juce::roundToInt (f.valor (it.p) * (float) (n - 1)); if (n == 2) v = 1 - v; else v = e.position.y < it.y * escala() ? std::min (n - 1, v + 1) : std::max (0, v - 1); const float x = (float) v / (float) (n - 1); f.mueve (it.p, x, 0); f.mueve (it.p, x, 1); f.mueve (it.p, x, 2); if (f.ayuda) f.ayuda (it.p, zona (it), true); return; }
    if (it.q == qCelula) return; agarrado = k; if (it.q == qBoton) return; valIni = acum = f.valor (it.p); ult = e.position; f.mueve (it.p, valIni, 0); if (f.ayuda) f.ayuda (it.p, zona (it), true);
}
void PanelFoto::mouseDrag (const juce::MouseEvent& e)
{
    if (agarrado < 0) return; const auto& it = panel.items[agarrado]; if (it.q != qPerilla) return; const auto d = e.position - ult; ult = e.position; movio = true;
    acum = juce::jlimit (0.0f, 1.0f, acum + (d.x * 0.5f - d.y) / (it.pasos > 0 ? std::max (90.0f, 26.0f * (float) it.pasos) : 210.0f) / juce::jmax (0.7f, std::min (1.4f, escala())) * (e.mods.isShiftDown() || e.mods.isCommandDown() ? 0.15f : 1.0f)); const float v = it.pasos > 1 ? std::round (acum * (float) (it.pasos - 1)) / (float) (it.pasos - 1) : acum;
    if (std::abs (v - f.valor (it.p)) > 1.0e-5f) { f.mueve (it.p, v, 1); if (f.ayuda) f.ayuda (it.p, zona (it), true); }
}
void PanelFoto::mouseUp (const juce::MouseEvent& e)
{
    if (agarrado < 0) return; const auto& it = panel.items[agarrado]; const int p = it.p; if (it.q == qBoton) { const bool dentro = bajo (e.position) == agarrado; agarrado = -1; if (dentro && f.pulsa) f.pulsa (p); return; }
    f.mueve (p, f.valor (p), 2); agarrado = -1; if (f.ayuda) f.ayuda (bajo (e.position) >= 0 ? p : -1, zona (it), false);
}
void PanelFoto::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int k = bajo (e.position); if (k < 0 || panel.items[k].q != qPerilla || ! f.fabrica) return; const int p = panel.items[k].p; const float v = f.fabrica (p); f.mueve (p, v, 0); f.mueve (p, v, 1); f.mueve (p, v, 2); acum = v; if (f.ayuda) f.ayuda (p, zona (panel.items[k]), true);
}
void PanelFoto::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int k = bajo (e.position); if (k < 0 || panel.items[k].q != qPerilla || agarrado >= 0) { Component::mouseWheelMove (e, w); return; } const auto& it = panel.items[k]; float v = f.valor (it.p); const float dy = w.isReversed ? -w.deltaY : w.deltaY;
    if (it.pasos > 1) { ruedaAcum += dy; if (std::abs (ruedaAcum) < 0.10f) return; v = juce::jlimit (0.0f, 1.0f, v + (ruedaAcum > 0 ? 1.0f : -1.0f) / (float) (it.pasos - 1)); ruedaAcum = 0; } else v = juce::jlimit (0.0f, 1.0f, v + dy * (e.mods.isShiftDown() ? 0.03f : 0.16f));
    f.mueve (it.p, v, 0); f.mueve (it.p, v, 1); f.mueve (it.p, v, 2); if (f.ayuda) f.ayuda (it.p, zona (it), true);
}

void PanelFoto::icono (juce::Graphics& g, const juce::String& c, juce::Rectangle<float> r, juce::Colour col)
{
    const float L = std::min (r.getWidth(), r.getHeight()), u = L / 20.0f; g.setColour (col); const auto o = r.getCentre(); juce::Path p; const juce::PathStrokeType t (1.7f * u, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); auto X = [&] (float x) { return o.x + x * u; }; auto Y = [&] (float y) { return o.y + y * u; };
    if (c == "energia") { p.addCentredArc (X (0), Y (0.4f), 5 * u, 5 * u, 0, 0.62f, juce::MathConstants<float>::twoPi - 0.62f, true); p.startNewSubPath (X (0), Y (-6.2f)); p.lineTo (X (0), Y (-0.6f)); g.strokePath (p, t); }
    else if (c == "x") { p.startNewSubPath (X (-4), Y (-4)); p.lineTo (X (4), Y (4)); p.startNewSubPath (X (4), Y (-4)); p.lineTo (X (-4), Y (4)); g.strokePath (p, t); }
    else if (c == "sube" || c == "baja") { const float q = c == "sube" ? 1.0f : -1.0f; const float k = 1.5f; p.addTriangle (X (-4 * k), Y (2.4f * q * k), X (4 * k), Y (2.4f * q * k), X (0), Y (-2.6f * q * k)); g.fillPath (p); }
    else if (c == "copia" || c == "copiaR") { const float q = c == "copia" ? 1.0f : -1.0f; p.startNewSubPath (X (-5 * q), Y (0)); p.lineTo (X (4.5f * q), Y (0)); p.startNewSubPath (X (1 * q), Y (-3.6f)); p.lineTo (X (5 * q), Y (0)); p.lineTo (X (1 * q), Y (3.6f)); g.strokePath (p, t); }
    else if (c == "deshace" || c == "rehace") { const float q = c == "deshace" ? 1.0f : -1.0f; p.startNewSubPath (X (-5.2f * q), Y (-1.6f)); p.lineTo (X (1.6f * q), Y (-1.6f)); p.addCentredArc (X (1.6f * q), Y (1.6f), 3.2f * u, 3.2f * u, 0, 0, q * juce::MathConstants<float>::pi, false); p.lineTo (X (-2.4f * q), Y (4.8f)); p.startNewSubPath (X (-2.2f * q), Y (-4.8f)); p.lineTo (X (-5.6f * q), Y (-1.6f)); p.lineTo (X (-2.2f * q), Y (1.6f)); g.strokePath (p, t); }
    else if (c == "ajustes") { for (int i = 0; i < 3; ++i) { const float y = -4.4f + 4.4f * (float) i, k = i == 0 ? 2.4f : (i == 1 ? -2.6f : 1.0f); g.fillRoundedRectangle (X (-6), Y (y - 0.6f), 12 * u, 1.2f * u, 0.6f * u); g.fillEllipse (X (k - 1.9f), Y (y - 1.9f), 3.8f * u, 3.8f * u); } }
}
