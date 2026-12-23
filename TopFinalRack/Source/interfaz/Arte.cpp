#include "Arte.h"
#include "TopFinalRackArte.h"

static const char* recurso (const juce::String& archivo, int& n) { return rackarte::getNamedResource (archivo.replaceCharacter ('.', '_').removeCharacters ("-").toRawUTF8(), n); }      // el guion desaparece en los nombres que genera JUCE

Arte::Arte()
{
    auto t = [] (const char* a) { int n = 0; const char* d = recurso (a, n); return d != nullptr ? juce::Typeface::createSystemTypefaceFor (d, (size_t) n) : juce::Typeface::Ptr(); };
    f5 = t ("barlow-condensed-500.ttf"); f6 = t ("barlow-condensed-600.ttf"); f7 = t ("oswald-500.ttf"); fp = t ("share-tech-mono-400.ttf");
}
juce::Font Arte::letra (float alto, int peso) const { auto t = peso <= 5 ? f5 : (peso == 6 ? f6 : f7); return t != nullptr ? juce::Font (juce::FontOptions (t).withHeight (alto)) : juce::Font (juce::FontOptions (alto)); }
juce::Font Arte::pantalla (float alto) const { return fp != nullptr ? juce::Font (juce::FontOptions (fp).withHeight (alto)) : juce::Font (juce::FontOptions (alto)); }

juce::Image Arte::lee (const juce::String& a) { int n = 0; const char* d = recurso (a, n); return d != nullptr ? juce::ImageFileFormat::loadFrom (d, (size_t) n) : juce::Image(); }
const arte::Panel& Arte::panel (const juce::String& id) { for (auto& p : arte::paneles) if (id == p.id) return p; return arte::paneles[0]; }

// reduccion con nucleo de Lanczos: cada pixel de pantalla pesa todos los de la foto que le tocan
juce::Image Arte::remuestrea (const juce::Image& src, float sx, float sy, float sw, float sh, int dw, int dh)
{
    if (! src.isValid() || dw < 1 || dh < 1) return {};
    const bool alfa = src.hasAlphaChannel(); const int W = src.getWidth(), H = src.getHeight(), nc = alfa ? 4 : 3; juce::Image out (alfa ? juce::Image::ARGB : juce::Image::RGB, dw, dh, true);
    struct Peso { int i0; std::vector<float> w; };
    auto pesos = [] (float o, float largo, int d, int lim)
    {
        std::vector<Peso> v ((size_t) d); const float f = largo / (float) d, e = std::max (1.0f, f), R = 2.0f * e;
        for (int k = 0; k < d; ++k)
        {
            const float c = o + ((float) k + 0.5f) * f - 0.5f; const int a = (int) std::ceil (c - R), b = (int) std::floor (c + R); auto& p = v[(size_t) k]; p.i0 = juce::jlimit (0, lim - 1, a); const int i1 = juce::jlimit (0, lim - 1, b); p.w.assign ((size_t) (i1 - p.i0 + 1), 0.0f); float s = 0;
            for (int i = a; i <= b; ++i) { const float x = ((float) i - c) / e; float w = std::abs (x) < 1.0e-4f ? 1.0f : (std::abs (x) >= 2.0f ? 0.0f : std::sin (3.14159265f * x) * std::sin (1.57079633f * x) / (4.9348022f * x * x)); p.w[(size_t) (juce::jlimit (0, lim - 1, i) - p.i0)] += w; s += w; }
            for (auto& w : p.w) w /= s;
        }
        return v;
    };
    const auto px = pesos (sx, sw, dw, W), py = pesos (sy, sh, dh, H); int y0 = H, y1 = 0; for (auto& p : py) { y0 = std::min (y0, p.i0); y1 = std::max (y1, p.i0 + (int) p.w.size()); }
    std::vector<float> t ((size_t) (std::max (1, y1 - y0) * dw * nc)); const juce::Image::BitmapData s (src, juce::Image::BitmapData::readOnly);
    for (int y = y0; y < y1; ++y)
    {
        const juce::uint8* l = s.getLinePointer (y); float* o = &t[(size_t) ((y - y0) * dw * nc)];
        for (int x = 0; x < dw; ++x, o += nc) { const auto& p = px[(size_t) x]; const juce::uint8* q = l + p.i0 * s.pixelStride; float a[4] {}; for (float w : p.w) { for (int c = 0; c < nc; ++c) a[c] += w * (float) q[c]; q += s.pixelStride; } for (int c = 0; c < nc; ++c) o[c] = a[c]; }
    }
    juce::Image::BitmapData d (out, juce::Image::BitmapData::writeOnly); std::vector<float> fila ((size_t) (dw * nc));
    for (int y = 0; y < dh; ++y)
    {
        std::fill (fila.begin(), fila.end(), 0.0f); const auto& p = py[(size_t) y]; int k = p.i0 - y0; for (float w : p.w) { const float* q = &t[(size_t) (k++ * dw * nc)]; for (size_t i = 0; i < fila.size(); ++i) fila[i] += w * q[i]; }
        juce::uint8* o = d.getLinePointer (y); const float* q = fila.data();
        for (int x = 0; x < dw; ++x, q += nc, o += d.pixelStride)
        {
            const float tope = alfa ? juce::jlimit (0.0f, 255.0f, q[3]) : 255.0f; for (int c = 0; c < 3; ++c) o[c] = (juce::uint8) juce::roundToInt (juce::jlimit (0.0f, tope, q[c])); if (alfa) o[3] = (juce::uint8) juce::roundToInt (tope); else if (d.pixelStride == 4) o[3] = 255;
        }
    }
    return out;
}

juce::Image Arte::compone (const arte::Panel& p, bool on, const std::vector<int>& est, bool leds, int w, int h)
{
    const juce::String id (p.id); auto im = lee (id + (on ? "_on.jpg" : "_off.jpg")); if (! im.isValid()) im = lee (id + "_on.jpg"); if (! im.isValid()) return {};
    juce::Image par; size_t k = 0;
    for (int i = 0; i < p.n; ++i)
    {
        const auto& it = p.items[i]; int q = -1;
        if (it.q == arte::qPalanca || it.q == arte::qBoton) { q = it.parche + juce::jlimit (0, std::max (0, it.nParches - 1), k < est.size() ? est[k] : 0); ++k; } else if (it.q == arte::qLeds && leds) q = it.parche;
        if (q < 0 || q >= p.nParches) continue;
        if (! par.isValid()) { par = lee (id + "_par.jpg"); if (! par.isValid()) break; }
        // los bordes del parche se funden con la foto en 4 pixeles
        const auto& r = p.parches[q]; const int X = juce::roundToInt (it.caja.x * 2), Y = juce::roundToInt (it.caja.y * 2); juce::Image::BitmapData a (par, juce::Image::BitmapData::readOnly), b (im, juce::Image::BitmapData::readWrite);
        for (int y = 0; y < r.h; ++y) for (int x = 0; x < r.w; ++x)
        {
            const int ox = X + x, oy = Y + y; if (ox < 0 || oy < 0 || ox >= im.getWidth() || oy >= im.getHeight() || r.x + x >= par.getWidth() || r.y + y >= par.getHeight()) continue;
            const int m = std::min ({ x + 1, y + 1, r.w - x, r.h - y, 4 }); const auto* s = a.getPixelPointer (r.x + x, r.y + y); auto* d = b.getPixelPointer (ox, oy); for (int c = 0; c < 3; ++c) d[c] = (juce::uint8) ((s[c] * m + d[c] * (4 - m) + 2) / 4);
        }
    }
    return remuestrea (im, 0, 0, (float) im.getWidth(), (float) im.getHeight(), w, h);
}

const Arte::Bloque& Arte::bloque (const juce::String& a)
{
    auto it = bloques.find (a); if (it != bloques.end()) return it->second;
    Bloque b; int n = 0; if (const char* d = recurso (a, n)) { auto u = [d] (int i) { return (int) juce::ByteOrder::littleEndianInt (d + i * 4); }; b.n = u (0); b.w = u (1); b.h = u (2); b.pos = reinterpret_cast<const juce::uint32*> (d + 12); b.d = d + 12 + (b.n + 1) * 4; }
    return bloques.emplace (a, b).first->second;
}
int Arte::cuadros (const juce::String& a) { return bloque (a).n; }
juce::Image Arte::abre (const Bloque& b, int k) const
{
    if (b.d == nullptr || b.n == 0) return {}; k = juce::jlimit (0, b.n - 1, k); auto p = [&b] (int i) { return (size_t) juce::ByteOrder::littleEndianInt (b.pos + i); }; return juce::ImageFileFormat::loadFrom (b.d + p (k), p (k + 1) - p (k));
}

const Arte::Pieza& Arte::perilla (int tira, float x, float y, float r, float f, int k)
{
    const auto& t = arte::tiras[juce::jlimit (0, (int) std::size (arte::tiras) - 1, tira)]; const juce::String llave = "k" + juce::String (tira) + "_" + juce::String (juce::roundToInt (x * 8)) + "_" + juce::String (juce::roundToInt (y * 8)) + "_" + juce::String (r, 1) + "_" + juce::String (k);
    auto it = piezas.find (llave); if (it != piezas.end()) return it->second; if (piezas.size() > 900) piezas.clear();
    Pieza p; const auto im = abre (bloque ("k_" + juce::String (t.id) + ".bin"), k);
    if (im.isValid())
    {
        // color a la izquierda, silueta a la derecha
        const int L = im.getHeight(); juce::Image c (juce::Image::ARGB, L, L, false); { juce::Image::BitmapData a (im, juce::Image::BitmapData::readOnly), b (c, juce::Image::BitmapData::writeOnly); for (int j = 0; j < L; ++j) for (int i = 0; i < L; ++i) { auto s = a.getPixelColour (i, j); const auto al = a.getPixelColour (i + L, j).getGreen(); reinterpret_cast<juce::PixelARGB*> (b.getPixelPointer (i, j))->set (juce::PixelARGB (al < 6 ? (juce::uint8) 0 : al, (juce::uint8) (al < 6 ? 0 : s.getRed() * al / 255), (juce::uint8) (al < 6 ? 0 : s.getGreen() * al / 255), (juce::uint8) (al < 6 ? 0 : s.getBlue() * al / 255))); } }
        const float e = r / t.r, lado = (float) L * 0.5f * e, x0 = x - lado * 0.5f, y0 = y - lado * 0.5f + 0.13f * r; p.x = (int) std::floor (x0 * f); p.y = (int) std::floor (y0 * f); const int x1 = (int) std::ceil ((x0 + lado) * f), y1 = (int) std::ceil ((y0 + lado) * f); const float q = 2.0f / e;
        p.im = remuestrea (c, ((float) p.x / f - x0) * q, ((float) p.y / f - y0) * q, (float) (x1 - p.x) / f * q, (float) (y1 - p.y) / f * q, x1 - p.x, y1 - p.y);
    }
    return piezas.emplace (llave, std::move (p)).first->second;
}
const Arte::Pieza& Arte::cuadro (const juce::String& a, arte::Rect d, float f, int k)
{
    const juce::String llave = a + "_" + juce::String (k); auto it = piezas.find (llave); if (it != piezas.end()) return it->second;
    Pieza p; const auto im = abre (bloque (a), k); if (im.isValid()) { p.x = (int) std::ceil (d.x * f); p.y = (int) std::ceil (d.y * f); const int x1 = (int) std::floor ((d.x + d.w) * f), y1 = (int) std::floor ((d.y + d.h) * f); p.im = remuestrea (im, ((float) p.x / f - d.x) * 2, ((float) p.y / f - d.y) * 2, (float) (x1 - p.x) / f * 2, (float) (y1 - p.y) / f * 2, x1 - p.x, y1 - p.y); }
    return piezas.emplace (llave, std::move (p)).first->second;
}
const juce::Image& Arte::mini (const juce::String& id, int alto)
{
    const juce::String llave = id + juce::String (alto); auto it = minis.find (llave); if (it != minis.end()) return it->second;
    auto im = lee (id + "_mini.png"); if (im.isValid()) { im = im.convertedToFormat (juce::Image::ARGB); im = remuestrea (im, 0, 0, (float) im.getWidth(), (float) im.getHeight(), std::max (1, im.getWidth() * alto / im.getHeight()), alto); } return minis.emplace (llave, im).first->second;
}
