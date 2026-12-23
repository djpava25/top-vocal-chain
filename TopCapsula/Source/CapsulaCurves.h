#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include "CapsulaMeasured.h"
#include "CapsulaReal.h"

// Curvas de Top Capsula (dB contra frecuencia).
//
// Version 2 (la que suena): respuestas REALES publicadas por los fabricantes (CapsulaReal.h)
//    lo que suena = respuesta del microfono elegido (x Cantidad)
//                 - respuesta de tu microfono (x Correccion)
//                 + distancia (efecto de proximidad, despejado de las curvas oficiales a 20 cm y a 1 m)
//                 + angulo (diagramas polares publicados)
//                 + corte de graves
// Version 1 (solo para proyectos guardados con ella): curvas medidas de una referencia de software.
namespace cap
{
inline constexpr int numProfiles = 9, numSources = 13, profilesV1 = 8;      // la version 1 no tenia el noveno
inline constexpr float distRef = 20.0f;                 // cm: la distancia normal de una toma de voz (no cambia nada)

inline const char* profileName (int i)
{
    static const char* const n[] { "Terciopelo", "Estudio", "C\xc3\xa1lido", "Gigante", "Golpe", "Seda", "Brillo", "Aire", "Fuego" };
    return n[std::clamp (i, 0, numProfiles - 1)];
}
// a que microfono se parece cada sonido (solo como referencia; los nombres son marcas de sus duenos)
inline const char* profileStyle (int i)
{
    static const char* const n[] { "estilo M 49", "estilo U 87", "estilo U 67", "estilo U 47", "estilo 47 FET", "estilo C12", "estilo C414", "estilo C-800G", "estilo Reference Cardioid" };
    return n[std::clamp (i, 0, numProfiles - 1)];
}
inline const char* profileText (int i)
{
    static const char* const t[] { "V\xc3\xa1lvula de radio de los 50: suave, con presencia redonda y agudos de seda",
                                   "Transistor, el est\xc3\xa1ndar de estudio: plano hasta 5 kHz y un toque de brillo",
                                   "V\xc3\xa1lvula de los 60: medios llenos y agudos que caen suaves",
                                   "V\xc3\xa1lvula grande: voz al frente, cuerpo y agudos redondos",
                                   "Transistor de los 70: aguanta todo; voces fuertes, bombo y metales",
                                   "V\xc3\xa1lvula fina: graves planos y mucho brillo de 4 a 12 kHz",
                                   "Condensador moderno: limpio, con presencia clara en 5 kHz",
                                   "V\xc3\xa1lvula fr\xc3\xad" "a moderna: plano, con el aire justo de 9 a 14 kHz",
                                   "V\xc3\xa1lvula moderna y caliente: graves plenos y mucho filo de 9 a 15 kHz" };
    return t[std::clamp (i, 0, numProfiles - 1)];
}
inline const char* sourceName (int i)
{
    static const char* const n[] { "Ninguno (plano)", "Neumann TLM 103", "AKG C414 XLII", "Audio-Technica AT2020", "Rode NT1-A",
                                   "Audio-Technica AT2035", "Rode NT1", "Behringer C-1", "MXL 990", "Samson C01", "Shure SM58",
                                   "Shure SM7B", "Blue Yeti" };
    return n[std::clamp (i, 0, numSources - 1)];
}
inline bool hasPattern (int mic, int pat) { return real::tiene[std::clamp (mic, 0, numProfiles - 1)][std::clamp (pat, 0, 2)]; }
// el patron que de verdad suena: si el microfono no lo tiene, cardioide
inline int usedPattern (int mic, int pat) { return hasPattern (mic, pat) ? std::clamp (pat, 0, 2) : real::cardioide; }

//==============================================================================
namespace detail
{
    // posicion de una frecuencia en las tablas de 73 puntos (20 Hz a 20 kHz, escala logaritmica)
    inline float logPos (float f) { return std::clamp (std::log (std::max (f, 20.0f) / 20.0f) / std::log (1000.0f), 0.0f, 1.0f) * (float) (real::puntos - 1); }
    template <typename T> inline float leer (const T* t, float pos)
    {
        // Catmull-Rom entre puntos: la curva sale redonda, como en la grafica
        const int i = std::clamp ((int) pos, 0, real::puntos - 2); const float x = pos - (float) i;
        const float p1 = (float) t[i], p2 = (float) t[i + 1], p0 = (float) t[std::max (i - 1, 0)], p3 = (float) t[std::min (i + 2, real::puntos - 1)];
        return p1 + 0.5f * x * (p2 - p0 + x * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3 + x * (3.0f * (p1 - p2) + p3 - p0)));
    }
    inline float smooth01 (float x, float a, float b)      // rampa logaritmica suave de a hasta b
    {
        const float t = std::clamp ((std::log (x) - std::log (a)) / (std::log (b) - std::log (a)), 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }
    // deja pasar hasta "k" y de ahi en adelante se dobla hasta k + r
    inline float techo (float x, float k, float r) { return x <= k ? x : k + r * std::tanh ((x - k) / r); }

    struct Pt { float f, db; };
    struct Curve { const Pt* p; int n; };
    template <size_t N> constexpr Curve mk (const Pt (&a)[N]) { return { a, (int) N }; }
    inline float at (const Curve& c, float f)              // interpolacion logaritmica suave; fuera del rango, el extremo
    {
        if (f <= c.p[0].f) return c.p[0].db;
        if (f >= c.p[c.n - 1].f) return c.p[c.n - 1].db;
        int i = 1;
        while (i < c.n - 1 && c.p[i].f < f) ++i;
        const float a = std::log (c.p[i - 1].f), b = std::log (c.p[i].f), t = (std::log (f) - a) / (b - a);
        return c.p[i - 1].db + (c.p[i].db - c.p[i - 1].db) * t * t * (3.0f - 2.0f * t);
    }
}

// respuesta en el eje del microfono elegido (campo lejano, 0 dB en 1 kHz)
inline float micDb (int mic, int pat, float f)
{
    return 0.1f * detail::leer (real::eje[std::clamp (mic, 0, numProfiles - 1)][std::clamp (pat, 0, 2)], detail::logPos (f));
}
// lo que cambia al ponerse de lado (0 a 180 grados), segun los diagramas polares publicados
inline float offAxisDb (int mic, int pat, float ang, float f)
{
    if (ang <= 0.0f) return 0.0f;
    const auto& t = real::fuera[real::juego[std::clamp (mic, 0, numProfiles - 1)]][std::clamp (pat, 0, 2)];
    const float b = std::clamp (std::log2 (f / 125.0f), 0.0f, 7.0f), a = std::clamp (ang, 0.0f, 180.0f) / 15.0f;
    const int bi = std::min ((int) b, real::bandas - 2), ai = std::min ((int) a, real::angulos - 2);
    const float bt = b - (float) bi, at = a - (float) ai;
    auto fila = [&] (int k) { return (float) t[k][ai] + ((float) t[k][ai + 1] - (float) t[k][ai]) * at; };
    float d = 0.1f * (fila (bi) + (fila (bi + 1) - fila (bi)) * bt);
    if (f > 16000.0f) d *= 1.0f + 0.15f * std::min (std::log2 (f / 16000.0f) / 0.32f, 1.0f);      // arriba de 16 kHz sigue cerrandose
    return d;
}
// subida de graves por cercania de una fuente pequena a "cm" centimetros.
// La parte de gradiente de cada frecuencia sale de las curvas oficiales de campo cercano (20 cm) y lejano.
inline float proximityDb (int pat, float cm, float ang, float f)
{
    if (pat == real::omni) return 0.0f;
    const float c = std::cos (std::clamp (ang, 0.0f, 90.0f) * 3.14159265f / 180.0f);
    const float g = 0.001f * detail::leer (pat == real::ocho ? real::gradOcho : real::gradCard, detail::logPos (f)) * (pat == real::ocho ? 1.0f : 2.0f * c / (1.0f + c));
    const float r = std::clamp (cm, 1.0f, 200.0f) * 0.01f, a2 = 0.035f * 0.035f;
    const float re = 0.2f * std::sqrt ((r * r + a2) / (0.2f * 0.2f + a2));                        // la boca y la capsula no son un punto
    const float x = g * 343.0f / (6.2831853f * std::max (f, 10.0f) * re);
    return 10.0f * std::log10 (1.0f + x * x);
}

//==============================================================================
// Tu microfono (lo que se quita antes de poner el otro)
namespace src
{
    using detail::Pt;
    // sin grafica oficial a mano: aproximadas con la forma que publica cada marca
    inline constexpr Pt nt1a[]    { { 20, -1.0f }, { 50, 0.0f }, { 1000, 0.0f }, { 3000, 1.0f }, { 5000, 2.5f }, { 8000, 3.0f }, { 11000, 4.0f },
                             { 13000, 3.5f }, { 16000, 1.5f }, { 20000, -2.0f } };
    inline constexpr Pt nt1[]     { { 20, -1.0f }, { 1000, 0.0f }, { 3000, 0.5f }, { 6000, 1.5f }, { 10000, 2.0f }, { 13000, 1.5f },
                             { 17000, 0.0f }, { 20000, -2.0f } };
    inline constexpr Pt c1[]      { { 20, -8.0f }, { 50, -3.0f }, { 100, -1.0f }, { 200, 0.0f }, { 1000, 0.0f }, { 3000, 1.0f }, { 5000, 3.0f },
                             { 8000, 4.5f }, { 11000, 5.0f }, { 14000, 3.0f }, { 18000, -1.0f }, { 20000, -4.0f } };
    inline constexpr Pt mxl990[]  { { 20, -6.0f }, { 50, -2.0f }, { 150, 0.0f }, { 400, -0.5f }, { 1000, 0.0f }, { 2500, 1.5f }, { 4000, 3.5f },
                             { 6000, 4.5f }, { 8000, 4.0f }, { 11000, 2.5f }, { 15000, 0.0f }, { 20000, -5.0f } };
    inline constexpr Pt c01[]     { { 20, -7.0f }, { 60, -2.0f }, { 150, 0.0f }, { 1000, 0.0f }, { 3000, 1.0f }, { 5000, 2.5f }, { 7000, 4.0f },
                             { 10000, 5.0f }, { 13000, 3.0f }, { 17000, 0.0f }, { 20000, -4.0f } };
    inline constexpr Pt yeti[]    { { 20, -8.0f }, { 50, -3.0f }, { 100, -1.0f }, { 200, 0.0f }, { 1000, 0.0f }, { 2500, 1.5f }, { 4000, 3.0f },
                             { 6000, 3.5f }, { 8000, 2.0f }, { 11000, 0.0f }, { 15000, -3.0f }, { 20000, -7.0f } };
}
// true si la curva viene de la grafica oficial del fabricante
inline bool sourceIsOfficial (int i) { return i == 1 || i == 2 || i == 3 || i == 5 || i == 10 || i == 11; }
inline float sourceDb (int i, float f)
{
    using namespace detail;
    auto real_ = [f] (const int16_t* t) { return 0.1f * leer (t, logPos (f)); };
    switch (std::clamp (i, 0, numSources - 1))
    {
        case 1:  return real_ (real::tlm103);
        case 2:  return real_ (real::c414x2);
        case 3:  return real_ (real::at2020);
        case 4:  return at (mk (src::nt1a), f);
        case 5:  return real_ (real::at2035);
        case 6:  return at (mk (src::nt1), f);
        case 7:  return at (mk (src::c1), f);
        case 8:  return at (mk (src::mxl990), f);
        case 9:  return at (mk (src::c01), f);
        case 10: return real_ (real::sm58);
        case 11: return real_ (real::sm7b);
        case 12: return at (mk (src::yeti), f);
        default: return 0.0f;
    }
}
// lo que se suma para quitar el color de tu microfono: lo que le sobra se baja completo; lo que le falta se sube
// solo hasta donde el microfono capto algo (tope de +8 dB, y casi nada por debajo de 30 Hz)
inline float correctionDb (int i, float f)
{
    const float d = -sourceDb (i, f);
    return d <= 0.0f ? d : detail::techo (d, 5.0f, 3.0f) * (0.25f + 0.75f * detail::smooth01 (std::max (f, 10.0f), 25.0f, 55.0f));
}

//==============================================================================
// Version 1: se conserva igual para que los proyectos viejos no cambien de sonido
namespace v1
{
    using detail::Pt; using detail::Curve; using detail::mk; using detail::at;
    // curva en dB de un microfono para una cantidad de 0 (MIN) a 100 (NORM) a 200 (MAX) de la referencia medida
    inline float measuredDb (int mic, float amt, float f)
    {
        mic = std::clamp (mic, 0, profilesV1 - 1);
        const float u = std::clamp (std::log (std::max (f, 20.0f) / 20.0f) / std::log (1000.0f), 0.0f, 1.0f) * (float) (meas::points - 1);
        const int i = std::min ((int) u, meas::points - 2); const float t = u - (float) i;
        auto val = [&] (int p) { return meas::table[mic][p][i] + (meas::table[mic][p][i + 1] - meas::table[mic][p][i]) * t; };
        amt = std::clamp (amt, 0.0f, 200.0f);
        if (amt <= 100.0f)
        {
            const float x = amt * 0.01f, a = (meas::fracLow - 0.25f) / 0.25f, w = a * x + (1.0f - a) * x * x;
            return val (0) + w * (val (1) - val (0));
        }
        const float x = (amt - 100.0f) * 0.01f, a = (meas::fracHigh - 0.25f) / 0.25f, w = a * x + (1.0f - a) * x * x;
        return val (1) + w * (val (2) - val (1));
    }
    inline constexpr Pt plano[]   { { 20, 0.0f }, { 20000, 0.0f } };
    inline constexpr Pt tlm103[]  { { 20, -2.0f }, { 40, -0.5f }, { 100, 0.0f }, { 1000, 0.0f }, { 3000, 0.5f }, { 5000, 1.5f }, { 7000, 3.0f },
                             { 9000, 3.8f }, { 11000, 3.5f }, { 14000, 2.0f }, { 17000, 0.0f }, { 20000, -3.0f } };
    inline constexpr Pt c414x2[]  { { 20, -1.0f }, { 50, 0.0f }, { 1000, 0.0f }, { 2500, 0.5f }, { 4000, 2.0f }, { 6000, 3.5f }, { 9000, 5.0f },
                             { 11000, 5.5f }, { 14000, 3.5f }, { 17000, 1.0f }, { 20000, -3.0f } };
    inline constexpr Pt at2020[]  { { 20, -6.0f }, { 40, -3.0f }, { 80, -1.0f }, { 150, 0.0f }, { 1000, 0.0f }, { 2500, -0.5f }, { 4000, 1.0f },
                             { 6000, 2.5f }, { 9000, 3.0f }, { 12000, 2.5f }, { 15000, 0.5f }, { 20000, -4.0f } };
    inline constexpr Pt at2035[]  { { 20, -5.0f }, { 50, -2.0f }, { 100, -0.5f }, { 200, 0.0f }, { 1000, 0.0f }, { 3000, 0.5f }, { 5000, 2.0f },
                             { 8000, 3.0f }, { 11000, 2.5f }, { 15000, 0.0f }, { 20000, -4.0f } };
    inline constexpr Pt sm58[]    { { 20, -14.0f }, { 50, -9.0f }, { 100, -4.0f }, { 200, -1.0f }, { 400, 0.0f }, { 1000, 0.0f }, { 2000, 1.0f },
                             { 3500, 3.0f }, { 5000, 5.0f }, { 6500, 4.0f }, { 8000, 2.0f }, { 10000, 0.0f }, { 12000, -3.0f },
                             { 15000, -8.0f }, { 20000, -14.0f } };
    inline constexpr Pt sm7b[]    { { 20, -8.0f }, { 50, -3.0f }, { 100, -1.0f }, { 200, 0.0f }, { 1000, 0.0f }, { 2500, 1.0f }, { 4000, 2.5f },
                             { 6000, 2.5f }, { 8000, 1.0f }, { 10000, -1.0f }, { 13000, -4.0f }, { 16000, -8.0f }, { 20000, -12.0f } };
    inline const Curve& source (int i)
    {
        static const Curve c[] { mk (plano), mk (tlm103), mk (c414x2), mk (at2020), mk (src::nt1a), mk (at2035), mk (src::nt1), mk (src::c1),
                                 mk (src::mxl990), mk (src::c01), mk (sm58), mk (sm7b), mk (src::yeti) };
        return c[std::clamp (i, 0, numSources - 1)];
    }
    inline float correction (int srcIndex, float f)
    {
        auto lerpLog = [] (float x, float a, float b) { return std::clamp ((std::log (x) - std::log (a)) / (std::log (b) - std::log (a)), 0.0f, 1.0f); };
        const float w = lerpLog (f, 25.0f, 50.0f) * (1.0f - lerpLog (f, 14000.0f, 18000.0f));
        return std::clamp (-at (source (srcIndex), f), -9.0f, 6.0f) * w;
    }
}
} // namespace cap
