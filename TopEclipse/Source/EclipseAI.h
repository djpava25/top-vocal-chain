#pragma once
#include <algorithm>

// TOP ECLIPSE - Copiloto IA local: escucha el choque entre voz y beat mientras suena la cancion,
// lo explica en palabras sencillas (que instrumento tapa la voz y en que frecuencia) y propone ajustes
// segun el genero. Todo corre en el ordenador; no necesita internet.
#include "EclipseEngine.h"
#include <map>

namespace ecl
{
enum Genre { reggaeton = 0, dembow, bachata, trapLatino, salsa, pop, rnb, afro, numGenres };

inline juce::StringArray genreNames()
{
    return { juce::String::fromUTF8 ("Reguetón"), "Dembow", "Bachata", "Trap latino", "Salsa / Merengue",
             "Pop / Balada", "R&B", "Afrobeat" };
}

// Perfil propio de cada genero: cuanto debe sobresalir la voz y como debe moverse el espacio
struct GenreProfile { float target, attack, release, sides, low, high, depthBase; const char* why; };
inline const GenreProfile& profile (int g)
{
    static const GenreProfile p[numGenres] {
        { 4.0f,  8.0f, 140.0f, 0.35f,  90.0f, 9000.0f,  8.0f, "voz al frente sin quitarle golpe al 808" },
        { 3.0f,  5.0f,  90.0f, 0.25f, 100.0f, 10000.0f, 7.0f, "flow rapido: el espacio abre y cierra con cada silaba" },
        { 5.0f, 12.0f, 220.0f, 0.50f, 150.0f, 8000.0f,  7.0f, "las guitarras abren paso sin perder el romanticismo" },
        { 4.0f,  6.0f, 120.0f, 0.30f,  70.0f, 10000.0f, 9.0f, "808 pesado: hay que despejar el cuerpo del bajo" },
        { 5.0f, 10.0f, 180.0f, 0.50f, 150.0f, 8000.0f,  7.0f, "piano y metales dejan espacio a la voz" },
        { 5.0f, 12.0f, 220.0f, 0.50f, 120.0f, 10000.0f, 6.0f, "voz muy clara, cambios suaves" },
        { 4.0f, 15.0f, 260.0f, 0.40f, 100.0f, 9000.0f,  6.0f, "movimiento suave y musical" },
        { 4.0f,  8.0f, 160.0f, 0.40f, 100.0f, 9000.0f,  7.0f, "percusion viva y voz encima" },
    };
    return p[juce::jlimit (0, numGenres - 1, g)];
}

// Quien suele vivir en cada zona segun el genero (para hablar en palabras, no en numeros)
inline juce::String instrumentAt (float hz, int g)
{
    auto U = [] (const char* s) { return juce::String::fromUTF8 (s); };
    const bool urban = g == reggaeton || g == dembow || g == trapLatino || g == afro;
    if (hz < 70.0f)   return g == bachata || g == salsa ? U ("el bajo (sub)") : U ("el sub del 808");
    if (hz < 160.0f)  return urban ? U ("el 808 y el bombo") : g == bachata ? U ("el bajo y el bongó") : g == salsa ? U ("el bajo y la conga") : U ("el bajo y el bombo");
    if (hz < 380.0f)  return urban ? U ("el cuerpo del 808 y los graves de los teclados") : g == bachata ? U ("la guitarra de acompañamiento y el bajo") : g == salsa ? U ("el piano y el bajo") : U ("los graves de los teclados y guitarras");
    if (hz < 950.0f)  return g == bachata ? U ("las guitarras") : g == salsa ? U ("el piano y los metales") : U ("los teclados, pads y guitarras");
    if (hz < 2600.0f) return g == dembow ? U ("el clap y la melodía") : g == bachata ? U ("el requinto") : g == salsa ? U ("los metales") : U ("los sintes, el clap y la melodía");
    if (hz < 6000.0f) return g == bachata ? U ("el requinto y la güira") : g == salsa ? U ("los metales y la campana") : g == dembow ? U ("los hi-hats, la güira y el clap") : U ("los hi-hats, el clap y los sintes brillantes");
    return g == bachata || g == dembow ? U ("la güira y los platillos") : U ("los hi-hats y platillos");
}

// "tapa" o "tapan" segun el nombre ("el requinto tapa", "los metales tapan", "el bajo y el bombo tapan")
inline juce::String coversWord (const juce::String& who)
{
    const bool plural = who.startsWith ("los ") || who.startsWith ("las ") || who.contains (" y ") || who.contains (", ");
    return plural ? juce::String (" tapan la voz en ") : juce::String (" tapa la voz en ");
}

inline juce::String hzWords (float f)
{
    if (f >= 1000.0f)
    {
        const float k = std::round (f / 100.0f) / 10.0f;
        return (std::abs (k - std::round (k)) < 0.05f ? juce::String ((int) std::round (k)) : juce::String (k, 1).replaceCharacter ('.', ',')) + " kHz";
    }
    const int r = f < 200.0f ? 10 : 50;
    return juce::String ((int) (std::round (f / (float) r) * (float) r)) + " Hz";
}

struct Snapshot
{
    float voiceSec = 0, onsetsPerSec = 0, clarBefore = 0, clarAfter = 0;
    std::array<float, numBands> centre {}, maskedPct {}, deficit {}, cut {}, voiceDb {}, beatDb {}, snr {};
    static Snapshot from (const Engine& e)
    {
        Snapshot s;
        const auto& st = e.stats;
        const float fr = st.frames.load(), vs = st.voiceSec.load();
        s.voiceSec = vs;
        s.onsetsPerSec = vs > 0.5f ? st.onsets.load() / vs : 0.0f;
        s.clarBefore = fr > 0 ? st.clarBefore.load() / fr : 0.0f;
        s.clarAfter = fr > 0 ? st.clarAfter.load() / fr : 0.0f;
        for (int b = 0; b < numBands; ++b)
        {
            const size_t i = (size_t) b;
            s.centre[i] = e.centre[i];
            const float m = st.maskedFrames[i].load();
            s.maskedPct[i] = fr > 0 ? 100.0f * m / fr : 0.0f;
            s.deficit[i] = m > 0 ? st.deficitSum[i].load() / m : 0.0f;
            s.cut[i] = fr > 0 ? st.cutSum[i].load() / fr : 0.0f;
            s.voiceDb[i] = fr > 0 ? st.voiceDbSum[i].load() / fr : -100.0f;
            s.beatDb[i] = fr > 0 ? st.beatDbSum[i].load() / fr : -100.0f;
            s.snr[i] = fr > 0 ? st.snrSum[i].load() / fr : 0.0f;
        }
        return s;
    }
};

struct Zone { float hz = 0, lo = 0, hi = 0, pct = 0, deficit = 0, score = 0; juce::String who; };

struct Advice
{
    bool enoughData = false;
    std::vector<Zone> zones;                      // las 3 zonas de choque mas importantes
    juce::StringArray tips;                       // consejos en espanol sencillo
    std::map<juce::String, float> settings;       // ajustes propuestos (id de parametro -> valor)
    juce::String summary;                         // una linea para la cabecera del Copiloto
};

// Zonas de choque: tramos seguidos de bandas donde el beat tapa la voz a menudo
inline std::vector<Zone> findZones (const Snapshot& s, int genre)
{
    std::vector<Zone> z;
    int b = 0;
    while (b < numBands)
    {
        if (s.maskedPct[(size_t) b] < 12.0f) { ++b; continue; }
        Zone zz; zz.lo = s.centre[(size_t) b];
        float best = -1.0f, wsum = 0.0f, dsum = 0.0f;
        int e = b;
        while (e < numBands && s.maskedPct[(size_t) e] >= 12.0f)
        {
            const float sc = s.maskedPct[(size_t) e] * (1.0f + s.deficit[(size_t) e]) * (0.35f + speechImportance (s.centre[(size_t) e]));
            if (sc > best) { best = sc; zz.hz = s.centre[(size_t) e]; zz.pct = s.maskedPct[(size_t) e]; }
            wsum += s.maskedPct[(size_t) e]; dsum += s.deficit[(size_t) e] * s.maskedPct[(size_t) e];
            zz.score += sc;
            ++e;
        }
        zz.hi = s.centre[(size_t) (e - 1)];
        zz.deficit = wsum > 0 ? dsum / wsum : 0.0f;
        zz.who = instrumentAt (zz.hz, genre);
        z.push_back (zz);
        b = e;
    }
    std::sort (z.begin(), z.end(), [] (const Zone& a, const Zone& c) { return a.score > c.score; });
    // un mismo instrumento se nombra una sola vez (la zona donde mas choca)
    std::vector<Zone> u;
    for (auto& zz : z)
        if (std::none_of (u.begin(), u.end(), [&] (const Zone& k) { return k.who == zz.who; }))
            u.push_back (zz);
    z = u;
    if (z.size() > 3) z.resize (3);
    return z;
}

inline Advice advise (const Snapshot& s, int genre, bool sidechainOk)
{
    auto U = [] (const char* t) { return juce::String::fromUTF8 (t); };
    Advice a;
    const auto& gp = profile (genre);
    if (! sidechainOk)
    {
        a.summary = U ("No llega la voz al sidechain");
        a.tips.add (U ("No me llega la voz. Conecta la pista de la voz al sidechain de Top Eclipse (en FL Studio: en el Mixer, selecciona la pista del beat, clic derecho en la flecha de la pista de la voz y elige \"Sidechain to this track\")."));
        return a;
    }
    if (s.voiceSec < 6.0f)
    {
        a.summary = U ("Escuchando...");
        a.tips.add (U ("Dale play a una parte donde se cante (al menos 8 segundos) y te digo qué instrumento tapa la voz."));
        return a;
    }
    a.enoughData = true;
    a.zones = findZones (s, genre);

    // promedio de voz sobre beat en las zonas importantes para entender
    float snrImp = 0, wImp = 0;
    for (int b = 0; b < numBands; ++b) { const float w = speechImportance (s.centre[(size_t) b]); snrImp += w * s.snr[(size_t) b]; wImp += w; }
    snrImp = wImp > 0 ? snrImp / wImp : 0.0f;

    // ---- ajustes propuestos ----
    float worst = 0.0f;
    for (auto& z : a.zones) worst = std::max (worst, z.deficit);
    float target = gp.target, release = gp.release, attack = gp.attack, low = gp.low, high = gp.high;
    float depth = juce::jlimit (4.0f, 15.0f, std::round (std::max (gp.depthBase, worst * 1.3f + 2.0f)));
    if (s.onsetsPerSec > 4.5f) { release *= 0.7f; attack = std::max (3.0f, attack * 0.8f); }
    else if (s.onsetsPerSec > 0.1f && s.onsetsPerSec < 2.5f) release *= 1.3f;
    // si el choque principal esta por debajo del rango del genero (y no es puro sub), lo abrimos
    if (! a.zones.empty() && a.zones[0].hz >= 75.0f && a.zones[0].hz < low) low = std::max (60.0f, a.zones[0].lo / 1.3f);
    // si casi todo el choque esta en agudos, ampliamos hacia arriba
    if (! a.zones.empty() && a.zones[0].hz > high) high = std::min (16000.0f, a.zones[0].hi * 1.3f);
    float amount = s.clarBefore > 82.0f ? 45.0f : s.clarBefore > 65.0f ? 70.0f : 90.0f;
    a.settings["target"] = target;
    a.settings["depth"] = depth;
    a.settings["attack"] = std::round (attack);
    a.settings["release"] = std::round (release / 5.0f) * 5.0f;
    a.settings["low"] = std::round (low / 5.0f) * 5.0f;
    a.settings["high"] = std::round (high / 100.0f) * 100.0f;
    a.settings["sides"] = std::round (gp.sides * 100.0f);
    a.settings["amount"] = amount;

    // ---- consejos ----
    if (a.zones.empty())
    {
        a.summary = U ("La voz no choca con el beat");
        a.tips.add (U ("Buenas noticias: casi no hay choque. La voz ya se oye por encima del beat en esta parte."));
        a.tips.add (U ("Deja Espacio bajo para que el beat quede intacto."));
    }
    else
    {
        const auto& z0 = a.zones[0];
        a.summary = z0.who.substring (0, 1).toUpperCase() + z0.who.substring (1) + coversWord (z0.who) + hzWords (z0.hz);
        for (size_t i = 0; i < a.zones.size(); ++i)
        {
            const auto& z = a.zones[i];
            juce::String t = z.who.substring (0, 1).toUpperCase() + z.who.substring (1) + coversWord (z.who) + hzWords (z.hz)
                           + U (" (el ") + juce::String (juce::roundToInt (z.pct)) + U (" % del tiempo que cantas, unos ")
                           + juce::String (juce::roundToInt (z.deficit)) + " dB).";
            a.tips.add (t);
        }
        a.tips.add (U ("Para ") + genreNames()[genre] + ": " + U (gp.why) + U (". Te propongo Claridad ") + juce::String (juce::roundToInt (target))
                    + U (" dB, Profundidad ") + juce::String (juce::roundToInt (depth)) + U (" dB y Liberación ")
                    + juce::String (juce::roundToInt (a.settings["release"])) + U (" ms. Pulsa Aplicar."));
        bool subOnly = false;
        for (auto& z : a.zones) if (z.hz < 75.0f) subOnly = true;
        if (subOnly)
            a.tips.add (U ("El sub (por debajo de 75 Hz) casi no tapa palabras. Déjalo fuera con Desde para que el 808 no pierda pegada."));
    }
    if (s.onsetsPerSec > 4.5f)
        a.tips.add (U ("Tu flow es rápido (") + juce::String (s.onsetsPerSec, 1).replaceCharacter ('.', ',') + U (" sílabas por segundo): uso una liberación corta para que el beat vuelva entre palabras."));
    if (snrImp < -9.0f)
        a.tips.add (U ("La voz está muy baja frente al beat (unos ") + juce::String (juce::roundToInt (-snrImp)) + U (" dB). Súbela 2 o 3 dB en el mixer: así el beat no tiene que perder tanto."));
    // presencia de la voz: 2-5 kHz frente al cuerpo 200-800 Hz
    float pres = 0, body = 0; int np = 0, nb = 0;
    for (int b = 0; b < numBands; ++b)
    {
        const float f = s.centre[(size_t) b];
        if (f >= 2000.0f && f <= 5000.0f) { pres += s.voiceDb[(size_t) b]; ++np; }
        if (f >= 200.0f && f <= 800.0f)   { body += s.voiceDb[(size_t) b]; ++nb; }
    }
    if (np > 0 && nb > 0 && pres / (float) np - body / (float) nb < -20.0f)
        a.tips.add (U ("Tu voz suena algo opaca: súbele unos 2 dB alrededor de 3 kHz en tu cadena de voz y se entenderá mejor sin bajar más el beat."));
    if (s.clarBefore > 82.0f && ! a.zones.empty())
        a.tips.add (U ("La voz ya se entiende bastante bien: con poco Espacio basta."));
    return a;
}

// Ajustes seguros: limita lo que venga de la IA (Copiloto o presets) al rango de cada control
inline float clampSetting (const juce::String& id, float v)
{
    if (id == "amount" || id == "sides" || id == "smooth") return juce::jlimit (0.0f, 100.0f, v);
    if (id == "depth")   return juce::jlimit (0.0f, 24.0f, v);
    if (id == "target")  return juce::jlimit (0.0f, 12.0f, v);
    if (id == "sens")    return juce::jlimit (-70.0f, -20.0f, v);
    if (id == "attack")  return juce::jlimit (1.0f, 50.0f, v);
    if (id == "release") return juce::jlimit (20.0f, 800.0f, v);
    if (id == "low")     return juce::jlimit (20.0f, 1000.0f, v);
    if (id == "high")    return juce::jlimit (1000.0f, 20000.0f, v);
    if (id == "out")     return juce::jlimit (-12.0f, 12.0f, v);
    return v;
}
} // namespace ecl
