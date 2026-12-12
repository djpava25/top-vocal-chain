#include "ChoirEngine.h"
#include <climits>

namespace choir
{
const std::vector<ModelInfo>& models()
{
    //                   nombre        voces detune timing vibrato formante reverb decay tipo
    static const std::vector<ModelInfo> m {
        { "Gospel",          6,   12.0f, 26.0f, 0.25f, 0.9f, 0.24f, 2.4f, 2 },
        { "Pop",             4,    7.0f, 12.0f, 0.10f, 0.6f, 0.16f, 1.6f, 4 },
        { "Clasico",         8,   15.0f, 34.0f, 0.45f, 1.1f, 0.34f, 3.2f, 2 },
        { "Urbano",          3,    5.0f,  8.0f, 0.05f, 0.5f, 0.10f, 1.1f, 0 },
        { "Etereo",          8,   20.0f, 42.0f, 0.30f, 1.3f, 0.45f, 4.5f, 6 },
        { "Iglesia",        10,   14.0f, 38.0f, 0.35f, 1.0f, 0.40f, 4.0f, 3 },
        // publico de concierto: muchas voces, desafinadas, entrando tarde, en una arena grande
        { "Concierto",      24,   26.0f, 70.0f, 0.08f, 1.5f, 0.50f, 3.4f, 2, true },
    };
    return m;
}
int crowdModelIndex()
{
    for (size_t i = 0; i < models().size(); ++i) if (models()[i].crowd) return (int) i;
    return -1;
}
juce::StringArray modelNames() { juce::StringArray s; for (auto& m : models()) s.add (m.name); return s; }
const juce::StringArray& micNames()
{
    static const juce::StringArray s { "Tubo Clasico", "Condensador Estudio", "Ribbon", "Dinamico Broadcast", "Valvula Vintage" };
    return s;
}

// --- tono por muestra (periodo en muestras, 0 = sin voz) y nota cantada
struct Track { std::vector<float> period, midi; };

static Track trackPitch (const std::vector<float>& mono, double sr)
{
    const size_t N = mono.size();
    Track t; t.period.assign (N, 0.0f); t.midi.assign (N, 0.0f);
    tvc::PitchDetector det; det.prepare (sr);
    // 1) estimaciones del detector (una cada ~11 ms). El detector mira ~46 ms hacia atras: cada estimacion
    //    corresponde al centro de su ventana (media ventana antes)
    struct Est { double pos; float midi; bool voiced; };
    std::vector<Est> est;
    const double shift = sr * 0.023;
    for (size_t i = 0; i < N; ++i)
        if (det.push (mono[i]))
        {
            const bool v = det.isVoiced() && det.getFrequency() > 60.0f;
            est.push_back ({ (double) i - shift, v ? 69.0f + 12.0f * std::log2 (det.getFrequency() / 440.0f) : 0.0f, v });
        }
    const int E = (int) est.size();
    if (E == 0) return t;

    // 2) limpiar: errores de octava, notas sueltas de un instante y huecos cortos (son los que causan clics)
    for (int k = 0; k < E; ++k)
        if (est[(size_t) k].voiced)
        {
            std::vector<float> nb;
            for (int d = -3; d <= 3; ++d) if (d != 0 && k + d >= 0 && k + d < E && est[(size_t) (k + d)].voiced) nb.push_back (est[(size_t) (k + d)].midi);
            if (nb.size() >= 2)
            {
                std::nth_element (nb.begin(), nb.begin() + (long) nb.size() / 2, nb.end());
                const float med = nb[nb.size() / 2];
                float& m = est[(size_t) k].midi;
                if (std::abs (m - 12.0f - med) < 1.5f) m -= 12.0f;          // salto de octava hacia arriba
                else if (std::abs (m + 12.0f - med) < 1.5f) m += 12.0f;     // salto de octava hacia abajo
            }
        }
    {
        // mediana de 3 sobre los tramos con voz (quita picos de una sola estimacion)
        std::vector<float> m2 ((size_t) E);
        for (int k = 0; k < E; ++k)
        {
            m2[(size_t) k] = est[(size_t) k].midi;
            if (k > 0 && k + 1 < E && est[(size_t) (k - 1)].voiced && est[(size_t) k].voiced && est[(size_t) (k + 1)].voiced)
            {
                float a = est[(size_t) (k - 1)].midi, b = est[(size_t) k].midi, c = est[(size_t) (k + 1)].midi;
                m2[(size_t) k] = std::max (std::min (a, b), std::min (std::max (a, b), c));
            }
        }
        for (int k = 0; k < E; ++k) est[(size_t) k].midi = m2[(size_t) k];
    }
    // huecos sin voz de hasta 3 estimaciones (~35 ms) entre dos tramos con voz parecidos: se rellenan
    for (int k = 0; k < E; )
    {
        if (est[(size_t) k].voiced) { ++k; continue; }
        int e = k; while (e < E && ! est[(size_t) e].voiced) ++e;
        if (k > 0 && e < E && e - k <= 3 && std::abs (est[(size_t) (k - 1)].midi - est[(size_t) e].midi) < 3.0f)
            for (int j = k; j < e; ++j)
            {
                const float f = (float) (j - k + 1) / (float) (e - k + 1);
                est[(size_t) j].voiced = true;
                est[(size_t) j].midi = est[(size_t) (k - 1)].midi + f * (est[(size_t) e].midi - est[(size_t) (k - 1)].midi);
            }
        k = e;
    }
    // islas con voz de 1-2 estimaciones: falsas
    for (int k = 0; k < E; )
    {
        if (! est[(size_t) k].voiced) { ++k; continue; }
        int e = k; while (e < E && est[(size_t) e].voiced) ++e;
        if (e - k <= 2) for (int j = k; j < e; ++j) est[(size_t) j].voiced = false;
        k = e;
    }

    // 3) por muestra: la nota se interpola suave entre estimaciones (sin escalones cada 11 ms)
    for (int k = 0; k < E; ++k)
    {
        const double p0 = est[(size_t) k].pos, p1 = k + 1 < E ? est[(size_t) (k + 1)].pos : (double) N;
        const long long a = std::max (0LL, (long long) std::ceil (p0)), b = std::min ((long long) N, (long long) std::ceil (p1));
        // antes de la primera estimacion: se usa la primera
        const long long from = k == 0 ? 0 : a;
        const bool v0 = est[(size_t) k].voiced, v1 = k + 1 < E && est[(size_t) (k + 1)].voiced;
        for (long long i = from; i < b; ++i)
        {
            if (! v0) continue;
            float m = est[(size_t) k].midi;
            if (v1) { const double f = juce::jlimit (0.0, 1.0, ((double) i - p0) / std::max (1.0, p1 - p0)); m += (float) f * (est[(size_t) (k + 1)].midi - m); }
            t.midi[(size_t) i] = m;
            t.period[(size_t) i] = (float) (sr / (440.0 * std::pow (2.0, (m - 69.0) / 12.0)));
        }
    }
    return t;
}

// Nota de la escala mas cercana a lo cantado (por distancia real, no por redondeo)
static int nearestScaleNote (float midi, int key, int scale)
{
    const auto& mask = tvc::Scales::mask (scale);
    const int base = (int) std::floor (midi);
    int best = base; float bestD = 1.0e9f;
    for (int c = base - 6; c <= base + 7; ++c)
        if (mask[(size_t) ((c - key + 120) % 12)] && std::abs ((float) c - midi) < bestD) { bestD = std::abs ((float) c - midi); best = c; }
    return best;
}

// Intervalo diatonico: cuantos semitonos hay que mover la nota de la escala 'note' para subir/bajar 'steps' grados
static float diatonicFrom (int note, int key, int scale, int steps)
{
    const auto& mask = tvc::Scales::mask (scale);
    int target = note, moved = 0;
    const int dir = steps > 0 ? 1 : -1;
    while (moved < std::abs (steps)) { target += dir; if (mask[(size_t) ((target - key + 120) % 12)]) ++moved; }
    return (float) (target - note);
}

// Desplazamiento de la armonia para cada muestra. Antes cambiaba en seco cada vez que el vibrato cruzaba la
// frontera entre dos notas (la armonia "temblaba" entre dos intervalos y se oian golpes). Ahora:
//  - la nota solo cambia si lo cantado se aleja mas de 0.7 semitonos de la nota actual (histeresis)
//  - el cambio de intervalo se desliza en ~15 ms
static std::vector<float> harmonyShift (const Track& tr, int key, int scale, int steps, double sr)
{
    const size_t N = tr.midi.size();
    std::vector<float> sh (N, 0.0f);
    int note = INT_MIN; float target = 0.0f, cur = 0.0f, firstTarget = 0.0f; bool first = true; size_t firstIdx = 0;
    const float glide = 1.0f - std::exp (-1.0f / (float) (sr * 0.015));
    for (size_t i = 0; i < N; ++i)
    {
        if (tr.period[i] > 0.0f)
        {
            const float m = tr.midi[i];
            if (note == INT_MIN || std::abs (m - (float) note) > 0.7f) note = nearestScaleNote (m, key, scale);
            target = diatonicFrom (note, key, scale, steps);
            if (first) { cur = firstTarget = target; first = false; firstIdx = i; }
        }
        cur += glide * (target - cur);
        sh[i] = cur;
    }
    // antes de la primera nota: el primer intervalo
    for (size_t i = 0; i < firstIdx; ++i) sh[i] = firstTarget;
    return sh;
}

int harmonyJumps (const juce::AudioBuffer<float>& voice, double sr, int key, int scale, int steps)
{
    std::vector<float> mono ((size_t) voice.getNumSamples());
    for (int i = 0; i < voice.getNumSamples(); ++i) mono[(size_t) i] = voice.getSample (0, i);
    const auto tr = trackPitch (mono, sr);
    const auto sh = harmonyShift (tr, key, scale, steps, sr);
    int jumps = 0, last = sh.empty() ? 0 : (int) std::lround (sh[0]);
    for (float v : sh) if ((int) std::lround (v) != last) { ++jumps; last = (int) std::lround (v); }
    return jumps;
}

// color del microfono elegido (EQ)
static void applyMic (juce::AudioBuffer<float>& out, double sr, int mic)
{
    for (int c = 0; c < out.getNumChannels(); ++c)
    {
        tvc::Biquad a, b, d, e;
        switch (mic)
        {
            case 0:  a.setLowShelf (sr, 180, 1.5f); b.setPeak (sr, 5000, 0.8, 2.0f); d.setHighShelf (sr, 12000, 1.5f); e.setHighPass (sr, 70, 0.707); break;   // tubo clasico
            case 1:  a.setIdentity(); b.setPeak (sr, 4500, 0.8, 1.0f); d.setHighShelf (sr, 10000, 1.0f); e.setHighPass (sr, 60, 0.707); break;              // condensador
            case 2:  a.setLowShelf (sr, 200, 2.0f); b.setPeak (sr, 3000, 0.7, -1.0f); d.setHighShelf (sr, 7000, -6.0f); e.setHighPass (sr, 50, 0.707); break;  // ribbon (oscuro)
            case 3:  a.setLowShelf (sr, 150, -2.0f); b.setPeak (sr, 5000, 1.0, 4.0f); d.setHighShelf (sr, 9000, -3.0f); e.setHighPass (sr, 120, 0.707); break; // dinamico
            default: a.setPeak (sr, 220, 0.9, 2.0f); b.setPeak (sr, 2500, 0.8, 1.0f); d.setHighShelf (sr, 9000, -2.0f); e.setHighPass (sr, 70, 0.707); break;  // valvula vintage
        }
        float* d0 = out.getWritePointer (c);
        for (int i = 0; i < out.getNumSamples(); ++i) d0[i] = e.process (d.process (b.process (a.process (d0[i]))));
    }
}

// el publico se oye desde lejos: sin graves de proximidad, con la "garra" de la gente gritando y sin brillo de cerca
static void applyArena (juce::AudioBuffer<float>& out, double sr)
{
    for (int c = 0; c < out.getNumChannels(); ++c)
    {
        tvc::Biquad hp, shout, far, air;
        hp.setHighPass (sr, 130, 0.707); shout.setPeak (sr, 2300, 0.9, 2.5f); far.setHighShelf (sr, 7500, -5.0f); air.setLowShelf (sr, 300, -1.5f);
        float* d0 = out.getWritePointer (c);
        for (int i = 0; i < out.getNumSamples(); ++i) d0[i] = air.process (far.process (shout.process (hp.process (d0[i]))));
    }
}

static void applyRoom (juce::AudioBuffer<float>& out, double sr, const ModelInfo& M, bool stereo)
{
    tvc::FdnReverb rev; rev.prepare (sr);
    rev.set (M.reverbType, M.crowd ? 45.0f : 25.0f, M.decay, M.crowd ? 0.95f : 0.7f, 0.45f, 0.5f, 0.75f, 180.0f, 9000.0f, 0.0f, stereo ? 1.0f : 0.0f);
    for (int i = 0; i < out.getNumSamples(); ++i)
    {
        float wl, wr;
        const float l = out.getSample (0, i), r = out.getSample (1, i);
        rev.process (l, r, wl, wr);
        out.setSample (0, i, l + wl * M.reverb);
        out.setSample (1, i, r + (stereo ? wr : wl) * M.reverb);
    }
}

static double rms (const juce::AudioBuffer<float>& b)
{
    double e = 0; for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) e += (double) b.getSample (c, i) * b.getSample (c, i);
    return std::sqrt (e / std::max (1, b.getNumChannels() * b.getNumSamples()));
}

// Murmullo del publico: ruido de mucha gente que sube cuando canta la voz y baja (sin apagarse) en los silencios
static juce::AudioBuffer<float> crowdAmbience (const std::vector<float>& mono, int length, double sr, bool stereo)
{
    juce::AudioBuffer<float> amb (2, length); amb.clear();
    const int n = (int) mono.size();
    // envolvente lenta de la voz (sube en 120 ms, cae en 700 ms)
    std::vector<float> env ((size_t) length, 0.0f);
    {
        const float up = 1.0f - std::exp (-1.0f / (float) (sr * 0.12)), down = 1.0f - std::exp (-1.0f / (float) (sr * 0.7));
        float e = 0, mx = 1.0e-6f;
        for (int i = 0; i < length; ++i)
        {
            const float x = i < n ? std::abs (mono[(size_t) i]) : 0.0f;
            e += (x > e ? up : down) * (x - e);
            env[(size_t) i] = e; mx = std::max (mx, e);
        }
        for (auto& v : env) v /= mx;
    }
    juce::Random rnd (777);
    for (int c = 0; c < 2; ++c)
    {
        tvc::Biquad hp, lp, body;
        hp.setHighPass (sr, 250, 0.707); lp.setLowPass (sr, 2600, 0.707); body.setPeak (sr, 700, 0.8, 3.0f);
        float b0 = 0, b1 = 0, b2 = 0;                       // ruido rosa (Paul Kellet, version corta)
        const float swellRate = 0.13f + 0.05f * (float) c, swellPhase = 1.7f * (float) c;
        float* d = amb.getWritePointer (c);
        for (int i = 0; i < length; ++i)
        {
            const float w = rnd.nextFloat() * 2.0f - 1.0f;
            b0 = 0.99765f * b0 + w * 0.0990460f; b1 = 0.96300f * b1 + w * 0.2965164f; b2 = 0.57000f * b2 + w * 1.0526913f;
            const float pink = (b0 + b1 + b2 + w * 0.1848f) * 0.25f;
            const float t = (float) i / (float) sr;
            const float swell = 0.85f + 0.15f * std::sin (6.2832f * swellRate * t + swellPhase);
            const float edge = std::min (1.0f, std::min (t / 1.0f, (float) (length - i) / (float) sr / 1.0f));   // entra y sale en 1 s
            d[i] = body.process (lp.process (hp.process (pink))) * (0.3f + 0.7f * env[(size_t) i]) * swell * edge;
        }
    }
    if (! stereo) { amb.addFrom (0, 0, amb, 1, 0, length); amb.applyGain (0, 0, length, 0.5f); amb.copyFrom (1, 0, amb, 0, 0, length); }
    return amb;
}

const char* crowdKindName (int kind)
{
    static const char* n[] { "hombre grave", "hombre", "mujer", "mujer aguda", "voz nasal", "voz ronca" };
    return n[juce::jlimit (0, 5, kind)];
}

std::vector<CrowdSinger> crowdCast (int model, int partIndex, bool unison)
{
    const auto& M = models()[(size_t) juce::jlimit (0, (int) models().size() - 1, model)];
    juce::Random r (4321 + model * 13 + partIndex * 101);
    auto range = [&r] (float a, float b) { return a + (b - a) * r.nextFloat(); };
    // reparte los tipos de persona: todos aparecen, en orden mezclado
    std::vector<int> kinds;
    for (int v = 0; v < M.voices; ++v) kinds.push_back (v % 6);
    for (int i = (int) kinds.size() - 1; i > 0; --i) std::swap (kinds[(size_t) i], kinds[(size_t) r.nextInt (i + 1)]);

    std::vector<CrowdSinger> cast;
    for (int v = 0; v < M.voices; ++v)
    {
        CrowdSinger p; p.kind = kinds[(size_t) v];
        float octChanceDown = 0, octChanceUp = 0;
        switch (p.kind)
        {
            case 0: p.formant = range (0.84f, 0.90f); p.chestDb = range (2.5f, 4.5f); p.chestHz = range (180, 260); p.presDb = range (-3.0f, 0.0f); p.breath = range (0.02f, 0.06f); octChanceDown = 0.8f; break;
            case 1: p.formant = range (0.90f, 0.97f); p.chestDb = range (1.0f, 3.0f);  p.chestHz = range (220, 320); p.presDb = range (-1.0f, 2.0f); p.breath = range (0.03f, 0.08f); octChanceDown = 0.4f; break;
            case 2: p.formant = range (1.08f, 1.16f); p.chestDb = range (-2.5f, 0.0f); p.chestHz = range (250, 350); p.presDb = range (1.5f, 4.0f);  p.presHz = range (2800, 3600); p.breath = range (0.05f, 0.12f); octChanceUp = 0.2f; break;
            case 3: p.formant = range (1.15f, 1.24f); p.chestDb = range (-4.0f, -1.5f); p.chestHz = range (280, 400); p.presDb = range (2.5f, 5.0f); p.presHz = range (3200, 4200); p.breath = range (0.10f, 0.22f); octChanceUp = 0.5f; break;
            case 4: p.formant = range (0.96f, 1.06f); p.nasalDb = range (4.0f, 7.0f); p.presDb = range (-2.0f, 1.0f); p.breath = range (0.02f, 0.05f); break;
            default: p.formant = range (0.88f, 0.98f); p.chestDb = range (0.5f, 2.5f); p.presDb = range (0.0f, 3.0f); p.presHz = range (1800, 2600); p.breath = range (0.12f, 0.25f); octChanceDown = 0.3f; break;
        }
        p.mouthHz = range (600, 1300); p.mouthDb = range (-3.0f, 3.0f);                        // color de las vocales de cada uno
        if (p.kind != 0 && p.kind != 1 && p.kind != 5) p.presHz = std::max (p.presHz, 2600.0f);
        else if (p.presHz == 3000) p.presHz = range (2200, 3200);
        if (unison)
        {
            const float o = r.nextFloat();
            if (o < octChanceDown) { p.octave = -12.0f; }
            else if (o < octChanceDown + octChanceUp) { p.octave = 12.0f; }
        }
        else r.nextFloat();
        p.offKey = r.nextFloat() < 0.25f ? range (20.0f, 45.0f) * (r.nextBool() ? 1.0f : -1.0f) : 0.0f;   // los que desafinan siempre
        if (r.nextFloat() < 0.35f) { p.vibCents = range (12.0f, 35.0f); p.vibRate = range (4.5f, 6.5f); }  // los que hacen vibrato
        else { p.vibCents = range (0.0f, 4.0f); p.vibRate = range (4.0f, 6.0f); }
        p.lateMs = r.nextFloat() < 0.2f ? range (40.0f, 90.0f) : 0.0f;                                   // los que entran tarde
        p.gain = 0.35f + 0.65f * r.nextFloat();
        p.cutoff = 2500.0f + r.nextFloat() * 6500.0f;                                                    // gente cerca y lejos
        p.drive = (0.7f + 1.0f * r.nextFloat()) * (p.kind == 5 ? 1.8f : 1.0f);                          // cuanto grita
        p.scoopDepth = -(15.0f + 55.0f * r.nextFloat());
        p.scoopMs = 30.0f + 60.0f * r.nextFloat();
        p.wanderRate = 0.08f + 0.3f * r.nextFloat(); p.wanderPhase = r.nextFloat() * 6.28f;
        p.pan = juce::jlimit (-1.0f, 1.0f, r.nextFloat() * 2.0f - 1.0f);
        cast.push_back (p);
    }
    return cast;
}

Result renderParts (const juce::AudioBuffer<float>& voice, double sr, const Settings& s,
                    std::atomic<float>& progress, const std::atomic<bool>& cancel)
{
    const int n = voice.getNumSamples();
    std::vector<float> mono ((size_t) n);
    for (int i = 0; i < n; ++i)
    {
        float v = 0; for (int c = 0; c < voice.getNumChannels(); ++c) v += voice.getSample (c, i);
        mono[(size_t) i] = v / (float) std::max (1, voice.getNumChannels());
    }
    progress = 0.02f;
    const auto tr = trackPitch (mono, sr);
    progress = 0.08f;

    const auto& M = models()[(size_t) juce::jlimit (0, (int) models().size() - 1, s.model)];
    float voicePeak = 0.05f; for (float v : mono) voicePeak = std::max (voicePeak, std::abs (v));
    // partes: (tipo, grados o semitonos)
    struct Part { bool diatonic; int amount; float gain; const char* name; const char* tag; };
    std::vector<Part> parts;
    if (s.includeUnison) parts.push_back ({ false, 0, 1.0f,   "Unísono",        "unisono" });
    if (s.octUp)     parts.push_back ({ false, 12, 0.7f,      "Octava arriba",  "octava_arriba" });
    if (s.octDown)   parts.push_back ({ false, -12, 0.8f,     "Octava abajo",   "octava_abajo" });
    if (s.thirdUp)   parts.push_back ({ true, 2, 0.85f,       "Tercera arriba", "tercera_arriba" });
    if (s.thirdDown) parts.push_back ({ true, -2, 0.85f,      "Tercera abajo",  "tercera_abajo" });
    if (s.fifthUp)   parts.push_back ({ true, 4, 0.8f,        "Quinta arriba",  "quinta_arriba" });
    if (s.fifthDown) parts.push_back ({ true, -4, 0.8f,       "Quinta abajo",   "quinta_abajo" });

    const int tail = (int) (sr * (M.decay + 0.5));
    const int length = n + tail;
    Result res;
    juce::Random rnd (1234 + s.model * 77);
    const int totalVoices = (int) parts.size() * M.voices;
    int done = 0;
    const int lat = [&] { toptune::Psola p; p.prepare (sr); return p.getLatency(); }();

    for (const auto& part : parts)
    {
        juce::AudioBuffer<float> out (2, length);
        out.clear();
        const auto shiftTrack = part.diatonic ? harmonyShift (tr, s.key, s.scale, part.amount, sr) : std::vector<float>();
        const auto cast = M.crowd ? crowdCast (s.model, (int) res.stems.size(), ! part.diatonic && part.amount == 0) : std::vector<CrowdSinger>();
        for (int v = 0; v < M.voices; ++v)
        {
            if (cancel.load()) return {};
            toptune::Psola ps; ps.prepare (sr);
            // cada cantante es distinto: afinacion, tiempo, formante, volumen, vibrato y lugar en el estereo
            const float det = (rnd.nextFloat() * 2.0f - 1.0f) * M.detuneCents;
            const int delay = (int) (sr * 0.001 * (3.0 + rnd.nextFloat() * M.timingMs));
            float formant = std::pow (2.0f, (rnd.nextFloat() * 2.0f - 1.0f) * M.formantSpread / 12.0f) * (part.amount >= 12 ? 0.94f : part.amount <= -12 ? 1.06f : 1.0f);
            float gain = part.gain * (0.75f + 0.25f * rnd.nextFloat()) / std::sqrt ((float) M.voices);
            const float vibRate = 4.8f + rnd.nextFloat() * 1.4f, vibPhase = rnd.nextFloat() * 6.28f;
            const float driftRate = 0.15f + rnd.nextFloat() * 0.3f, driftPhase = rnd.nextFloat() * 6.28f;
            float pan = s.stereo ? (M.voices == 1 ? 0.0f : -0.85f + 1.7f * ((v + 0.5f) / (float) M.voices) + (rnd.nextFloat() - 0.5f) * 0.15f) : 0.0f;

            // --- publico: cada cantante es otra persona (su garganta, su color, su aire, su afinacion)
            float octave = 0.0f, lpCoef = 1.0f, drive = 0.0f, scoopDepth = 0.0f, scoopDecay = 0.0f, wanderRate = 0.0f, wanderPhase = 0.0f;
            float breath = 0.0f, offKey = 0.0f, vibCents = 18.0f * M.vibrato, personVib = vibRate;
            int extraDelay = 0;
            tvc::Biquad chest, mouth, pres, nasal, nasalDip, airHp, airLp;
            if (M.crowd)
            {
                const auto& P = cast[(size_t) v];
                octave = P.octave; formant = P.formant;
                gain = part.gain * P.gain / std::sqrt ((float) M.voices) * (octave != 0.0f ? 0.7f : 1.0f);
                lpCoef = 1.0f - std::exp (-6.2832f * P.cutoff / (float) sr);
                drive = P.drive / voicePeak;
                scoopDepth = P.scoopDepth;
                scoopDecay = std::exp (-1.0f / (float) (sr * 0.001 * P.scoopMs));
                wanderRate = P.wanderRate; wanderPhase = P.wanderPhase;
                breath = P.breath; offKey = P.offKey; vibCents = P.vibCents; personVib = P.vibRate;
                extraDelay = (int) (sr * 0.001 * P.lateMs);
                chest.setPeak (sr, P.chestHz, 0.9, P.chestDb);
                mouth.setPeak (sr, P.mouthHz, 1.4, P.mouthDb);
                pres.setPeak (sr, P.presHz, 1.1, P.presDb);
                if (P.nasalDb > 0.0f) { nasal.setPeak (sr, 1150, 3.0, P.nasalDb); nasalDip.setPeak (sr, 380, 1.5, -0.5f * P.nasalDb); }
                else { nasal.setIdentity(); nasalDip.setIdentity(); }
                airHp.setHighPass (sr, 1800, 0.707); airLp.setLowPass (sr, 7500, 0.707);
                if (s.stereo) pan = P.pan;
            }
            const float gl = gain * std::cos ((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f) * 1.414f;
            const float gr = gain * std::sin ((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f) * 1.414f;
            float lp = 0.0f, scoop = 0.0f, prevMidi = 0.0f, env = 0.0f;
            const float envUp = 1.0f - std::exp (-1.0f / (float) (sr * 0.004)), envDown = 1.0f - std::exp (-1.0f / (float) (sr * 0.05));
            juce::Random airRnd (9000 + v * 31 + (int) res.stems.size() * 977);
            bool wasVoiced = false;
            for (int i = 0; i < n + lat; ++i)
            {
                const int src = i - delay - extraDelay;
                float x = (src >= 0 && src < n) ? mono[(size_t) src] : 0.0f, dummy = 0.0f;
                const int ti = juce::jlimit (0, n - 1, src);
                const float period = tr.period[(size_t) ti];
                const float semis = part.diatonic ? shiftTrack[(size_t) ti] : (float) part.amount;
                const float t = (float) i / (float) sr;
                float cents = det + offKey + vibCents * std::sin (6.2832f * personVib * t + vibPhase) + 6.0f * std::sin (6.2832f * driftRate * t + driftPhase);
                if (M.crowd)
                {
                    const bool voiced = period > 0.0f;
                    const float midi = tr.midi[(size_t) ti];
                    if (voiced && (! wasVoiced || std::abs (midi - prevMidi) > 0.8f)) scoop = scoopDepth;   // nota nueva
                    if (voiced) prevMidi = midi;
                    wasVoiced = voiced;
                    scoop *= scoopDecay;
                    cents += scoop + 14.0f * std::sin (6.2832f * wanderRate * t + wanderPhase);
                }
                const double ratio = std::pow (2.0, (semis + octave + cents / 100.0) / 12.0);
                ps.process (x, dummy, false, period, ratio, formant);
                if (M.crowd)
                {
                    x = nasalDip.process (nasal.process (pres.process (mouth.process (chest.process (x)))));   // su timbre
                    const float a = std::abs (x);
                    env += (a > env ? envUp : envDown) * (a - env);
                    x += airLp.process (airHp.process (airRnd.nextFloat() * 2.0f - 1.0f)) * env * breath * 4.0f;  // su aire
                    lp += lpCoef * (x - lp);                         // distancia
                    x = std::tanh (lp * drive) / drive;              // voz gritada
                }
                const int o = i - lat;
                if (o >= 0 && o < length)
                {
                    out.addSample (0, o, x * gl);
                    out.addSample (1, o, x * gr);
                }
            }
            progress = 0.08f + 0.80f * (float) (++done) / (float) std::max (1, totalVoices);
        }
        applyMic (out, sr, s.mic);
        if (M.crowd) applyArena (out, sr);
        applyRoom (out, sr, M, s.stereo);
        res.stems.push_back ({ juce::String::fromUTF8 (part.name), part.tag, std::move (out) });
    }
    progress = 0.92f;

    // --- mezcla: suma de todas las partes
    res.mix.setSize (2, length);
    res.mix.clear();
    for (auto& st : res.stems) for (int c = 0; c < 2; ++c) res.mix.addFrom (c, 0, st.audio, c, 0, length);

    // --- publico: murmullo de la gente (su propia parte, para subirlo o quitarlo en FL)
    if (M.crowd && ! res.stems.empty())
    {
        auto amb = crowdAmbience (mono, length, sr, s.stereo);
        applyRoom (amb, sr, M, s.stereo);
        const double target = rms (res.mix) * 0.16, now = rms (amb);   // unos 16 dB por debajo del canto
        if (now > 1.0e-9) amb.applyGain ((float) (target / now));
        for (int c = 0; c < 2; ++c) res.mix.addFrom (c, 0, amb, c, 0, length);
        res.stems.push_back ({ juce::String ("Ambiente"), "ambiente", std::move (amb) });
    }

    // --- normaliza a -3 dBFS de pico (la misma ganancia en todas las partes, asi la suma sigue igual al mix)
    const float pk = std::max (res.mix.getMagnitude (0, 0, length), res.mix.getMagnitude (1, 0, length));
    if (pk > 1.0e-6f)
    {
        const float g = 0.708f / pk;
        res.mix.applyGain (g);
        for (auto& st : res.stems) st.audio.applyGain (g);
    }
    progress = 1.0f;
    return res;
}

juce::AudioBuffer<float> render (const juce::AudioBuffer<float>& voice, double sr, const Settings& s,
                                 std::atomic<float>& progress, const std::atomic<bool>& cancel)
{
    return renderParts (voice, sr, s, progress, cancel).mix;
}

bool detectKey (const juce::AudioBuffer<float>& voice, double sr, int& root, bool& minor)
{
    std::vector<float> mono ((size_t) voice.getNumSamples());
    for (int i = 0; i < voice.getNumSamples(); ++i) mono[(size_t) i] = voice.getSample (0, i);
    const auto tr = trackPitch (mono, sr);
    float hist[12] {};
    for (size_t i = 0; i < tr.midi.size(); i += 64)
        if (tr.period[i] > 0.0f) hist[((int) std::round (tr.midi[i]) % 12 + 12) % 12] += 1.0f;
    float total = 0; for (float h : hist) total += h;
    if (total < 20) return false;
    float conf = 0; toptune::KeyFinder::find (hist, root, minor, conf);
    return true;
}
} // namespace choir
