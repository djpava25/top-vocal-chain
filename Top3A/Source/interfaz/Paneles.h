#pragma once
// Generado por el taller 3D (empaca3a.py): donde esta cada pieza de cada foto. No editar a mano.
// Las perillas y la luz de la celula van en .bin (un JPEG por cuadro).
namespace arte
{
constexpr float kFoto = 2.5f;                            // pixeles de foto por pixel de diseno
constexpr float luzCelula[] { 0.0f, 0.06f, 0.2f, 0.5f, 1.1f };
enum Que { qPerilla, qPalanca, qBoton, qEncendido, qAguja, qCelula, qPantalla };
struct Rect { float x, y, w, h; };
struct Parche { int x, y, w, h; };                       // dentro de <id>_par.jpg, en pixeles de foto
struct Item { Que q; int p; float x, y, w, h, r, ang; int pasos, tira; Rect caja; int parche, nParches; float px, py, largo; int extra; };
struct Panel { const char* id; float w, h; const Item* items; int n; const Parche* parches; int nParches; };
struct Tira { const char* id; float r; int cuadros, lado; };
static constexpr Item I_frente[] {
    { qAguja, 0, 350.0f, 38.0f, 340.0f, 136.0f, 0.0f, 0.0f, 0, -1, { 0.0f, 0.0f, 0.0f, 0.0f }, -1, 0, 520.0f, 293.0f, 201.633f, 0 },
    { qPerilla, 0, 214.0f, 136.0f, 0.0f, 0.0f, 50.0f, 150.0f, 0, 0, { 0.0f, 0.0f, 0.0f, 0.0f }, -1, 0, 0.0f, 0.0f, 0.0f, 0 },
    { qPerilla, 1, 826.0f, 136.0f, 0.0f, 0.0f, 50.0f, 150.0f, 0, 0, { 0.0f, 0.0f, 0.0f, 0.0f }, -1, 0, 0.0f, 0.0f, 0.0f, 0 },
    { qPalanca, 2, 106.0f, 306.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2, -1, { 78.0f, 278.0f, 56.0f, 56.0f }, 0, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qPalanca, 3, 176.0f, 306.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2, -1, { 148.0f, 278.0f, 56.0f, 56.0f }, 2, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qPerilla, 4, 250.0f, 306.0f, 0.0f, 0.0f, 19.0f, 150.0f, 0, 1, { 0.0f, 0.0f, 0.0f, 0.0f }, -1, 0, 0.0f, 0.0f, 0.0f, 0 },
    { qPerilla, 5, 333.0f, 306.0f, 0.0f, 0.0f, 19.0f, 150.0f, 0, 1, { 0.0f, 0.0f, 0.0f, 0.0f }, -1, 0, 0.0f, 0.0f, 0.0f, 0 },
    { qPerilla, 6, 707.0f, 306.0f, 0.0f, 0.0f, 19.0f, 150.0f, 0, 1, { 0.0f, 0.0f, 0.0f, 0.0f }, -1, 0, 0.0f, 0.0f, 0.0f, 0 },
    { qPerilla, 7, 790.0f, 306.0f, 0.0f, 0.0f, 19.0f, 150.0f, 0, 1, { 0.0f, 0.0f, 0.0f, 0.0f }, -1, 0, 0.0f, 0.0f, 0.0f, 0 },
    { qPalanca, 8, 864.0f, 306.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2, -1, { 836.0f, 278.0f, 56.0f, 56.0f }, 4, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qEncendido, 0, 934.0f, 306.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, -1, { 907.12f, 279.12f, 53.76f, 53.76f }, -1, 0, 0.0f, 0.0f, 0.0f, 0 },
    { qCelula, 0, 520.0f, 305.0f, 0.0f, 0.0f, 46.0f, 0.0f, 0, -1, { 444.0f, 228.0f, 152.0f, 152.0f }, -1, 0, 0.0f, 0.0f, 0.0f, 0 }, };
static constexpr Parche P_frente[] {{ 0, 0, 140, 140 }, { 142, 0, 140, 140 }, { 284, 0, 140, 140 }, { 426, 0, 140, 140 }, { 568, 0, 140, 140 }, { 710, 0, 140, 140 } };
static constexpr Item I_barra[] {
    { qBoton, 0, 32.0f, 26.0f, 28.0f, 26.0f, 0.0f, 0.0f, 0, -1, { 12.0f, 6.0f, 40.0f, 40.0f }, 0, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qBoton, 1, 66.0f, 26.0f, 28.0f, 26.0f, 0.0f, 0.0f, 0, -1, { 46.0f, 6.0f, 40.0f, 40.0f }, 2, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qPantalla, 0, 92.0f, 10.0f, 292.0f, 32.0f, 0.0f, 0.0f, 0, -1, { 0.0f, 0.0f, 0.0f, 0.0f }, -1, 0, 0.0f, 0.0f, 0.0f, 0 },
    { qBoton, 2, 404.0f, 18.0f, 24.0f, 12.0f, 0.0f, 0.0f, 0, -1, { 386.0f, 6.0f, 36.0f, 24.0f }, 4, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qBoton, 3, 404.0f, 34.0f, 24.0f, 12.0f, 0.0f, 0.0f, 0, -1, { 386.0f, 22.0f, 36.0f, 24.0f }, 6, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qBoton, 4, 458.0f, 26.0f, 64.0f, 26.0f, 0.0f, 0.0f, 0, -1, { 420.0f, 6.0f, 76.0f, 40.0f }, 8, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qBoton, 5, 536.0f, 26.0f, 32.0f, 26.0f, 0.0f, 0.0f, 0, -1, { 514.0f, 6.0f, 44.0f, 40.0f }, 10, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qBoton, 6, 574.0f, 26.0f, 28.0f, 26.0f, 0.0f, 0.0f, 0, -1, { 554.0f, 6.0f, 40.0f, 40.0f }, 12, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qBoton, 7, 612.0f, 26.0f, 32.0f, 26.0f, 0.0f, 0.0f, 0, -1, { 590.0f, 6.0f, 44.0f, 40.0f }, 14, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qPantalla, 1, 684.0f, 10.0f, 104.0f, 32.0f, 0.0f, 0.0f, 0, -1, { 0.0f, 0.0f, 0.0f, 0.0f }, -1, 0, 0.0f, 0.0f, 0.0f, 0 },
    { qBoton, 8, 850.0f, 26.0f, 100.0f, 26.0f, 0.0f, 0.0f, 0, -1, { 794.0f, 6.0f, 112.0f, 40.0f }, 16, 2, 0.0f, 0.0f, 0.0f, 0 },
    { qBoton, 9, 926.0f, 26.0f, 28.0f, 26.0f, 0.0f, 0.0f, 0, -1, { 906.0f, 6.0f, 40.0f, 40.0f }, 18, 2, 0.0f, 0.0f, 0.0f, 0 }, };
static constexpr Parche P_barra[] {{ 0, 0, 100, 100 }, { 102, 0, 100, 100 }, { 204, 0, 100, 100 }, { 306, 0, 100, 100 }, { 408, 0, 90, 60 }, { 500, 0, 90, 60 }, { 592, 0, 90, 60 }, { 684, 0, 90, 60 }, { 776, 0, 190, 100 }, { 968, 0, 190, 100 }, { 1160, 0, 110, 100 }, { 1272, 0, 110, 100 }, { 1384, 0, 100, 100 }, { 1486, 0, 100, 100 }, { 1588, 0, 110, 100 }, { 1700, 0, 110, 100 }, { 1812, 0, 280, 100 }, { 2094, 0, 280, 100 }, { 2376, 0, 100, 100 }, { 2478, 0, 100, 100 } };
static constexpr Tira tiras[] {{ "grande", 50.0f, 151, 324 }, { "chica", 19.0f, 101, 124 } };
static constexpr Panel paneles[] {
    { "frente", 1040.0f, 400.0f, I_frente, 12, P_frente, 6 },
    { "barra", 1040.0f, 52.0f, I_barra, 12, P_barra, 20 },
};
} // namespace arte
