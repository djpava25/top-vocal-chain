#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "DSP/PitchCorrector.h"
#include "DSP/Psola.h"
#include "DSP/Effects.h"

// MOTOR DEL CORO (offline): toma una voz, detecta su tono nota a nota y crea varias voces por parte
// (unisono, octavas y armonias de 3ª y 5ª dentro de la tonalidad), cada una con su afinacion, tiempo,
// formante y posicion estereo, como un coro real. Despues: microfono (EQ) y sala (reverb).
namespace choir
{
struct Settings
{
    int model = 0, mic = 0, key = 9, scale = 1;
    bool octUp = false, octDown = false, thirdUp = false, thirdDown = false, fifthUp = false, fifthDown = false;
    bool stereo = true, includeUnison = true;
};

// crowd = modelo de publico: mucha gente cantando lejos del escenario (afinacion imprecisa, entradas tarde,
// voces de hombres y mujeres en octavas distintas, gritado y una arena enorme alrededor)
struct ModelInfo { const char* name; int voices; float detuneCents, timingMs, vibrato, formantSpread, reverb, decay; int reverbType; bool crowd = false; };
const std::vector<ModelInfo>& models();
const juce::StringArray& micNames();
juce::StringArray modelNames();

// Una parte del coro por separado (unisono, octava arriba, tercera abajo...) para llevarla a su propia pista
struct Stem { juce::String name, tag; juce::AudioBuffer<float> audio; };
// mix = todo el coro junto; stems = cada parte sola. Todas tienen el mismo largo y empiezan en el mismo punto,
// y la suma de las partes es exactamente el mix.
struct Result { juce::AudioBuffer<float> mix; std::vector<Stem> stems; };

// Crea el coro con sus partes. progress: 0..1. Si cancel pasa a true, se detiene y devuelve vacio.
Result renderParts (const juce::AudioBuffer<float>& voice, double sampleRate, const Settings& s,
                    std::atomic<float>& progress, const std::atomic<bool>& cancel);

// Solo el coro completo (estereo)
juce::AudioBuffer<float> render (const juce::AudioBuffer<float>& voice, double sampleRate, const Settings& s,
                                 std::atomic<float>& progress, const std::atomic<bool>& cancel);

int crowdModelIndex();
// Para las pruebas: cuantas veces cambia el intervalo de una armonia (steps grados) a lo largo de la voz
int harmonyJumps (const juce::AudioBuffer<float>& voice, double sampleRate, int key, int scale, int steps);

// Detecta la tonalidad de la voz (raiz 0..11 y si es menor)
bool detectKey (const juce::AudioBuffer<float>& voice, double sampleRate, int& root, bool& minor);
}
