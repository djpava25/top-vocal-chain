#pragma once
#include <cmath>
#include <algorithm>

// Curvas de respuesta de Top Capsula (dB contra frecuencia, a 30 cm en cardioide).
//  - Microfonos (lo que se pone): el color de cada microfono clasico respecto de uno plano.
//    Valores iniciales de caracter; se reemplazan por los medidos con la referencia que eligio el usuario.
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
// Los 8 microfonos que se pueden poner
namespace prof
{
    constexpr Pt terciopelo[] { { 20, -1.0f }, { 60, 0.5f }, { 130, 1.6f }, { 260, 1.2f }, { 600, 0.2f }, { 1500, 0.0f }, { 3000, -0.8f },
                                { 5000, -0.4f }, { 8000, 1.2f }, { 11000, 1.4f }, { 14000, 0.2f }, { 17000, -1.8f }, { 20000, -3.5f } };
    constexpr Pt estudio[]    { { 20, -2.5f }, { 45, -0.8f }, { 100, 0.0f }, { 1000, 0.0f }, { 3000, 0.4f }, { 5500, 1.2f }, { 8000, 2.4f },
                                { 10500, 2.8f }, { 13000, 1.8f }, { 16000, 0.0f }, { 20000, -3.0f } };
    constexpr Pt calido[]     { { 20, -1.5f }, { 60, 0.2f }, { 160, 1.0f }, { 320, 1.0f }, { 800, 0.5f }, { 1600, 0.3f }, { 3500, 0.2f },
                                { 6500, 1.4f }, { 9500, 1.6f }, { 12500, 0.4f }, { 16000, -1.5f }, { 20000, -4.0f } };
    constexpr Pt gigante[]    { { 20, -0.5f }, { 70, 1.2f }, { 140, 2.4f }, { 260, 2.0f }, { 550, 0.8f }, { 1200, 0.0f }, { 2500, 0.4f },
                                { 4200, 1.2f }, { 7000, 0.4f }, { 11000, -0.8f }, { 15000, -2.8f }, { 20000, -5.5f } };
    constexpr Pt golpe[]      { { 20, -4.0f }, { 40, -1.0f }, { 90, 1.0f }, { 180, 0.6f }, { 500, -0.4f }, { 1200, 0.0f }, { 3000, 1.2f },
                                { 5000, 2.0f }, { 7500, 1.0f }, { 11000, -0.5f }, { 14000, -2.0f }, { 20000, -5.0f } };
    constexpr Pt seda[]       { { 20, -1.0f }, { 70, 0.5f }, { 200, 0.4f }, { 800, 0.0f }, { 2200, -0.4f }, { 4000, -1.0f }, { 6500, 0.6f },
                                { 9500, 2.6f }, { 13000, 3.2f }, { 16000, 2.0f }, { 20000, -0.5f } };
    constexpr Pt brillo[]     { { 20, -2.0f }, { 60, -1.0f }, { 120, -0.8f }, { 300, -0.2f }, { 1000, 0.0f }, { 2500, 0.8f }, { 5000, 2.6f },
                                { 7500, 3.0f }, { 10000, 2.0f }, { 12500, 2.2f }, { 16000, 0.5f }, { 20000, -2.5f } };
    constexpr Pt aire[]       { { 20, -3.0f }, { 60, -1.5f }, { 150, -0.5f }, { 500, 0.0f }, { 1500, 0.2f }, { 3500, 1.0f }, { 5500, 2.0f },
                                { 8500, 3.2f }, { 12000, 4.2f }, { 15000, 4.0f }, { 18000, 2.0f }, { 20000, 0.5f } };
}
constexpr int numProfiles = 8;
inline const Curve& profile (int i)
{
    static const Curve c[] { mk (prof::terciopelo), mk (prof::estudio), mk (prof::calido), mk (prof::gigante),
                             mk (prof::golpe), mk (prof::seda), mk (prof::brillo), mk (prof::aire) };
    return c[std::clamp (i, 0, numProfiles - 1)];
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
