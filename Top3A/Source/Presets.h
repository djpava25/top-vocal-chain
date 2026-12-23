#pragma once
#include <vector>

// Presets de fabrica. Los doce primeros conservan el orden de la version 1 (los proyectos guardan el numero).
// Estan hechos para una pista a -18 LUFS con 0 VU en -18 dBFS; al cargarlos, REDUCCION se acomoda a la pista que suena.
namespace t3a
{
struct Preset { const char* nombre; const char* grupo; std::vector<std::pair<const char*, float>> v; };
inline const std::vector<Preset>& presetsFabrica()
{
    static const std::vector<Preset> p {
        { "Inicio", "GENERAL", {} },
        { "Voz: nivelador suave", "VOZ", { { "peak", 5.0f }, { "gain", 4.6f } } },
        { "Voz rap al frente", "VOZ", { { "peak", 7.6f }, { "gain", 5.2f }, { "emph", 2.0f }, { "schp", 90.0f } } },
        { "Voz con picos (LIMIT)", "VOZ", { { "peak", 5.8f }, { "gain", 5.1f }, { "mode", 1 } } },
        { "Bajo / 808 parejo", "BAJO", { { "peak", 5.6f }, { "gain", 5.0f } } },
        { "Guitarra eléctrica", "INSTRUMENTOS", { { "peak", 5.2f }, { "gain", 4.5f } } },
        { "Guitarra acústica (agudos)", "INSTRUMENTOS", { { "peak", 4.8f }, { "gain", 4.5f }, { "emph", 4.0f } } },
        { "Bombo con golpe", "BATERÍA", { { "peak", 6.0f }, { "gain", 5.5f } } },
        { "Caja que salta (agudos)", "BATERÍA", { { "peak", 5.8f }, { "gain", 5.5f }, { "emph", 6.5f } } },
        { "Batería en paralelo", "BATERÍA", { { "peak", 7.5f }, { "gain", 6.1f }, { "mode", 1 }, { "mix", 45.0f } } },
        { "Piano", "INSTRUMENTOS", { { "peak", 4.2f }, { "gain", 4.4f } } },
        { "Bus muy suave", "GENERAL", { { "peak", 2.8f }, { "gain", 3.9f }, { "schp", 60.0f } } },
        { "Voz melódica pegada", "VOZ", { { "peak", 6.6f }, { "gain", 5.0f }, { "schp", 80.0f } } },
        { "Voz: eses domadas", "VOZ", { { "peak", 5.2f }, { "gain", 4.7f }, { "emph", 6.0f }, { "schp", 110.0f } } },
        { "Coros quietos atrás", "VOZ", { { "peak", 7.0f }, { "gain", 5.5f }, { "mode", 1 }, { "emph", 3.0f }, { "schp", 120.0f } } },
        { "808 que respira caliente", "BAJO", { { "peak", 5.0f }, { "gain", 7.2f }, { "trim", -11.5f } } },
        { "Amplificador al rojo", "GENERAL", { { "peak", 3.0f }, { "gain", 7.7f }, { "trim", -17.5f } } },
        { "Bus de música sin bombeo", "GENERAL", { { "peak", 4.2f }, { "gain", 4.2f }, { "schp", 150.0f } } } };
    return p;
}
} // namespace t3a
