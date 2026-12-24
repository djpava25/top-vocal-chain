// TOP QUASAR: presets de fabrica y combinaciones de efectos (propios de AnalogHM).
// Cada preset parte de los valores por defecto y cambia solo lo que se lista.
// No tocan la tonalidad, la escala ni el modo directo: eso depende de la cancion.
#pragma once
#include <initializer_list>
#include <utility>
#include <vector>

namespace qz
{
struct Preset
{
    const char* group;
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

inline std::vector<Preset> buildPresets()
{
    return {
        { "Inicio", "Voz natural", { { "tune_speed", 30 }, { "comp_amt", 45 }, { "ds_amt", 30 }, { "eq4_g", 1.5f }, { "rev_amt", 14 } } },

        { "Reggaet\xc3\xb3n", "Al frente", { { "tune_speed", 8 }, { "pre_color", 1 }, { "pre_drive", 30 }, { "eq2_g", -2.5f }, { "eq4_g", 3 }, { "eq5_g", 2 },
              { "comp_char", 2 }, { "comp_amt", 68 }, { "ds_amt", 45 }, { "air_silk", 35 }, { "air_shine", 2 }, { "rev_amt", 12 }, { "rev_len", 35 },
              { "dly_amt", 14 }, { "dly_div", 4 }, { "duck", 55 } } },
        { "Reggaet\xc3\xb3n", "Perreo oscuro", { { "tune_speed", 0 }, { "pre_color", 2 }, { "pre_drive", 45 }, { "eq1_g", 2 }, { "eq3_g", -2 }, { "comp_char", 3 },
              { "comp_amt", 62 }, { "tape", 30 }, { "rev_room", 3 }, { "rev_amt", 20 }, { "rev_tone", 30 }, { "dly_amt", 18 }, { "dly_div", 3 }, { "dly_ping", 1 } } },
        { "Reggaet\xc3\xb3n", "Coro ancho", { { "tune_speed", 5 }, { "har_on", 1 }, { "har_a_int", 0 }, { "har_a_pan", -80 }, { "har_b_int", 0 }, { "har_b_pan", 80 },
              { "har_spread", 75 }, { "har_level", 70 }, { "eq_hp", 160 }, { "comp_amt", 60 }, { "rev_amt", 22 }, { "air_shine", 3 } } },

        { "Trap", "Nocturno", { { "tune_speed", 0 }, { "tune_amount", 100 }, { "pre_color", 1 }, { "pre_drive", 35 }, { "eq_hp", 110 }, { "eq2_g", -3 }, { "eq5_g", 3 },
              { "comp_char", 3 }, { "comp_amt", 70 }, { "ds_amt", 50 }, { "air_silk", 45 }, { "rev_room", 0 }, { "rev_amt", 16 }, { "dly_amt", 22 }, { "dly_div", 3 },
              { "dly_ping", 1 }, { "duck", 65 } } },
        { "Trap", "Robot en la luna", { { "tune_speed", 0 }, { "tune_formant", -2 }, { "comp_char", 3 }, { "comp_amt", 75 }, { "fx1_type", 5 }, { "fx1_amt", 35 },
              { "rev_room", 4 }, { "rev_amt", 26 }, { "dly_amt", 20 }, { "dly_div", 2 } } },
        { "Trap", "Adlib lejano", { { "tune_speed", 0 }, { "eq_hp", 300 }, { "eq_lp", 6500 }, { "comp_amt", 70 }, { "dbl_mix", 40 }, { "rev_room", 3 }, { "rev_amt", 38 },
              { "dly_amt", 35 }, { "dly_div", 4 }, { "dly_fb", 45 }, { "dly_ping", 1 } } },

        { "Dembow", "Calle", { { "tune_speed", 12 }, { "pre_color", 4 }, { "pre_drive", 40 }, { "eq2_g", -2 }, { "eq4_g", 4 }, { "comp_char", 3 }, { "comp_amt", 72 },
              { "ds_amt", 40 }, { "tape", 25 }, { "rev_room", 1 }, { "rev_amt", 10 }, { "dly_amt", 8 }, { "dly_div", 2 } } },
        { "Dembow", "Meg\xc3\xa1""fono del barrio", { { "tune_speed", 10 }, { "comp_char", 3 }, { "comp_amt", 70 }, { "fx1_type", 3 }, { "fx1_amt", 75 }, { "dly_amt", 16 }, { "dly_div", 4 } } },

        { "Bachata", "Sala c\xc3\xa1lida", { { "tune_speed", 60 }, { "tune_human", 55 }, { "tune_flex", 25 }, { "pre_color", 2 }, { "pre_drive", 18 }, { "eq2_g", -1.5f },
              { "eq4_g", 2 }, { "comp_char", 1 }, { "comp_amt", 48 }, { "ds_amt", 30 }, { "rev_room", 2 }, { "rev_amt", 26 }, { "rev_len", 60 }, { "dly_amt", 6 } } },
        { "Salsa y merengue", "Preg\xc3\xb3n claro", { { "tune_speed", 70 }, { "tune_human", 60 }, { "tune_flex", 35 }, { "eq_hp", 110 }, { "eq4_g", 3 }, { "eq5_g", 2 },
              { "comp_char", 1 }, { "comp_amt", 55 }, { "rev_room", 0 }, { "rev_amt", 18 } } },

        { "Pop", "Brillo de estudio", { { "tune_speed", 25 }, { "tune_human", 30 }, { "eq2_g", -2 }, { "eq4_g", 2.5f }, { "eq5_g", 3 }, { "comp_char", 0 }, { "comp_amt", 58 },
              { "ds_amt", 45 }, { "air_silk", 50 }, { "air_shine", 2.5f }, { "rev_room", 0 }, { "rev_amt", 20 }, { "dly_amt", 8 }, { "dly_div", 3 } } },
        { "Pop", "Coro con tercera", { { "tune_speed", 15 }, { "har_on", 1 }, { "har_a_int", 1 }, { "har_a_pan", -55 }, { "har_b_int", 5 }, { "har_b_pan", 55 },
              { "har_level", 60 }, { "har_spread", 50 }, { "comp_amt", 55 }, { "air_silk", 30 }, { "rev_amt", 22 } } },
        { "R&B", "Seda", { { "tune_speed", 35 }, { "tune_human", 40 }, { "pre_color", 1 }, { "pre_drive", 22 }, { "eq1_g", 1.5f }, { "eq3_g", -1.5f }, { "comp_char", 0 },
              { "comp_amt", 60 }, { "air_silk", 55 }, { "rev_room", 2 }, { "rev_amt", 24 }, { "dly_amt", 12 }, { "dly_div", 5 }, { "duck", 60 } } },
        { "Balada", "Cerca y grande", { { "tune_speed", 80 }, { "tune_human", 65 }, { "tune_flex", 30 }, { "comp_char", 0 }, { "comp_amt", 52 }, { "rev_room", 0 },
              { "rev_amt", 30 }, { "rev_len", 70 }, { "dly_amt", 8 }, { "dly_div", 4 }, { "duck", 60 } } },
        { "Drill", "Fr\xc3\xado", { { "tune_speed", 6 }, { "eq_hp", 110 }, { "eq2_g", -3.5f }, { "eq4_g", 2 }, { "comp_char", 3 }, { "comp_amt", 66 }, { "tape", 20 },
              { "rev_room", 3 }, { "rev_amt", 14 }, { "rev_tone", 35 }, { "dly_amt", 12 }, { "dly_div", 4 } } },
        { "Corridos", "Voz de frente", { { "tune_speed", 55 }, { "tune_human", 45 }, { "pre_color", 2 }, { "pre_drive", 24 }, { "eq4_g", 2.5f }, { "comp_char", 1 },
              { "comp_amt", 58 }, { "rev_room", 1 }, { "rev_amt", 14 } } },
        { "Afrobeats", "Suave y abierto", { { "tune_speed", 18 }, { "eq5_g", 2.5f }, { "comp_char", 0 }, { "comp_amt", 55 }, { "dbl_mix", 30 }, { "air_silk", 30 },
              { "rev_room", 2 }, { "rev_amt", 16 }, { "dly_amt", 14 }, { "dly_div", 3 } } },
    };
}

// combinaciones para los tres espacios de efectos
struct FxCombo { const char* name; int type[3]; int amt[3]; };
inline const std::vector<FxCombo>& fxCombos()
{
    static const std::vector<FxCombo> c {
        { "Sin efectos",            { 0, 0, 0 },   { 50, 50, 50 } },
        { "Llamada de madrugada",   { 1, 0, 0 },   { 85, 50, 50 } },
        { "Emisora del recuerdo",   { 2, 4, 0 },   { 80, 25, 50 } },
        { "Grito en la esquina",    { 3, 10, 0 },  { 75, 25, 50 } },
        { "Cinta gastada",          { 4, 5, 0 },   { 45, 25, 50 } },
        { "Nube rosada",            { 5, 6, 9 },   { 45, 30, 45 } },
        { "Avi\xc3\xb3n de regreso",       { 7, 0, 0 },   { 65, 50, 50 } },
        { "Pulso del beat",         { 8, 0, 0 },   { 60, 50, 50 } },
        { "Muro ancho",             { 9, 5, 0 },   { 75, 25, 50 } },
        { "Subida de intro",      { 11, 2, 0 },  { 90, 40, 50 } },
        { "Extraterrestre",         { 12, 6, 0 },  { 55, 45, 50 } },
        { "Sombra grave",           { 13, 10, 0 }, { 60, 20, 50 } },
    };
    return c;
}
} // namespace qz
