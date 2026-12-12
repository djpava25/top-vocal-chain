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

// Modelo de publico: cada cantante es una persona distinta (no una copia de la voz original):
// hombre grave, hombre, mujer, mujer aguda, voz nasal o voz ronca, cada una con su timbre, su aire,
// su afinacion, su vibrato y su forma de entrar a las notas.
struct CrowdSinger
{
    int kind = 0;                 // 0 hombre grave, 1 hombre, 2 mujer, 3 mujer aguda, 4 nasal, 5 ronca
    float formant = 1.0f;         // largo de su garganta frente a la voz original (<1 mas grave, >1 mas aguda)
    float octave = 0.0f;          // en el unisono: canta la melodia una octava abajo o arriba
    float chestHz = 250, chestDb = 0, mouthHz = 900, mouthDb = 0, presHz = 3000, presDb = 0;   // color de su voz
    float nasalDb = 0;            // resonancia nasal (cerca de 1.2 kHz)
    float breath = 0;             // aire en la voz
    float offKey = 0;             // cuanto desafina siempre (cents)
    float vibCents = 0, vibRate = 5;
    float lateMs = 0;             // gente que entra tarde
    float gain = 1, cutoff = 6000, drive = 1, scoopDepth = -30, scoopMs = 50, wanderRate = 0.2f, wanderPhase = 0, pan = 0;
};
const char* crowdKindName (int kind);
// Las personas del publico para una parte (partIndex 0 = unisono). Siempre las mismas para el mismo modelo y parte.
std::vector<CrowdSinger> crowdCast (int model, int partIndex, bool unison);
// Para las pruebas: cuantas veces cambia el intervalo de una armonia (steps grados) a lo largo de la voz
int harmonyJumps (const juce::AudioBuffer<float>& voice, double sampleRate, int key, int scale, int steps);

// Detecta la tonalidad de la voz (raiz 0..11 y si es menor)
bool detectKey (const juce::AudioBuffer<float>& voice, double sampleRate, int& root, bool& minor);
}
