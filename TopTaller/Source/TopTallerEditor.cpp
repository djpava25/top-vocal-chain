#include "TopTallerEditor.h"
#include "T3AParts.h"
#include <map>
#include "UI/CacheEstatica.h"

using namespace ttal;
using juce::Colour; namespace Colours = juce::Colours; using juce::Graphics; using juce::Path; using juce::Rectangle;
using Pt = juce::Point<float>;

namespace
{
    juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
    constexpr float pi = juce::MathConstants<float>::pi, deg = pi / 180.0f;
    constexpr float A0 = -135.0f, A1 = 135.0f;
    float param (TopTallerProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }
    void setParam (TopTallerProcessor& p, const char* id, float v)
    { if (auto* q = p.apvts.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); } }
    Pt polar (Pt c, float r, float a) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }

    // ------------------------------------------------------------------ tipografia (calibrada por la altura real de las mayusculas)
    juce::String pickFont (std::initializer_list<const char*> names, const juce::String& fallback)
    {
        static const juce::StringArray all = juce::Font::findAllTypefaceNames();
        for (auto* n : names) if (all.contains (n, true)) return n;
        return fallback;
    }
    const juce::String& sansName() { static const juce::String n = pickFont ({ "Helvetica", "Helvetica Neue", "Arial", "Liberation Sans" }, juce::Font::getDefaultSansSerifFontName()); return n; }
    const juce::String& wideName() { static const juce::String n = pickFont ({ "Eurostile", "Microgramma", "Arial Black", "Helvetica Neue", "Arial", "Liberation Sans" }, sansName()); return n; }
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
    void textAt (Graphics& g, const juce::String& t, float x, float y, const juce::Font& f, float hs = 1.0f, float track = 0.0f)
    {
        juce::GlyphArrangement ga; ga.addLineOfText (f.withHorizontalScale (hs).withExtraKerningFactor (track), t, 0, 0);
        Path p; ga.createPath (p);
        const auto b = p.getBounds();
        p.applyTransform (juce::AffineTransform::translation (x - b.getCentreX(), y - b.getCentreY()));
        g.fillPath (p);
    }

    // ------------------------------------------------------------------ rangos (iguales a los parametros) para las escalas
    juce::NormalisableRange<float> rangeOf (const juce::String& id)
    {
        auto sk = [] (float lo, float hi, float c) { juce::NormalisableRange<float> r (lo, hi); r.setSkewForCentre (c); return r; };
        if (id == "threshold") return { -40.0f, 0.0f };
        if (id == "ratio") return sk (2.0f, 50.0f, 8.0f);
        if (id == "attack") return sk (0.1f, 200.0f, 10.0f);
        if (id == "release") return sk (8.0f, 1200.0f, 150.0f);
        if (id == "makeup") return { -6.0f, 18.0f };
        if (id == "weight" || id == "focus") return { -9.0f, 9.0f };
        if (id == "bias") return { -10.0f, 10.0f };
        if (id == "output") return { -18.0f, 12.0f };
        if (id == "mix") return { 0.0f, 100.0f };
        if (id == "drive") return { 1.0f, 10.0f };
        return { -12.0f, 12.0f };
    }
    float angleOf (const char* id, float v) { return (A0 + (A1 - A0) * rangeOf (id).convertTo0to1 (v)) * deg; }

    // ------------------------------------------------------------------ geometria del frente (1388 x 302 + bandeja)
    const Rectangle<float> panelR { 6, 6, 1388, 302 }, trayR { 6, 316, 1388, 98 };
    const Rectangle<float> brassR { 50, 20, 208, 104 };
    const Pt cPort { 154, 210 };
    constexpr float portR = 45.0f, portBez = 56.0f;
    const Pt cDrive { 368, 120 }, cBias { 368, 262 }, cWeight { 538, 100 }, cFocus { 648, 100 };
    const Pt nutWeightHz { 538, 202 }, nutFocusHz { 648, 202 };
    const Pt cMeter { 806, 122 };
    constexpr float meterR = 80.0f, meterBez = 92.0f;
    const Pt pivot { 806, 174 };
    constexpr float arcR = 88.0f, swing = 40.0f, grFull = 20.0f;
    float grPos (float gr) { return 1.0f - std::sqrt (juce::jlimit (0.0f, 1.15f * grFull, gr) / grFull); }   // 1 = sin reduccion (derecha)
    float grAngle (float gr) { return (-swing + 2.0f * swing * grPos (gr)) * deg; }
    const Pt nutComp { 748, 262 }, ledComp { 806, 262 }, nutAuto { 864, 262 };
    const Pt cThr { 1038, 120 }, cRatio { 1186, 92 }, cMakeup { 1318, 92 }, cAttack { 1186, 250 }, cRelease { 1318, 250 };
    constexpr float bodyR = 46.0f, capR = 33.0f, dotsR = 62.0f, numsR = 80.0f, knobHalf = 58.0f;
    constexpr float sBodyR = 21.0f, sCapR = 14.5f, sDotsR = 33.0f, sNumsR = 45.0f, sKnobHalf = 30.0f;
    constexpr float tBodyR = 16.0f, tCapR = 11.0f, tDotsR = 24.0f, tNumsR = 35.0f, tKnobHalf = 22.0f;
    constexpr float mBodyR = 29.0f, mCapR = 20.5f, mDotsR = 41.0f, mNumsR = 60.0f, mKnobHalf = 38.0f;
    const Pt slots[] { { 28, 24 }, { 28, 290 }, { 1372, 24 }, { 1372, 290 } };
    const Pt brassScrews[] { { 59, 29 }, { 249, 29 }, { 59, 115 }, { 249, 115 } };
    constexpr float nutR = 12.0f, ledR = 7.0f;
    const float sectionX[] { 272.0f, 470.0f, 702.0f, 924.0f };
    // bandeja
    const Rectangle<float> lcdR { 74, 346, 236, 40 }, keyPrevR { 34, 348, 34, 36 }, keyNextR { 316, 348, 34, 36 }, viewKeyR { 836, 347, 150, 40 };
    const Pt cIn { 470, 367 }, cOut { 592, 367 }, cMix { 714, 367 };

    // ------------------------------------------------------------------ geometria de la placa (vista por dentro)
    const Rectangle<float> pcbR { 22, 18, 1356, 284 };
    const float tubeX[] { 92, 186, 280 }, coreX[] { 408, 510, 612 }, fetX[] { 728, 796, 864 }, resX[] { 966, 1038, 1110 };
    constexpr float partY = 140.0f, tubeRg = 27.0f, coreHalf = 38.0f, fetR = 17.0f, resLen = 78.0f, resRad = 9.5f;
    constexpr float ledY = 240.0f, labelY = 212.0f;
    const Pt cOp { 1270, 136 };
    const Rectangle<float> bays[] { { 44, 30, 294, 226 }, { 356, 30, 308, 226 }, { 684, 30, 224, 226 }, { 924, 30, 228, 226 }, { 1170, 30, 196, 226 } };
    float slotX (int bay, int i) { return bay == 0 ? tubeX[i] : bay == 1 ? coreX[i] : bay == 2 ? fetX[i] : resX[i]; }
    const char* bayParam (int bay) { return bay == 0 ? "tube" : bay == 1 ? "core" : bay == 2 ? "fet" : "res"; }

    // ------------------------------------------------------------------ serigrafia crema del frente y la bandeja
    void drawSilkFront (Graphics& g)
    {
        g.setColour (Colours::white);
        auto T = [&g] (const juce::String& t, float x, float y, float cap, bool bold = true, float hs = 1.0f, float tr = 0.0f)
        { textAt (g, t, x, y, sans (cap, bold), hs, tr); if (! bold) textAt (g, t, x + 0.4f, y, sans (cap, bold), hs, tr); };
        auto dot = [&g] (Pt c, float r) { g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2); };
        // ---- DRIVE: 10 pasos
        for (int i = 1; i <= 10; ++i)
        {
            const float a = angleOf ("drive", (float) i);
            g.drawLine ({ polar (cDrive, dotsR - 4.0f, a), polar (cDrive, dotsR + 4.0f, a) }, 2.0f);
            const Pt q = polar (cDrive, numsR - 4.0f, a);
            T (juce::String (i), q.x, q.y, 10.0f, false);
        }
        T ("DRIVE", cDrive.x, 206, 10.5f, true, 1.05f, 0.12f);
        // ---- BIAS
        for (int i = 0; i <= 10; ++i) dot (polar (cBias, sDotsR, (A0 + (A1 - A0) * (float) i / 10.0f) * deg), i == 5 ? 2.0f : 1.3f);
        { const Pt a = polar (cBias, sNumsR + 2.0f, A0 * deg), b = polar (cBias, sNumsR + 2.0f, A1 * deg); T (U ("FRÍO"), a.x - 4.0f, a.y, 7.0f, true, 1.0f, 0.06f); T ("CALIENTE", b.x + 10.0f, b.y, 7.0f, true, 1.0f, 0.06f); }
        T ("BIAS", cBias.x - 56.0f, cBias.y, 9.0f, true, 1.05f, 0.12f);
        // ---- PESO y FOCO
        for (Pt c : { cWeight, cFocus })
        {
            for (int i = 0; i <= 12; ++i) dot (polar (c, sDotsR, (A0 + (A1 - A0) * (float) i / 12.0f) * deg), i == 6 ? 2.0f : 1.2f);
            const Pt a = polar (c, sNumsR, A0 * deg), b = polar (c, sNumsR, A1 * deg), t = polar (c, sNumsR - 2.0f, 0);
            T ("-9", a.x, a.y, 7.0f, false); T ("+9", b.x, b.y, 7.0f, false); T ("0", t.x, t.y, 7.0f, false);
        }
        T ("PESO", cWeight.x, 42, 9.0f, true, 1.05f, 0.12f);
        T ("FOCO", cFocus.x, 42, 9.0f, true, 1.05f, 0.12f);
        T ("63", nutWeightHz.x - 30, nutWeightHz.y + 24, 7.5f, false); T ("171", nutWeightHz.x + 30, nutWeightHz.y + 24, 7.5f, false);
        T ("1.6K", nutFocusHz.x - 30, nutFocusHz.y + 24, 7.5f, false); T ("2.4K", nutFocusHz.x + 30, nutFocusHz.y + 24, 7.5f, false);
        T ("HZ", nutWeightHz.x, nutWeightHz.y - 26, 6.5f, true, 1.0f, 0.12f); T ("HZ", nutFocusHz.x, nutFocusHz.y - 26, 6.5f, true, 1.0f, 0.12f);
        T (U ("EQ  DE  VÁLVULA"), (cWeight.x + cFocus.x) * 0.5f, 268, 7.5f, true, 1.0f, 0.14f);
        // ---- medidor: palancas COMPRESOR / AUTO
        T ("COMPRESOR", nutComp.x, 294, 7.0f, true, 1.0f, 0.12f);
        T ("AUTO", nutAuto.x, 294, 7.0f, true, 1.0f, 0.12f);
        for (Pt c : { nutWeightHz, nutFocusHz, nutComp, nutAuto }) dot ({ c.x + 33.0f, c.y - 15.0f }, 1.6f);
        // ---- UMBRAL
        for (int i = 0; i <= 8; ++i) { const float a = angleOf ("threshold", -40.0f + 5.0f * (float) i); dot (polar (cThr, dotsR, a), i % 2 == 0 ? 2.3f : 1.4f); }
        for (int i = 0; i <= 4; ++i) { const float v = -40.0f + 10.0f * (float) i; const Pt q = polar (cThr, numsR - 2.0f, angleOf ("threshold", v)); T (juce::String ((int) v), q.x, q.y, 9.5f, false); }
        T ("UMBRAL", cThr.x, 206, 10.5f, true, 1.05f, 0.12f);
        // ---- RELACION
        for (float v : { 2.0f, 3.0f, 4.0f, 6.0f, 8.0f, 12.0f, 20.0f, 30.0f, 50.0f }) { const float a = angleOf ("ratio", v); g.drawLine ({ polar (cRatio, mDotsR, a), polar (cRatio, mDotsR + 6.0f, a) }, 1.5f); }
        for (float v : { 2.0f, 4.0f, 8.0f, 20.0f, 50.0f }) { const Pt q = polar (cRatio, mNumsR - 4.0f, angleOf ("ratio", v)); T (juce::String ((int) v), q.x, q.y, 8.5f, false); }
        T (U ("RELACIÓN"), cRatio.x, 156, 9.0f, true, 1.05f, 0.12f);
        // ---- GANANCIA, ATAQUE, SOLTADO
        auto smallScale = [&] (Pt c, const char* id, std::initializer_list<float> dots, std::initializer_list<std::pair<float, const char*>> nums)
        {
            for (float v : dots) dot (polar (c, sDotsR, angleOf (id, v)), 1.3f);
            for (auto& [v, t] : nums) { const Pt q = polar (c, sNumsR, angleOf (id, v)); T (t, q.x, q.y, 7.0f, false); }
        };
        smallScale (cMakeup, "makeup", { -6, -3, 0, 3, 6, 9, 12, 15, 18 }, { { -6.0f, "-6" }, { 0.0f, "0" }, { 18.0f, "+18" } });
        smallScale (cAttack, "attack", { 0.1f, 0.3f, 1, 3, 10, 30, 100, 200 }, { { 0.1f, "0.1" }, { 10.0f, "10" }, { 200.0f, "200" } });
        smallScale (cRelease, "release", { 8, 20, 50, 150, 400, 800, 1200 }, { { 8.0f, "8" }, { 150.0f, "150" }, { 1200.0f, "1200" } });
        T ("GANANCIA", cMakeup.x, 34, 9.0f, true, 1.05f, 0.12f);
        T ("ATAQUE  MS", cAttack.x, 196, 8.0f, true, 1.05f, 0.12f);
        T ("SOLTADO  MS", cRelease.x, 196, 8.0f, true, 1.05f, 0.12f);
        // ---- ventana de la valvula y separadores grabados
        T ("VER  POR  DENTRO", cPort.x, 288, 7.0f, true, 1.0f, 0.14f);
        // ---- bandeja
        T ("PRESET", lcdR.getCentreX(), 332, 7.5f, true, 1.1f, 0.1f);
        auto trayScale = [&] (Pt c, const char* id, const char* lab, float lo, float hi, const char* tlo, const char* thi)
        {
            for (int i = 0; i <= 10; ++i) dot (polar (c, tDotsR, (A0 + (A1 - A0) * (float) i / 10.0f) * deg), 1.1f);
            const Pt a = polar (c, tNumsR, angleOf (id, lo)), b = polar (c, tNumsR, angleOf (id, hi));
            T (tlo, a.x - 3.0f, a.y, 6.0f, false); T (thi, b.x + 3.0f, b.y, 6.0f, false);
            T (lab, c.x, 332, 7.5f, true, 1.05f, 0.1f);
        };
        trayScale (cIn, "input", "ENTRADA", -12.0f, 12.0f, "-12", "+12");
        trayScale (cOut, "output", "SALIDA", -18.0f, 12.0f, "-18", "+12");
        trayScale (cMix, "mix", "MEZCLA", 0.0f, 100.0f, "SECO", "TODO");
        T ("VISTA", viewKeyR.getCentreX(), 332, 7.5f, true, 1.05f, 0.1f);
        T ("DJ PAVA HM MUSIC", 1296, 367, 6.4f, true, 1.0f, 0.14f);
    }
    // grabado de la placa de laton (tinta negra)
    void drawEngrave (Graphics& g)
    {
        g.setColour (Colours::white);
        g.drawEllipse (84.0f - 13.0f, 47.0f - 13.0f, 26, 26, 2.0f);
        textAt (g, "HM", 84, 47, sans (8.0f, true), 0.92f);
        textAt (g, "ANALOG HM", 176, 47, wide (11.5f), 1.12f, 0.05f);
        textAt (g, "TOP TALLER", 154, 83, wide (19.0f), 1.0f, 0.05f);
        for (float dx : { -0.25f, 0.25f }) textAt (g, U ("VÁLVULA  +  FET  +  EQ"), 154 + dx, 107, sans (7.0f, true), 1.0f, 0.14f);
    }
    // escala del medidor redondo (tinta negra y petroleo sobre la cara marfil)
    void drawMeterFace (Graphics& g, bool accent)
    {
        g.setColour (Colours::white);
        auto T = [&g] (const juce::String& t, float x, float y, float cap) { textAt (g, t, x, y, sans (cap, false), 0.92f); textAt (g, t, x + 0.25f, y, sans (cap, false), 0.92f); };
        const float split = 10.0f;
        Path arc;
        if (! accent) arc.addCentredArc (pivot.x, pivot.y, arcR, arcR, 0, grAngle (split), grAngle (0) + 0.004f, true);
        else arc.addCentredArc (pivot.x, pivot.y, arcR, arcR, 0, grAngle (grFull) - 0.004f, grAngle (split), true);
        g.strokePath (arc, juce::PathStrokeType (1.2f));
        if (accent)
        {
            Path band; const int N = 24;
            for (int i = 0; i <= N; ++i) { const float t = (float) i / N, a = grAngle (split) + t * (grAngle (grFull) - grAngle (split)); const Pt p = polar (pivot, arcR - 1.5f, a); if (i == 0) band.startNewSubPath (p); else band.lineTo (p); }
            for (int i = N; i >= 0; --i) { const float t = (float) i / N, a = grAngle (split) + t * (grAngle (grFull) - grAngle (split)); band.lineTo (polar (pivot, arcR - 1.5f - (2.0f + 5.0f * t), a)); }
            band.closeSubPath(); g.fillPath (band);
        }
        for (float db : { 0.0f, 1.0f, 2.0f, 3.0f, 5.0f, 7.0f, 10.0f, 15.0f, 20.0f })
        {
            if ((db > split) != accent && ! (db == split && ! accent)) continue;
            const float a = grAngle (db);
            g.drawLine ({ polar (pivot, arcR, a), polar (pivot, arcR + 8.0f, a) }, 1.3f);
            const Pt q = polar (pivot, arcR + 16.0f, a);
            T (juce::String ((int) db), q.x, q.y, 7.2f);
        }
        if (! accent)
        {
            for (float db : { 0.5f, 1.5f, 2.5f, 4.0f, 6.0f, 8.5f }) { const float a = grAngle (db); g.drawLine ({ polar (pivot, arcR, a), polar (pivot, arcR + 4.5f, a) }, 1.0f); }
            T (U ("REDUCCIÓN  dB"), pivot.x, 140, 6.4f);
            T ("ANALOG HM", pivot.x, 192, 5.2f);
        }
        else for (float db : { 12.5f, 17.5f }) { const float a = grAngle (db); g.drawLine ({ polar (pivot, arcR, a), polar (pivot, arcR + 4.5f, a) }, 1.0f); }
    }
    // ------------------------------------------------------------------ serigrafia blanca de la placa de circuito
    void drawSilkPcb (Graphics& g)
    {
        g.setColour (Colours::white);
        auto T = [&g] (const juce::String& t, float x, float y, float cap, bool bold = true, float tr = 0.08f) { textAt (g, t, x, y, sans (cap, bold), 1.0f, tr); };
        for (auto& b : bays) g.drawRoundedRectangle (b, 6.0f, 1.3f);
        const char* heads[] { "VÁLVULA", "TRANSFORMADOR", "TRANSISTOR  FET", "RESISTENCIAS", "NIVEL DE OPERACIÓN" };
        for (int i = 0; i < 5; ++i) T (U (heads[i]), bays[i].getCentreX(), 46, 8.0f, true, 0.14f);
        const char* names[4][3] { { "12AX7", "ECC83", "5751" }, { "NÍQUEL", "ACERO", "HIERRO" }, { "SUAVE", "CLÁSICO", "DURO" }, { "METÁLICA", "CARBÓN", "COMPRIMIDO" } };
        const char* refs[4] { "V", "T", "Q", "R" };
        for (int b = 0; b < 4; ++b)
            for (int i = 0; i < 3; ++i)
            {
                const float x = slotX (b, i);
                T (U (names[b][i]), x, labelY, b == 3 ? 6.6f : 7.4f, true, 0.06f);
                T (juce::String (refs[b]) + juce::String (i + 1), x - (b == 1 ? 38.0f : b == 0 ? 34.0f : b == 3 ? 20.0f : 22.0f), 72, 5.6f, false, 0.0f);
                g.drawEllipse (x - 9.0f, ledY - 9.0f, 18, 18, 1.0f);            // aro del LED
            }
        // escala del NIVEL DE OPERACION
        for (int i = 0; i <= 8; ++i) { const float a = (A0 + (A1 - A0) * (float) i / 8.0f) * deg; const Pt c = polar (cOp, sDotsR, a); g.fillEllipse (c.x - 1.4f, c.y - 1.4f, 2.8f, 2.8f); }
        { const Pt a = polar (cOp, sNumsR, A0 * deg), b = polar (cOp, sNumsR, A1 * deg), t = polar (cOp, sNumsR - 2.0f, 0); T ("-12", a.x - 4.0f, a.y, 6.4f, false); T ("+12", b.x + 4.0f, b.y, 6.4f, false); T ("0", t.x, t.y, 6.4f, false); }
        T (U ("EMPUJA LA VÁLVULA"), cOp.x, 206, 6.0f, true, 0.1f);
        T ("Y EL TRAFO", cOp.x, 218, 6.0f, true, 0.1f);
        T ("HAZ CLIC EN UNA PIEZA PARA PONERLA", 330, 284, 7.0f, true, 0.14f);
        T ("TOP TALLER  REV. A  ANALOG HM", 1210, 284, 6.4f, true, 0.14f);
    }
    // pistas de cobre bajo la mascara verde
    void drawTraces (Graphics& g)
    {
        g.setColour (Colours::white);
        const juce::PathStrokeType st (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        for (int b = 0; b < 4; ++b)
            for (int i = 0; i < 3; ++i)
            {
                const float x = slotX (b, i);
                Path p; p.startNewSubPath (x, partY + (b == 3 ? 58.0f : 50.0f)); p.lineTo (x, ledY - 12.0f);
                p.startNewSubPath (x, ledY + 10.0f); p.lineTo (x, 258.0f); p.lineTo (x + 10.0f, 266.0f);
                g.strokePath (p, st);
            }
        Path bus; bus.startNewSubPath (60, 266); bus.lineTo (1340, 266);
        bus.startNewSubPath (60, 274); bus.lineTo (330, 274); bus.lineTo (340, 264);
        bus.startNewSubPath (1150, 274); bus.lineTo (1340, 274);
        bus.startNewSubPath (cOp.x, 180); bus.lineTo (cOp.x, 250); bus.lineTo (cOp.x + 14, 264);
        g.strokePath (bus, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // ------------------------------------------------------------------ mascaras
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

    // ------------------------------------------------------------------ piezas de la placa (vistas desde arriba)
    using r3d::Sample; using r3d::Mat; using r3d::clamp01; using r3d::fillet; using r3d::smooth;
    // valvula en su zocalo ceramico: cupula de vidrio con el espejo del getter arriba
    Sample tubeTop (float x, float y, float R)
    {
        Sample s; const float r = std::sqrt (x * x + y * y), Rs = 1.40f * R;
        s.m.alpha = 0;
        if (r > Rs + 1.0f) return s;
        Mat cer = r3d::srgb (0.84f, 0.80f, 0.70f, 0, 0.55f); cer.f0 = 0.05f;
        const float tex = 0.95f + 0.05f * r3d::vnoise (x * 0.2f, y * 0.2f, 91);
        cer.r *= tex; cer.g *= tex; cer.b *= tex;
        s.m = cer; s.m.alpha = clamp01 (Rs + 0.5f - r);
        float h = 0.16f * R * fillet (Rs - r, 0.12f * R);
        if (r < R + 0.5f)
        {
            const float k = clamp01 (R + 0.5f - r), u = r / R;
            const float hd = 0.18f * R + 0.62f * R * std::sqrt (std::max (0.0f, 1.0f - u * u));
            Mat glass = r3d::srgb (0.03f, 0.03f, 0.035f, 0, 0.97f); glass.f0 = 0.07f;
            if (u < 0.74f)
            {
                const float e = smooth ((0.74f - u) / 0.14f), cloud = r3d::fbm (x * 0.09f, y * 0.09f, 81, 3);
                glass = t3p::mixM (glass, t3p::chrome (0.90f, 0.50f + 0.35f * cloud), e * (0.70f + 0.30f * cloud));
            }
            if (u < 0.10f) glass = t3p::mixM (glass, r3d::srgb (0.05f, 0.05f, 0.06f, 0, 0.98f), 0.85f);   // pezon de vidrio
            s.m = t3p::mixM (s.m, glass, k);
            h = h * (1.0f - k) + (hd + (u < 0.10f ? 0.05f * R * smooth ((0.10f - u) / 0.04f) : 0.0f)) * k;
        }
        s.h = h; return s;
    }
    // transformador en lata (NIQUEL brillante, ACERO cepillado, HIERRO pintado negro arrugado) con 4 tornillos
    Sample transformerCan (float x, float y, float half, int type)
    {
        Sample s; const float ax = std::abs (x), ay = std::abs (y);
        const float q = std::pow (std::pow (ax, 4.0f) + std::pow (ay, 4.0f), 0.25f);
        s.m.alpha = clamp01 (half + 0.5f - q);
        if (s.m.alpha <= 0) return s;
        const float e = half - q;
        float h = 0.38f * half * fillet (e, 0.24f * half);
        Mat m;
        if (type == 0)
        {
            m = t3p::chrome (0.86f, 0.86f);
            const float t = 0.95f + 0.05f * r3d::vnoise (x * 0.01f, y * 0.9f, 93); m.r *= t; m.g *= t; m.b *= t * 0.98f;
        }
        else if (type == 1)
        {
            m = r3d::srgb (0.52f, 0.52f, 0.54f, 1, 0.48f);
            const float t = 0.90f + 0.10f * r3d::vnoise (x * 1.2f, y * 0.015f, 95); m.r *= t; m.g *= t; m.b *= t;
            h += 0.08f * r3d::vnoise (x * 1.6f, y * 0.02f, 96);
        }
        else
        {
            m = t3p::plastic (0.042f, 0.042f, 0.046f, 0.42f);
            h += 0.9f * r3d::fbm (x * 0.14f, y * 0.14f, 97, 3);
        }
        h -= 0.6f * std::exp (-std::pow ((e - 0.17f * half) / (0.02f * half), 2.0f));        // pestana estampada
        s.m = t3p::mixM (s.m, m, 1.0f); s.m.alpha = clamp01 (half + 0.5f - q);
        for (float sx : { -1.0f, 1.0f }) for (float sy : { -1.0f, 1.0f })
        {
            const float dx = x - sx * 0.70f * half, dy = y - sy * 0.70f * half, Rr = 0.13f * half, rr = std::sqrt (dx * dx + dy * dy);
            if (rr < Rr + 1.0f) { const auto p = t3p::phillips (dx, dy, Rr); s.m = t3p::mixM (s.m, p.m, p.m.alpha); s.m.alpha = clamp01 (half + 0.5f - q); h += p.h * p.m.alpha; }
        }
        s.h = h; return s;
    }
    // transistor TO-92 (media luna negra) con sus tres patas
    Sample to92 (float x, float y, float R)
    {
        Sample s; const float r = std::sqrt (x * x + y * y), flat = 0.42f * R;
        const float d = std::min (R - r, flat - y);
        s.m = t3p::plastic (0.032f, 0.032f, 0.036f, 0.48f);
        s.m.alpha = clamp01 (d + 0.5f);
        if (s.m.alpha > 0)
        {
            s.h = 0.55f * R * fillet (d, 0.22f * R) + 0.03f * r3d::vnoise (x * 0.8f, y * 0.8f, 99);
            if (std::abs (y + 0.05f * R) < 0.06f * R && std::abs (x) < 0.45f * R) { s.m = t3p::mixM (s.m, r3d::srgb (0.40f, 0.40f, 0.42f, 0, 0.3f), 0.6f); }   // marcado
            return s;
        }
        for (float lx : { -0.45f * R, 0.0f, 0.45f * R })
            if (y > flat && y < flat + 0.95f * R && std::abs (x - lx) < 0.09f * R + 0.5f)
            {
                s.m = t3p::chrome (0.80f, 0.80f); s.m.alpha = clamp01 (0.09f * R + 0.5f - std::abs (x - lx));
                s.h = 0.07f * R * std::sqrt (std::max (0.0f, 1.0f - std::pow ((x - lx) / (0.09f * R), 2.0f)));
                return s;
            }
        return s;
    }
    // resistencia vertical con bandas de color, patas y gotas de estano
    Sample resistorV (float x, float y, float len, float rad, int type)
    {
        Sample s; s.m.alpha = 0;
        const float ay = std::abs (y), half = 0.5f * len, legEnd = half + 0.24f * len;
        // gota de estano al final de cada pata
        { const float dy = ay - legEnd, rr = std::sqrt (x * x + dy * dy), Rp = 0.55f * rad;
          if (rr < Rp + 0.5f) { s.m = t3p::chrome (0.70f, 0.82f); s.m.alpha = clamp01 (Rp + 0.5f - rr); s.h = 0.45f * Rp * std::sqrt (std::max (0.0f, 1.0f - (rr / Rp) * (rr / Rp))); return s; } }
        float rr = rad;
        if (type < 2) { const float cap = 0.22f * len; rr = rad * (1.0f + 0.14f * smooth ((ay - (half - cap)) / (0.05f * len))); }
        const float endW = 0.55f * rad, ex = ay - (half - endW);
        if (ex > 0) rr = rr * std::sqrt (std::max (0.0f, 1.0f - (ex / endW) * (ex / endW)));
        if (ay < half && std::abs (x) < rr + 0.5f)
        {
            Mat body = type == 0 ? r3d::srgb (0.30f, 0.50f, 0.76f, 0, 0.62f) : type == 1 ? r3d::srgb (0.84f, 0.72f, 0.54f, 0, 0.48f) : r3d::srgb (0.42f, 0.26f, 0.15f, 0, 0.36f);
            body.f0 = 0.05f;
            // bandas (marron negro negro rojo marron / marron negro naranja oro / marron negro naranja plata)
            static const float cols[3][5][3] {
                { { 0.40f, 0.22f, 0.10f }, { 0.05f, 0.05f, 0.05f }, { 0.05f, 0.05f, 0.05f }, { 0.80f, 0.12f, 0.10f }, { 0.40f, 0.22f, 0.10f } },
                { { 0.40f, 0.22f, 0.10f }, { 0.05f, 0.05f, 0.05f }, { 0.95f, 0.50f, 0.10f }, { 0.85f, 0.68f, 0.25f }, { -1, 0, 0 } },
                { { 0.30f, 0.16f, 0.07f }, { 0.04f, 0.04f, 0.04f }, { 0.92f, 0.45f, 0.08f }, { 0.75f, 0.76f, 0.78f }, { -1, 0, 0 } } };
            const float pos[3][5] { { -0.30f, -0.17f, -0.04f, 0.09f, 0.31f }, { -0.27f, -0.13f, 0.01f, 0.26f, 9 }, { -0.30f, -0.16f, -0.02f, 0.24f, 9 } };
            const int t = juce::jlimit (0, 2, type);
            for (int b = 0; b < 5; ++b)
            {
                if (cols[t][b][0] < 0) break;
                const float c = pos[t][b] * len;
                if (std::abs (y - c) < 0.045f * len)
                {
                    Mat bm = r3d::srgb (cols[t][b][0], cols[t][b][1], cols[t][b][2], (t == 1 && b == 3) || (t == 2 && b == 3) ? 1.0f : 0.0f, 0.55f);
                    body = t3p::mixM (body, bm, clamp01 ((0.045f * len - std::abs (y - c)) * 1.2f));
                }
            }
            s.m = body; s.m.alpha = clamp01 (rr + 0.5f - std::abs (x));
            s.h = 2.0f + std::sqrt (std::max (0.0f, rr * rr - x * x));
            return s;
        }
        if (ay >= half - 1.0f && ay < legEnd && std::abs (x) < 0.14f * rad + 0.5f)
        {
            s.m = t3p::chrome (0.78f, 0.80f); s.m.alpha = clamp01 (0.14f * rad + 0.5f - std::abs (x));
            s.h = 1.0f + 0.12f * rad * std::sqrt (std::max (0.0f, 1.0f - std::pow (x / (0.14f * rad), 2.0f)));
        }
        return s;
    }

    // ------------------------------------------------------------------ bandeja comun (la misma en las dos vistas)
    void trayShade (r3d::Sample& s, float& h, float px, float py, float tray)
    {
        const float tone = 0.94f + 0.06f * r3d::fbm (px * 0.02f, py * 0.02f, 5, 3) + 0.05f * (r3d::vnoise (px * 0.003f, py * 0.7f, 13) - 0.5f);
        r3d::Mat m = r3d::srgb (0.110f * tone, 0.112f * tone, 0.114f * tone, 0, 0.42f);
        s.m = t3p::mixM (s.m, m, tray);
        h += 4.0f * tray;
    }
    void knobShadow (r3d::Sample& s, float X, float Y, Pt c, float R)
    {
        const float dx = X - c.x - 1.5f, dy = Y - c.y - 3.0f, rr = std::sqrt (dx * dx + dy * dy);
        if (rr < R * 1.5f) { const float ao = 1.0f - 0.55f * std::exp (-std::pow ((rr - R) / (0.16f * R), 2.0f)) - (rr < R ? 0.4f : 0.0f); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
    }
    void nutAt (r3d::Sample& s, float& h, float X, float Y, Pt c, float k)
    {
        const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = nutR * k, rr = std::sqrt (dx * dx + dy * dy);
        if (rr < R + 1) { const auto q = t3p::hexNut (dx, dy, R); if (q.m.alpha > 0) { s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; } }
        if (rr < R * 1.6f) { const float ao = 1.0f - 0.45f * std::exp (-std::pow ((rr - 0.95f * R) / (0.25f * R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
    }
    void screwAt (r3d::Sample& s, float& h, float X, float Y, Pt c, float R0, float k)
    {
        const float dx = (X - c.x) * k, dy = (Y - c.y) * k, R = R0 * k, rr = std::sqrt (dx * dx + dy * dy);
        if (rr < R + 1) { const auto q = t3p::phillips (dx, dy, R); s.m = t3p::mixM (s.m, q.m, q.m.alpha); h += q.h * q.m.alpha; }
        else if (rr < R * 1.7f) { const float ao = 1.0f - 0.45f * std::exp (-std::pow ((rr - R) / (0.3f * R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
    }

    // ------------------------------------------------------------------ frente (se calcula una vez)
    juce::Image renderFront()
    {
        static juce::Image cached; AHM_VACIAR_AL_CERRAR (cached);
        if (cached.isValid()) return cached;
        constexpr float k = 1.5f;
        const int iw = (int) ((float) Content::W * k), ih = (int) ((float) Content::H * k);
        const auto panel = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (panelR, 2.0f); }, 1);
        const auto tray = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (trayR, 2.5f); }, 1);
        const auto silk = maskOf (iw, ih, k, [] (Graphics& g) { drawSilkFront (g); }, 0);
        const auto grooves = maskOf (iw, ih, k, [] (Graphics& g) { for (float x : sectionX) g.fillRect (x - 0.8f, 30.0f, 1.6f, 250.0f); }, 1);
        const auto holes = maskOf (iw, ih, k, [] (Graphics& g) { for (Pt c : slots) g.fillRoundedRectangle (c.x - 11.0f, c.y - 5.5f, 22.0f, 11.0f, 5.5f); }, 1);
        const auto brass = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (brassR, 5.0f); }, 1);
        const auto engr = maskOf (iw, ih, k, [] (Graphics& g) { drawEngrave (g); }, 0);
        const auto ledRing = maskOf (iw, ih, k, [] (Graphics& g) { g.fillEllipse (ledComp.x - ledR - 3.0f, ledComp.y - ledR - 3.0f, (ledR + 3.0f) * 2, (ledR + 3.0f) * 2); }, 1);
        const auto inkB = maskOf (iw, ih, k, [] (Graphics& g) { drawMeterFace (g, false); }, 0);
        const auto inkA = maskOf (iw, ih, k, [] (Graphics& g) { drawMeterFace (g, true); }, 0);
        const auto glassM = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (lcdR, 4.0f); }, 1);
        const auto chassis = r3d::srgb (0.025f, 0.026f, 0.027f, 0, 0.3f);
        const float cx = (float) iw * 0.5f, cy = (float) ih * 0.5f;
        auto ring = [] (float X, float Y, Pt c, float r0, float r1) { const float d = std::hypot (X - c.x, Y - c.y); return d >= r0 && d <= r1 ? (d - r0) / (r1 - r0) : -1.0f; };
        auto fn = [&] (float rx, float ry)
        {
            const float px = rx + cx, py = ry + cy;
            const int ix = juce::jlimit (0, iw - 1, (int) px), iy = juce::jlimit (0, ih - 1, (int) py);
            const size_t i = (size_t) (iy * iw + ix);
            const float X = px / k, Y = py / k;
            r3d::Sample s; s.m = chassis;
            float h = 0;
            if (panel[i] > 0)
            {
                // pintura verde petroleo martillada (hoyuelos del martillo y escamas metalicas)
                const float ham = r3d::fbm (px * 0.075f, py * 0.075f, 71, 2), ham2 = r3d::vnoise (px * 0.21f, py * 0.21f, 73);
                const float cloud = r3d::fbm (px * 0.006f, py * 0.006f, 75, 3), flake = r3d::hash (ix, iy, 77);
                const float tone = 0.80f + 0.16f * ham + 0.08f * cloud + (flake > 0.992f ? 0.25f : 0.0f);
                r3d::Mat m = r3d::srgb (0.085f * tone, 0.235f * tone, 0.230f * tone, 0, 0.50f + 0.12f * ham); m.f0 = 0.075f;
                s.m = t3p::mixM (s.m, m, panel[i]);
                h += 4.0f * panel[i] + 1.1f * ham + 0.25f * ham2;
                const float ex = std::min ({ X - panelR.getX(), panelR.getRight() - X, Y - panelR.getY(), panelR.getBottom() - Y });
                if (ex < 3.0f) h -= 1.2f * (1.0f - ex / 3.0f) * panel[i];
            }
            if (tray[i] > 0) trayShade (s, h, px, py, tray[i]);
            if (grooves[i] > 0) { h -= 1.4f * grooves[i]; s.m.r *= 1.0f - 0.35f * grooves[i]; s.m.g *= 1.0f - 0.35f * grooves[i]; s.m.b *= 1.0f - 0.35f * grooves[i]; }
            if (silk[i] > 0) { r3d::Mat crm = r3d::srgb (0.93f, 0.90f, 0.80f, 0, 0.32f); crm.f0 = 0.03f; s.m = t3p::mixM (s.m, crm, silk[i]); h += 0.35f * silk[i]; }
            if (holes[i] > 0) { s.m = t3p::mixM (s.m, r3d::srgb (0.008f, 0.008f, 0.009f, 0, 0.2f), holes[i]); h -= 7.0f * holes[i]; }
            // placa de laton cepillado con el grabado relleno de negro
            if (brass[i] > 0)
            {
                const float br = r3d::vnoise (px * 0.004f, py * 1.6f, 79), fine = r3d::vnoise (px * 0.03f, py * 3.0f, 80);
                const float tone = 0.86f + 0.08f * br + 0.05f * (fine - 0.5f) + 0.04f * r3d::fbm (px * 0.01f, py * 0.01f, 83, 2);
                r3d::Mat m = r3d::srgb (0.80f * tone, 0.62f * tone, 0.33f * tone, 1, 0.58f + 0.08f * br);
                s.m = t3p::mixM (s.m, m, brass[i]);
                h += 2.5f * brass[i] + 0.08f * fine;
                const float bx = std::min ({ X - brassR.getX(), brassR.getRight() - X, Y - brassR.getY(), brassR.getBottom() - Y });
                if (bx < 2.0f && bx > -1.0f) h -= 0.6f * (1.0f - juce::jmax (0.0f, bx) / 2.0f);
                if (engr[i] > 0) { s.m = t3p::mixM (s.m, r3d::srgb (0.025f, 0.022f, 0.02f, 0, 0.30f), juce::jmin (1.0f, engr[i] * 1.3f)); h -= 0.3f * engr[i]; }
            }
            if (ledRing[i] > 0) { s.m = t3p::mixM (s.m, t3p::chrome (0.80f, 0.70f), ledRing[i]); h += 2.0f * ledRing[i]; }
            // aros cromados de la ventana de la valvula y del medidor
            for (auto [c, r0, r1] : { std::tuple<Pt, float, float> { cPort, portR, portBez }, std::tuple<Pt, float, float> { cMeter, meterR, meterBez } })
            {
                const float t = ring (X, Y, c, r0 - 0.5f, r1);
                if (t >= 0.0f)
                {
                    const float prof = std::sin (juce::jlimit (0.0f, 1.0f, t) * pi);
                    s.m = t3p::mixM (s.m, t3p::chrome (0.88f, 0.86f), clamp01 ((r1 - std::hypot (X - c.x, Y - c.y)) * k + 0.5f));
                    h += 6.0f + 5.0f * prof - 4.0f * (1.0f - t) * (1.0f - t);
                }
                const float d = std::hypot (X - c.x, Y - c.y);
                if (d > r1 && d < r1 + 7.0f) { const float ao = 1.0f - 0.5f * std::exp (-std::pow ((d - r1) / 3.0f, 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
            }
            // cara marfil del medidor (retroiluminada)
            {
                const float d = std::hypot (X - cMeter.x, Y - cMeter.y);
                if (d < meterR - 0.5f)
                {
                    const float lit = 0.55f + 0.45f * smooth ((meterR - d) / 22.0f);
                    const float gx = (X - cMeter.x) / 90.0f, gy = (Y - cMeter.y + 10.0f) / 80.0f;
                    const float glowF = (1.0f - 0.35f * gx * gx - 0.25f * gy * gy) * lit;
                    r3d::Mat face = r3d::srgb (0.95f * lit, 0.92f * lit, 0.82f * lit, 0, 0.22f); face.f0 = 0.03f;
                    face.er = 0.40f * glowF; face.eg = 0.34f * glowF; face.eb = 0.20f * glowF;
                    const float tex = 0.97f + 0.03f * r3d::vnoise (px * 0.3f, py * 0.3f, 21);
                    face.r *= tex; face.g *= tex; face.b *= tex;
                    if (inkB[i] > 0) { r3d::Mat in = r3d::srgb (0.05f, 0.05f, 0.05f, 0, 0.3f); in.er = face.er * 0.08f; in.eg = face.eg * 0.08f; in.eb = face.eb * 0.08f; face = t3p::mixM (face, in, inkB[i]); }
                    if (inkA[i] > 0) { r3d::Mat in = r3d::srgb (0.05f, 0.33f, 0.32f, 0, 0.3f); in.er = face.er * 0.06f; in.eg = face.eg * 0.30f; in.eb = face.eb * 0.30f; face = t3p::mixM (face, in, inkA[i]); }
                    s.m = face; h = -6.0f;
                }
                const float dp = std::hypot (X - cPort.x, Y - cPort.y);
                if (dp < portR - 0.5f) { s.m = r3d::srgb (0.01f, 0.01f, 0.012f, 0, 0.3f); h = -8.0f; }
            }
            if (glassM[i] > 0) { auto gm = r3d::srgb (0.010f, 0.010f, 0.011f, 0, 0.95f); gm.f0 = 0.06f; s.m = t3p::mixM (s.m, gm, glassM[i]); h -= 3.0f * glassM[i]; }
            for (Pt c : { nutWeightHz, nutFocusHz, nutComp, nutAuto }) nutAt (s, h, X, Y, c, k);
            for (Pt c : brassScrews) screwAt (s, h, X, Y, c, 5.0f, k);
            struct Kc { Pt c; float R; };
            for (const Kc& kc : { Kc { cDrive, bodyR }, Kc { cThr, bodyR }, Kc { cBias, sBodyR }, Kc { cWeight, sBodyR }, Kc { cFocus, sBodyR }, Kc { cMakeup, sBodyR },
                                  Kc { cAttack, sBodyR }, Kc { cRelease, sBodyR }, Kc { cRatio, mBodyR }, Kc { cIn, tBodyR }, Kc { cOut, tBodyR }, Kc { cMix, tBodyR } })
                knobShadow (s, X, Y, kc.c, kc.R);
            s.h = h; return s;
        };
        cached = r3d::render (iw, ih, fn);
        return cached;
    }

    // ------------------------------------------------------------------ por dentro: placa verde con las piezas (se calcula al abrir por primera vez)
    juce::Image renderInside()
    {
        static juce::Image cached; AHM_VACIAR_AL_CERRAR (cached);
        if (cached.isValid()) return cached;
        constexpr float k = 1.5f;
        const int iw = (int) ((float) Content::W * k), ih = (int) ((float) Content::H * k);
        const auto floorM = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (panelR, 2.0f); }, 1);
        const auto pcb = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (pcbR, 5.0f); }, 1);
        const auto pcbSh = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (pcbR.translated (3.0f, 6.0f), 5.0f); }, 8);
        const auto tray = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (trayR, 2.5f); }, 1);
        const auto silkT = maskOf (iw, ih, k, [] (Graphics& g)
        {
            // solo la serigrafia de la bandeja (lo de arriba es la placa)
            g.reduceClipRegion (trayR.toNearestInt()); drawSilkFront (g);
        }, 0);
        const auto silkP = maskOf (iw, ih, k, [] (Graphics& g) { drawSilkPcb (g); }, 0);
        const auto traces = maskOf (iw, ih, k, [] (Graphics& g) { drawTraces (g); }, 1);
        const auto glassM = maskOf (iw, ih, k, [] (Graphics& g) { g.fillRoundedRectangle (lcdR, 4.0f); }, 1);
        const auto inkM = t3p::ink();
        const auto chassis = r3d::srgb (0.025f, 0.026f, 0.027f, 0, 0.3f);
        const Pt standoffs[] { { 36, 32 }, { 1364, 32 }, { 36, 288 }, { 1364, 288 } };
        const float cx = (float) iw * 0.5f, cy = (float) ih * 0.5f;
        auto fn = [&] (float rx, float ry)
        {
            const float px = rx + cx, py = ry + cy;
            const int ix = juce::jlimit (0, iw - 1, (int) px), iy = juce::jlimit (0, ih - 1, (int) py);
            const size_t i = (size_t) (iy * iw + ix);
            const float X = px / k, Y = py / k;
            r3d::Sample s; s.m = chassis;
            float h = 0;
            if (floorM[i] > 0)
            {
                // fondo del chasis: chapa galvanizada
                const float sp = r3d::fbm (px * 0.012f, py * 0.012f, 101, 3), fl = r3d::vnoise (px * 0.08f, py * 0.08f, 103);
                r3d::Mat m = r3d::srgb (0.36f + 0.06f * sp, 0.37f + 0.06f * sp, 0.38f + 0.06f * sp, 1, 0.38f + 0.10f * fl);
                s.m = t3p::mixM (s.m, m, floorM[i]);
                h += 2.0f * floorM[i];
                const float sh = pcbSh[i] * (1.0f - pcb[i]);
                s.m.r *= 1.0f - 0.55f * sh; s.m.g *= 1.0f - 0.55f * sh; s.m.b *= 1.0f - 0.55f * sh;
            }
            if (tray[i] > 0) trayShade (s, h, px, py, tray[i]);
            if (silkT[i] > 0) { r3d::Mat crm = r3d::srgb (0.93f, 0.90f, 0.80f, 0, 0.32f); s.m = t3p::mixM (s.m, crm, silkT[i]); h += 0.35f * silkT[i]; }
            if (glassM[i] > 0) { auto gm = r3d::srgb (0.010f, 0.010f, 0.011f, 0, 0.95f); gm.f0 = 0.06f; s.m = t3p::mixM (s.m, gm, glassM[i]); h -= 3.0f * glassM[i]; }
            if (pcb[i] > 0)
            {
                // mascara verde brillante; el cobre debajo se ve mas claro y en relieve
                const float tex = 0.96f + 0.04f * r3d::fbm (px * 0.05f, py * 0.05f, 105, 2);
                r3d::Mat m = r3d::srgb (0.050f * tex, 0.270f * tex, 0.145f * tex, 0, 0.80f); m.f0 = 0.05f;
                if (traces[i] > 0) { m = t3p::mixM (m, r3d::srgb (0.16f, 0.42f, 0.20f, 0, 0.82f), traces[i]); }
                s.m = t3p::mixM (s.m, m, pcb[i]);
                h += 6.0f * pcb[i] + 0.5f * traces[i];
                if (silkP[i] > 0) { s.m = t3p::mixM (s.m, inkM, silkP[i]); h += 0.3f * silkP[i]; }
            }
            for (Pt c : standoffs) screwAt (s, h, X, Y, c, 6.0f, k);
            // piezas
            auto put = [&] (const r3d::Sample& q, float base)
            {
                if (q.m.alpha <= 0) return;
                s.m = t3p::mixM (s.m, q.m, q.m.alpha); h = h * (1.0f - q.m.alpha) + (base + q.h) * q.m.alpha;
            };
            auto shadowNear = [&] (float dx, float dy, float R)
            {
                const float rr = std::sqrt (dx * dx + dy * dy);
                if (rr < R * 1.5f) { const float ao = 1.0f - 0.45f * std::exp (-std::pow ((rr - R) / (0.22f * R), 2.0f)); s.m.r *= ao; s.m.g *= ao; s.m.b *= ao; }
            };
            for (int j = 0; j < 3; ++j)
            {
                { const float dx = X - tubeX[j], dy = Y - partY; if (std::abs (dx) < 50 && std::abs (dy) < 50) { shadowNear (dx - 2.0f, dy - 5.0f, tubeRg * 1.4f); put (tubeTop (dx * k, dy * k, tubeRg * k), 6.0f); } }
                { const float dx = X - coreX[j], dy = Y - partY; if (std::abs (dx) < 52 && std::abs (dy) < 52) { shadowNear (dx - 3.0f, dy - 7.0f, coreHalf * 1.12f); put (transformerCan (dx * k, dy * k, coreHalf * k, j), 6.0f); } }
                { const float dx = X - fetX[j], dy = Y - partY; if (std::abs (dx) < 30 && std::abs (dy) < 40) { shadowNear (dx - 1.0f, dy - 3.0f, fetR); put (to92 (dx * k, dy * k, fetR * k), 6.0f); } }
                { const float dx = X - resX[j], dy = Y - partY; if (std::abs (dx) < 20 && std::abs (dy) < 90) { if (std::abs (dy) < resLen * 0.5f) shadowNear (dx - 2.0f, 0.0f, resRad * 1.2f); put (resistorV (dx * k, dy * k, resLen * k, resRad * k, j), 6.0f); } }
            }
            knobShadow (s, X, Y, cOp, sBodyR);
            for (const auto& kc : { std::pair<Pt, float> { cIn, tBodyR }, std::pair<Pt, float> { cOut, tBodyR }, std::pair<Pt, float> { cMix, tBodyR } }) knobShadow (s, X, Y, kc.first, kc.second);
            s.h = h; return s;
        };
        cached = r3d::render (iw, ih, fn);
        return cached;
    }

    // vidrio redondo (reflejos y canto) por encima de la aguja o de la valvula
    juce::Image renderRoundGlass (float R, int seed)
    {
        constexpr float k = 2.0f;
        const int n = (int) (2.0f * R * k);
        juce::Image img (juce::Image::ARGB, n, n, true);
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x)
            {
                const float X = (float) x / k - R, Y = (float) y / k - R, d = std::sqrt (X * X + Y * Y);
                if (d > R) continue;
                const float u = d / R;
                float a = 0.0f;
                // reflejo grande arriba a la izquierda (franja curva del softbox) y uno chico abajo a la derecha
                const float ang = std::atan2 (Y, X);
                a += 0.16f * r3d::smooth ((u - 0.55f) / 0.12f) * r3d::smooth ((0.92f - u) / 0.05f) * r3d::smooth ((std::cos (ang + 2.3f) - 0.35f) / 0.3f);
                a += 0.07f * r3d::smooth ((u - 0.70f) / 0.10f) * r3d::smooth ((std::cos (ang - 0.75f) - 0.80f) / 0.12f);
                a += 0.035f * (1.0f - r3d::smooth ((X + Y + R * 0.8f) / (R * 1.2f)));
                a += 0.015f * r3d::clamp01 ((r3d::fbm (X * 0.05f, Y * 0.05f, seed, 3) - 0.55f) * 4.0f);
                if (r3d::hash (x / 3, y / 3, seed + 4) > 0.9975f) a += 0.08f * r3d::hash (x, y, seed + 5);
                if (u > 0.97f) a += 0.10f;
                bd.setPixelColour (x, y, Colours::white.withAlpha (juce::jlimit (0.0f, 0.5f, a)));
            }
        return img;
    }

    // ------------------------------------------------------------------ imagenes de piezas (cache)
    std::map<juce::String, juce::Image>& cache() { static std::map<juce::String, juce::Image> c; AHM_VACIAR_AL_CERRAR ([] { c.clear(); }); return c; }
    void knobDims (int kind, float& half, float& R, float& Rc)
    {
        if (kind == 0) { half = knobHalf; R = bodyR; Rc = capR; }
        else if (kind == 1) { half = sKnobHalf; R = sBodyR; Rc = sCapR; }
        else if (kind == 3) { half = mKnobHalf; R = mBodyR; Rc = mCapR; }
        else { half = tKnobHalf; R = tBodyR; Rc = tCapR; }
    }
    const juce::Image& bodyImage (int kind, int px)
    {
        const juce::String key = "k" + juce::String (kind) + "_" + juce::String (px);
        auto& c = cache();
        auto it = c.find (key);
        if (it != c.end()) return it->second;
        float half, R0, Rc0; knobDims (kind, half, R0, Rc0);
        const float sc = (float) px / (2.0f * half), R = R0 * sc, Rc = Rc0 * sc;
        auto img = r3d::render (px, px, [=] (float x, float y)
                                { return t3p::knobBody (x, y, R, Rc, kind == 0 ? 48 : kind == 3 ? 36 : 28, 0.55f * R, -0.05f * R, -0.06f * R, 1, 11 + kind * 3); },
                                { 0.05f * R, 0.11f * R, 0.13f * R, 0.62f, 0.05f * R, 0.5f });
        return c[key] = img;
    }
    const juce::Image& leverImage (bool right, int px)
    {
        const juce::String key = juce::String (right ? "R" : "L") + juce::String (px);
        auto& c = cache();
        auto it = c.find (key);
        if (it != c.end()) return it->second;
        const float sc = (float) px / 56.0f, R = nutR * sc;
        auto img = r3d::render (px, px, [=] (float x, float y) { return t3p::batLever (x, y, R, right ? 1.0f : -1.0f); }, { 0.10f * R * (right ? 1.0f : -1.0f), 0.30f * R, 0.20f * R, 0.55f, 0, 0 });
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
    // luz piloto: lente con brillo propio
    void drawLed (Graphics& g, Pt c, Colour col, float on, float r = ledR)
    {
        if (on > 0.01f)
            for (int i = 4; i >= 1; --i)
            {
                g.setColour (col.withAlpha (0.07f * on * (float) i / 4.0f));
                const float rr = r + 2.0f + 3.5f * (float) (5 - i);
                g.fillEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2);
            }
        const Colour base = col.withMultipliedBrightness (0.20f + 0.80f * on).withMultipliedSaturation (0.85f);
        juce::ColourGradient gr (base.brighter (0.5f * on + 0.15f), c.x - r * 0.35f, c.y - r * 0.4f, base.darker (0.6f), c.x + r * 0.6f, c.y + r * 0.7f, true);
        g.setGradientFill (gr);
        g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
        g.setColour (Colours::white.withAlpha (0.25f + 0.35f * on));
        g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.62f, r * 0.55f, r * 0.38f);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 0.8f);
    }
    // la valvula vista por la ventana: vidrio, placa gris, mica y el filamento que brilla segun DRIVE
    void drawTubeWindow (Graphics& g, float glow, int tube)
    {
        const float cx = cPort.x, cy = cPort.y;
        g.setGradientFill (juce::ColourGradient (Colour (0xff15110d), cx, cy, Colour (0xff050505), cx, cy + portR, true));
        g.fillEllipse (cx - portR, cy - portR, portR * 2, portR * 2);
        // resplandor detras del vidrio
        const Colour fire = Colour (0xffff7a1e);
        g.setGradientFill (juce::ColourGradient (fire.withAlpha (0.38f * glow), cx, cy + 6, fire.withAlpha (0.0f), cx, cy + 6 + 46.0f, true));
        g.fillEllipse (cx - 46, cy - 40, 92, 92);
        // envoltura de vidrio (un poco mas fina la 5751)
        const float gw = tube == 2 ? 30.0f : 32.0f;
        const Rectangle<float> env (cx - gw * 0.5f, cy - 60.0f, gw, 130.0f);
        g.setColour (Colour (0x30d8e0e4)); g.fillRoundedRectangle (env, gw * 0.5f);
        // placa (anodo) gris oscuro con ventanitas por donde se ve el filamento
        const Rectangle<float> plateR (cx - 10.0f, cy - 22.0f, 20.0f, 44.0f);
        g.setColour (Colour (0xff3b3b3d)); g.fillRect (plateR);
        g.setColour (Colour (0xff222224)); g.drawRect (plateR, 1.2f);
        for (int i = 0; i < 3; ++i)
        {
            const Rectangle<float> slot (cx - 2.2f, cy - 16.0f + 12.0f * (float) i, 4.4f, 8.0f);
            g.setColour (fire.interpolatedWith (Colour (0xffffd28a), 0.4f * glow).withAlpha (0.25f + 0.75f * glow));
            g.fillRoundedRectangle (slot, 1.5f);
        }
        // micas y soportes
        g.setColour (Colour (0xffb9b2a2).withAlpha (0.85f));
        g.fillRect (cx - 13.0f, cy - 27.0f, 26.0f, 3.0f); g.fillRect (cx - 13.0f, cy + 24.0f, 26.0f, 3.0f);
        g.setColour (Colour (0xff8d8d90)); g.drawLine (cx - 7.0f, cy - 40.0f, cx - 7.0f, cy + 40.0f, 1.0f); g.drawLine (cx + 7.0f, cy - 40.0f, cx + 7.0f, cy + 40.0f, 1.0f);
        // brillo del filamento abajo (los calentadores se ven en la base)
        g.setGradientFill (juce::ColourGradient (Colour (0xffffb55a).withAlpha (0.75f * glow), cx, cy + 36.0f, Colour (0x00ff6a10), cx, cy + 36.0f + 14.0f, true));
        g.fillEllipse (cx - 14.0f, cy + 26.0f, 28.0f, 20.0f);
        // reflejos del vidrio
        g.setColour (Colours::white.withAlpha (0.20f)); g.fillRoundedRectangle (env.getX() + 4.0f, env.getY() + 14.0f, 3.0f, 70.0f, 1.5f);
        g.setColour (Colours::white.withAlpha (0.08f)); g.fillRoundedRectangle (env.getRight() - 6.0f, env.getY() + 20.0f, 2.0f, 50.0f, 1.0f);
        // getter plateado arriba
        g.setGradientFill (juce::ColourGradient (Colour (0xffc9ccd0).withAlpha (0.8f), cx - 6.0f, cy - 54.0f, Colour (0xff4a4c50).withAlpha (0.8f), cx + 8.0f, cy - 40.0f, false));
        g.fillEllipse (cx - gw * 0.42f, cy - 58.0f, gw * 0.84f, 16.0f);
    }
}

// =====================================================================================================
Look::Look()
{
    setColour (juce::PopupMenu::backgroundColourId, Colour (0xff1a1d1d));
    setColour (juce::PopupMenu::textColourId, Colour (0xffeae6dc));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (0xff1d5553));
    setColour (juce::PopupMenu::headerTextColourId, Colour (0xffb3ada0));
    setColour (juce::TooltipWindow::backgroundColourId, Colour (0xff1a1d1d));
    setColour (juce::TooltipWindow::textColourId, Colour (0xffeae6dc));
}
void Look::drawBubble (Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const Rectangle<float>& body)
{
    g.setColour (Colour (0xf01a1d1d)); g.fillRoundedRectangle (body, 4);
    g.setColour (Colour (0x80eae6dc)); g.drawRoundedRectangle (body.reduced (0.5f), 4, 1.0f);
}

Knob::Knob (APVTS& s, const juce::String& id, int k) : kind (k)
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (A0 * deg + 2 * pi, A1 * deg + 2 * pi, true);
    setMouseDragSensitivity (kind == 0 ? 300 : kind == 3 ? 260 : 200);
    setPopupDisplayEnabled (true, true, nullptr, 900);
    setVelocityBasedMode (false);
    if (auto* p = s.getParameter (id)) setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    att = std::make_unique<APVTS::SliderAttachment> (s, id, *this);
}
float Knob::angleRad() const
{
    const auto rp = getRotaryParameters();
    const float pos = (float) getNormalisableRange().convertTo0to1 (getValue());
    return rp.startAngleRadians + pos * (rp.endAngleRadians - rp.startAngleRadians);
}
bool Knob::hitTest (int x, int y)
{
    float half, R, Rc; knobDims (kind, half, R, Rc);
    const float c = (float) getWidth() * 0.5f, dx = (float) x - c, dy = (float) y - c;
    return dx * dx + dy * dy < (R + 6) * (R + 6);
}
void Knob::paint (Graphics& g)
{
    const float S = (float) getWidth(), half = S * 0.5f;
    float h0, R, Rc; knobDims (kind, h0, R, Rc);
    const float a = angleRad();
    g.setOpacity (1.0f);
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (bodyImage (kind, juce::roundToInt (S * 2.0f)), Rectangle<float> (0, 0, S, S));
    // raya crema sobre el aro moleteado + marca grabada en la tapa
    const Pt top = Pt (half, half) + Pt (-0.05f * R, -0.06f * R);
    const float w = kind == 0 ? 3.2f : kind == 3 ? 2.8f : 2.2f;
    const juce::Line<float> lt (polar (top, Rc + (kind == 0 ? 2.5f : 1.5f), a), polar (top, R - (kind == 0 ? 2.0f : 1.2f), a));
    g.setColour (Colours::black.withAlpha (0.55f)); g.drawLine (lt, w + 1.6f);
    g.setColour (Colour (0xfff1e6c8)); g.drawLine (lt, w);
    const juce::Line<float> lc (polar (top, Rc * 0.30f, a), polar (top, Rc * 0.86f, a));
    g.setColour (Colours::black.withAlpha (0.45f)); g.drawLine (lc, kind == 0 ? 1.6f : 1.1f);
    g.setColour (Colours::white.withAlpha (0.35f)); g.drawLine ({ lc.getStart().translated (0.6f, 0.6f), lc.getEnd().translated (0.6f, 0.6f) }, 0.6f);
}

void Toggle::paint (Graphics& g)
{
    const bool right = isRight != nullptr && isRight();
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (leverImage (right, getWidth() * 2), getLocalBounds().toFloat());
}

void Key::paint (Graphics& g)
{
    const int w = getWidth(), h = getHeight();
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (keyImage (w * 2, h * 2, held), getLocalBounds().toFloat());
    g.setColour (Colour (0xffe2dccd));
    const float cx = (float) w * 0.5f, cy = (float) h * 0.5f + (held ? 1.0f : 0.0f), s = 5.5f;
    if (text != nullptr)
    {
        textAt (g, text(), cx, cy, sans (7.5f, true), 1.0f, 0.12f);
        return;
    }
    Path p;
    if (left) p.addTriangle (cx - s, cy, cx + s * 0.7f, cy - s, cx + s * 0.7f, cy + s);
    else p.addTriangle (cx + s, cy, cx - s * 0.7f, cy - s, cx - s * 0.7f, cy + s);
    g.fillPath (p);
}

// =====================================================================================================
Content::Content (TopTallerProcessor& p)
    : proc (p),
      drive (p.apvts, "drive", 0), bias (p.apvts, "bias", 1), weight (p.apvts, "weight", 1), focus (p.apvts, "focus", 1),
      thr (p.apvts, "threshold", 0), ratio (p.apvts, "ratio", 3), makeup (p.apvts, "makeup", 1), attack (p.apvts, "attack", 1), release (p.apvts, "release", 1),
      input (p.apvts, "input", 2), output (p.apvts, "output", 2), mix (p.apvts, "mix", 2), opLevel (p.apvts, "oplevel", 1)
{
    front = renderFront();
    meterGlass = renderRoundGlass (meterR, 141);
    portGlass = renderRoundGlass (portR, 151);
    vblank = std::make_unique<juce::VBlankAttachment> (this, [this] { animate(); });
    for (juce::Component* c : std::initializer_list<juce::Component*> { &drive, &bias, &weight, &focus, &thr, &ratio, &makeup, &attack, &release, &input, &output, &mix, &opLevel,
                                                                          &weightHz, &focusHz, &compSw, &autoSw, &prevKey, &nextKey, &viewKey })
        addChildComponent (c);
    for (auto& pt : parts) addChildComponent (pt);
    auto lever = [this] (Toggle& t, const char* id)
    {
        t.isRight = [this, id] { return param (proc, id) > 0.5f; };
        t.onClick = [this, id] { setParam (proc, id, param (proc, id) > 0.5f ? 0.0f : 1.0f); repaint(); };
    };
    lever (weightHz, "weight_hz"); lever (focusHz, "focus_hz"); lever (compSw, "comp"); lever (autoSw, "auto");
    prevKey.left = true; nextKey.left = false;
    prevKey.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n); repaint(); };
    nextKey.onClick = [this] { const int n = proc.getNumPrograms(); proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % n); repaint(); };
    viewKey.text = [this] { return inside ? juce::String ("CERRAR TAPA") : juce::String ("ABRIR TAPA"); };
    viewKey.onClick = [this] { setInside (! inside); };
    const char* tips[4][3] {
        { "12AX7: alta ganancia, completa y con brillo (la de siempre)", "ECC83: la europea; un poco más de 2do armónico y la punta más suave", "5751: 3 dB menos de ganancia; más limpia, más aire y más margen" },
        { "NÍQUEL: lineal y rápido; graves apretados, casi no se satura", "ACERO: el del medio; un poco más de graves y de saturación", "HIERRO: gordo; los graves se saturan antes y la punta se redondea" },
        { "SUAVE: rodilla ancha y ataque más lento; casi no ensucia", "CLÁSICO: el FET de siempre", "DURO: rodilla cerrada, ataque más rápido y más distorsión al comprimir" },
        { "PELÍCULA METÁLICA: limpia y exacta", "PELÍCULA DE CARBÓN: un poco de calor y suelta un 8% más lento", "CARBÓN COMPRIMIDO: el más cálido, la punta más suave y suelta un 20% más lento" } };
    for (int b = 0; b < 4; ++b)
        for (int i = 0; i < 3; ++i)
        {
            auto& pt = parts[(size_t) (b * 3 + i)];
            pt.setTooltip (U (tips[b][i]));
            pt.setMouseCursor (juce::MouseCursor::PointingHandCursor);
            pt.onClick = [this, b, i] { setParam (proc, bayParam (b), (float) i); repaint(); };
            pt.onHover = [this] { repaint (pcbR.toNearestInt()); };
        }
    drive.setTooltip (U ("DRIVE: 10 pasos, de limpio (1) a saturado (10). El volumen a nivel normal queda igual: cambia el color"));
    bias.setTooltip (U ("BIAS: punto de trabajo de la válvula. FRÍO = más limpia y más graves / CALIENTE = más 2do armónico y la punta muerde"));
    weight.setTooltip (U ("PESO: graves (estante) en 63 o 171 Hz, de -9 a +9 dB"));
    focus.setTooltip (U ("FOCO: presencia (campana) en 1.6 o 2.4 kHz, de -9 a +9 dB"));
    weightHz.setTooltip (U ("Frecuencia de PESO: 63 Hz (izquierda) o 171 Hz (derecha)"));
    focusHz.setTooltip (U ("Frecuencia de FOCO: 1.6 kHz (izquierda) o 2.4 kHz (derecha)"));
    thr.setTooltip (U ("UMBRAL: desde dónde empieza a comprimir el FET (-40 a 0 dB)"));
    ratio.setTooltip (U ("RELACIÓN: de 2:1 (suave) a 50:1 (aplasta)"));
    attack.setTooltip (U ("ATAQUE: 0.1 ms (agarra todo) a 200 ms (deja pasar el golpe)"));
    release.setTooltip (U ("SOLTADO: 8 ms a 1.2 s. Suelta más rápido después de un golpe suelto y más lento si viene comprimiendo"));
    makeup.setTooltip (U ("GANANCIA: sube el volumen después del compresor (se suma a la AUTO)"));
    compSw.setTooltip (U ("COMPRESOR: a la izquierda se apaga el FET; la válvula, el trafo y el EQ siguen sonando"));
    autoSw.setTooltip (U ("AUTO: recupera solo el volumen que quita el compresor"));
    input.setTooltip (U ("ENTRADA: cuánta señal entra a la válvula y al compresor"));
    output.setTooltip (U ("SALIDA: volumen final"));
    mix.setTooltip (U ("MEZCLA: seco / procesado (compresión en paralelo, sin desfase)"));
    opLevel.setTooltip (U ("NIVEL DE OPERACIÓN: empuja la válvula y el trafo más fuerte (más color) y después devuelve el volumen"));
    prevKey.setTooltip (U ("Preset anterior")); nextKey.setTooltip (U ("Preset siguiente"));
    viewKey.setTooltip (U ("Ver la placa por dentro y cambiar las piezas"));
    compLamp = proc.compOn() ? 1.0f : 0.0f;
    glow = proc.glow.load();
    lastT = juce::Time::getMillisecondCounterHiRes();
    setInside (proc.insideView.load());
    fade = inside ? 1.0f : 0.0f;
}

void Content::setInside (bool in)
{
    inside = in;
    proc.insideView.store (in);
    if (inside && ! insideImg.isValid()) insideImg = renderInside();
    for (juce::Component* c : std::initializer_list<juce::Component*> { &drive, &bias, &weight, &focus, &thr, &ratio, &makeup, &attack, &release, &weightHz, &focusHz, &compSw, &autoSw })
        c->setVisible (! inside);
    opLevel.setVisible (inside);
    for (auto& pt : parts) pt.setVisible (inside);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &input, &output, &mix, &prevKey, &nextKey, &viewKey }) c->setVisible (true);
    viewKey.repaint();
    repaint();
}

void Content::resized()
{
    auto place = [] (juce::Component& c, Pt ctr, float hb) { c.setBounds (juce::roundToInt (ctr.x - hb), juce::roundToInt (ctr.y - hb), juce::roundToInt (hb * 2), juce::roundToInt (hb * 2)); };
    place (drive, cDrive, knobHalf); place (thr, cThr, knobHalf);
    place (bias, cBias, sKnobHalf); place (weight, cWeight, sKnobHalf); place (focus, cFocus, sKnobHalf);
    place (makeup, cMakeup, sKnobHalf); place (attack, cAttack, sKnobHalf); place (release, cRelease, sKnobHalf);
    place (ratio, cRatio, mKnobHalf);
    place (input, cIn, tKnobHalf); place (output, cOut, tKnobHalf); place (mix, cMix, tKnobHalf);
    place (opLevel, cOp, sKnobHalf);
    place (weightHz, nutWeightHz, 28); place (focusHz, nutFocusHz, 28); place (compSw, nutComp, 28); place (autoSw, nutAuto, 28);
    prevKey.setBounds (keyPrevR.toNearestInt()); nextKey.setBounds (keyNextR.toNearestInt()); viewKey.setBounds (viewKeyR.toNearestInt());
    for (int b = 0; b < 4; ++b)
        for (int i = 0; i < 3; ++i)
        {
            const float x = slotX (b, i), half = b == 0 ? 44.0f : b == 1 ? 48.0f : 32.0f;
            parts[(size_t) (b * 3 + i)].setBounds (juce::roundToInt (x - half), 62, juce::roundToInt (half * 2), 192);
        }
}

void Content::paint (Graphics& g)
{
    g.fillAll (Colour (0xff0b0c0c));
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    const Rectangle<float> all (0, 0, (float) W, (float) H);
    if (fade < 0.999f || ! insideImg.isValid()) g.drawImage (front, all);
    if (fade > 0.001f && insideImg.isValid()) { g.setOpacity (fade); g.drawImage (insideImg, all); g.setOpacity (1.0f); }
    if (fade < 0.5f) paintFront (g); else paintInside (g);
    g.setColour (Colour (0xffffb05a).withAlpha (0.85f));
    g.setFont (sans (9.5f, true));
    g.drawFittedText (proc.getProgramName (proc.getCurrentProgram()), lcdR.reduced (8, 5).toNearestInt(), juce::Justification::centred, 2, 0.9f);
}

void Content::paintFront (Graphics& g)
{
    {
        // ventana de la valvula
        Graphics::ScopedSaveState ss (g);
        Path c; c.addEllipse (cPort.x - portR, cPort.y - portR, portR * 2, portR * 2);
        g.reduceClipRegion (c);
        drawTubeWindow (g, glow, (int) std::lround (param (proc, "tube")));
        g.setColour (Colours::black.withAlpha (0.35f)); g.drawEllipse (cPort.x - portR + 1, cPort.y - portR + 1, portR * 2 - 2, portR * 2 - 2, 3.0f);
        g.drawImage (portGlass, Rectangle<float> (cPort.x - portR, cPort.y - portR, portR * 2, portR * 2));
    }
    {
        // medidor redondo
        Graphics::ScopedSaveState ss (g);
        Path c; c.addEllipse (cMeter.x - meterR, cMeter.y - meterR, meterR * 2, meterR * 2);
        g.reduceClipRegion (c);
        if (compLamp < 0.999f) { g.setColour (Colour (0xff0c0a06).withAlpha (0.55f * (1.0f - compLamp))); g.fillEllipse (cMeter.x - meterR, cMeter.y - meterR, meterR * 2, meterR * 2); }
        const float a = (-swing + 2.0f * swing * needle) * deg;
        const Pt tip = polar (pivot, arcR + 12.0f, a), base = polar (pivot, -14.0f, a);
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (Colour (0xff2a2416).withAlpha (0.035f * (float) i));
            g.drawLine ({ base.translated (2.0f, 3.5f), tip.translated (2.0f, 3.5f) }, 0.5f + 1.0f * (float) i);
        }
        Path nd;
        const Pt n (std::cos (a), std::sin (a));
        nd.startNewSubPath (base + n * 1.3f); nd.lineTo (tip + n * 0.4f); nd.lineTo (tip - n * 0.4f); nd.lineTo (base - n * 1.3f); nd.closeSubPath();
        g.setColour (Colour (0xff101010)); g.fillPath (nd);
        // tapa del eje
        g.setGradientFill (juce::ColourGradient (Colour (0xff4a4a4c), pivot.x - 3, pivot.y - 4, Colour (0xff0a0a0a), pivot.x + 4, pivot.y + 5, true));
        g.fillEllipse (pivot.x - 8, pivot.y - 8, 16, 16);
        g.setColour (Colours::white.withAlpha (0.18f)); g.fillEllipse (pivot.x - 5, pivot.y - 6, 5, 3.5f);
        g.setColour (Colours::black.withAlpha (0.25f)); g.drawEllipse (cMeter.x - meterR + 1.5f, cMeter.y - meterR + 1.5f, meterR * 2 - 3, meterR * 2 - 3, 3.0f);
        g.drawImage (meterGlass, Rectangle<float> (cMeter.x - meterR, cMeter.y - meterR, meterR * 2, meterR * 2));
    }
    drawLed (g, ledComp, Colour (0xff4be0b0), compLamp);
}

void Content::paintInside (Graphics& g)
{
    for (int b = 0; b < 4; ++b)
    {
        const int sel = juce::jlimit (0, 2, (int) std::lround (param (proc, bayParam (b))));
        for (int i = 0; i < 3; ++i)
        {
            const float x = slotX (b, i);
            const bool on = i == sel;
            const auto& pt = parts[(size_t) (b * 3 + i)];
            const Rectangle<float> box = pt.getBounds().toFloat().withTrimmedBottom (48.0f).reduced (2.0f, 0.0f);
            if (b == 0 && on)
            {
                // la valvula puesta brilla por dentro
                const Colour fire = Colour (0xffff7a1e);
                g.setGradientFill (juce::ColourGradient (fire.withAlpha (0.45f * glow), x, partY, fire.withAlpha (0.0f), x, partY + tubeRg * 1.9f, true));
                g.fillEllipse (x - tubeRg * 1.9f, partY - tubeRg * 1.9f, tubeRg * 3.8f, tubeRg * 3.8f);
            }
            if (on) { g.setColour (Colour (0xffeaf2e4).withAlpha (0.85f)); g.drawRoundedRectangle (box, 7.0f, 1.8f); }
            else if (pt.hover) { g.setColour (Colour (0xffeaf2e4).withAlpha (0.35f)); g.drawRoundedRectangle (box, 7.0f, 1.2f); }
            else { g.setColour (Colours::black.withAlpha (0.18f)); g.fillRoundedRectangle (box, 7.0f); }
            drawLed (g, { x, ledY }, Colour (0xff5dff7a), on ? 1.0f : 0.0f, 5.5f);
        }
    }
}

void Content::mouseUp (const juce::MouseEvent& e)
{
    if (lcdR.contains (e.position)) presetMenu();
    else if (! inside && e.position.getDistanceFrom (cPort) < portBez) setInside (true);
}
void Content::presetMenu()
{
    juce::PopupMenu m; m.addSectionHeader ("PRESETS");
    for (int i = 0; i < proc.getNumPrograms(); ++i) m.addItem (i + 1, proc.getProgramName (i), true, i == proc.getCurrentProgram());
    juce::Component::SafePointer<Content> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (lcdR.toNearestInt())), [sp] (int r) { if (sp != nullptr && r > 0) { sp->proc.setCurrentProgram (r - 1); sp->repaint(); } });
}

void Content::tick()
{
    animate();
    int bits = proc.getCurrentProgram();
    for (const char* id : { "weight_hz", "focus_hz", "comp", "auto", "tube", "core", "fet", "res" }) bits = bits * 4 + juce::jlimit (0, 3, (int) std::lround (param (proc, id)));
    if (bits != lastBits) { lastBits = bits; repaint(); }
    if (proc.insideView.load() != inside) setInside (proc.insideView.load());
}
void Content::animate()
{
    // aguja de bobina movil (2do orden) integrada con el tiempo real entre cuadros
    const double now = juce::Time::getMillisecondCounterHiRes();
    float dt = (float) juce::jlimit (0.0, 0.1, (now - lastT) * 0.001);
    lastT = now;
    if (dt <= 0.0002f) return;
    const float fadePrev = fade, lampPrev = compLamp, glowPrev = glow;
    fade += ((inside ? 1.0f : 0.0f) - fade) * (1.0f - std::exp (-dt / 0.06f));
    if (std::abs (fade - (inside ? 1.0f : 0.0f)) < 0.004f) fade = inside ? 1.0f : 0.0f;
    compLamp += ((proc.compOn() ? 1.0f : 0.0f) - compLamp) * (1.0f - std::exp (-dt / 0.10f));
    glow += (proc.glow.load() - glow) * (1.0f - std::exp (-dt / 0.12f));
    float tgt = grPos (proc.grDb.load());
    tgtSm += (tgt - tgtSm) * (1.0f - std::exp (-dt / 0.006f));
    tgt = tgtSm;
    const float prev = needle;
    const int sub = juce::jlimit (2, 16, (int) std::ceil (dt / 0.002f));
    for (int i = 0; i < sub; ++i)
    {
        const float h = dt / (float) sub, wn = 20.0f, z = 0.72f;
        const float acc = wn * wn * (tgt - needle) - 2.0f * z * wn * needleVel;
        needleVel += acc * h; needle += needleVel * h;
        if (needle < -0.04f) { needle = -0.04f; needleVel = 0; }
        if (needle > 1.04f) { needle = 1.04f; needleVel = 0; }
    }
    if (std::abs (fade - fadePrev) > 0.0005f) { repaint(); return; }
    if (! inside)
    {
        if (std::abs (prev - needle) > 0.0002f || std::abs (compLamp - lampPrev) > 0.001f) repaint (Rectangle<float> (cMeter.x - meterR, cMeter.y - meterR, meterR * 2, meterR * 2).toNearestInt().expanded (2));
        if (std::abs (compLamp - lampPrev) > 0.002f) repaint (Rectangle<float> (ledComp.x - 30, ledComp.y - 30, 60, 60).toNearestInt());
        if (std::abs (glow - glowPrev) > 0.004f) repaint (Rectangle<float> (cPort.x - portR, cPort.y - portR, portR * 2, portR * 2).toNearestInt().expanded (2));
    }
    else if (std::abs (glow - glowPrev) > 0.004f)
        repaint (Rectangle<float> (tubeX[0] - 60.0f, partY - 60.0f, tubeX[2] - tubeX[0] + 120.0f, 120.0f).toNearestInt());
}

TopTallerEditor::TopTallerEditor (TopTallerProcessor& p) : AudioProcessorEditor (p), content (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (content);
    content.setBounds (0, 0, W, H);
    setResizable (true, true);
    setResizeLimits (700, 210, W, H);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    setSize (1120, 336);
    startTimerHz (60);
}
TopTallerEditor::~TopTallerEditor() { setLookAndFeel (nullptr); }
void TopTallerEditor::resized() { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); }
