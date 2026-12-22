#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <vector>

// Motor de TOP NOTE EDITOR 2 (sin JUCE: se puede probar solo).
//   analyse()   escucha la toma: tono, volumen, sonoridad y consonantes cada 5 ms
//   segment()   separa las notas por melodia y por silaba, con su consonante delante; los soplos van aparte
//   Renderer    vuelve a cantar la toma con los cambios de cada nota. Lo que no se toca sale identico, muestra a muestra
//   Timeline    mover y estirar: las notas ligadas se acomodan solas y las consonantes viajan enteras
namespace ned
{
using Channels = std::vector<std::vector<float>>;

// Lo que el motor oyo: un valor cada 'hop' muestras
struct Curve
{
    double sr = 44100.0;
    int hop = 220, n = 0;
    std::vector<float> midi;    // tono en semitonos MIDI con decimales; 0 = sin tono
    std::vector<float> db;      // volumen
    std::vector<float> hf, mid; // energia por encima de 5 kHz y de 350 Hz (consonantes y silabas)
    std::vector<float> clear;   // 0..1: que tan clara es la nota
    float top = -120.0f;        // volumen del momento mas fuerte
    int frames() const { return (int) midi.size(); }
    float midiAt (double sample) const;
    float dbAt (double sample) const;
};

struct Note
{
    int f0 = 0, f1 = 0;                             // primer y ultimo cuadro del cuerpo (incluidos)
    int fc = 0;                                     // cuadro donde empieza la consonante que va pegada delante
    bool pitched = true;                            // false = soplo, consonante suelta o golpe
    float center = 60.0f;                           // tono detectado
    float level = -100.0f;                          // volumen medido
    float wobble = 0.0f;                            // cuanto vibra (semitonos)
    std::shared_ptr<const std::vector<float>> slow; // movimiento lento del tono, un valor por cuadro

    double t0 = 0, t1 = 0; // donde suena ahora (muestras de la toma)
    float shift = 0.0f;    // semitonos (con centesimas)
    float tune = 0.0f;     // 0..1: cuanto se acerca sola a la nota de la escala (lo usa el plugin para calcular 'shift')
    float mod = 1.0f;      // vibrato (0..2)
    float drift = 1.0f;    // deriva (0..2)
    float glide = 0.5f;    // paso a la nota siguiente si esta ligada: 0 = seco, 1 = largo
    float formant = 0.0f;  // timbre (semitonos)
    float gainDb = 0.0f;
    float airDb = 0.0f; // volumen de su consonante
    bool mute = false;
    bool hand = false; // afinada a mano: los ajustes generales la respetan
    bool cut = false;  // separada a proposito de la nota siguiente

    float target() const { return center + shift; }
    double s0 (int hop) const { return (f0 - 0.5) * hop; }
    double s1 (int hop) const { return (f1 + 0.5) * hop; }
    double sc (int hop) const { return fc < f0 ? (double) fc * hop : s0 (hop); }
    int len() const { return f1 - f0 + 1; }
};

enum Algorithm
{
    Melodic = 0,
    Percussive = 1
};

Curve analyse (const float* mono, int n, double sr, std::atomic<float>* progress = nullptr, const std::atomic<bool>* cancel = nullptr);
// solo los volumenes (para abrir un proyecto que ya trae el tono escuchado)
Curve levels (const float* mono, int n, double sr);
std::vector<Note> segment (const Curve&, int algorithm);
// vuelve a medir una nota (centro, movimiento lento, volumen) despues de cortarla o unirla
void measure (Note&, const Curve&);
// true si a y b son dos notas ligadas de la misma frase (sin corte)
bool linked (const Note& a, const Note& b);

struct KeyGuess
{
    int key = 0;
    bool minor = false;
    float sure = 0.0f;
};
KeyGuess guessKey (const std::vector<Note>&);

// Cuanto se mueve el tono en cada cuadro de unas notas ligadas (lo mismo se dibuja y se oye)
struct Path
{
    int a = 0;
    std::vector<float> move, form;
};
Path pathOf (const Curve&, const Note* notes, int count);

//==============================================================================
// Mover y estirar respetando a las vecinas. 'base' es como estaban las notas al empezar a arrastrar.
struct Timeline
{
    static std::vector<Note> move (const std::vector<Note>& base, const std::vector<int>& sel, double delta, const Curve&);
    static std::vector<Note> edge (const std::vector<Note>& base, int idx, bool right, double pos, const Curve&);
    static std::vector<Note> quantize (const std::vector<Note>& base, const std::vector<int>& sel, double grid, double origin, float amount,
                                       const Curve&);
    static double shortest (const Note&, const Curve&);
};

//==============================================================================
class Renderer
{
public:
    void setSource (std::shared_ptr<const Channels> audio, std::shared_ptr<const Curve> curve);
    struct Change
    {
        int a = 0, b = 0;
        bool cancelled = false;
        bool any() const { return b > a; }
    };
    // Aplica las notas y vuelve a calcular solo lo que cambio. Devuelve que pedazo de output() es nuevo
    Change apply (const std::vector<Note>&, const std::atomic<bool>* cancel = nullptr, std::atomic<float>* progress = nullptr);
    const Channels& output() const { return out; }
    int length() const { return total; }

    // solo para las pruebas: 0 = granos simples, 1 = con la envolvente de la voz aparte (lo normal)
    float envelope = 1.0f;

private:
    struct Grain
    {
        int left = 0;
        Channels g;
    };         // un ciclo de voz listo para recolocar
    struct Run // un tramo con voz continua
    {
        std::vector<double> marks;                       // una marca por ciclo
        std::vector<std::shared_ptr<const Grain>> clean; // granos con la envolvente aparte (se calculan al usarlos)
        int used = 0;
    };
    struct Piece
    {
        uint64_t key = 0;
        int L = 0, R = 0;      // sitio en la salida
        double dI = 0, dO = 0; // toma - salida al entrar y al salir
        bool copy = true;
        Channels data; // vacio si es copia
        std::vector<float> gain;
        int gainFrame = 0;                    // volumen por cuadro (vacio = 1)
        float gIn = 1, gOut = 1, gAir = 1;    // volumen al entrar, al salir y de la consonante
        double con = 0;                       // muestra de la toma donde empieza su consonante
        bool hardIn = false, hardOut = false; // corte a proposito: lleva fundido
    };
    using PiecePtr = std::shared_ptr<const Piece>;

    Run& runOf (int a, int b);
    std::shared_ptr<const Grain> cleanGrain (Run&, int m, double formant);
    PiecePtr voice (const std::vector<Note>&, int i, int j, int a, int b, uint64_t key);
    PiecePtr loose (const Note&, uint64_t key);
    Change assemble (const std::vector<PiecePtr>&, bool first);
    void copyTo (float* dst, const float* x, int count, double from) const;
    void gap (int a, int b, double d1, double d2, const Piece* prev, const Piece* next);
    void stretch (float* dst, const float* x, double sa, double sb, int count) const;
    const std::vector<float>& sincTable (double cutoff);

    std::shared_ptr<const Channels> src;
    std::shared_ptr<const Curve> c;
    std::vector<float> mono;
    int N = 0, total = 0;
    double sr = 44100.0;
    Channels out;
    std::map<std::pair<int, int>, Run> runs;
    int stamp = 0;
    std::vector<PiecePtr> plan;
    std::map<int, std::vector<float>> tables;
};
} // namespace ned
