// Pruebas de Top Note Editor 2: escuchar y separar notas, transparencia, tono, escala, tiempo, timbre, volumen, consonantes,
// transferir por partes, estereo, otra frecuencia de muestreo, guardar y abrir (tambien proyectos de la version 1), exportar y la ventana.
//   TopNoteEditorTest                         todas las pruebas
//   TopNoteEditorTest --snapshot salida.png voz.wav ancho alto escala modo ...
//   TopNoteEditorTest --rapidez voz.wav       cuanto cuesta dibujar
#include "TopNoteEditorProcessor.h"
#include "TopNoteEditorEditor.h"
#include <cstdio>
#include <thread>

static int fails = 0, total = 0;
static void check (const char* n, bool ok, const juce::String& info = {})
{
    ++total;
    if (! ok) ++fails;
    std::printf ("%-58s %-5s %s\n", n, ok ? "OK" : "FALLO", info.toRawUTF8());
    std::fflush (stdout);
}
static const double SR = 48000.0;
using Buf = std::vector<float>;

struct Seg
{
    double midi, secs, amp, vib;
    bool consonant;
};
// voz de mentira: pulsos con dos resonancias, consonantes de ruido
static Buf voice (const std::vector<Seg>& segs, double sr = SR)
{
    Buf out;
    double ph = 0;
    juce::Random r (3);
    double z[4]{};
    for (const auto& s : segs)
    {
        const int len = (int) (sr * s.secs);
        for (int j = 0; j < len; ++j)
        {
            const double t = j / sr;
            double v = 0;
            if (s.consonant)
                v = (r.nextFloat() * 2 - 1) * 0.15 * s.amp;
            else if (s.amp > 0)
            {
                const double m = s.midi + s.vib * std::sin (6.2831853 * 5.5 * t) * std::min (1.0, t * 4), f = 440.0 * std::pow (2.0, (m - 69) / 12.0);
                ph += f / sr;
                for (int h = 1; h * f < 6000; ++h)
                {
                    const double w = h * f,
                                 a = 1.0 / h *
                                     (1 + 2.2 * std::exp (-std::pow ((w - 700) / 160, 2)) + 3.0 * std::exp (-std::pow ((w - 1700) / 260, 2)));
                    v += a * std::sin (6.2831853 * h * ph);
                }
                v *= s.amp *
                     std::min (1.0,
                               std::min (t * 40, (s.secs - t) * 40 +
                                                     (&s + 1 < segs.data() + segs.size() && (&s + 1)->amp > 0 && ! (&s + 1)->consonant ? 1.0 : 0.0)));
            }
            out.push_back ((float) v);
        }
    }
    juce::ignoreUnused (z);
    return out;
}
static std::vector<int> sung (const TopNoteEditorProcessor& p)
{
    std::vector<int> v;
    for (int i = 0; i < (int) p.notes().size(); ++i)
        if (p.notes()[(size_t) i].pitched) v.push_back (i);
    return v;
}
static float pitchOf (const Buf& x, double t0, double t1, float* spread = nullptr, double sr = SR)
{
    const auto c = ned::analyse (x.data(), (int) x.size(), sr);
    Buf v;
    for (int f = (int) (t0 * sr / c.hop); f < (int) (t1 * sr / c.hop) && f < c.frames(); ++f)
        if (c.midi[(size_t) f] > 0) v.push_back (c.midi[(size_t) f]);
    if (v.empty()) return 0;
    double s = 0;
    for (float m : v) s += m;
    s /= (double) v.size();
    if (spread)
    {
        double q = 0;
        for (float m : v) q += (m - s) * (m - s);
        *spread = (float) std::sqrt (q / (double) v.size());
    }
    std::sort (v.begin(), v.end());
    return v[v.size() / 2];
}
static float rmsDb (const Buf& x, double t0, double t1, double sr = SR)
{
    double e = 0;
    int n = 0;
    for (int i = juce::jmax (0, (int) (t0 * sr)); i < (int) (t1 * sr) && i < (int) x.size(); ++i)
    {
        e += (double) x[(size_t) i] * x[(size_t) i];
        ++n;
    }
    return n > 0 ? (float) (10 * std::log10 (e / n + 1e-12)) : -120.0f;
}
static float centroid (const Buf& x, double t0, double t1, double f0)
{
    double num = 0, den = 0;
    const int a = (int) (t0 * SR), b = (int) (t1 * SR);
    for (double hz = f0; hz < 6000; hz += f0)
    {
        double re = 0, im = 0;
        for (int i = a; i < b; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos (6.2831853 * (i - a) / (b - a));
            re += x[(size_t) i] * w * std::cos (6.2831853 * hz * i / SR);
            im += x[(size_t) i] * w * std::sin (6.2831853 * hz * i / SR);
        }
        const double m = std::sqrt (re * re + im * im);
        num += m * hz;
        den += m;
    }
    return (float) (num / (den + 1e-12));
}
static float harsh (const Buf& x, double t0, double t1)
{
    float mx = 0;
    for (int i = juce::jmax (2, (int) (t0 * SR)); i < (int) (t1 * SR) && i < (int) x.size(); ++i)
        mx = std::max (mx, std::abs (x[(size_t) i] - 2 * x[(size_t) i - 1] + x[(size_t) i - 2]));
    return mx;
}
static float maxDiff (const Buf& a, const Buf& b, int from, int to, int shift = 0)
{
    float e = 0;
    for (int i = from; i < to; ++i)
        if (i >= 0 && i < (int) a.size() && i + shift >= 0 && i + shift < (int) b.size())
            e = std::max (e, std::abs (a[(size_t) i] - b[(size_t) (i + shift)]));
    return e;
}
static bool sane (const Buf& x)
{
    for (float v : x)
        if (! (std::abs (v) < 8)) return false;
    return true;
}

struct FakeHead : juce::AudioPlayHead
{
    juce::int64 pos = 0;
    bool playing = true;
    double bpm = 120.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setTimeInSamples (pos);
        i.setIsPlaying (playing);
        i.setBpm (bpm);
        i.setTimeSignature (TimeSignature{ 4, 4 });
        return i;
    }
};
// reproduce como un DAW: entra 'in' (o silencio) y devuelve lo que sale
static Buf run (TopNoteEditorProcessor& p, FakeHead& h, int samples, const Buf* in = nullptr, const Buf* inR = nullptr, Buf* outR = nullptr,
                int block = 512)
{
    Buf out;
    juce::AudioBuffer<float> b (2, block);
    p.setPlayHead (&h);
    for (int n = 0; n + block <= samples; n += block)
    {
        b.clear();
        if (in != nullptr)
            for (int i = 0; i < block && n + i < (int) in->size(); ++i)
            {
                b.setSample (0, i, (*in)[(size_t) (n + i)]);
                b.setSample (1, i, (inR != nullptr ? *inR : *in)[(size_t) (n + i)]);
            }
        juce::MidiBuffer m;
        p.processBlock (b, m);
        for (int i = 0; i < block; ++i)
        {
            out.push_back (b.getSample (0, i));
            if (outR != nullptr) outR->push_back (b.getSample (1, i));
        }
        if (h.playing) h.pos += block;
    }
    p.setPlayHead (nullptr);
    return out;
}

static bool snapshot (juce::Component& c, const juce::String& path, float scale)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (path));
    f.deleteFile();
    juce::FileOutputStream os (f);
    return juce::PNGImageFormat().writeImageToStream (img, os);
}

static juce::MouseEvent mouse (juce::Component& c, juce::Point<float> p, juce::Point<float> down,
                               juce::ModifierKeys m = juce::ModifierKeys::leftButtonModifier, int clicks = 1, bool dragged = false)
{
    const auto t = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(),
             p,
             m,
             juce::MouseInputSource::defaultPressure,
             0,
             0,
             0,
             0,
             &c,
             &c,
             t,
             down,
             t,
             clicks,
             dragged };
}
// mover el raton como una persona: pulsar, arrastrar por pasos y soltar
static void dragOn (tne::NoteView& v, juce::Point<float> a, juce::Point<float> b, int extra = 0)
{
    const juce::ModifierKeys m (juce::ModifierKeys::leftButtonModifier | extra);
    v.mouseMove (mouse (v, a, a, {}));
    v.mouseDown (mouse (v, a, a, m));
    for (int i = 1; i <= 12; ++i)
    {
        v.mouseDrag (mouse (v, a + (b - a) * ((float) i / 12.0f), a, m, 1, true));
        juce::Thread::sleep (2);
    }
    v.mouseUp (mouse (v, b, a, m, 1, true));
}

static const std::vector<Seg> take{ { 0, 0.15, 0, 0, false }, { 57.0, 0.6, 0.15, 0.0, false }, { 60.3, 0.6, 0.15, 0.35, false },
                                    { 0, 0.15, 0, 0, false }, { 0, 0.06, 1.0, 0, true },       { 64.0, 0.6, 0.06, 0.0, false },
                                    { 0, 0.4, 0, 0, false } };
// tiempos: A3 0.15-0.75, C4+30 0.75-1.35, "s" 1.50-1.56, E4 1.56-2.16, fin 2.56

static void setScale (TopNoteEditorProcessor& p, int key, int scale)
{
    for (auto q : { std::pair<const char*, int>{ "key", key }, { "scale", scale } })
    {
        auto* a = p.apvts.getParameter (q.first);
        a->setValueNotifyingHost (a->convertTo0to1 ((float) q.second));
    }
    p.refreshScale();
}

static int tests()
{
    const auto src = voice (take);
    const int N = (int) src.size();
    TopNoteEditorProcessor p;
    p.prepareToPlay (SR, 512);
    p.loadBuffer (src, SR, 0, "Voz de prueba");
    check ("Termina de escuchar", p.waitUntilIdle (20000));
    auto pn = sung (p);
    juce::String cs;
    for (int i : pn) cs << juce::String (p.notes()[(size_t) i].center, 2) << " ";
    check ("Encuentra las 3 notas", pn.size() == 3, cs);
    if (pn.size() != 3) return 1;
    const int A = pn[0], B = pn[1], C = pn[2];
    const int H = p.getCurve()->hop;
    auto now = [&]
    {
        p.waitUntilIdle (20000);
        return p.renderNow()[0];
    };
    {
        const auto& n = p.notes();
        check ("Centros exactos (57, 60.3, 64)",
               std::abs (n[(size_t) A].center - 57) < 0.02f && std::abs (n[(size_t) B].center - 60.3f) < 0.08f &&
                   std::abs (n[(size_t) C].center - 64) < 0.02f,
               cs);
        const double cut = n[(size_t) B].s0 (H) / SR, con = n[(size_t) C].fc * H / SR, ini = n[(size_t) C].s0 (H) / SR;
        check ("Corta donde cambia la nota (0.750 s)", std::abs (cut - 0.75) < 0.012, juce::String (cut, 3));
        check ("La consonante va pegada a su nota", std::abs (con - 1.50) < 0.02 && std::abs (ini - 1.56) < 0.02,
               juce::String (con, 3) + " a " + juce::String (ini, 3));
        check ("Las dos primeras estan ligadas", ned::linked (n[(size_t) A], n[(size_t) B]) && ! ned::linked (n[(size_t) B], n[(size_t) C]));
    }
    setScale (p, 0, 0);
    check ("Sin tocar nada sale identica, muestra a muestra", now() == src);

    // ---- tono ----
    p.beginEdit();
    p.notes()[(size_t) A].shift = 2;
    p.notes()[(size_t) A].hand = true;
    p.notesChanged();
    {
        const auto o = now();
        check ("A3 +2 = B3", std::abs (pitchOf (o, .25, .65) - 59) < 0.03f, juce::String (pitchOf (o, .25, .65), 3));
        check ("La vecina ligada no cambia de nota", std::abs (pitchOf (o, .95, 1.25) - pitchOf (src, .95, 1.25)) < 0.05f,
               juce::String (pitchOf (o, .95, 1.25), 3));
        check ("La otra frase queda identica", maxDiff (o, src, (int) (1.48 * SR), N) == 0.0f);
        check ("El paso entre notas no hace clic", harsh (o, .70, .80) < std::max (harsh (src, .70, .80), harsh (src, .3, .6)) * 1.5f,
               juce::String (harsh (o, .70, .80) / std::max (harsh (src, .70, .80), harsh (src, .3, .6)), 2) + " veces la voz");
        float lo = 99, hi = -99;
        for (double t = .3; t < .6; t += .01)
        {
            const float r = rmsDb (o, t, t + .02);
            lo = std::min (lo, r);
            hi = std::max (hi, r);
        }
        check ("Volumen parejo dentro de la nota movida", hi - lo < 0.7f, juce::String (hi - lo, 2) + " dB");
        check ("Mismo volumen que antes", std::abs (rmsDb (o, .3, .6) - rmsDb (src, .3, .6)) < 0.4f,
               juce::String (rmsDb (o, .3, .6) - rmsDb (src, .3, .6), 2) + " dB");
        check ("Mismo largo", o.size() == src.size());
    }
    p.undo();
    check ("Deshacer", p.notes()[(size_t) A].shift == 0 && p.canRedo() && now() == src);
    p.redo();
    check ("Rehacer", p.notes()[(size_t) A].shift == 2.0f);
    p.undo();
    for (float st : { -12.0f, -5.0f, 5.0f, 12.0f })
    {
        p.beginEdit();
        p.notes()[(size_t) C].shift = st;
        p.notes()[(size_t) C].hand = true;
        p.notesChanged();
        const auto o = now();
        const float m = pitchOf (o, 1.7, 2.05);
        check (("E4 " + juce::String (st, 0) + " semitonos").toRawUTF8(), std::abs (m - 64 - st) < 0.04f && sane (o), juce::String (m, 3));
        p.undo();
    }

    // ---- afinacion automatica y escala ----
    {
        p.tuneNotes ({}, 1, -1, -1, -1);
        const auto o = now();
        check ("Afinacion 100 %: C4 +30 cents cae en C4", std::abs (pitchOf (o, .9, 1.3) - 60) < 0.04f, juce::String (pitchOf (o, .9, 1.3), 3));
        setScale (p, 2, 1);
        check ("Al cambiar la escala se recoloca sola (Re mayor: C#4)", std::abs (p.shown()[(size_t) B].target() - 61) < 0.01f,
               juce::String (p.shown()[(size_t) B].target(), 2));
        const auto o2 = now();
        check ("  y asi suena", std::abs (pitchOf (o2, .9, 1.3) - 61) < 0.05f, juce::String (pitchOf (o2, .9, 1.3), 3));
        setScale (p, 0, 0);
        p.undo();
    }
    {
        p.beginEdit();
        p.notes()[(size_t) A].shift = 3;
        p.notes()[(size_t) A].hand = true;
        p.notesChanged();
        p.tuneNotes ({}, 1, -1, -1, -1);
        check ("Lo movido a mano no lo pisa el ajuste general",
               p.shown()[(size_t) A].shift == 3.0f && std::abs (p.shown()[(size_t) B].target() - 60) < 0.01f);
        p.undo();
        p.undo();
    }
    {
        float s0 = 0, s1 = 0;
        pitchOf (src, .9, 1.3, &s0);
        p.tuneNotes ({ B }, 1, 0, 0, 0);
        const auto o = now();
        pitchOf (o, .9, 1.3, &s1);
        check ("Vibrato y deriva a 0 %: nota recta", s1 < 0.02f && s0 > 0.15f, juce::String (s0, 3) + " a " + juce::String (s1, 3) + " semitonos");
        p.undo();
    }
    {
        p.tuneNotes ({}, 1, 0, 0, 0);
        const auto o = now();
        const auto c = ned::analyse (o.data(), (int) o.size(), SR);
        int mid = 0;
        for (int f = (int) (.70 * SR / c.hop); f < (int) (.80 * SR / c.hop); ++f)
        {
            const float m = c.midi[(size_t) f];
            if (m > 0 && std::abs (m - 57) > .25f && std::abs (m - 60) > .25f) ++mid;
        }
        check ("Robot: salta de nota sin pasear", mid <= 4, juce::String (mid * 5) + " ms entre notas");
        p.undo();
    }

    // ---- tiempo ----
    {
        const auto base = p.notes();
        const double t0 = base[(size_t) C].t0;
        p.beginEdit();
        p.replaceNotes (ned::Timeline::move (base, { C }, .1 * SR, *p.getCurve()));
        const auto o = now();
        check ("Mover una nota 100 ms",
               std::abs (p.notes()[(size_t) C].t0 - t0 - .1 * SR) < 2 && std::abs (pitchOf (o, 1.8, 2.15) - 64) < 0.03f &&
                   rmsDb (o, 1.60, 1.64) > -40,
               juce::String (rmsDb (o, 1.60, 1.64), 1) + " dB donde ahora esta la consonante");
        const int sh = (int) (.1 * SR);
        check ("La consonante viaja entera con su nota", maxDiff (src, o, (int) (1.515 * SR), (int) (1.555 * SR), sh) < 1e-4f,
               juce::String (maxDiff (src, o, (int) (1.515 * SR), (int) (1.555 * SR), sh), 6));
        check ("Lo de antes no cambia", maxDiff (src, o, 0, (int) (1.33 * SR)) == 0.0f);
        p.undo();
        p.beginEdit();
        p.replaceNotes (ned::Timeline::move (base, { B }, .08 * SR, *p.getCurve()));
        const auto& v = p.notes();
        check ("Mover una nota ligada estira a su vecina",
               std::abs (v[(size_t) A].t1 - v[(size_t) B].t0) < 1 && std::abs (v[(size_t) A].t0 - base[(size_t) A].t0) < 1);
        const auto o2 = now();
        check ("  sin huecos ni clics en la union",
               rmsDb (o2, .81, .85) > rmsDb (src, .73, .77) - 1.5f && harsh (o2, .75, .90) < harsh (src, .2, 1.3) * 1.5f,
               juce::String (rmsDb (o2, .81, .85) - rmsDb (src, .73, .77), 2) + " dB");
        p.undo();
        p.beginEdit();
        p.replaceNotes (ned::Timeline::edge (base, C, true, base[(size_t) C].t0 + 1.5 * (base[(size_t) C].t1 - base[(size_t) C].t0), *p.getCurve()));
        const auto o3 = now();
        const double e = p.notes()[(size_t) C].t1 / SR;
        check ("Alargar 1.5 veces: misma nota y sin cortes",
               std::abs (pitchOf (o3, 1.8, e - .05) - 64) < 0.03f && rmsDb (o3, e - .12, e - .05) > rmsDb (src, 1.8, 2.0) - 2,
               juce::String (pitchOf (o3, 1.8, e - .05), 3));
        check ("  y el ataque queda como fue cantado", maxDiff (src, o3, (int) (1.515 * SR), (int) (1.575 * SR)) < 6e-3f,
               juce::String (maxDiff (src, o3, (int) (1.515 * SR), (int) (1.575 * SR)), 5));
        p.undo();
        p.beginEdit();
        p.replaceNotes (ned::Timeline::move (base, { A, B, C }, -3 * SR, *p.getCurve()));
        bool ord = p.notes()[0].t0 >= 0;
        for (size_t i = 1; i < p.notes().size(); ++i) ord = ord && p.notes()[i].t0 >= p.notes()[i - 1].t1 - 1;
        check ("No se puede sacar de la toma ni encimar notas", ord);
        p.undo();
        p.quantize ({}, 0.25, 1.0f);
        bool ok = true;
        for (int i : sung (p))
        {
            const double k = p.notes()[(size_t) i].t0 / (SR * .125);
            ok = ok && std::abs (k - std::round (k)) < 1e-3;
        }
        check ("Ritmo 1/16 al 100 % (120 BPM)", ok && sane (now()));
        p.undo();
    }
    // ---- timbre, volumen, silencio, consonante ----
    {
        p.beginEdit();
        p.notes()[(size_t) A].formant = 4;
        p.notesChanged();
        const auto o = now();
        const float c0 = centroid (src, .3, .6, 220), c1 = centroid (o, .3, .6, 220);
        check ("Timbre +4: mas brillante y la misma nota", c1 > c0 * 1.07f && std::abs (pitchOf (o, .25, .65) - 57) < 0.03f,
               juce::String (c0, 0) + " a " + juce::String (c1, 0) + " Hz");
        p.undo();
        p.beginEdit();
        p.notes()[(size_t) A].formant = -4;
        p.notesChanged();
        const auto o2 = now();
        check ("Timbre -4: mas oscuro", centroid (o2, .3, .6, 220) < c0 * 0.93f, juce::String (centroid (o2, .3, .6, 220), 0) + " Hz");
        p.undo();
    }
    {
        p.beginEdit();
        p.notes()[(size_t) C].gainDb = -12;
        p.notesChanged();
        const auto o = now();
        check ("Volumen -12 dB", std::abs (rmsDb (o, 1.7, 2.0) - rmsDb (src, 1.7, 2.0) + 12) < 0.2f,
               juce::String (rmsDb (o, 1.7, 2.0) - rmsDb (src, 1.7, 2.0), 2) + " dB");
        p.undo();
        p.beginEdit();
        p.notes()[(size_t) C].mute = true;
        p.notesChanged();
        const auto o2 = now();
        check ("Silenciar la nota y su consonante", rmsDb (o2, 1.52, 2.15) < -70 && maxDiff (src, o2, 0, (int) (1.35 * SR)) == 0.0f,
               juce::String (rmsDb (o2, 1.52, 2.15), 0) + " dB");
        p.undo();
        p.beginEdit();
        p.notes()[(size_t) C].airDb = -20;
        p.notesChanged();
        const auto o3 = now();
        check ("Bajar solo la consonante 20 dB",
               std::abs (rmsDb (o3, 1.515, 1.545) - rmsDb (src, 1.515, 1.545) + 20) < 1.5f &&
                   std::abs (rmsDb (o3, 1.7, 2.0) - rmsDb (src, 1.7, 2.0)) < 0.05f,
               juce::String (rmsDb (o3, 1.515, 1.545) - rmsDb (src, 1.515, 1.545), 1) + " dB");
        p.undo();
    }
    {
        const float d0 = std::abs (rmsDb (src, .3, .6) - rmsDb (src, 1.7, 2.0));
        p.beginEdit();
        p.setEven (1);
        const auto o = now();
        const float d1 = std::abs (rmsDb (o, .3, .6) - rmsDb (o, 1.7, 2.0));
        check ("Parejo iguala el volumen entre notas", d1 < d0 * .15f, juce::String (d0, 1) + " a " + juce::String (d1, 1) + " dB");
        p.undo();
        check ("Todo deshecho: identica otra vez", now() == src);
    }

    // ---- guardar y abrir ----
    {
        p.beginEdit();
        p.notes()[(size_t) A].shift = -1;
        p.notes()[(size_t) A].hand = true;
        p.notes()[(size_t) C].formant = 1.5f;
        p.notes()[(size_t) B].tune = .7f;
        p.setEven (.3f);
        const auto ref = now();
        juce::MemoryBlock mb;
        p.getStateInformation (mb);
        TopNoteEditorProcessor q;
        q.prepareToPlay (SR, 512);
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        q.waitUntilIdle (20000);
        const auto o = q.renderNow()[0];
        check ("Guardar y abrir: mismas notas y mismo sonido",
               sung (q).size() == 3 && q.notes()[(size_t) A].shift == -1.0f && q.notes()[(size_t) C].formant == 1.5f && o.size() == ref.size() &&
                   maxDiff (o, ref, 0, N) < 1.5e-3f,
               juce::String (maxDiff (o, ref, 0, N), 6) + ", " + juce::String (mb.getSize() / 1024) + " KB con la voz dentro");
        juce::MemoryBlock m2;
        q.getStateInformation (m2);
        TopNoteEditorProcessor z;
        z.prepareToPlay (SR, 512);
        z.setStateInformation (m2.getData(), (int) m2.getSize());
        z.waitUntilIdle (20000);
        check ("Guardar otra vez no cambia nada", z.renderNow()[0] == o);
        TopNoteEditorProcessor w;
        w.setStateInformation (mb.getData(), (int) mb.getSize() / 2);
        w.setStateInformation ("TNE2xx", 6);
        check ("Un proyecto danado no tumba el plugin", true);
        {
            TopNoteEditorProcessor x;
            x.setStateInformation (mb.getData(), (int) mb.getSize());
            x.prepareToPlay (SR, 512);
            x.waitUntilIdle (20000);
            FakeHead h;
            const auto live = run (x, h, N);
            check ("Abrir el proyecto y darle play: ya suena editado", maxDiff (live, o, 1024, (int) live.size() - 512) < 1e-6f,
                   juce::String (maxDiff (live, o, 1024, (int) live.size() - 512), 7));
            x.beginEdit();
            x.reanalyse (ned::Percussive);
            x.undo();
            x.waitUntilIdle (20000);
            check ("Deshacer mientras escucha", x.status.load() == TopNoteEditorProcessor::Ready && sung (x).size() == 3);
        }
        // ---- sonar con el DAW ----
        FakeHead h;
        Buf r;
        const auto live = run (q, h, N, nullptr, nullptr, &r);
        check ("Suena con los cambios al ritmo del DAW", maxDiff (live, o, 1024, (int) live.size() - 512) < 1e-6f && live == r,
               juce::String (maxDiff (live, o, 1024, (int) live.size() - 512), 7));
        h.pos = (juce::int64) (SR * .4);
        q.original.store (true);
        run (q, h, 4096);
        h.pos = (juce::int64) (SR * .4);
        const auto dry = run (q, h, 8192);
        check ("Boton Original: la voz como se canto", maxDiff (src, dry, (int) (SR * .4), (int) (SR * .4) + 8000, -(int) (SR * .4)) < 3e-4f);
        q.original.store (false);
        // cambiar mientras suena: sin clic
        h.pos = (juce::int64) (SR * .3);
        run (q, h, 4096);
        auto a1 = run (q, h, 4096);
        q.beginEdit();
        q.notes()[(size_t) A].shift = 2;
        q.notesChanged();
        q.waitUntilIdle (20000);
        auto a2 = run (q, h, 4096);
        a1.insert (a1.end(), a2.begin(), a2.end());
        check ("Cambiar una nota mientras suena no hace clic", harsh (a1, 0, .17) < harsh (src, .2, .7) * 1.6f,
               juce::String (harsh (a1, 0, .17) / harsh (src, .2, .7), 2) + " veces la voz");
        p.undo();
        // escuchar con el DAW parado
        h.playing = false;
        q.startPreview (.3 * SR, .5 * SR);
        const auto pv = run (q, h, 24000);
        check ("Escuchar dentro del plugin y parar solo", rmsDb (pv, .02, .15) > -40 && rmsDb (pv, .25, .45) < -100 && ! q.previewing.load(),
               juce::String (rmsDb (pv, .02, .15), 1) + " dB");
        q.loopFrom.store (.3 * SR);
        q.loopTo.store (.4 * SR);
        q.startPreview (.3 * SR);
        const auto lp = run (q, h, 48000);
        check ("Repetir un pedazo", q.previewing.load() && rmsDb (lp, .5, .9) > -40 && harsh (lp, 0, 1) < harsh (src, .2, .7) * 1.6f);
        q.stopPreview();
        run (q, h, 2048);
        check ("Parar", ! q.previewing.load());
    }
    // ---- el DAW a otra frecuencia ----
    {
        TopNoteEditorProcessor q;
        q.prepareToPlay (44100, 512);
        q.loadBuffer (src, SR, 0, "48k");
        q.waitUntilIdle (20000);
        q.prepareToPlay (44100, 512);
        q.waitUntilIdle (20000);
        FakeHead h;
        const auto o = run (q, h, (int) (44100 * 2.4));
        check ("Toma a 48 kHz en un DAW a 44.1: misma nota y tiempo",
               std::abs (pitchOf (o, 1.7, 2.05, nullptr, 44100) - 64) < 0.03f && std::abs (rmsDb (o, .3, .6, 44100) - rmsDb (src, .3, .6)) < 0.1f,
               juce::String (pitchOf (o, 1.7, 2.05, nullptr, 44100), 3));
        q.prepareToPlay (96000, 512);
        q.waitUntilIdle (20000);
        h.pos = 0;
        const auto o2 = run (q, h, (int) (96000 * 2.4));
        check ("  y al pasar el DAW a 96 kHz", std::abs (pitchOf (o2, .25, .65, nullptr, 96000) - 57) < 0.03f,
               juce::String (pitchOf (o2, .25, .65, nullptr, 96000), 3));
    }

    // ---- transferir ----
    {
        TopNoteEditorProcessor t;
        t.prepareToPlay (SR, 512);
        FakeHead h;
        h.pos = (juce::int64) (SR * 4);
        t.setTransfer (true);
        const auto pass = run (t, h, N, &src);
        check ("Al transferir se oye la pista tal cual", maxDiff (pass, src, 0, (int) pass.size()) == 0.0f);
        h.playing = false;
        run (t, h, 4096);
        juce::Thread::sleep (150);
        t.waitUntilIdle (20000);
        check ("La toma termina sola al parar el DAW", ! t.isTransferring() && t.getOrigin() == SR * 4 && sung (t).size() == 3,
               juce::String (t.getOrigin() / SR, 2) + " s, " + juce::String ((int) sung (t).size()) + " notas");
        check ("Voz igual en los dos lados: se guarda en mono", t.getTake()->audio->size() == 1);
        t.beginEdit();
        t.notes()[(size_t) sung (t)[0]].shift = 5;
        t.notes()[(size_t) sung (t)[0]].hand = true;
        t.notesChanged();
        t.waitUntilIdle (20000);
        const auto antes = t.renderNow()[0];
        // otra parte de la cancion: se suma
        const auto dos = voice ({ { 0, .1, 0, 0, false }, { 62.0, .5, .15, 0, false }, { 0, .2, 0, 0, false } });
        h.playing = true;
        h.pos = (juce::int64) (SR * 9);
        t.setTransfer (true);
        run (t, h, (int) dos.size(), &dos);
        t.setTransfer (false);
        t.waitUntilIdle (20000);
        check ("Transferir otra parte no borra lo editado",
               sung (t).size() == 4 && t.notes()[(size_t) sung (t)[0]].shift == 5.0f &&
                   maxDiff (antes, t.renderNow()[0], 0, (int) antes.size() - 2000) < 1e-6f,
               juce::String ((int) sung (t).size()) + " notas");
        // una parte anterior, y encima de una ya grabada
        h.pos = (juce::int64) (SR * 1);
        t.setTransfer (true);
        run (t, h, (int) dos.size(), &dos);
        t.setTransfer (false);
        t.waitUntilIdle (20000);
        auto s = sung (t);
        check ("Una parte de antes tambien se suma",
               s.size() == 5 && t.notes()[(size_t) s[1]].shift == 5.0f &&
                   std::abs (t.getOrigin() + t.notes()[(size_t) s[1]].t0 - SR * 4.15) < SR * .02,
               juce::String ((t.getOrigin() + t.notes()[(size_t) s[1]].t0) / SR, 3) + " s");
        t.undo();
        t.waitUntilIdle (20000);
        check ("Transferir tambien se deshace", sung (t).size() == 4);
        t.redo();
        t.waitUntilIdle (20000);
        h.pos = (juce::int64) (SR * 4.05);
        t.setTransfer (true);
        run (t, h, (int) (SR * .72), &dos);
        t.setTransfer (false);
        t.waitUntilIdle (20000);
        s = sung (t);
        bool hay62 = false, hay64 = false;
        for (int i : s)
        {
            const double a = (t.getOrigin() + t.notes()[(size_t) i].t0) / SR;
            hay62 = hay62 || (std::abs (t.notes()[(size_t) i].center - 62) < .1 && a > 4 && a < 4.3);
            hay64 = hay64 || (std::abs (t.notes()[(size_t) i].center - 64) < .1 && a > 5.4 && a < 5.7);
        }
        check ("Regrabar encima cambia solo ese pedazo", hay62 && hay64);
        // lo que se transfiere despues entra con el ajuste general de la voz
        t.tuneNotes ({}, 0.8f, 0.5f, 0.9f, 0.4f);
        h.pos = (juce::int64) (SR * 12);
        t.setTransfer (true);
        run (t, h, (int) dos.size(), &dos);
        t.setTransfer (false);
        t.waitUntilIdle (20000);
        {
            const auto& ult = t.notes()[(size_t) sung (t).back()];
            check ("Lo nuevo entra con el ajuste general de la voz", ult.tune == 0.8f && ult.drift == 0.5f && ult.mod == 0.9f && ult.glide == 0.4f);
        }
        // fuera de lo grabado pasa la pista
        h.pos = (juce::int64) (SR * 7);
        const auto otra = run (t, h, 4096, &src);
        check ("Fuera de la toma pasa la pista", maxDiff (otra, src, 0, 4096) == 0.0f);
        h.pos = (juce::int64) (SR * 1.3);
        const auto en = run (t, h, 8192);
        check ("Dentro de la toma suena el plugin", rmsDb (en, .02, .15) > -40);
    }
    // ---- estereo ----
    {
        Buf R (src.size(), 0.0f);
        for (int i = 30; i < N; ++i) R[(size_t) i] = src[(size_t) (i - 30)] * .6f;
        TopNoteEditorProcessor q;
        q.prepareToPlay (SR, 512);
        q.loadTake ({ src, R }, SR, 0, "Estereo");
        q.waitUntilIdle (20000);
        setScale (q, 0, 0);
        auto o = q.renderNow();
        check ("Estereo sin tocar: identico", o.size() == 2 && o[0] == src && o[1] == R);
        q.beginEdit();
        q.notes()[(size_t) sung (q)[0]].shift = 3;
        q.notes()[(size_t) sung (q)[0]].hand = true;
        q.notesChanged();
        q.waitUntilIdle (20000);
        o = q.renderNow();
        check ("Estereo afinado: los dos lados y su diferencia",
               std::abs (pitchOf (o[0], .25, .65) - 60) < 0.03f && std::abs (pitchOf (o[1], .25, .65) - 60) < 0.03f &&
                   std::abs (rmsDb (o[0], .3, .6) - rmsDb (o[1], .3, .6) - (rmsDb (src, .3, .6) - rmsDb (R, .3, .6))) < 0.3f);
    }
    // ---- percusion ----
    {
        Buf d ((size_t) (SR * 2.2), 0.0f);
        juce::Random r (9);
        for (int k = 0; k < 6; ++k)
            for (int i = 0; i < (int) (SR * .08); ++i)
                d[(size_t) (k * SR * .3 + SR * .1 + i)] = (r.nextFloat() * 2 - 1) * .5f * std::exp ((float) -i / (float) (SR * .015));
        TopNoteEditorProcessor q;
        q.prepareToPlay (SR, 512);
        q.loadBuffer (d, SR, 0, "Golpes");
        q.waitUntilIdle (20000);
        q.reanalyse (ned::Percussive);
        q.waitUntilIdle (20000);
        check ("Percusion: un golpe, una nota", q.notes().size() == 6 && sung (q).empty(), juce::String ((int) q.notes().size()));
        q.beginEdit();
        q.replaceNotes (ned::Timeline::move (q.notes(), { 2 }, .05 * SR, *q.getCurve()));
        q.waitUntilIdle (20000);
        const auto o = q.renderNow()[0];
        const int a = (int) (SR * .7);
        check ("Mover un golpe: llega entero a su sitio nuevo",
               maxDiff (d, o, a, a + 1200, (int) (.05 * SR)) < 1e-4f && maxDiff (d, o, 0, (int) (SR * .65)) == 0.0f,
               juce::String (maxDiff (d, o, a, a + 1200, (int) (.05 * SR)), 6));
    }
    // ---- proyecto de la version 1 ----
    {
        const auto f = juce::File::createTempFile (".wav");
        {
            juce::WavAudioFormat wav;
            auto* os = f.createOutputStream().release();
            std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os, SR, 1, 24, {}, 0));
            const float* ptr = src.data();
            w->writeFromFloatArrays (&ptr, 1, N);
        }
        juce::ValueTree st ("TopNoteEditor"), s ("Session");
        s.setProperty ("file", f.getFullPathName(), nullptr);
        s.setProperty ("origin", (juce::int64) 96000, nullptr);
        s.setProperty ("rate", SR, nullptr);
        s.setProperty ("algorithm", 0, nullptr);
        s.setProperty ("name", "Vieja", nullptr);
        auto add = [&] (double a, double b, double c, double sh, double fo, bool vis)
        {
            juce::ValueTree v ("N");
            v.setProperty ("s0", (int) (a * SR), nullptr);
            v.setProperty ("s1", (int) (b * SR), nullptr);
            v.setProperty ("t0", (int) (a * SR), nullptr);
            v.setProperty ("t1", (int) (b * SR), nullptr);
            v.setProperty ("c", c, nullptr);
            v.setProperty ("p", vis, nullptr);
            v.setProperty ("v", vis, nullptr);
            v.setProperty ("sh", sh, nullptr);
            v.setProperty ("mo", 1.0, nullptr);
            v.setProperty ("dr", 1.0, nullptr);
            v.setProperty ("fo", fo, nullptr);
            v.setProperty ("g", 0.0, nullptr);
            v.setProperty ("m", false, nullptr);
            v.setProperty ("l", -20.0, nullptr);
            s.appendChild (v, nullptr);
        };
        add (0, .15, 60, 0, 0, false);
        add (.15, .75, 57, 2, 0, true);
        add (.75, 1.35, 60.3, -.3, 1, true);
        add (1.35, 1.5, 60, 0, 0, false);
        add (1.5, 2.16, 64, 0, 0, true);
        st.appendChild (s, nullptr);
        juce::MemoryBlock mb;
        {
            auto xml = st.createXml();
            juce::AudioProcessor::copyXmlToBinary (*xml, mb);
        }
        TopNoteEditorProcessor q;
        q.prepareToPlay (SR, 512);
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        q.waitUntilIdle (20000);
        const auto pq = sung (q);
        const auto o = q.renderNow();
        check ("Abre los proyectos de la version 1 con sus cambios",
               pq.size() == 3 && ! o.empty() && std::abs (pitchOf (o[0], .25, .65) - 59) < 0.05f && std::abs (pitchOf (o[0], .9, 1.3) - 60) < 0.06f &&
                   q.getOrigin() == 96000,
               pq.size() == 3 && ! o.empty() ? juce::String (pitchOf (o[0], .25, .65), 2) + " y " + juce::String (pitchOf (o[0], .9, 1.3), 2)
                                             : juce::String());
        f.deleteFile();
    }
    // ---- exportar ----
    {
        TopNoteEditorProcessor q;
        q.prepareToPlay (SR, 512);
        q.loadTake ({ src, src }, SR, SR * 2, "Voz: final?");
        q.waitUntilIdle (20000);
        const auto f1 = q.dragFile(), f2 = q.dragFile();
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f1));
        bool al = r != nullptr && r->numChannels == 2 && r->bitsPerSample == 24 && r->lengthInSamples == N + (juce::int64) (SR * 2);
        if (al)
        {
            juce::AudioBuffer<float> b (2, (int) r->lengthInSamples);
            r->read (&b, 0, b.getNumSamples(), 0, true, true);
            al = b.getMagnitude (0, (int) (SR * 2)) < 1e-6f;
            for (int i = 0; i < N && al; ++i) al = std::abs (b.getSample (1, (int) (SR * 2) + i) - src[(size_t) i]) < 1e-3f;
        }
        r.reset();
        check ("Arrastrar: WAV de 24 bits alineado al compas 1", al && f1 == f2, f1.getFileName());
        q.beginEdit();
        q.notes()[(size_t) sung (q)[0]].shift = 1;
        q.notes()[(size_t) sung (q)[0]].hand = true;
        q.notesChanged();
        const auto f3 = q.dragFile();
        check ("  y se rehace solo si hubo cambios", f3 != f1 && f3.existsAsFile());
        const auto m = juce::File::createTempFile (".mid");
        q.bpm.store (120);
        check ("Exportar MIDI", q.exportMidi (m));
        juce::FileInputStream is (m);
        juce::MidiFile mf;
        mf.readFrom (is);
        int on = 0;
        juce::String notas;
        for (int t = 0; t < mf.getNumTracks(); ++t)
            for (auto* e : *mf.getTrack (t))
                if (e->message.isNoteOn())
                {
                    ++on;
                    notas << e->message.getNoteNumber() << " en " << juce::String (e->message.getTimeStamp() / 960, 2) << "  ";
                }
        check ("  con las notas en su tiempo", on == 3 && notas.startsWith ("58 en 4.3"), notas);
        for (auto& x : { f1, f3, m }) x.deleteFile();
    }
    // ---- la ventana ----
    {
        TopNoteEditorProcessor q;
        q.prepareToPlay (SR, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (q.createEditor());
        auto* te = dynamic_cast<TopNoteEditorEditor*> (ed.get());
        ed->setVisible (true);
        auto shot = [&] { return ed->createComponentSnapshot (ed->getLocalBounds()); };
        shot();
        q.loadBuffer (src, SR, 0, "Voz");
        te->tickNow();
        shot();
        q.waitUntilIdle (20000);
        setScale (q, 0, 1);
        te->tickNow();
        shot();
        auto& v = te->getView();
        const auto s = sung (q);
        const int a = s[0], b = s[1], c = s[2];
        auto at = [&] (int i, float u)
        {
            const auto& n = q.shown()[(size_t) i];
            for (float y = (float) tne::NoteView::rulerH + 2; y < (float) v.getHeight(); y += 2)
            {
                const float x = tne::NoteView::keyW + (float) ((n.t0 + (n.t1 - n.t0) * u) / SR - v.visibleFrom()) *
                                                          (float) (v.getWidth() - tne::NoteView::keyW) / (float) v.visibleSeconds();
                juce::Point<float> p2 (x, y);
                v.mouseMove (mouse (v, p2, p2, {}));
                if (v.hoverNote() == i)
                {
                    float y2 = y;
                    while (true)
                    {
                        juce::Point<float> p3 (x, y2 + 2);
                        v.mouseMove (mouse (v, p3, p3, {}));
                        if (v.hoverNote() != i) break;
                        y2 += 2;
                    }
                    return juce::Point<float> (x, (y + y2) * .5f);
                }
            }
            return juce::Point<float>();
        };
        auto pt = at (a, .5f);
        check ("El raton encuentra la nota", ! pt.isOrigin());
        dragOn (v, pt, pt.translated (0, -60));
        q.waitUntilIdle (20000);
        const float t1 = q.shown()[(size_t) a].target();
        check ("Arrastrar hacia arriba: cae en la escala", q.notes()[(size_t) a].hand && t1 > 57.5f && std::abs (t1 - q.snapPitch (t1)) < 1e-3f,
               juce::String (t1, 2));
        te->tickNow();
        shot();
        q.undo();
        check ("  y es un solo paso de deshacer", q.notes()[(size_t) a].shift == 0 && ! q.notes()[(size_t) a].hand);
        pt = at (c, .5f);
        const double was = q.notes()[(size_t) c].t0;
        dragOn (v, pt, pt.translated (40, 3));
        check ("Arrastrar a un lado: mueve en el tiempo", q.notes()[(size_t) c].t0 > was + 500,
               juce::String ((q.notes()[(size_t) c].t0 - was) / SR * 1000, 0) + " ms");
        q.undo();
        v.clearSelection();
        pt = at (c, .5f);
        v.mouseDown (mouse (v, pt, pt));
        v.mouseUp (mouse (v, pt, pt));
        check ("Clic selecciona", v.selection() == std::vector<int>{ c });
        v.keyPressed (juce::KeyPress (juce::KeyPress::rightKey));
        check ("Flecha derecha mueve la nota 10 ms", std::abs (q.notes()[(size_t) c].t0 - was - .01 * SR) < 2,
               juce::String (q.notes()[(size_t) c].t0 - was, 1));
        q.undo();
        v.keyPressed (juce::KeyPress (juce::KeyPress::upKey));
        check ("Flecha arriba: siguiente nota de la escala", std::abs (q.shown()[(size_t) c].target() - 65) < 1e-3f,
               juce::String (q.shown()[(size_t) c].target(), 2));
        q.undo();
        v.keyPressed (juce::KeyPress (juce::KeyPress::deleteKey));
        check ("Suprimir silencia", q.notes()[(size_t) c].mute);
        q.undo();
        pt = at (b, .5f);
        v.mouseDoubleClick (mouse (v, pt, pt, juce::ModifierKeys::leftButtonModifier, 2));
        check ("Doble clic afina la nota", std::abs (q.shown()[(size_t) b].target() - 60) < 1e-3f);
        q.undo();
        const int cnt = (int) q.notes().size();
        te->setTool (tne::Separate);
        pt = at (b, .5f);
        v.mouseDown (mouse (v, pt, pt));
        v.mouseUp (mouse (v, pt, pt));
        const auto cortada = [&]
        {
            q.waitUntilIdle (20000);
            return q.renderNow()[0];
        }();
        check ("Cortar una nota no cambia el sonido", (int) q.notes().size() == cnt + 1 && cortada == src);
        pt = at (b, 1.0f);
        v.mouseMove (mouse (v, pt, pt, {}));
        v.mouseDown (mouse (v, pt, pt));
        v.mouseUp (mouse (v, pt, pt));
        check ("Clic en la union las junta", (int) q.notes().size() == cnt && q.notes()[(size_t) b].f1 == p.notes()[(size_t) B].f1);
        for (int t = 0; t < tne::NumTools; ++t)
        {
            te->setTool (t);
            if (t != tne::Separate && t != tne::Main)
            {
                pt = at (a, .5f);
                dragOn (v, pt, pt.translated (0, 30));
            }
            te->tickNow();
            shot();
        }
        {
            const auto& n = q.notes()[(size_t) a];
            check ("Cada herramienta cambia lo suyo", n.mod < 1 && n.drift < 1 && n.glide < .5f && n.formant < 0 && n.gainDb < 0 && n.airDb < 0,
                   juce::String (n.mod, 2) + " " + juce::String (n.drift, 2) + " " + juce::String (n.glide, 2) + " " + juce::String (n.formant, 1) +
                       " " + juce::String (n.gainDb, 1) + " " + juce::String (n.airDb, 1));
        }
        q.restore ({});
        q.waitUntilIdle (20000);
        check ("Como se canto: vuelve a la voz original", q.renderNow()[0] == src);
        for (int k = 0; k < 8; ++k)
        {
            te->tickNow();
            shot();
        }
        v.mouseExit (mouse (v, {}, {}, {}));
        te->tickNow();
        shot();
        const int before = v.paints;
        for (int k = 0; k < 40; ++k)
        {
            te->tickNow();
            shot();
        }
        check ("En reposo no vuelve a dibujar las plumas", v.paints == before, juce::String (v.paints - before) + " veces en 40 cuadros");
        FakeHead h;
        h.playing = true;
        for (int k = 0; k < 40; ++k)
        {
            run (q, h, 1024);
            te->tickNow();
            shot();
        }
        check ("Reproduciendo, tampoco", v.paints - before <= 1, juce::String (v.paints - before));
        h.playing = false;
        run (q, h, 1024);
        // uso al azar: que nada se rompa
        juce::Random r (42);
        te->setTool (0);
        for (int k = 0; k < 260; ++k)
        {
            const juce::Point<float> p0 (r.nextFloat() * (float) v.getWidth(), r.nextFloat() * (float) v.getHeight()),
                p1 (r.nextFloat() * (float) v.getWidth(), r.nextFloat() * (float) v.getHeight());
            switch (r.nextInt (10))
            {
                case 0: te->setTool (r.nextInt (8)); break;
                case 1: v.zoom (.5f + r.nextFloat() * 1.6f, p0.x); break;
                case 2: v.mouseDoubleClick (mouse (v, p0, p0, juce::ModifierKeys::leftButtonModifier, 2)); break;
                case 3: q.undo(); break;
                case 4: q.redo(); break;
                case 5:
                {
                    const int ks[]{ juce::KeyPress::upKey,     juce::KeyPress::downKey,   juce::KeyPress::leftKey, juce::KeyPress::rightKey,
                                    juce::KeyPress::deleteKey, juce::KeyPress::escapeKey, juce::KeyPress::homeKey };
                    v.keyPressed (juce::KeyPress (ks[r.nextInt (7)]));
                    break;
                }
                case 6: te->setSize (1140 + r.nextInt (500), 600 + r.nextInt (400)); break;
                case 7:
                {
                    juce::MouseWheelDetails w{};
                    w.deltaY = r.nextFloat() - .5f;
                    v.mouseWheelMove (mouse (v, p0, p0, {}), w);
                    break;
                }
                default:
                {
                    const auto g = r.nextBool() && ! q.notes().empty() ? at (r.nextInt ((int) q.notes().size()), r.nextFloat()) : p0;
                    dragOn (v, g, p1,
                            r.nextInt (4) == 0   ? juce::ModifierKeys::altModifier
                            : r.nextInt (5) == 0 ? juce::ModifierKeys::shiftModifier
                                                 : 0);
                }
            }
            if (k % 5 == 0)
            {
                te->tickNow();
                shot();
            }
        }
        q.waitUntilIdle (30000);
        bool ord = true;
        for (size_t i = 1; i < q.notes().size(); ++i) ord = ord && q.notes()[i].t0 >= q.notes()[i - 1].t1 - 1 && q.notes()[i].t1 > q.notes()[i].t0;
        const auto fin = q.renderNow()[0];
        check ("260 acciones al azar en la ventana", ord && sane (fin), juce::String ((int) q.notes().size()) + " notas al final");
        q.restore ({});
        q.waitUntilIdle (20000);
        check ("  y Como se canto lo deja como al principio", maxDiff (q.renderNow()[0], src, 0, N) == 0.0f);
        ed.reset();
        std::unique_ptr<juce::AudioProcessorEditor> e2 (q.createEditor());
        check ("Cerrar y volver a abrir la ventana", e2 != nullptr);
    }
    // ---- el audio en su propio hilo mientras se edita, se transfiere y se cambia de proyecto ----
    {
        TopNoteEditorProcessor q;
        q.prepareToPlay (SR, 256);
        q.loadBuffer (src, SR, 0, "Voz");
        q.waitUntilIdle (20000);
        std::atomic<bool> stop{ false }, playing{ true }, bad{ false };
        std::atomic<int> blocks{ 0 };
        std::thread audio (
            [&]
            {
                FakeHead h;
                q.setPlayHead (&h);
                juce::AudioBuffer<float> b (2, 256);
                while (! stop.load())
                {
                    h.playing = playing.load();
                    if (h.pos > N) h.pos = 0;
                    for (int i = 0; i < 256; ++i)
                    {
                        const float v = src[(size_t) ((h.pos + i) % N)];
                        b.setSample (0, i, v);
                        b.setSample (1, i, v);
                    }
                    juce::MidiBuffer m;
                    q.processBlock (b, m);
                    if (h.playing) h.pos += 256;
                    if (! (b.getMagnitude (0, 256) < 8.0f)) bad = true;
                    ++blocks;
                    std::this_thread::sleep_for (std::chrono::microseconds (300));
                }
                q.setPlayHead (nullptr);
            });
        juce::Random r (5);
        juce::MemoryBlock estado;
        q.getStateInformation (estado);
        for (int k = 0; k < 160; ++k)
        {
            const auto s = sung (q);
            switch (r.nextInt (9))
            {
                case 0: q.undo(); break;
                case 1: q.redo(); break;
                case 2: q.original.store (r.nextBool()); break;
                case 3: playing = r.nextBool(); break;
                case 4: q.startPreview (r.nextFloat() * (float) SR, -1.0); break;
                case 5: q.setTransfer (! q.isTransferring()); break;
                case 6: q.tuneNotes ({}, r.nextFloat(), r.nextFloat(), 1, 0.5f); break;
                case 7:
                    if (k % 5 == 0) q.setStateInformation (estado.getData(), (int) estado.getSize());
                    break;
                default:
                    if (! s.empty())
                    {
                        q.beginEdit();
                        auto& n = q.notes()[(size_t) s[(size_t) r.nextInt ((int) s.size())]];
                        n.shift = r.nextFloat() * 8 - 4;
                        n.hand = true;
                        q.notesChanged();
                    }
            }
            juce::Thread::sleep (r.nextInt (12));
            q.waitUntilIdle (1);
        }
        q.setTransfer (false);
        stop = true;
        audio.join();
        const bool idle = q.waitUntilIdle (20000);
        check ("Editar, transferir y abrir proyectos con el audio andando", idle && ! bad.load() && blocks.load() > 100,
               juce::String (blocks.load()) + " bloques");
    }
    {
        Buf largo;
        while (largo.size() < (size_t) (SR * 150)) largo.insert (largo.end(), src.begin(), src.end());
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        {
            TopNoteEditorProcessor q;
            q.prepareToPlay (SR, 512);
            q.loadBuffer (largo, SR, 0, "Larga");
            juce::Thread::sleep (40);
        }
        const double t1 = juce::Time::getMillisecondCounterHiRes();
        check ("Quitar el plugin mientras escucha es inmediato", t1 - t0 < 1500, juce::String (t1 - t0, 0) + " ms");
        TopNoteEditorProcessor q;
        q.prepareToPlay (SR, 512);
        const double t2 = juce::Time::getMillisecondCounterHiRes();
        q.loadBuffer (largo, SR, 0, "Larga");
        q.waitUntilIdle (60000);
        const double t3 = juce::Time::getMillisecondCounterHiRes();
        q.tuneNotes ({}, 1, .4f, 1, .5f);
        q.waitUntilIdle (60000);
        const double t4 = juce::Time::getMillisecondCounterHiRes();
        q.beginEdit();
        q.notes()[(size_t) sung (q)[40]].shift = 2;
        q.notes()[(size_t) sung (q)[40]].hand = true;
        q.notesChanged();
        q.waitUntilIdle (60000);
        const double t5 = juce::Time::getMillisecondCounterHiRes();
        check ("Toma de 2 min y medio: escuchar, afinar todo, mover una", t5 - t4 < 250,
               juce::String (t3 - t2, 0) + " ms, " + juce::String (t4 - t3, 0) + " ms, " + juce::String (t5 - t4, 0) + " ms");
    }
    std::printf (fails == 0 ? "TODAS LAS PRUEBAS OK (%d)\n" : "%d PRUEBAS, ", total);
    if (fails > 0) std::printf ("%d FALLARON\n", fails);
    return fails == 0 ? 0 : 1;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::StringArray a (argv + 1, argc - 1);
    if (a[0] == "--snapshot")
    {
        // --snapshot salida.png voz.wav ancho alto escala modo
        TopNoteEditorProcessor p;
        p.prepareToPlay (48000, 512);
        if (a[2].isNotEmpty() && a[2] != "-") p.importFile (juce::File (a[2]));
        p.waitUntilIdle (60000);
        p.viewW = a[3].getIntValue();
        p.viewH = a[4].getIntValue();
        const float sc = a[5].getFloatValue();
        const auto modo = a[6];
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto* te = dynamic_cast<TopNoteEditorEditor*> (ed.get());
        ed->setVisible (true);
        te->tickNow();
        if (modo.contains ("afina"))
        {
            p.tuneNotes ({}, 0.85f, 0.7f, 1.0f, 0.5f);
            p.waitUntilIdle (20000);
            te->tickNow();
        }
        if (modo.contains ("todo")) te->getView().fitAll();
        if (modo.contains ("cerca"))
        {
            te->getView().zoom (3.2f, 60);
            te->getView().setViewStart (a[7].getDoubleValue());
        }
        if (modo.contains ("sel"))
        {
            for (int i = 0; i < 40; ++i) te->getView().keyPressed (juce::KeyPress ('A', juce::ModifierKeys::commandModifier, 0));
        }
        if (modo.contains ("mano"))
        {
            // sube a mano la nota de ese punto, como si se arrastrara
            const juce::Point<float> q (a[8].getFloatValue(), a[9].getFloatValue());
            dragOn (te->getView(), q, q.translated (0, a[11].getFloatValue()));
            p.waitUntilIdle (20000);
        }
        if (modo.contains ("nota"))
        {
            const juce::Point<float> q (a[8].getFloatValue(), a[9].getFloatValue());
            auto& v = te->getView();
            v.mouseMove (mouse (v, q, q, {}));
            v.mouseDown (mouse (v, q, q));
            v.mouseUp (mouse (v, q, q));
        }
        if (modo.contains ("herr")) te->setTool (a[10].getIntValue());
        if (modo.contains ("ritmo")) te->openRhythm (te->getChildComponent (9));
        te->tickNow();
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        snapshot (*ed, a[1], sc);
        std::printf ("captura en %.0f ms\n", juce::Time::getMillisecondCounterHiRes() - t0);
        return 0;
    }
    if (a[0] == "--rapidez")
    {
        // cuanto cuesta dibujar: vista completa, acercada, y arrastrando una nota
        TopNoteEditorProcessor p;
        p.prepareToPlay (48000, 512);
        p.importFile (juce::File (a[1]));
        p.waitUntilIdle (60000);
        p.viewW = 1280;
        p.viewH = 800;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto* te = dynamic_cast<TopNoteEditorEditor*> (ed.get());
        ed->setVisible (true);
        te->tickNow();
        auto& v = te->getView();
        for (float sc : { 1.0f, 1.5f, 2.0f })
        {
            juce::Image img (juce::Image::ARGB, juce::roundToInt (1280 * sc), juce::roundToInt (800 * sc), true);
            auto pinta = [&]
            {
                juce::Graphics g (img);
                g.addTransform (juce::AffineTransform::scale (sc));
                ed->paintEntireComponent (g, true);
            };
            for (int m = 0; m < 3; ++m)
            {
                if (m == 0)
                    v.fitAll();
                else if (m == 1)
                    v.fitStart();
                else
                {
                    v.zoom (3.0f, 60);
                    v.setViewStart (30.4);
                }
                pinta();
                double mejor = 1e9, notas = 1e9;
                for (int k = 0; k < 6; ++k)
                {
                    v.stale (true);
                    pinta();
                    mejor = juce::jmin (mejor, v.lastPaintMs);
                    v.stale (false);
                    pinta();
                    notas = juce::jmin (notas, v.lastPaintMs);
                }
                const double t0 = juce::Time::getMillisecondCounterHiRes();
                for (int k = 0; k < 10; ++k) pinta();
                std::printf ("escala %.1f, %s: mover la vista %.1f ms, cambiar una nota %.1f ms, ventana entera sin cambios %.1f ms\n", sc,
                             m == 0   ? "toda la voz"
                             : m == 1 ? "11 segundos"
                                      : "de cerca",
                             mejor, notas, (juce::Time::getMillisecondCounterHiRes() - t0) / 10);
            }
        }
        return 0;
    }
    return tests();
}
