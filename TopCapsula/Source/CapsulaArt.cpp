#include "CapsulaArt.h"
#include "TopCapsulaData.h"

using namespace juce;
namespace capui
{
namespace
{
Image abre (const void* d, int n) { return ImageFileFormat::loadFrom (d, (size_t) n); }
struct Blob { const char* d; int n; };
Blob micBlob (int i)
{
    using namespace TopCapsulaData;
    static const Blob b[] { { mic0_cap, mic0_capSize }, { mic1_cap, mic1_capSize }, { mic2_cap, mic2_capSize }, { mic3_cap, mic3_capSize },
                            { mic4_cap, mic4_capSize }, { mic5_cap, mic5_capSize }, { mic6_cap, mic6_capSize }, { mic7_cap, mic7_capSize },
                            { mic8_cap, mic8_capSize } };
    return b[jlimit (0, 8, i)];
}
}

Image escala (const Image& src, Rectangle<int> from, int w, int h)
{
    from = from.getIntersection (src.getBounds());
    if (from.isEmpty() || w < 1 || h < 1) return {};
    if (from.getWidth() == w && from.getHeight() == h) return src.getClippedImage (from).createCopy();
    if (w > from.getWidth() || h > from.getHeight()) return src.getClippedImage (from).rescaled (w, h, Graphics::highResamplingQuality);
    const Image in = src.convertedToFormat (src.hasAlphaChannel() ? Image::ARGB : Image::RGB);
    Image out (in.getFormat(), w, h, false);
    Image::BitmapData s (in, Image::BitmapData::readOnly), d (out, Image::BitmapData::writeOnly);
    const int ps = s.pixelStride, nc = in.hasAlphaChannel() ? 4 : 3;
    // cada pixel de salida es el promedio exacto del area que cubre; pesos en punto fijo de 8 bits, separables
    struct Tramo { int a, n; };
    auto pesos = [] (int de, int a, int off, std::vector<Tramo>& t, std::vector<int>& p, int& mx)
    {
        const double k = (double) de / a; mx = (int) std::ceil (k) + 1; p.assign ((size_t) (a * mx), 0); t.resize ((size_t) a);
        for (int i = 0; i < a; ++i)
        {
            const double x0 = i * k, x1 = x0 + k; const int j0 = (int) x0, j1 = std::min (de, (int) std::ceil (x1 - 1.0e-9)); int sum = 0;
            t[(size_t) i] = { off + j0, j1 - j0 };
            for (int j = j0; j < j1; ++j) { const int q = roundToInt (256.0 * (std::min (x1, j + 1.0) - std::max (x0, (double) j)) / k); p[(size_t) (i * mx + j - j0)] = q; sum += q; }
            p[(size_t) (i * mx)] += 256 - sum;
        }
    };
    std::vector<Tramo> tx, ty; std::vector<int> px, py; int mx = 0, my = 0;
    pesos (from.getWidth(), w, from.getX(), tx, px, mx); pesos (from.getHeight(), h, from.getY(), ty, py, my);
    std::vector<int> acc ((size_t) (w * nc));
    for (int y = 0; y < h; ++y)
    {
        std::fill (acc.begin(), acc.end(), 0);
        for (int j = 0; j < ty[(size_t) y].n; ++j)
        {
            const int wy = py[(size_t) (y * my + j)]; if (wy == 0) continue;
            const uint8* row = s.getLinePointer (ty[(size_t) y].a + j); int* ac = acc.data();
            for (int x = 0; x < w; ++x, ac += nc)
            {
                const Tramo t = tx[(size_t) x]; const int* q = px.data() + x * mx; const uint8* c = row + t.a * ps; int v[4] {};
                for (int i = 0; i < t.n; ++i, c += ps) for (int k = 0; k < nc; ++k) v[k] += q[i] * c[k];
                for (int k = 0; k < nc; ++k) ac[k] += (v[k] >> 4) * wy;
            }
        }
        uint8* o = d.getLinePointer (y); const int* ac = acc.data();
        for (int x = 0; x < w; ++x, o += d.pixelStride, ac += nc) for (int k = 0; k < nc; ++k) o[k] = (uint8) jlimit (0, 255, (ac[k] + (1 << 11)) >> 12);
    }
    return out;
}

Art::Art()
{
    using namespace TopCapsulaData;
    titulo = Typeface::createSystemTypefaceFor (CapsulaTitulo_ttf, (size_t) CapsulaTitulo_ttfSize);
    versal = Typeface::createSystemTypefaceFor (CapsulaVersal_ttf, (size_t) CapsulaVersal_ttfSize);
    media = Typeface::createSystemTypefaceFor (YsabeauOfficeSemiBold_ttf, (size_t) YsabeauOfficeSemiBold_ttfSize);
    fuerte = Typeface::createSystemTypefaceFor (YsabeauOfficeExtraBold_ttf, (size_t) YsabeauOfficeExtraBold_ttfSize);
    aguja = abre (aguja_png, aguja_pngSize); cursor = abre (cursor_png, cursor_pngSize);
}
const Image& Art::mueble (float s)
{
    if (std::abs (s - hecho) > 1.0e-4f || fondo.isNull())
    {
        const int w = roundToInt (W * s), h = roundToInt (H * s);
        const auto a = abre (TopCapsulaData::gabinete_jpg, TopCapsulaData::gabinete_jpgSize), b = abre (TopCapsulaData::luces_jpg, TopCapsulaData::luces_jpgSize);
        fondo = escala (a, a.getBounds(), w, h); luces = escala (b, b.getBounds(), w, h); hecho = s;
    }
    return fondo;
}
const Image& Art::encendido (float s) { mueble (s); return luces; }

// el paquete de cada microfono: 'CAP2', cantidad, esquina del recuadro (x, y) y, por cada imagen, su posicion y su largo
// (enteros de 32 bits). Primero las 16 vistas y despues los 16 brillos.
Image Art::trozo (int mic, int i) const
{
    const auto b = micBlob (mic); if (b.n < 16 + 8 * 2 * vistas) return {};
    const auto* q = b.d + 16 + 8 * i; const int pos = (int) ByteOrder::littleEndianInt (q), len = (int) ByteOrder::littleEndianInt (q + 4);
    if (pos < 0 || len <= 0 || pos > b.n - len) return {};
    return abre (b.d + pos, len);
}
Image Art::brillo (int mic, int cual) const { return trozo (mic, vistas + jlimit (0, vistas - 1, cual)); }
Image Art::vista (int mic, int cual)
{
    if (mic != deQuien || entera.isNull()) { entera = trozo (mic, 0); deQuien = mic; }
    if (cual <= 0 || entera.isNull()) return entera;
    const auto t = trozo (mic, jlimit (1, vistas - 1, cual)); if (t.isNull()) return entera;
    const auto b = micBlob (mic); const int x0 = (int) ByteOrder::littleEndianInt (b.d + 8), y0 = (int) ByteOrder::littleEndianInt (b.d + 12);
    Image o = entera.createCopy(); const auto r = Rectangle<int> (x0, y0, t.getWidth(), t.getHeight()).getIntersection (o.getBounds()); if (r.isEmpty()) return o;
    const Image::BitmapData s (t, Image::BitmapData::readOnly); Image::BitmapData d (o, r.getX(), r.getY(), r.getWidth(), r.getHeight(), Image::BitmapData::readWrite);
    constexpr int borde = 14;      // el recuadro entra con un difuminado, para que no se note la costura
    for (int y = 0; y < r.getHeight(); ++y)
    {
        const uint8* p = s.getLinePointer (y); uint8* q = d.getLinePointer (y); const int wy = jmin (borde, y + 1);
        for (int x = 0; x < r.getWidth(); ++x, p += s.pixelStride, q += d.pixelStride)
        {
            const int w = jmin (wy, x + 1, r.getWidth() - x);
            if (w >= borde) { q[0] = p[0]; q[1] = p[1]; q[2] = p[2]; } else for (int k = 0; k < 3; ++k) q[k] = (uint8) ((p[k] * w + q[k] * (borde - w)) / borde);
        }
    }
    return o;
}
}
