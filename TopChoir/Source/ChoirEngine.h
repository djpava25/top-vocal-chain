#pragma once
#include "VoiceEar.h"
#include <array>
#include <functional>
#include <mutex>
#include <string>

// MOTOR DE TOP CHOIR 2 (sin JUCE: se puede probar solo).
//   listen()  oye la voz guia: notas, silabas, consonantes, tonalidad, y separa lo que vibra (cuerdas) de la boca
//   cast()    reparte las personas: cada una con su garganta, su oido, su manera de entrar, su vibrato y su sitio
//   sing()    vuelve a cantar un tramo con todas ellas. Nadie es copia de nadie: el tono, el tiempo, la boca y hasta el
//             ruido de las eses se calculan para cada una por separado
//   Hall      la sala, hecha con ruido que se apaga (sin ecos metalicos)
namespace choir
{
// iguales de verdad, bit a bit (para saber si algo cambio)
template <typename T> bool same (T a, T b) { return ! (a < b) && ! (b < a); }
enum PartId
{
    Unison = 0,
    OctUp,
    OctDown,
    ThirdUp,
    ThirdDown,
    FifthUp,
    FifthDown,
    numParts
};
struct PartInfo
{
    const char* name;
    const char* tag;
};
const PartInfo& partInfo (int part);

constexpr int maxSingers = 48;

// Un estilo de coro: lo que ponen las perillas al elegirlo y lo que hay detras
struct Style
{
    const char* name;
    // perillas
    int singers;
    float loose, vibrato, effort, gender, room, bright, tune;
    int hall;
    // por dentro, con las perillas a la mitad
    float lateMs, noteMs;       // cuanto se separan al entrar: cada persona siempre, y en cada nota
    float biasCents, noteCents; // cuanto se separan de la nota: cada persona siempre, y en cada nota
    float driftCents;           // cuanto pasea el tono mientras aguantan
    float scoop, scoopCents;    // cuantos entran resbalando desde abajo y desde donde
    float fall, fallCents;      // cuantos dejan caer el final
    float vibShare, vibCents;   // cuantos hacen vibrato y de cuanto
    float breath, rough;        // aire y aspereza
    float hush;                 // cuanto callan las consonantes los que no llevan la letra (dB)
    float octMix;               // en el unisono, cuantos se van a su octava natural
    float nearZ, farZ;          // de donde a donde estan parados
    float throat;               // cuanto cambia la garganta de uno a otro
    std::array<float, 8> tone;  // hacia que color va el coro: 125, 250, 500, 1k, 2k, 4k, 8k, 16k (dB)
    float glue, heat;           // cuanto se pega y se calienta la mezcla
};
const std::vector<Style>& styles();

struct HallInfo
{
    const char* name;
    float seconds, low, high; // cuanto dura, y cuanto mas (o menos) duran los graves y los agudos
    float preMs, bloomMs;     // lo que tarda en contestar y en llenarse
    float bright;             // hasta donde llega (Hz)
    float walls;              // tamano para los primeros rebotes (m)
    float echo, echoMs;       // rebote largo de estadio
};
const std::vector<HallInfo>& halls();

struct Settings
{
    int style = 0;
    int key = 0, scale = 0; // 0 cromatica, 1 mayor, 2 menor
    std::array<bool, numParts> part{ { true, false, false, false, false, false, false } };
    int singers = 16;
    float loose = 0.5f, vibrato = 0.5f, effort = 0.5f, gender = 0.0f, tune = 0.8f;
    int hall = 1;
    uint32_t people = 1; // otra semilla = otra gente
    // sitios movidos a mano: x -1..1, z 0..1 (NaN = el suyo)
    std::array<std::pair<float, float>, maxSingers> spot;
    Settings();
    bool operator== (const Settings&) const;
};

// Una persona del coro
struct Singer
{
    int part = 0;
    int kind = 0; // 0 bajo, 1 baritono, 2 tenor, 3 contralto, 4 mezzo, 5 soprano
    bool woman = false;
    int throat = 0; // cual de las gargantas calculadas usa
    float octave = 0;
    float bias = 0, noteCents = 0, driftCents = 0;
    float scoop = 0, scoopCents = 0, fall = 0, fallCents = 0;
    float vibCents = 0, vibRate = 5, vibDelay = 0.25f;
    float lateMs = 0, noteMs = 0;
    float smooth = 0; // que tan despacio pasa de una nota a otra (cuadros)
    float hushDb = 0, breathDb = 0;
    float own = 0.6f; // cuanto de su aire es suyo y no de la voz guia
    float rough = 0;
    float tiltDb = 0; // brillo propio
    float eqHz[2]{ 900, 2600 }, eqDb[2]{ 0, 0 };
    float gainDb = 0, swing = 1;
    float x = 0, z = 0.5f;
    uint32_t seed = 1;
};
struct Throat
{
    float scale = 1;                                // largo de la garganta (<1 mas grande y grave)
    std::array<float, 5> bend{ { 1, 1, 1, 1, 1 } }; // cada resonancia, un poco corrida
    float width = 1;                                // que tan marcadas son
};
struct Cast
{
    std::vector<Singer> singers;
    std::vector<Throat> throats;
};

// Lo que el motor oyo de la voz guia
struct Lead
{
    double sr = 48000;
    int n = 0, hop = 240, P = 52;
    std::vector<float> x;
    ear::Curve curve;
    std::vector<ear::Note> notes;
    ear::KeyGuess key;
    float median = 60; // nota mas o menos central
    float throat = 1;  // largo de la garganta de la voz guia (1 = un hombre medio)
    float alone = 1;   // que tan sola y limpia suena la voz guia: por debajo de 0.93 trae otras voces o mucho efecto
    double mu = 0;
    std::vector<float> lo, hi, hiEnv, env; // la excitacion: graves, aire, y sus volumenes
    std::vector<float> lpc;                // la boca en cada cuadro (P + 1 numeros)
    std::vector<uint8_t> live;             // 1 si en ese cuadro suena algo
    struct Run
    {
        int a, b;                  // cuadros con tono
        std::vector<double> marks; // una marca por ciclo
    };
    std::vector<Run> runs;
    struct Piece
    {
        int a, b;                           // cuadros; entre un tramo y otro hay silencio
        int n0, n1;                         // notas (n1 sin incluir)
        bool before = false, after = false; // si va pegado al anterior o al siguiente (una frase larga que se partio)
    };
    std::vector<Piece> pieces;
    int frames() const { return curve.frames(); }
    int early() const { return (int) std::lround (0.12 * sr / hop) * hop; } // lo que un tramo se adelanta a su primer cuadro
};
std::shared_ptr<const Lead> listen (const float* mono, int n, double sr, std::atomic<float>* progress = nullptr,
                                    const std::atomic<bool>* cancel = nullptr);

Cast cast (const Settings&, const Lead&);
// los sitios de cada uno sin mover a nadie a mano
std::vector<std::pair<float, float>> places (const Settings&, const Cast&);

// semitonos que hay que mover una nota cantada en 'center' para esa parte
float interval (int part, float center, int key, int scale);

struct Stereo
{ std::vector<float> l, r; };
// Lo que canto el coro en un tramo. at = primera muestra (puede empezar antes de la voz guia)
struct Take
{
    int at = 0, length = 0;
    std::array<Stereo, numParts> part; // vacio = nadie en esa parte
    // volumen de cada persona, uno por cuadro desde 'at' (para ver quien canta)
    std::vector<std::vector<float>> level;
};
// each: si no es nulo, recibe la voz sola de cada persona (mono, sin sala) para exportarla
using Each = std::function<void (int singer, int at, const std::vector<float>& mono)>;
Take sing (const Lead&, const Settings&, const Cast&, int piece, int threads, const std::atomic<bool>* cancel = nullptr, const Each* each = nullptr);

// cuanto dura de mas un tramo por los retrasos y los primeros rebotes (muestras)
int spill (double sr);

//==============================================================================
// La sala. Se calcula una vez y se le pasa el coro entero
class Hall
{
public:
    void prepare (double sr, int hall, float width, uint32_t seed = 7);
    bool ready() const { return N > 0; }
    int tail() const { return length; } // muestras que sigue sonando
    // in: coro seco (izq, der) de n muestras. Suma la sala en out, que mide n + tail()
    void run (const float* l, const float* r, int n, float* outL, float* outR, const std::atomic<bool>* cancel = nullptr) const;

private:
    int N = 0, D = 1, block = 0, length = 0, slices = 0;
    std::vector<std::vector<float>> re, im; // espectros de la sala: izq y der por pedazos
};

//==============================================================================
// La mesa: color, pegamento, calor y ancho sobre la suma de las partes. Trabaja en tiempo real.
// Para que las partes exportadas sumen exactamente el coro, todo lo que no es lineal se calcula con la suma y se aplica a cada parte.
struct Tone
{ std::array<float, 8> db{ {} }; };
// color medio de un coro ya cantado
Tone measure (const std::vector<const Take*>&, double sr, const std::array<float, numParts>& gain);
// lo que hay que corregir para acercarlo al color del estilo, sea cual sea el microfono con que se grabo la voz
std::array<float, 8> toneFor (const Style&, const Tone&);
// volumen con el que el coro entra a la mesa: siempre el mismo, grite o susurre la voz guia
float trimFor (const Lead&);

class Desk
{
public:
    void prepare (double sr);
    struct Set
    {
        std::array<float, 8> tone{ {} }; // correccion por octava (dB)
        float bright = 0;                // -1..1
        int mic = 0;
        float glue = 0.3f, heat = 0.2f, width = 1.0f;
    };
    void set (const Set&); // los cambios entran poco a poco, sin chasquidos
    void reset();          // limpia la memoria y salta a lo pedido
    void process (float* l, float* r, int n);
    // la misma cadena sobre varias pistas a la vez: la suma de las salidas es la salida de la suma
    void processStems (std::vector<std::pair<float*, float*>>& stems, int n);

private:
    struct Bq
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2]{};
        void peak (double sr, double hz, double q, double db);
        void shelf (double sr, double hz, double db, bool high);
        void hp (double sr, double hz);
        float run (int c, float x)
        {
            const double y = b0 * x + z[c][0];
            z[c][0] = b1 * x - a1 * y + z[c][1];
            z[c][1] = b2 * x - a2 * y;
            return (float) y;
        }
    };
    static constexpr size_t bands = 13;
    using Bank = std::array<Bq, bands>;
    void eq (float* l, float* r, int n, Bank&);
    void tune (Bank&) const;
    bool slide();
    float gainFor (float l, float r);
    Bank bank;
    std::vector<Bank> stemBanks;
    std::array<float, 14> aim{ {} }, at{ {} }; // color, pegamento, calor y ancho: a donde van y por donde van
    double sr = 48000;
    float env = 0, g = 1;
};
const std::vector<const char*>& micNames();
} // namespace choir
