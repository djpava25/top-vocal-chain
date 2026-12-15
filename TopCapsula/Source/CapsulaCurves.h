#pragma once
#include <cmath>
#include <algorithm>
#include "CapsulaMeasured.h"

// Curvas de respuesta de Top Capsula (dB contra frecuencia).
//  - Microfonos (lo que se pone): medidos de la referencia que eligio el usuario en MIN, NORM y MAX.
//  - Tu microfono (lo que se quita): respuesta aproximada de cada modelo segun las graficas publicadas
//    por cada fabricante. La correccion es suave y limitada (no inventa lo que el microfono no capto).
namespace cap
{
struct Pt { float f, db; };
struct Curve { const Pt* p; int n; };

template <int N> constexpr Curve mk (const Pt (&a)[N]) { return { a, N }; }

// interpolacion en escala logaritmica de frecuencia (fuera del rango: el valor del extremo)
inline float at (const Curve& c, float f)
{
    if (c.n == 0) return 0.0f;
    if (f <= c.p[0].f) return c.p[0].db;
    if (f >= c.p[c.n - 1].f) return c.p[c.n - 1].db;
    int i = 1;
    while (i < c.n - 1 && c.p[i].f < f) ++i;
    const float a = std::log (c.p[i - 1].f), b = std::log (c.p[i].f), t = (std::log (f) - a) / (b - a);
    const float s = t * t * (3.0f - 2.0f * t);   // curva suave entre puntos
    return c.p[i - 1].db + (c.p[i].db - c.p[i - 1].db) * s;
}

//==============================================================================
// Los 8 microfonos que se pueden poner: curvas MEDIDAS de la referencia (MIN, NORM y MAX)
constexpr int numProfiles = 8;
// curva en dB de un microfono para una cantidad de 0 (MIN) a 100 (NORM) a 200 (MAX).
// Entre las medidas se interpola con la misma curva de la barra de la referencia (medida con P1 y P2).
inline float measuredDb (int mic, float amt, float f)
{
    mic = std::clamp (mic, 0, numProfiles - 1);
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
inline const char* profileName (int i)
{
    static const char* n[] { "Terciopelo", "Estudio", "C\xc3\xa1lido", "Gigante", "Golpe", "Seda", "Brillo", "Aire" };
    return n[std::clamp (i, 0, numProfiles - 1)];
}
// a que microfono se parece cada sonido (solo como referencia; los nombres son marcas de sus duenos)
inline const char* profileStyle (int i)
{
    static const char* n[] { "estilo M 49", "estilo U 87", "estilo U 67", "estilo U 47", "estilo 47 FET", "estilo C12", "estilo C414", "estilo C-800G" };
    return n[std::clamp (i, 0, numProfiles - 1)];
}
inline const char* profileText (int i)
{
    static const char* t[] { "V\xc3\xa1lvula suave y c\xc3\xa1lida, agudos de seda",
                             "El cl\xc3\xa1sico de estudio: equilibrado y con presencia",
                             "V\xc3\xa1lvula de los 60: medios c\xc3\xa1lidos y cuerpo",
                             "V\xc3\xa1lvula grande: graves y medios llenos",
                             "Transistor cl\xc3\xa1sico: firme, para voces fuertes y bombo",
                             "V\xc3\xa1lvula de agudos finos: aire y brillo suave",
                             "Condensador moderno: presencia clara",
                             "Brillo grande para voces de rap y pop" };
    return t[std::clamp (i, 0, numProfiles - 1)];
}

//==============================================================================
// Tu microfono (lo que se corrige antes de poner el otro)
namespace src
{
    constexpr Pt plano[]   { { 20, 0.0f }, { 20000, 0.0f } };
    constexpr Pt tlm103[]  { { 20, -2.0f }, { 40, -0.5f }, { 100, 0.0f }, { 1000, 0.0f }, { 3000, 0.5f }, { 5000, 1.5f }, { 7000, 3.0f },
                             { 9000, 3.8f }, { 11000, 3.5f }, { 14000, 2.0f }, { 17000, 0.0f }, { 20000, -3.0f } };
    constexpr Pt c414x2[]  { { 20, -1.0f }, { 50, 0.0f }, { 1000, 0.0f }, { 2500, 0.5f }, { 4000, 2.0f }, { 6000, 3.5f }, { 9000, 5.0f },
                             { 11000, 5.5f }, { 14000, 3.5f }, { 17000, 1.0f }, { 20000, -3.0f } };
    constexpr Pt at2020[]  { { 20, -6.0f }, { 40, -3.0f }, { 80, -1.0f }, { 150, 0.0f }, { 1000, 0.0f }, { 2500, -0.5f }, { 4000, 1.0f },
                             { 6000, 2.5f }, { 9000, 3.0f }, { 12000, 2.5f }, { 15000, 0.5f }, { 20000, -4.0f } };
    constexpr Pt nt1a[]    { { 20, -1.0f }, { 50, 0.0f }, { 1000, 0.0f }, { 3000, 1.0f }, { 5000, 2.5f }, { 8000, 3.0f }, { 11000, 4.0f },
                             { 13000, 3.5f }, { 16000, 1.5f }, { 20000, -2.0f } };
    constexpr Pt at2035[]  { { 20, -5.0f }, { 50, -2.0f }, { 100, -0.5f }, { 200, 0.0f }, { 1000, 0.0f }, { 3000, 0.5f }, { 5000, 2.0f },
                             { 8000, 3.0f }, { 11000, 2.5f }, { 15000, 0.0f }, { 20000, -4.0f } };
    constexpr Pt nt1[]     { { 20, -1.0f }, { 1000, 0.0f }, { 3000, 0.5f }, { 6000, 1.5f }, { 10000, 2.0f }, { 13000, 1.5f },
                             { 17000, 0.0f }, { 20000, -2.0f } };
    constexpr Pt c1[]      { { 20, -8.0f }, { 50, -3.0f }, { 100, -1.0f }, { 200, 0.0f }, { 1000, 0.0f }, { 3000, 1.0f }, { 5000, 3.0f },
                             { 8000, 4.5f }, { 11000, 5.0f }, { 14000, 3.0f }, { 18000, -1.0f }, { 20000, -4.0f } };
    constexpr Pt mxl990[]  { { 20, -6.0f }, { 50, -2.0f }, { 150, 0.0f }, { 400, -0.5f }, { 1000, 0.0f }, { 2500, 1.5f }, { 4000, 3.5f },
                             { 6000, 4.5f }, { 8000, 4.0f }, { 11000, 2.5f }, { 15000, 0.0f }, { 20000, -5.0f } };
    constexpr Pt c01[]     { { 20, -7.0f }, { 60, -2.0f }, { 150, 0.0f }, { 1000, 0.0f }, { 3000, 1.0f }, { 5000, 2.5f }, { 7000, 4.0f },
                             { 10000, 5.0f }, { 13000, 3.0f }, { 17000, 0.0f }, { 20000, -4.0f } };
    constexpr Pt sm58[]    { { 20, -14.0f }, { 50, -9.0f }, { 100, -4.0f }, { 200, -1.0f }, { 400, 0.0f }, { 1000, 0.0f }, { 2000, 1.0f },
                             { 3500, 3.0f }, { 5000, 5.0f }, { 6500, 4.0f }, { 8000, 2.0f }, { 10000, 0.0f }, { 12000, -3.0f },
                             { 15000, -8.0f }, { 20000, -14.0f } };
    constexpr Pt sm7b[]    { { 20, -8.0f }, { 50, -3.0f }, { 100, -1.0f }, { 200, 0.0f }, { 1000, 0.0f }, { 2500, 1.0f }, { 4000, 2.5f },
                             { 6000, 2.5f }, { 8000, 1.0f }, { 10000, -1.0f }, { 13000, -4.0f }, { 16000, -8.0f }, { 20000, -12.0f } };
    constexpr Pt yeti[]    { { 20, -8.0f }, { 50, -3.0f }, { 100, -1.0f }, { 200, 0.0f }, { 1000, 0.0f }, { 2500, 1.5f }, { 4000, 3.0f },
                             { 6000, 3.5f }, { 8000, 2.0f }, { 11000, 0.0f }, { 15000, -3.0f }, { 20000, -7.0f } };
}
constexpr int numSources = 13;
inline const Curve& source (int i)
{
    static const Curve c[] { mk (src::plano), mk (src::tlm103), mk (src::c414x2), mk (src::at2020), mk (src::nt1a), mk (src::at2035),
                             mk (src::nt1), mk (src::c1), mk (src::mxl990), mk (src::c01), mk (src::sm58), mk (src::sm7b), mk (src::yeti) };
    return c[std::clamp (i, 0, numSources - 1)];
}
inline const char* sourceName (int i)
{
    static const char* n[] { "Ninguno (plano)", "Neumann TLM 103", "AKG C414 XLII", "Audio-Technica AT2020", "Rode NT1-A",
                             "Audio-Technica AT2035", "Rode NT1", "Behringer C-1", "MXL 990", "Samson C01", "Shure SM58",
                             "Shure SM7B", "Blue Yeti" };
    return n[std::clamp (i, 0, numSources - 1)];
}

// Cuanto se corrige del microfono de origen en cada frecuencia: completo de 50 Hz a 14 kHz y nada por
// debajo de 25 Hz o por encima de 18 kHz (ahi el microfono casi no capta y subirlo solo traeria ruido).
// Lo que se sube se limita a +6 dB y lo que se baja a -9 dB.
inline float correction (int srcIndex, float f)
{
    auto lerpLog = [] (float x, float a, float b) { return std::clamp ((std::log (x) - std::log (a)) / (std::log (b) - std::log (a)), 0.0f, 1.0f); };
    const float w = lerpLog (f, 25.0f, 50.0f) * (1.0f - lerpLog (f, 14000.0f, 18000.0f));
    return std::clamp (-at (source (srcIndex), f), -9.0f, 6.0f) * w;
}
} // namespace cap
