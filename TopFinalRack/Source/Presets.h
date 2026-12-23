#pragma once
// Presets de fabrica: que aparatos van, en que orden y con que valores (en unidades reales).
#include "motor/Fichas.h"
#include <vector>

namespace tfr
{
struct PresetAparato { int tipo; std::vector<std::pair<int, double>> v; bool on = true; };
struct PresetFabrica { const char* nombre; const char* grupo; std::vector<PresetAparato> rack; std::vector<std::pair<const char*, double>> fin; };

inline const std::vector<PresetFabrica>& presetsFabrica()
{
    static const std::vector<PresetFabrica> P {
        { "Cadena clásica", "INICIO", {
            { tPeq, { { 1, 0.3 }, { 2, 0.4 }, { 5, 0.8 }, { 8, 2.5 } } },
            { tBus, { { 0, -17 }, { 1, 1 }, { 2, 4 }, { 3, 4 }, { 4, 90 } } },
            { tVmu, { { 1, 6.5 } } },
            { tCin, { { 2, 1 }, { 0, 0 }, { 5, -0.2 }, { 6, 0.2 } } } },
          { { "l_push", 5 }, { "o_target", 1 } } },
        { "Rack vacío", "INICIO", {}, { { "k_in", 0 } } },
        { "Solo limitador", "INICIO", {}, { { "k_in", 0 }, { "l_style", 0 }, { "l_rel", 250 }, { "l_push", 4 } } },
        { "Dembow / reggaetón fuerte", "URBANO", {
            { tMid, { { 2, 115 }, { 3, 1.06 }, { 6, 1 } } },
            { tPeq, { { 0, 2 }, { 1, 1.0 }, { 2, 2.8 }, { 3, 5 }, { 4, 8 }, { 5, 1.0 }, { 8, 4 } } },
            { tBus, { { 0, -22 }, { 1, 1 }, { 2, 5 }, { 3, 4 }, { 4, 110 }, { 5, 1 } } },
            { tTub, { { 0, 3.5 }, { 1, 2 }, { 2, 2 }, { 3, 0 } } },
            { tCin, { { 0, 2 }, { 2, 1 }, { 3, 1 }, { 6, 0.2 } } } },
          { { "k_rep", 1.8 }, { "k_knee", 30 }, { "l_push", 11 }, { "l_att", 1.5 }, { "l_rel", 100 }, { "l_style", 1 }, { "l_link", 80 }, { "o_target", 3 } } },
        { "Trap: 808 al frente", "URBANO", {
            { tMid, { { 2, 125 }, { 4, 1.2 } } },
            { tPeq, { { 0, 1 }, { 1, 1.4 }, { 2, 2.8 }, { 3, 6 }, { 4, 9 }, { 5, 0.6 }, { 8, 4.5 } } },
            { tTub, { { 0, 3 }, { 2, 3.5 }, { 3, 0 } } },
            { tBus, { { 0, -21.5 }, { 1, 1 }, { 2, 5 }, { 3, 4 }, { 4, 150 } } },
            { tBax, { { 0, 3 }, { 3, 1.5 }, { 4, 7 } } } },
          { { "k_rep", 1.2 }, { "k_knee", 60 }, { "l_push", 10 }, { "l_att", 3 }, { "l_rel", 200 }, { "l_style", 1 }, { "o_target", 2 } } },
        { "Reggaetón cálido", "URBANO", {
            { tPeq, { { 0, 2 }, { 1, 0.7 }, { 2, 1.5 }, { 3, 4 }, { 4, 9 }, { 5, 0.5 }, { 8, 5 } } },
            { tVmu, { { 0, 1 }, { 1, 7 }, { 2, 35 }, { 3, 2 }, { 8, 1 } } },
            { tCin, { { 0, 3.5 }, { 2, 1 }, { 3, 0 }, { 5, -0.15 }, { 6, 0.15 } } },
            { tBax, { { 0, 2 }, { 3, 0.4 }, { 4, 6 } } } },
          { { "k_rep", 2 }, { "l_push", 8.6 }, { "l_style", 1 }, { "l_rel", 140 }, { "o_target", 2 } } },
        { "Club: muy fuerte", "URBANO", {
            { tMid, { { 2, 120 } } },
            { tPeq, { { 0, 2 }, { 1, 1.1 }, { 2, 3.1 }, { 5, 0.5 }, { 8, 4 } } },
            { tDbr, { { 0, -1.5 }, { 1, 1 }, { 2, 0 }, { 3, 4 }, { 4, 1 }, { 6, 120 } } },
            { tTub, { { 0, 4 }, { 1, 3 }, { 2, 2 } } },
            { tCin, { { 0, 4 }, { 2, 1 }, { 3, 2 }, { 5, -0.15 }, { 6, 0.4 } } } },
          { { "k_rep", 1.2 }, { "k_knee", 20 }, { "l_push", 12 }, { "l_style", 2 }, { "l_rel", 80 }, { "l_ceil", -0.5 }, { "o_target", 4 } } },
        { "Pop / balada brillante", "CANCIÓN", {
            { tSeq, { { 6, 280 }, { 7, -0.4 }, { 8, 0.8 }, { 3, 3200 }, { 4, 1 } } },
            { tLcr, { { 0, 2 }, { 1, 9 }, { 2, 0.7 }, { 6, 0.6 }, { 7, 3 } } },
            { tOpt, { { 0, 4.7 }, { 3, 0 }, { 4, 2 } } },
            { tCin, { { 0, 0 }, { 2, 2 }, { 3, 1 }, { 6, 0.5 } } } },
          { { "k_rep", 3 }, { "l_push", 7.4 }, { "l_style", 0 }, { "o_target", 1 } } },
        { "Bachata con aire", "CANCIÓN", {
            { tPeq, { { 0, 3 }, { 1, 0.3 }, { 2, 1.1 }, { 3, 6 }, { 4, 8 }, { 5, 1 }, { 8, 3 } } },
            { tOpt, { { 0, 4.8 }, { 3, 1 }, { 4, 4 }, { 5, 2 } } },
            { tMid, { { 2, 90 }, { 3, 1.1 }, { 4, 1.5 } } },
            { tCin, { { 0, 1 }, { 2, 2 }, { 5, -0.1 }, { 6, 0.15 } } } },
          { { "l_push", 8.4 }, { "l_style", 1 }, { "l_rel", 160 }, { "o_target", 1 } } },
        { "Salsa / merengue cálido", "CANCIÓN", {
            { tPeq, { { 0, 3 }, { 1, 0.5 }, { 5, 1.5 }, { 8, 4 } } },
            { tVmu, { { 1, 6.7 }, { 2, 40 }, { 3, 2 } } },
            { tCin, { { 0, 3 }, { 2, 1 }, { 4, 0.2 }, { 5, -0.25 }, { 6, 0.4 } } } },
          { { "l_push", 7 }, { "l_style", 1 }, { "o_target", 2 } } },
        { "Streaming limpio (-14)", "CANCIÓN", {
            { tBax, { { 0, 2 }, { 2, 0.5 }, { 3, 1.5 }, { 4, 7 } } },
            { tBus, { { 0, -18 }, { 1, 0 }, { 2, 5 }, { 3, 4 } } } },
          { { "k_rep", 3 }, { "l_push", 3.5 }, { "l_style", 0 }, { "l_rel", 200 }, { "o_target", 0 } } },
        { "Voz al frente (M/S)", "ARREGLO", {
            { tMid, { { 2, 100 }, { 5, 0.8 } } },
            { tSeq, { { 3, 2600 }, { 4, 1 }, { 5, 0.7 }, { 6, 320 }, { 7, -1.4 }, { 8, 0.9 } } },
            { tVmu, { { 1, 7 }, { 7, 1 } } } },
          { { "l_push", 6.5 }, { "l_style", 0 }, { "o_target", 2 } } },
        { "Domar agudos ásperos", "ARREGLO", {
            { tMul, { { 0, 120 }, { 1, 5000 }, { 2, -8 }, { 3, -8 }, { 4, -30 }, { 8, 2.5 }, { 9, 0.75 } } },
            { tPeq, { { 6, 2 }, { 7, 0.6 }, { 3, 6 }, { 4, 10 }, { 5, 0.6 } } },
            { tCin, { { 0, 1 }, { 2, 2 } } } },
          { { "l_push", 4 }, { "l_style", 0 } } },
        { "Controlar el 808", "ARREGLO", {
            { tMul, { { 0, 110 }, { 1, 4000 }, { 2, -18.5 }, { 3, -6 }, { 4, -14 }, { 5, 2 }, { 8, 3 }, { 9, 0.35 } } },
            { tMid, { { 2, 120 } } },
            { tTub, { { 0, 2 }, { 2, 3 }, { 3, 0 } } } },
          { { "l_push", 6 }, { "l_style", 1 }, { "o_target", 2 } } },
        { "Bus de batería", "ARREGLO", {
            { tDbr, { { 0, -4 }, { 1, 2 }, { 2, 0 }, { 3, 1 }, { 4, 3 }, { 7, 0.7 } } },
            { tTub, { { 0, 5 }, { 1, 3 } } },
            { tLcr, { { 6, 2 }, { 7, 3 }, { 0, 1.5 }, { 1, 7 } } } },
          { { "k_rep", 1 }, { "l_push", 2 }, { "l_style", 1 } } },
        { "Lo-fi de casete", "ARREGLO", {
            { tCin, { { 0, 9 }, { 2, 0 }, { 3, 0 }, { 4, 0.6 }, { 5, 0.5 }, { 7, 7 }, { 8, 1 } } },
            { tBax, { { 0, 7 }, { 5, 1 } } } },
          { { "l_push", 1 }, { "l_style", 1 } } },
    };
    return P;
}
} // namespace tfr
