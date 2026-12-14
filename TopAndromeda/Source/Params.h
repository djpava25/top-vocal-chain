#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Top Andromeda: identificadores y listas de opciones
namespace andro
{
constexpr int numEqBands = 8;

inline juce::String eqId (int band, const char* what) { return "eq" + juce::String (band + 1) + "_" + what; }
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

inline const juce::StringArray& keyNames()
{
    static const juce::StringArray s { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return s;
}

constexpr int numScales = 11;
inline const juce::StringArray& scaleNames()
{
    static const juce::StringArray s { "Mayor", "Menor natural", u8 ("Crom\xc3\xa1tica"), u8 ("Menor arm\xc3\xb3nica"),
                                       u8 ("Menor mel\xc3\xb3" "dica"), u8 ("Pentat\xc3\xb3nica mayor"), u8 ("Pentat\xc3\xb3nica menor"),
                                       "Blues", u8 ("D\xc3\xb3rica"), "Mixolidia", "Frigia" };
    return s;
}

// Mascara de 12 notas (bit n = nota n, 0 = C) para una tonalidad y escala
inline int maskFor (int key, int scale)
{
    static const int deg[numScales][12] {
        { 1,0,1,0,1,1,0,1,0,1,0,1 },   // Mayor
        { 1,0,1,1,0,1,0,1,1,0,1,0 },   // Menor natural
        { 1,1,1,1,1,1,1,1,1,1,1,1 },   // Cromatica
        { 1,0,1,1,0,1,0,1,1,0,0,1 },   // Menor armonica
        { 1,0,1,1,0,1,0,1,0,1,0,1 },   // Menor melodica
        { 1,0,1,0,1,0,0,1,0,1,0,0 },   // Pentatonica mayor
        { 1,0,0,1,0,1,0,1,0,0,1,0 },   // Pentatonica menor
        { 1,0,0,1,0,1,1,1,0,0,1,0 },   // Blues
        { 1,0,1,1,0,1,0,1,0,1,1,0 },   // Dorica
        { 1,0,1,0,1,1,0,1,0,1,1,0 },   // Mixolidia
        { 1,1,0,1,0,1,0,1,1,0,1,0 } }; // Frigia
    int m = 0;
    for (int d = 0; d < 12; ++d)
        if (deg[juce::jlimit (0, numScales - 1, scale)][d]) m |= 1 << ((key + d) % 12);
    return m;
}

inline const juce::StringArray& modeNames()     { static const juce::StringArray s { "Estudio", "En vivo" }; return s; }
// Tipos de banda del EQ
enum EqType { eqBell = 0, eqHighPass, eqLowPass, eqHighShelf, eqLowShelf, eqNotch };
inline const juce::StringArray& eqTypeNames()
{
    static const juce::StringArray s { "Campana", "Pasa altos", "Pasa bajos", "Estante agudo", "Estante grave", "Notch" };
    return s;
}
inline const juce::StringArray& dynModeNames()  { static const juce::StringArray s { "Suave", "Golpe", "Agresivo" }; return s; }
inline const juce::StringArray& charTypeNames() { static const juce::StringArray s { u8 ("C\xc3\xa1lido"), "Brillante", u8 ("Saturaci\xc3\xb3n") }; return s; }
inline const juce::StringArray& toneProfileNames()
{
    static const juce::StringArray s { "Neutro", u8 ("C\xc3\xa1lido"), "Brillante", "Aireado" };
    return s;
}
// Perfil de tono: suma a las 4 bandas (graves, medios graves, medios agudos, agudos)
inline float toneProfileOffset (int profile, int band)
{
    static const float o[4][4] { { 0, 0, 0, 0 }, { 1.5f, 0.5f, -1.0f, -1.5f }, { 0, -0.5f, 1.5f, 1.5f }, { 0, 0, 0.5f, 3.0f } };
    return o[juce::jlimit (0, 3, profile)][juce::jlimit (0, 3, band)];
}
constexpr double toneFreqs[4] { 120.0, 700.0, 4000.0, 12000.0 };
inline const juce::StringArray& revTypeNames()  { static const juce::StringArray s { "Placa", "Cuarto", "Nebulosa" }; return s; }
inline const juce::StringArray& dlyDivNames()   { static const juce::StringArray s { "1/16", "1/8", "1/4" }; return s; }

inline juce::String noteName (int midi)
{
    return keyNames()[((midi % 12) + 12) % 12] + juce::String (midi / 12 - 1);
}
} // namespace andro
