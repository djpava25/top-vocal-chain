#pragma once
// TOP GENESIS: la IA del plugin. Funciona dentro del plugin, sin internet.
// Lee la descripcion (espanol o ingles, aguanta faltas como "reggeaton" o "regge"), reconoce el genero, el
// instrumento y los adjetivos (oscuro, brillante, triste, espacial, corto...), con intensidad ("muy", "un poco")
// y negacion ("sin reverb", "no tan brillante"), y con eso disena el sonido completo: motor, filtro, envolventes,
// arpegio con el patron del genero, acorde y efectos. "Otra version" cambia la semilla y da una variacion.
#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <algorithm>
#include "GenesisParams.h"
#include "GenesisArp.h"

namespace gen
{
namespace ai
{
enum Genre { gReggaeton = 0, gTrap, gSalsa, gMerengue, gReggae, gDembow, gBachata, gDancehall, gAfro, gDrill, gRnb, gHouse, gLofi, gCumbia, gSynthwave, gPop,
             gAtlanta, gDetroit, gPlugg, gPluggnb, gRage, gPhonk, gMemphis, gJersey, gFunk, gBoomBap, gFutureBass, kNumGenres };
enum Role { rArp = 0, rPluck, rPiano, rEPiano, rOrgan, rBass, rBass808, rPad, rLead, rBell, rStrings, rBrass, rFlute, rGuitar, rMarimba, rAccordion, rChords, rChoir, rFx,
            rCowbell, rVox, rHarp, rSitar, kNumRoles };
enum Mod { mBright = 0, mWarm, mAggro, mSoft, mSad, mHappy, mSpace, mWide, mWet, mEcho, mShort, mLong, mFast, mSlow, mDirty, mRetro, mFuture, mBig, mLow, mHigh, mVibrato, mGlide,
           mTriplet, mR16, mR8, mR32, mR4, mNoArp, mArp, mMinor, mMajor, mDreamy, mHypno, mCrush, kNumMods };

inline const char* genreName (int g)
{
    static const char* n[] { "reguetón", "trap", "salsa", "merengue", "reggae", "dembow", "bachata", "dancehall", "afrobeat", "drill", "R&B", "house", "lo-fi", "cumbia", "synthwave", "pop",
                             "trap de Atlanta", "trap de Detroit", "plugg", "pluggnb", "rage", "phonk", "Memphis", "Jersey club", "funk brasileño", "boom bap", "future bass" };
    return (g >= 0 && g < kNumGenres) ? n[g] : "";
}
inline const char* roleName (int r)
{
    static const char* n[] { "arpegio", "pluck", "piano", "piano eléctrico", "órgano", "bajo", "808", "pad", "lead", "campana", "cuerdas", "metales", "flauta", "guitarra", "marimba", "acordeón", "acordes", "coro", "efecto", "cencerro", "voz cortada", "arpa", "cuerda oriental" };
    return (r >= 0 && r < kNumRoles) ? n[r] : "";
}
inline const char* modName (int m)
{
    static const char* n[] { "brillante", "cálido", "agresivo", "suave", "triste", "alegre", "espacial", "ancho", "con reverb", "con eco", "corto", "largo",
                             "rápido", "lento", "sucio", "retro", "futurista", "grande", "grave", "agudo", "vibrato", "deslizado",
                             "tresillos", "semicorcheas", "corcheas", "fusas", "negras", "sin arpegio", "arpegiado", "menor", "mayor", "soñador", "hipnótico", "lo-fi" };
    return (m >= 0 && m < kNumMods) ? n[m] : "";
}

// ---------------------------------------------------------------------------------------------------------------
// Texto: minusculas, sin acentos, frases de varias palabras unidas
inline std::string normalize (const std::string& in)
{
    std::string s; s.reserve (in.size());
    for (size_t i = 0; i < in.size(); ++i)
    {
        const unsigned char c = (unsigned char) in[i];
        if (c == 0xC3 && i + 1 < in.size())
        {
            const unsigned char d = (unsigned char) in[++i];
            switch (d)
            {
                case 0xA1: case 0x81: case 0xA0: case 0x80: case 0xA4: case 0x84: case 0xA2: case 0x82: s += 'a'; break;
                case 0xA9: case 0x89: case 0xA8: case 0x88: case 0xAB: case 0x8B: case 0xAA: case 0x8A: s += 'e'; break;
                case 0xAD: case 0x8D: case 0xAC: case 0x8C: case 0xAF: case 0x8F: case 0xAE: case 0x8E: s += 'i'; break;
                case 0xB3: case 0x93: case 0xB2: case 0x92: case 0xB6: case 0x96: case 0xB4: case 0x94: s += 'o'; break;
                case 0xBA: case 0x9A: case 0xB9: case 0x99: case 0xBC: case 0x9C: case 0xBB: case 0x9B: s += 'u'; break;
                case 0xB1: case 0x91: s += 'n'; break;
                case 0xA7: case 0x87: s += 'c'; break;
                default: s += ' '; break;
            }
            continue;
        }
        if (c >= 0x80) { s += ' '; continue; }
        if (c == '&') { s += " and "; continue; }
        if (std::isalnum (c)) s += (char) std::tolower (c);
        else if (c == '/') s += '/';
        else s += ' ';
    }
    s = " " + s + " ";
    // frases de varias palabras -> una sola palabra
    static const std::vector<std::pair<std::string, std::string>> phrases {
        { " lo fi ", " lofi " }, { " r and b ", " rnb " }, { " r y b ", " rnb " }, { " rhythm and blues ", " rnb " }, { " neo soul ", " rnb " },
        { " old school ", " retro " }, { " de los 80 ", " ochentero " }, { " de los 80s ", " ochentero " }, { " los 80 ", " ochentero " },
        { " 80s ", " ochentero " }, { " anos 80 ", " ochentero " }, { " piano electrico ", " rhodes " }, { " electric piano ", " rhodes " },
        { " son cubano ", " salsa " }, { " son montuno ", " salsa " }, { " ocho cero ocho ", " 808 " }, { " sin arpegio ", " noarp " },
        { " sin arpegios ", " noarp " }, { " sin arp ", " noarp " }, { " no arp ", " noarp " }, { " un poco ", " poco " }, { " un poquito ", " poco " },
        { " hip hop ", " hiphop " }, { " boom bap ", " boombap " }, { " future bass ", " futurebass " },
        { " plugg n b ", " pluggnb " }, { " plug n b ", " pluggnb " }, { " plugg and b ", " pluggnb " }, { " plug and b ", " pluggnb " }, { " plugg rnb ", " pluggnb " },
        { " jersey club ", " jersey " }, { " baile funk ", " funk " }, { " funk brasileno ", " funk " }, { " funk carioca ", " funk " },
        { " vocal chop ", " chop " }, { " vocal chops ", " chop " }, { " voz cortada ", " chop " }, { " voces cortadas ", " chop " }, { " voz picada ", " chop " },
        { " 8 bit ", " 8bit " }, { " 8 bits ", " 8bit " }, { " bit crush ", " bitcrush " }, { " new york ", " ny " }, { " nueva york ", " ny " }, { " afro beat ", " afrobeat " }, { " afro beats ", " afrobeat " },
        { " no tan ", " menos " }, { " nada de ", " sin " }, { " tipo campana ", " campana " }, { " de 16 ", " semicorcheas " },
        { " 1/16 ", " semicorcheas " }, { " 1/8 ", " corcheas " }, { " 1/32 ", " fusas " }, { " 1/4 ", " negras " },
        { " merengue de calle ", " merengue " }, { " merengue tipico ", " merengue acordeon " }, { " perico ripiao ", " merengue acordeon " },
        { " sintetizador de bajo ", " bajo " }, { " synth bass ", " bajo " }, { " de otra galaxia ", " espacial " }, { " del espacio ", " espacial " },
        { " trap latino ", " trap " }, { " sin efectos ", " seco " }, { " bien ", " muy " }, { " super ", " muy " }, { " tremendo ", " muy " },
    };
    bool again = true;
    while (again)
    {
        again = false;
        for (auto& ph : phrases)
        {
            const size_t at = s.find (ph.first);
            if (at != std::string::npos) { s.replace (at, ph.first.size(), ph.second); again = true; }
        }
    }
    return s;
}
inline std::vector<std::string> tokens (const std::string& norm)
{
    std::vector<std::string> out; std::string cur;
    for (char c : norm) { if (c == ' ') { if (! cur.empty()) out.push_back (cur); cur.clear(); } else cur += c; }
    if (! cur.empty()) out.push_back (cur);
    return out;
}
// distancia de edicion con trasposicion (Damerau): "reggeaton" -> "reggaeton" = 1
inline int editDistance (const std::string& a, const std::string& b)
{
    const int n = (int) a.size(), m = (int) b.size();
    std::vector<std::vector<int>> d ((size_t) n + 1, std::vector<int> ((size_t) m + 1));
    for (int i = 0; i <= n; ++i) d[(size_t) i][0] = i;
    for (int j = 0; j <= m; ++j) d[0][(size_t) j] = j;
    for (int i = 1; i <= n; ++i)
        for (int j = 1; j <= m; ++j)
        {
            const int cost = a[(size_t) i - 1] == b[(size_t) j - 1] ? 0 : 1;
            int v = std::min ({ d[(size_t) i - 1][(size_t) j] + 1, d[(size_t) i][(size_t) j - 1] + 1, d[(size_t) i - 1][(size_t) j - 1] + cost });
            if (i > 1 && j > 1 && a[(size_t) i - 1] == b[(size_t) j - 2] && a[(size_t) i - 2] == b[(size_t) j - 1]) v = std::min (v, d[(size_t) i - 2][(size_t) j - 2] + 1);
            d[(size_t) i][(size_t) j] = v;
        }
    return d[(size_t) n][(size_t) m];
}

// ---------------------------------------------------------------------------------------------------------------
// Vocabulario
enum Kind { kGenre, kRole, kMod, kIntens, kNeg };
struct Word { const char* w; Kind kind; int id; float weight; };
inline const std::vector<Word>& lexicon()
{
    static const std::vector<Word> L {
        // generos
        { "reggaeton", kGenre, gReggaeton, 1 }, { "regueton", kGenre, gReggaeton, 1 }, { "reggeaton", kGenre, gReggaeton, 1 }, { "regeton", kGenre, gReggaeton, 1 },
        { "reguetonero", kGenre, gReggaeton, 1 }, { "perreo", kGenre, gReggaeton, 1 }, { "urbano", kGenre, gReggaeton, 0.6f }, { "reggaetonero", kGenre, gReggaeton, 1 },
        { "trap", kGenre, gTrap, 1 }, { "trapero", kGenre, gTrap, 1 }, { "trapeo", kGenre, gTrap, 1 },
        { "salsa", kGenre, gSalsa, 1 }, { "salsero", kGenre, gSalsa, 1 }, { "salsera", kGenre, gSalsa, 1 }, { "timba", kGenre, gSalsa, 1 }, { "montuno", kGenre, gSalsa, 1 },
        { "guajeo", kGenre, gSalsa, 0.8f }, { "mambo", kGenre, gMerengue, 0.7f },
        { "merengue", kGenre, gMerengue, 1 }, { "merenguero", kGenre, gMerengue, 1 }, { "apambichao", kGenre, gMerengue, 1 }, { "jaleo", kGenre, gMerengue, 0.7f },
        { "reggae", kGenre, gReggae, 1 }, { "regge", kGenre, gReggae, 1 }, { "rege", kGenre, gReggae, 1 }, { "regae", kGenre, gReggae, 1 }, { "roots", kGenre, gReggae, 0.8f },
        { "dub", kGenre, gReggae, 0.9f }, { "ska", kGenre, gReggae, 0.7f }, { "skank", kGenre, gReggae, 1 },
        { "dembow", kGenre, gDembow, 1 }, { "dembo", kGenre, gDembow, 1 }, { "dembou", kGenre, gDembow, 1 },
        { "bachata", kGenre, gBachata, 1 }, { "bachatero", kGenre, gBachata, 1 }, { "bachatera", kGenre, gBachata, 1 },
        { "dancehall", kGenre, gDancehall, 1 }, { "afro", kGenre, gAfro, 1 }, { "afrobeat", kGenre, gAfro, 1 }, { "afrobeats", kGenre, gAfro, 1 }, { "amapiano", kGenre, gAfro, 1 },
        { "drill", kGenre, gDrill, 1 }, { "rnb", kGenre, gRnb, 1 }, { "soul", kGenre, gRnb, 0.8f }, { "neosoul", kGenre, gRnb, 1 },
        { "house", kGenre, gHouse, 1 }, { "edm", kGenre, gHouse, 1 }, { "techno", kGenre, gHouse, 0.8f }, { "electronica", kGenre, gHouse, 0.7f }, { "dance", kGenre, gHouse, 0.6f },
        { "lofi", kGenre, gLofi, 1 }, { "chill", kGenre, gLofi, 0.7f }, { "chillhop", kGenre, gLofi, 1 }, { "hiphop", kGenre, gBoomBap, 0.9f },
        { "cumbia", kGenre, gCumbia, 1 }, { "vallenato", kGenre, gCumbia, 0.9f },
        { "synthwave", kGenre, gSynthwave, 1 }, { "retrowave", kGenre, gSynthwave, 1 }, { "ochentero", kGenre, gSynthwave, 0.8f }, { "ochentera", kGenre, gSynthwave, 0.8f },
        { "pop", kGenre, gPop, 1 }, { "balada", kGenre, gPop, 0.7f },
        { "atlanta", kGenre, gAtlanta, 1.3f }, { "atl", kGenre, gAtlanta, 1.3f }, { "georgia", kGenre, gAtlanta, 1.0f },
        { "detroit", kGenre, gDetroit, 1.3f }, { "flint", kGenre, gDetroit, 1.2f }, { "michigan", kGenre, gDetroit, 1.1f },
        { "plugg", kGenre, gPlugg, 1.3f }, { "plug", kGenre, gPlugg, 1.2f }, { "pluggnb", kGenre, gPluggnb, 1.5f }, { "plugnb", kGenre, gPluggnb, 1.5f },
        { "rage", kGenre, gRage, 1.3f }, { "opium", kGenre, gRage, 1.2f }, { "hyperpop", kGenre, gRage, 1.0f },
        { "phonk", kGenre, gPhonk, 1.3f }, { "fonk", kGenre, gPhonk, 1.3f }, { "drift", kGenre, gPhonk, 1.1f },
        { "memphis", kGenre, gMemphis, 1.3f },
        { "jersey", kGenre, gJersey, 1.3f }, { "jerk", kGenre, gJersey, 1.0f },
        { "funk", kGenre, gFunk, 1.1f }, { "brasileno", kGenre, gFunk, 1.0f }, { "brasil", kGenre, gFunk, 0.9f }, { "carioca", kGenre, gFunk, 1.0f }, { "tamborzao", kGenre, gFunk, 1.2f },
        { "boombap", kGenre, gBoomBap, 1.3f }, { "rap", kGenre, gBoomBap, 0.6f }, { "noventero", kGenre, gBoomBap, 0.8f },
        { "futurebass", kGenre, gFutureBass, 1.3f },
        { "chicago", kGenre, gDrill, 1.1f }, { "uk", kGenre, gDrill, 0.8f }, { "ny", kGenre, gDrill, 0.8f }, { "brooklyn", kGenre, gDrill, 1.0f }, { "bronx", kGenre, gDrill, 1.0f },
        // instrumentos / papel
        { "arpegio", kRole, rArp, 0.6f }, { "arpegios", kRole, rArp, 0.6f }, { "arpeggio", kRole, rArp, 0.6f }, { "arp", kRole, rArp, 0.6f }, { "secuencia", kRole, rArp, 0.5f },
        { "arpegiado", kRole, rArp, 0.6f }, { "arpegiador", kRole, rArp, 0.6f },
        { "pluck", kRole, rPluck, 1 }, { "plucks", kRole, rPluck, 1 }, { "punteado", kRole, rPluck, 0.9f }, { "pulsado", kRole, rPluck, 0.9f },
        { "piano", kRole, rPiano, 1 }, { "pianito", kRole, rPiano, 1 }, { "pianos", kRole, rPiano, 1 },
        { "rhodes", kRole, rEPiano, 1.1f }, { "wurlitzer", kRole, rEPiano, 1.1f }, { "wurli", kRole, rEPiano, 1.1f }, { "keys", kRole, rEPiano, 0.9f }, { "teclado", kRole, rEPiano, 0.6f },
        { "organo", kRole, rOrgan, 1 }, { "organ", kRole, rOrgan, 1 }, { "hammond", kRole, rOrgan, 1.1f },
        { "bajo", kRole, rBass, 1 }, { "bass", kRole, rBass, 1 }, { "bajos", kRole, rBass, 1 }, { "bajeo", kRole, rBass, 1 }, { "reese", kRole, rBass, 1 },
        { "808", kRole, rBass808, 1.3f }, { "808s", kRole, rBass808, 1.3f },
        { "pad", kRole, rPad, 1 }, { "pads", kRole, rPad, 1 }, { "colchon", kRole, rPad, 1 }, { "atmosfera", kRole, rPad, 0.9f }, { "textura", kRole, rPad, 0.8f }, { "fondo", kRole, rPad, 0.6f },
        { "lead", kRole, rLead, 1 }, { "melodia", kRole, rLead, 0.7f }, { "solista", kRole, rLead, 0.9f }, { "sierra", kRole, rLead, 0.5f }, { "supersaw", kRole, rLead, 1 },
        { "campana", kRole, rBell, 1 }, { "campanas", kRole, rBell, 1 }, { "campanita", kRole, rBell, 1 }, { "bell", kRole, rBell, 1 }, { "bells", kRole, rBell, 1 },
        { "celesta", kRole, rBell, 1 }, { "glockenspiel", kRole, rBell, 1 }, { "cajita", kRole, rBell, 0.9f },
        { "cuerdas", kRole, rStrings, 1 }, { "strings", kRole, rStrings, 1 }, { "violin", kRole, rStrings, 1 }, { "violines", kRole, rStrings, 1 }, { "orquesta", kRole, rStrings, 0.8f },
        { "metales", kRole, rBrass, 1 }, { "trompeta", kRole, rBrass, 1 }, { "trompetas", kRole, rBrass, 1 }, { "brass", kRole, rBrass, 1 }, { "saxo", kRole, rBrass, 0.9f },
        { "trombon", kRole, rBrass, 1 }, { "horns", kRole, rBrass, 1 },
        { "flauta", kRole, rFlute, 1 }, { "flute", kRole, rFlute, 1 }, { "silbido", kRole, rFlute, 0.8f },
        { "guitarra", kRole, rGuitar, 1 }, { "guitar", kRole, rGuitar, 1 }, { "requinto", kRole, rGuitar, 1.1f }, { "cuatro", kRole, rGuitar, 0.8f }, { "tres", kRole, rGuitar, 0.5f },
        { "marimba", kRole, rMarimba, 1 }, { "xilofono", kRole, rMarimba, 1 }, { "vibrafono", kRole, rMarimba, 1 }, { "kalimba", kRole, rMarimba, 1 }, { "mallet", kRole, rMarimba, 1 },
        { "acordeon", kRole, rAccordion, 1 }, { "accordion", kRole, rAccordion, 1 }, { "melodica", kRole, rAccordion, 0.8f },
        { "acordes", kRole, rChords, 0.8f }, { "chords", kRole, rChords, 0.8f }, { "stab", kRole, rChords, 1 }, { "stabs", kRole, rChords, 1 },
        // adjetivos
        { "brillante", kMod, mBright, 1 }, { "brilloso", kMod, mBright, 1 }, { "claro", kMod, mBright, 0.7f }, { "bright", kMod, mBright, 1 }, { "cristalino", kMod, mBright, 1 },
        { "oscuro", kMod, mBright, -1 }, { "oscura", kMod, mBright, -1 }, { "dark", kMod, mBright, -1 }, { "sombrio", kMod, mBright, -1 }, { "tenebroso", kMod, mBright, -1.2f },
        { "misterioso", kMod, mBright, -0.7f }, { "opaco", kMod, mBright, -0.8f }, { "apagado", kMod, mBright, -0.8f },
        { "calido", kMod, mWarm, 1 }, { "calida", kMod, mWarm, 1 }, { "warm", kMod, mWarm, 1 }, { "redondo", kMod, mWarm, 0.8f }, { "gordo", kMod, mWarm, 0.6f }, { "grueso", kMod, mWarm, 0.6f },
        { "agresivo", kMod, mAggro, 1 }, { "agresiva", kMod, mAggro, 1 }, { "fuerte", kMod, mAggro, 0.7f }, { "duro", kMod, mAggro, 0.8f }, { "potente", kMod, mAggro, 0.8f },
        { "pesado", kMod, mAggro, 0.8f }, { "heavy", kMod, mAggro, 0.8f }, { "rudo", kMod, mAggro, 0.8f }, { "malandro", kMod, mAggro, 0.8f }, { "callejero", kMod, mAggro, 0.6f },
        { "suave", kMod, mSoft, 1 }, { "delicado", kMod, mSoft, 1 }, { "dulce", kMod, mSoft, 0.9f }, { "soft", kMod, mSoft, 1 }, { "tranquilo", kMod, mSoft, 0.8f }, { "relajado", kMod, mSoft, 0.8f },
        { "triste", kMod, mSad, 1 }, { "melancolico", kMod, mSad, 1 }, { "sad", kMod, mSad, 1 }, { "nostalgico", kMod, mSad, 0.9f }, { "emotivo", kMod, mSad, 0.8f },
        { "sentimental", kMod, mSad, 0.9f }, { "romantico", kMod, mSad, 0.6f }, { "despecho", kMod, mSad, 1 }, { "dolido", kMod, mSad, 0.9f },
        { "alegre", kMod, mHappy, 1 }, { "feliz", kMod, mHappy, 1 }, { "happy", kMod, mHappy, 1 }, { "bailable", kMod, mHappy, 0.7f }, { "fiestero", kMod, mHappy, 0.8f },
        { "tropical", kMod, mHappy, 0.8f }, { "veraniego", kMod, mHappy, 0.8f }, { "playero", kMod, mHappy, 0.8f },
        { "espacial", kMod, mSpace, 1 }, { "galactico", kMod, mSpace, 1 }, { "cosmico", kMod, mSpace, 1 }, { "etereo", kMod, mSpace, 1 }, { "atmosferico", kMod, mSpace, 0.9f },
        { "space", kMod, mSpace, 1 }, { "sonador", kMod, mDreamy, 1 }, { "dreamy", kMod, mDreamy, 1 }, { "nube", kMod, mDreamy, 0.8f }, { "angelical", kMod, mDreamy, 0.9f },
        { "ancho", kMod, mWide, 1 }, { "amplio", kMod, mWide, 1 }, { "wide", kMod, mWide, 1 }, { "estereo", kMod, mWide, 0.8f }, { "abierto", kMod, mWide, 0.7f },
        { "seco", kMod, mWet, -1 }, { "dry", kMod, mWet, -1 }, { "humedo", kMod, mWet, 1 }, { "reverb", kMod, mWet, 1 }, { "reverberacion", kMod, mWet, 1 }, { "sala", kMod, mWet, 0.6f },
        { "eco", kMod, mEcho, 1 }, { "delay", kMod, mEcho, 1 }, { "echo", kMod, mEcho, 1 }, { "repeticiones", kMod, mEcho, 0.8f },
        { "corto", kMod, mShort, 1 }, { "corta", kMod, mShort, 1 }, { "cortito", kMod, mShort, 1 }, { "staccato", kMod, mShort, 1 }, { "picado", kMod, mShort, 1 }, { "short", kMod, mShort, 1 },
        { "largo", kMod, mLong, 1 }, { "larga", kMod, mLong, 1 }, { "sostenido", kMod, mLong, 1 }, { "legato", kMod, mLong, 1 }, { "long", kMod, mLong, 1 }, { "ligado", kMod, mLong, 1 },
        { "rapido", kMod, mFast, 1 }, { "rapida", kMod, mFast, 1 }, { "fast", kMod, mFast, 1 }, { "acelerado", kMod, mFast, 1 }, { "rapidito", kMod, mFast, 1 },
        { "lento", kMod, mSlow, 1 }, { "lenta", kMod, mSlow, 1 }, { "slow", kMod, mSlow, 1 }, { "despacio", kMod, mSlow, 1 }, { "calmado", kMod, mSlow, 0.6f },
        { "sucio", kMod, mDirty, 1 }, { "sucia", kMod, mDirty, 1 }, { "distorsionado", kMod, mDirty, 1.2f }, { "saturado", kMod, mDirty, 1 }, { "dirty", kMod, mDirty, 1 },
        { "crunch", kMod, mDirty, 1 }, { "rasposo", kMod, mDirty, 0.9f }, { "distorsion", kMod, mDirty, 1.2f },
        { "limpio", kMod, mDirty, -1 }, { "limpia", kMod, mDirty, -1 }, { "clean", kMod, mDirty, -1 }, { "puro", kMod, mDirty, -0.8f },
        { "retro", kMod, mRetro, 1 }, { "vintage", kMod, mRetro, 1 }, { "viejo", kMod, mRetro, 0.8f }, { "clasico", kMod, mRetro, 0.6f }, { "analogico", kMod, mRetro, 0.7f },
        { "noventoso", kMod, mRetro, 0.8f }, { "antiguo", kMod, mRetro, 0.8f },
        { "futurista", kMod, mFuture, 1 }, { "moderno", kMod, mFuture, 0.7f }, { "digital", kMod, mFuture, 0.8f }, { "robotico", kMod, mFuture, 0.9f },
        { "epico", kMod, mBig, 1 }, { "grande", kMod, mBig, 0.8f }, { "enorme", kMod, mBig, 1 }, { "gigante", kMod, mBig, 1 }, { "big", kMod, mBig, 1 }, { "masivo", kMod, mBig, 1 },
        { "grave", kMod, mLow, 1 }, { "profundo", kMod, mLow, 1 }, { "deep", kMod, mLow, 1 }, { "bajito", kMod, mLow, 0.6f },
        { "agudo", kMod, mHigh, 1 }, { "aguda", kMod, mHigh, 1 }, { "alto", kMod, mHigh, 0.5f }, { "fino", kMod, mHigh, 0.6f }, { "finito", kMod, mHigh, 0.6f },
        { "vibrato", kMod, mVibrato, 1 }, { "ondulante", kMod, mVibrato, 0.8f }, { "tembloroso", kMod, mVibrato, 0.8f },
        { "glide", kMod, mGlide, 1 }, { "deslizado", kMod, mGlide, 1 }, { "slide", kMod, mGlide, 1 }, { "slides", kMod, mGlide, 1 }, { "portamento", kMod, mGlide, 1 }, { "deslizante", kMod, mGlide, 1 },
        { "tresillo", kMod, mTriplet, 1 }, { "tresillos", kMod, mTriplet, 1 }, { "triplet", kMod, mTriplet, 1 }, { "triplets", kMod, mTriplet, 1 },
        { "semicorcheas", kMod, mR16, 1 }, { "corcheas", kMod, mR8, 1 }, { "fusas", kMod, mR32, 1 }, { "negras", kMod, mR4, 1 },
        { "noarp", kMod, mNoArp, 1 }, { "menor", kMod, mMinor, 1 }, { "minor", kMod, mMinor, 1 }, { "mayor", kMod, mMajor, 1 }, { "major", kMod, mMajor, 1 },
        { "hipnotico", kMod, mHypno, 1 }, { "repetitivo", kMod, mHypno, 0.8f }, { "loop", kMod, mHypno, 0.6f },
        { "coro", kRole, rChoir, 1 }, { "coros", kRole, rChoir, 1 }, { "voces", kRole, rChoir, 1 }, { "vocal", kRole, rChoir, 0.9f }, { "choir", kRole, rChoir, 1 },
        { "aah", kRole, rChoir, 1 }, { "ooh", kRole, rChoir, 1 }, { "coral", kRole, rChoir, 1 },
        { "cencerro", kRole, rCowbell, 1.2f }, { "cencerros", kRole, rCowbell, 1.2f }, { "cowbell", kRole, rCowbell, 1.2f }, { "cowbells", kRole, rCowbell, 1.2f },
        { "agogo", kRole, rCowbell, 1.0f },
        { "chop", kRole, rVox, 1.3f }, { "chops", kRole, rVox, 1.3f }, { "vox", kRole, rVox, 1.1f }, { "voz", kRole, rVox, 1.0f }, { "voice", kRole, rVox, 1.0f },
        { "arpa", kRole, rHarp, 1 }, { "arpas", kRole, rHarp, 1 }, { "harp", kRole, rHarp, 1 }, { "lira", kRole, rHarp, 0.9f },
        { "sitar", kRole, rSitar, 1.1f }, { "koto", kRole, rSitar, 1.1f }, { "shamisen", kRole, rSitar, 1.1f }, { "guzheng", kRole, rSitar, 1.1f },
        { "oriental", kRole, rSitar, 1.0f }, { "asiatico", kRole, rSitar, 0.9f }, { "japones", kRole, rSitar, 0.8f }, { "arabe", kRole, rSitar, 0.9f },
        { "apito", kRole, rFlute, 1.1f }, { "pito", kRole, rFlute, 0.8f },
        { "crush", kMod, mCrush, 1 }, { "bitcrush", kMod, mCrush, 1.2f }, { "bitcrusher", kMod, mCrush, 1.2f }, { "8bit", kMod, mCrush, 1.3f },
        { "chiptune", kMod, mCrush, 1.3f }, { "videojuego", kMod, mCrush, 1.0f }, { "videojuegos", kMod, mCrush, 1.0f }, { "pixel", kMod, mCrush, 1.0f },
        { "granulado", kMod, mCrush, 1.0f }, { "grano", kMod, mCrush, 0.8f }, { "crujiente", kMod, mCrush, 0.8f }, { "casete", kMod, mCrush, 0.6f },
        { "epica", kMod, mBig, 1 }, { "epicas", kMod, mBig, 1 }, { "epicos", kMod, mBig, 1 }, { "cinematografico", kMod, mBig, 1 }, { "cine", kMod, mBig, 0.7f },
        { "frio", kMod, mBright, -0.5f }, { "fria", kMod, mBright, -0.5f }, { "helado", kMod, mBright, -0.6f },
        { "terror", kMod, mBright, -1.2f }, { "horror", kMod, mBright, -1.2f }, { "siniestro", kMod, mBright, -1.1f }, { "tetrico", kMod, mBright, -1.1f },
        { "diabolico", kMod, mBright, -1.2f }, { "maldito", kMod, mBright, -1.0f },
        { "euforico", kMod, mBright, 0.8f }, { "euforia", kMod, mBright, 0.8f },
        { "juguete", kMod, mHappy, 0.7f }, { "juguetona", kMod, mHappy, 0.7f }, { "infantil", kMod, mHappy, 0.7f },
        { "rebote", kMod, mShort, 0.6f }, { "rebotante", kMod, mShort, 0.6f }, { "bouncy", kMod, mShort, 0.6f }, { "saltarin", kMod, mShort, 0.6f },
        { "sexy", kMod, mWarm, 1.0f }, { "sensual", kMod, mWarm, 1.0f },
        { "clipeado", kMod, mDirty, 1.5f }, { "reventado", kMod, mDirty, 1.5f }, { "quemado", kMod, mDirty, 1.3f },
        { "efecto", kRole, rFx, 1 }, { "efectos", kRole, rFx, 1 }, { "fx", kRole, rFx, 1 }, { "riser", kRole, rFx, 1 }, { "subida", kRole, rFx, 1 },
        { "barrido", kRole, rFx, 1 }, { "sweep", kRole, rFx, 1 }, { "transicion", kRole, rFx, 1 }, { "sirena", kRole, rFx, 1 },
        // intensidad y negacion
        { "muy", kIntens, 0, 1.6f }, { "mas", kIntens, 0, 1.4f }, { "extra", kIntens, 0, 1.6f }, { "demasiado", kIntens, 0, 1.8f }, { "bastante", kIntens, 0, 1.4f },
        { "poco", kIntens, 0, 0.5f }, { "algo", kIntens, 0, 0.6f }, { "ligeramente", kIntens, 0, 0.5f }, { "medio", kIntens, 0, 0.6f }, { "levemente", kIntens, 0, 0.5f },
        { "menos", kIntens, 0, -0.6f }, { "sin", kNeg, 0, -1 }, { "no", kNeg, 0, -1 }, { "nada", kNeg, 0, -1 },
    };
    return L;
}

// ---------------------------------------------------------------------------------------------------------------
struct Parsed
{
    float genre[kNumGenres] {}; int genreFirst[kNumGenres] {};
    float role[kNumRoles] {}; int roleFirst[kNumRoles] {};
    float mod[kNumMods] {};
    bool wantArp = false;
    std::vector<std::string> unknown, fixed;      // palabras que no entendi / que corregi ("regge" -> "reggae")
    int understood = 0;
};

inline Parsed parse (const std::string& text)
{
    Parsed P;
    for (int i = 0; i < kNumGenres; ++i) P.genreFirst[i] = 1 << 20;
    for (int i = 0; i < kNumRoles; ++i) P.roleFirst[i] = 1 << 20;
    static const char* stop[] { "un", "una", "unos", "unas", "para", "de", "del", "la", "el", "los", "las", "con", "que", "y", "en", "me", "mi", "quiero", "haz", "hazme",
        "crea", "creame", "dame", "sonido", "sonidos", "tipo", "estilo", "como", "lo", "le", "a", "al", "o", "u", "e", "por", "favor", "pero", "tambien", "se", "es", "sea",
        "suene", "suena", "the", "a", "for", "with", "and", "of", "sound", "style", "like", "i", "want", "make", "uno", "unas", "esto", "este", "esta", "ese", "esa", "tenga",
        "y", "ya", "vibe", "vibra", "onda", "ritmo", "beat", "tema", "cancion", "musica", "bpm", "tono" };
    auto isStop = [] (const std::string& t) { for (auto* s : stop) if (t == s) return true; return false; };
    const auto toks = tokens (normalize (text));
    float pendingIntens = 1.0f; bool pendingNeg = false; int pendingAge = 0;
    for (int ti = 0; ti < (int) toks.size(); ++ti)
    {
        const std::string& t = toks[(size_t) ti];
        bool isNumber = ! t.empty() && std::all_of (t.begin(), t.end(), [] (char c) { return std::isdigit ((unsigned char) c); });
        if (isNumber && t != "808") continue;                       // numeros (bpm) se ignoran: manda el tempo de FL
        if (isStop (t)) continue;
        // buscar palabra exacta; si no, la mas parecida (para faltas de ortografia)
        const Word* hit = nullptr;
        for (auto& w : lexicon()) if (t == w.w) { hit = &w; break; }
        if (! hit && t.size() >= 5)
        {
            int best = 99;
            for (auto& w : lexicon())
            {
                const std::string ws (w.w);
                if (ws.size() < 4 || ws[0] != t[0]) continue;
                const int allow = t.size() >= 8 ? 2 : 1;
                const int d = editDistance (t, ws);
                if (d <= allow && d < best) { best = d; hit = &w; }
            }
            if (hit) P.fixed.push_back (t + " → " + hit->w);
        }
        if (! hit) { if (t.size() > 2) P.unknown.push_back (t); continue; }
        if (hit->kind == kIntens) { pendingIntens *= hit->weight; pendingAge = 2; continue; }
        if (hit->kind == kNeg) { pendingNeg = true; pendingAge = 2; continue; }
        ++P.understood;
        float k = pendingIntens * (pendingNeg ? -1.0f : 1.0f);
        switch (hit->kind)
        {
            case kGenre: P.genre[hit->id] += hit->weight; P.genreFirst[hit->id] = std::min (P.genreFirst[hit->id], ti); break;
            case kRole:
                if (pendingNeg) { if (hit->id == rArp) P.mod[mNoArp] += 1; break; }
                P.role[hit->id] += hit->weight; P.roleFirst[hit->id] = std::min (P.roleFirst[hit->id], ti);
                if (hit->id == rArp) P.wantArp = true;
                break;
            case kMod:
                if (hit->id == mWet && pendingNeg) { P.mod[mWet] -= 1.0f; P.mod[mEcho] -= 0.5f; break; }
                P.mod[hit->id] += hit->weight * k;
                if (hit->id == mArp) P.wantArp = true;
                break;
            default: break;
        }
        pendingIntens = 1.0f; pendingNeg = false; pendingAge = 0;
    }
    (void) pendingAge;
    return P;
}

// ---------------------------------------------------------------------------------------------------------------
// El sonido que sale: todos los parametros por nombre
struct Patch
{
    std::map<std::string, float> v;
    Patch() { for (auto& d : params()) v[d.id] = d.def; }
    void set (const std::string& id, float x)
    {
        if (auto* d = findParam (id)) { x = std::max (d->lo, std::min (d->hi, x)); if (d->step >= 1) x = std::round (x); v[id] = x; }
    }
    float get (const std::string& id) const { auto it = v.find (id); return it == v.end() ? 0.0f : it->second; }
    void mul (const std::string& id, float k) { set (id, get (id) * k); }
    void add (const std::string& id, float k) { set (id, get (id) + k); }
};

struct Result
{
    Patch patch;
    int genre = -1, role = -1;
    std::vector<int> mods;
    std::string understood, made, tip;      // textos para la pantalla (UTF-8)
    bool gotSomething = false;
};

inline void baseRole (Patch& p, int role)
{
    switch (role)
    {
        case rArp:
            p.set ("engine", kAnalog); p.set ("wave1", kSaw); p.set ("wave2", kSquare); p.set ("semi2", 12); p.set ("mix2", 0.35f);
            p.set ("unison", 3); p.set ("detune", 0.22f); p.set ("cutoff", 2200); p.set ("reso", 0.22f); p.set ("fenv", 0.45f);
            p.set ("fA", 0.001f); p.set ("fD", 0.22f); p.set ("fS", 0.15f); p.set ("aA", 0.001f); p.set ("aD", 0.32f); p.set ("aS", 0.25f); p.set ("aR", 0.18f);
            p.set ("arpOn", 1); p.set ("arpGate", 0.55f); p.set ("width", 0.65f); p.set ("delay", 0.18f); p.set ("reverb", 0.2f);
            break;
        case rPluck:
            p.set ("engine", kAnalog); p.set ("wave1", kSaw); p.set ("wave2", kSaw); p.set ("semi2", 0); p.set ("mix2", 0.5f); p.set ("unison", 3); p.set ("detune", 0.2f);
            p.set ("cutoff", 900); p.set ("reso", 0.18f); p.set ("fenv", 0.62f); p.set ("fA", 0.0005f); p.set ("fD", 0.16f); p.set ("fS", 0.0f); p.set ("fR", 0.15f);
            p.set ("aA", 0.0008f); p.set ("aD", 0.38f); p.set ("aS", 0.0f); p.set ("aR", 0.22f); p.set ("arpOn", 1); p.set ("arpGate", 0.5f);
            p.set ("reverb", 0.22f); p.set ("delay", 0.15f); p.set ("width", 0.65f);
            break;
        case rPiano:
            p.set ("engine", kPiano); p.set ("timbre", 0.55f); p.set ("body", 0.5f); p.set ("cutoff", 18000); p.set ("reso", 0.0f); p.set ("fenv", 0.0f); p.set ("fkey", 0.0f);
            p.set ("aA", 0.0005f); p.set ("aD", 3.0f); p.set ("aS", 1.0f); p.set ("aR", 0.25f); p.set ("velSens", 0.75f); p.set ("reverb", 0.16f); p.set ("revSize", 0.35f);
            p.set ("width", 0.55f); p.set ("arpGate", 0.8f);
            break;
        case rEPiano:
            p.set ("engine", kFM); p.set ("fmRatio", 1); p.set ("timbre", 0.33f); p.set ("body", 0.55f); p.set ("cutoff", 9000); p.set ("fenv", 0.0f);
            p.set ("fA", 0.001f); p.set ("fD", 1.2f); p.set ("fS", 0.2f); p.set ("aA", 0.001f); p.set ("aD", 2.2f); p.set ("aS", 0.35f); p.set ("aR", 0.35f);
            p.set ("chorus", 0.35f); p.set ("lfoDest", kToAmp); p.set ("lfoRate", 4.5f); p.set ("lfoDepth", 0.12f); p.set ("reverb", 0.2f); p.set ("velSens", 0.7f);
            break;
        case rOrgan:
            p.set ("engine", kAnalog); p.set ("wave1", kSine); p.set ("wave2", kSine); p.set ("semi2", 12); p.set ("mix2", 0.75f); p.set ("sub", 0.45f); p.set ("unison", 1);
            p.set ("cutoff", 7000); p.set ("fenv", 0.0f); p.set ("aA", 0.004f); p.set ("aD", 0.2f); p.set ("aS", 1.0f); p.set ("aR", 0.05f); p.set ("drive", 0.22f);
            p.set ("chorus", 0.45f); p.set ("velSens", 0.15f); p.set ("noise", 0.02f);
            break;
        case rBass:
            p.set ("engine", kAnalog); p.set ("wave1", kSaw); p.set ("wave2", kSquare); p.set ("semi2", -12); p.set ("mix2", 0.4f); p.set ("sub", 0.6f); p.set ("unison", 1);
            p.set ("cutoff", 420); p.set ("reso", 0.22f); p.set ("fenv", 0.35f); p.set ("fD", 0.25f); p.set ("fS", 0.1f); p.set ("fkey", 0.3f);
            p.set ("aA", 0.002f); p.set ("aD", 0.4f); p.set ("aS", 0.75f); p.set ("aR", 0.08f); p.set ("mono", 1); p.set ("glide", 0.03f); p.set ("octave", -1);
            p.set ("reverb", 0.0f); p.set ("width", 0.2f); p.set ("drive", 0.15f);
            break;
        case rBass808:
            p.set ("engine", kAnalog); p.set ("wave1", kSine); p.set ("wave2", kTri); p.set ("mix2", 0.15f); p.set ("unison", 1); p.set ("sub", 0.0f);
            p.set ("cutoff", 2500); p.set ("fenv", 0.0f); p.set ("pitchAmt", 7); p.set ("pitchDec", 0.045f);
            p.set ("aA", 0.001f); p.set ("aD", 1.8f); p.set ("aS", 0.55f); p.set ("aR", 0.35f); p.set ("mono", 1); p.set ("glide", 0.09f); p.set ("octave", -1);
            p.set ("drive", 0.38f); p.set ("reverb", 0.0f); p.set ("width", 0.0f); p.set ("velSens", 0.3f);
            break;
        case rPad:
            p.set ("engine", kAnalog); p.set ("wave1", kSaw); p.set ("wave2", kSaw); p.set ("semi2", 7); p.set ("mix2", 0.4f); p.set ("unison", 5); p.set ("detune", 0.38f);
            p.set ("cutoff", 1600); p.set ("reso", 0.12f); p.set ("fenv", 0.2f); p.set ("fA", 0.9f); p.set ("fD", 1.5f); p.set ("fS", 0.6f); p.set ("fR", 1.5f);
            p.set ("aA", 0.7f); p.set ("aD", 1.0f); p.set ("aS", 0.85f); p.set ("aR", 1.6f); p.set ("chorus", 0.4f); p.set ("reverb", 0.42f); p.set ("revSize", 0.75f);
            p.set ("width", 0.9f); p.set ("lfoDest", kToFilter); p.set ("lfoRate", 0.25f); p.set ("lfoDepth", 0.18f); p.set ("velSens", 0.25f);
            break;
        case rLead:
            p.set ("engine", kAnalog); p.set ("wave1", kSaw); p.set ("wave2", kSquare); p.set ("semi2", 0); p.set ("mix2", 0.45f); p.set ("unison", 3); p.set ("detune", 0.18f);
            p.set ("cutoff", 3800); p.set ("reso", 0.25f); p.set ("fenv", 0.25f); p.set ("fD", 0.4f); p.set ("aA", 0.004f); p.set ("aD", 0.4f); p.set ("aS", 0.8f); p.set ("aR", 0.18f);
            p.set ("mono", 1); p.set ("glide", 0.035f); p.set ("lfoDest", kToPitch); p.set ("lfoRate", 5.5f); p.set ("lfoDepth", 0.12f); p.set ("delay", 0.22f); p.set ("reverb", 0.18f);
            break;
        case rBell:
            p.set ("engine", kFM); p.set ("fmRatio", 4); p.set ("timbre", 0.5f); p.set ("body", 0.25f); p.set ("cutoff", 12000); p.set ("fenv", 0.0f);
            p.set ("fA", 0.0005f); p.set ("fD", 0.6f); p.set ("fS", 0.05f); p.set ("aA", 0.0008f); p.set ("aD", 1.4f); p.set ("aS", 0.0f); p.set ("aR", 0.9f);
            p.set ("arpOn", 1); p.set ("arpGate", 0.5f); p.set ("reverb", 0.3f); p.set ("revSize", 0.6f); p.set ("delay", 0.2f); p.set ("width", 0.7f);
            break;
        case rStrings:
            p.set ("engine", kAnalog); p.set ("wave1", kSaw); p.set ("wave2", kSaw); p.set ("semi2", 12); p.set ("mix2", 0.3f); p.set ("unison", 5); p.set ("detune", 0.3f);
            p.set ("cutoff", 3000); p.set ("reso", 0.05f); p.set ("fenv", 0.15f); p.set ("fA", 0.3f); p.set ("fD", 0.8f); p.set ("fS", 0.6f);
            p.set ("aA", 0.32f); p.set ("aD", 0.8f); p.set ("aS", 0.9f); p.set ("aR", 0.8f); p.set ("chorus", 0.3f); p.set ("reverb", 0.35f); p.set ("revSize", 0.7f); p.set ("width", 0.85f);
            p.set ("lfoDest", kToPitch); p.set ("lfoRate", 5.2f); p.set ("lfoDepth", 0.06f);
            break;
        case rBrass:
            p.set ("engine", kAnalog); p.set ("wave1", kSaw); p.set ("wave2", kSaw); p.set ("semi2", 0); p.set ("mix2", 0.5f); p.set ("unison", 2); p.set ("detune", 0.15f);
            p.set ("cutoff", 1100); p.set ("reso", 0.12f); p.set ("fenv", 0.55f); p.set ("fA", 0.045f); p.set ("fD", 0.35f); p.set ("fS", 0.45f);
            p.set ("aA", 0.025f); p.set ("aD", 0.3f); p.set ("aS", 0.85f); p.set ("aR", 0.18f); p.set ("velSens", 0.8f); p.set ("reverb", 0.2f);
            break;
        case rFlute:
            p.set ("engine", kAnalog); p.set ("wave1", kSine); p.set ("wave2", kTri); p.set ("mix2", 0.3f); p.set ("semi2", 12); p.set ("noise", 0.09f); p.set ("unison", 1);
            p.set ("cutoff", 4500); p.set ("fenv", 0.1f); p.set ("aA", 0.06f); p.set ("aD", 0.3f); p.set ("aS", 0.9f); p.set ("aR", 0.15f);
            p.set ("lfoDest", kToPitch); p.set ("lfoRate", 5.0f); p.set ("lfoDepth", 0.1f); p.set ("mono", 1); p.set ("glide", 0.02f); p.set ("reverb", 0.25f); p.set ("octave", 1);
            break;
        case rGuitar:
            p.set ("engine", kString); p.set ("timbre", 0.55f); p.set ("body", 0.5f); p.set ("cutoff", 9000); p.set ("fenv", 0.0f);
            p.set ("aA", 0.0005f); p.set ("aD", 3.0f); p.set ("aS", 1.0f); p.set ("aR", 0.25f); p.set ("chorus", 0.25f); p.set ("reverb", 0.22f); p.set ("width", 0.6f);
            break;
        case rMarimba:
            p.set ("engine", kFM); p.set ("fmRatio", 5); p.set ("timbre", 0.32f); p.set ("body", 0.0f); p.set ("cutoff", 9000); p.set ("fenv", 0.0f);
            p.set ("fA", 0.0005f); p.set ("fD", 0.08f); p.set ("fS", 0.0f); p.set ("aA", 0.0005f); p.set ("aD", 0.55f); p.set ("aS", 0.0f); p.set ("aR", 0.35f);
            p.set ("reverb", 0.22f); p.set ("width", 0.6f);
            break;
        case rAccordion:
            p.set ("engine", kAnalog); p.set ("wave1", kSquare); p.set ("pw", 0.32f); p.set ("wave2", kSaw); p.set ("semi2", 12); p.set ("mix2", 0.35f); p.set ("unison", 2);
            p.set ("detune", 0.12f); p.set ("cutoff", 2600); p.set ("reso", 0.15f); p.set ("fenv", 0.05f); p.set ("aA", 0.02f); p.set ("aD", 0.3f); p.set ("aS", 1.0f); p.set ("aR", 0.08f);
            p.set ("lfoDest", kToAmp); p.set ("lfoRate", 6.0f); p.set ("lfoDepth", 0.1f); p.set ("velSens", 0.3f); p.set ("reverb", 0.15f);
            break;
        case rChords:
            p.set ("engine", kAnalog); p.set ("wave1", kSaw); p.set ("wave2", kSquare); p.set ("semi2", 0); p.set ("mix2", 0.4f); p.set ("unison", 3); p.set ("detune", 0.2f);
            p.set ("cutoff", 1500); p.set ("reso", 0.15f); p.set ("fenv", 0.45f); p.set ("fD", 0.22f); p.set ("fS", 0.15f);
            p.set ("aA", 0.002f); p.set ("aD", 0.3f); p.set ("aS", 0.25f); p.set ("aR", 0.2f); p.set ("chord", cMin7); p.set ("reverb", 0.25f); p.set ("chorus", 0.2f);
            break;
        case rChoir:
            // coro: muchas voces desafinadas por un filtro de banda (la "a" de una voz) con vibrato suave
            p.set ("engine", kAnalog); p.set ("wave1", kSaw); p.set ("wave2", kTri); p.set ("semi2", 12); p.set ("mix2", 0.25f); p.set ("unison", 6); p.set ("detune", 0.24f);
            p.set ("ftype", kBP); p.set ("cutoff", 950); p.set ("reso", 0.32f); p.set ("fenv", 0.08f); p.set ("fA", 0.4f); p.set ("fD", 1.0f); p.set ("fS", 0.8f); p.set ("fkey", 0.25f);
            p.set ("aA", 0.35f); p.set ("aD", 1.0f); p.set ("aS", 0.9f); p.set ("aR", 0.9f); p.set ("noise", 0.04f);
            p.set ("lfoDest", kToPitch); p.set ("lfoRate", 5.2f); p.set ("lfoDepth", 0.12f); p.set ("chorus", 0.45f); p.set ("reverb", 0.42f); p.set ("revSize", 0.7f); p.set ("width", 0.75f);
            break;
        case rFx:
            // efecto: sube desde muy abajo (riser) con ruido y filtro que se abre despacio
            p.set ("engine", kAnalog); p.set ("wave1", kSaw); p.set ("wave2", kSaw); p.set ("semi2", 7); p.set ("mix2", 0.4f); p.set ("unison", 7); p.set ("detune", 0.4f);
            p.set ("noise", 0.35f); p.set ("cutoff", 700); p.set ("reso", 0.35f); p.set ("fenv", 0.6f); p.set ("fA", 2.5f); p.set ("fD", 2.0f); p.set ("fS", 1.0f); p.set ("fR", 1.5f);
            p.set ("aA", 0.8f); p.set ("aD", 1.0f); p.set ("aS", 1.0f); p.set ("aR", 1.8f); p.set ("pitchAmt", -24); p.set ("pitchDec", 0.9f);
            p.set ("lfoDest", kToFilter); p.set ("lfoRate", 0.3f); p.set ("lfoDepth", 0.25f); p.set ("reverb", 0.5f); p.set ("revSize", 0.85f); p.set ("delay", 0.3f); p.set ("delayFb", 0.55f); p.set ("width", 0.85f);
            break;
        case rCowbell:
            // cencerro tipo caja de ritmos: dos cuadradas a una quinta por un filtro de banda que sigue la nota
            p.set ("engine", kAnalog); p.set ("wave1", kSquare); p.set ("wave2", kSquare); p.set ("semi2", 7); p.set ("mix2", 0.55f); p.set ("unison", 1);
            p.set ("ftype", kBP); p.set ("cutoff", 1500); p.set ("reso", 0.3f); p.set ("fkey", 1.0f); p.set ("fenv", 0.0f); p.set ("fA", 0.0005f); p.set ("fD", 0.08f); p.set ("fS", 0.0f);
            p.set ("aA", 0.0005f); p.set ("aD", 0.42f); p.set ("aS", 0.0f); p.set ("aR", 0.18f); p.set ("drive", 0.6f); p.set ("crush", 0.22f); p.set ("octave", 1);
            p.set ("mono", 1); p.set ("glide", 0.0f);
            p.set ("velSens", 0.5f); p.set ("reverb", 0.12f); p.set ("width", 0.4f);
            break;
        case rVox:
            // voz cortada: formante de una vocal (filtro de banda), golpecito de tono al entrar y nota corta
            p.set ("engine", kAnalog); p.set ("wave1", kSaw); p.set ("wave2", kSaw); p.set ("semi2", 12); p.set ("mix2", 0.3f); p.set ("unison", 3); p.set ("detune", 0.12f);
            p.set ("ftype", kBP); p.set ("cutoff", 1150); p.set ("reso", 0.42f); p.set ("fkey", 0.5f); p.set ("fenv", 0.12f); p.set ("fA", 0.01f); p.set ("fD", 0.2f); p.set ("fS", 0.5f);
            p.set ("aA", 0.004f); p.set ("aD", 0.28f); p.set ("aS", 0.45f); p.set ("aR", 0.12f); p.set ("pitchAmt", 1.5f); p.set ("pitchDec", 0.03f); p.set ("noise", 0.03f);
            p.set ("lfoDest", kToPitch); p.set ("lfoRate", 6.0f); p.set ("lfoDepth", 0.05f); p.set ("chorus", 0.3f); p.set ("delay", 0.2f); p.set ("reverb", 0.22f);
            p.set ("arpOn", 1); p.set ("arpGate", 0.5f); p.set ("octave", 1); p.set ("width", 0.6f);
            break;
        case rHarp:
            p.set ("engine", kString); p.set ("timbre", 0.35f); p.set ("body", 0.65f); p.set ("cutoff", 12000); p.set ("fenv", 0.0f);
            p.set ("aA", 0.0005f); p.set ("aD", 3.0f); p.set ("aS", 1.0f); p.set ("aR", 0.6f); p.set ("chorus", 0.1f); p.set ("reverb", 0.35f); p.set ("revSize", 0.65f); p.set ("width", 0.7f);
            p.set ("arpOn", 1); p.set ("arpMode", mUpDown); p.set ("arpOct", 2); p.set ("arpGate", 0.9f);
            break;
        case rSitar:
            p.set ("engine", kString); p.set ("timbre", 0.88f); p.set ("body", 0.3f); p.set ("cutoff", 10000); p.set ("fenv", 0.0f); p.set ("drive", 0.18f);
            p.set ("aA", 0.0005f); p.set ("aD", 2.5f); p.set ("aS", 1.0f); p.set ("aR", 0.35f); p.set ("lfoDest", kToPitch); p.set ("lfoRate", 5.5f); p.set ("lfoDepth", 0.07f);
            p.set ("reverb", 0.3f); p.set ("delay", 0.2f); p.set ("width", 0.55f); p.set ("arpGate", 0.7f);
            break;
        default: break;
    }
}

struct GenreProfile { int role; bool minor; int pattern; int rate; float swing; int chordMaj, chordMin; float rev, del, bright; int delayTime; };
inline GenreProfile genreProfile (int g)
{
    switch (g)
    {
        //                       papel      menor  patron     ritmo swing mayor  menor   rev   del   brillo delay
        case gReggaeton: return { rPluck,    true,  pDembow,   3, 0.0f,  cMaj,  cMin,  0.22f, 0.18f, 0.0f, 2 };
        case gTrap:      return { rBell,     true,  pTrap,     3, 0.0f,  cMaj,  cMin,  0.3f,  0.22f, -0.15f, 5 };
        case gSalsa:     return { rPiano,    false, pMontuno,  1, 0.0f,  cMaj,  cMin,  0.14f, 0.0f, 0.25f, 1 };
        case gMerengue:  return { rPiano,    false, pMerengue, 1, 0.0f,  cMaj,  cMin,  0.12f, 0.0f, 0.35f, 1 };
        case gReggae:    return { rOrgan,    true,  pSkank,    1, 0.12f, cMaj,  cMin,  0.24f, 0.2f, 0.0f, 2 };
        case gDembow:    return { rArp,      true,  pDembow,   3, 0.0f,  cMaj,  cMin,  0.15f, 0.12f, 0.3f, 2 };
        case gBachata:   return { rGuitar,   true,  pBachata,  3, 0.0f,  cMaj,  cMin,  0.25f, 0.0f, 0.15f, 2 };
        case gDancehall: return { rPluck,    true,  pDembow,   3, 0.08f, cMaj,  cMin,  0.2f,  0.2f, 0.1f, 2 };
        case gAfro:      return { rMarimba,  false, pAfro,     3, 0.18f, cMaj7, cMin7, 0.2f,  0.15f, 0.1f, 2 };
        case gDrill:     return { rBell,     true,  pDrill,    3, 0.0f,  cMaj,  cMin,  0.32f, 0.2f, -0.3f, 5 };
        case gRnb:       return { rEPiano,   true,  pFree,     1, 0.12f, cMaj7, cMin9, 0.25f, 0.1f, -0.1f, 2 };
        case gHouse:     return { rChords,   true,  pSkank,    1, 0.0f,  cMaj7, cMin7, 0.22f, 0.15f, 0.15f, 2 };
        case gLofi:      return { rEPiano,   false, pFree,     1, 0.2f,  cMaj7, cMin9, 0.28f, 0.12f, -0.4f, 2 };
        case gCumbia:    return { rAccordion,true,  pBachata,  1, 0.05f, cMaj,  cMin,  0.18f, 0.0f, 0.1f, 1 };
        case gSynthwave: return { rArp,      true,  pFree,     3, 0.0f,  cMaj,  cMin,  0.3f,  0.3f, 0.1f, 2 };
        case gPop:       return { rPluck,    false, pFree,     1, 0.0f,  cMaj,  cMin,  0.22f, 0.15f, 0.2f, 2 };
        case gAtlanta:   return { rBell,     true,  pTrap,     3, 0.0f,  cMaj,  cMin,  0.32f, 0.24f, -0.1f, 5 };
        case gDetroit:   return { rPiano,    true,  pDetroit,  3, 0.0f,  cMaj,  cMin,  0.2f,  0.08f, -0.35f, 1 };
        case gPlugg:     return { rMarimba,  false, pPlugg,    3, 0.05f, cMaj7, cMin7, 0.34f, 0.24f, 0.05f, 2 };
        case gPluggnb:   return { rEPiano,   false, pPlugg,    3, 0.05f, cMaj7, cMin9, 0.3f,  0.2f, -0.05f, 2 };
        case gRage:      return { rLead,     true,  pFree,     3, 0.0f,  cMaj,  cMin,  0.25f, 0.2f, 0.35f, 2 };
        case gPhonk:     return { rCowbell,  true,  pFree,     3, 0.0f,  cMaj,  cMin,  0.16f, 0.1f, 0.0f, 1 };
        case gMemphis:   return { rPiano,    true,  pFree,     1, 0.1f,  cMaj,  cMin,  0.2f,  0.08f, -0.45f, 1 };
        case gJersey:    return { rVox,      true,  pJersey,   3, 0.0f,  cMaj,  cMin7, 0.18f, 0.15f, 0.15f, 1 };
        case gFunk:      return { rVox,      true,  pDembow,   3, 0.0f,  cMaj,  cMin,  0.14f, 0.12f, 0.25f, 1 };
        case gBoomBap:   return { rPiano,    true,  pFree,     1, 0.22f, cMaj7, cMin7, 0.18f, 0.06f, -0.3f, 1 };
        case gFutureBass:return { rChords,   false, pFree,     1, 0.0f,  cMaj7, cMin9, 0.3f,  0.2f, 0.25f, 2 };
        default:         return { rArp,      true,  pFree,     3, 0.0f,  cMaj,  cMin,  0.2f,  0.15f, 0.0f, 2 };
    }
}

// roles que se tocan como arpegio/patron por defecto (si no dicen "sin arpegio")
inline bool roleArps (int r) { return r == rArp || r == rPluck || r == rBell || r == rGuitar || r == rMarimba || r == rVox || r == rHarp || r == rSitar; }

inline std::string fmt1 (float v) { char b[32]; std::snprintf (b, sizeof b, "%.0f", v); return b; }

inline Result interpret (const std::string& text, uint32_t variation = 0)
{
    Result R;
    const Parsed P = parse (text);
    // genero: el de mas peso (en empate, el primero que se dijo)
    int g = -1; float gb = 0;
    for (int i = 0; i < kNumGenres; ++i) if (P.genre[i] > gb + 1e-4f || (P.genre[i] > 0 && std::abs (P.genre[i] - gb) < 1e-4f && g >= 0 && P.genreFirst[i] < P.genreFirst[g])) { gb = P.genre[i]; g = i; }
    int r = -1; float rb = 0;
    for (int i = 0; i < kNumRoles; ++i) if (P.role[i] > rb + 1e-4f || (P.role[i] > 0 && std::abs (P.role[i] - rb) < 1e-4f && r >= 0 && P.roleFirst[i] < P.roleFirst[r])) { rb = P.role[i]; r = i; }
    // "arpegio" solo cuenta como instrumento si no se nombro otro
    if (r == rArp) for (int i = 0; i < kNumRoles; ++i) if (i != rArp && P.role[i] > 0) { if (r == rArp || P.role[i] > P.role[r] || (P.role[i] == P.role[r] && P.roleFirst[i] < P.roleFirst[r])) r = i; }
    const GenreProfile gp = genreProfile (g);
    const bool explicitRole = r >= 0;
    if (r < 0) r = gp.role;
    R.genre = g; R.role = r;
    float M[kNumMods]; for (int i = 0; i < kNumMods; ++i) M[i] = P.mod[i];

    Patch& p = R.patch;
    baseRole (p, r);
    if (r == rSitar)    // el koto y sus primos de Asia: punteo limpio, casi sin vibrato
    {
        const std::string nt = normalize (text);
        if (nt.find (" koto ") != std::string::npos || nt.find (" guzheng ") != std::string::npos || nt.find (" shamisen ") != std::string::npos)
        { p.set ("timbre", 0.7f); p.set ("body", 0.45f); p.set ("lfoDepth", 0.02f); p.set ("drive", 0.05f); p.set ("aD", 1.6f); }
    }

    // ---- el genero
    const bool sad = M[mSad] > 0.3f || M[mMinor] > 0.3f || M[mBright] < -0.6f;
    const bool happy = M[mHappy] > 0.3f || M[mMajor] > 0.3f;
    bool minor = gp.minor;
    if (happy) minor = false;
    if (sad) minor = true;
    const bool arpRole = roleArps (r);
    bool arp = (arpRole || P.wantArp) && r != rPad && r != rBass808 && r != rFx;
    if (g >= 0)
    {
        // en salsa, merengue y reggae el patron del genero es lo importante: el piano/organo se arpegia solo
        const bool patternGenre = g == gSalsa || g == gMerengue || g == gReggae || g == gBachata || g == gCumbia || g == gAfro || g == gHouse;
        if (patternGenre && (r == rPiano || r == rOrgan || r == rGuitar || r == rAccordion || r == rMarimba || r == rEPiano || r == rChords || r == rPluck || r == rArp)) arp = true;
        if ((g == gRnb || g == gLofi || g == gPluggnb || g == gBoomBap || g == gMemphis) && ! P.wantArp) arp = arpRole && r != rEPiano && r != rPiano;
        if (g == gDetroit && r == rPiano) arp = true;
        if (g == gFutureBass && r == rChords) arp = true;
        if (r == rBass || r == rBass808 || r == rLead || r == rPad || r == rStrings || r == rBrass || r == rFlute || r == rChoir || r == rFx || r == rCowbell) arp = P.wantArp && r != rBass808 && r != rFx;
        p.set ("arpPattern", (float) gp.pattern);
        p.set ("arpRate", (float) gp.rate);
        p.set ("arpSwing", gp.swing);
        p.set ("delayTime", (float) gp.delayTime);
        if (r != rBass && r != rBass808)
        {
            p.set ("reverb", std::max (p.get ("reverb") * 0.5f, gp.rev));
            if (r != rPiano) p.set ("delay", std::max (p.get ("delay") * 0.5f, gp.del)); else p.set ("delay", gp.del * 0.5f);
        }
        M[mBright] += gp.bright;
        // detalles por genero
        if (g == gSalsa && r == rPiano) { p.set ("timbre", 0.72f); p.set ("body", 0.42f); p.set ("arpGate", 0.75f); p.set ("revSize", 0.3f); }
        if (g == gMerengue && r == rPiano) { p.set ("timbre", 0.78f); p.set ("body", 0.35f); p.set ("arpGate", 0.6f); p.set ("revSize", 0.28f); }
        if (g == gReggae)
        {
            if (r == rOrgan) { p.set ("arpGate", 0.45f); p.set ("chorus", 0.5f); }
            if (r == rPiano) { p.set ("arpGate", 0.35f); p.set ("timbre", 0.5f); }
            if (r == rGuitar) { p.set ("arpGate", 0.3f); p.set ("timbre", 0.7f); }
            if (P.genre[gReggae] > 0 && text.find ("dub") != std::string::npos) { p.set ("delay", 0.42f); p.set ("delayFb", 0.6f); p.set ("delayTime", 2); }
        }
        if (g == gReggaeton || g == gDembow || g == gDancehall)
        {
            if (r == rPluck || r == rArp) { p.set ("arpGate", 0.45f); p.set ("cutoff", g == gDembow ? 1500.0f : 1100.0f); }
            if (r == rArp && g == gDembow) { p.set ("wave1", kSquare); p.set ("pw", 0.3f); p.set ("drive", 0.25f); }
        }
        if (g == gTrap || g == gDrill)
        {
            if (r == rBell) { p.set ("fmRatio", g == gDrill ? 2.0f : 4.0f); p.set ("timbre", 0.42f); }
            if (r == rArp || r == rPluck) { p.set ("delayTime", 5); }
            if (g == gDrill && r == rBass808) { p.set ("glide", 0.14f); p.set ("pitchAmt", 4); }
        }
        if (g == gBachata && r == rGuitar) { p.set ("timbre", 0.7f); p.set ("body", 0.45f); p.set ("chorus", 0.35f); p.set ("arpGate", 0.9f); }
        if (g == gLofi) { p.set ("drive", std::max (p.get ("drive"), 0.25f)); p.set ("noise", std::max (p.get ("noise"), 0.03f)); p.set ("lfoDest", kToPitch); p.set ("lfoRate", 0.6f); p.set ("lfoDepth", 0.05f); }
        if (g == gSynthwave) { p.set ("chorus", std::max (p.get ("chorus"), 0.35f)); p.set ("arpMode", mUpDown); p.set ("arpOct", 2); }
        if (g == gHouse && (r == rChords || r == rOrgan || r == rPiano)) { p.set ("arpGate", 0.4f); }
        if (g == gAfro && r == rMarimba) { p.set ("arpGate", 0.7f); }
        if (g == gPop) { p.set ("arpMode", mUpDown); }
        if (g == gDrill)
        {
            if (r == rBass808) { p.set ("glide", 0.2f); p.set ("drive", 0.65f); p.set ("aD", 2.6f); p.set ("aS", 0.7f); }
            if (r == rSitar || r == rPluck || r == rArp) p.set ("delayTime", 5);
        }
        // trap de Atlanta: campanas, flautas y coros oscuros sobre un 808 largo y sucio
        if (g == gAtlanta)
        {
            if (r == rBell) { p.set ("fmRatio", 4); p.set ("timbre", 0.45f); p.set ("octave", 1); }
            if (r == rFlute) { p.set ("reverb", 0.36f); p.set ("delay", 0.26f); p.set ("lfoDepth", 0.12f); }
            if (r == rArp || r == rPluck) p.set ("delayTime", 5);
            if (r == rBass808) { p.set ("aD", 2.5f); p.set ("aS", 0.7f); p.set ("drive", 0.52f); p.set ("glide", 0.12f); p.set ("pitchAmt", 6); }
        }
        // Detroit: piano oscuro que rebota y un 808 que se desliza todo el tiempo
        if (g == gDetroit)
        {
            if (r == rPiano) { p.set ("timbre", 0.42f); p.set ("body", 0.58f); p.set ("arpGate", 0.8f); p.set ("revSize", 0.3f); p.set ("drive", 0.1f); }
            if (r == rBass808) { p.set ("glide", 0.24f); p.set ("drive", 0.62f); p.set ("aD", 3.0f); p.set ("aS", 0.8f); p.set ("pitchAmt", 5); }
            if (r == rStrings || r == rBrass) { p.set ("aA", 0.008f); p.set ("aD", 0.35f); p.set ("aS", 0.3f); p.set ("aR", 0.2f); }
        }
        // plugg: sonidos de juguete y de videojuego, 808 corto que rebota
        if (g == gPlugg)
        {
            if (r == rMarimba) { p.set ("fmRatio", 4); p.set ("timbre", 0.28f); p.set ("arpGate", 0.6f); }
            if (r == rPluck || r == rArp) { p.set ("wave1", kSquare); p.set ("pw", 0.25f); p.set ("crush", 0.12f); p.set ("cutoff", 2400); }
            if (r == rBass808) { p.set ("aD", 0.55f); p.set ("aS", 0.15f); p.set ("aR", 0.12f); p.set ("drive", 0.2f); p.set ("glide", 0.05f); }
        }
        if (g == gPluggnb)
        {
            if (r == rEPiano || r == rPad || r == rChords) { p.set ("chorus", std::max (p.get ("chorus"), 0.5f)); p.set ("lfoDest", kToPitch); p.set ("lfoRate", 0.5f); p.set ("lfoDepth", 0.04f); }
            if (r == rBass808) { p.set ("drive", 0.08f); p.set ("aD", 2.0f); p.set ("aS", 0.6f); }
        }
        // rage: sierras enormes y un 808 reventado
        if (g == gRage)
        {
            if (r == rLead || r == rChords || r == rPad || r == rArp)
            {
                p.set ("wave1", kSaw); p.set ("wave2", kSaw); p.set ("semi2", 12); p.set ("mix2", 0.35f); p.set ("unison", 7); p.set ("detune", 0.45f);
                p.set ("drive", std::max (p.get ("drive"), 0.3f)); p.set ("chorus", std::max (p.get ("chorus"), 0.2f)); p.set ("width", 0.95f);
            }
            if (r == rLead) { p.set ("cutoff", 7000); p.set ("mono", 0); p.set ("glide", 0); p.set ("aS", 0.85f); }
            if (r == rBass808) { p.set ("drive", 0.85f); p.set ("aD", 2.2f); }
        }
        // phonk y Memphis: cencerro sucio, bajo que gruñe y grano de casete
        if (g == gPhonk || g == gMemphis)
        {
            p.set ("crush", std::max (p.get ("crush"), g == gMemphis ? 0.3f : 0.15f));
            if (r == rCowbell) { p.set ("crush", 0.4f); p.set ("drive", 0.5f); }
            if (r == rBass) { p.set ("unison", 4); p.set ("detune", 0.35f); p.set ("wave2", kSaw); p.set ("semi2", 0); p.set ("cutoff", 520); p.set ("sub", 0.4f); p.set ("drive", 0.3f); }
            if (r == rBass808) p.set ("drive", 0.75f);
            if (g == gMemphis) { p.set ("drive", std::max (p.get ("drive"), 0.25f)); p.set ("noise", std::max (p.get ("noise"), 0.03f)); if (r == rPiano) p.set ("timbre", 0.35f); }
        }
        if (g == gJersey)
        {
            if (r == rVox) p.set ("arpGate", 0.45f);
            if (r == rBass808) { p.set ("aD", 0.5f); p.set ("aS", 0.2f); p.set ("drive", 0.45f); }
        }
        if (g == gFunk)
        {
            if (r == rBass808) { p.set ("drive", 0.6f); p.set ("pitchAmt", 9); p.set ("aD", 0.8f); p.set ("aS", 0.3f); }
            if (r == rVox || r == rChords) p.set ("arpGate", 0.4f);
        }
        if (g == gBoomBap)
        {
            p.set ("crush", std::max (p.get ("crush"), 0.2f)); p.set ("noise", std::max (p.get ("noise"), 0.03f));
            if (r != rBass && r != rBass808) p.set ("drive", std::max (p.get ("drive"), 0.22f));
            if (r == rPiano) p.set ("timbre", 0.45f);
        }
        if (g == gFutureBass && (r == rChords || r == rPad || r == rLead))
        {
            p.set ("wave1", kSaw); p.set ("wave2", kSaw); p.set ("unison", 7); p.set ("detune", 0.38f); p.set ("cutoff", 3200); p.set ("fenv", 0.2f);
            p.set ("aA", 0.005f); p.set ("aD", 0.8f); p.set ("aS", 0.7f); p.set ("aR", 0.3f); p.set ("width", 0.9f);
            if (r == rChords) { p.set ("arpMode", mChord); p.set ("arpGate", 0.75f); }
        }
        if (g == gLofi) p.set ("crush", std::max (p.get ("crush"), 0.1f));
    }
    else
    {
        p.set ("arpPattern", pFree); p.set ("arpRate", r == rPiano ? 1.0f : 3.0f);
    }
    p.set ("arpOn", arp ? 1.0f : 0.0f);
    if (M[mNoArp] > 0.3f) p.set ("arpOn", 0);

    // acorde automatico: con arpegio o con instrumentos de acordes
    int chord = cOff;
    if (arp || r == rChords || r == rPad || r == rChoir || r == rStrings || r == rEPiano || r == rOrgan || r == rPiano)
        chord = minor ? gp.chordMin : gp.chordMaj;
    if (r == rBass || r == rBass808 || r == rLead || r == rFlute || r == rBrass || r == rFx || r == rCowbell) chord = cOff;
    if ((g == gRnb || g == gLofi || g == gPluggnb) && (r == rEPiano || r == rPiano || r == rPad)) chord = minor ? cMin9 : cMaj7;
    if (r == rChords) chord = minor ? cMin7 : cMaj7;
    if (M[mDreamy] > 0.3f && chord != cOff) chord = minor ? cMin9 : cMaj7;
    p.set ("chord", (float) chord);
    if (! arp && (r == rPiano || r == rEPiano || r == rOrgan) && g < 0) p.set ("chord", cOff);   // piano solo: tocas tus acordes

    // ---- los adjetivos
    auto clampMod = [] (float v) { return std::max (-2.0f, std::min (2.0f, v)); };
    const float bright = clampMod (M[mBright]);
    if (std::abs (bright) > 0.01f)
    {
        p.mul ("cutoff", std::pow (2.0f, 1.3f * bright));
        if (p.get ("engine") == kPiano || p.get ("engine") == kString) p.add ("timbre", 0.2f * bright);
        if (p.get ("engine") == kFM) p.add ("timbre", 0.12f * bright);
        if (bright < 0) { p.set ("wave2", p.get ("wave2") == kSaw ? (float) kTri : p.get ("wave2")); p.add ("reverb", -0.05f * bright); }
        else p.add ("reso", 0.05f * bright);
    }
    if (M[mWarm] > 0.01f) { p.mul ("cutoff", std::pow (2.0f, -0.6f * M[mWarm])); p.add ("drive", 0.12f * M[mWarm]); p.add ("sub", 0.15f * M[mWarm]); p.add ("chorus", 0.1f * M[mWarm]); }
    const float ag = clampMod (M[mAggro]);
    if (std::abs (ag) > 0.01f)
    {
        p.add ("drive", 0.28f * ag); p.add ("reso", 0.12f * ag); p.mul ("cutoff", std::pow (2.0f, 0.5f * ag)); p.add ("fenv", 0.12f * ag);
        if (ag > 0) { p.mul ("aA", 0.4f); p.add ("velSens", -0.15f); p.add ("unison", p.get ("engine") == kAnalog ? 1.0f : 0.0f); }
    }
    const float so = clampMod (M[mSoft]);
    if (so > 0.01f) { p.mul ("aA", 1.0f + 6.0f * so); p.add ("drive", -0.2f * so); p.mul ("cutoff", std::pow (2.0f, -0.5f * so)); p.add ("reso", -0.08f * so); p.add ("timbre", -0.12f * so); }
    if (M[mSad] > 0.01f) { p.add ("reverb", 0.1f * M[mSad]); p.mul ("cutoff", std::pow (2.0f, -0.3f * M[mSad])); p.add ("revSize", 0.15f); }
    if (M[mHappy] > 0.01f) { p.mul ("cutoff", std::pow (2.0f, 0.3f * M[mHappy])); }
    const float sp = clampMod (M[mSpace] + 0.7f * M[mDreamy]);
    if (sp > 0.01f) { p.add ("reverb", 0.22f * sp); p.add ("revSize", 0.3f * sp); p.add ("width", 0.22f * sp); p.add ("delay", 0.12f * sp); p.add ("chorus", 0.12f * sp); p.mul ("aR", 1.0f + 0.8f * sp); }
    if (M[mDreamy] > 0.01f) { p.mul ("aA", 1.0f + 3.0f * M[mDreamy]); p.set ("lfoDest", kToFilter); p.add ("lfoDepth", 0.12f * M[mDreamy]); p.set ("lfoRate", 0.3f); }
    const float wd = clampMod (M[mWide]);
    if (std::abs (wd) > 0.01f) { p.add ("width", 0.25f * wd); if (p.get ("engine") == kAnalog && wd > 0) { p.add ("unison", 2); p.add ("detune", 0.08f); } p.add ("chorus", 0.12f * wd); }
    const float wet = clampMod (M[mWet]);
    if (std::abs (wet) > 0.01f) { if (wet < 0) { p.set ("reverb", std::max (0.0f, p.get ("reverb") * (1.0f + 0.6f * wet))); p.set ("delay", std::max (0.0f, p.get ("delay") * (1.0f + 0.6f * wet))); } else p.add ("reverb", 0.2f * wet); }
    const float ec = clampMod (M[mEcho]);
    if (std::abs (ec) > 0.01f) { if (ec > 0) { p.add ("delay", 0.25f * ec); p.add ("delayFb", 0.15f * ec); } else p.set ("delay", 0); }
    const float sh = clampMod (M[mShort] - M[mLong]);
    if (std::abs (sh) > 0.01f)
    {
        p.add ("arpGate", -0.22f * sh);
        p.mul ("aD", std::pow (2.0f, -0.9f * sh)); p.mul ("aR", std::pow (2.0f, -0.9f * sh)); p.mul ("fD", std::pow (2.0f, -0.7f * sh));
        if (sh > 0) p.mul ("aS", 0.6f); else { p.add ("aS", 0.2f * -sh); p.add ("body", 0.15f * -sh); }
    }
    // ritmo del arpegio
    int rate = (int) p.get ("arpRate");
    const float spd = clampMod (M[mFast] - M[mSlow]);
    if (spd > 0.5f && rate < 5) rate += spd > 1.4f ? 2 : 1;
    if (spd < -0.5f && rate > 0) rate -= spd < -1.4f ? 2 : 1;
    if (rate == 2 && spd > 0.5f) rate = 3;
    if (M[mR4] > 0.3f) rate = 0;
    if (M[mR8] > 0.3f) rate = 1;
    if (M[mR16] > 0.3f) rate = 3;
    if (M[mR32] > 0.3f) rate = 5;
    if (M[mTriplet] > 0.3f) rate = (rate <= 1) ? 2 : 4;
    p.set ("arpRate", (float) rate);
    if (spd < -0.5f && ! arp) { p.mul ("aA", 1.5f); p.mul ("aR", 1.4f); }
    const float dt = clampMod (M[mDirty]);
    if (std::abs (dt) > 0.01f) { if (dt > 0) { p.add ("drive", 0.35f * dt); p.add ("noise", 0.03f * dt); p.mul ("cutoff", std::pow (2.0f, -0.3f * dt)); } else { p.set ("drive", 0); p.set ("noise", 0); p.add ("chorus", -0.1f); } }
    if (M[mRetro] > 0.01f) { p.add ("chorus", 0.22f * M[mRetro]); p.add ("detune", 0.08f * M[mRetro]); p.add ("drive", 0.1f * M[mRetro]); p.set ("lfoDest", kToPitch); p.set ("lfoRate", 0.7f); p.add ("lfoDepth", 0.04f * M[mRetro]); }
    if (M[mFuture] > 0.01f) { p.mul ("cutoff", std::pow (2.0f, 0.4f * M[mFuture])); p.add ("width", 0.1f); if (p.get ("engine") == kAnalog) { p.set ("wave2", kSquare); p.add ("reso", 0.1f); } }
    if (M[mBig] > 0.01f) { if (p.get ("engine") == kAnalog) { p.add ("unison", 2); p.add ("detune", 0.1f); } p.add ("width", 0.2f); p.add ("reverb", 0.12f); p.add ("revSize", 0.2f); p.add ("sub", 0.15f); }
    if (M[mLow] > 0.3f) p.add ("octave", -1);
    if (M[mHigh] > 0.3f) p.add ("octave", 1);
    if (M[mVibrato] > 0.01f) { p.set ("lfoDest", kToPitch); p.set ("lfoRate", 5.5f); p.set ("lfoDepth", std::min (1.0f, 0.15f * M[mVibrato])); }
    if (M[mGlide] > 0.01f) { p.set ("mono", 1); p.set ("glide", std::max (p.get ("glide"), 0.08f * M[mGlide])); }
    if (M[mHypno] > 0.01f) { p.set ("arpOct", 1); p.add ("delay", 0.1f); }
    if (M[mCrush] > 0.01f) p.add ("crush", 0.3f * std::min (2.0f, M[mCrush]));
    else if (M[mCrush] < -0.01f) p.set ("crush", 0);
    if (M[mMinor] > 0.3f || M[mMajor] > 0.3f)      // "menor" o "mayor" dicho a proposito
    {
        int c = (int) p.get ("chord");
        if (c == cOff && (arp || r == rPad || r == rStrings)) c = minor ? cMin : cMaj;
        if (minor) { if (c == cMaj) c = cMin; else if (c == cMaj7) c = cMin7; }
        else { if (c == cMin) c = cMaj; else if (c == cMin7 || c == cMin9) c = cMaj7; }
        p.set ("chord", (float) c);
    }

    // ---- variacion ("otra version"): pequenos cambios con semilla, el caracter se mantiene
    if (variation > 0)
    {
        Rng rng (variation * 2654435761u + 12345u);
        p.mul ("cutoff", std::pow (2.0f, 0.5f * rng.bi()));
        p.add ("reso", 0.08f * rng.bi());
        p.add ("detune", 0.08f * rng.bi());
        p.add ("arpGate", 0.12f * rng.bi());
        p.add ("reverb", 0.06f * rng.bi());
        p.add ("delay", 0.06f * rng.bi());
        p.mul ("aD", std::pow (2.0f, 0.4f * rng.bi()));
        p.add ("timbre", 0.12f * rng.bi());
        p.add ("body", 0.12f * rng.bi());
        if (p.get ("engine") == kAnalog)
        {
            if (rng.uni() < 0.5f) p.set ("wave2", (float) (rng.next() % 4u));
            if (rng.uni() < 0.35f) { static const float semis[] { 0, 12, 7, -12, 5, 19 }; p.set ("semi2", semis[rng.next() % 6u]); }
        }
        if (p.get ("arpOn") > 0.5f)
        {
            const int pat = (int) p.get ("arpPattern");
            if (pat == pFree || rng.uni() < 0.3f) p.set ("arpMode", (float) (rng.next() % 4u));
            if (rng.uni() < 0.3f) p.set ("arpOct", (float) (1 + rng.next() % 2u));
        }
        if (p.get ("engine") == kFM && rng.uni() < 0.4f) { static const float rs[] { 1, 2, 3, 4, 5 }; p.set ("fmRatio", rs[rng.next() % 5u]); }
    }

    // ---- textos para la pantalla
    std::string u;
    auto add = [&u] (const std::string& s) { if (s.empty()) return; if (! u.empty()) u += " · "; u += s; };
    if (g >= 0) add (genreName (g));
    if (explicitRole) add (roleName (r));
    for (int i = 0; i < kNumMods; ++i)
        if (std::abs (P.mod[i]) > 0.25f)
        {
            if (i == mBright) add (P.mod[i] > 0 ? "brillante" : "oscuro");
            else if (i == mDirty) add (P.mod[i] > 0 ? "sucio" : "limpio");
            else if (i == mWet) add (P.mod[i] > 0 ? "con reverb" : "seco");
            else if (P.mod[i] > 0) add (modName (i)), R.mods.push_back (i);
            else add (std::string ("sin ") + modName (i));
        }
    R.gotSomething = P.understood > 0;
    R.understood = R.gotSomething ? "Entendí: " + u : "No reconocí palabras de sonido. Prueba con un género (reguetón, trap, salsa, merengue, reggae, dembow...) y un instrumento (piano, arpegio, 808, pad...).";
    if (! P.fixed.empty() && R.gotSomething)
    {
        std::string f; for (auto& x : P.fixed) { if (! f.empty()) f += ", "; f += x; }
        R.understood += "   (corregí: " + f + ")";
    }
    static const char* engN[] { "analógico", "FM", "piano", "cuerda pulsada" };
    static const char* patN[] { "libre", "dembow", "trap", "montuno de salsa", "guajeo de merengue", "skank de reggae", "requinto de bachata", "afro", "Detroit", "plugg", "drill", "Jersey" };
    static const char* rateN[] { "negras", "corcheas", "tresillos de corchea", "semicorcheas", "tresillos de semicorchea", "fusas" };
    static const char* chordN[] { "", "mayor", "menor", "menor 7", "mayor 7", "menor 9", "sus2", "quinta", "octavas" };
    std::string m = std::string ("Creé: motor ") + engN[(int) p.get ("engine")];
    if (p.get ("arpOn") > 0.5f) m += std::string (", arpegio ") + patN[(int) p.get ("arpPattern")] + " en " + rateN[(int) p.get ("arpRate")];
    const int ch = (int) p.get ("chord");
    if (ch != cOff) m += std::string (", acorde ") + chordN[ch] + " automático";
    if (p.get ("mono") > 0.5f) m += p.get ("glide") > 0.05f ? ", mono con deslizado" : ", mono";
    if (p.get ("reverb") > 0.3f) m += ", mucha reverb"; else if (p.get ("reverb") > 0.12f) m += ", reverb";
    if (p.get ("delay") > 0.12f) m += ", delay";
    if (p.get ("drive") > 0.3f) m += ", saturado";
    if (p.get ("crush") > 0.15f) m += ", lo-fi";
    R.made = m + ".";
    if (p.get ("arpOn") > 0.5f && ch != cOff) R.tip = "Toca UNA nota y suena el patrón con su acorde, o toca tu propio acorde. Va al tempo de FL Studio.";
    else if (p.get ("arpOn") > 0.5f) R.tip = "Mantén un acorde y el arpegiador lo toca al tempo de FL Studio.";
    else if (r == rCowbell) R.tip = "Toca la melodía nota por nota, como el cencerro del phonk.";
    else if (r == rFx) R.tip = "Mantén la nota unos compases: el sonido sube solo. Úsalo antes de un cambio de la canción.";
    else if (r == rBass808 || r == rBass) R.tip = "Toca notas sueltas; si las ligas se deslizan de una a otra.";
    else if (ch != cOff) R.tip = "Cada tecla toca un acorde completo.";
    else R.tip = "Tócalo como un instrumento normal.";
    return R;
}
} // namespace ai
} // namespace gen
