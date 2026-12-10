#pragma once
// Mediciones de la referencia de afinador que eligio el usuario (19 exportaciones R0, M1..M18 de
// prueba_TUNE_AnalogHM.wav a 48 kHz). Se midio el tono de salida con demodulacion de armonicos
// (fase de entrada conocida). Tonalidad de la referencia: C mayor.
namespace tt2ref
{
// Velocidad (ms) -> constante de tiempo medida del filtro de un polo (ms), nota C4 -40 cents
constexpr int nSpeeds = 5;
constexpr double speedMs[nSpeeds]  { 10.0, 25.0, 50.0, 100.0, 200.0 };
constexpr double tauMs[nSpeeds]    {  8.6, 24.4, 49.8,  99.9, 199.0 };
// inicio de la correccion despues del arranque de la nota (ms), promedio de 15 ajustes: 16 .. 19.6
constexpr double onsetMs = 17.3;
// correccion final en cents de las notas sostenidas (C4 -40, E4 +15, A4 -20)
constexpr double steady[3] { 40.0, -15.0, 20.0 };
// Cantidad 50 % y 75 % (velocidad 0): fraccion de la correccion
constexpr double amount50 = 0.500, amount75 = 0.750;
// Vibrato 5.5 Hz +-20 cents sobre A3: lo que queda del vibrato en la salida (ganancia a 5.5 Hz)
constexpr double vibSpeed[6] { 0.0, 10.0, 25.0, 50.0, 100.0, 200.0 };
constexpr double vibGain[6]  { 0.096, 0.413, 0.655, 0.864, 0.961, 0.989 };
// Sosten -50 (velocidad 0), vibrato +-50 cents: ganancia entre 0.6 y 1.2 s (sin sosten: 0.058)
constexpr double sustainGain = 0.717, sustainOffGain = 0.058;
// Deslizamiento A3 -> A4 -> A3 (3 s cada tramo) en C mayor, velocidad 0: notas de salida (midi) y
// momento en que la salida cruza el punto medio entre las dos notas (s desde el inicio): la referencia cambia
// justo cuando la voz pasa por el punto medio (0.25, 0.625, 1.0 ... s), ~1 ms antes.
constexpr int nSteps = 14;
constexpr int glideNotes[nSteps + 1] { 57, 59, 60, 62, 64, 65, 67, 69, 67, 65, 64, 62, 60, 59, 57 };
constexpr double glideSwitch[nSteps] { 0.2491, 0.6237, 0.9989, 1.5000, 1.8733, 2.2494, 2.7484, 3.2479, 3.7480, 4.1249, 4.4984, 4.9981, 5.3739, 5.7489 };
// Velocidad -3 ms: cambia de nota antes que con 0 (mediana, ms): deslizamiento 1.0, frase ligada 2.0
constexpr double negEarlierMs = 1.0;
// Doble (mezcla 50 %, ancho 100 %): nivel RMS respecto de la entrada y retraso de las copias
constexpr double dblL = 1.42, dblR = 1.37, dblMid = 1.21, dblSide = 0.70, dblDelayMs = 16.0;
}
