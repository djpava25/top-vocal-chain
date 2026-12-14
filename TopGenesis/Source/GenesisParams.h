#pragma once
// TOP GENESIS: tabla unica de parametros. La usan el procesador (para crear los parametros del plugin) y la IA
// (para partir de un sonido limpio y escribir valores por nombre).
#include <vector>
#include <string>

namespace gen
{
struct ParamDef
{
    const char* id; const char* name;
    float lo, hi, def, step, centre;           // centre > 0: perilla logaritmica con ese valor al medio
    std::vector<std::string> choices;          // si tiene opciones es un selector (valor = indice)
    bool isBool = false;
};

inline const std::vector<std::string>& waveNames() { static const std::vector<std::string> v { "Sierra", "Cuadrada", "Triangulo", "Seno" }; return v; }
inline const std::vector<std::string>& engineNames() { static const std::vector<std::string> v { "Analogico", "FM", "Piano", "Cuerda" }; return v; }
inline const std::vector<std::string>& patternNames() { static const std::vector<std::string> v { "Libre", "Dembow", "Trap", "Montuno", "Merengue", "Skank (reggae)", "Bachata", "Afro", "Detroit", "Plugg", "Drill", "Jersey" }; return v; }
inline const std::vector<std::string>& modeNames() { static const std::vector<std::string> v { "Arriba", "Abajo", "Arriba y abajo", "Aleatorio", "Acorde" }; return v; }
inline const std::vector<std::string>& rateNames() { static const std::vector<std::string> v { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }; return v; }
inline const double* rateQn() { static const double q[] { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 }; return q; }
inline const std::vector<std::string>& chordNames() { static const std::vector<std::string> v { "Apagado", "Mayor", "Menor", "Menor 7", "Mayor 7", "Menor 9", "Sus2", "Quinta", "Octavas" }; return v; }
inline const std::vector<std::string>& delayNames() { static const std::vector<std::string> v { "1/16", "1/8", "1/8 con punto", "1/4", "1/4 con punto", "1/8T" }; return v; }
inline const double* delayQn() { static const double q[] { 0.25, 0.5, 0.75, 1.0, 1.5, 1.0 / 3.0 }; return q; }
inline const std::vector<std::string>& ratioNames() { static const std::vector<std::string> v { "0.5", "1", "2", "3", "3.5", "4", "5", "7", "14" }; return v; }
inline const float* ratioValues() { static const float r[] { 0.5f, 1, 2, 3, 3.5f, 4, 5, 7, 14 }; return r; }

inline const std::vector<ParamDef>& params()
{
    static const std::vector<ParamDef> p {
        { "engine",   "Motor",              0, 3, 0, 1, 0, engineNames() },
        { "wave1",    "Onda 1",             0, 3, 0, 1, 0, waveNames() },
        { "wave2",    "Onda 2",             0, 3, 0, 1, 0, waveNames() },
        { "mix2",     "Nivel onda 2",       0, 1, 0.5f, 0, 0, {} },
        { "semi2",    "Semitonos onda 2",   -24, 24, 0, 1, 0, {} },
        { "detune",   "Desafinacion",       0, 1, 0.15f, 0, 0, {} },
        { "unison",   "Unisono",            1, 7, 1, 1, 0, {} },
        { "sub",      "Sub",                0, 1, 0, 0, 0, {} },
        { "noise",    "Ruido",              0, 1, 0, 0, 0, {} },
        { "pw",       "Ancho de pulso",     0.05f, 0.5f, 0.5f, 0, 0, {} },
        { "timbre",   "Timbre",             0, 1, 0.5f, 0, 0, {} },
        { "body",     "Cuerpo",             0, 1, 0.5f, 0, 0, {} },
        { "fmRatio",  "Razon FM",           0, 8, 1, 1, 0, ratioNames() },
        { "cutoff",   "Corte",              30, 20000, 8000, 0, 1200, {} },
        { "reso",     "Resonancia",         0, 1, 0.1f, 0, 0, {} },
        { "ftype",    "Tipo de filtro",     0, 2, 0, 1, 0, { "Paso bajo", "Paso banda", "Paso alto" } },
        { "fenv",     "Envolvente filtro",  -1, 1, 0.3f, 0, 0, {} },
        { "fkey",     "Seguir teclado",     0, 1, 0.5f, 0, 0, {} },
        { "fA",       "Ataque filtro",      0.0005f, 5, 0.001f, 0, 0.2f, {} },
        { "fD",       "Caida filtro",       0.005f, 5, 0.3f, 0, 0.5f, {} },
        { "fS",       "Sostenido filtro",   0, 1, 0.3f, 0, 0, {} },
        { "fR",       "Relajo filtro",      0.005f, 8, 0.3f, 0, 0.6f, {} },
        { "aA",       "Ataque",             0.0005f, 5, 0.002f, 0, 0.2f, {} },
        { "aD",       "Caida",              0.005f, 8, 0.5f, 0, 0.6f, {} },
        { "aS",       "Sostenido",          0, 1, 0.8f, 0, 0, {} },
        { "aR",       "Relajo",             0.005f, 10, 0.25f, 0, 0.6f, {} },
        { "lfoRate",  "Velocidad LFO",      0.05f, 20, 5, 0, 3, {} },
        { "lfoDepth", "Cantidad LFO",       0, 1, 0, 0, 0, {} },
        { "lfoDest",  "Destino LFO",        0, 2, 0, 1, 0, { "Filtro", "Tono", "Volumen" } },
        { "pitchAmt", "Golpe de tono",      -24, 24, 0, 0, 0, {} },
        { "pitchDec", "Caida del golpe",    0.005f, 1, 0.05f, 0, 0.1f, {} },
        { "glide",    "Glide",              0, 1, 0, 0, 0.15f, {} },
        { "mono",     "Mono",               0, 1, 0, 1, 0, {}, true },
        { "velSens",  "Velocidad",          0, 1, 0.6f, 0, 0, {} },
        { "octave",   "Octava",             -2, 2, 0, 1, 0, {} },
        { "arpOn",    "Arpegiador",         0, 1, 0, 1, 0, {}, true },
        { "arpPattern","Patron",            0, 11, 0, 1, 0, patternNames() },
        { "arpMode",  "Orden",              0, 4, 0, 1, 0, modeNames() },
        { "arpRate",  "Velocidad arpegio",  0, 5, 3, 1, 0, rateNames() },
        { "arpOct",   "Octavas arpegio",    1, 4, 1, 1, 0, {} },
        { "arpGate",  "Duracion de nota",   0.05f, 1, 0.5f, 0, 0, {} },
        { "arpSwing", "Swing",              0, 0.6f, 0, 0, 0, {} },
        { "chord",    "Acorde",             0, 8, 0, 1, 0, chordNames() },
        { "drive",    "Saturacion",         0, 1, 0, 0, 0, {} },
        { "crush",    "Lo-fi",              0, 1, 0, 0, 0, {} },              // baja bits y muestras: el grano del phonk y los videojuegos
        { "chorus",   "Chorus",             0, 1, 0, 0, 0, {} },
        { "delay",    "Delay",              0, 1, 0, 0, 0, {} },
        { "delayTime","Tiempo delay",       0, 5, 2, 1, 0, delayNames() },
        { "delayFb",  "Repeticiones",       0, 0.9f, 0.35f, 0, 0, {} },
        { "reverb",   "Reverb",             0, 1, 0.15f, 0, 0, {} },
        { "revSize",  "Tamano reverb",      0, 1, 0.5f, 0, 0, {} },
        { "width",    "Ancho",              0, 1, 0.5f, 0, 0, {} },
        { "volume",   "Volumen",            -24, 6, 0, 0, 0, {} },
        { "trim",     "Nivel del sonido (IA)", -30, 30, 0, 0, 0, {} },   // lo ajusta la IA para que todos los sonidos salgan parejos
    };
    return p;
}
inline const ParamDef* findParam (const std::string& id) { for (auto& d : params()) if (id == d.id) return &d; return nullptr; }
} // namespace gen
