#include "TopFinalRackEditor.h"
#include "T3AParts.h"
#include <thread>

using namespace tfrui;
using juce::Colour; namespace Colours = juce::Colours; using juce::Graphics; using juce::Path; using juce::Rectangle; using juce::ColourGradient;
using juce::String;
using Pt = juce::Point<float>;

namespace
{
    String U (const char* s) { return String::fromUTF8 (s); }
    constexpr float pi = juce::MathConstants<float>::pi, deg = pi / 180.0f;
    Pt polar (Pt c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }
    constexpr float a0 = -135.0f * deg, a1 = 135.0f * deg;

    // ------------------------------------------------------------------ tipografia (calibrada por la altura real de las mayusculas)
    String pickFont (std::initializer_list<const char*> names, const String& fallback)
    {
        const juce::StringArray all = juce::Font::findAllTypefaceNames();
        for (auto* n : names) if (all.contains (n, true)) return n;
        return fallback;
    }
    const String& sansName() { static const String n = pickFont ({ "Helvetica Neue", "Helvetica", "Arial", "Liberation Sans", "DejaVu Sans" }, juce::Font::getDefaultSansSerifFontName()); return n; }
    const String& monoName() { static const String n = pickFont ({ "Menlo", "Consolas", "DejaVu Sans Mono", "Liberation Mono", "Courier New" }, juce::Font::getDefaultMonospacedFontName()); return n; }
    juce::Font capFont (const String& name, int style, float cap)
    {
        static std::map<String, float> ratio;
        const String key = name + String (style);
        auto it = ratio.find (key);
        float r;
        if (it == ratio.end())
        {
            juce::GlyphArrangement ga; ga.addLineOfText (juce::Font (juce::FontOptions (name, 100.0f, style)), "H", 0, 0);
            Path p; ga.createPath (p);
            r = juce::jmax (0.3f, p.getBounds().getHeight() / 100.0f); ratio[key] = r;
        }
        else r = it->second;
        return juce::Font (juce::FontOptions (name, cap / r, style));
    }
    juce::Font sans (float cap, bool bold = true) { return capFont (sansName(), bold ? juce::Font::bold : juce::Font::plain, cap); }
    juce::Font mono (float cap, bool bold = true) { return capFont (monoName(), bold ? juce::Font::bold : juce::Font::plain, cap); }
    // texto por su contorno real: align -1 izquierda, 0 centro, 1 derecha (y = centro de las mayusculas)
    void textAt (Graphics& g, const String& t, float x, float y, const juce::Font& f, int align = 0, float hs = 1.0f)
    {
        if (t.isEmpty()) return;
        juce::GlyphArrangement ga; ga.addLineOfText (f.withHorizontalScale (hs), t, 0, 0);
        Path p; ga.createPath (p);
        const auto b = p.getBounds();
        const float capH = f.getHeight() * 0.0f + (f.getAscent() * 0.70f);
        const float ox = align == -2 ? x : (align < 0 ? x - b.getX() : (align > 0 ? x - b.getRight() : x - b.getCentreX()));
        p.applyTransform (juce::AffineTransform::translation (ox, y + capH * 0.5f));
        g.fillPath (p);
    }

    // ------------------------------------------------------------------ medidas del rack
    constexpr int W = 1240, H = 1214, RX = 24, RW = 980, TOP = 104, GAP = 12;
    struct UnitDef { const char* model; const char* title; int h; int finish; bool handles; const char* num; const char* desc; };
    const UnitDef units[] {
        { "PREP-1", "MATRIZ M/S", 80, 0, false, "01", "Entrada, graves en mono y ancho estéreo" },
        { "PEQ-2", "EQ PASIVA DE VÁLVULAS", 170, 1, true, "02", "Graves con el truco boost + atten, medios, aire y color de válvula" },
        { "BC-2", "COMPRESOR DE BUS", 170, 2, true, "03", "Pegamento VCA con filtro para que el 808 no bombee" },
        { "TM-30", "CINTA DE MASTER", 170, 3, true, "04", "Cinta de 1/2 pulgada a 15 o 30 ips: densidad y agudos redondos" },
        { "CL-1", "RECORTADOR", 80, 0, false, "05", "Afeita las puntas antes del limitador" },
        { "LM-4", "LIMITADOR TRUE PEAK", 170, 4, true, "06", "El volumen final: empuje, techo y estilo" },
        { "OUT-1", "SALIDA Y MEDICIÓN", 170, 0, true, "07", "LUFS, true peak, objetivo e igualar volumen" } };
    constexpr int numUnits = 7;
    int unitY (int u) { int y = TOP; for (int i = 0; i < u; ++i) y += units[i].h + GAP; return y; }

    // ------------------------------------------------------------------ elementos de cada frente (coordenadas locales del equipo)
    enum class El { knob, lever, key, pilot };
    enum Scale { sDots = 0, sTen, sSteps };
    struct Item
    {
        int unit; El type; float x, y; int r;          // r: radio del cuerpo de la perilla
        const char* param; const char* label; Scale scale = sDots;
        std::vector<const char*> steps {}; const char* lo = ""; const char* hi = ""; int finish = 0; const char* tip = "";
    };
    const std::vector<Item>& items()
    {
        static const std::vector<Item> it {
            // 01 PREP-1
            { 0, El::knob, 300, 34, 14, "p_trim", "ENTRADA", sDots, {}, "-12", "+12", 0, "Ajusta el nivel que entra al rack (dB). Deja los picos de la mezcla cerca de -6 dBFS." },
            { 0, El::knob, 395, 34, 14, "p_mono", "GRAVES MONO", sDots, {}, "OFF", "300", 0, "Debajo de esta frecuencia todo queda en mono (el 808 y el bombo al centro). 100-120 Hz es lo usual en urbano." },
            { 0, El::knob, 490, 34, 14, "p_width", "ANCHO", sDots, {}, "0", "200", 0, "Ancho estéreo por encima de los graves en mono. 100 % = igual." },
            { 0, El::lever, 880, 40, 0, "p_in", "IN" }, { 0, El::pilot, 930, 40, 0, "p_in", "" },
            // 02 PEQ-2
            { 1, El::knob, 96, 110, 18, "e_lf", "CPS", sSteps, { "20", "30", "60", "100" }, "", "", 1, "Frecuencia de los graves." },
            { 1, El::knob, 172, 110, 18, "e_lb", "BOOST", sTen, {}, "", "", 1, "Sube los graves (estante ancho)." },
            { 1, El::knob, 248, 110, 18, "e_la", "ATTEN", sTen, {}, "", "", 1, "Baja los graves con el codo un poco más arriba. Con BOOST a la vez: graves llenos y una cuenca encima que quita el barro." },
            { 1, El::knob, 334, 110, 18, "e_mf", "KCS", sSteps, { ".3", ".7", "1.5", "3", "5" }, "", "", 1, "Frecuencia de los medios." },
            { 1, El::knob, 410, 110, 18, "e_mg", "MEDIOS", sDots, {}, "-6", "+6", 1, "Campana ancha: adelanta o sienta la voz." },
            { 1, El::knob, 496, 110, 18, "e_hf", "KCS", sSteps, { "3", "4", "5", "8", "10", "12", "16" }, "", "", 1, "Frecuencia de la campana de agudos." },
            { 1, El::knob, 572, 110, 18, "e_hbw", "ANCHO", sDots, {}, "AGUDO", "ANCHO", 1, "Ancho de la campana de agudos (1 estrecha, 10 muy ancha)." },
            { 1, El::knob, 648, 110, 18, "e_hb", "BOOST", sTen, {}, "", "", 1, "Sube los agudos (aire y brillo)." },
            { 1, El::knob, 734, 110, 18, "e_haf", "KCS", sSteps, { "5", "10", "20" }, "", "", 1, "Frecuencia del estante de atenuación de agudos." },
            { 1, El::knob, 810, 110, 18, "e_ha", "ATTEN", sTen, {}, "", "", 1, "Baja los agudos en estante (suaviza lo que pica)." },
            { 1, El::knob, 890, 110, 18, "e_tube", "TUBO", sTen, {}, "", "", 1, "Empuja la salida de válvula y el transformador: color y densidad sin subir el volumen." },
            { 1, El::lever, 790, 34, 0, "e_in", "IN" }, { 1, El::pilot, 840, 34, 0, "e_in", "" },
            // 03 BC-2
            { 2, El::knob, 350, 98, 25, "c_thr", "UMBRAL", sDots, {}, "-30", "0", 0, "Desde dónde empieza a comprimir. Para pegar la mezcla busca 1-3 dB de reducción en la aguja." },
            { 2, El::knob, 444, 98, 18, "c_ratio", "RELACIÓN", sSteps, { "1.5", "2", "4", "10" }, "", "", 0, "2:1 es lo más transparente en un master." },
            { 2, El::knob, 522, 98, 18, "c_att", "ATAQUE", sSteps, { ".1", ".3", "1", "3", "10", "30" }, "", "", 0, "Ataque en ms. 10-30 ms deja pasar el golpe del bombo y la caja." },
            { 2, El::knob, 600, 98, 18, "c_rel", "SOLTADO", sSteps, { ".1", ".3", ".6", "1.2", "A" }, "", "", 0, "Soltado en segundos. AUTO: suelta rápido los golpes y lento lo sostenido." },
            { 2, El::knob, 678, 98, 18, "c_sc", "S/C HPF", sDots, {}, "OFF", "300", 0, "Filtro del detector: el compresor deja de escuchar los graves. 90-150 Hz para que el 808 no bombee." },
            { 2, El::knob, 756, 98, 18, "c_mk", "MAKE-UP", sDots, {}, "0", "12", 0, "Recupera el volumen que quita la compresión." },
            { 2, El::knob, 834, 98, 18, "c_mix", "MEZCLA", sDots, {}, "SECO", "100", 0, "Compresión paralela: mezcla la señal seca con la comprimida." },
            { 2, El::lever, 860, 34, 0, "c_in", "IN" }, { 2, El::pilot, 908, 34, 0, "c_in", "" },
            // 04 TM-30
            { 3, El::knob, 500, 90, 26, "t_lvl", "NIVEL", sDots, {}, "-6", "+12", 1, "Cuánto se le pega a la cinta. Más nivel = más densidad y agudos más redondos (el volumen de salida se compensa)." },
            { 3, El::knob, 612, 90, 18, "t_bias", "BIAS", sDots, {}, "SUB", "SOBRE", 1, "Sobre-bias: más suave y un poco menos brillo. Sub-bias: más distorsión." },
            { 3, El::lever, 710, 90, 0, "t_spd", "IPS" },
            { 3, El::lever, 860, 128, 0, "t_in", "IN" }, { 3, El::pilot, 908, 128, 0, "t_in", "" },
            // 05 CL-1
            { 4, El::knob, 300, 34, 14, "k_rep", "REPARTO", sDots, {}, "0", "6", 0, "Cuántos dB sobre el techo le deja al limitador. Bajo = el recortador hace más trabajo (más volumen, más filo)." },
            { 4, El::knob, 395, 34, 14, "k_knee", "RODILLA", sDots, {}, "DURA", "SUAVE", 0, "Dura = recorte limpio y exacto. Suave = curva redonda (mejor con 808 y bajos)." },
            { 4, El::lever, 880, 40, 0, "k_in", "IN" }, { 4, El::pilot, 930, 40, 0, "k_in", "" },
            // 06 LM-4
            { 5, El::knob, 150, 92, 36, "l_push", "EMPUJE", sDots, {}, "0", "24", 2, "El volumen final: cuántos dB se sube la mezcla contra el techo." },
            { 5, El::knob, 300, 92, 18, "l_ceil", "TECHO", sDots, {}, "-3", "-0.1", 0, "Techo en true peak (dBTP). -1.0 es lo seguro para Spotify y Apple Music." },
            { 5, El::knob, 380, 92, 18, "l_att", "ATAQUE", sDots, {}, "0.5", "5", 0, "Anticipación en ms. Más largo = menos distorsión en graves; más corto = más pegada." },
            { 5, El::knob, 460, 92, 18, "l_rel", "SOLTADO", sDots, {}, "10", "1000", 0, "Soltado en ms. Corto = más volumen y más bombeo." },
            { 5, El::knob, 540, 92, 18, "l_link", "ENLACE", sDots, {}, "0", "100", 0, "Enlace estéreo. 100 % = la imagen no se mueve." },
            { 5, El::knob, 624, 92, 18, "l_style", "ESTILO", sSteps, { "TRANSP", "GOLPE", "DENSO" }, "", "", 0, "Transparente: limpio. Golpe: suelta rápido los golpes. Denso: más volumen y densidad." },
            { 5, El::lever, 860, 34, 0, "l_in", "IN" }, { 5, El::pilot, 908, 34, 0, "l_in", "" },
            // 07 OUT-1
            { 6, El::knob, 574, 52, 15, "o_target", "OBJETIVO", sSteps, { "-14", "-11", "-9", "-8", "-6" }, "", "", 0, "Sonoridad integrada que buscas (LUFS). AJUSTAR mueve el EMPUJE hacia ese número." },
            { 6, El::knob, 666, 52, 15, "o_dither", "DITHER", sSteps, { "OFF", "24", "16" }, "", "", 0, "Dither para exportar a 24 o 16 bits. Déjalo apagado si tu DAW ya lo pone." },
            { 6, El::key, 752, 50, 0, nullptr, "AJUSTAR", sDots, {}, "", "", 0, "Toca play unos segundos y pulsa: el EMPUJE se mueve hacia el objetivo. Púlsalo otra vez para afinar." },
            { 6, El::key, 818, 50, 0, "o_match", "IGUALAR", sDots, {}, "", "", 0, "Escucha el master al mismo volumen que la mezcla para juzgar el sonido y no el volumen." },
            { 6, El::key, 884, 50, 0, nullptr, "RESET", sDots, {}, "", "", 0, "Reinicia la medición integrada." },
            { 6, El::lever, 884, 124, 0, "rackIn", "RACK" } };
        return it;
    }
    // ventanas de medidores (locales)
    const Rectangle<float> vuBc { 66, 70, 200, 86 }, vuL { 70, 26, 156, 112 }, vuR { 240, 26, 156, 112 };
    const Rectangle<float> ledIn { 570, 22, 260, 30 }, ledClip { 480, 22, 350, 30 }, ledGr { 700, 80, 214, 38 }, ledOut { 550, 104, 290, 38 };
    const Rectangle<float> lcdR { 66, 22, 440, 126 };

    // ------------------------------------------------------------------ materiales de cada frente
    struct Finish { r3d::Mat base; bool brushed; float grain; Colour ink, ink2; };
    Finish finishOf (int f)
    {
        Finish F;
        switch (f)
        {
            case 1: F.base = r3d::srgb (0.235f, 0.245f, 0.255f, 0, 0.55f); F.base.f0 = 0.12f; F.brushed = true; F.grain = 0.16f; F.ink = Colour (0xffeee4c8); F.ink2 = Colour (0xffd8a64a); break;   // gris plomo cepillado
            case 2: F.base = r3d::srgb (0.105f, 0.107f, 0.112f, 0, 0.42f); F.base.f0 = 0.06f; F.brushed = false; F.grain = 0.06f; F.ink = Colour (0xfff0f0ee); F.ink2 = Colour (0xff59b8ff); break;   // carbon satinado
            case 3: F.base = r3d::srgb (0.66f, 0.665f, 0.67f, 0, 0.50f); F.base.f0 = 0.30f; F.brushed = true; F.grain = 0.10f; F.ink = Colour (0xff141414); F.ink2 = Colour (0xffb02418); break;                               // aluminio cepillado
            case 4: F.base = r3d::srgb (0.34f, 0.335f, 0.33f, 1, 0.56f); F.brushed = true; F.grain = 0.08f; F.ink = Colour (0xfff2f0ea); F.ink2 = Colour (0xffff8a1e); break;                             // titanio oscuro
            default: F.base = r3d::srgb (0.060f, 0.060f, 0.066f, 0, 0.50f); F.base.f0 = 0.06f; F.brushed = false; F.grain = 0.05f; F.ink = Colour (0xfff0f0ee); F.ink2 = Colour (0xffe8463a); break;   // negro anodizado
        }
        return F;
    }

    // ------------------------------------------------------------------ serigrafia de un equipo (coordenadas locales)
    void drawKnobScale (Graphics& g, const Item& it)
    {
        const Pt c (it.x, it.y);
        const float R = (float) it.r, rd = R + 6.5f, rt = R + 15.0f;
        const float cap = it.r >= 25 ? 7.4f : 6.2f;
        if (it.scale == sSteps)
        {
            const int n = (int) it.steps.size();
            for (int i = 0; i < n; ++i)
            {
                const float a = a0 + (a1 - a0) * (float) i / (float) std::max (1, n - 1);
                g.drawLine ({ polar (c, R + 3.0f, a), polar (c, R + 8.0f, a) }, 1.3f);
                const Pt q = polar (c, rt + (std::strlen (it.steps[(size_t) i]) > 3 ? 7.0f : 2.0f), a);
                textAt (g, U (it.steps[(size_t) i]), q.x, q.y, sans (5.4f, true), 0, 0.92f);
            }
        }
        else
        {
            const int n = 11;
            for (int i = 0; i < n; ++i)
            {
                const float a = a0 + (a1 - a0) * (float) i / (float) (n - 1);
                const bool major = it.scale == sTen ? (i % 2 == 0) : (i == 0 || i == 5 || i == 10);
                const float rr = major ? 1.5f : 0.9f;
                const Pt p = polar (c, rd, a);
                g.fillEllipse (p.x - rr, p.y - rr, 2 * rr, 2 * rr);
                if (it.scale == sTen && i % 2 == 0) { const Pt q = polar (c, rt, a); textAt (g, String (i), q.x, q.y, sans (5.4f, true)); }
            }
            if (it.scale == sDots)
            {
                const Pt ql = polar (c, rt, a0), qr = polar (c, rt, a1);
                textAt (g, U (it.lo), ql.x - 2.0f, ql.y + 5.0f, sans (5.0f, true), 0, 0.92f);
                textAt (g, U (it.hi), qr.x + 2.0f, qr.y + 5.0f, sans (5.0f, true), 0, 0.92f);
            }
        }
        textAt (g, U (it.label), c.x, c.y + R + (it.scale == sDots ? 23.0f : 21.0f), sans (cap, true), 0, 1.04f);
    }
    void drawBrand (Graphics& g, float x, float y, const UnitDef& u, bool big)
    {
        // roseta propia HM + modelo + nombre
        const float r = big ? 13.0f : 11.0f;
        g.drawEllipse (x - r, y - r, 2 * r, 2 * r, 1.7f);
        textAt (g, "HM", x, y, sans (big ? 8.0f : 6.8f, true), 0, 0.92f);
        textAt (g, U (u.model), x + r + 10.0f, y - (big ? 5.0f : 4.0f), sans (big ? 14.0f : 12.0f, true), -1, 1.04f);
        textAt (g, U (u.title), x + r + 10.0f, y + (big ? 11.0f : 9.0f), sans (big ? 6.0f : 5.4f, true), -1, 1.10f);
    }
    // escala de los medidores de aguja (en la cara)
    struct VuGeo { Pt pivot; float r; };
    VuGeo vuGeo (const Rectangle<float>& w) { return { { w.getCentreX(), w.getBottom() + w.getHeight() * 0.55f }, w.getHeight() * 1.22f }; }
    float vuAngleTape (float vu) { const float p = std::pow (10.0f, vu / 20.0f); return (-1.0f + 2.0f * p / 1.4125375f) * 28.0f * deg; }   // -20..+3 VU
    float vuAngleGr (float gr) { const float t = std::sqrt (juce::jlimit (0.0f, 20.0f, gr) / 20.0f); return (1.0f - 2.0f * t) * 28.0f * deg; }   // 0 a la derecha
    void drawVuFace (Graphics& g, const Rectangle<float>& w, int kind, bool red)
    {
        const auto G = vuGeo (w);
        auto T = [&g] (const String& t, float x, float y, float cap) { textAt (g, t, x, y, sans (cap, false), 0, 0.92f); };
        g.setColour (Colours::white);
        if (kind == 0)
        {
            Path arc;
            if (! red) arc.addCentredArc (G.pivot.x, G.pivot.y, G.r, G.r, 0, vuAngleTape (-20) - 0.01f, vuAngleTape (0), true);
            else arc.addCentredArc (G.pivot.x, G.pivot.y, G.r, G.r, 0, vuAngleTape (0), vuAngleTape (3), true);
            g.strokePath (arc, juce::PathStrokeType (1.3f));
            for (float db : { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f })
            {
                if ((db > 0) != red) continue;
                const float a = vuAngleTape (db);
                g.drawLine ({ polar (G.pivot, G.r, a), polar (G.pivot, G.r + 9.0f, a) }, 1.3f);
                const Pt q = polar (G.pivot, G.r + 17.0f, a);
                T (db > 0 ? "+" + String ((int) db) : String ((int) db), q.x, q.y, 6.2f);
            }
            for (float db : { -15.0f, -6.0f, -4.0f, -2.0f })
                if (! red) { const float a = vuAngleTape (db); g.drawLine ({ polar (G.pivot, G.r, a), polar (G.pivot, G.r + 5.0f, a) }, 1.0f); }
            if (! red) T ("VU", w.getCentreX(), w.getY() + w.getHeight() * 0.60f, 9.0f);
            else
            {
                Path band; const int N = 16;
                for (int i = 0; i <= N; ++i) { const float t = (float) i / N, a = vuAngleTape (0) + t * (vuAngleTape (3) - vuAngleTape (0)); const Pt p = polar (G.pivot, G.r - 2, a); if (i == 0) band.startNewSubPath (p); else band.lineTo (p); }
                for (int i = N; i >= 0; --i) { const float t = (float) i / N, a = vuAngleTape (0) + t * (vuAngleTape (3) - vuAngleTape (0)); band.lineTo (polar (G.pivot, G.r - 4 - 6 * t, a)); }
                band.closeSubPath(); g.fillPath (band);
            }
        }
        else
        {
            if (red) return;
            Path arc; arc.addCentredArc (G.pivot.x, G.pivot.y, G.r, G.r, 0, vuAngleGr (20) - 0.01f, vuAngleGr (0) + 0.01f, true);
            g.strokePath (arc, juce::PathStrokeType (1.3f));
            for (float db : { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 6.0f, 8.0f, 10.0f, 14.0f, 20.0f })
            {
                const float a = vuAngleGr (db);
                const bool big = db == 0 || db == 2 || db == 4 || db == 6 || db == 10 || db == 20;
                g.drawLine ({ polar (G.pivot, G.r, a), polar (G.pivot, G.r + (big ? 9.0f : 5.0f), a) }, 1.2f);
                if (big) { const Pt q = polar (G.pivot, G.r + 17.0f, a); T (String ((int) db), q.x, q.y, 6.2f); }
            }
            T ("GAIN REDUCTION  dB", w.getCentreX(), w.getY() + w.getHeight() * 0.62f, 5.4f);
        }
        if (red) return;
        g.drawEllipse (w.getCentreX() - 6.0f, w.getY() + w.getHeight() * 0.80f - 6.0f, 12, 12, 1.0f);
        textAt (g, "HM", w.getCentreX(), w.getY() + w.getHeight() * 0.80f, sans (3.6f, true), 0, 0.92f);
    }
    // dibuja la serigrafia (ink = 1: color principal, 2: acento)
    void drawSilk (Graphics& g, int u, int ink)
    {
        const auto& ud = units[u];
        g.setColour (Colours::white);
        auto T = [&g] (const String& t, float x, float y, float cap, int al = 0, float hs = 1.0f) { textAt (g, t, x, y, sans (cap, true), al, hs); };
        if (ink == 1)
        {
            for (auto& it : items()) if (it.unit == u && it.type == El::knob && it.finish != 2) drawKnobScale (g, it);
            for (auto& it : items())
            {
                if (it.unit != u) continue;
                if (it.type == El::lever)
                {
                    const String l = U (it.label);
                    if (l == "IPS") { T ("15", it.x - 36, it.y, 7.0f); T ("30", it.x + 36, it.y, 7.0f); T ("IPS", it.x, it.y + 28, 6.2f); T ("NAB  /  AES", it.x, it.y - 28, 5.0f, 0, 1.05f); }
                    else { T ("OFF", it.x - 17, it.y - 23, 5.2f); T (l == "RACK" ? "ON" : "IN", it.x + 17, it.y - 23, 5.2f); if (l == "RACK") T ("RACK", it.x, it.y + 27, 6.0f); }
                }
                if (it.type == El::key) T (U (it.label), it.x, it.y + 24, 5.8f, 0, 1.06f);
            }
        }
        else for (auto& it : items()) if (it.unit == u && it.type == El::knob && it.finish == 2) drawKnobScale (g, it);
        switch (u)
        {
            case 0:
                if (ink == 1)
                {
                    drawBrand (g, 74, 40, ud, false);
                    T ("ENTRADA", ledIn.getX(), ledIn.getY() - 9, 5.0f, -1);
                    T ("L", ledIn.getX() - 9, ledIn.getY() + 8, 5.2f); T ("R", ledIn.getX() - 9, ledIn.getBottom() - 8, 5.2f);
                    for (int db : { -36, -24, -12, -6, 0 }) T (String (db), ledIn.getX() + ledIn.getWidth() * (float) (db + 48) / 48.0f, ledIn.getBottom() + 10, 5.0f);
                }
                break;
            case 1:
                if (ink == 1)
                {
                    drawBrand (g, 78, 34, ud, true);
                    auto group = [&] (const char* name, float xa, float xb)
                    {
                        const float cx = (xa + xb) * 0.5f;
                        T (U (name), cx, 60, 6.4f, 0, 1.12f);
                        const float tw = (float) U (name).length() * 3.9f + 8.0f;
                        g.fillRect (xa, 59.5f, cx - tw - xa, 1.1f); g.fillRect (cx + tw, 59.5f, xb - cx - tw, 1.1f);
                    };
                    group ("GRAVES", 70, 275); group ("MEDIOS", 308, 438); group ("AGUDOS", 470, 676); group ("ATTEN", 708, 838);
                }
                else T (U ("VÁLVULA"), 890, 60, 6.0f, 0, 1.1f);
                break;
            case 2:
                if (ink == 1) drawBrand (g, 78, 34, ud, true);
                else T ("ANALOG BUS PROCESSOR", 600, 34, 6.0f, 0, 1.25f);
                break;
            case 3:
                if (ink == 1)
                {
                    textAt (g, U ("TM-30"), 790, 46, sans (19.0f, true), -1, 1.06f);
                    T (U ("CINTA DE MASTER  ·  1/2\""), 790, 70, 6.0f, -1, 1.1f);
                    g.drawEllipse (768 - 11.0f, 46 - 11.0f, 22, 22, 1.6f); T ("HM", 768, 46, 6.8f, 0, 0.92f);
                    T ("L", vuL.getCentreX(), vuL.getBottom() + 14, 6.2f); T ("R", vuR.getCentreX(), vuR.getBottom() + 14, 6.2f);
                }
                else T ("REPRO", (vuL.getRight() + vuR.getX()) * 0.5f, vuL.getBottom() + 14, 5.4f, 0, 1.2f);
                break;
            case 4:
                if (ink == 1)
                {
                    drawBrand (g, 74, 40, ud, false);
                    T ("RECORTE  dB", ledClip.getX(), ledClip.getY() - 9, 5.0f, -1);
                    for (int db = 0; db <= 6; db += 2) T (String (db), ledClip.getX() + ledClip.getWidth() * (float) db / 6.0f, ledClip.getBottom() + 10, 5.0f);
                }
                break;
            case 5:
                if (ink == 1)
                {
                    textAt (g, U ("LM-4"), 700, 34, sans (16.0f, true), -1, 1.06f);
                    T (U ("LIMITADOR TRUE PEAK"), 700, 52, 5.8f, -1, 1.1f);
                    T ("LIMIT", ledGr.getX() - 6, ledGr.getY() + 9, 5.0f, 1); T ("TP", ledGr.getX() - 6, ledGr.getBottom() - 9, 5.0f, 1);
                    for (int db : { 0, 2, 4, 6, 9, 12 }) T (String (-db), ledGr.getX() + ledGr.getWidth() * (float) db / 12.0f, ledGr.getBottom() + 10, 5.0f);
                }
                break;
            case 6:
                if (ink == 1)
                {
                    T ("L", ledOut.getX() - 9, ledOut.getY() + 9, 5.2f); T ("R", ledOut.getX() - 9, ledOut.getBottom() - 9, 5.2f);
                    for (int db : { -36, -24, -12, -6, 0 }) T (String (db), ledOut.getX() + ledOut.getWidth() * (float) (db + 48) / 48.0f, ledOut.getBottom() + 10, 5.0f);
                    T (U ("OUT-1   SALIDA Y MEDICIÓN"), lcdR.getX(), 160, 5.8f, -1, 1.1f);
                    T (U ("ANALOGHM  ·  DJ PAVA HM MUSIC"), lcdR.getRight(), 160, 5.2f, 1, 1.1f);
                }
                break;
            default: break;
        }
    }

    // ------------------------------------------------------------------ mascaras (en el hilo de la interfaz)
    struct Mask { int w = 0, h = 0; std::vector<float> a; };
    Mask maskOf (int w, int h, float k, const std::function<void (Graphics&)>& draw, int blur)
    {
        juce::Image m (juce::Image::SingleChannel, w, h, true, juce::SoftwareImageType());
        { Graphics g (m); g.addTransform (juce::AffineTransform::scale (k)); g.setColour (Colours::white); draw (g); }
        Mask r; r.w = w; r.h = h; r.a.assign ((size_t) (w * h), 0.0f);
        std::vector<float> t ((size_t) (w * h));
        { juce::Image::BitmapData bd (m, juce::Image::BitmapData::readOnly); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) r.a[(size_t) (y * w + x)] = bd.getPixelColour (x, y).getFloatAlpha(); }
        for (int pass = 0; pass < (blur > 0 ? 2 : 0); ++pass)
        {
            auto& a = r.a;
            for (int y = 0; y < h; ++y) { float acc = 0; for (int x = -blur; x < w + blur; ++x) { if (x + blur < w) acc += a[(size_t) (y * w + x + blur)]; if (x - blur - 1 >= 0) acc -= a[(size_t) (y * w + x - blur - 1)]; if (x >= 0 && x < w) t[(size_t) (y * w + x)] = acc / (float) (2 * blur + 1); } }
            for (int x = 0; x < w; ++x) { float acc = 0; for (int y = -blur; y < h + blur; ++y) { if (y + blur < h) acc += t[(size_t) ((y + blur) * w + x)]; if (y - blur - 1 >= 0) acc -= t[(size_t) ((y - blur - 1) * w + x)]; if (y >= 0 && y < h) a[(size_t) (y * w + x)] = acc / (float) (2 * blur + 1); } }
        }
        return r;
    }

    // ------------------------------------------------------------------ renderizado a un bufer (se puede hacer en otro hilo)
    struct Buf { int w = 0, h = 0; std::vector<juce::uint32> px; };
    Buf renderBuf (int w, int h, const std::function<r3d::Sample (float, float)>& fn, r3d::ShadowSpec sh = {})
    {
        // misma luz y materiales que r3d::render, pero sin crear imagenes (eso lo hace el hilo de la interfaz)
        using namespace r3d;
        const int Wd = w + 2, Hd = h + 2;
        std::vector<float> hg ((size_t) (Wd * Hd)), al ((size_t) (Wd * Hd));
        std::vector<Mat> mats ((size_t) (Wd * Hd));
        std::vector<V3> nrm; std::vector<char> hasN;
        const float cx = (float) w * 0.5f, cy = (float) h * 0.5f;
        for (int y = 0; y < Hd; ++y)
            for (int x = 0; x < Wd; ++x)
            {
                const auto s = fn ((float) x - 1.0f + 0.5f - cx, (float) y - 1.0f + 0.5f - cy);
                const size_t i = (size_t) (y * Wd + x);
                hg[i] = s.h; mats[i] = s.m; al[i] = s.m.alpha;
                if (s.hasN) { if (nrm.empty()) { nrm.resize ((size_t) (Wd * Hd)); hasN.assign ((size_t) (Wd * Hd), 0); } nrm[i] = s.n; hasN[i] = 1; }
            }
        auto shadowMap = [&] (float ox, float oy, float blurPx)
        {
            std::vector<float> sd ((size_t) (Wd * Hd), 0.0f);
            const int ix = (int) std::round (ox), iy = (int) std::round (oy);
            for (int y = 0; y < Hd; ++y) for (int x = 0; x < Wd; ++x) { const int sx = x - ix, sy = y - iy; if (sx >= 0 && sy >= 0 && sx < Wd && sy < Hd) sd[(size_t) (y * Wd + x)] = al[(size_t) (sy * Wd + sx)]; }
            const int r = std::max (1, (int) (blurPx / 1.7f));
            std::vector<float> tmp (sd.size());
            for (int pass = 0; pass < 3; ++pass)
            {
                for (int y = 0; y < Hd; ++y) { float acc = 0; for (int x = -r; x < Wd + r; ++x) { if (x + r < Wd) acc += sd[(size_t) (y * Wd + x + r)]; if (x - r - 1 >= 0) acc -= sd[(size_t) (y * Wd + x - r - 1)]; if (x >= 0 && x < Wd) tmp[(size_t) (y * Wd + x)] = acc / (float) (2 * r + 1); } }
                for (int x = 0; x < Wd; ++x) { float acc = 0; for (int y = -r; y < Hd + r; ++y) { if (y + r < Hd) acc += tmp[(size_t) ((y + r) * Wd + x)]; if (y - r - 1 >= 0) acc -= tmp[(size_t) ((y - r - 1) * Wd + x)]; if (y >= 0 && y < Hd) sd[(size_t) (y * Wd + x)] = acc / (float) (2 * r + 1); } }
            }
            return sd;
        };
        std::vector<float> sd ((size_t) (Wd * Hd), 0.0f);
        if (sh.strength > 0) { const auto a = shadowMap (sh.dx, sh.dy, sh.blur); for (size_t i = 0; i < sd.size(); ++i) sd[i] = sh.strength * a[i]; }
        if (sh.aoStrength > 0) { const auto a = shadowMap (0, sh.aoBlur * 0.3f, sh.aoBlur); for (size_t i = 0; i < sd.size(); ++i) sd[i] = std::max (sd[i], sh.aoStrength * a[i]); }
        Buf out; out.w = w; out.h = h; out.px.assign ((size_t) (w * h), 0u);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const size_t i = (size_t) ((y + 1) * Wd + x + 1);
                const float a = al[i], s = sd[i];
                const float outA = a + (1.0f - a) * s;
                float r = 0, g = 0, b = 0;
                if (a > 0.001f)
                {
                    const float dhx = (hg[i + 1] - hg[i - 1]) * 0.5f, dhy = (hg[i + (size_t) Wd] - hg[i - (size_t) Wd]) * 0.5f;
                    const V3 N = (! hasN.empty() && hasN[i]) ? norm (nrm[i]) : norm ({ -dhx, -dhy, 1.0f });
                    const auto c = shade (N, { 0, 0, 1 }, mats[i]);
                    r = toSrgb (c.r) * a; g = toSrgb (c.g) * a; b = toSrgb (c.b) * a;
                }
                if (outA <= 0.0005f) continue;
                out.px[(size_t) (y * w + x)] = Colour::fromFloatRGBA (r / outA, g / outA, b / outA, outA).getARGB();
            }
        return out;
    }
    juce::Image toImage (const Buf& b)
    {
        juce::Image img (juce::Image::ARGB, std::max (1, b.w), std::max (1, b.h), true);
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < b.h; ++y) for (int x = 0; x < b.w; ++x) { const auto v = b.px[(size_t) (y * b.w + x)]; if (v != 0) bd.setPixelColour (x, y, Colour (v)); }
        return img;
    }

    // ------------------------------------------------------------------ frente de un equipo
    constexpr float K = 1.5f;                          // resolucion del frente (x1.5 del tamano de la interfaz)
    struct PlateMasks { Mask plate, plateSoft, slots, ink1, ink2, bezel, face, faceInk, faceRed, led, lcdB, lcdG, winSh; };
    std::vector<float> slotYs (const UnitDef& ud) { const float h = (float) ud.h; if (ud.h < 100) return { h * 0.5f }; return { h * 0.22f, h * 0.78f }; }
    PlateMasks makeMasks (int u)
    {
        const auto& ud = units[u];
        const int iw = (int) std::ceil ((float) RW * K), ih = (int) std::ceil ((float) ud.h * K);
        const float h = (float) ud.h;
        PlateMasks m;
        const Rectangle<float> pr (0.5f, 0.5f, (float) RW - 1.0f, h - 1.0f);
        m.plate = maskOf (iw, ih, K, [&] (Graphics& g) { g.fillRoundedRectangle (pr, 2.0f); }, 0);
        m.plateSoft = maskOf (iw, ih, K, [&] (Graphics& g) { g.fillRoundedRectangle (pr.reduced (1.5f), 2.0f); }, 3);
        m.slots = maskOf (iw, ih, K, [&] (Graphics& g) { for (float y : slotYs (ud)) for (float x : { 13.0f, (float) RW - 13.0f }) g.fillRoundedRectangle (x - 5.5f, y - 9.0f, 11.0f, 18.0f, 5.5f); }, 1);
        m.ink1 = maskOf (iw, ih, K, [&] (Graphics& g) { drawSilk (g, u, 1); }, 0);
        m.ink2 = maskOf (iw, ih, K, [&] (Graphics& g) { drawSilk (g, u, 2); }, 0);
        std::vector<std::pair<Rectangle<float>, int>> vus;
        if (u == 2) vus.push_back ({ vuBc, 1 });
        if (u == 3) { vus.push_back ({ vuL, 0 }); vus.push_back ({ vuR, 0 }); }
        m.bezel = maskOf (iw, ih, K, [&] (Graphics& g) { for (auto& v : vus) g.fillRoundedRectangle (v.first.expanded (7.0f), 6.0f); }, 2);
        m.face = maskOf (iw, ih, K, [&] (Graphics& g) { for (auto& v : vus) g.fillRoundedRectangle (v.first, 3.0f); }, 1);
        m.winSh = maskOf (iw, ih, K, [&] (Graphics& g) { for (auto& v : vus) g.fillRoundedRectangle (v.first.translated (3.0f, 9.0f).reduced (5.0f, 0.0f), 3.0f); }, 9);
        m.faceInk = maskOf (iw, ih, K, [&] (Graphics& g) { for (auto& v : vus) drawVuFace (g, v.first, v.second, false); }, 0);
        m.faceRed = maskOf (iw, ih, K, [&] (Graphics& g) { for (auto& v : vus) drawVuFace (g, v.first, v.second, true); }, 0);
        std::vector<Rectangle<float>> leds;
        if (u == 0) leds.push_back (ledIn);
        if (u == 4) leds.push_back (ledClip);
        if (u == 5) leds.push_back (ledGr);
        if (u == 6) leds.push_back (ledOut);
        m.led = maskOf (iw, ih, K, [&] (Graphics& g) { for (auto& r : leds) g.fillRoundedRectangle (r.expanded (3.0f), 3.0f); }, 1);
        m.lcdB = maskOf (iw, ih, K, [&] (Graphics& g) { if (u == 6) g.fillRoundedRectangle (lcdR.expanded (8.0f), 7.0f); }, 2);
        m.lcdG = maskOf (iw, ih, K, [&] (Graphics& g) { if (u == 6) g.fillRoundedRectangle (lcdR, 3.0f); }, 1);
        return m;
    }
    Buf renderPlate (int u, const PlateMasks& m)
    {
        const auto& ud = units[u];
        const Finish F = finishOf (ud.finish);
        const int iw = m.plate.w, ih = m.plate.h;
        const float h = (float) ud.h;
        r3d::Mat inkM = r3d::srgb (F.ink.getFloatRed(), F.ink.getFloatGreen(), F.ink.getFloatBlue(), 0, 0.35f); inkM.f0 = 0.04f;
        r3d::Mat ink2M = r3d::srgb (F.ink2.getFloatRed(), F.ink2.getFloatGreen(), F.ink2.getFloatBlue(), 0, 0.40f); ink2M.f0 = 0.04f;
        const r3d::Mat hole = r3d::srgb (0.012f, 0.012f, 0.014f, 0, 0.2f);
        std::vector<Pt> screws;
        for (float y : slotYs (ud)) for (float x : { 13.0f, (float) RW - 13.0f }) screws.push_back ({ x, y + (ud.h < 100 ? 0.0f : (y < h * 0.5f ? -2.5f : 2.5f)) });
        struct Ring { Pt c; float R; };
        std::vector<Ring> knobAo; std::vector<Pt> nuts;
        for (auto& it : items())
        {
            if (it.unit != u) continue;
            if (it.type == El::knob) knobAo.push_back ({ { it.x, it.y }, (float) it.r });
            if (it.type == El::lever) nuts.push_back ({ it.x, it.y });
            if (it.type == El::key) knobAo.push_back ({ { it.x, it.y }, 15.0f });
            if (it.type == El::pilot) knobAo.push_back ({ { it.x, it.y }, 9.0f });
        }
        const float hx[2] { 41.0f, (float) RW - 41.0f }, hy0 = h * 0.17f, hy1 = h * 0.83f, hr = 5.0f;
        const float cx = (float) iw * 0.5f, cy = (float) ih * 0.5f;
        auto fn = [&] (float rx, float ry)
        {
            const float px = rx + cx, py = ry + cy;
            const int ix = juce::jlimit (0, iw - 1, (int) px), iy = juce::jlimit (0, ih - 1, (int) py);
            const size_t i = (size_t) (iy * iw + ix);
            const float X = px / K, Y = py / K;
            r3d::Sample s; s.m = F.base; s.m.alpha = m.plate.a[i];
            if (s.m.alpha <= 0) { s.h = 0; return s; }
            float hgt = 6.0f * m.plateSoft.a[i];
            // acabado: cepillado horizontal (rayas finas largas) o grano de anodizado
            const float grain = r3d::hash (ix, iy, 41 + u), fine = r3d::vnoise (px * 0.9f, py * 0.9f, 43 + u);
            const float cloud = r3d::fbm (px * 0.004f, py * 0.010f, 3 + u, 3);
            float tone = 1.0f;
            if (F.brushed)
            {
                const float streak = r3d::vnoise (px * 0.004f, py * 1.7f, 11 + u) * 0.6f + r3d::vnoise (px * 0.02f, py * 4.0f, 13 + u) * 0.4f;
                tone = 0.93f + 0.95f * F.grain * (streak - 0.5f) + 0.04f * (cloud - 0.5f);
                hgt += 0.10f * streak + 0.02f * grain;
            }
            else
            {
                tone = 0.95f + 0.06f * cloud + 0.05f * (grain - 0.5f) + 0.03f * (fine - 0.5f);
                hgt += 0.08f * fine + 0.03f * grain;
            }
            s.m.r *= tone; s.m.g *= tone; s.m.b *= tone;
            // ranuras de las orejas (se ve el riel negro del rack)
            if (m.slots.a[i] > 0) { const float sl = m.slots.a[i]; s.m = t3p::mixM (s.m, hole, sl); hgt -= 6.0f * sl; }
            // serigrafia
            if (m.ink1.a[i] > 0) { s.m = t3p::mixM (s.m, inkM, m.ink1.a[i]); hgt += 0.35f * m.ink1.a[i]; }
            if (m.ink2.a[i] > 0) { s.m = t3p::mixM (s.m, ink2M, m.ink2.a[i]); hgt += 0.35f * m.ink2.a[i]; }
            // medidores de aguja: marco negro alto y cara iluminada hundida
            if (m.bezel.a[i] > 0)
            {
                const float o = m.bezel.a[i], w = m.face.a[i];
                hgt += 9.0f * o - 15.0f * w;
                s.m = t3p::mixM (s.m, t3p::plastic (0.028f, 0.028f, 0.031f, 0.72f), juce::jlimit (0.0f, 1.0f, o * 1.4f));
                if (w > 0)
                {
                    const float lit = 0.25f + 0.75f * m.winSh.a[i];
                    const bool tapeFace = u == 3;
                    r3d::Mat face = tapeFace ? r3d::srgb (0.97f, 0.86f, 0.60f, 0, 0.22f) : r3d::srgb (0.93f, 0.92f, 0.86f, 0, 0.22f);
                    face.f0 = 0.03f; face.r *= lit; face.g *= lit; face.b *= lit;
                    const float glow = lit * (tapeFace ? 1.0f : 0.7f);
                    face.er = 0.42f * glow; face.eg = (tapeFace ? 0.27f : 0.34f) * glow; face.eb = (tapeFace ? 0.08f : 0.22f) * glow;
                    const float tex = 0.97f + 0.03f * r3d::vnoise (px * 0.3f, py * 0.3f, 21);
                    face.r *= tex; face.g *= tex; face.b *= tex;
                    if (m.faceInk.a[i] > 0) { r3d::Mat in = r3d::srgb (0.05f, 0.05f, 0.05f, 0, 0.3f); in.er = face.er * 0.08f; in.eg = face.eg * 0.08f; in.eb = face.eb * 0.08f; face = t3p::mixM (face, in, m.faceInk.a[i]); }
                    if (m.faceRed.a[i] > 0) { r3d::Mat in = r3d::srgb (0.80f, 0.10f, 0.07f, 0, 0.3f); in.er = face.er * 0.55f; in.eg = face.eg * 0.06f; in.eb = 0; face = t3p::mixM (face, in, m.faceRed.a[i]); }
                    s.m = t3p::mixM (s.m, face, w);
                }
            }
            // ventanas de LEDs (rebajadas, negro brillante)
            if (m.led.a[i] > 0) { auto lm = r3d::srgb (0.012f, 0.012f, 0.014f, 0, 0.90f); lm.f0 = 0.05f; s.m = t3p::mixM (s.m, lm, m.led.a[i]); hgt -= 3.0f * m.led.a[i]; }
            // pantalla
            if (m.lcdB.a[i] > 0)
            {
                hgt += 8.0f * m.lcdB.a[i] - 12.0f * m.lcdG.a[i];
                s.m = t3p::mixM (s.m, t3p::plastic (0.030f, 0.030f, 0.033f, 0.66f), juce::jlimit (0.0f, 1.0f, m.lcdB.a[i] * 1.3f));
                if (m.lcdG.a[i] > 0) { auto gm = r3d::srgb (0.008f, 0.016f, 0.014f, 0, 0.96f); gm.f0 = 0.06f; gm.er = 0.004f; gm.eg = 0.010f; gm.eb = 0.008f; s.m = t3p::mixM (s.m, gm, m.lcdG.a[i]); }
            }
            // sombra de contacto alrededor de perillas, botones y pilotos
            for (const auto& k : knobAo)
            {
                const float dx = X - k.c.x, dy = Y - k.c.y - 1.5f, rr = std::sqrt (dx * dx + dy * dy);
                if (rr < k.R * 1.7f && rr > k.R * 0.6f) { const float ao = 1.0f - 0.55f * std::exp (-std::pow ((rr - k.R * 0.98f) / (0.22f * k.R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
            }
            // tuercas de las palancas
            for (Pt c : nuts)
            {
                const float dx = (X - c.x) * K, dy = (Y - c.y) * K, R = 13.0f * K, rr = std::sqrt (dx * dx + dy * dy);
                if (rr < R + 1) { const auto q = t3p::hexNut (dx, dy, R); if (q.m.alpha > 0) { s.m = t3p::mixM (s.m, q.m, q.m.alpha); hgt += q.h / K * q.m.alpha; } }
                if (rr < R * 1.7f) { const float ao = 1.0f - 0.45f * std::exp (-std::pow ((rr - 0.95f * R) / (0.25f * R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
            }
            // tornillos de las orejas (en la ranura)
            for (Pt c : screws)
            {
                const float dx = (X - c.x) * K, dy = (Y - c.y) * K, R = 7.0f * K, rr = std::sqrt (dx * dx + dy * dy);
                if (rr < R + 1) { auto q = t3p::phillips (dx, dy, R); q.m = t3p::mixM (q.m, t3p::chrome (0.62f, 0.62f), 0.55f); s.m = t3p::mixM (s.m, q.m, q.m.alpha); hgt += (q.h / K + 2.0f) * q.m.alpha; }
                else if (rr < R * 1.8f) { const float ao = 1.0f - 0.5f * std::exp (-std::pow ((rr - R) / (0.3f * R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
            }
            // asas cromadas de rack (barra con dos bases), con su sombra hacia abajo a la derecha
            if (ud.handles)
            {
                for (float hxc : hx)
                {
                    const float dx = X - hxc;
                    const float sdx = X - (hxc + 4.0f), sy0 = hy0 + 7.0f, sy1 = hy1 + 9.0f;
                    if (std::abs (sdx) < hr + 7.0f && Y > sy0 - 7.0f && Y < sy1 + 7.0f)
                    {
                        const float ex = std::max (0.0f, std::abs (sdx) - hr), ey = std::max ({ 0.0f, sy0 - Y, Y - sy1 });
                        const float d2 = ex * ex + ey * ey, sh = 0.55f * std::exp (-d2 / 14.0f);
                        s.m.r *= 1 - sh; s.m.g *= 1 - sh; s.m.b *= 1 - sh;
                    }
                    for (float by : { hy0, hy1 })
                    {
                        const float bdy = Y - by, br = std::sqrt (dx * dx + bdy * bdy), R = 8.5f;
                        if (br < R + 1.0f)
                        {
                            const float a = juce::jlimit (0.0f, 1.0f, R + 0.5f - br), u2 = br / R;
                            s.m = t3p::mixM (s.m, t3p::chrome (0.80f, 0.86f), a);
                            hgt = hgt * (1 - a) + (hgt + 7.0f * std::sqrt (std::max (0.0f, 1.0f - u2 * u2)) + 3.0f) * a;
                        }
                    }
                    if (std::abs (dx) < hr + 0.6f && Y > hy0 && Y < hy1)
                    {
                        const float q = juce::jlimit (-1.0f, 1.0f, dx / hr), z = std::sqrt (std::max (0.0f, 1.0f - q * q));
                        const float a = juce::jlimit (0.0f, 1.0f, hr + 0.5f - std::abs (dx));
                        s.m = t3p::mixM (s.m, t3p::chrome (0.90f, 0.92f), a);
                        hgt = hgt * (1 - a) + (18.0f + hr * z) * a;
                        if (a > 0.5f) { s.hasN = true; s.n = { q, 0.0f, z + 0.15f }; }
                    }
                }
            }
            s.h = hgt * K * 0.55f;
            return s;
        };
        return renderBuf (iw, ih, fn);
    }

    // ------------------------------------------------------------------ piezas sueltas
    float knobHalf (int bodyR) { return (float) bodyR * 1.45f; }
    Buf renderKnob (int bodyR, int finish)
    {
        const int px = (int) std::ceil (knobHalf (bodyR) * 2.0f * 2.0f);
        const float sc = (float) px / (2.0f * knobHalf (bodyR));
        const float R = (float) bodyR * sc, Rc = 0.68f * R;
        return renderBuf (px, px, [=] (float x, float y)
        { return t3p::knobBody (x, y, R, Rc, bodyR >= 30 ? 64 : 44, 0.62f * R, -0.12f * R, -0.14f * R, finish == 2 ? 0 : finish, 5 + bodyR + finish); },
        { 0.06f * R, 0.12f * R, 0.14f * R, 0.62f, 0.05f * R, 0.5f });
    }
    Buf renderLever (bool right) { const int px = 128; const float R = 13.0f * 2.0f; return renderBuf (px, px, [=] (float x, float y) { return t3p::batLever (x, y, R, right ? 1.0f : -1.0f); }, { 0.10f * R * (right ? 1.0f : -1.0f), 0.30f * R, 0.20f * R, 0.55f, 0, 0 }); }
    Buf renderPilot (bool on) { const int px = 48; const float R = (float) px * 0.36f; return renderBuf (px, px, [=] (float x, float y) { return t3p::pilot (x, y, R, on); }, { 0, 0.15f * R, 0.25f * R, 0.5f, 0, 0 }); }
    Buf renderKey (bool down) { const int w = 92, h = 56; return renderBuf (w, h, [=] (float x, float y) { return t3p::squareKey (x, y, (float) w * 0.5f - 4.0f, (float) h * 0.5f - 4.0f, down); }, { 0, 2.0f, 3.0f, 0.5f, 2.0f, 0.4f }); }
    int knobKey (int r, int f) { return r * 10 + f; }
}

// =====================================================================================================
Look::Look()
{
    setColour (juce::PopupMenu::backgroundColourId, Colour (0xff17181b));
    setColour (juce::PopupMenu::textColourId, Colour (0xffe8e6e2));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (0xff7a4a14));
    setColour (juce::ComboBox::textColourId, Colour (0xffe8e6e2));
    setColour (juce::ComboBox::backgroundColourId, Colour (0xff15171a));
    setColour (juce::ComboBox::outlineColourId, Colour (0xff3a3d43));
    setColour (juce::ComboBox::arrowColourId, Colour (0xffc9a25a));
    setColour (juce::TooltipWindow::backgroundColourId, Colour (0xf017181b));
    setColour (juce::TooltipWindow::textColourId, Colour (0xffe8e6e2));
    setColour (juce::TooltipWindow::outlineColourId, Colour (0x60c9a25a));
}
void Look::drawBubble (Graphics& g, juce::BubbleComponent&, const Pt&, const Rectangle<float>& body)
{
    g.setColour (Colour (0xf0141518)); g.fillRoundedRectangle (body, 4);
    g.setColour (Colour (0x90c9a25a)); g.drawRoundedRectangle (body.reduced (0.5f), 4, 1.0f);
}
juce::Font Look::getSliderPopupFont (juce::Slider&) { return juce::Font (juce::FontOptions (14.0f, juce::Font::bold)); }
juce::Font Look::getComboBoxFont (juce::ComboBox&) { return juce::Font (juce::FontOptions (13.0f)); }
juce::Font Look::getPopupMenuFont() { return juce::Font (juce::FontOptions (14.0f)); }
void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    ColourGradient bg (Colour (0xff202227), 0, 0, Colour (0xff111215), 0, (float) h, false);
    g.setGradientFill (bg); g.fillRoundedRectangle (r, 3.0f);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId)); g.drawRoundedRectangle (r, 3.0f, 1.0f);
    Path p; const float cx = (float) w - 14.0f, cy = (float) h * 0.5f;
    p.addTriangle (cx - 4.5f, cy - 2.0f, cx + 4.5f, cy - 2.0f, cx, cy + 3.5f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId)); g.fillPath (p);
}

// ---------------------------------------------------------------- perilla
Knob::Knob (APVTS& s, const juce::String& id, Art& a, int r, int f) : bodyR (r), finish (f), art (a)
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (a0 + 2 * pi, a1 + 2 * pi, true);
    setMouseDragSensitivity (r >= 30 ? 320 : 240);
    setPopupDisplayEnabled (true, true, nullptr, 900);
    if (auto* p = s.getParameter (id)) setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    att = std::make_unique<APVTS::SliderAttachment> (s, id, *this);
}
bool Knob::hitTest (int x, int y)
{
    const float half = (float) getWidth() * 0.5f, dx = (float) x - half, dy = (float) y - half, R = (float) bodyR * 1.1f;
    return dx * dx + dy * dy < R * R;
}
void Knob::paint (Graphics& g)
{
    const float S = (float) getWidth(), half = S * 0.5f;
    const float pos = (float) valueToProportionOfLength (getValue());
    const float a = a0 + pos * (a1 - a0);
    g.setOpacity (1.0f);
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    auto it = art.knobs.find (knobKey (bodyR, finish));
    if (it != art.knobs.end()) g.drawImage (it->second, Rectangle<float> (0, 0, S, S));
    const float R = (float) bodyR, Rc = 0.68f * R;
    const Pt top (half - 0.12f * R, half - 0.14f * R);
    const bool big = R >= 30;
    // raya grabada en la tapa de aluminio + marca pintada en el aro moleteado
    const juce::Line<float> lc (polar (top, Rc * 0.18f, a), polar (top, Rc * 0.93f, a));
    g.setColour (Colours::white.withAlpha (0.35f)); g.drawLine (lc.getStartX() + 0.5f, lc.getStartY() + 0.6f, lc.getEndX() + 0.5f, lc.getEndY() + 0.6f, big ? 2.2f : 1.5f);
    g.setColour (Colour (0xff121212)); g.drawLine (lc, big ? 2.6f : 1.8f);
    const juce::Line<float> lr (polar (top, Rc + 1.2f, a), polar (top, R - 1.0f, a));
    g.setColour (Colours::black.withAlpha (0.5f)); g.drawLine (lr, big ? 4.2f : 3.0f);
    g.setColour (finish == 2 ? Colour (0xffff8a1e) : Colour (0xfff4f2ec)); g.drawLine (lr, big ? 2.8f : 2.0f);
}

// ---------------------------------------------------------------- palanca
Lever::Lever (APVTS& s, const juce::String& id, Art& a) : art (a)
{
    att = std::make_unique<APVTS::ButtonAttachment> (s, id, *this);
    setClickingTogglesState (true);
}
void Lever::paintButton (Graphics& g, bool, bool)
{
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.setOpacity (1.0f);
    g.drawImage (getToggleState() ? art.leverR : art.leverL, getLocalBounds().toFloat());
}

// ---------------------------------------------------------------- boton cuadrado con luz
Key::Key (Art& a, Colour l) : juce::Button ({}), art (a), led (l) {}
void Key::paintButton (Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat();
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.setOpacity (1.0f);
    g.drawImage (down ? art.keyDown : art.keyUp, r);
    const bool on = lit ? lit() : getToggleState();
    const float lw = r.getWidth() * 0.42f, lh = 3.2f, lx = r.getCentreX() - lw * 0.5f, ly = r.getY() + r.getHeight() * 0.34f + (down ? 1.0f : 0.0f);
    if (on) { g.setColour (led.withAlpha (0.35f)); g.fillRoundedRectangle (lx - 3, ly - 3, lw + 6, lh + 6, 3.0f); }
    g.setColour (on ? led.brighter (0.4f) : led.withMultipliedBrightness (0.22f).withMultipliedSaturation (0.6f));
    g.fillRoundedRectangle (lx, ly, lw, lh, 1.5f);
    if (over) { g.setColour (Colours::white.withAlpha (0.05f)); g.fillRoundedRectangle (r.reduced (4), 3.0f); }
}

void Pilot::paint (Graphics& g)
{
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.setOpacity (1.0f);
    g.drawImage (on ? art.pilotOn : art.pilotOff, getLocalBounds().toFloat());
    if (on) { ColourGradient gl (Colour (0x55ffb030), (float) getWidth() * 0.5f, (float) getHeight() * 0.5f, Colour (0x00ffb030), 0, 0, true); g.setGradientFill (gl); g.fillEllipse (getLocalBounds().toFloat()); }
}

// ---------------------------------------------------------------- aguja + vidrio
void Needle::paint (Graphics& g)
{
    const auto w = getLocalBounds().toFloat();
    const auto G = vuGeo (w);
    const float a = kind == 0 ? vuAngleTape (juce::jlimit (-22.0f, 3.6f, value)) : vuAngleGr (value);
    Path clip; clip.addRoundedRectangle (w, 3.0f);
    g.reduceClipRegion (clip);
    const Pt tip = polar (G.pivot, G.r + 6.0f, a), base = polar (G.pivot, G.r * 0.55f, a);
    g.setColour (Colours::black.withAlpha (0.22f)); g.drawLine ({ base.translated (3.0f, 5.0f), tip.translated (3.0f, 5.0f) }, 1.8f);   // sombra sobre la cara
    g.setColour (Colour (0xff141414)); g.drawLine ({ base, tip }, 1.4f);
    g.setColour (kind == 0 ? Colour (0xffb8261a) : Colour (0xff141414)); g.drawLine ({ polar (G.pivot, G.r - 10.0f, a), tip }, 1.4f);
    // vidrio: reflejo diagonal suave y sombra del marco arriba
    ColourGradient gl (Colours::white.withAlpha (0.16f), w.getX(), w.getY(), Colours::white.withAlpha (0.0f), w.getX() + w.getWidth() * 0.55f, w.getBottom(), false);
    Path refl; refl.startNewSubPath (w.getX(), w.getY()); refl.lineTo (w.getX() + w.getWidth() * 0.62f, w.getY()); refl.lineTo (w.getX() + w.getWidth() * 0.30f, w.getBottom()); refl.lineTo (w.getX(), w.getBottom()); refl.closeSubPath();
    g.setGradientFill (gl); g.fillPath (refl);
    ColourGradient top (Colours::black.withAlpha (0.35f), 0, w.getY(), Colours::black.withAlpha (0.0f), 0, w.getY() + 14.0f, false);
    g.setGradientFill (top); g.fillRect (w.withHeight (14.0f));
}

// ---------------------------------------------------------------- escalera de LEDs
void LedBar::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (2.0f);
    const float rh = (b.getHeight() - (float) (rows - 1) * 3.0f) / (float) rows;
    const float sw = b.getWidth() / (float) segs;
    for (int r = 0; r < rows; ++r)
    {
        float lit = 0;
        const float val = v[r];
        if (kind == 0) lit = juce::jlimit (0.0f, 1.0f, (val + 48.0f) / 48.0f);
        else if (kind == 1) lit = juce::jlimit (0.0f, 1.0f, val / 12.0f);
        else lit = juce::jlimit (0.0f, 1.0f, val / 6.0f);
        const float y = b.getY() + (float) r * (rh + 3.0f);
        for (int s = 0; s < segs; ++s)
        {
            const float t0 = (float) s / (float) segs;
            Colour c;
            if (kind == 0) { const float db = -48.0f + 48.0f * (t0 + 0.5f / (float) segs); c = db > -3.0f ? Colour (0xffff3b2a) : (db > -9.0f ? Colour (0xffffc21e) : Colour (0xff34e070)); }
            else if (kind == 1) c = (r == 1 && rows == 2) ? Colour (0xff59b8ff) : Colour (0xffff8a1e);
            else c = Colour (0xffff3b2a);
            const bool on = lit > t0 + 0.0001f && (kind != 0 || val > -47.9f) && (kind == 0 || val > 0.02f);
            const Rectangle<float> led (b.getX() + (float) s * sw + 1.0f, y, sw - 2.0f, rh);
            if (on) { g.setColour (c.withAlpha (0.30f)); g.fillRoundedRectangle (led.expanded (1.6f), 2.0f); }
            ColourGradient lens (on ? c.brighter (0.5f) : c.withMultipliedBrightness (0.16f).withMultipliedSaturation (0.7f), led.getX(), led.getY(),
                                 on ? c : c.withMultipliedBrightness (0.08f), led.getX(), led.getBottom(), false);
            g.setGradientFill (lens); g.fillRoundedRectangle (led, 1.2f);
            g.setColour (Colours::white.withAlpha (on ? 0.35f : 0.06f)); g.fillRoundedRectangle (led.withHeight (led.getHeight() * 0.28f).reduced (0.6f, 0.4f), 0.8f);
        }
    }
}

// ---------------------------------------------------------------- pantalla de medicion
void Lcd::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const Colour amber (0xffffb347), green (0xff6dffb0), dim (0xff1d2a24);
    auto lufs = [] (float v) { return v > -69.0f ? String (v, 1) : String ("--.-"); };
    auto field = [&] (float x, float y, const String& label, const String& value, float cap, Colour c)
    {
        String ghost; for (auto ch : value) ghost += (ch >= '0' && ch <= '9') || ch == '-' ? juce::juce_wchar ('8') : ch;
        g.setColour (dim); textAt (g, ghost, x, y + 12.0f, mono (cap, true), -2);                 // segmentos apagados de fondo
        g.setColour (c.withAlpha (0.22f));
        for (float d : { -0.8f, 0.8f }) textAt (g, value, x + d, y + 12.0f, mono (cap, true), -2);
        g.setColour (c); textAt (g, value, x, y + 12.0f, mono (cap, true), -2);
        g.setColour (c.withAlpha (0.65f)); textAt (g, label, x, y - 6.0f, sans (5.0f, true), -1, 1.08f);
    };
    const float x0 = b.getX() + 14.0f;
    field (x0, b.getY() + 20.0f, "INTEGRADO  LUFS", lufs (integ), 20.0f, green);
    field (x0 + 160.0f, b.getY() + 20.0f, "CORTO  LUFS", lufs (st), 14.0f, green);
    field (x0 + 290.0f, b.getY() + 20.0f, U ("MOMENTÁNEO"), lufs (m), 14.0f, green);
    const float y2 = b.getY() + 68.0f;
    field (x0, y2, "TRUE PEAK MAX  dBTP", tp > -69.0f ? String (tp, 1) : String ("--.-"), 12.0f, tp > -0.95f ? Colour (0xffff5a4a) : amber);
    field (x0 + 120.0f, y2, U ("PSR  DINÁMICA"), psr > 0.05f ? String (psr, 1) : String ("--.-"), 12.0f, amber);
    field (x0 + 225.0f, y2, "OBJETIVO", String (target, 0), 12.0f, amber);
    const float diff = integ > -69.0f ? integ - target : 0.0f;
    field (x0 + 318.0f, y2, "DIFERENCIA", integ > -69.0f ? (diff > 0 ? "+" : "") + String (diff, 1) : String ("--.-"), 12.0f, std::abs (diff) < 0.6f && integ > -69.0f ? green : amber);
    g.setColour (green.withAlpha (0.75f));
    String st2;
    if (juce::Time::getMillisecondCounterHiRes() < messageUntil) st2 = message;
    else if (matchOn) st2 = U ("IGUALAR: escuchas el master a ") + String (match, 1) + U (" dB, al mismo volumen que la mezcla");
    else st2 = U ("MEZCLA ") + lufs (inInt) + U (" LUFS   ·   LIMITADOR -") + String (gr, 1) + " dB";
    textAt (g, st2, x0, b.getBottom() - 13.0f, sans (5.6f, true), -1, 1.04f);
    ColourGradient gl (Colours::white.withAlpha (0.07f), b.getX(), b.getY(), Colours::white.withAlpha (0.0f), b.getX() + b.getWidth() * 0.4f, b.getBottom(), false);
    g.setGradientFill (gl); g.fillRoundedRectangle (b, 3.0f);
}

// =====================================================================================================
TopFinalRackEditor::TopFinalRackEditor (TopFinalRackProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    buildArt();
    addAndMakeVisible (content);
    content.setSize (W, H);
    auto toContent = [] (int u, float x, float y) { return Pt ((float) RX + x, (float) unitY (u) + y); };
    for (auto& it : items())
    {
        const Pt c = toContent (it.unit, it.x, it.y);
        if (it.type == El::knob)
        {
            auto* k = knobs.add (new Knob (proc.apvts, it.param, art, it.r, it.finish));
            const float half = knobHalf (it.r);
            k->setBounds (juce::roundToInt (c.x - half), juce::roundToInt (c.y - half), juce::roundToInt (half * 2), juce::roundToInt (half * 2));
            k->setTooltip (U (it.tip));
            content.addAndMakeVisible (k);
        }
        else if (it.type == El::lever)
        {
            auto* l = levers.add (new Lever (proc.apvts, it.param, art));
            l->setBounds (juce::roundToInt (c.x - 32), juce::roundToInt (c.y - 32), 64, 64);
            const String id = it.param;
            l->setTooltip (id == "t_spd" ? U ("Velocidad de la cinta: 15 ips (graves más gordos, curva NAB) o 30 ips (más plana y abierta, curva AES).")
                         : id == "rackIn" ? U ("Enciende o apaga el rack entero (apagado = tu mezcla tal cual, con la misma latencia).")
                         : U ("Enciende o apaga este equipo."));
            content.addAndMakeVisible (l);
        }
        else if (it.type == El::pilot)
        {
            auto* pl = pilots.add (new Pilot (art)); pilotParams.push_back (it.param);
            pl->setBounds (juce::roundToInt (c.x - 12), juce::roundToInt (c.y - 12), 24, 24);
            content.addAndMakeVisible (pl);
        }
        else if (it.type == El::key)
        {
            const String lab = U (it.label);
            auto* k = keys.add (new Key (art, lab == "AJUSTAR" ? Colour (0xff6dffb0) : (lab == "IGUALAR" ? Colour (0xffffb347) : Colour (0xffff5a4a))));
            k->setBounds (juce::roundToInt (c.x - 23), juce::roundToInt (c.y - 14), 46, 28);
            k->setTooltip (U (it.tip));
            if (it.param != nullptr) { k->setClickingTogglesState (true); k->att = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, it.param, *k); }
            else if (lab == "AJUSTAR")
            {
                k->onClick = [this]
                {
                    const float moved = proc.nudgeToTarget();
                    lcd->message = moved == moved ? U ("EMPUJE ") + (moved >= 0 ? "+" : "") + String (moved, 1) + U (" dB. La medición vuelve a empezar (pulsa otra vez para afinar)")
                                                  : U ("Toca play unos segundos para medir y pulsa AJUSTAR otra vez");
                    lcd->messageUntil = juce::Time::getMillisecondCounterHiRes() + 4000.0;
                };
                Key* kp = k; k->lit = [kp] { return kp->isDown(); };
            }
            else
            {
                k->onClick = [this] { proc.resetMeters = true; lcd->message = U ("Medición reiniciada"); lcd->messageUntil = juce::Time::getMillisecondCounterHiRes() + 1500.0; };
                Key* kp = k; k->lit = [kp] { return kp->isDown(); };
            }
            content.addAndMakeVisible (k);
        }
    }
    auto place = [&] (juce::Component& c, int u, Rectangle<float> r) { c.setBounds ((r + Pt ((float) RX, (float) unitY (u))).toNearestInt()); content.addAndMakeVisible (c); };
    compVu = std::make_unique<Needle> (1); place (*compVu, 2, vuBc);
    tapeVuL = std::make_unique<Needle> (0); place (*tapeVuL, 3, vuL);
    tapeVuR = std::make_unique<Needle> (0); place (*tapeVuR, 3, vuR);
    inBar = std::make_unique<LedBar> (32, 2, 0); place (*inBar, 0, ledIn);
    clipBar = std::make_unique<LedBar> (24, 1, 2); place (*clipBar, 4, ledClip);
    grBar = std::make_unique<LedBar> (24, 2, 1); place (*grBar, 5, ledGr);
    outBar = std::make_unique<LedBar> (32, 2, 0); place (*outBar, 6, ledOut);
    lcd = std::make_unique<Lcd>(); place (*lcd, 6, lcdR);

    for (int k = 0; k < proc.getNumPrograms(); ++k) presetBox.addItem (proc.getProgramName (k), k + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    presetBox.setBounds (W - 24 - 250, 34, 250, 28);
    content.addAndMakeVisible (presetBox);
    static constexpr float sizes[] { 0.60f, 0.72f, 0.85f, 1.0f };
    for (int k = 0; k < 4; ++k) sizeBox.addItem (String ((int) std::round (sizes[k] * 100)) + " %", k + 1);
    const float saved = proc.uiScale.load();
    scale = saved > 0.3f ? saved : 0.72f;
    int sel = 2; for (int k = 0; k < 4; ++k) if (std::abs (sizes[k] - scale) < 0.01f) sel = k + 1;
    sizeBox.setSelectedId (sel, juce::dontSendNotification);
    sizeBox.onChange = [this] { applyScale (sizes[sizeBox.getSelectedId() - 1]); };
    sizeBox.setBounds (24, 34, 96, 28);
    content.addAndMakeVisible (sizeBox);
    tips = std::make_unique<juce::TooltipWindow> (this, 700);
    tips->setLookAndFeel (&look);
    setResizable (false, false);
    setSize (juce::roundToInt ((float) W * scale), juce::roundToInt ((float) H * scale));
    timerCallback();
    startTimerHz (30);
}

TopFinalRackEditor::~TopFinalRackEditor()
{
    stopTimer();
    // primero se sueltan los controles y luego TODAS las imagenes: nada queda vivo despues de cerrar la ventana
    if (tips) tips->setLookAndFeel (nullptr);
    tips = nullptr;
    knobs.clear(); levers.clear(); keys.clear(); pilots.clear();
    compVu = nullptr; tapeVuL = nullptr; tapeVuR = nullptr; inBar = nullptr; clipBar = nullptr; grBar = nullptr; outBar = nullptr; lcd = nullptr;
    art.clear();
    setLookAndFeel (nullptr);
}

void TopFinalRackEditor::applyScale (float s)
{
    scale = s; proc.uiScale = s;
    setSize (juce::roundToInt ((float) W * scale), juce::roundToInt ((float) H * scale));
}
void TopFinalRackEditor::resized() { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); }
void TopFinalRackEditor::paint (Graphics& g) { g.fillAll (Colour (0xff0b0c0e)); }

void TopFinalRackEditor::buildArt()
{
    // mascaras en este hilo (texto y figuras); el calculo de luz de cada pieza en hilos aparte
    std::vector<PlateMasks> masks;
    for (int u = 0; u < numUnits; ++u) masks.push_back (makeMasks (u));
    std::vector<Buf> plates ((size_t) numUnits);
    struct KJob { int r, f; Buf b; };
    std::vector<KJob> kj;
    for (auto& it : items()) if (it.type == El::knob) { bool have = false; for (auto& j : kj) if (j.r == it.r && j.f == it.finish) have = true; if (! have) kj.push_back ({ it.r, it.finish, {} }); }
    Buf lL, lR, pOn, pOff, kU, kD;
    {
        std::vector<std::thread> th;
        for (int u = 0; u < numUnits; ++u) th.emplace_back ([&, u] { plates[(size_t) u] = renderPlate (u, masks[(size_t) u]); });
        th.emplace_back ([&] { for (auto& j : kj) j.b = renderKnob (j.r, j.f); });
        th.emplace_back ([&] { lL = renderLever (false); lR = renderLever (true); pOn = renderPilot (true); pOff = renderPilot (false); kU = renderKey (false); kD = renderKey (true); });
        for (auto& t : th) t.join();
    }
    art.plates.clear();
    for (auto& b : plates) art.plates.push_back (toImage (b));
    for (auto& j : kj) art.knobs[knobKey (j.r, j.f)] = toImage (j.b);
    art.leverL = toImage (lL); art.leverR = toImage (lR); art.pilotOn = toImage (pOn); art.pilotOff = toImage (pOff); art.keyUp = toImage (kU); art.keyDown = toImage (kD);
}

void TopFinalRackEditor::Content::paint (Graphics& g)
{
    ColourGradient bg (Colour (0xff15171b), 0, 0, Colour (0xff08090b), 0, (float) H, false);
    g.setGradientFill (bg); g.fillAll();
    g.setColour (Colour (0xffc9a25a)); textAt (g, U ("MASTERIZACIÓN FINAL"), W * 0.5f, 22, sans (7.0f, true), 0, 1.5f);
    g.setColour (Colour (0xfff2f0ea)); textAt (g, "TOP FINAL RACK", W * 0.5f, 52, sans (25.0f, true), 0, 1.04f);
    g.setColour (Colour (0xffc9a25a)); textAt (g, U ("ANALOGHM   ·   DJ PAVA HM MUSIC"), W * 0.5f, 80, sans (6.2f, true), 0, 1.6f);
    g.setColour (Colour (0xff8a8f98)); textAt (g, U ("TAMAÑO"), 24, 24, sans (5.6f, true), -1, 1.2f); textAt (g, "PRESETS", (float) W - 24 - 250, 24, sans (5.6f, true), -1, 1.2f);
    g.setColour (Colour (0xff262a31)); g.fillRect (24, 94, W - 48, 1);
    // rieles del rack (acero con agujeros cuadrados) detras de los equipos
    const float top = (float) TOP - 8, bot = (float) unitY (numUnits - 1) + (float) units[numUnits - 1].h + 8;
    for (float x : { (float) RX - 4.0f, (float) (RX + RW) - 22.0f })
    {
        ColourGradient rail (Colour (0xff3a3d42), x, 0, Colour (0xff1c1e21), x + 26.0f, 0, false);
        g.setGradientFill (rail); g.fillRect (x, top, 26.0f, bot - top);
        g.setColour (Colour (0xff050506));
        for (float y = top + 8; y < bot - 8; y += 14.6f) g.fillRect (x + 9.0f, y, 8.0f, 8.0f);
    }
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    for (int u = 0; u < numUnits && u < (int) ed.art.plates.size(); ++u)
    {
        const float y = (float) unitY (u), h = (float) units[u].h;
        g.setColour (Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle ((float) RX + 3, y + 5, (float) RW, h, 3.0f);
        g.setOpacity (1.0f);
        g.drawImage (ed.art.plates[(size_t) u], Rectangle<float> ((float) RX, y, (float) RW, h));
        // columna derecha: que hace cada equipo
        const float lx = (float) (RX + RW) + 26.0f, ly = y + 22.0f;
        g.setColour (Colour (0xffc9a25a)); textAt (g, String (units[u].num) + "   " + U (units[u].model), lx, ly, sans (6.4f, true), -1, 1.15f);
        g.setColour (Colour (0xffeeeeea)); textAt (g, U (units[u].title), lx, ly + 18, sans (8.0f, true), -1, 1.0f);
        juce::AttributedString as; as.append (U (units[u].desc), juce::Font (juce::FontOptions (11.5f)), Colour (0xff8a8f98)); as.setWordWrap (juce::AttributedString::byWord);
        juce::TextLayout tl; tl.createLayout (as, 180.0f); tl.draw (g, Rectangle<float> (lx, ly + 30, 180.0f, h - 40));
    }
    g.setColour (Colour (0xff262a31)); g.fillRect (24, H - 34, W - 48, 1);
    g.setColour (Colour (0xff8a8f98)); textAt (g, U ("VOLUMEN FINAL   /   TRUE PEAK   /   LUFS"), W * 0.5f, (float) H - 17, sans (6.0f, true), 0, 1.5f);
}

void TopFinalRackEditor::timerCallback()
{
    auto db = [] (float a) { return 20.0f * std::log10 (std::max (1.0e-6f, a)); };
    if (inBar) inBar->setValues (db (proc.inPk[0].load()), db (proc.inPk[1].load()));
    if (outBar) outBar->setValues (db (proc.outPk[0].load()), db (proc.outPk[1].load()));
    if (clipBar) clipBar->setValues (proc.clipDb.load(), 0);
    if (grBar) grBar->setValues (proc.limGr.load(), proc.guardGr.load());
    if (compVu) compVu->setValue (proc.compGr.load());
    // VU de cinta: 0 VU = -14 dBFS RMS (nivel de master)
    if (tapeVuL) tapeVuL->setValue (db (proc.tapeVu[0].load()) + 14.0f);
    if (tapeVuR) tapeVuR->setValue (db (proc.tapeVu[1].load()) + 14.0f);
    for (int k = 0; k < pilots.size(); ++k)
    {
        const bool on = proc.param (pilotParams[(size_t) k].toRawUTF8()) > 0.5f && proc.param ("rackIn") > 0.5f;
        if (pilots[k]->on != on) { pilots[k]->on = on; pilots[k]->repaint(); }
    }
    if (lcd)
    {
        lcd->m = proc.outMeter.momentary.load(); lcd->st = proc.outMeter.shortTerm.load(); lcd->integ = proc.outMeter.integrated.load();
        lcd->tp = proc.outMeter.tpMax.load();
        const float tr = proc.outMeter.tpRecent.load();
        lcd->psr = (tr > -69.0f && lcd->st > -69.0f) ? tr - lcd->st : 0.0f;
        lcd->target = TopFinalRackProcessor::targetLufs ((int) std::lround (proc.param ("o_target")));
        lcd->gr = proc.limGr.load(); lcd->match = proc.matchDb.load(); lcd->matchOn = proc.param ("o_match") > 0.5f;
        lcd->inInt = proc.inMeter.integrated.load();
        lcd->repaint();
    }
    for (auto* k : keys) if (k->lit) k->repaint();
    const int cp = proc.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != cp) presetBox.setSelectedId (cp, juce::dontSendNotification);
}
