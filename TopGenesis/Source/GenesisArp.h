#pragma once
// TOP GENESIS: acordes automaticos y patrones ritmicos del arpegiador (Dembow, Trap, Montuno, Merengue, Skank...).
// Un patron es una lista de pasos en la rejilla del arpegiador. Cada paso dice que nota del acorde toca:
//   idx >= 0: nota del acorde (0 = la mas grave); si se pasa del acorde sigue en la octava de arriba
//   idx = kAll: todo el acorde junto     idx = kOrder: sigue el "orden" elegido (arriba, abajo...)
#include <vector>
#include <algorithm>
#include "GenesisDsp.h"

namespace gen
{
enum ArpPattern { pFree = 0, pDembow, pTrap, pMontuno, pMerengue, pSkank, pBachata, pAfro, pDetroit, pPlugg, pDrill, pJersey, kNumPatterns };
enum ArpMode { mUp = 0, mDown, mUpDown, mRandom, mChord };
enum ChordType { cOff = 0, cMaj, cMin, cMin7, cMaj7, cMin9, cSus2, cFifth, cOct };

inline std::vector<int> chordIntervals (int c)
{
    switch (c)
    {
        case cMaj:   return { 0, 4, 7 };
        case cMin:   return { 0, 3, 7 };
        case cMin7:  return { 0, 3, 7, 10 };
        case cMaj7:  return { 0, 4, 7, 11 };
        case cMin9:  return { 0, 3, 7, 10, 14 };
        case cSus2:  return { 0, 2, 7 };
        case cFifth: return { 0, 7 };
        case cOct:   return { 0, 12 };
        default:     return { 0 };
    }
}

struct Step { bool on = false; int idx = 0; int oct = 0; float acc = 1.0f; bool dbl = false; float len = 1.0f; };
constexpr int kAll = -1, kOrder = -2;

struct Pattern { std::vector<Step> s; };

inline Step S (int idx, float acc = 1.0f, bool dbl = false, int oct = 0, float len = 1.0f) { Step x; x.on = true; x.idx = idx; x.acc = acc; x.dbl = dbl; x.oct = oct; x.len = len; return x; }
inline Step R() { return Step(); }

inline const Pattern& pattern (int id)
{
    static const std::vector<Pattern> all = [] {
        std::vector<Pattern> v ((size_t) kNumPatterns);
        // Libre: una nota por paso en el orden elegido
        v[pFree].s = { S (kOrder) };
        // Dembow: 3+3+2 en semicorcheas (el golpe del reggaeton), la melodia sube y baja por el acorde
        v[pDembow].s = { S (0, 1.0f), R(), R(), S (2, 0.8f), R(), R(), S (1, 0.9f), R(),
                         S (3, 0.85f), R(), R(), S (2, 0.8f), R(), R(), S (1, 0.75f), S (2, 0.55f, false, 0, 0.6f) };
        // Trap: semicorcheas con dobles rapidos y saltos de octava (estilo campana)
        v[pTrap].s = { S (0, 1.0f), R(), S (2, 0.75f), S (2, 0.55f), R(), S (1, 0.8f), S (3, 0.85f), R(),
                       S (2, 0.8f), R(), S (0, 0.7f, false, 1), S (0, 0.5f, false, 1), R(), S (2, 0.75f), S (1, 0.65f), R() };
        // Montuno de salsa: 2 compases en corcheas, el piano en octavas con anticipaciones (sentido de clave 2-3)
        v[pMontuno].s = { S (0, 1.0f, true), S (2, 0.7f), S (1, 0.85f, true), S (2, 0.7f), R(), S (0, 0.9f, true), S (2, 0.7f), S (1, 0.85f, true),
                          S (2, 0.75f), S (0, 0.9f, true), S (2, 0.7f), S (1, 0.85f, true), R(), S (1, 0.8f, true), S (2, 0.7f), S (0, 0.95f, true) };
        // Merengue: guajeo de piano en octavas, celula que gira (raiz-quinta-tercera-quinta) y remate al final
        v[pMerengue].s = { S (0, 1.0f, true), S (2, 0.6f), S (1, 0.8f, true), S (2, 0.6f), S (0, 0.9f, true), S (2, 0.6f), S (1, 0.8f, true), S (2, 0.6f),
                           S (0, 0.95f, true), S (2, 0.6f), S (1, 0.8f, true), S (2, 0.6f), S (1, 0.85f, true), S (2, 0.65f), S (3, 0.8f, true), S (2, 0.65f) };
        // Skank de reggae: acorde corto en los tiempos 2 y 4 (contratiempo), con un toque suave de "burbuja"
        v[pSkank].s = { R(), R(), S (kAll, 1.0f, false, 0, 0.55f), R(), R(), R(), S (kAll, 1.0f, false, 0, 0.55f), S (kAll, 0.35f, false, 0, 0.4f) };
        // Bachata: requinto en semicorcheas que sube y baja por el acorde
        v[pBachata].s = { S (0, 1.0f), S (2, 0.65f), S (1, 0.75f), S (2, 0.6f), S (3, 0.85f), S (2, 0.6f), S (1, 0.7f), S (2, 0.6f),
                          S (0, 0.95f), S (2, 0.65f), S (1, 0.75f), S (2, 0.6f), S (4, 0.85f), S (3, 0.7f), S (2, 0.65f), S (1, 0.6f) };
        // Afro: tresillo + golpes sueltos, con aire
        v[pAfro].s = { S (0, 1.0f), R(), R(), S (2, 0.8f), R(), R(), S (1, 0.85f), R(),
                       R(), R(), S (3, 0.8f), R(), S (2, 0.75f), R(), R(), R() };
        // Detroit: piano que rebota, pocas notas y huecos para que el rapero entre a destiempo
        v[pDetroit].s = { S (0, 1.0f), R(), R(), S (2, 0.75f), R(), R(), S (1, 0.85f, false, 0, 0.7f), R(),
                          R(), S (0, 0.7f, false, 1), R(), S (2, 0.8f), R(), S (3, 0.85f), R(), S (1, 0.6f, false, 0, 0.6f) };
        // Plugg: melodia saltarina de juguete, sube y baja con un salto de octava al final
        v[pPlugg].s = { S (0, 1.0f), R(), S (1, 0.7f), S (2, 0.85f), R(), S (3, 0.8f), R(), S (2, 0.7f),
                        S (1, 0.85f), R(), S (0, 0.75f, false, 1), R(), S (2, 0.8f), S (1, 0.6f), R(), R() };
        // Drill: notas repetidas en grupos de tres que caen a destiempo (la tension del drill)
        v[pDrill].s = { S (0, 1.0f), R(), R(), S (0, 0.6f), R(), R(), S (2, 0.9f), R(),
                        S (1, 0.85f), R(), R(), S (1, 0.55f), R(), S (3, 0.85f), R(), S (2, 0.7f, false, 0, 0.7f) };
        // Jersey: rafagas de tres golpes que empujan (el rebote del Jersey club)
        v[pJersey].s = { S (0, 1.0f, false, 0, 0.6f), R(), S (0, 0.8f, false, 0, 0.6f), R(), S (0, 0.9f, false, 0, 0.6f), R(), R(), R(),
                         S (2, 1.0f, false, 0, 0.6f), R(), S (1, 0.8f, false, 0, 0.6f), R(), S (2, 0.9f, false, 0, 0.6f), R(), S (3, 0.7f), R() };
        return v;
    }();
    return all[(size_t) std::max (0, std::min ((int) kNumPatterns - 1, id))];
}

// Notas base del acorde que se arpegia: las teclas sostenidas (ordenadas). Si hay una sola tecla y el acorde
// automatico esta encendido, se arma el acorde sobre esa tecla.
inline std::vector<int> chordPool (const std::vector<int>& heldSorted, int chord)
{
    std::vector<int> out;
    if (heldSorted.empty()) return out;
    if (heldSorted.size() == 1 && chord != cOff)
    {
        for (int iv : chordIntervals (chord)) out.push_back (heldSorted[0] + iv);
        return out;
    }
    return heldSorted;
}

// Notas que toca un paso. cycle = cuantas veces se ha repetido el patron (para subir de octava).
inline std::vector<int> stepNotes (const Step& st, const std::vector<int>& base, int mode, int octs, long orderCounter, int cycle, Rng& rng)
{
    std::vector<int> out;
    if (! st.on || base.empty()) return out;
    const int m = (int) base.size();
    const int octShift = 12 * ((octs > 1) ? (cycle % octs) : 0) + 12 * st.oct;
    if (st.idx == kAll || mode == mChord)
    {
        for (int n : base) out.push_back (n + octShift);
        if (st.dbl) out.push_back (base[0] + 12 + octShift);
        return out;
    }
    int idx = st.idx;
    if (idx == kOrder)
    {
        // pool que cubre las octavas elegidas
        std::vector<int> pool;
        for (int o = 0; o < std::max (1, octs); ++o) for (int n : base) pool.push_back (n + 12 * o);
        const int P = (int) pool.size();
        long k = orderCounter;
        int n = pool[0];
        switch (mode)
        {
            case mDown: n = pool[(size_t) (P - 1 - (int) (k % P))]; break;
            case mUpDown:
            {
                const int per = std::max (1, 2 * P - 2);
                int q = (int) (k % per); if (q >= P) q = per - q;
                n = pool[(size_t) std::max (0, std::min (P - 1, q))];
                break;
            }
            case mRandom: n = pool[(size_t) (rng.next() % (uint32_t) P)]; break;
            default: n = pool[(size_t) (k % P)]; break;
        }
        out.push_back (n + 12 * st.oct);
        if (st.dbl) out.push_back (n + 12 + 12 * st.oct);
        return out;
    }
    const int n = base[(size_t) (idx % m)] + 12 * (idx / m) + octShift;
    out.push_back (n);
    if (st.dbl) out.push_back (n + 12);
    return out;
}
} // namespace gen
