// Pruebas de Top Choir 2: motor, armonias, audio en vivo, exportar, proyectos y ventana.
//   TopChoirTest                              todas las pruebas
//   TopChoirTest --snapshot salida.png voz.wav|- ancho alto escala modos [segundo] [x y]
//        modos: suena, abierto, mano, <estilo>, partes, consola
//   TopChoirTest --rapidez voz.wav            cuanto cuesta cantar y dibujar
//   TopChoirTest --pelicula carpeta voz.wav ancho alto escala corte
//        los cuadros (30 por segundo) y el audio del plugin cantando: Himno, y desde el segundo 'corte' Gospel a cuatro voces
#include "TopChoirProcessor.h"
#include "TopChoirEditor.h"
#include <cstdio>
#include <thread>

static int fails = 0, total = 0;
static void check (const char* n, bool ok, const juce::String& info = {})
{
    ++total;
    if (! ok) ++fails;
    std::printf ("%-62s %-5s %s\n", n, ok ? "OK" : "FALLO", info.toRawUTF8());
    std::fflush (stdout);
}
static const double SR = 48000.0;
using Buf = std::vector<float>;

struct Seg
{
    double midi, secs, amp;
    bool consonant;
};
// voz de mentira: pulsos con tres resonancias, un poco de aire y consonantes de ruido
static Buf voice (const std::vector<Seg>& segs, double sr = SR)
{
    Buf out;
    double ph = 0;
    juce::Random r (3);
    for (const auto& s : segs)
    {
        const int len = (int) (sr * s.secs);
        for (int j = 0; j < len; ++j)
        {
            const double t = j / sr;
            double v = 0;
            if (s.consonant)
                v = (r.nextFloat() * 2 - 1) * 0.12 * s.amp * std::min (1.0, std::min (t * 200, (s.secs - t) * 200));
            else if (s.amp > 0)
            {
                const double m = s.midi + 0.12 * std::sin (6.2831853 * 5.5 * t) * std::min (1.0, t * 3), f = 440.0 * std::pow (2.0, (m - 69) / 12.0);
                ph += f / sr;
                for (int h = 1; h * f < 9000; ++h)
                {
                    const double w = h * f, a = 1.0 / h *
                                                (1 + 2.2 * std::exp (-std::pow ((w - 650) / 150, 2)) +
                                                 3.0 * std::exp (-std::pow ((w - 1500) / 220, 2)) + 4.0 * std::exp (-std::pow ((w - 2700) / 300, 2)));
                    v += a * std::sin (6.2831853 * h * ph + 0.3 * h);
                }
                v = (v * 0.16 + (r.nextFloat() * 2 - 1) * 0.004) * s.amp * std::min (1.0, std::min (t * 40, (s.secs - t) * 40));
            }
            out.push_back ((float) v);
        }
    }
    return out;
}
static double tone (const Buf& x, double hz, double t0, double t1, double sr = SR)
{
    const int a = (int) (t0 * sr), e = std::min ((int) x.size(), (int) (t1 * sr));
    double re = 0, im = 0;
    for (int i = a; i < e; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (6.283185307 * (i - a) / (e - a)), p = 6.283185307 * hz * i / sr;
        re += x[(size_t) i] * w * std::cos (p);
        im += x[(size_t) i] * w * std::sin (p);
    }
    return 20 * std::log10 (std::sqrt (re * re + im * im) / std::max (1, e - a) + 1e-12);
}
// energia alrededor de una nota (la gente no canta todos en el mismo hercio)
static double around (const Buf& x, double midi, double t0, double t1, double sr = SR)
{
    double s = 0;
    for (double c = -0.45; c <= 0.451; c += 0.05) s += std::pow (10.0, tone (x, 440.0 * std::pow (2.0, (midi + c - 69) / 12), t0, t1, sr) / 10);
    return 10 * std::log10 (s);
}
static double rmsDb (const Buf& x, double t0 = 0, double t1 = 1e9, double sr = SR)
{
    const int a = (int) (t0 * sr), e = (int) std::min ((double) x.size(), t1 * sr);
    double s = 0;
    for (int i = a; i < e; ++i) s += (double) x[(size_t) i] * x[(size_t) i];
    return 10 * std::log10 (s / std::max (1, e - a) + 1e-14);
}
static double alike (const Buf& a, const Buf& b) // parecido entre 0 y 1, con el mejor retraso de hasta 60 ms
{
    const int n = (int) std::min (a.size(), b.size()), R = (int) (0.06 * SR);
    double ea = 0, eb = 0, best = 0;
    for (int i = R; i < n - R; ++i)
    {
        ea += (double) a[(size_t) i] * a[(size_t) i];
        eb += (double) b[(size_t) i] * b[(size_t) i];
    }
    for (int d = -R; d <= R; d += 3)
    {
        double s = 0;
        for (int i = R; i < n - R; i += 2) s += (double) a[(size_t) i] * b[(size_t) (i + d)];
        best = std::max (best, std::abs (2 * s) / std::sqrt (ea * eb + 1e-20));
    }
    return best;
}
struct FakeHead : juce::AudioPlayHead
{
    juce::int64 pos = 0;
    bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setTimeInSamples (pos);
        i.setIsPlaying (playing);
        i.setBpm (120.0);
        i.setTimeSignature (TimeSignature{ 4, 4 });
        return i;
    }
};
struct LR
{ Buf l, r; };
// reproduce como un DAW: entra 'in' en su sitio de la cancion y devuelve lo que sale
static LR run (TopChoirProcessor& p, FakeHead& h, int samples, const Buf* in = nullptr, juce::int64 inAt = 0, int block = 512)
{
    LR o;
    juce::AudioBuffer<float> b (2, block);
    p.setPlayHead (&h);
    for (int n = 0; n < samples; n += block)
    {
        b.clear();
        if (in != nullptr)
            for (int i = 0; i < block; ++i)
                if (const auto k = h.pos + i - inAt; k >= 0 && k < (juce::int64) in->size())
                    b.setSample (0, i, (*in)[(size_t) k]), b.setSample (1, i, (*in)[(size_t) k]);
        juce::MidiBuffer m;
        p.processBlock (b, m);
        for (int i = 0; i < block; ++i)
        {
            o.l.push_back (b.getSample (0, i));
            o.r.push_back (b.getSample (1, i));
        }
        if (h.playing) h.pos += block;
    }
    p.setPlayHead (nullptr);
    return o;
}
static LR readWav (const juce::File& f, double* rate = nullptr)
{
    juce::AudioFormatManager m;
    m.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (f));
    LR o;
    if (r == nullptr) return o;
    if (rate != nullptr) *rate = r->sampleRate;
    juce::AudioBuffer<float> b (2, (int) r->lengthInSamples);
    r->read (&b, 0, b.getNumSamples(), 0, true, true);
    o.l.assign (b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples());
    o.r.assign (b.getReadPointer (r->numChannels > 1 ? 1 : 0), b.getReadPointer (r->numChannels > 1 ? 1 : 0) + b.getNumSamples());
    return o;
}
static bool finite (const LR& x, float limit = 4.0f)
{
    for (auto* v : { &x.l, &x.r })
        for (float s : *v)
            if (! std::isfinite (s) || std::abs (s) > limit) return false;
    return true;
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
static Buf loadMono (const juce::String& path, double& rate)
{
    const auto x = readWav (juce::File::getCurrentWorkingDirectory().getChildFile (path), &rate);
    return x.l;
}
// los estilos y perillas en un estado conocido
static void plain (TopChoirProcessor& p, int style = 1, int singers = 6)
{
    p.applyStyle (style);
    p.setValue ("singers", (float) singers);
}

static int snapshotMode (const juce::StringArray& a)
{
    TopChoirProcessor p;
    p.prepareToPlay (SR, 512);
    const auto modes = juce::StringArray::fromTokens (a.size() > 7 ? a[7] : juce::String(), ",", "");
    if (a[3] != "-")
    {
        double r = SR;
        auto v = loadMono (a[3], r);
        p.loadVoice ({ std::move (v) }, r, 0, "Voz", true);
    }
    for (int i = 0; i < (int) choir::styles().size(); ++i)
        if (modes.contains (juce::String (choir::styles()[(size_t) i].name).toLowerCase())) p.applyStyle (i);
    if (modes.contains ("partes"))
    {
        p.setValue ("oct_up", 1);
        p.setValue ("third_up", 1);
        p.setValue ("fifth_down", 1);
        p.setValue ("lv_oct_up", -4);
    }
    if (modes.contains ("todas"))
        for (int k = 0; k < choir::numParts; ++k) p.setValue (TopChoirProcessor::partParam (k), 1);
    p.waitUntilIdle (120000);
    TopChoirEditor e (p);
    e.setSize (a[4].getIntValue(), a[5].getIntValue());
    const float scale = a[6].getFloatValue();
    if (a.size() > 8 && modes.contains ("suena"))
    {
        FakeHead h;
        h.pos = (juce::int64) (a[8].getDoubleValue() * SR) - 24000;
        for (int i = 0; i < 16; ++i)
        {
            run (p, h, 1600, nullptr, 0, 400);
            e.tickNow();
        }
    }
    else
        for (int i = 0; i < (modes.contains ("ola") ? 16 : 200); ++i) e.tickNow();
    if (modes.contains ("mano") && a.size() > 10)
    {
        auto& s = e.getStage();
        const juce::Point<float> q (a[9].getFloatValue(), a[10].getFloatValue());
        s.mouseMove (mouse (s, q, q, {}));
    }
    const auto t = juce::Time::getMillisecondCounterHiRes();
    const bool ok = snapshot (e, a[2], scale);
    std::printf ("captura en %.0f ms\n", juce::Time::getMillisecondCounterHiRes() - t);
    return ok ? 0 : 1;
}

static int film (const juce::StringArray& a)
{
    TopChoirProcessor p;
    p.prepareToPlay (SR, 512);
    double r = SR;
    const auto v = loadMono (a[3], r);
    p.loadVoice ({ v }, r, 0, "Voz", true);
    p.waitUntilIdle (120000);
    TopChoirEditor e (p);
    e.setSize (a[4].getIntValue(), a[5].getIntValue());
    const auto cut = (juce::int64) (a[7].getDoubleValue() * SR);
    for (int i = 0; i < 200; ++i) e.tickNow();
    FakeHead h;
    LR all;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (a[2]);
    dir.createDirectory();
    int frame = 0;
    for (bool second = false; h.pos < (juce::int64) (v.size() + 1.5 * SR); ++frame)
    {
        if (! second && h.pos >= cut)
        {
            second = true;
            p.applyStyle (0);
            for (auto* id : { "oct_up", "third_up", "fifth_down" }) p.setValue (id, 1);
            p.setValue ("lv_oct_up", -4);
            p.waitUntilIdle (120000);
        }
        const auto o = run (p, h, 1600, &v, 0, 400);
        all.l.insert (all.l.end(), o.l.begin(), o.l.end());
        all.r.insert (all.r.end(), o.r.begin(), o.r.end());
        e.tickNow();
        const auto f = dir.getChildFile (juce::String (frame).paddedLeft ('0', 5) + ".jpg");
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::JPEGImageFormat j;
        j.setQuality (0.95f);
        j.writeImageToStream (e.createComponentSnapshot (e.getLocalBounds(), true, a[6].getFloatValue()), os);
    }
    const auto f = dir.getChildFile ("audio.wav");
    f.deleteFile();
    juce::WavAudioFormat w;
    std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
    std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (os.get(), SR, 2, 24, {}, 0));
    os.release();
    const float* c[2]{ all.l.data(), all.r.data() };
    wr->writeFromFloatArrays (c, 2, (int) all.l.size());
    std::printf ("%d cuadros\n", frame);
    return 0;
}
static int speed (const juce::String& path)
{
    double r = SR;
    auto v = loadMono (path, r);
    std::printf ("%d nucleos, %.1f s de voz\n", juce::SystemStats::getNumCpus(), v.size() / r);
    TopChoirProcessor p;
    p.prepareToPlay (SR, 512);
    auto t = juce::Time::getMillisecondCounterHiRes();
    p.loadVoice ({ v }, r, 0, "Voz", true);
    p.waitUntilIdle (600000);
    std::printf ("escuchar y cantar por primera vez: %.0f ms\n", juce::Time::getMillisecondCounterHiRes() - t);
    for (int s = 0; s < 8; ++s)
    {
        p.applyStyle (s);
        t = juce::Time::getMillisecondCounterHiRes();
        p.waitUntilIdle (600000);
        std::printf ("  %-10s %d personas: %.0f ms\n", choir::styles()[(size_t) s].name, choir::styles()[(size_t) s].singers,
                     juce::Time::getMillisecondCounterHiRes() - t);
    }
    FakeHead h;
    t = juce::Time::getMillisecondCounterHiRes();
    run (p, h, (int) SR * 20);
    const double ms = juce::Time::getMillisecondCounterHiRes() - t;
    std::printf ("en vivo: %.2f %% de un nucleo\n", ms / 20000 * 100);
    TopChoirEditor e (p);
    for (float sc : { 1.0f, 2.0f })
    {
        juce::Image im (juce::Image::ARGB, (int) (1280 * sc), (int) (800 * sc), true);
        juce::Graphics g (im);
        g.addTransform (juce::AffineTransform::scale (sc));
        e.setSize (1280, 800);
        e.paintEntireComponent (g, true);
        h.pos = (juce::int64) SR * 4;
        double sum = 0, top = 0;
        for (int i = 0; i < 40; ++i)
        {
            run (p, h, 1600, nullptr, 0, 400);
            e.tickNow();
            const auto a = juce::Time::getMillisecondCounterHiRes();
            {
                juce::Graphics::ScopedSaveState s (g);
                g.reduceClipRegion (e.getStage().crowd());
                e.getStage().paintEntireComponent (g, true);
            }
            const double d = juce::Time::getMillisecondCounterHiRes() - a;
            if (i > 12) sum += d, top = std::max (top, d);
        }
        std::printf ("dibujar el coro cantando a %.0fx: %.1f ms (lo mas lento %.1f)\n", sc, sum / 27, top);
    }
    const int before = e.getStage().paints;
    for (int i = 0; i < 300; ++i) e.tickNow();
    std::printf ("dibujos en reposo: %d\n", e.getStage().paints - before);
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::StringArray args (argv, argc);
    if (argc > 6 && args[1] == "--snapshot") return snapshotMode (args);
    if (argc > 7 && args[1] == "--pelicula") return film (args);
    if (argc > 2 && args[1] == "--rapidez") return speed (args[2]);

    // La mayor: La4 (69) y Mi4 (64), con una consonante delante
    const auto src = voice ({ { 69, 0.3, 0, false },
                              { 0, 0.08, 1, true },
                              { 69, 1.2, 1, false },
                              { 0, 0.5, 0, false },
                              { 0, 0.08, 1, true },
                              { 64, 1.2, 1, false },
                              { 0, 0.4, 0, false } });
    const int N = (int) src.size();
    const double a0 = 0.6, a1 = 1.45, b0 = 2.4, b1 = 3.25;

    // ---- las armonias salen de la escala, y sin escala tampoco inventan
    {
        using choir::interval;
        check ("Tercera arriba en La mayor: La -> Do#, Mi -> Sol#",
               interval (choir::ThirdUp, 69, 9, 1) == 4 && interval (choir::ThirdUp, 64, 9, 1) == 4);
        check ("Tercera arriba en La menor: La -> Do", interval (choir::ThirdUp, 69, 9, 2) == 3);
        check ("Quinta abajo en La mayor: La -> Re", interval (choir::FifthDown, 69, 9, 1) == -7);
        const float t = interval (choir::ThirdUp, 69, 9, 0), q = interval (choir::FifthUp, 69, 9, 0);
        check ("Sin escala: la tercera es tercera y la quinta es quinta", (t == 3 || t == 4) && q == 7,
               juce::String (t) + " y " + juce::String (q) + " semitonos");
        bool never = true;
        for (int k = 0; k < 12; ++k)
            for (int s = 1; s < 3; ++s)
                for (float m = 48; m < 72; m += 0.31f)
                {
                    const float u = interval (choir::ThirdUp, m, k, s), d = interval (choir::ThirdDown, m, k, s);
                    never = never && u >= 3 && u <= 4 && d <= -3 && d >= -4;
                }
        check ("Ninguna tercera sale de 3 o 4 semitonos en ningun tono", never);
    }

    // ---- motor solo
    const auto lead = choir::listen (src.data(), N, SR);
    check ("Oye las dos notas", lead->notes.size() >= 2 && std::abs (lead->notes.front().center - 69) < 0.2f,
           juce::String ((int) lead->notes.size()) + " notas, primera en " + juce::String (lead->notes.front().center, 2));
    check ("Separa los tramos por silencio", lead->pieces.size() == 2, juce::String ((int) lead->pieces.size()));
    {
        choir::Settings s;
        s.style = 7;
        s.key = 9;
        s.scale = 1;
        s.singers = 12;
        const auto c = choir::cast (s, *lead);
        check ("Reparte a la gente", c.singers.size() == 12);
        std::vector<Buf> solo (12, Buf ((size_t) N, 0.0f));
        const choir::Each each = [&] (int i, int at, const std::vector<float>& v)
        {
            for (int k = 0; k < (int) v.size(); ++k)
                if (at + k >= 0 && at + k < N) solo[(size_t) i][(size_t) (at + k)] += v[(size_t) k];
        };
        const auto t = choir::sing (*lead, s, c, 0, 2, nullptr, &each);
        choir::sing (*lead, s, c, 1, 2, nullptr, &each);
        double most = 0, sum = 0;
        int pairs = 0;
        for (int i = 0; i < 12; ++i)
            for (int j = i + 1; j < 12; j += 3)
            {
                Buf x (solo[(size_t) i].begin() + (int) (a0 * SR), solo[(size_t) i].begin() + (int) (a1 * SR)),
                    y (solo[(size_t) j].begin() + (int) (a0 * SR), solo[(size_t) j].begin() + (int) (a1 * SR));
                const double k = alike (x, y);
                most = std::max (most, k);
                sum += k;
                ++pairs;
            }
        check ("Nadie es copia de nadie", sum / pairs < 0.62 && most < 0.93,
               "parecido medio " + juce::String (sum / pairs, 2) + ", el mayor " + juce::String (most, 2));
        double low = -200, own = -200;
        for (auto& v : solo)
        {
            for (double hz = 60; hz < 250; hz += 9) low = std::max (low, tone (v, hz, a0, a1));
            own = std::max (own, around (v, 69, a0, a1));
        }
        check ("Por debajo de la nota no hay golpes", low < own - 34, juce::String (low - own, 1) + " dB");
        bool lv = t.level.size() == 12;
        for (auto& l : t.level) lv = lv && *std::max_element (l.begin(), l.end()) > 0.2f;
        check ("Se sabe quien canta en cada momento", lv);
        const auto again = choir::sing (*lead, s, c, 0, 1);
        bool same = true;
        for (size_t i = 0; i < again.part[0].l.size(); i += 7) same = same && std::abs (again.part[0].l[i] - t.part[0].l[i]) < 1e-4f;
        check ("Con la misma gente sale lo mismo, con uno o varios nucleos", same);
        s.people = 2;
        const auto other = choir::sing (*lead, s, choir::cast (s, *lead), 0, 2);
        double d = 0, e = 0;
        for (size_t i = 0; i < other.part[0].l.size(); ++i) d += std::pow (other.part[0].l[i] - t.part[0].l[i], 2), e += std::pow (t.part[0].l[i], 2);
        check ("Otra gente suena distinta", d > 0.5 * e);
    }
    // ---- una frase larga y seguida se parte para calcularla, pero en la union nadie deja un hueco
    {
        std::vector<Seg> g{ { 0, 0.3, 0, false } };
        for (int k = 0; k < 24; ++k)
        {
            g.push_back ({ 0, 0.09, 1, true });
            g.push_back ({ 60.0 + 2 * (k % 4), 0.5, 1, false });
        }
        const auto x = voice (g);
        const auto L = choir::listen (x.data(), (int) x.size(), SR);
        choir::Settings s;
        s.style = 7;
        s.singers = 26;
        const auto c = choir::cast (s, *L);
        std::vector<Buf> solo (26, Buf (x.size(), 0.0f));
        const choir::Each each = [&] (int i, int at, const std::vector<float>& v)
        {
            for (int k = 0; k < (int) v.size(); ++k)
                if (at + k >= 0 && at + k < (int) x.size()) solo[(size_t) i][(size_t) (at + k)] += v[(size_t) k];
        };
        bool glued = L->pieces.size() > 1;
        for (int k = 0; k < (int) L->pieces.size(); ++k)
        {
            glued = glued && L->pieces[(size_t) k].before == (k > 0) && L->pieces[(size_t) k].after == (k + 1 < (int) L->pieces.size());
            choir::sing (*L, s, c, k, 2, nullptr, &each);
        }
        double worst = 0;
        for (auto& v : solo)
        {
            // el momento mas callado cerca de cada union contra los momentos callados de cualquier otra silaba
            std::vector<double> quiet;
            const auto least = [&v] (double t0, double t1)
            {
                double m = 0;
                for (double t = t0; t < t1; t += 0.006) m = std::min (m, rmsDb (v, t, t + 0.012));
                return m;
            };
            for (double t = 1.0; t < 13; t += 0.59) quiet.push_back (least (t, t + 0.59));
            std::sort (quiet.begin(), quiet.end());
            for (size_t k = 1; k < L->pieces.size(); ++k)
            {
                const double t = L->pieces[k].a * L->hop / SR;
                worst = std::min (worst, least (t - 0.15, t + 0.15) - quiet[2]);
            }
        }
        check ("En las uniones de una frase larga nadie deja huecos", glued && worst > -8,
               juce::String ((int) L->pieces.size()) + " tramos, " + juce::String (worst, 1) + " dB");
    }
    // ---- en los soplos el oido puede creer que oye notitas: el coro no las canta
    {
        const auto x = voice ({ { 0, 0.3, 0, false },
                                { 64, 1.0, 1, false },
                                { 0, 0.12, 0.02, true },
                                { 81, 0.035, 0.01, false },
                                { 0, 0.09, 0.02, true },
                                { 83, 0.04, 0.012, false },
                                { 0, 0.10, 0.02, true },
                                { 64, 1.0, 1, false },
                                { 0, 0.3, 0, false } });
        const auto L = choir::listen (x.data(), (int) x.size(), SR);
        int real = 0, ghosts = 0;
        for (auto& w : L->notes)
            if (w.pitched) (std::abs (w.center - 64) < 0.5f ? real : ghosts) += 1;
        check ("Los soplos no se cantan", real >= 2 && ghosts == 0, juce::String (real) + " notas y " + juce::String (ghosts) + " fantasmas");
    }
    // ---- avisa si la pista trae varias voces a la vez
    {
        auto x = voice ({ { 0, 0.3, 0, false }, { 64, 1.2, 1, false }, { 62, 1.2, 1, false }, { 60, 1.2, 1, false }, { 0, 0.3, 0, false } }),
             y = voice ({ { 0, 0.3, 0, false }, { 59.4, 0.9, 1, false }, { 56.8, 1.3, 1, false }, { 53.3, 1.4, 1, false }, { 0, 0.3, 0, false } });
        const auto one = choir::listen (x.data(), (int) x.size(), SR);
        for (size_t i = 0; i < x.size(); ++i) x[i] = 0.5f * (x[i] + y[i]);
        const auto two = choir::listen (x.data(), (int) x.size(), SR);
        check ("Distingue una voz sola de dos a la vez", one->alone > 0.95f && two->alone < 0.93f,
               juce::String (one->alone, 3) + " y " + juce::String (two->alone, 3));
    }
    // ---- la sala no tiene ecos metalicos: su espectro no tiene picos que sobresalgan
    {
        choir::Hall h;
        h.prepare (SR, 1, 1.0f);
        std::vector<float> l (4800, 0.0f), r = l, ol ((size_t) (4800 + h.tail()), 0.0f), orr = ol;
        l[0] = r[0] = 1;
        h.run (l.data(), r.data(), 4800, ol.data(), orr.data());
        double early = 0, late = 0;
        for (size_t i = 0; i < ol.size(); ++i) (i < (size_t) (0.3 * SR) ? early : late) += ol[i] * ol[i];
        // parecido consigo misma: una sala con ecos fijos se repite
        double top = 0;
        const int from = (int) (0.12 * SR), len = (int) (0.35 * SR);
        double e0 = 0;
        for (int i = 0; i < len; ++i) e0 += ol[(size_t) (from + i)] * ol[(size_t) (from + i)];
        for (int d = 140; d < 4800; ++d)
        {
            double s = 0, e1 = 0;
            for (int i = 0; i < len; i += 2)
                s += ol[(size_t) (from + i)] * ol[(size_t) (from + i + d)], e1 += ol[(size_t) (from + i + d)] * ol[(size_t) (from + i + d)];
            top = std::max (top, std::abs (s) / std::sqrt (e0 / 2 * e1 + 1e-20));
        }
        check ("La sala no se repite (no suena a lata)", top < 0.16, "repeticion " + juce::String (top, 3));
        check ("La sala se apaga y no se oye igual en los dos oidos", late < early && alike (ol, orr) < 0.75,
               juce::String (10 * std::log10 (late / early), 1) + " dB");
    }

    // ---- el plugin
    TopChoirProcessor p;
    p.prepareToPlay (SR, 512);
    {
        FakeHead h;
        const auto o = run (p, h, 24000, &src);
        float d = 0;
        for (size_t i = 0; i < 24000; ++i) d = std::max (d, std::abs (o.l[i] - src[i]));
        check ("Sin voz cargada la pista pasa igual, muestra a muestra", d == 0);
    }
    // TRANSFERIR: 1.5 s despues del comienzo de la cancion
    const juce::int64 at = 72000;
    {
        FakeHead h;
        h.pos = at;
        p.setTransfer (true);
        run (p, h, N + 512, &src, at);
        h.playing = false;
        run (p, h, 8192);
        juce::Thread::sleep (120);
        const bool idle = p.waitUntilIdle (60000);
        check ("Transferir se detiene solo y el coro se canta solo",
               idle && p.status.load() == TopChoirProcessor::Ready && p.getShow() != nullptr && p.getShow()->complete, p.notice);
        check ("La voz queda anclada en su sitio de la cancion", p.hasVoice() && std::abs (p.getOrigin() - (double) at) < 2,
               juce::String (p.getOrigin()));
        check ("El tono se detecta y se pone solo", (int) p.value ("key") == p.guess.key && p.keyIsAuto(), "tono " + juce::String (p.guess.key));
    }
    p.setValue ("key", 9);
    p.setValue ("scale", 1);
    p.keyTouched();
    plain (p, 1, 6);
    p.waitUntilIdle (60000);
    auto song = [&] (bool withLead = false)
    {
        p.setValue ("lead_on", withLead ? 1.0f : 0.0f);
        FakeHead h;
        h.pos = at - 4800;
        run (p, h, 4800, &src, at); // que las perillas lleguen a su sitio
        h.pos = at;
        return run (p, h, N + (int) SR, &src, at);
    };
    {
        const auto o = song();
        check ("Suena con la cancion, en su sitio", finite (o) && rmsDb (o.l, a0, a1) > -40 && rmsDb (o.l, a0, a1) > rmsDb (o.l, 0, 0.2) + 25,
               juce::String (rmsDb (o.l, a0, a1), 1) + " dB");
        const double lv =
            10 * std::log10 (0.5 * (std::pow (10, rmsDb (o.l, a0, a1) / 10) + std::pow (10, rmsDb (o.r, a0, a1) / 10))) - rmsDb (src, a0, a1);
        check ("A 0 dB suena tan fuerte como tu voz", std::abs (lv) < 4.5, juce::String (lv, 1) + " dB");
        const auto w = song (true);
        double d = 0;
        for (int i = (int) (a0 * SR); i < (int) (a1 * SR); ++i)
            d = std::max (d, (double) std::abs (w.l[(size_t) i] - o.l[(size_t) i] - src[(size_t) i]));
        check ("'Tu voz' suma tu pista tal cual", d < 2e-4, juce::String (d, 6));
        double diff = 0, sum = 0;
        for (int i = (int) (a0 * SR); i < (int) (a1 * SR); ++i)
            diff += std::pow (o.l[(size_t) i] - o.r[(size_t) i], 2), sum += std::pow (o.l[(size_t) i] + o.r[(size_t) i], 2);
        check ("El coro es ancho", diff > 0.2 * sum, juce::String (10 * std::log10 (diff / sum), 1) + " dB");
        p.setValue ("stereo", 0);
        const auto m = song();
        double e = 0;
        for (size_t i = 0; i < m.l.size(); ++i) e = std::max (e, (double) std::abs (m.l[i] - m.r[i]));
        check ("En mono los dos lados son iguales", e < 1e-5 && rmsDb (m.l, a0, a1) > -45, juce::String (e, 7));
        p.setValue ("stereo", 1);
    }
    auto only = [&] (int part)
    {
        for (int k = 0; k < choir::numParts; ++k) p.setValue (TopChoirProcessor::partParam (k), k == part ? 1.0f : 0.0f);
        p.waitUntilIdle (60000);
        const auto o = song();
        Buf m (o.l.size());
        for (size_t i = 0; i < m.size(); ++i) m[i] = o.l[i] + o.r[i];
        return m;
    };
    {
        struct Want
        {
            int part;
            double first, second;
        };
        for (const auto& w :
             { Want{ choir::Unison, 69, 64 }, Want{ choir::OctUp, 81, 76 }, Want{ choir::OctDown, 57, 52 }, Want{ choir::ThirdUp, 73, 68 },
               Want{ choir::ThirdDown, 66, 61 }, Want{ choir::FifthUp, 76, 71 }, Want{ choir::FifthDown, 62, 57 } })
        {
            const auto m = only (w.part);
            double worst = 99;
            for (int k = 0; k < 2; ++k)
            {
                const double t0 = k ? b0 : a0, t1 = k ? b1 : a1, n = k ? w.second : w.first, me = around (m, n, t0, t1);
                worst = std::min ({ worst, me - around (m, n + 1.5, t0, t1), me - around (m, n - 1.5, t0, t1) });
            }
            check ((juce::String ("Canta su nota: ") + choir::partInfo (w.part).tag).toRawUTF8(), worst > 9,
                   juce::String (worst, 1) + " dB sobre las vecinas");
        }
    }
    // ---- exportar
    for (int k = 0; k < choir::numParts; ++k) p.setValue (TopChoirProcessor::partParam (k), k == 0 || k == 2 || k == 3 ? 1.0f : 0.0f);
    p.setValue ("singers", 9);
    p.waitUntilIdle (60000);
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("TopChoirTest");
    dir.deleteRecursively();
    dir.createDirectory();
    {
        p.alignToSong = false;
        const auto f = p.writeFiles (dir, "prueba");
        check ("Exporta el coro y una pista por voz", f.mix.existsAsFile() && f.parts.size() == 3, juce::String ((int) f.parts.size()));
        const auto mix = readWav (f.mix);
        LR sum{ Buf (mix.l.size(), 0.0f), Buf (mix.l.size(), 0.0f) };
        bool len = true;
        for (auto& q : f.parts)
        {
            const auto x = readWav (q.second);
            len = len && x.l.size() == mix.l.size();
            for (size_t i = 0; i < std::min (x.l.size(), mix.l.size()); ++i) sum.l[i] += x.l[i], sum.r[i] += x.r[i];
        }
        double e = 0;
        for (size_t i = 0; i < mix.l.size(); ++i)
            e = std::max ({ e, (double) std::abs (sum.l[i] - mix.l[i]), (double) std::abs (sum.r[i] - mix.r[i]) });
        check ("Las voces sueltas suman exactamente el coro", len && e < 2e-6, juce::String (e, 8));
        const auto live = song();
        double num = 0, d1 = 0, d2 = 0;
        for (int i = 9600; i < std::min (N, (int) mix.l.size()); ++i)
            num += (double) live.l[(size_t) i] * mix.l[(size_t) i], d1 += std::pow (live.l[(size_t) i], 2), d2 += std::pow (mix.l[(size_t) i], 2);
        const double c = num / std::sqrt (d1 * d2 + 1e-20), g = 10 * std::log10 (d2 / d1);
        check ("Lo exportado es lo que suena", c > 0.999 && std::abs (g) < 0.15,
               "parecido " + juce::String (c, 5) + ", " + juce::String (g, 2) + " dB");
        p.alignToSong = true;
        const auto al = readWav (p.writeFiles (dir, "alineado").mix);
        check ("Alineado: empieza en el compas 1 de la cancion", al.l.size() == mix.l.size() + (size_t) at,
               juce::String ((int) al.l.size() - (int) mix.l.size()));
        const auto s = p.writeSingers (dir, "gente");
        bool all = s.size() == 9;
        for (auto& q : s) all = all && rmsDb (readWav (q).l) > -60;
        check ("Cada cantante en su archivo", all, juce::String ((int) s.size()));
        p.prepareFiles();
        p.waitUntilIdle (60000);
        const auto old = p.getFiles();
        check ("Los archivos para arrastrar se preparan solos", p.filesReady() && old.mix.existsAsFile() && old.parts.size() == 3);
        p.setValue ("room", 5);
        check ("Si mueves algo, dejan de servir", ! p.filesReady());
        p.prepareFiles();
        p.waitUntilIdle (60000);
        check ("Los que nadie uso no se quedan en la carpeta", p.filesReady() && (old.mix == p.getFiles().mix || ! old.mix.existsAsFile()));
        for (auto& q : p.getFiles().parts) q.second.deleteFile();
        p.getFiles().mix.deleteFile();
    }
    // ---- guardar y abrir el proyecto
    {
        p.moveSinger (2, -0.4f, 0.9f);
        p.otherPeople (3);
        p.waitUntilIdle (60000);
        juce::MemoryBlock st;
        p.getStateInformation (st);
        const auto ref = song();
        TopChoirProcessor q;
        q.prepareToPlay (SR, 512);
        q.setStateInformation (st.getData(), (int) st.getSize());
        const bool idle = q.waitUntilIdle (60000);
        const auto s = q.settingsNow();
        check ("El proyecto guarda la voz, la gente y los sitios", idle && q.hasVoice() && q.people() == 4 &&
                                                                       std::abs (s.spot[2].first + 0.4f) < 1e-4f && s == p.settingsNow() &&
                                                                       std::abs (q.getOrigin() - (double) at) < 1);
        q.setValue ("lead_on", 0);
        FakeHead h;
        h.pos = at - 4800;
        run (q, h, 4800, &src, at);
        h.pos = at;
        const auto o = run (q, h, N, &src, at);
        double num = 0, d1 = 0, d2 = 0;
        for (int i = 9600; i < N; ++i)
            num += (double) o.l[(size_t) i] * ref.l[(size_t) i], d1 += std::pow (o.l[(size_t) i], 2), d2 += std::pow (ref.l[(size_t) i], 2);
        check ("Al abrirlo suena igual", num / std::sqrt (d1 * d2 + 1e-20) > 0.99, juce::String (num / std::sqrt (d1 * d2 + 1e-20), 4));
        {
            // exportar la cancion nada mas abrirla: el DAW va mas rapido que el reloj y el plugin tiene que esperar a su coro
            TopChoirProcessor w;
            w.setNonRealtime (true);
            w.prepareToPlay (SR, 512);
            w.setStateInformation (st.getData(), (int) st.getSize());
            w.setValue ("lead_on", 0);
            FakeHead g;
            g.pos = at;
            const auto x = run (w, g, N, &src, at);
            double c = 0, e1 = 0, e2 = 0;
            for (int i = 9600; i < N; ++i)
                c += (double) x.l[(size_t) i] * ref.l[(size_t) i], e1 += std::pow (x.l[(size_t) i], 2), e2 += std::pow (ref.l[(size_t) i], 2);
            check ("Al exportar la cancion recien abierta, el coro no falta", c / std::sqrt (e1 * e2 + 1e-20) > 0.99,
                   juce::String (c / std::sqrt (e1 * e2 + 1e-20), 4));
        }
        const int n0 = (int) st.getSize();
        q.setStateInformation (st.getData(), n0 / 2);
        q.setStateInformation ("basura que no es", 16);
        check ("Un proyecto danado no lo tumba", q.waitUntilIdle (60000));
        p.otherPeople (-3);
        p.sendHome (-1);
    }
    // ---- proyecto de la version 1
    {
        const auto f = dir.getChildFile ("vieja.wav");
        {
            juce::WavAudioFormat w;
            std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
            std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (os.get(), 44100, 1, 24, {}, 0));
            os.release();
            const auto v = voice ({ { 60, 0.2, 0, false }, { 60, 1.0, 1, false }, { 60, 0.2, 0, false } }, 44100);
            const float* c[1]{ v.data() };
            wr->writeFromFloatArrays (c, 1, (int) v.size());
        }
        juce::ValueTree t ("TopChoir");
        auto prm = [&t] (const char* id, float v)
        {
            juce::ValueTree n ("PARAM");
            n.setProperty ("id", id, nullptr);
            n.setProperty ("value", v, nullptr);
            t.appendChild (n, nullptr);
        };
        prm ("model", 0);
        prm ("key", 0);
        prm ("scale", 1);
        prm ("third_up", 1);
        prm ("unison", 1);
        t.setProperty ("voiceFile", f.getFullPathName(), nullptr);
        t.setProperty ("choirFile", "nada", nullptr);
        juce::MemoryBlock mb;
        juce::AudioProcessor::copyXmlToBinary (*t.createXml(), mb);
        TopChoirProcessor q;
        q.prepareToPlay (SR, 512);
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool idle = q.waitUntilIdle (60000);
        check ("Abre los proyectos de la version 1",
               idle && q.hasVoice() && (int) q.value ("model") == 0 && q.value ("third_up") > 0.5f && (int) q.value ("singers") == 12 &&
                   (int) q.value ("key") == 0 && ! q.keyIsAuto(),
               juce::String (q.value ("singers")));
        q.setFollow (true);
        q.setValue ("lead_on", 0);
        q.waitUntilIdle (20000);
        FakeHead h;
        const auto o = run (q, h, 72000);
        check ("Voz de 44.1 en una cancion de 48: misma nota y mismo tiempo",
               around (o.l, 60, 0.35, 1.05) > around (o.l, 61.5, 0.35, 1.05) + 8 && rmsDb (o.l, 0.35, 1.05) > -45,
               juce::String (rmsDb (o.l, 0.35, 1.05), 1) + " dB");
    }
    // ---- escuchar con el DAW parado
    {
        p.setValue ("lead_on", 1);
        p.waitUntilIdle (60000);
        FakeHead h;
        h.playing = false;
        p.startPreview (0);
        const auto o = run (p, h, (int) (1.5 * SR));
        check ("Se oye dentro del plugin con el DAW parado", rmsDb (o.l, a0, a1) > -35 && p.previewing.load(),
               juce::String (rmsDb (o.l, a0, a1), 1) + " dB");
        p.stopPreview();
        run (p, h, 4096);
        const auto q = run (p, h, 4096);
        check ("Y se para del todo", ! p.previewing.load() && rmsDb (q.l) < -120);
        p.loopFrom.store (0.5 * SR);
        p.loopTo.store (0.9 * SR);
        p.startPreview (0.5 * SR);
        run (p, h, (int) (1.7 * SR));
        const double pos = p.playPos.load() / SR;
        check ("Repite el trozo elegido", p.previewing.load() && pos > 0.49 && pos < 0.92, juce::String (pos, 2) + " s");
        p.loopFrom.store (-1);
        p.loopTo.store (-1);
        p.startPreview (N - 9600);
        run (p, h, (int) (9 * SR));
        check ("Al final se detiene solo", ! p.previewing.load());
    }
    // ---- el DAW manda bloques de cualquier tamano, y la cancion puede ir a otra frecuencia
    {
        TopChoirProcessor q;
        q.prepareToPlay (SR, 512);
        plain (q, 7, 8);
        q.setValue ("lead_on", 0);
        q.loadVoice ({ src }, SR, 0, "Voz", true);
        q.waitUntilIdle (60000);
        const auto play = [&] (bool any)
        {
            FakeHead h;
            LR o;
            juce::Random r (4);
            q.setPlayHead (&h);
            while (h.pos < N)
            {
                const int n = any ? 1 + r.nextInt (r.nextBool() ? 40 : 1900) : 512;
                juce::AudioBuffer<float> b (2, n);
                b.clear();
                juce::MidiBuffer m;
                q.processBlock (b, m);
                o.l.insert (o.l.end(), b.getReadPointer (0), b.getReadPointer (0) + n);
                o.r.insert (o.r.end(), b.getReadPointer (1), b.getReadPointer (1) + n);
                h.pos += n;
            }
            q.setPlayHead (nullptr);
            return o;
        };
        play (false);
        const auto x = play (false), y = play (true);
        double d = 0, e = 0;
        for (int i = (int) (a0 * SR); i < (int) (b1 * SR); ++i)
            d += std::pow (x.l[(size_t) i] - y.l[(size_t) i], 2), e += std::pow (x.l[(size_t) i], 2);
        check ("Con bloques de cualquier tamano suena lo mismo", 10 * std::log10 (d / e + 1e-12) < -40,
               juce::String (10 * std::log10 (d / e + 1e-12), 1) + " dB");
        q.prepareToPlay (96000, 512);
        q.waitUntilIdle (60000);
        FakeHead h;
        const auto z = run (q, h, 2 * N);
        check ("En una cancion a 96 kHz da la misma nota en su sitio",
               around (z.l, 69, a0, a1, 96000) > around (z.l, 63, a0, a1, 96000) + 25 &&
                   rmsDb (z.l, a0, a1, 96000) > rmsDb (z.l, 1.75, 2.2, 96000) + 10,
               juce::String (around (z.l, 69, a0, a1, 96000) - around (z.l, 63, a0, a1, 96000), 1) + " dB");
    }
    // ---- transferir otra parte se suma
    {
        const auto more = voice ({ { 66, 0.9, 1, false }, { 0, 0.1, 0, false } });
        const juce::int64 at2 = at - 60000;
        FakeHead h;
        h.pos = at2;
        p.setTransfer (true);
        run (p, h, (int) more.size(), &more, at2);
        h.playing = false;
        run (p, h, 8192);
        juce::Thread::sleep (120);
        p.waitUntilIdle (60000);
        check ("Transferir otra parte no borra la primera",
               std::abs (p.getOrigin() - (double) at2) < 2 && p.getVoice()->size() >= N + 60000 - 1024 && p.getShow()->lead->notes.size() >= 3,
               juce::String (p.getVoice()->size()) + " muestras");
    }
    // ---- avisos y cosas raras
    {
        TopChoirProcessor q;
        q.prepareToPlay (SR, 512);
        q.setTransfer (true);
        q.setTransfer (false);
        check ("Transferir sin sonido avisa", q.notice.isNotEmpty() && ! q.hasVoice(), q.notice);
        juce::Random r (9);
        int bad = 0;
        const std::vector<std::pair<const char*, Buf>> odd{ { "una muestra", Buf (1, 0.5f) },
                                                            { "muy corta", Buf (900, 0.3f) },
                                                            { "silencio", Buf (48000, 0.0f) },
                                                            { "ruido",
                                                              [&]
                                                              {
                                                                  Buf b (60000);
                                                                  for (auto& v : b) v = r.nextFloat() - 0.5f;
                                                                  return b;
                                                              }() },
                                                            { "pitido",
                                                              [&]
                                                              {
                                                                  Buf b (60000);
                                                                  for (size_t i = 0; i < b.size(); ++i) b[i] = 0.8f * (float) std::sin (i * 0.05);
                                                                  return b;
                                                              }() },
                                                            { "continua", Buf (50000, 0.7f) },
                                                            { "golpes",
                                                              [&]
                                                              {
                                                                  Buf b (60000, 0.0f);
                                                                  for (size_t i = 0; i < b.size(); i += 9000) b[i] = 1.0f;
                                                                  return b;
                                                              }() },
                                                            { "muy fuerte",
                                                              [&]
                                                              {
                                                                  auto b = src;
                                                                  for (auto& v : b) v *= 30;
                                                                  return b;
                                                              }() },
                                                            { "bajito", [&]
                                                              {
                                                                  auto b = src;
                                                                  for (auto& v : b) v *= 0.002f;
                                                                  return b;
                                                              }() } };
        for (const auto& o : odd)
            for (double rate : { 48000.0, 22050.0, 96000.0 })
            {
                q.loadVoice ({ o.second }, rate, 0, o.first, true);
                const bool idle = q.waitUntilIdle (60000);
                FakeHead h;
                const auto x = run (q, h, 48000);
                if (! idle || ! finite (x, 60.0f))
                {
                    ++bad;
                    std::printf ("   mal: %s a %.0f\n", o.first, rate);
                }
            }
        check ("Audios raros: nada se rompe", bad == 0);
        q.clearVoice();
        q.waitUntilIdle (20000);
        FakeHead h;
        const auto x = run (q, h, 19200, &src);
        float d = 0;
        for (size_t i = 4096; i < 19200; ++i) d = std::max (d, std::abs (x.l[i] - src[i]));
        check ("Al quitar la voz, la pista vuelve a pasar igual", ! q.hasVoice() && d < 1e-6f);
        for (int k = 0; k < choir::numParts; ++k) q.setValue (TopChoirProcessor::partParam (k), 0);
        q.loadVoice ({ src }, SR, 0, "Voz", true);
        check ("Sin ninguna voz encendida no se cae", q.waitUntilIdle (60000) && q.getShow()->cast.singers.empty());
    }
    // ---- cambios bruscos de perillas mientras suena: sin chasquidos
    {
        p.setValue ("lead_on", 0);
        plain (p, 7, 16);
        for (int k = 0; k < choir::numParts; ++k) p.setValue (TopChoirProcessor::partParam (k), k == 0 ? 1.0f : 0.0f);
        p.waitUntilIdle (60000);
        FakeHead h;
        h.pos = at;
        LR o;
        auto more = [&] (int n)
        {
            const auto x = run (p, h, n);
            o.l.insert (o.l.end(), x.l.begin(), x.l.end());
        };
        more (24576);
        const size_t from = o.l.size();
        for (int k = 0; k < 12; ++k)
        {
            p.setValue ("bright", k % 2 ? -100.0f : 100.0f);
            p.setValue ("width", k % 3 ? 0.0f : 150.0f);
            p.setValue ("mic", (float) (k % 5));
            p.setValue ("room", k % 2 ? 0.0f : 100.0f);
            p.setValue ("lv_unison", k % 2 ? -24.0f : 6.0f);
            more (2048);
        }
        double jump = 0, usual = 0;
        for (size_t i = 2; i < o.l.size(); ++i)
        {
            const double d = std::abs (o.l[i] - 2 * o.l[i - 1] + o.l[i - 2]);
            (i < from ? usual : jump) = std::max (i < from ? usual : jump, d);
        }
        check ("Mover perillas de golpe no hace chasquidos", jump < usual * 4.5, juce::String (jump, 4) + " contra " + juce::String (usual, 4));
        plain (p, 7, 16);
        p.setValue ("width", 100);
        p.setValue ("mic", 1);
        p.setValue ("lv_unison", 0);
    }
    // ---- el audio en su propio hilo mientras todo cambia
    {
        TopChoirProcessor q;
        q.prepareToPlay (SR, 256);
        q.loadVoice ({ src }, SR, 0, "Voz", true);
        q.waitUntilIdle (60000);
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
                    if (! (b.getMagnitude (0, 256) < 12.0f)) bad = true;
                    ++blocks;
                    std::this_thread::sleep_for (std::chrono::microseconds (300));
                }
                q.setPlayHead (nullptr);
            });
        juce::Random r (5);
        juce::MemoryBlock st;
        q.getStateInformation (st);
        for (int k = 0; k < 140; ++k)
        {
            switch (r.nextInt (10))
            {
                case 0: q.applyStyle (r.nextInt (8)); break;
                case 1: q.setValue ("singers", (float) (2 + r.nextInt (20))); break;
                case 2: q.setValue (TopChoirProcessor::partParam (r.nextInt (7)), r.nextBool() ? 1.0f : 0.0f); break;
                case 3: playing = r.nextBool(); break;
                case 4: q.startPreview (r.nextFloat() * (float) SR); break;
                case 5: q.setTransfer (! q.isTransferring()); break;
                case 6: q.moveSinger (r.nextInt (12), r.nextFloat() * 2 - 1, r.nextFloat()); break;
                case 7:
                    if (k % 4 == 0) q.setStateInformation (st.getData(), (int) st.getSize());
                    break;
                case 8: q.prepareFiles(); break;
                default: q.setValue ("loose", r.nextFloat() * 100); break;
            }
            juce::Thread::sleep (r.nextInt (25));
            q.waitUntilIdle (1);
        }
        q.setTransfer (false);
        const bool idle = q.waitUntilIdle (60000);
        stop = true;
        audio.join();
        check ("Todo cambia con el audio andando y nada falla", idle && ! bad.load() && blocks.load() > 100,
               juce::String (blocks.load()) + " bloques");
        for (auto& f : q.getFiles().parts) f.second.deleteFile();
        q.getFiles().mix.deleteFile();
    }
    // ---- la ventana
    {
        TopChoirProcessor q;
        q.prepareToPlay (SR, 512);
        {
            TopChoirEditor e (q);
            for (int i = 0; i < 40; ++i) e.tickNow();
            auto im = e.createComponentSnapshot (e.getLocalBounds());
            check ("La ventana abre sin voz y dice que hacer", im.isValid() && e.getStage().count() == choir::styles()[7].singers);
        }
        q.loadVoice ({ src }, SR, 0, "Voz", true);
        q.waitUntilIdle (60000);
        TopChoirEditor e (q);
        for (int w : { 1120, 1280, 1920 })
        {
            e.setSize (w, w * 800 / 1280);
            for (int i = 0; i < 60; ++i) e.tickNow();
            bool in = true;
            auto& s = e.getStage();
            for (int i = 0; i < s.count(); ++i)
            {
                const auto a = s.placeOf (i);
                in = in && a.x > s.leftEdge && a.x < s.rightEdge && a.y > 120 && a.y < s.getHeight();
            }
            check ("La gente cabe entre los paneles", in && e.createComponentSnapshot (e.getLocalBounds()).isValid(), juce::String (w) + " de ancho");
        }
        e.setSize (1280, 800);
        e.tickNow();
        auto& s = e.getStage();
        // arrastrar a una persona: queda donde la sueltas
        {
            const auto a = s.placeOf (3);
            const juce::Point<float> up (a.x, a.y - 40), to (760, 420);
            s.mouseMove (mouse (s, up, up, {}));
            s.mouseDown (mouse (s, up, up));
            s.mouseDrag (mouse (s, to, up, juce::ModifierKeys::leftButtonModifier, 1, true));
            s.mouseUp (mouse (s, to, up, juce::ModifierKeys::leftButtonModifier, 1, true));
            q.waitUntilIdle (60000);
            e.tickNow();
            int moved = -1;
            for (int i = 0; i < choir::maxSingers; ++i)
                if (! std::isnan (q.settingsNow().spot[(size_t) i].first)) moved = i;
            const auto p2 = moved >= 0 ? s.placeOf (moved) : juce::Point<float>();
            check ("Arrastrar a alguien lo deja donde lo sueltas",
                   moved >= 0 && std::abs (p2.x - (to.x + s.placeOf (moved).x - p2.x)) < 60 && q.anyMoved(),
                   juce::String (p2.x, 0) + ", " + juce::String (p2.y, 0));
            q.sendHome (-1);
            check ("Y se puede devolver a su sitio", ! q.anyMoved());
        }
        q.waitUntilIdle (60000);
        for (int i = 0; i < 200; ++i) e.tickNow();
        const int before = s.paints;
        for (int i = 0; i < 200; ++i) e.tickNow();
        check ("En reposo la ventana no se redibuja", s.paints == before);
        for (int k = 0; k < choir::numParts; ++k) q.setValue (TopChoirProcessor::partParam (k), 1);
        q.setValue ("singers", 48);
        e.tickNow();
        check ("48 personas y las siete voces",
               s.count() == 48 && e.createComponentSnapshot (e.getLocalBounds()).isValid() && q.waitUntilIdle (120000));
    }
    dir.deleteRecursively();
    std::printf (fails == 0 ? "TODAS LAS PRUEBAS OK (%d)\n" : "FALLARON %d de %d\n", fails == 0 ? total : fails, total);
    return fails == 0 ? 0 : 1;
}
