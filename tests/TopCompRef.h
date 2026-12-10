#pragma once
// Numeros medidos en la referencia de software que eligio el usuario (posiciones del archivo de prueba).
// Reduccion de ganancia en dB (positiva); tono de 1 kHz salvo donde se indica.
namespace topcompref
{
    // curva estatica: entrada en dBFS (pico del seno)
    constexpr float inDb[]      { -42, -34, -26, -18, -10, -2 };
    constexpr float fixedThr30[] { 0.41f, 2.78f, 6.76f, 11.18f, 15.65f, 19.92f };   // Fixed, threshold -30, ratio 2
    constexpr float manualThr20[] { 0.03f, 0.54f, 3.15f, 7.21f, 11.64f, 18.99f };  // Manual rapido, threshold -20
    constexpr float ratio10Thr0[] { 0.0f, 0.03f, 0.06f, 0.05f, 0.63f, 3.57f };     // Fixed, threshold 0, ratio 10
    // rafaga: -40 dBFS -> -10 dBFS (1 s) -> -40 dBFS; tiempos en ms desde el cambio
    constexpr float attMs[] { 2, 5, 10, 15, 30, 50, 100 };
    constexpr float relMs[] { 5, 15, 50, 100, 200 };
    constexpr float manFastAtt[] { 0.0f, 5.67f, 10.55f, 10.91f, 11.4f, 11.59f, 11.63f };
    constexpr float manFastRel[] { 8.97f, 0.66f, 0.0f, 0.0f, 0.0f };
    constexpr float manMidAtt[] { 0.03f, 0.03f, 0.03f, 0.03f, 5.16f, 10.88f, 11.17f };
    constexpr float manMidRel[] { 11.28f, 11.14f, 9.34f, 5.78f, 0.17f };
    constexpr float fixedAtt[] { 7.36f, 9.8f, 12.58f, 14.11f, 15.34f, 15.55f, 15.64f };   // threshold -30
    constexpr float fixedRel[] { 10.89f, 7.76f, 1.62f, 0.71f, 0.7f };
    // filtro del sidechain (threshold 0, seno de -10 dBFS): reduccion segun la frecuencia
    constexpr float hpfHz[] { 80, 120, 200, 300, 500 };
    constexpr float hpf120[] { 0.08f, 0.32f, 0.63f, 0.74f, 0.79f };
    constexpr float hpf500[] { 0.02f, 0.03f, 0.17f, 0.44f, 0.67f };
    // color con el threshold apagado
    constexpr float levelDb = 0.11f, lowShelf20 = 0.38f, high10k = 0.29f;
    constexpr float h2At100 = -60.4f, h2At1k = -77.7f;   // senal de -2 dBFS
}
