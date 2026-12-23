#pragma once
// La ficha de cada aparato: como se llama, que hace y que controla cada perilla. La usan el motor (para pasar de la
// posicion de la perilla al valor real), el programa anfitrion (nombres y textos) y la ventana (ayudas).
#include "Vec2.h"
#include <cstdio>
#include <string>

namespace tfr
{
enum Tipo { tVacio = 0, tMid, tPeq, tLcr, tSeq, tBax, tBus, tVmu, tOpt, tDbr, tCin, tTub, tMul, kTipos };
constexpr int kEspacios = 8, kControles = 12;

struct Control
{
    enum Forma { nada, lineal, logar, curva, lista, corte, limite };      // corte: OFF y luego 40-300 Hz; limite: 4-15 dBu y OFF arriba
    Forma forma = nada; const char* nombre = ""; const char* unidad = ""; double lo = 0, hi = 1, def = 0; const char* opciones = ""; const char* ayuda = ""; double p = 1.0;

    int pasos() const { if (forma != lista) return 0; int n = 1; for (const char* c = opciones; *c; ++c) if (*c == '|') ++n; return n; }
    double real (double t) const
    {
        t = clampd (t, 0, 1);
        switch (forma)
        {
            case lineal: return lo + (hi - lo) * t;
            case logar:  return lo * std::pow (hi / lo, t);
            case curva:  return lo + (hi - lo) * std::pow (t, p);
            case lista:  return std::floor (t * (pasos() - 1) + 0.5);
            case corte:  return t < 0.02 ? 0.0 : 40.0 * std::pow (7.5, (t - 0.02) / 0.98);
            case limite: return t > 0.985 ? 15.5 : 4.0 + 11.0 * t / 0.985;
            default: return 0.0;
        }
    }
    double norma (double v) const
    {
        switch (forma)
        {
            case lineal: return clampd ((v - lo) / (hi - lo), 0, 1);
            case logar:  return clampd (std::log (std::max (v, 1.0e-9) / lo) / std::log (hi / lo), 0, 1);
            case curva:  return std::pow (clampd ((v - lo) / (hi - lo), 0, 1), 1.0 / p);
            case lista:  return pasos() > 1 ? clampd (v / (pasos() - 1), 0, 1) : 0.0;
            case corte:  return v < 21 ? 0.0 : clampd (0.02 + 0.98 * std::log (v / 40.0) / std::log (7.5), 0.02, 1);
            case limite: return v > 15.05 ? 1.0 : clampd ((v - 4.0) / 11.0 * 0.985, 0, 0.985);
            default: return 0.0;
        }
    }
    double inicial() const { return norma (def); }
    std::string opcion (int i) const { std::string s (opciones), r; int k = 0; for (char c : s) { if (c == '|') { if (++k > i) break; } else if (k == i) r += c; } return r; }
    std::string texto (double t) const
    {
        const double v = real (t); char b[64];
        if (forma == lista) return opcion ((int) v);
        if (forma == corte) { if (v < 21) return "OFF"; std::snprintf (b, sizeof b, "%.0f Hz", v); return b; }
        if (forma == limite) { if (v > 15.05) return "OFF"; std::snprintf (b, sizeof b, "%+.1f dBu", v); return b; }
        const std::string u (unidad);
        if (u == "Hz" && v >= 1000) { std::snprintf (b, sizeof b, "%.2f kHz", v / 1000); return b; }
        if (u == "Hz") std::snprintf (b, sizeof b, v < 100 ? "%.1f Hz" : "%.0f Hz", v);
        else if (u == "dB" || u == "dBFS" || u == "dBu") std::snprintf (b, sizeof b, (lo < 0 && hi > 0) ? "%+.1f %s" : "%.1f %s", std::abs (v) < 0.05 ? 0.0 : v, unidad);
        else if (u == "%") std::snprintf (b, sizeof b, "%.0f %%", v * 100);
        else if (u == "ms") std::snprintf (b, sizeof b, v < 10 ? "%.1f ms" : "%.0f ms", v);
        else if (u == ":1") std::snprintf (b, sizeof b, "%.1f:1", v);
        else if (u == "Q") std::snprintf (b, sizeof b, "Q %.2f", v);
        else if (u == "LR") { if (std::abs (v) < 0.05) return "centro"; std::snprintf (b, sizeof b, "%s %.1f dB", v < 0 ? "L" : "R", std::abs (v)); }
        else if (u == "+-") std::snprintf (b, sizeof b, "%+.2f", std::abs (v) < 0.005 ? 0.0 : v);
        else std::snprintf (b, sizeof b, "%.1f", v);
        return b;
    }
};
struct Ficha { const char* clave; const char* nombre; const char* titulo; int grupo; const char* resumen; std::array<Control, kControles> c; };
inline const char* grupoDe (int g) { static const char* n[5] { "ECUALIZADORES", "COMPRESORES", "COLOR", "IMAGEN", "" }; return n[g]; }

inline const Ficha& ficha (int tipo)
{
    using C = Control;
    static const std::array<Ficha, kTipos> F { {
        { "cie", "", "Espacio libre", 4, "Elige un aparato para este espacio.", {} },
        { "mid", "MS-1", "Matriz M/S", 3, "Controla el centro y los lados: graves en mono, ancho estéreo y brillo solo en los lados.", { {
            { C::lineal, "ENTRADA", "dB", -12, 12, 0, "", "Nivel con el que la mezcla entra al rack. Úsala para darle trabajo a los aparatos que siguen." },
            { C::lineal, "BALANCE", "LR", -3, 3, 0, "", "Corrige una mezcla que se va hacia un lado." },
            { C::corte, "GRAVES MONO", "", 0, 1, 0, "", "Por debajo de esa frecuencia todo queda en el centro. Con 808 fuerte prueba entre 90 y 130 Hz." },
            { C::lineal, "ANCHO", "%", 0, 2, 1, "", "Abre o cierra el estéreo. 100 % es la mezcla tal cual." },
            { C::lineal, "APERTURA", "dB", 0, 6, 0, "", "Sube los agudos solo de los lados: abre sin tocar la voz del centro." },
            { C::lineal, "CENTRO", "dB", -6, 6, 0, "", "Sube o baja lo que está en el medio: voz, bombo y bajo." },
            { C::lista, "TRANSFORMADOR", "", 0, 1, 1, "OFF|IN", "Pasa la señal por dos transformadores de acero: engordan un poco los graves." } } } },
        { "peq", "PEQ-2", "EQ pasiva de válvulas", 0, "El ecualizador pasivo clásico: realza y atenúa los graves a la vez, con aire suave y color de válvulas.", { {
            { C::lista, "CPS GRAVES", "", 0, 1, 2, "20|30|60|100", "Frecuencia de los graves para REALCE y ATENÚA." },
            { C::lineal, "REALCE GRAVES", "", 0, 10, 0, "", "Sube los graves. El truco clásico: realza y atenúa a la vez para un bajo gordo y limpio." },
            { C::lineal, "ATENÚA GRAVES", "", 0, 10, 0, "", "Baja los graves. No cancela el realce: limpia la zona de barro que queda encima." },
            { C::lista, "KCS AGUDOS", "", 0, 1, 4, "3|4|5|8|10|12|16", "Centro del realce de agudos, en kHz." },
            { C::lineal, "BANDA", "", 0, 10, 5, "", "Ancho de la campana de agudos: fina para presencia, ancha para aire." },
            { C::lineal, "REALCE AGUDOS", "", 0, 10, 0, "", "Sube los agudos con una bobina: brilla sin volverse áspero." },
            { C::lista, "KCS CORTE", "", 0, 1, 1, "5|10|20", "Desde dónde baja el atenuador de agudos, en kHz." },
            { C::lineal, "ATENÚA AGUDOS", "", 0, 10, 0, "", "Baja los agudos de arriba. Junto al realce redondea los platillos." },
            { C::lineal, "VÁLVULA", "", 0, 10, 3, "", "Cuánto trabaja el amplificador de válvulas: de limpio a calentito." },
            { C::lineal, "SALIDA", "dB", -12, 12, 0, "", "Nivel de salida." } } } },
        { "lcr", "LCR-3", "EQ de bobinas", 0, "Tres bandas pasivas en paralelo con bobinas de cobre: suben enormes sin sonar a ecualizador.", { {
            { C::lineal, "GANANCIA AGUDOS", "dB", -12, 12, 0, "", "Sube o baja los agudos." },
            { C::lista, "HZ AGUDOS", "", 0, 1, 8, "560|820|1K2|1K8|2K7|3K9|5K6|8K2|12K|18K|27K", "Frecuencia de los agudos. 18K y 27K en repisa dan aire puro." },
            { C::lineal, "BANDA AGUDOS", "", 0, 1, 0.5, "", "Ancho de la banda. En repisa y cerrada le hace una joroba al hombro." },
            { C::lineal, "GANANCIA MEDIOS", "dB", -12, 12, 0, "", "Sube o baja los medios." },
            { C::lista, "HZ MEDIOS", "", 0, 1, 4, "220|330|470|680|1K|1K5|2K2|3K3|4K7|6K8", "Frecuencia de los medios." },
            { C::lineal, "BANDA MEDIOS", "", 0, 1, 0.5, "", "Ancho de la campana de medios." },
            { C::lineal, "GANANCIA GRAVES", "dB", -12, 12, 0, "", "Sube o baja los graves." },
            { C::lista, "HZ GRAVES", "", 0, 1, 3, "22|33|47|68|100|150|220|330|470|680|1K", "Frecuencia de los graves." },
            { C::lineal, "BANDA GRAVES", "", 0, 1, 0.5, "", "Ancho de la banda de graves." },
            { C::lista, "FORMA AGUDOS", "", 0, 1, 1, "CAMPANA|REPISA", "Campana toca una zona; repisa toca todo lo de arriba." },
            { C::lista, "FORMA GRAVES", "", 0, 1, 1, "CAMPANA|REPISA", "Campana toca una zona; repisa toca todo lo de abajo." },
            { C::lineal, "SALIDA", "dB", -12, 12, 0, "", "Nivel de salida." } } } },
        { "seq", "SEQ-4", "Paramétrico clase A", 0, "Cuatro bandas de precisión, limpias. Para corregir: quitar barro, domar un pito o acomodar la voz.", { {
            { C::logar, "HZ AGUDOS", "Hz", 1500, 20000, 8000, "", "Frecuencia de la banda de agudos." },
            { C::lineal, "DB AGUDOS", "dB", -6, 6, 0, "", "Sube o baja los agudos." },
            { C::lista, "FORMA AGUDOS", "", 0, 1, 1, "BELL|SHELF", "Bell toca una zona; shelf toca todo lo de arriba." },
            { C::logar, "HZ MEDIOS +", "Hz", 600, 9000, 2800, "", "Frecuencia de los medios altos: presencia de la voz." },
            { C::lineal, "DB MEDIOS +", "dB", -6, 6, 0, "", "Sube o baja los medios altos." },
            { C::logar, "Q MEDIOS +", "Q", 0.4, 4, 1, "", "Ancho: a la izquierda ancho y musical, a la derecha fino." },
            { C::logar, "HZ MEDIOS -", "Hz", 90, 2000, 300, "", "Frecuencia de los medios bajos: el barro vive entre 200 y 400 Hz." },
            { C::lineal, "DB MEDIOS -", "dB", -6, 6, 0, "", "Sube o baja los medios bajos." },
            { C::logar, "Q MEDIOS -", "Q", 0.4, 4, 1, "", "Ancho: a la izquierda ancho y musical, a la derecha fino." },
            { C::logar, "HZ GRAVES", "Hz", 20, 400, 80, "", "Frecuencia de la banda de graves." },
            { C::lineal, "DB GRAVES", "dB", -6, 6, 0, "", "Sube o baja los graves." },
            { C::lista, "FORMA GRAVES", "", 0, 1, 1, "BELL|SHELF", "Bell toca una zona; shelf toca todo lo de abajo." } } } },
        { "bax", "BAX-2", "Repisas anchas", 0, "Curvas anchísimas para el toque final: abren arriba y dan cuerpo abajo sin que se note la mano.", { {
            { C::lista, "CORTE GRAVES", "", 0, 1, 0, "OFF|12|18|24|30|36|43|54", "Quita lo que está por debajo y no se oye: deja espacio para subir el volumen." },
            { C::lista, "HZ GRAVES", "", 0, 1, 2, "74|84|98|116|131|166|230|361", "Frecuencia de la repisa de graves." },
            { C::lineal, "GRAVES", "dB", -5, 5, 0, "", "Cuerpo: una repisa muy ancha." },
            { C::lineal, "AGUDOS", "dB", -5, 5, 0, "", "Aire: una repisa muy ancha." },
            { C::lista, "KHZ AGUDOS", "", 0, 1, 5, "1.6|1.8|2.1|2.5|3.4|4.8|7.1|18", "Frecuencia de la repisa de agudos, en kHz." },
            { C::lista, "CORTE AGUDOS", "", 0, 1, 7, "7.5|9|11.1|12.6|18|28|70|OFF", "Quita lo que está por encima, en kHz." },
            { C::lista, "MODO", "", 0, 1, 2, "LADOS|CENTRO|ESTÉREO", "Aplica todo al estéreo, solo al centro o solo a los lados." } } } },
        { "bus", "BC-2", "Compresor de bus VCA", 1, "El pegamento de la mezcla: junta batería, bajo y voz en un solo golpe.", { {
            { C::lineal, "UMBRAL", "dB", -30, 0, -14, "", "Bájalo hasta ver entre 1 y 3 dB en la aguja." },
            { C::lista, "RELACIÓN", "", 0, 1, 1, "1.5:1|2:1|4:1|10:1", "Cuánto aprieta. 2:1 para el master, 4:1 si quieres oírlo trabajar." },
            { C::lista, "ATAQUE", "", 0, 1, 4, "0.1 ms|0.3 ms|1 ms|3 ms|10 ms|30 ms", "Lento deja pasar el golpe del bombo; rápido lo aplasta." },
            { C::lista, "SOLTADO", "", 0, 1, 4, "0.1 s|0.3 s|0.6 s|1.2 s|AUTO", "AUTO suelta los golpes enseguida y lo sostenido muy despacio." },
            { C::corte, "FILTRO S/C", "", 0, 1, 90, "", "El detector no oye lo que está por debajo: así el 808 no hace bombear la voz." },
            { C::lineal, "GANANCIA", "dB", 0, 12, 0, "", "Recupera lo que bajó el compresor." },
            { C::lineal, "MEZCLA", "%", 0, 1, 1, "", "Compresión en paralelo: 100 % es todo comprimido." } } } },
        { "vmu", "VMU-2", "Compresor de válvulas", 1, "La válvula misma baja la ganancia: aprieta más cuanto más le das, siempre suave y con cuerpo.", { {
            { C::lineal, "ENTRADA", "dB", -12, 12, 0, "", "Más entrada: más compresión y más color de válvula." },
            { C::lineal, "UMBRAL", "", 0, 10, 5, "", "Súbelo hasta que la aguja se mueva entre 1 y 4 dB." },
            { C::curva, "ATAQUE", "ms", 1, 70, 25, "", "Lento respeta los golpes; rápido los redondea.", 1.52 },
            { C::lista, "SOLTADO", "", 0, 1, 2, "0.2 s|0.4 s|0.6 s|4 s|8 s|AUTO", "AUTO combina uno rápido y uno muy lento, según lo que suene." },
            { C::lineal, "SALIDA", "dB", -12, 12, 0, "", "Nivel de salida." },
            { C::lineal, "MEZCLA", "%", 0, 1, 1, "", "Compresión en paralelo: 100 % es todo comprimido." },
            { C::lista, "MODO", "", 0, 1, 1, "LIMITA|COMPRIME", "Comprime: relación suave que va creciendo. Limita: empieza en 4:1 y aprieta fuerte." },
            { C::lista, "ENLACE", "", 0, 1, 2, "L R|M S|ESTÉREO", "Estéreo mueve los dos canales juntos. M S comprime centro y lados por separado." },
            { C::lista, "FILTRO S/C", "", 0, 1, 1, "PLANO|100 HZ", "100 HZ: el detector escucha menos los graves." } } } },
        { "opt", "OPT-2", "Compresor óptico", 1, "Una luz y una fotocélula. Entra rápido, suelta en dos tiempos y casi no se nota.", { {
            { C::lineal, "REDUCCIÓN", "", 0, 10, 3.5, "", "Más a la derecha, más compresión. El ojo verde se cierra según aprieta." },
            { C::lineal, "GANANCIA", "dB", 0, 24, 0, "", "Recupera lo que bajó el compresor." },
            { C::lista, "MODO", "", 0, 1, 1, "LIMITA|COMPRIME", "Comprime es más suave; limita aguanta más los picos." },
            { C::lista, "NÚCLEO", "", 0, 1, 1, "NÍQUEL|HIERRO|ACERO", "Material del transformador de salida: níquel limpio, hierro con cuerpo, acero con pegada." },
            { C::lineal, "HIERRO", "", 0, 10, 3, "", "Cuánta señal entra al transformador. El volumen se compensa solo." },
            { C::lineal, "ÉNFASIS", "", 0, 10, 0, "", "El detector oye más los agudos: doma platillos y eses." },
            { C::lineal, "MEZCLA", "%", 0, 1, 1, "", "Compresión en paralelo: 100 % es todo comprimido." },
            { C::lista, "FILTRO S/C", "", 0, 1, 1, "PLANO|100 HZ", "100 HZ: el detector escucha menos los graves." } } } },
        { "dbr", "DBR-2", "Compresor de diodos", 1, "Un puente de diodos: agresivo y con garra, engorda batería y voces.", { {
            { C::lineal, "UMBRAL", "dBu", -20, 10, 0, "", "Nivel desde el que aprieta. +4 dBu es el 0 de la aguja." },
            { C::lista, "RELACIÓN", "", 0, 1, 1, "1.5:1|2:1|3:1|4:1|6:1", "Cuánto aprieta." },
            { C::lista, "ATAQUE", "", 0, 1, 0, "LENTO|RÁPIDO", "Lento 6 ms, rápido 3 ms." },
            { C::lista, "SOLTADO", "", 0, 1, 4, "0.1 s|0.4 s|0.8 s|1.5 s|AUTO 1|AUTO 2", "Los AUTO sueltan los golpes rápido y lo sostenido despacio." },
            { C::lineal, "GANANCIA", "dB", 0, 20, 0, "", "Recupera lo que bajó el compresor." },
            { C::limite, "LÍMITE", "", 0, 1, 15.5, "", "Un limitador aparte en el mismo puente: agarra los picos que se escapan." },
            { C::corte, "FILTRO S/C", "", 0, 1, 90, "", "El detector no oye lo que está por debajo: así el 808 no manda." },
            { C::lineal, "MEZCLA", "%", 0, 1, 1, "", "Compresión en paralelo: 100 % es todo comprimido." } } } },
        { "cin", "TM-30", "Cinta de master", 2, "Una grabadora de media pulgada: redondea los picos, junta la mezcla y da ese grave que empuja.", { {
            { C::lineal, "GRABACIÓN", "dB", -12, 12, 0, "", "Cuánta señal entra a la cinta. El volumen se compensa solo: oyes la densidad, no el nivel." },
            { C::lineal, "SALIDA", "dB", -12, 12, 0, "", "Nivel de salida." },
            { C::lista, "VELOCIDAD", "", 0, 1, 1, "7.5 ips|15 ips|30 ips", "15 da más graves y cuerpo; 30 es más abierta y limpia; 7.5 es lo-fi." },
            { C::lista, "CINTA", "", 0, 1, 1, "A clásica|B moderna|C de alto nivel", "A satura antes, C aguanta más." },
            { C::lineal, "BIAS", "+-", -1, 1, 0, "", "A la izquierda más brillo y suciedad; a la derecha más oscura y limpia." },
            { C::lineal, "GRAVES", "+-", -1, 1, 0, "", "Agranda o aplana la joroba de graves del cabezal." },
            { C::lineal, "AGUDOS", "+-", -1, 1, 0, "", "Ajuste de agudos al leer la cinta." },
            { C::lineal, "FLUTTER", "", 0, 10, 1, "", "Vaivén del motor. Poco da vida; mucho suena a casete." },
            { C::lista, "SISEO", "", 0, 1, 0, "OFF|ON", "El soplido de la cinta. Normalmente apagado." } } } },
        { "tub", "TUB-3", "Armónicos a válvulas", 2, "Llena huecos con armónicos: calor de triodo, filo de pentodo y saturación en paralelo.", { {
            { C::lineal, "TRIODO", "", 0, 10, 3, "", "Armónicos pares: calor y grosor. El volumen se compensa solo." },
            { C::lineal, "PENTODO", "", 0, 10, 0, "", "Armónicos impares: filo, presencia y pegada." },
            { C::lineal, "PARALELO", "", 0, 10, 0, "", "Suma una válvula muy forzada por debajo de la señal limpia." },
            { C::lista, "FOCO", "", 0, 1, 1, "GRAVES|PLANO|AGUDOS", "Qué parte del sonido ensucia el PARALELO. En graves, el 808 se oye hasta en el celular." },
            { C::lineal, "AIRE", "", 0, 10, 0, "", "Repisa suave de agudos después de las válvulas." },
            { C::lineal, "SALIDA", "dB", -12, 12, 0, "", "Nivel de salida." },
            { C::lineal, "MEZCLA", "%", 0, 1, 1, "", "Cuánto del aparato se oye." } } } },
        { "mul", "MB-3", "Compresor de 3 bandas", 1, "Comprime graves, medios y agudos por separado: controla el 808 sin tocar la voz.", { {
            { C::logar, "CRUCE BAJO", "Hz", 60, 400, 130, "", "Dónde terminan los graves." },
            { C::logar, "CRUCE ALTO", "Hz", 1000, 10000, 4000, "", "Dónde empiezan los agudos." },
            { C::lineal, "UMBRAL GRAVES", "dB", -40, 0, -14, "", "Desde qué nivel aprieta los graves." },
            { C::lineal, "UMBRAL MEDIOS", "dB", -40, 0, -16, "", "Desde qué nivel aprieta los medios." },
            { C::lineal, "UMBRAL AGUDOS", "dB", -40, 0, -24, "", "Desde qué nivel aprieta los agudos." },
            { C::lineal, "NIVEL GRAVES", "dB", -6, 6, 0, "", "Volumen de los graves." },
            { C::lineal, "NIVEL MEDIOS", "dB", -6, 6, 0, "", "Volumen de los medios." },
            { C::lineal, "NIVEL AGUDOS", "dB", -6, 6, 0, "", "Volumen de los agudos." },
            { C::logar, "RELACIÓN", ":1", 1.2, 6, 2, "", "Cuánto aprieta en las tres bandas." },
            { C::lineal, "VELOCIDAD", "", 0, 1, 0.5, "", "A la izquierda lento y suave; a la derecha rápido y firme." },
            { C::lineal, "MEZCLA", "%", 0, 1, 1, "", "Compresión en paralelo: 100 % es todo comprimido." } } } },
    } };
    return F[(size_t) std::clamp (tipo, 0, (int) kTipos - 1)];
}
inline int tipoDe (const std::string& clave) { for (int i = 0; i < kTipos; ++i) if (clave == ficha (i).clave) return i; return 0; }
} // namespace tfr
