// TOP QUASAR: identificadores, listas y escalas
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace qz
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

inline const juce::StringArray& keyNames()
{
    static const juce::StringArray s { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
    return s;
}
inline const juce::StringArray& scaleNames()
{
    static const juce::StringArray s { "Mayor", "Menor", u8 ("Menor arm\xc3\xb3nica"), u8 ("Menor mel\xc3\xb3""dica"), u8 ("Crom\xc3\xa1tica"),
                                       u8 ("Pentat\xc3\xb3nica mayor"), u8 ("Pentat\xc3\xb3nica menor"), "Blues", u8 ("D\xc3\xb3rica"), "Mixolidia", "Frigia" };
    return s;
}
// mascara de 12 notas (bit 0 = Do) para una tonalidad y escala
inline int maskFor (int key, int scale)
{
    static const int deg[11] { 0xAB5, 0x5AD, 0x9AD, 0xAAD, 0xFFF, 0x295, 0x4A9, 0x4E9, 0x6AD, 0x6B5, 0x5AB };
    const int m = deg[juce::jlimit (0, 10, scale)];
    int out = 0;
    for (int d = 0; d < 12; ++d)
        if (m & (1 << d)) out |= 1 << ((key + d) % 12);
    return out;
}
// escala que usan los coros: las que tienen pocas notas (o todas) usan su escala madre
inline int harmonyMaskFor (int key, int scale)
{
    if (scale == 4 || scale == 5) return maskFor (key, 0);
    if (scale == 6 || scale == 7) return maskFor (key, 1);
    return maskFor (key, scale);
}

inline const juce::StringArray& intervalNames()
{
    static const juce::StringArray s { u8 ("Un\xc3\xadsono"), u8 ("3\xc2\xaa arriba"), u8 ("3\xc2\xaa abajo"), u8 ("4\xc2\xaa arriba"), u8 ("4\xc2\xaa abajo"),
                                       u8 ("5\xc2\xaa arriba"), u8 ("5\xc2\xaa abajo"), u8 ("6\xc2\xaa arriba"), "Octava arriba", "Octava abajo" };
    return s;
}
inline const juce::StringArray& colourNames()
{
    static const juce::StringArray s { "Limpio", u8 ("V\xc3\xa1lvula"), "Hierro", "Cinta", "Transistor", "Fuego" };
    return s;
}
inline const juce::StringArray& compNames()
{
    static const juce::StringArray s { "Terciopelo", "Calor", "Al frente", "Fuerte" };
    return s;
}
inline const juce::StringArray& roomNames()
{
    static const juce::StringArray s { u8 ("Placa de estrella"), "Cuarto de voz", u8 ("C\xc3\xa1mara tibia"), "Nave oscura", "Cristal", "Infinita" };
    return s;
}
inline const juce::StringArray& divNames()
{
    static const juce::StringArray s { "1/16", "1/8 tresillo", "1/8", "1/8 puntillo", "1/4", "1/4 puntillo", "1/2", u8 ("1 comp\xc3\xa1s") };
    return s;
}
inline const juce::StringArray& fxNames()
{
    static const juce::StringArray s { u8 ("Vac\xc3\xado"), u8 ("Tel\xc3\xa9""fono"), "Radio vieja", u8 ("Meg\xc3\xa1""fono"), "Lo-Fi", "Chorus", "Phaser",
                                       "Flanger", u8 ("Tr\xc3\xa9molo"), "Ancho", u8 ("Distorsi\xc3\xb3n"), "Barrido", "Robot", "Octava grave" };
    return s;
}
inline const juce::StringArray& stageNames()
{
    static const juce::StringArray s { u8 ("AFINACI\xc3\x93N"), "COROS", "PREVIO", "TONO", "CONTROL", "AIRE", "ESPACIO", "EFECTOS" };
    return s;
}
inline juce::String noteName (int midi) { return midi < 0 ? juce::String ("--") : keyNames()[midi % 12] + juce::String (midi / 12 - 1); }
} // namespace qz
