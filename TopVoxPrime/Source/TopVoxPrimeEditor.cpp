#include "TopVoxPrimeEditor.h"
#include "T3AParts.h"
#include <map>
#include "UI/CacheEstatica.h"

using namespace tvpui;
using juce::Colour; namespace Colours = juce::Colours; using juce::Graphics; using juce::Path; using juce::Rectangle;
using Pt = juce::Point<float>;

namespace
{
    juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
    constexpr float pi = juce::MathConstants<float>::pi, deg = pi / 180.0f;
    float param (TopVoxPrimeProcessor& p, const juce::String& id) { return p.apvts.getRawParameterValue (id)->load(); }
    void setParam (TopVoxPrimeProcessor& p, const juce::String& id, float v)
    { if (auto* q = p.apvts.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } }
    Pt polar (Pt c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }

    // paleta: grabado oscuro sobre aluminio, luces ambar, impresion blanca calida en el vidrio
    const Colour engr (0xff232528), amber (0xffffb23e), gold (0xfff3b13f), warm (0xffefe6d2), steel (0xff8fa6ba), ember (0xffff6a2e);

    // ------------------------------------------------------------------ tipografia
    juce::String pickFont (std::initializer_list<const char*> names, const juce::String& fallback)
    {
        static const juce::StringArray all = juce::Font::findAllTypefaceNames();
        for (auto* n : names) if (all.contains (n, true)) return n;
        return fallback;
    }
    const juce::String& sansName() { static const juce::String n = pickFont ({ "Helvetica Neue", "Helvetica", "Arial", "Liberation Sans" }, juce::Font::getDefaultSansSerifFontName()); return n; }
    const juce::String& wideName() { static const juce::String n = pickFont ({ "Eurostile", "Microgramma", "Arial Black", "Helvetica Neue", "Arial", "Liberation Sans" }, sansName()); return n; }
    const juce::String& serifName() { static const juce::String n = pickFont ({ "Didot", "Bodoni 72", "Georgia", "Times New Roman", "Liberation Serif", "DejaVu Serif" }, sansName()); return n; }
    juce::Font capFont (const juce::String& name, int style, float cap)
    {
        static std::map<juce::String, float> ratioMap;
        const juce::String key = name + juce::String (style);
        auto it = ratioMap.find (key);
        float r;
        if (it == ratioMap.end())
        {
            juce::GlyphArrangement ga; ga.addLineOfText (juce::Font (juce::FontOptions (name, 100.0f, style)), "H", 0, 0);
            Path p; ga.createPath (p);
            r = juce::jmax (0.3f, p.getBounds().getHeight() / 100.0f); ratioMap[key] = r;
        }
        else r = it->second;
        return juce::Font (juce::FontOptions (name, cap / r, style));
    }
    juce::Font sans (float cap, bool bold = false) { return capFont (sansName(), bold ? juce::Font::bold : juce::Font::plain, cap); }
    juce::Font wide (float cap) { return capFont (wideName(), juce::Font::bold, cap); }
    juce::Font serif (float cap) { return capFont (serifName(), juce::Font::plain, cap); }
    // texto como trazado; align: 0 centro, -1 izquierda, 1 derecha (x es ese borde)
    Path textPath (const juce::String& t, float x, float y, const juce::Font& f, float hs = 1.0f, float track = 0.0f, int align = 0)
    {
        juce::GlyphArrangement ga; ga.addLineOfText (f.withHorizontalScale (hs).withExtraKerningFactor (track), t, 0, 0);
        Path p; ga.createPath (p);
        const auto b = p.getBounds();
        const float ax = align == 0 ? x - b.getCentreX() : align < 0 ? x - b.getX() : x - b.getRight();
        p.applyTransform (juce::AffineTransform::translation (ax, y - b.getCentreY()));
        return p;
    }
    void textAt (Graphics& g, const juce::String& t, float x, float y, const juce::Font& f, float hs = 1.0f, float track = 0.0f, int align = 0)
    { g.fillPath (textPath (t, x, y, f, hs, track, align)); }
    // grabado relleno de pintura oscura: canto claro abajo (la luz viene de arriba)
    void engrave (Graphics& g, const juce::String& t, float x, float y, const juce::Font& f, float track = 0.08f, int align = 0, float hs = 1.0f)
    {
        const auto p = textPath (t, x, y, f, hs, track, align);
        g.setColour (Colours::white.withAlpha (0.42f)); g.fillPath (p, juce::AffineTransform::translation (0.0f, 0.8f));
        g.setColour (engr); g.fillPath (p);
    }
    void engraveLine (Graphics& g, float x0, float y0, float x1, float y1, float w = 1.0f)
    {
        g.setColour (Colours::white.withAlpha (0.40f)); g.drawLine (x0, y0 + 0.8f, x1, y1 + 0.8f, w);
        g.setColour (engr.withAlpha (0.85f)); g.drawLine (x0, y0, x1, y1, w);
    }

    // ------------------------------------------------------------------ geometria (1560 x 880)
    struct Mod { float x0, x1, y0, y1; const char* title; };
    const Mod mods[tvp::numModules] {
        { 50, 210, 336, 598, "ENTRADA" }, { 210, 490, 336, 598, "LIMPIEZA" }, { 490, 1030, 336, 598, "GRÁFICA + PRE" }, { 1030, 1510, 336, 598, "DE-ESSER" },
        { 50, 570, 606, 868, "PASIVA" }, { 570, 950, 606, 868, "ÓPTICO" }, { 950, 1250, 606, 868, "DOBLADOR" }, { 1250, 1510, 606, 868, "SALIDA" } };
    Rectangle<float> modKeyR (int m) { return m == 0 ? Rectangle<float> { mods[0].x0 + 14.0f, mods[0].y0 + 36.0f, 44.0f, 22.0f } : Rectangle<float> { mods[m].x1 - 54.0f, mods[m].y0 + 9.0f, 44.0f, 22.0f }; }
    const Rectangle<float> dispR { 56, 84, 1096, 238 }, vuR { 1170, 84, 270, 168 }, outR { 1452, 84, 56, 238 };
    const Rectangle<float> lcdR { 600, 22, 290, 38 };
    const Rectangle<float> inMeterR { 186, 392, 10, 180 }, dsMeterR { 1458, 440, 10, 136 };
    const Pt cellC { 898, 706 }, limLampC { 1448, 805 };
    constexpr float A0 = -135.0f, A1 = 135.0f, selStep = 32.0f;
    float faderX (int i) { return 530.0f + 40.0f * (float) i; }
    constexpr float fadTop = 404.0f, fadBot = 556.0f;
    float knobR (int kind) { return kind == 0 ? 15.0f : kind == 1 ? 19.0f : kind == 2 ? 25.0f : 13.0f; }
    float knobHalf (int kind) { return knobR (kind) * 1.55f + 2.0f; }

    struct KDef { const char* id; int kind; float x, y; const char* label; const char* lo; const char* hi; const char* tip; };
    const std::vector<KDef>& kdefs()
    {
        static const std::vector<KDef> k {
            { "inGain", 2, 120, 452, "GANANCIA", "-24", "+24", "Nivel que entra a la cadena (-24 a +24 dB). Apunta a que la voz llegue sana al óptico." },
            { "hpf", 1, 272, 430, "PASO ALTO", "20", "500", "Paso alto: quita retumbe, golpes al micrófono y graves que no suman (también se arrastra en la pantalla)" },
            { "hpfSlope", 3, 400, 436, "PENDIENTE", "", "", "Pendiente del paso alto: 12 a 48 dB por octava (30 = el corte firme de las mezclas modernas)" },
            { "boxF", 1, 256, 538, "CAJA", "100", "2K", "Frecuencia del corte de caja: donde la voz suena a cartón o entaponada (300-600 Hz)" },
            { "boxG", 1, 348, 538, "dB", "-15", "+6", "Cuánto bajar (o subir) la caja" },
            { "boxQ", 0, 440, 538, "Q", "0.3", "8", "Ancho del corte de caja: más alto = más angosto" },
            { "pre", 1, 966, 538, "PRE", "0", "10", "PRE: empuja el preamplificador de la gráfica (color). Volumen compensado." },
            { "dsThr", 2, 1094, 434, "UMBRAL", "-50", "0", "Desde qué nivel de las eses empieza a bajar" },
            { "dsRatio", 1, 1192, 434, "RELACIÓN", "1", "10", "Cuánto baja por encima del umbral" },
            { "dsLo", 1, 1282, 434, "DESDE", "2K", "10K", "Inicio de la banda de eses" },
            { "dsHi", 1, 1372, 434, "HASTA", "5K", "20K", "Fin de la banda de eses" },
            { "dsRange", 1, 1094, 540, "RANGO", "0", "24", "Lo máximo que puede bajar (dB)" },
            { "dsAtt", 0, 1192, 540, "ATAQUE", "0.1", "20", "Qué tan rápido agarra la ese (ms)" },
            { "dsRel", 0, 1282, 540, "SOLTADO", "10", "300", "Qué tan rápido suelta (ms)" },
            { "dsMix", 0, 1372, 540, "MEZCLA", "0", "100", "Cuánto del de-esser se usa" },
            { "pLowF", 3, 100, 702, "GRAVES Hz", "", "", "Frecuencia de los graves de la pasiva" },
            { "pLowB", 1, 185, 702, "GRAVES +", "0", "10", "Subir graves (con BAJAR en la misma frecuencia sale el truco: graves con más peso y menos barro)" },
            { "pLowA", 1, 270, 702, "GRAVES -", "0", "10", "Bajar graves" },
            { "pHiF", 3, 360, 702, "AGUDOS kHz", "", "", "Frecuencia de la campana de agudos" },
            { "pBw", 0, 440, 702, "ANCHO", "AGUDO", "ANCHO", "Ancho de la campana de agudos" },
            { "pHiB", 1, 515, 702, "AGUDOS +", "0", "10", "Subir agudos: brillo y aire" },
            { "pDrive", 1, 185, 810, "VÁLVULA", "-6", "+12", "Cuánto se empujan las válvulas de la pasiva (volumen compensado)" },
            { "pAttF", 3, 360, 810, "CORTE kHz", "", "", "Frecuencia del corte de agudos" },
            { "pHiA", 1, 440, 810, "AGUDOS -", "0", "10", "Bajar agudos de arriba (suaviza)" },
            { "opPeak", 2, 662, 716, "REDUCCIÓN", "0", "100", "Cuánto comprime el óptico: a la derecha comprime más" },
            { "opGain", 2, 792, 716, "GANANCIA", "-10", "+30", "Volumen después del óptico (dB)" },
            { "opEmph", 0, 642, 818, "AGUDOS", "0", "10", "Hace que el óptico reaccione más a los agudos (doma eses y brillo duro)" },
            { "opMix", 0, 727, 818, "MEZCLA", "0", "100", "Mezcla en paralelo: menos de 100 deja pasar algo de la voz sin comprimir" },
            { "dbTime", 1, 1010, 702, "TIEMPO", "5", "60", "Separación de las copias (ms)" },
            { "dbVar", 1, 1100, 702, "VARIACIÓN", "0", "100", "Cuánto cambia la velocidad de la cinta (más = más natural)" },
            { "dbWidth", 1, 1190, 702, "ANCHO", "0", "100", "Qué tan abiertas quedan las copias a los lados" },
            { "dbMix", 1, 1055, 810, "MEZCLA", "0", "100", "Cuánto de las copias se suma" },
            { "dbTone", 1, 1145, 810, "TONO", "OSCURO", "CLARO", "Color de las copias (a la izquierda más oscuras)" },
            { "outGain", 2, 1322, 716, "GANANCIA", "-24", "+24", "Volumen final (dB)" },
            { "ceiling", 1, 1440, 716, "TECHO", "-12", "0", "Techo del limitador: la salida nunca pasa de aquí (dBFS)" } };
        return k;
    }
    juce::StringArray selLabels (const juce::String& id)
    {
        if (id == "hpfSlope") return { "12", "18", "24", "30", "36", "48" };
        if (id == "pLowF") return { "20", "30", "60", "100" };
        if (id == "pHiF") return { "3", "4", "5", "8", "10", "12", "16" };
        if (id == "pAttF") return { "5", "10", "20" };
        return {};
    }
    void knobAngles (int kind, int steps, float& a0, float& a1)
    {
        if (kind == 3) { const float span = selStep * (float) (steps - 1); a0 = -0.5f * span; a1 = 0.5f * span; }
        else { a0 = A0; a1 = A1; }
    }

    // pantalla
    Rectangle<float> graphR() { return { dispR.getX() + 46.0f, dispR.getY() + 18.0f, dispR.getWidth() - 92.0f, dispR.getHeight() - 42.0f }; }
    float fToX (float f) { const auto g = graphR(); return g.getX() + g.getWidth() * (std::log10 (juce::jlimit (20.0f, 20000.0f, f)) - std::log10 (20.0f)) / 3.0f; }
    float xToF (float x) { const auto g = graphR(); return std::pow (10.0f, std::log10 (20.0f) + 3.0f * juce::jlimit (0.0f, 1.0f, (x - g.getX()) / g.getWidth())); }
    constexpr float eqTop = 18.0f, eqBot = -18.0f, anTop = 0.0f, anBot = -66.0f;
    float eqY (float db) { const auto g = graphR(); return g.getY() + g.getHeight() * (eqTop - juce::jlimit (eqBot, eqTop, db)) / (eqTop - eqBot); }
    float yEq (float y) { const auto g = graphR(); return eqTop - (y - g.getY()) / g.getHeight() * (eqTop - eqBot); }
    float anY (float db) { const auto g = graphR(); return g.getY() + g.getHeight() * (anTop - juce::jlimit (anBot, anTop, db)) / (anTop - anBot); }
    constexpr float presLo = 500, presHi = 2000, esesLo = 5000, esesHi = 12000;

    // medidor de aguja
    Pt vuPivot() { return { vuR.getCentreX(), vuR.getBottom() + 58.0f }; }
    constexpr float vuSwing = 43.0f, vuArc = 168.0f;
    float vuFromDb (float db) { const float l = std::pow (10.0f, db / 20.0f), a = std::pow (10.0f, -20.0f / 20.0f), b = std::pow (10.0f, 3.0f / 20.0f); return juce::jlimit (-0.03f, 1.06f, (l - a) / (b - a)); }
    float vuFromGr (float gr) { return 1.0f - std::pow (juce::jlimit (0.0f, 21.0f, gr) / 20.0f, 0.62f); }
    float vuAngle (float pos) { return (-vuSwing + 2.0f * vuSwing * pos) * deg; }

    // ------------------------------------------------------------------ mascaras para el render del frente
    std::vector<float> maskOf (int w, int h, float k, const std::function<void (Graphics&)>& draw, int r)
    {
        juce::Image m (juce::Image::SingleChannel, w, h, true);
        { Graphics g (m); g.addTransform (juce::AffineTransform::scale (k)); g.setColour (Colours::white); draw (g); }
        std::vector<float> a ((size_t) (w * h)), t ((size_t) (w * h));
        { juce::Image::BitmapData bd (m, juce::Image::BitmapData::readOnly); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) a[(size_t) (y * w + x)] = bd.getPixelColour (x, y).getFloatAlpha(); }
        for (int pass = 0; pass < (r > 0 ? 2 : 0); ++pass)
        {
            for (int y = 0; y < h; ++y) { float acc = 0; for (int x = -r; x < w + r; ++x) { if (x + r < w) acc += a[(size_t) (y * w + x + r)]; if (x - r - 1 >= 0) acc -= a[(size_t) (y * w + x - r - 1)]; if (x >= 0 && x < w) t[(size_t) (y * w + x)] = acc / (float) (2 * r + 1); } }
            for (int x = 0; x < w; ++x) { float acc = 0; for (int y = -r; y < h + r; ++y) { if (y + r < h) acc += t[(size_t) ((y + r) * w + x)]; if (y - r - 1 >= 0) acc -= t[(size_t) ((y - r - 1) * w + x)]; if (y >= 0 && y < h) a[(size_t) (y * w + x)] = acc / (float) (2 * r + 1); } }
        }
        return a;
    }
    void windowShapes (Graphics& g, float grow)
    {
        g.fillRoundedRectangle (dispR.expanded (grow), 6.0f + grow); g.fillRoundedRectangle (vuR.expanded (grow), 6.0f + grow);
        g.fillRoundedRectangle (outR.expanded (grow), 5.0f + grow); g.fillRoundedRectangle (lcdR.expanded (grow), 4.0f + grow);
        g.fillRoundedRectangle (inMeterR.expanded (grow + 2.0f), 3.0f + grow); g.fillRoundedRectangle (dsMeterR.expanded (grow + 2.0f), 3.0f + grow);
        g.fillEllipse (Rectangle<float> (cellC.x - 11 - grow, cellC.y - 11 - grow, 22 + 2 * grow, 22 + 2 * grow));
    }

    // ------------------------------------------------------------------ el frente (se calcula una vez)
    juce::Image renderPlate()
    {
        static juce::Image cached; AHM_VACIAR_AL_CERRAR (cached);
        if (cached.isValid()) return cached;
        constexpr float k = 1.25f;
        const int iw = (int) ((float) Content::W * k), ih = (int) ((float) Content::H * k);
        const auto glassM = maskOf (iw, ih, k, [] (Graphics& g) { windowShapes (g, 0.0f); }, 1);
        const auto bezelM = maskOf (iw, ih, k, [] (Graphics& g) { windowShapes (g, 6.0f); }, 2);
        const auto innerSh = maskOf (iw, ih, k, [] (Graphics& g) { windowShapes (g, -3.0f); }, 4);
        // ranuras: divisiones entre modulos (grabadas) y ranuras de los faders
        const auto grooveM = maskOf (iw, ih, k, [] (Graphics& g)
        {
            for (float x : { 210.0f, 490.0f, 1030.0f }) g.fillRect (x - 0.8f, 340.0f, 1.6f, 254.0f);
            for (float x : { 570.0f, 950.0f, 1250.0f }) g.fillRect (x - 0.8f, 610.0f, 1.6f, 254.0f);
            g.fillRect (50.0f, 331.0f, 1460.0f, 1.6f); g.fillRect (50.0f, 601.0f, 1460.0f, 1.6f);
            for (int i = 0; i < tvp::graphBands; ++i) g.fillRoundedRectangle (faderX (i) - 3.0f, fadTop - 6.0f, 6.0f, fadBot - fadTop + 12.0f, 3.0f);
        }, 0);
        const Pt screws[] { { 56, 14 }, { 1504, 14 }, { 56, 866 }, { 1504, 866 } };
        const float cx = (float) iw * 0.5f, cy = (float) ih * 0.5f;
        std::vector<std::pair<Pt, float>> shadows;
        for (auto& d : kdefs()) shadows.push_back ({ { d.x, d.y }, knobR (d.kind) });
        auto fn = [&] (float rx, float ry)
        {
            const float px = rx + cx, py = ry + cy;
            const int ix = juce::jlimit (0, iw - 1, (int) px), iy = juce::jlimit (0, ih - 1, (int) py);
            const size_t i = (size_t) (iy * iw + ix);
            const float X = px / k, Y = py / k;
            r3d::Sample s;
            float h = 0;
            if (X < 40.0f || X > 1520.0f)
            {
                // laterales de nogal aceitado: veta a lo largo, poros, canto redondeado
                const float lx = X < 40.0f ? X : 1560.0f - X;
                const float warp = 7.0f * r3d::fbm (px * 0.004f, py * 0.0012f, 701 + (X < 40 ? 0 : 9), 4);
                const float ring = 0.5f + 0.5f * std::sin ((lx * 0.35f + warp * 1.6f) * 2.0f + 3.0f * r3d::fbm (px * 0.015f, py * 0.0016f, 703, 3));
                const float fig = r3d::fbm (px * 0.03f, py * 0.004f, 705, 3);
                const float pore = r3d::hash ((int) (px * 0.7f), (int) (py * 0.18f), 707) > 0.93f ? 1.0f : 0.0f;
                const float t = 0.62f + 0.42f * ring * ring * ring + 0.22f * fig;
                r3d::Mat w = r3d::srgb (0.42f * t, 0.245f * t, 0.13f * t, 0, 0.48f + 0.12f * ring); w.f0 = 0.04f;
                w.r *= 1.0f - 0.35f * pore; w.g *= 1.0f - 0.35f * pore; w.b *= 1.0f - 0.35f * pore;
                s.m = w;
                const float edge = std::min (lx, 40.0f - lx);
                h = 6.0f * r3d::fillet (edge + 1.0f, 9.0f) + 0.15f * ring - 0.3f * pore;
                if (lx > 37.5f) h -= 2.0f * (lx - 37.5f);   // junta con el frente
                s.h = h; return s;
            }
            // frente de aluminio cepillado (rayado horizontal fino), gris satinado
            const float brush = r3d::vnoise (px * 0.0025f, py * 1.1f, 711) * 0.6f + r3d::vnoise (px * 0.011f, py * 2.3f, 713) * 0.4f;
            const float cloud = r3d::fbm (px * 0.0018f, py * 0.0030f, 715, 3);
            const float t = 0.92f + 0.09f * (brush - 0.5f) + 0.05f * (cloud - 0.5f);
            r3d::Mat m = r3d::srgb (0.70f * t, 0.705f * t, 0.715f * t, 0, 0.46f + 0.14f * (brush - 0.5f)); m.f0 = 0.16f;
            s.m = m;
            h = 2.0f + 0.05f * (brush - 0.5f);
            const float de = std::min (X - 40.0f, 1520.0f - X);
            if (de < 3.0f) h -= 1.2f * (1.0f - de / 3.0f);              // chaflan contra la madera
            const float yd = std::min (Y, 880.0f - Y);
            if (yd < 3.0f) h -= 1.2f * (1.0f - yd / 3.0f);
            // ranuras grabadas
            if (grooveM[i] > 0) { r3d::Mat d = r3d::srgb (0.10f, 0.105f, 0.11f, 0, 0.4f); s.m = t3p::mixM (s.m, d, 0.85f * grooveM[i]); h -= 0.9f * grooveM[i]; }
            // marcos negros anodizados de las ventanas (levantados) y el vidrio
            if (bezelM[i] > 0)
            {
                r3d::Mat b = r3d::srgb (0.035f, 0.036f, 0.04f, 0, 0.55f); b.f0 = 0.06f;
                s.m = t3p::mixM (s.m, b, bezelM[i]);
                h += 1.6f * bezelM[i];
            }
            if (glassM[i] > 0)
            {
                r3d::Mat gl = r3d::srgb (0.010f, 0.011f, 0.013f, 0, 0.96f); gl.f0 = 0.05f;
                const float sh = 1.0f - 0.6f * (1.0f - innerSh[i]);
                gl.r *= sh; gl.g *= sh; gl.b *= sh;
                s.m = t3p::mixM (s.m, gl, glassM[i]);
                h = h * (1.0f - glassM[i]) + 0.6f * glassM[i];
            }
            // tornillos
            for (Pt c : screws)
            {
                const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = 5.5f * k;
                if (dx * dx + dy * dy < (R + 1) * (R + 1)) { auto q = t3p::phillips (dx, dy, R); q.m.r = q.m.r * 0.4f + 0.25f; q.m.g = q.m.g * 0.4f + 0.25f; q.m.b = q.m.b * 0.4f + 0.26f; q.m.metal = 1; s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; }
            }
            // sombra de contacto de las perillas
            for (auto& [c, R] : shadows)
            {
                const float dx = X - c.x - 1.5f, dy = Y - c.y - 3.0f, rr = std::sqrt (dx * dx + dy * dy);
                if (rr < R * 1.6f) { const float ao = 1.0f - 0.45f * std::exp (-std::pow ((rr - R) / (0.18f * R), 2.0f)) - (rr < R ? 0.35f : 0.0f); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
            }
            s.h = h; return s;
        };
        cached = r3d::render (iw, ih, fn);
        return cached;
    }

    // ------------------------------------------------------------------ piezas (cache)
    std::map<juce::String, juce::Image>& cache() { static std::map<juce::String, juce::Image> c; AHM_VACIAR_AL_CERRAR ([] { c.clear(); }); return c; }
    const juce::Image& knobImage (int kind, int px)
    {
        const juce::String key = "k" + juce::String (kind) + "_" + juce::String (px);
        auto& c = cache();
        auto it = c.find (key);
        if (it != c.end()) return it->second;
        const float sc = (float) px / (2.0f * knobHalf (kind)), R = knobR (kind) * sc, Rc = (kind == 3 ? 0.50f : 0.66f) * R;
        auto img = r3d::render (px, px, [=] (float x, float y) { return t3p::knobBody (x, y, R, Rc, kind == 2 ? 60 : kind == 3 ? 24 : 44, 0.58f * R, -0.06f * R, -0.08f * R, 0, 3 + kind); },
                                { 0.06f * R, 0.13f * R, 0.14f * R, 0.62f, 0.05f * R, 0.5f });
        return c[key] = img;
    }
    const juce::Image& keyImage (int w, int h, bool pressed)
    {
        const juce::String key = "K" + juce::String (w) + "x" + juce::String (h) + (pressed ? "d" : "u");
        auto& c = cache();
        auto it = c.find (key);
        if (it != c.end()) return it->second;
        auto img = r3d::render (w, h, [=] (float x, float y) { return t3p::squareKey (x, y, (float) w * 0.5f - 3.0f, (float) h * 0.5f - 3.0f, pressed); },
                                { 0, pressed ? 1.0f : 2.5f, 3.0f, 0.55f, 2.0f, 0.45f });
        return c[key] = img;
    }
    const juce::Image& capImage (int w, int h)
    {
        const juce::String key = "C" + juce::String (w) + "x" + juce::String (h);
        auto& c = cache();
        auto it = c.find (key);
        if (it != c.end()) return it->second;
        auto img = r3d::render (w, h, [=] (float x, float y)
        {
            auto s = t3p::squareKey (x, y, (float) w * 0.5f - 2.0f, (float) h * 0.5f - 2.0f, false);
            const float gro = std::abs (y) < 0.06f * (float) h ? 1.0f : 0.0f;                    // canal de la raya
            s.h -= 1.5f * gro; return s;
        }, { 0, 2.0f, 2.5f, 0.6f, 1.5f, 0.45f });
        return c[key] = img;
    }
    const juce::Image& leverImage (int px, bool right)
    {
        const juce::String key = "L" + juce::String (px) + (right ? "r" : "l");
        auto& c = cache();
        auto it = c.find (key);
        if (it != c.end()) return it->second;
        const float R = (float) px * 0.22f;
        auto img = r3d::render (px, px, [=] (float x, float y)
        {
            auto s = t3p::batLever (x, y, R, right ? 1.0f : -1.0f);
            const float r = std::sqrt (x * x + y * y);
            if (r < 0.62f * R && s.m.alpha < 0.5f) { const auto n = t3p::hexNut (x, y, 0.62f * R); if (n.m.alpha > 0) { s.m = t3p::mixM (s.m, n.m, n.m.alpha); s.h = std::max (s.h, n.h); } }
            return s;
        }, { 0.10f * R * (right ? 1.0f : -1.0f), 0.30f * R, 0.20f * R, 0.55f, 0, 0 });
        return c[key] = img;
    }

    void segColumn (Graphics& g, const Rectangle<float>& r, int n, int lit, int pk, std::function<Colour (int)> col)
    {
        const float h = r.getHeight() / (float) n;
        for (int i = 0; i < n; ++i)
        {
            const Rectangle<float> s (r.getX(), r.getBottom() - h * (float) (i + 1) + 0.6f, r.getWidth(), h - 1.2f);
            const auto c = col (i);
            if (i < lit || i == pk)
            {
                g.setColour (c.withAlpha (0.22f)); g.fillRoundedRectangle (s.expanded (1.6f), 2.0f);
                g.setColour (c); g.fillRoundedRectangle (s, 1.0f);
            }
            else { g.setColour (c.withMultipliedBrightness (0.17f)); g.fillRoundedRectangle (s, 1.0f); }
        }
    }
}

// =====================================================================================================
Look::Look()
{
    setColour (juce::PopupMenu::backgroundColourId, Colour (0xff17181a));
    setColour (juce::PopupMenu::textColourId, warm);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (0xff4a3a1c));
    setColour (juce::PopupMenu::headerTextColourId, Colour (0xffb7a98a));
    setColour (juce::TooltipWindow::backgroundColourId, Colour (0xff17181a));
    setColour (juce::TooltipWindow::textColourId, warm);
}
void Look::drawBubble (Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const Rectangle<float>& body)
{
    g.setColour (Colour (0xf017181a)); g.fillRoundedRectangle (body, 4);
    g.setColour (amber.withAlpha (0.5f)); g.drawRoundedRectangle (body.reduced (0.5f), 4, 1.0f);
}

Knob::Knob (APVTS& s, const juce::String& pid, int k) : kind (k), id (pid)
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    float a0, a1; knobAngles (kind, selLabels (pid).size(), a0, a1);
    setRotaryParameters (a0 * deg + 2 * pi, a1 * deg + 2 * pi, true);
    setMouseDragSensitivity (kind == 3 ? 110 : 240);
    setPopupDisplayEnabled (true, true, nullptr, 900);
    if (auto* p = s.getParameter (pid)) setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    att = std::make_unique<APVTS::SliderAttachment> (s, pid, *this);
}
bool Knob::hitTest (int x, int y)
{
    const float c = (float) getWidth() * 0.5f, dx = (float) x - c, dy = (float) y - c, R = knobR (kind);
    return dx * dx + dy * dy < (R + 6) * (R + 6);
}
void Knob::paint (Graphics& g)
{
    const float S = (float) getWidth(), half = S * 0.5f, R = knobR (kind);
    const auto rp = getRotaryParameters();
    const float a = rp.startAngleRadians + (float) getNormalisableRange().convertTo0to1 (getValue()) * (rp.endAngleRadians - rp.startAngleRadians);
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (knobImage (kind, juce::roundToInt (S * 2.0f)), Rectangle<float> (0, 0, S, S));
    // raya grabada en la tapa de aluminio y marca blanca en el cuerpo
    const Pt c (half - 0.06f * R, half - 0.08f * R);
    const float rc = (kind == 3 ? 0.50f : 0.66f) * R;
    g.setColour (Colour (0xff1c1d1f)); g.drawLine (juce::Line<float> (polar (c, 0.18f * rc, a), polar (c, 0.92f * rc, a)), kind == 2 ? 2.2f : 1.7f);
    g.setColour (warm); g.drawLine (juce::Line<float> (polar ({ half, half }, rc + 0.10f * R, a), polar ({ half, half }, 0.97f * R, a)), kind == 2 ? 2.0f : 1.6f);
}

Fader::Fader (APVTS& s, const juce::String& id)
{
    setSliderStyle (juce::Slider::LinearVertical);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setPopupDisplayEnabled (true, true, nullptr, 900);
    setDoubleClickReturnValue (true, 0.0);
    setSliderSnapsToMousePosition (false);
    setMouseDragSensitivity (200);
    att = std::make_unique<APVTS::SliderAttachment> (s, id, *this);
}
void Fader::paint (Graphics& g)
{
    // la ranura esta en el frente; aqui solo la tapa
    const float w = (float) getWidth(), top = 10.0f, bot = (float) getHeight() - 10.0f;
    const float t = (float) getNormalisableRange().convertTo0to1 (getValue());
    const float y = bot - t * (bot - top);
    const Rectangle<float> cap (w * 0.5f - 12.0f, y - 8.0f, 24.0f, 16.0f);
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (capImage (48, 32), cap);
    g.setColour (warm); g.fillRect (cap.getX() + 4.0f, y - 0.6f, cap.getWidth() - 8.0f, 1.2f);
}

Lever::Lever (APVTS& s, const juce::String& pid) : st (s), id (pid) {}
void Lever::paint (Graphics& g)
{
    const bool right = st.getRawParameterValue (id)->load() > 0.5f;
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (leverImage (getWidth() * 2, right), getLocalBounds().toFloat());
}
void Lever::mouseDown (const juce::MouseEvent&)
{
    if (auto* p = st.getParameter (id)) { const bool right = p->getValue() > 0.5f; p->beginChangeGesture(); p->setValueNotifyingHost (right ? 0.0f : 1.0f); p->endChangeGesture(); }
    repaint();
}

void Key::paint (Graphics& g)
{
    const int w = getWidth(), h = getHeight();
    const bool on = isOn != nullptr && isOn();
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (keyImage (w * 2, h * 2, held), getLocalBounds().toFloat());
    const float cx = (float) w * 0.5f, cy = (float) h * 0.5f + (held ? 0.8f : 0.0f);
    if (arrowLeft || arrowRight)
    {
        g.setColour (warm.withAlpha (0.85f));
        Path p; const float s = 5.0f;
        if (arrowLeft) p.addTriangle (cx - s, cy, cx + s * 0.7f, cy - s, cx + s * 0.7f, cy + s);
        else p.addTriangle (cx + s, cy, cx - s * 0.7f, cy - s, cx - s * 0.7f, cy + s);
        g.fillPath (p);
        return;
    }
    float tx = cx;
    if (lamp)
    {
        const Pt l (9.0f, cy);
        if (on) { g.setColour (amber.withAlpha (0.35f)); g.fillEllipse (l.x - 5, l.y - 5, 10, 10); }
        g.setColour (on ? amber : Colour (0xff3a2a14)); g.fillEllipse (l.x - 2.6f, l.y - 2.6f, 5.2f, 5.2f);
        tx += 4.0f;
    }
    g.setColour (on ? amber : Colour (0xffb5ab98));
    textAt (g, text, tx, cy, sans (6.0f, true), 1.0f, 0.1f);
}

// =====================================================================================================
Content::Content (TopVoxPrimeProcessor& p)
    : proc (p), charLever (p.apvts, "char"), modeLever (p.apvts, "opMode")
{
    plate = renderPlate();
    fftBuf.assign (2 * 4096, 0.0f); window.resize (4096);
    for (int i = 0; i < 4096; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (2.0f * pi * (float) i / 4095.0f);
    bars.fill (-120.0f); barPeak.fill (-120.0f);
    for (auto& d : kdefs())
    {
        auto* k = knobs.add (new Knob (p.apvts, d.id, d.kind));
        k->setTooltip (U (d.tip));
        addAndMakeVisible (k);
    }
    for (int b = 0; b < tvp::graphBands; ++b)
    {
        auto* f = faders.add (new Fader (p.apvts, TopVoxPrimeProcessor::gId (b)));
        f->setTooltip (U ("Gráfica: sube o baja esta octava (-12 a +12 dB). Doble clic = 0."));
        addAndMakeVisible (f);
    }
    charLever.setTooltip (U ("CARÁCTER: SÓLIDO = campanas que se cierran al subir más (punch) y color de estado sólido; VÁLVULA = campanas anchas y color de válvula (2do armónico)"));
    modeLever.setTooltip (U ("COMP = compresión suave de voz; LIMIT = más firme en los picos"));
    addAndMakeVisible (charLever); addAndMakeVisible (modeLever);
    const char* modTips[] { "Encender o apagar ENTRADA", "Encender o apagar LIMPIEZA", "Encender o apagar GRÁFICA + PRE", "Encender o apagar DE-ESSER",
                            "Encender o apagar PASIVA", "Encender o apagar ÓPTICO", "Encender o apagar DOBLADOR (para coros y ad-libs)", "Encender o apagar SALIDA" };
    for (int m = 0; m < tvp::numModules; ++m)
    {
        auto* k = moduleKeys.add (new Key());
        k->text = "EN"; k->lamp = true;
        const auto id = TopVoxPrimeProcessor::onId (m);
        k->isOn = [this, id] { return param (proc, id) > 0.5f; };
        k->onClick = [this, id] { setParam (proc, id, param (proc, id) > 0.5f ? 0.0f : 1.0f); };
        k->setTooltip (U (modTips[m]));
        addAndMakeVisible (k);
    }
    const char* srcNames[] { "ÓPTICO", "DE-ESSER", "LÍMITE", "SALIDA" };
    for (int i = 0; i < 4; ++i)
    {
        auto* k = srcKeys.add (new Key());
        k->text = U (srcNames[i]);
        k->isOn = [this, i] { return vuSrc == i; };
        k->onClick = [this, i] { vuSrc = i; for (auto* s : srcKeys) s->repaint(); repaint (vuR.toNearestInt().expanded (4)); };
        k->setTooltip (U ("Qué muestra la aguja"));
        addAndMakeVisible (k);
    }
    auto toggle = [this] (Key& k, const juce::String& id, const juce::String& txt, const juce::String& tip)
    {
        k.text = txt; k.lamp = true;
        k.isOn = [this, id] { return param (proc, id) > 0.5f; };
        k.onClick = [this, id] { setParam (proc, id, param (proc, id) > 0.5f ? 0.0f : 1.0f); };
        k.setTooltip (tip); addAndMakeVisible (k);
    };
    toggle (phaseKey, "phase", U ("FASE Ø"), U ("Invierte la fase de la voz"));
    toggle (listenKey, "dsListen", "ESCUCHAR", U ("Escuchar solo la banda que el de-esser vigila"));
    toggle (limKey, "limiter", "LIMITADOR", U ("Limitador final: la salida no pasa del TECHO"));
    prevKey.arrowLeft = true; nextKey.arrowRight = true;
    prevKey.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n); repaint(); };
    nextKey.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); repaint(); };
    prevKey.setTooltip ("Preset anterior"); nextKey.setTooltip ("Preset siguiente");
    keyA.text = "A"; keyB.text = "B";
    keyA.isOn = [this] { return proc.abSide() == 0; }; keyB.isOn = [this] { return proc.abSide() == 1; };
    keyA.onClick = [this] { if (proc.abSide() != 0) proc.switchAB(); repaint(); };
    keyB.onClick = [this] { if (proc.abSide() != 1) proc.switchAB(); repaint(); };
    keyA.setTooltip (U ("Comparar: lado A")); keyB.setTooltip (U ("Comparar: lado B"));
    copyKey.text = "COPIAR";
    copyKey.onClick = [this] { proc.copyToOther(); };
    copyKey.setTooltip (U ("Copia los ajustes de este lado al otro (A a B o B a A)"));
    for (juce::Component* c : std::initializer_list<juce::Component*> { &prevKey, &nextKey, &keyA, &keyB, &copyKey }) addAndMakeVisible (c);
    setSize (W, H);
}

void Content::resized()
{
    const auto& d = kdefs();
    for (int i = 0; i < knobs.size(); ++i)
    {
        const float hf = knobHalf (d[(size_t) i].kind);
        knobs[i]->setBounds (Rectangle<float> (d[(size_t) i].x - hf, d[(size_t) i].y - hf, 2 * hf, 2 * hf).toNearestInt());
    }
    for (int b = 0; b < faders.size(); ++b) faders[b]->setBounds (Rectangle<float> (faderX (b) - 16.0f, fadTop - 10.0f, 32.0f, fadBot - fadTop + 20.0f).toNearestInt());
    charLever.setBounds (934, 392, 64, 64);
    modeLever.setBounds (829, 786, 64, 64);
    for (int m = 0; m < tvp::numModules; ++m) moduleKeys[m]->setBounds (modKeyR (m).toNearestInt());
    for (int i = 0; i < 4; ++i) srcKeys[i]->setBounds (Rectangle<float> (vuR.getX() + 68.0f * (float) i, vuR.getBottom() + 8.0f, 64.0f, 24.0f).toNearestInt());
    phaseKey.setBounds (84, 524, 72, 26);
    listenKey.setBounds (1420, 398, 80, 26);
    limKey.setBounds (1296, 792, 116, 28);
    prevKey.setBounds (560, 28, 34, 26); nextKey.setBounds (896, 28, 34, 26);
    keyA.setBounds (956, 28, 38, 26); keyB.setBounds (998, 28, 38, 26); copyKey.setBounds (1040, 28, 76, 26);
}

// ------------------------------------------------------------------ pintura estatica (grabados) + dinamica
void Content::paint (Graphics& g)
{
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (plate, getLocalBounds().toFloat());
    // marca
    engrave (g, "ANALOG HM", 78, 28, wide (8.4f), 0.20f, -1);
    engrave (g, "Top Vox Prime", 76, 56, serif (21.0f), 0.01f, -1);
    engrave (g, "CADENA VOCAL DE ESTUDIO", 1504, 34, sans (7.0f, true), 0.14f, 1);
    engrave (g, U ("SOBREMUESTREO ") + juce::String (proc.oversampling()) + "X", 1504, 54, sans (6.0f, true), 0.14f, 1);
    engrave (g, "PRESET", 745, 72, sans (5.6f, true), 0.2f);
    engrave (g, "COMPARAR", 1036, 72, sans (5.6f, true), 0.2f);
    // LCD de presets
    g.setColour (amber.withAlpha (0.10f)); g.fillRoundedRectangle (lcdR.reduced (2.0f), 3.0f);
    g.setColour (amber); textAt (g, proc.getProgramName (proc.getCurrentProgram()), lcdR.getCentreX(), lcdR.getCentreY(), sans (8.5f, true), 1.0f, 0.02f);
    // titulos de modulos (numerados en el orden de la cadena)
    for (int m = 0; m < tvp::numModules; ++m)
    {
        const auto& md = mods[m];
        const Pt c (md.x0 + 22.0f, md.y0 + 20.0f);
        g.setColour (Colours::white.withAlpha (0.4f)); g.drawEllipse (c.x - 9, c.y - 9 + 0.8f, 18, 18, 1.2f);
        g.setColour (engr); g.drawEllipse (c.x - 9, c.y - 9, 18, 18, 1.2f);
        engrave (g, juce::String (m + 1), c.x, c.y, sans (7.4f, true), 0.0f);
        engrave (g, U (md.title), md.x0 + 38.0f, c.y, sans (8.4f, true), 0.12f, -1);
    }
    // perillas: nombre, escala y extremos
    for (auto& d : kdefs())
    {
        const float R = knobR (d.kind);
        engrave (g, U (d.label), d.x, d.y - R - (d.kind == 3 ? 30.0f : 16.0f), sans (d.kind == 2 ? 7.4f : 6.6f, true), 0.10f);
        const auto labs = selLabels (d.id);
        if (d.kind == 3)
        {
            float a0, a1; knobAngles (3, labs.size(), a0, a1);
            for (int i = 0; i < labs.size(); ++i)
            {
                const float a = (a0 + selStep * (float) i) * deg;
                engraveLine (g, polar ({ d.x, d.y }, R + 3.0f, a).x, polar ({ d.x, d.y }, R + 3.0f, a).y, polar ({ d.x, d.y }, R + 6.0f, a).x, polar ({ d.x, d.y }, R + 6.0f, a).y, 1.0f);
                const Pt tp = polar ({ d.x, d.y }, R + 14.0f, a);
                engrave (g, labs[i], tp.x, tp.y, sans (5.2f, true), 0.0f);
            }
            continue;
        }
        for (int i = 0; i <= 10; ++i)
        {
            const float a = (A0 + (A1 - A0) * (float) i / 10.0f) * deg, r0 = R + 3.5f, r1 = R + (i % 5 == 0 ? 7.5f : 5.5f);
            const Pt p0 = polar ({ d.x, d.y }, r0, a), p1 = polar ({ d.x, d.y }, r1, a);
            engraveLine (g, p0.x, p0.y, p1.x, p1.y, 0.9f);
        }
        const Pt lo = polar ({ d.x, d.y }, R + 14.0f, A0 * deg), hi = polar ({ d.x, d.y }, R + 14.0f, A1 * deg);
        engrave (g, U (d.lo), lo.x - 3.0f, lo.y + 4.0f, sans (5.0f, true), 0.0f);
        engrave (g, U (d.hi), hi.x + 3.0f, hi.y + 4.0f, sans (5.0f, true), 0.0f);
    }
    // grafica: escala y frecuencias
    {
        const char* fl[] { "31", "63", "125", "250", "500", "1K", "2K", "4K", "8K", "16K" };
        for (int i = 0; i < tvp::graphBands; ++i) engrave (g, fl[i], faderX (i), fadBot + 22.0f, sans (5.8f, true), 0.02f);
        for (int db : { 12, 6, 0, -6, -12 })
        {
            const float y = fadBot - (float) (db + 12) / 24.0f * (fadBot - fadTop);
            engrave (g, (db > 0 ? "+" : "") + juce::String (db), 504, y, sans (5.2f, true), 0.0f);
            for (int i = 0; i < tvp::graphBands; ++i) engraveLine (g, faderX (i) - 10.0f, y, faderX (i) - 5.0f, y, db == 0 ? 1.1f : 0.7f);
        }
        engrave (g, U ("CARÁCTER"), 966, 380, sans (6.6f, true), 0.10f);
        engrave (g, U ("SÓLIDO"), 930, 466, sans (5.4f, true), 0.04f);
        engrave (g, U ("VÁLVULA"), 1004, 466, sans (5.4f, true), 0.04f);
    }
    // otros grabados
    engrave (g, "IN", inMeterR.getCentreX(), inMeterR.getY() - 11.0f, sans (5.4f, true), 0.04f);
    engrave (g, "RED", dsMeterR.getCentreX(), dsMeterR.getY() - 11.0f, sans (5.4f, true), 0.04f);
    engraveLine (g, 312, 650, 312, 850, 0.8f);
    engrave (g, "COMP", 828, 846, sans (5.4f, true), 0.04f);
    engrave (g, "LIMIT", 894, 846, sans (5.4f, true), 0.04f);
    engrave (g, "MODO", 860, 774, sans (6.6f, true), 0.10f);
    engrave (g, "CELDA", cellC.x, cellC.y - 24.0f, sans (5.6f, true), 0.10f);
    engrave (g, "LIMITANDO", limLampC.x, limLampC.y - 16.0f, sans (5.0f, true), 0.06f);
    // luz de la celda optica (brilla con la compresion) y lampara del limitador
    {
        const float gl = juce::jlimit (0.0f, 1.0f, cellGlow);
        juce::ColourGradient cg (amber.withAlpha (0.15f + 0.85f * gl), cellC.x, cellC.y, Colour (0x00ff8a20), cellC.x + 11.0f, cellC.y, true);
        g.setGradientFill (cg); g.fillEllipse (cellC.x - 10, cellC.y - 10, 20, 20);
        g.setColour (Colours::white.withAlpha (0.12f)); g.fillEllipse (cellC.x - 6, cellC.y - 8, 7, 4);
        g.setColour (limLamp > 0.5f ? ember : Colour (0xff3a1a10)); g.fillEllipse (limLampC.x - 5, limLampC.y - 5, 10, 10);
        if (limLamp > 0.5f) { g.setColour (ember.withAlpha (0.3f)); g.fillEllipse (limLampC.x - 9, limLampC.y - 9, 18, 18); }
        g.setColour (Colours::white.withAlpha (0.25f)); g.fillEllipse (limLampC.x - 3, limLampC.y - 4, 3, 2);
    }
    paintDisplay (g);
    paintVu (g);
    paintMeters (g);
    // modulos apagados: el frente se ve un poco mas apagado
    for (int m = 0; m < tvp::numModules; ++m)
        if (param (proc, TopVoxPrimeProcessor::onId (m)) < 0.5f)
        {
            const auto& md = mods[m];
            g.setColour (Colour (0x3010110f)); g.fillRect (Rectangle<float> (md.x0 + 2, md.y0 + 36, md.x1 - md.x0 - 4, md.y1 - md.y0 - 40));
        }
}

void Content::paintMeters (Graphics& g)
{
    auto dbSegs = [] (float lin, int n) { return (int) std::floor ((20.0f * std::log10 (lin + 1e-6f) + 48.0f) / 48.0f * (float) n + 0.5f); };
    // salida L/R
    for (int c = 0; c < 2; ++c)
    {
        const Rectangle<float> col (outR.getX() + 12.0f + 18.0f * (float) c, outR.getY() + 10.0f, 12.0f, outR.getHeight() - 30.0f);
        segColumn (g, col, 30, dbSegs (outShow[(size_t) c], 30), dbSegs (outPk[(size_t) c], 30) - 1,
                   [] (int i) { return i >= 28 ? ember : i >= 22 ? amber : warm.withAlpha (0.92f); });
    }
    g.setColour (warm.withAlpha (0.5f));
    for (int db : { 0, -6, -12, -24, -36, -48 })
    {
        const float y = outR.getY() + 10.0f + (outR.getHeight() - 30.0f) * (float) (-db) / 48.0f;
        textAt (g, juce::String (-db), outR.getX() + 6.0f, y, sans (3.6f, true));
    }
    textAt (g, "L", outR.getX() + 18.0f, outR.getBottom() - 10.0f, sans (4.4f, true));
    textAt (g, "R", outR.getX() + 36.0f, outR.getBottom() - 10.0f, sans (4.4f, true));
    // entrada
    segColumn (g, inMeterR, 20, dbSegs (inShow, 20), -1, [] (int i) { return i >= 19 ? ember : i >= 15 ? amber : warm.withAlpha (0.9f); });
    // reduccion del de-esser (0 a 16 dB, crece hacia abajo)
    {
        const int n = 16, lit = (int) std::ceil (juce::jlimit (0.0f, 16.0f, dsShow) - 0.2f);
        const float h = dsMeterR.getHeight() / (float) n;
        for (int i = 0; i < n; ++i)
        {
            const Rectangle<float> s (dsMeterR.getX(), dsMeterR.getY() + h * (float) i + 0.6f, dsMeterR.getWidth(), h - 1.2f);
            if (i < lit) { g.setColour (amber.withAlpha (0.22f)); g.fillRoundedRectangle (s.expanded (1.6f), 2.0f); g.setColour (amber); }
            else g.setColour (amber.withMultipliedBrightness (0.17f));
            g.fillRoundedRectangle (s, 1.0f);
        }
    }
}

void Content::paintVu (Graphics& g)
{
    // cara del medidor: humo oscuro con luz calida por detras
    g.saveState();
    g.reduceClipRegion (vuR.toNearestInt());
    juce::ColourGradient bg (Colour (0xff2b2318), vuR.getCentreX(), vuR.getBottom() + 20.0f, Colour (0xff0b0b0c), vuR.getCentreX(), vuR.getY(), true);
    g.setGradientFill (bg); g.fillRect (vuR);
    const Pt pv = vuPivot();
    // escala de arriba: nivel (VU, 0 = -18 dBFS)
    Path arc; arc.addCentredArc (pv.x, pv.y, vuArc, vuArc, 0.0f, vuAngle (0.0f), vuAngle (vuFromDb (0.0f)), true);
    g.setColour (warm.withAlpha (0.85f)); g.strokePath (arc, juce::PathStrokeType (1.2f));
    Path red; red.addCentredArc (pv.x, pv.y, vuArc, vuArc, 0.0f, vuAngle (vuFromDb (0.0f)), vuAngle (1.0f), true);
    g.setColour (ember); g.strokePath (red, juce::PathStrokeType (3.0f));
    for (int db : { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 })
    {
        const float a = vuAngle (vuFromDb ((float) db));
        g.setColour (db > 0 ? ember : warm);
        g.drawLine (juce::Line<float> (polar (pv, vuArc, a), polar (pv, vuArc + 7.0f, a)), 1.2f);
        textAt (g, (db > 0 ? "+" : "") + juce::String (db), polar (pv, vuArc + 15.0f, a).x, polar (pv, vuArc + 15.0f, a).y, sans (5.0f, true));
    }
    // escala de abajo: reduccion (dB)
    Path arc2; arc2.addCentredArc (pv.x, pv.y, vuArc - 16.0f, vuArc - 16.0f, 0.0f, vuAngle (0.0f), vuAngle (1.0f), true);
    g.setColour (amber.withAlpha (0.7f)); g.strokePath (arc2, juce::PathStrokeType (1.0f));
    for (int gr : { 0, 1, 2, 3, 5, 7, 10, 15, 20 })
    {
        const float a = vuAngle (vuFromGr ((float) gr));
        g.setColour (amber.withAlpha (0.85f));
        g.drawLine (juce::Line<float> (polar (pv, vuArc - 16.0f, a), polar (pv, vuArc - 21.0f, a)), 1.0f);
        textAt (g, juce::String (gr), polar (pv, vuArc - 29.0f, a).x, polar (pv, vuArc - 29.0f, a).y, sans (4.4f, true));
    }
    const char* srcNames[] { "REDUCCIÓN ÓPTICO", "REDUCCIÓN DE-ESSER", "REDUCCIÓN LIMITADOR", "NIVEL DE SALIDA" };
    g.setColour (warm.withAlpha (0.75f)); textAt (g, U (srcNames[vuSrc]), vuR.getCentreX(), vuR.getBottom() - 34.0f, sans (5.0f, true), 1.0f, 0.12f);
    g.setColour (warm.withAlpha (0.35f)); textAt (g, vuSrc == 3 ? "VU" : "dB", vuR.getCentreX(), vuR.getBottom() - 20.0f, sans (5.0f, true), 1.0f, 0.1f);
    // aguja
    const float a = vuAngle (vuPos);
    g.setColour (Colours::black.withAlpha (0.45f)); g.drawLine (juce::Line<float> (polar (pv + Pt (2, 3), 60.0f, a), polar (pv + Pt (2, 3), vuArc + 4.0f, a)), 2.0f);
    g.setColour (warm); g.drawLine (juce::Line<float> (polar (pv, 60.0f, a), polar (pv, vuArc - 30.0f, a)), 1.6f);
    g.setColour (ember); g.drawLine (juce::Line<float> (polar (pv, vuArc - 30.0f, a), polar (pv, vuArc + 4.0f, a)), 1.6f);
    // vidrio: reflejo suave
    juce::ColourGradient gl (Colours::white.withAlpha (0.07f), vuR.getX(), vuR.getY(), Colours::white.withAlpha (0.0f), vuR.getX() + 90.0f, vuR.getY() + 110.0f, false);
    g.setGradientFill (gl); g.fillRect (vuR);
    g.restoreState();
}

void Content::analyse()
{
    const int N = 4096;
    const int pos = proc.scopePos.load (std::memory_order_acquire);
    for (int i = 0; i < N; ++i) fftBuf[(size_t) i] = proc.scope[(size_t) ((pos - N + i) & (TopVoxPrimeProcessor::scopeSize - 1))] * window[(size_t) i];
    std::fill (fftBuf.begin() + N, fftBuf.end(), 0.0f);
    fft.performFrequencyOnlyForwardTransform (fftBuf.data());
    const double sr = proc.analysisRate(), binHz = sr / N;
    const float now = (float) juce::Time::getMillisecondCounterHiRes() * 0.001f;
    const float dt = lastT > 0 ? juce::jlimit (0.001f, 0.2f, now - (float) lastT) : 0.033f;
    for (int b = 0; b < numBars; ++b)
    {
        const double f0 = 20.0 * std::pow (1000.0, (double) b / numBars), f1 = 20.0 * std::pow (1000.0, (double) (b + 1) / numBars);
        int i0 = (int) std::floor (f0 / binHz), i1 = (int) std::ceil (f1 / binHz);
        i0 = juce::jlimit (1, N / 2 - 1, i0); i1 = juce::jlimit (i0 + 1, N / 2, i1);
        float m = 0; for (int i = i0; i < i1; ++i) m = std::max (m, fftBuf[(size_t) i]);
        const float db = 20.0f * std::log10 (m / (0.25f * (float) N) + 1e-9f);
        bars[(size_t) b] = db > bars[(size_t) b] ? db : bars[(size_t) b] - 14.0f * dt;             // cae 14 dB por segundo
        barPeak[(size_t) b] = db > barPeak[(size_t) b] ? db : barPeak[(size_t) b] - 5.0f * dt;
    }
    auto zone = [this] (float lo, float hi)
    {
        float m = -120;
        for (int b = 0; b < numBars; ++b)
        {
            const float fc = 20.0f * std::pow (1000.0f, ((float) b + 0.5f) / numBars);
            if (fc >= lo && fc <= hi) m = std::max (m, bars[(size_t) b]);
        }
        return m;
    };
    presLv = zone (presLo, presHi); esesLv = zone (esesLo, esesHi);
}

void Content::paintDisplay (Graphics& g)
{
    g.saveState();
    g.reduceClipRegion (dispR.reduced (2.0f).toNearestInt());
    const auto gr = graphR();
    // zonas de la guia
    const Rectangle<float> pz (fToX (presLo), gr.getY(), fToX (presHi) - fToX (presLo), gr.getHeight());
    const Rectangle<float> ez (fToX (esesLo), gr.getY(), fToX (esesHi) - fToX (esesLo), gr.getHeight());
    g.setColour (amber.withAlpha (0.06f)); g.fillRect (pz);
    g.setColour (steel.withAlpha (0.07f)); g.fillRect (ez);
    // reticula
    g.setColour (warm.withAlpha (0.08f));
    for (float f : { 31.25f, 62.5f, 125.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f }) g.drawVerticalLine ((int) fToX (f), gr.getY(), gr.getBottom());
    for (int db = -60; db <= 0; db += 12) g.drawHorizontalLine ((int) anY ((float) db), gr.getX(), gr.getRight());
    g.setColour (warm.withAlpha (0.45f));
    const char* fl[] { "31", "63", "125", "250", "500", "1K", "2K", "4K", "8K", "16K" };
    const float ff[] { 31.25f, 62.5f, 125, 250, 500, 1000, 2000, 4000, 8000, 16000 };
    for (int i = 0; i < 10; ++i) textAt (g, fl[i], fToX (ff[i]), gr.getBottom() + 11.0f, sans (5.4f, true));
    for (int db = -60; db <= 0; db += 12) textAt (g, juce::String (db), gr.getX() - 20.0f, anY ((float) db), sans (5.0f, true));
    g.setColour (gold.withAlpha (0.55f));
    for (int db = -18; db <= 18; db += 6) textAt (g, (db > 0 ? "+" : "") + juce::String (db), gr.getRight() + 20.0f, eqY ((float) db), sans (5.0f, true));
    g.setColour (warm.withAlpha (0.35f)); textAt (g, "dBFS", gr.getX() - 20.0f, gr.getBottom() + 11.0f, sans (3.8f, true));
    g.setColour (gold.withAlpha (0.45f)); textAt (g, "EQ", gr.getRight() + 20.0f, gr.getBottom() + 11.0f, sans (3.8f, true));
    // barras del analizador
    const float bw = gr.getWidth() / numBars;
    for (int b = 0; b < numBars; ++b)
    {
        const float x = gr.getX() + bw * (float) b, y = anY (bars[(size_t) b]);
        if (y < gr.getBottom()) { g.setColour (steel.withAlpha (0.55f)); g.fillRoundedRectangle (x + 1.2f, y, bw - 2.4f, gr.getBottom() - y, 1.2f); }
        const float py = anY (barPeak[(size_t) b]);
        if (py < gr.getBottom() - 1) { g.setColour (warm.withAlpha (0.55f)); g.fillRect (x + 1.2f, py - 0.6f, bw - 2.4f, 1.2f); }
    }
    // guia de equilibrio: las eses deben quedar entre 5 y 10 dB por debajo de la presencia
    const bool sig = presLv > -75.0f;
    if (sig)
    {
        const float t0 = presLv - 5.0f, t1 = presLv - 10.0f;
        g.setColour (steel.withAlpha (0.10f)); g.fillRect (Rectangle<float> (ez.getX(), anY (t0), ez.getWidth(), anY (t1) - anY (t0)));
        const float dl[] { 5.0f, 4.0f };
        for (float t : { t0, t1 })
        {
            Path ln; ln.startNewSubPath (ez.getX(), anY (t)); ln.lineTo (ez.getRight(), anY (t));
            Path dsh; juce::PathStrokeType (1.0f).createDashedStroke (dsh, ln, dl, 2);
            g.setColour (steel.withAlpha (0.8f)); g.fillPath (dsh);
        }
        Path pl; pl.startNewSubPath (pz.getX(), anY (presLv)); pl.lineTo (pz.getRight(), anY (presLv));
        Path pd; juce::PathStrokeType (1.0f).createDashedStroke (pd, pl, dl, 2);
        g.setColour (amber.withAlpha (0.8f)); g.fillPath (pd);
    }
    g.setColour (amber.withAlpha (0.75f)); textAt (g, "PRESENCIA", pz.getCentreX(), gr.getY() + 8.0f, sans (5.4f, true), 1.0f, 0.12f);
    g.setColour (steel.withAlpha (0.9f)); textAt (g, "ESES", ez.getCentreX(), gr.getY() + 8.0f, sans (5.4f, true), 1.0f, 0.12f);
    {
        juce::String st; Colour sc = warm.withAlpha (0.5f);
        if (! sig) st = U ("Guía de equilibrio: esperando la voz");
        else
        {
            const float d = esesLv - presLv;
            const juce::String dv = juce::String (d, 1) + " dB";
            if (d > -4.0f) { st = U ("Eses fuertes (") + dv + U ("): baja el UMBRAL del de-esser"); sc = ember; }
            else if (d < -12.0f) { st = U ("Falta brillo (") + dv + U ("): sube agudos en la pasiva o la gráfica"); sc = steel; }
            else { st = U ("Equilibrio bien: eses ") + dv + U (" bajo la presencia"); sc = gold; }
        }
        g.setColour (sc); textAt (g, st, gr.getRight() - 4.0f, dispR.getY() + 10.0f, sans (6.0f, true), 1.0f, 0.04f, 1);
    }
    // curva de EQ (los modulos encendidos)
    {
        const auto s = proc.settings();
        Path cv;
        for (int i = 0; i <= 280; ++i)
        {
            const float x = gr.getX() + gr.getWidth() * (float) i / 280.0f, f = xToF (x);
            double db = 0;
            if (s.on[tvp::mClean]) db += tvp::cleanDb (s, f);
            if (s.on[tvp::mGraph]) db += tvp::graphDb (s, f);
            if (s.on[tvp::mPassive]) db += teq::responseDb (s.pas, f);
            const float y = eqY ((float) db);
            if (i == 0) cv.startNewSubPath (x, y); else cv.lineTo (x, y);
        }
        g.setColour (gold.withAlpha (0.18f)); g.strokePath (cv, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (gold); g.strokePath (cv, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (gold.withAlpha (0.25f)); g.drawHorizontalLine ((int) eqY (0.0f), gr.getX(), gr.getRight());
        // tiradores: paso alto y caja
        if (s.on[tvp::mClean])
        {
            const Pt h1 (fToX ((float) s.hpfHz), eqY ((float) tvp::cleanDb (s, s.hpfHz) + (s.on[tvp::mGraph] ? (float) tvp::graphDb (s, s.hpfHz) : 0.0f) + (s.on[tvp::mPassive] ? teq::responseDb (s.pas, s.hpfHz) : 0.0f)));
            const Pt h2 (fToX ((float) s.boxHz), eqY ((float) s.boxDb));
            for (auto [p, t, on] : { std::tuple<Pt, const char*, bool> { h1, "PA", drag == 0 }, std::tuple<Pt, const char*, bool> { h2, "CAJA", drag == 1 } })
            {
                g.setColour (Colours::black.withAlpha (0.6f)); g.fillEllipse (p.x - 7, p.y - 7, 14, 14);
                g.setColour (on ? amber : gold); g.drawEllipse (p.x - 6, p.y - 6, 12, 12, 1.6f);
                g.setColour (gold.withAlpha (0.9f)); textAt (g, t, p.x, p.y - 15.0f, sans (5.2f, true), 1.0f, 0.08f);
            }
        }
    }
    // reflejo del vidrio
    juce::ColourGradient gl (Colours::white.withAlpha (0.05f), dispR.getX(), dispR.getY(), Colours::white.withAlpha (0.0f), dispR.getX() + 260.0f, dispR.getY() + 200.0f, false);
    g.setGradientFill (gl); g.fillRect (dispR);
    g.restoreState();
}

// ------------------------------------------------------------------ pantalla: arrastrar paso alto y caja
void Content::mouseDown (const juce::MouseEvent& e)
{
    drag = -1;
    if (lcdR.contains (e.position)) { presetMenu(); return; }
    if (! dispR.contains (e.position)) return;
    const auto s = proc.settings();
    if (! s.on[tvp::mClean]) return;
    const Pt h2 (fToX ((float) s.boxHz), eqY ((float) s.boxDb)), h1x (fToX ((float) s.hpfHz), e.position.y);
    if (e.position.getDistanceFrom (h2) < 14.0f) drag = 1;
    else if (std::abs (e.position.x - h1x.x) < 10.0f) drag = 0;
    if (drag >= 0)
        for (auto id : { "hpf", "boxF", "boxG" }) if (auto* q = proc.apvts.getParameter (id)) q->beginChangeGesture();
    repaint (dispR.toNearestInt());
}
void Content::mouseDrag (const juce::MouseEvent& e)
{
    auto setRaw = [this] (const char* id, float v) { if (auto* q = proc.apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    if (drag == 0) setRaw ("hpf", juce::jlimit (20.0f, 500.0f, xToF (e.position.x)));
    else if (drag == 1) { setRaw ("boxF", juce::jlimit (100.0f, 2000.0f, xToF (e.position.x))); setRaw ("boxG", juce::jlimit (-15.0f, 6.0f, yEq (e.position.y))); }
}
void Content::mouseUp (const juce::MouseEvent&)
{
    if (drag >= 0) for (auto id : { "hpf", "boxF", "boxG" }) if (auto* q = proc.apvts.getParameter (id)) q->endChangeGesture();
    drag = -1; repaint (dispR.toNearestInt());
}
void Content::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const auto s = proc.settings();
    const Pt h2 (fToX ((float) s.boxHz), eqY ((float) s.boxDb));
    if (dispR.contains (e.position) && e.position.getDistanceFrom (h2) < 24.0f)
        setParam (proc, "boxQ", juce::jlimit (0.3f, 8.0f, (float) s.boxQ * std::pow (1.25f, w.deltaY * 4.0f)));
}
void Content::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! dispR.contains (e.position)) return;
    const auto s = proc.settings();
    if (e.position.getDistanceFrom (Pt (fToX ((float) s.boxHz), eqY ((float) s.boxDb))) < 14.0f) { setParam (proc, "boxF", 425.0f); setParam (proc, "boxG", -4.5f); setParam (proc, "boxQ", 2.2f); }
    else if (std::abs (e.position.x - fToX ((float) s.hpfHz)) < 10.0f) setParam (proc, "hpf", 80.0f);
}
void Content::presetMenu()
{
    juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); ++i) m.addItem (i + 1, proc.getProgramName (i), true, i == proc.getCurrentProgram());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (lcdR.toNearestInt())),
                     [this] (int r) { if (r > 0) { proc.setCurrentProgram (r - 1); repaint(); } });
}

// ------------------------------------------------------------------ animacion (30 cuadros por segundo)
void Content::tick()
{
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const float dt = lastT > 0 ? (float) juce::jlimit (0.001, 0.2, now - lastT) : 0.033f;
    analyse();
    lastT = now;
    repaint (dispR.toNearestInt());
    // aguja con fisica de bobina movil (~300 ms, poco sobrepaso)
    float tgt = 1.0f;
    if (vuSrc == 0) tgt = vuFromGr (proc.opGr.load());
    else if (vuSrc == 1) tgt = vuFromGr (proc.dsGr.load());
    else if (vuSrc == 2) tgt = vuFromGr (proc.limGr.load());
    else tgt = vuFromDb (20.0f * std::log10 (std::max (proc.outL.load(), proc.outR.load()) + 1e-6f) + 18.0f);
    for (int i = 0; i < 4; ++i)
    {
        const float h = dt / 4.0f, w0 = 2.0f * pi / 0.30f, z = 0.82f;
        vuVel += (w0 * w0 * (tgt - vuPos) - 2.0f * z * w0 * vuVel) * h;
        vuPos = juce::jlimit (-0.05f, 1.08f, vuPos + vuVel * h);
    }
    repaint (vuR.toNearestInt().expanded (2));
    // medidores
    auto fall = [dt] (float& v, float x, float tau) { v = x > v ? x : v * std::exp (-dt / tau); };
    fall (inShow, proc.inLv.load(), 0.3f);
    fall (outShow[0], proc.outL.load(), 0.3f); fall (outShow[1], proc.outR.load(), 0.3f);
    for (int c = 0; c < 2; ++c) { const float v = c == 0 ? proc.outL.load() : proc.outR.load(); outPk[(size_t) c] = v >= outPk[(size_t) c] ? v : outPk[(size_t) c] * std::exp (-dt / 1.5f); }
    { const float v = proc.dsGr.load(); dsShow = v > dsShow ? v : dsShow + (v - dsShow) * (1.0f - std::exp (-dt / 0.25f)); }
    { const float v = juce::jlimit (0.0f, 1.0f, proc.opGr.load() / 12.0f); cellGlow += (v - cellGlow) * (1.0f - std::exp (-dt / 0.06f)); }
    limLamp = proc.limGr.load() > 0.3f ? 1.0f : 0.0f;
    repaint (outR.toNearestInt().expanded (3)); repaint (inMeterR.toNearestInt().expanded (4)); repaint (dsMeterR.toNearestInt().expanded (4));
    repaint (Rectangle<float> (cellC.x - 14, cellC.y - 14, 28, 28).toNearestInt());
    repaint (Rectangle<float> (limLampC.x - 10, limLampC.y - 10, 20, 20).toNearestInt());
    // si cambio cualquier ajuste (o el preset), se repinta todo
    float sig = (float) proc.getCurrentProgram() * 131.0f + (float) proc.abSide() * 977.0f;
    int k = 1;
    for (auto* prm : proc.getParameters()) sig += prm->getValue() * (float) (k++ % 97 + 1);
    if (std::abs (sig - lastSig) > 1.0e-5f) { lastSig = sig; repaint(); }
}

// =====================================================================================================
TopVoxPrimeEditor::TopVoxPrimeEditor (TopVoxPrimeProcessor& p) : AudioProcessorEditor (p), content (p)
{
    setLookAndFeel (&look);
    content.setLookAndFeel (&look);
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (W / 2, H / 2, W * 2, H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    setSize ((int) (W * 0.8f), (int) (H * 0.8f));
    startTimerHz (30);
}
TopVoxPrimeEditor::~TopVoxPrimeEditor() { content.setLookAndFeel (nullptr); setLookAndFeel (nullptr); }
void TopVoxPrimeEditor::resized() { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); }
