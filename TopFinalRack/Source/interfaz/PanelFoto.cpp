#include "PanelFoto.h"
using namespace arte;

PanelFoto::PanelFoto (Arte& a, const Panel& p, Fuente fu) : panel (p), arte_ (a), f (std::move (fu)) { valDib.assign ((size_t) p.n, -1.0f); luz = luzDib = f.encendido && ! f.encendido() ? 0.0f : 1.0f; estDib = estados(); setOpaque (true); }

std::vector<int> PanelFoto::estados() const
{
    std::vector<int> v; for (int i = 0; i < panel.n; ++i) { const auto& it = panel.items[i]; if (it.q == qPalanca) v.push_back (juce::roundToInt (f.valor (it.p) * (float) (it.pasos - 1))); else if (it.q == qBoton) v.push_back ((agarrado == i || f.valor (it.p) > 0.5f) ? 1 : 0); } return v;
}
juce::Rectangle<int> PanelFoto::zona (const Item& it) const
{
    const float s = escala(); juce::Rectangle<float> r;
    if (it.q == qPerilla) r = { it.x - it.r * 1.32f, it.y - it.r * 1.32f, it.r * 2.64f, it.r * 2.90f }; else if (it.q == qScope) r = { it.x - it.r, it.y - it.r, it.r * 2, it.r * 2 }; else if (it.q == qAguja || it.q == qPantalla || it.q == qValvulas) r = { it.x, it.y, it.w, it.h }; else r = { it.caja.x, it.caja.y, it.caja.w, it.caja.h };
    return (r * s).getSmallestIntegerContainer();
}
void PanelFoto::prepara (float pf)
{
    const float n = (float) getWidth() * pf / panel.w; if (std::abs (n - fis) > 1.0e-4f) { fis = n; foto[0] = foto[1] = fotoLed = {}; }
}

float PanelFoto::angulo (int e, float v)
{
    if (e == 0) return juce::jlimit (-47.5f, 47.5f, -46.0f + 92.0f * std::max (0.0f, v) * 0.70795f);       // VU: la aguja sigue a la tension; v = 1 es 0 VU
    if (e == 1) return 43.0f - 86.0f * std::pow (juce::jlimit (0.0f, 21.0f, v) / 20.0f, 0.72f);
    return juce::jlimit (-46.0f, 46.0f, 44.0f * v);
}
void PanelFoto::pintaAguja (juce::Graphics& g, const Item& it, const Aguja& a, juce::Colour c, float gr)
{
    const float s = escala(), an = juce::degreesToRadians ((float) a.x), px = it.px * s, py = it.py * s, L = it.largo * s; auto traza = [&] (float dx, float dy, juce::Colour q, float w) { juce::Path p; p.addTriangle (-w * 0.75f, 0, w * 0.75f, 0, w * 0.20f, -L); p.addTriangle (-w * 0.75f, 0, w * 0.20f, -L, -w * 0.20f, -L); g.setColour (q); g.fillPath (p, juce::AffineTransform::rotation (an).translated (px + dx, py + dy)); };
    traza (2.2f * s, 2.6f * s, juce::Colours::black.withAlpha (0.16f), gr * 2.0f); traza (1.3f * s, 1.6f * s, juce::Colours::black.withAlpha (0.20f), gr * 1.3f); traza (0, 0, c, gr);
}
void PanelFoto::pintaScope (juce::Graphics& g, const Item& it)
{
    if (! scope.isValid()) return; const float s = escala(); const auto r = juce::Rectangle<float> ((it.x - it.r) * s, (it.y - it.r) * s, it.r * 2 * s, it.r * 2 * s); g.setOpacity (luz); g.drawImage (scope, r, juce::RectanglePlacement::stretchToFit); g.setOpacity (1.0f);
}

void PanelFoto::paint (juce::Graphics& g)
{
    prepara (g.getInternalContext().getPhysicalPixelScaleFactor()); const float s = escala(), pf = fis / s; const int W = juce::roundToInt ((float) getWidth() * pf), H = juce::roundToInt ((float) getHeight() * pf); const auto inv = juce::AffineTransform::scale (1.0f / pf);
    auto pide = [&] (int on) -> juce::Image& { if (! foto[on].isValid()) foto[on] = Arte::compone (panel, on == 1, estDib, false, W, H); return foto[on]; };
    g.setOpacity (1.0f); if (luz < 0.999f) g.drawImageTransformed (pide (0), inv);      // el color de lo anterior tambien cambia la opacidad de las fotos: se repone antes de cada una
    if (luz > 0.001f) { g.setOpacity (luz); g.drawImageTransformed (pide (1), inv); g.setOpacity (1.0f); }
    const auto clip = g.getClipBounds(); bool hayLeds = false;
    for (int i = 0; i < panel.n; ++i)
    {
        const auto& it = panel.items[i]; const auto z = zona (it); if (! clip.intersects (z)) continue;
        switch (it.q)
        {
            case qValvulas: if (luz > 0.01f) { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (z); const float falta = 0.30f * (1.0f - tibio); if (falta > 0.02f) { g.setOpacity (falta * luz); g.drawImageTransformed (pide (0), inv); g.setOpacity (1.0f); } } break;      // las valvulas respiran con la musica
            case qPerilla:
            {
                const auto& t = tiras[it.tira]; const float an = -it.ang + 2 * it.ang * valDib[(size_t) i]; const int k = juce::jlimit (0, t.cuadros - 1, juce::roundToInt ((an + 150.0f) / 300.0f * (float) (t.cuadros - 1))); const auto& p = arte_.perilla (it.tira, it.x, it.y, it.r, fis, k); g.setOpacity (1.0f); g.drawImageTransformed (p.im, juce::AffineTransform::translation ((float) p.x, (float) p.y).scaled (1.0f / pf));
                if (i == encima || i == agarrado) { g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillEllipse (juce::Rectangle<float> (it.r * 1.5f * s, it.r * 1.5f * s).withCentre ({ it.x * s, (it.y + it.r * 0.18f) * s })); } break;
            }
            case qAguja:
            {
                juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (z.reduced (1)); const int est = it.extra / 10 % 10, n = it.extra / 100; const float gr = std::max (1.5f, it.w / 80.0f) * s; const auto col = est == 2 ? juce::Colour (0xffff7a2a) : juce::Colour (0xff17110d);
                if (n > 1) pintaAguja (g, it, ag[1], juce::Colour (0xffa01710), gr * 0.9f); pintaAguja (g, it, ag[(size_t) (n > 1 ? 0 : juce::jlimit (0, 3, it.p))], col, gr);
                // reflejo del vidrio, por delante de la aguja
                juce::Path p; const auto r = z.toFloat(); p.addQuadrilateral (r.getX(), r.getY(), r.getX() + r.getWidth() * 0.46f, r.getY(), r.getX() + r.getWidth() * 0.22f, r.getBottom(), r.getX(), r.getBottom()); g.setGradientFill ({ juce::Colours::white.withAlpha (est == 2 ? 0.07f : 0.13f), r.getTopLeft(), juce::Colours::white.withAlpha (0.015f), { r.getX() + r.getWidth() * 0.34f, r.getBottom() }, false }); g.fillPath (p); break;
            }
            case qScope: pintaScope (g, it); break;
            case qOjo: if (luz > 0.01f) { const auto& p = arte_.cuadro (juce::String (panel.id) + "_ojo.bin", it.caja, fis, cuadroOjo); g.setOpacity (luz); g.drawImageTransformed (p.im, juce::AffineTransform::translation ((float) p.x, (float) p.y).scaled (1.0f / pf)); g.setOpacity (1.0f); } break;
            case qCarretes: { const auto& p = arte_.cuadro (juce::String (panel.id) + "_car.bin", it.caja, fis, cuadroCar); g.setOpacity (0.35f + 0.65f * luz); g.drawImageTransformed (p.im, juce::AffineTransform::translation ((float) p.x, (float) p.y).scaled (1.0f / pf)); g.setOpacity (1.0f); break; }
            case qLeds: hayLeds = true; break;
            case qBoton: { const auto t = f.rotulo ? f.rotulo (it.p) : juce::String(); if (t.isNotEmpty()) { const bool a = agarrado == i || f.valor (it.p) > 0.5f; const auto col = a ? juce::Colour (0xffffa53a) : (i == encima ? juce::Colours::white : juce::Colour (0xffcfcec8)); const auto r = juce::Rectangle<float> (it.w * s, it.h * s).withCentre ({ it.x * s, (it.y + (a ? 0.4f : -0.6f)) * s }); if (a) { g.setColour (juce::Colour (0x18ffa53a)); g.fillRoundedRectangle (r, 3.0f * s); } if (t.startsWithChar ('@')) icono (g, t.substring (1), r, col); else { g.setFont (arte_.letra (std::min (11.5f, it.h * 0.56f) * s)); g.setColour (col); g.drawText (t, r, juce::Justification::centred, false); } } break; }
            case qPantalla: if (f.pantalla) { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (z); f.pantalla (g, z.toFloat(), luz); } break;
            case qPalanca: case qEncendido: break;
        }
    }
    if (hayLeds && luz > 0.01f)
    {
        if (! fotoLed.isValid()) fotoLed = Arte::compone (panel, true, estDib, true, W, H);
        juce::RectangleList<int> l; for (int i = 0; i < panel.n; ++i) { const auto& it = panel.items[i]; if (it.q != qLeds) continue; const int n = nivelDib[(size_t) juce::jlimit (0, 3, it.p)]; if (n <= 0) continue; juce::Rectangle<float> r (it.x, it.y, it.w, it.h); if (it.extra == 1) r.setHeight (it.h * (float) n / (float) it.pasos); else r.setWidth (it.w * (float) n / (float) it.pasos); l.add ((r * s).toNearestInt()); }
        if (! l.isEmpty()) { juce::Graphics::ScopedSaveState ss (g); if (g.reduceClipRegion (l)) { g.setOpacity (luz); g.drawImageTransformed (fotoLed, inv); } }
    }
}

void PanelFoto::anima (double dt)
{
    // encendido: las valvulas y las luces tardan un momento, como en un equipo de verdad
    const float meta = f.encendido && ! f.encendido() ? 0.0f : 1.0f; if (std::abs (luz - meta) > 1.0e-4f) { const float d = (float) dt / (meta > 0.5f ? 0.45f : 0.22f); luz = meta > luz ? std::min (meta, luz + d) : std::max (meta, luz - d); repaint(); }
    const auto e = estados(); if (e != estDib) { estDib = e; foto[0] = foto[1] = fotoLed = {}; repaint(); }
        for (int i = 0; i < panel.n; ++i)
    {
        const auto& it = panel.items[i];
        if (it.q == qPerilla) { const float v = f.valor (it.p); if (std::abs (v - valDib[(size_t) i]) > 0.0008f) { valDib[(size_t) i] = v; repaint (zona (it)); } }
        else if (it.q == qAguja)
        {
            const int n = it.extra / 100, esc = it.extra % 10; bool m = false; for (int k = 0; k < std::max (1, n); ++k) { auto& a = ag[(size_t) (n > 1 ? k : juce::jlimit (0, 3, it.p))]; const float to = angulo (esc, luz > 0.5f && f.aguja ? f.aguja (n > 1 ? k : it.p) : 0.0f); const double w = 17.0, z = 0.78; for (int q = 0; q < 4; ++q) { const double h = std::min (0.02, dt * 0.25); a.v += h * (w * w * (to - a.x) - 2 * z * w * a.v); a.x += h * a.v; } if (std::abs (a.x - a.dib) > 0.12) { a.dib = (float) a.x; m = true; } } if (m) repaint (zona (it));
        }
        else if (it.q == qLeds) { const auto k = (size_t) juce::jlimit (0, 3, it.p); const float v = luz > 0.5f && f.aguja ? f.aguja (it.p) : 0.0f; nivel[k] = v > nivel[k] ? v : std::max (v, nivel[k] - (float) dt * 1.6f); const int n = juce::jlimit (0, it.pasos, (int) std::floor (nivel[k] * (float) it.pasos + 0.35f)); if (n != nivelDib[k]) { nivelDib[k] = n; repaint (zona (it)); } }
        else if (it.q == qOjo) { const double to = luz > 0.5f && f.aguja ? std::pow (juce::jlimit (0.0, 1.0, (double) f.aguja (it.p) / 12.0), 0.65) : 0.0; ojo += (to - ojo) * std::min (1.0, dt * (to > ojo ? 26 : 9)); const int n = std::max (1, it.pasos), k = juce::jlimit (0, n - 1, (int) std::lround (ojo * (n - 1))); if (k != cuadroOjo) { cuadroOjo = k; repaint (zona (it)); } }
        else if (it.q == qCarretes) { const float to = luz > 0.5f && f.gira && f.gira() ? 1.0f : 0.0f; vel += (to - vel) * (float) std::min (1.0, dt * (to > vel ? 1.6 : 2.2)); if (vel > 0.01f) { const float ips = f.valor (2); giro += vel * (float) dt * (9.0f + 13.0f * ips); const int n = std::max (1, it.pasos), k = (int) giro % n; if (giro > 1.0e5f) giro = 0; if (k != cuadroCar) { cuadroCar = k; repaint (zona (it)); } } }
        else if (it.q == qValvulas) { const float to = f.brillo ? juce::jlimit (0.0f, 1.0f, f.brillo()) : 1.0f; tibio += (to - tibio) * (float) std::min (1.0, dt * (to > tibio ? 7.0 : 2.5)); if (std::abs (tibio - tibioDib) > 0.05f) { tibioDib = tibio; repaint (zona (it)); } }
        else if (it.q == qScope && f.puntos)
        {
            const int L = std::max (40, juce::roundToInt (it.r * 2 * escala())); if (! scope.isValid() || scope.getWidth() != L) scope = juce::Image (juce::Image::ARGB, L, L, true, juce::SoftwareImageType()); float l[512], r[512]; const int n = luz > 0.5f ? f.puntos (l, r, 512) : 0; bool vive = n > 0;
            { juce::Image::BitmapData d (scope, juce::Image::BitmapData::readWrite); for (int y = 0; y < L; ++y) { auto* q = d.getLinePointer (y); for (int x = 0; x < L * 4; ++x) if (q[x] > 0) { q[x] = (juce::uint8) (q[x] * 196 / 256); vive = true; } } }      // el fosforo se apaga poco a poco
            if (n > 1) { juce::Graphics g (scope); juce::Path p; const float c = (float) L * 0.5f, R = c * 0.92f; for (int k = 0; k < n; ++k) { float x = (r[k] - l[k]) * 0.7071f, y = (l[k] + r[k]) * 0.7071f; const float m = std::sqrt (x * x + y * y), e2 = m > 1.0e-6f ? std::min (1.0f, std::pow (m, 0.62f)) / m : 0.0f; x = c + x * e2 * R; y = c - y * e2 * R; k == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y); } g.setColour (juce::Colour (0x3835ff7a)); g.strokePath (p, juce::PathStrokeType (2.6f * escala())); g.setColour (juce::Colour (0xa0b8ffd0)); g.strokePath (p, juce::PathStrokeType (0.8f * escala())); }
            if (vive) repaint (zona (it));
        }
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
    }
    return mejor;
}
void PanelFoto::mouseMove (const juce::MouseEvent& e)
{
    const int k = bajo (e.position); if (k == encima) return; if (encima >= 0) repaint (zona (panel.items[encima])); encima = k; if (k >= 0) repaint (zona (panel.items[k]));
    const auto q = k >= 0 ? panel.items[k].q : qValvulas; setMouseCursor (k < 0 ? juce::MouseCursor::NormalCursor : (q == qPerilla ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::PointingHandCursor)); if (f.ayuda) f.ayuda (k >= 0 && (q == qPerilla || q == qPalanca || q == qBoton) ? panel.items[k].p : (q == qPantalla ? -2 : -1), k >= 0 ? zona (panel.items[k]) : juce::Rectangle<int>(), false);
}
void PanelFoto::mouseExit (const juce::MouseEvent&) { if (encima >= 0) repaint (zona (panel.items[encima])); encima = -1; if (f.ayuda) f.ayuda (-1, {}, false); }
void PanelFoto::mouseDown (const juce::MouseEvent& e)
{
    const int k = bajo (e.position); agarrado = -1; movio = false; if (k < 0) { if (e.mods.isPopupMenu() && f.menu) f.menu (-1, e.getScreenPosition()); return; } const auto& it = panel.items[k];
    if (e.mods.isPopupMenu()) { if (f.menu) f.menu (it.q == qEncendido || it.q == qPantalla ? -1 : it.p, e.getScreenPosition()); return; }
    if (it.q == qEncendido) { if (f.alterna) f.alterna(); return; } if (it.q == qPantalla) { if (f.pulsa) f.pulsa (-1); return; }
    if (it.q == qPalanca) { const int n = it.pasos; int v = juce::roundToInt (f.valor (it.p) * (float) (n - 1)); if (n == 2) v = 1 - v; else v = e.position.y < it.y * escala() ? std::min (n - 1, v + 1) : std::max (0, v - 1); const float x = (float) v / (float) (n - 1); f.mueve (it.p, x, 0); f.mueve (it.p, x, 1); f.mueve (it.p, x, 2); if (f.ayuda) f.ayuda (it.p, zona (it), true); return; }
    agarrado = k; if (it.q == qBoton) return; valIni = acum = f.valor (it.p); ult = e.position; f.mueve (it.p, valIni, 0); if (f.ayuda) f.ayuda (it.p, zona (it), true);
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
    else if (c.startsWith ("candado")) { const bool ab = c.endsWith ("0"); p.addCentredArc (X (ab ? 1.6f : 0), Y (-1.6f), 3.1f * u, 3.6f * u, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true); g.strokePath (p, t); g.fillRoundedRectangle (X (-4.6f), Y (-1.6f), 9.2f * u, 7.4f * u, 1.2f * u); }
    else if (c == "sube" || c == "baja") { const float q = c == "sube" ? 1.0f : -1.0f; const float k = 1.5f; p.addTriangle (X (-4 * k), Y (2.4f * q * k), X (4 * k), Y (2.4f * q * k), X (0), Y (-2.6f * q * k)); g.fillPath (p); }
    else if (c == "copia" || c == "copiaR") { const float q = c == "copia" ? 1.0f : -1.0f; p.startNewSubPath (X (-5 * q), Y (0)); p.lineTo (X (4.5f * q), Y (0)); p.startNewSubPath (X (1 * q), Y (-3.6f)); p.lineTo (X (5 * q), Y (0)); p.lineTo (X (1 * q), Y (3.6f)); g.strokePath (p, t); }
    else if (c == "biblioteca") { g.drawRoundedRectangle (X (-7), Y (-5.5f), 14 * u, 11 * u, 1.4f * u, 1.4f * u); g.fillRect (X (-5.4f), Y (-3.8f), 3.6f * u, 7.6f * u); for (int i = 0; i < 2; ++i) g.drawRect (X (0.0f + (float) i * 3.4f), Y (-3.8f), 2.4f * u, 7.6f * u, 0.9f * u); }
    else if (c == "ajustes") { for (int i = 0; i < 3; ++i) { const float y = -4.4f + 4.4f * (float) i, k = i == 0 ? 2.4f : (i == 1 ? -2.6f : 1.0f); g.fillRoundedRectangle (X (-6), Y (y - 0.6f), 12 * u, 1.2f * u, 0.6f * u); g.fillEllipse (X (k - 1.9f), Y (y - 1.9f), 3.8f * u, 3.8f * u); } }
}
