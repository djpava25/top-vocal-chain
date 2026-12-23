#pragma once
// TOP 3A 2: nivelador optico de estado solido, resuelto como circuito y en VOLTIOS (0 VU = +4 dBu = 1.737 V de pico).
//
//   entrada -> trafo -> [ divisor optico ] -> previo clase A -+-> GANANCIA -> amplificador de linea -> trafo de salida
//                            ^                                |
//        fotorresistencia <- panel de luz <- autotrafo <- excitador <- contorno <- REDUCCION     (realimentacion)
//
// Lo que manda en el sonido es la celula:
//  * El panel electroluminiscente no enciende en proporcion: su brillo sigue exp(-c / raiz(V)). De ahi salen, sin
//    ningun parametro de "ratio", la rodilla blanda y una relacion que cambia con el nivel.
//  * La fotorresistencia gana conductancia con la luz y la pierde por recombinacion (n^2): por eso ataca rapido con un
//    pico grande y despacio con uno chico, y suelta en dos tiempos.
//  * Tres trampas de carga (rapida, media y lenta) son su memoria: despues de comprimir mucho rato, suelta mas despacio.
//  * La GANANCIA va despues de la toma de la cadena lateral: moverla nunca cambia cuanto comprime.
#include <atomic>
#include "Vec2.h"

namespace t3a
{
constexpr double kVU = 1.7368;      // V de pico de un tono a 0 VU

// ------------------------------------------------------------------ controles suaves
struct Liso       // valor que persigue a su destino en unos 20 ms
{
    double v = 0, to = 0, a = 0.001;
    void prepara (double fs, double ms = 12.0) { a = 1.0 - std::exp (-1.0 / (ms * 0.001 * fs)); }
    void pon (double x, bool salta = false) { to = x; if (salta) v = x; }
    inline double paso() { v += (to - v) * a; return v; }
};

// ------------------------------------------------------------------ filtros
struct Coef { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
// de H(s) = (B2 s^2 + B1 s + B0) / (A2 s^2 + A1 s + A0), con s en rad/s, por la bilineal ajustada en 'hz'
inline Coef bilineal (double fs, double hz, double B2, double B1, double B0, double A2, double A1, double A0)
{
    hz = std::min (hz, 0.47 * fs); const double w = 2 * kPi * hz, k = w / std::tan (w / (2 * fs)), k2 = k * k, n = 1.0 / (A2 * k2 + A1 * k + A0);
    return { (B2 * k2 + B1 * k + B0) * n, 2 * (B0 - B2 * k2) * n, (B2 * k2 - B1 * k + B0) * n, 2 * (A0 - A2 * k2) * n, (A2 * k2 - A1 * k + A0) * n };
}
class Bicuad      // forma directa 1: sus estados son senal, asi que las perillas se mueven sin ruido
{
public:
    void prepara (double fs) { pasos = std::max (1, (int) (0.018 * fs)); }
    void limpia() { x1 = x2 = y1 = y2 = V2 (0.0); }
    void pon (const Coef& k, bool salta = false)
    {
        t = { V2 (k.b0), V2 (k.b1), V2 (k.b2), V2 (k.a1), V2 (k.a2) }; if (salta) { c = t; quedan = 0; return; }
        quedan = pasos; const V2 q (1.0 / pasos); d.b0 = (t.b0 - c.b0) * q; d.b1 = (t.b1 - c.b1) * q; d.b2 = (t.b2 - c.b2) * q; d.a1 = (t.a1 - c.a1) * q; d.a2 = (t.a2 - c.a2) * q;
    }
    inline V2 paso (V2 x)
    {
        if (quedan > 0) { if (--quedan == 0) c = t; else { c.b0 += d.b0; c.b1 += d.b1; c.b2 += d.b2; c.a1 += d.a1; c.a2 += d.a2; } }
        const V2 y = c.b0 * x + c.b1 * x1 + c.b2 * x2 - c.a1 * y1 - c.a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y;
    }
private:
    struct K { V2 b0 { 1.0 }, b1 { 0.0 }, b2 { 0.0 }, a1 { 0.0 }, a2 { 0.0 }; };
    K c, t, d; int quedan = 0, pasos = 1; V2 x1 { 0.0 }, x2 { 0.0 }, y1 { 0.0 }, y2 { 0.0 };
};

// ------------------------------------------------------------------ transformador
// El nucleo guarda FLUJO (la integral de la tension): los graves lo llenan antes que los agudos, y la corriente que pide
// crece de golpe cerca de la saturacion. Tambien tiene friccion magnetica: un poco de memoria que tine lo suave.
class Trafo
{
public:
    // sat: flujo (V.s) donde aprieta; hp: corte por la inductancia; mem: friccion
    void prepara (double fs, double sat, double hp, double fric) { T = 1.0 / fs; inv = 1.0 / sat; w0 = 2 * kPi * hp; mem = fric; coer = 0.060 * sat; limpia(); }
    void limpia() { fl = fr = V2 (0.0); }
    inline V2 paso (V2 x)
    {
        // corriente magnetizante ~ flujo (1 + a u^2 + b u^6), mas la friccion (operador de juego)
        const V2 u = fl * V2 (inv), u2 = u * u;
        fr = vmin (vmax (fr, fl - V2 (coer)), fl + V2 (coer));
        const V2 v = x - (fl * V2 (w0) * (V2 (1.0) + u2 * (V2 (0.9) + u2 * u2 * V2 (2.6))) + (fl - fr) * V2 (mem / coer));
        fl = vclamp (fl + v * V2 (T), V2 (-3.0 / inv), V2 (3.0 / inv)); return v;
    }
private:
    double T = 1.0 / 192000, inv = 10, w0 = 5, mem = 0.002, coer = 0.004; V2 fl { 0.0 }, fr { 0.0 };
};

// ------------------------------------------------------------------ amplificador de clase A / AB con mucha realimentacion
// Casi recto hasta el techo de su fuente, y ahi dobla con ganas. a2: la pizca de asimetria (2do armonico).
struct Ampli
{
    double a2 = 0, techo = 14.5;
    inline V2 paso (V2 x) const
    {
        const V2 w = x + x * x * V2 (a2), q = w * V2 (1.0 / techo), q2 = q * q, q4 = q2 * q2;
        return w / vsqrt (vsqrt (vsqrt (V2 (1.0) + q4 * q4)));
    }
};

// ------------------------------------------------------------------ red de 90 grados (error < 0.6 grados de 10 Hz a 30 kHz)
class Cuadratura
{
public:
    void prepara (double fs)
    {
        static const double pa[] { 15.3109, 84.0034, 422.6165, 2120.5145, 10817.5986, 96320.9937 }, pb[] { 4.1528, 36.9768, 188.6335, 946.4847, 4761.7129, 26125.1361 };
        for (int i = 0; i < 6; ++i) { const double t = kPi * pa[i] / fs, u = kPi * pb[i] / fs; ca[i] = (t - 1) / (t + 1); cb[i] = (u - 1) / (u + 1); } limpia();
    }
    void limpia() { for (int i = 0; i <= 6; ++i) za[i] = zb[i] = V2 (0.0); }
    inline void paso (V2 x, V2& a, V2& b)
    {   // y[k] = c (x[k] - y[k-1]) + x[k-1] en cadena: el estado de entrada de una etapa es el de salida de la anterior
        a = b = x;
        for (int i = 0; i < 6; ++i) { const V2 y = V2 (ca[i]) * (a - za[i + 1]) + za[i]; za[i] = a; a = y; } za[6] = a;
        for (int i = 0; i < 6; ++i) { const V2 y = V2 (cb[i]) * (b - zb[i + 1]) + zb[i]; zb[i] = b; b = y; } zb[6] = b;
    }
private:
    double ca[6] {}, cb[6] {}; V2 za[7], zb[7];
};

// ------------------------------------------------------------------ la celula: panel de luz + fotorresistencia
struct FichaCelula
{
    // ajustada con las cifras publicadas del aparato (ver tests/Top3ATest.cpp)
    double beta = 1.3374, tauR = 0.12231, c[3] { 0.3128, 2.2682, 0.0645 }, N[3] { 1.3865, 3.4757, 21.3188 }, e[3] { 6.5219, 3.5213, 0.2360 }, cEL = 25.35, nMax = 60.2;
    double parpadeo = 0.40;      // cuanto se nota en la luz cada semiciclo de la senal
    double fosforo = 0.00025;    // s
};
class Celula
{
public:
    static constexpr double Vmax = 120.0;
    void prepara (double fs, const FichaCelula& f)
    {
        k = f; dt = 1.0 / fs; kap = (k.beta * k.nMax * k.nMax + k.nMax / k.tauR) * std::exp (k.cEL / std::sqrt (Vmax)); af = 1.0 - std::exp (-dt / k.fosforo); dl = dt * kPaso; limpia();
    }
    void limpia() { n = luz = V2 (0.0); for (auto& q : m) q = V2 (0.0); cuenta = 0; trampas(); }
    // V: tension eficaz del panel (envolvente con su parpadeo). Devuelve la conductancia n: la ganancia es 1 / (1 + n)
    inline V2 paso (V2 V, double enlace)
    {
        V2 L (0.0);
        if (V.top() > 0.5) { const V2 q = V2 (-k.cEL) / vsqrt (vmax (V, V2 (0.3))); L = V2 (fexp (q.l()), fexp (q.r())); }
        L += (L.swapped() - L) * V2 (0.5 * enlace);      // ENLACE: las dos luces alumbran a las dos celulas
        luz += (L - luz) * V2 (af);
        n = (n + V2 (dt) * (V2 (kap) * luz + vuelve)) / (V2 (1.0) + V2 (dt) * (V2 (k.beta) * n + pierde));
        if (++cuenta >= kPaso) { cuenta = 0; trampas(); }
        return n;
    }
    V2 conductancia() const { return n; }
    V2 brillo() const { return luz * V2 (std::exp (k.cEL / std::sqrt (Vmax))); }      // 0..1
    FichaCelula k;
private:
    static constexpr int kPaso = 16;      // las trampas son lentas: basta moverlas cada 83 microsegundos
    void trampas()
    {
        vuelve = V2 (0.0); pierde = V2 (1.0 / k.tauR);
        for (int i = 0; i < 3; ++i) { const V2 c = V2 (k.c[i]) * n; m[i] = (m[i] + V2 (dl * k.N[i]) * c) / (V2 (1.0) + V2 (dl) * (c + V2 (k.e[i]))); vuelve += V2 (k.e[i]) * m[i]; pierde += V2 (k.c[i]) * (V2 (k.N[i]) - m[i]); }
    }
    double dt = 1.0 / 192000, kap = 1, af = 0.02, dl = 1; int cuenta = 0; V2 n { 0.0 }, luz { 0.0 }, m[3], vuelve { 0.0 }, pierde { 0.6 };
};

// ------------------------------------------------------------------ perillas
inline double curvaPot (double t, double b) { t = clampd (t, 0.0, 1.0); return (std::pow (b, t) - 1.0) / (b - 1.0); }
inline double ganLin (double k) { return dbToGain (30.0) * curvaPot (k / 10.0, 200.0); }                 // hasta +30 dB; unidad cerca de 3.75
inline double ganPerilla (double lin) { return 10.0 * std::log (1.0 + std::max (0.0, lin) / dbToGain (30.0) * 199.0) / std::log (200.0); }
inline double redLin (double k) { return curvaPot (k / 10.0, 4.68); }
inline double enfasisDb (double k) { return 1.7 * clampd (k, 0.0, 10.0); }                               // refuerzo de la cadena lateral en 15 kHz

struct Ajustes
{
    double ganancia = 4, reduccion = 4, enfasis = 0, graves = 0, cal = -18; bool limita = false, enlace = true;
    bool operator== (const Ajustes& o) const { return ganancia == o.ganancia && reduccion == o.reduccion && enfasis == o.enfasis && graves == o.graves && cal == o.cal && limita == o.limita && enlace == o.enlace; }
};

// ------------------------------------------------------------------ el aparato
class Nivelador
{
public:
    static constexpr double kPanel = 17.57;      // V de panel por V de linea con REDUCCION en 10 (umbral: 1 dB con -10 dBu)
    static constexpr double kLimite = 0.165;     // LIMIT: parte de la entrada que va directa a la cadena lateral
    double panel = kPanel, limite = kLimite, kcds = 0.010, kcon = 0.0038;

    void prepara (double rate)
    {
        fs = rate; te.prepara (fs, 0.085, 1.0, 0.0030); ts.prepara (fs, 0.135, 0.75, 0.0020); previo.a2 = 1.7e-4; previo.techo = 14.5; linea.a2 = 6.0e-5; linea.techo = 25.0;
        for (auto* b : { &hpE, &hpP, &salida, &contorno, &graves, &banda }) b->prepara (fs);
        auto w = [] (double f) { return 2 * kPi * f; };
        hpE.pon (bilineal (fs, 5, 1, 0, 0, 1, w (5) * 1.4, w (5) * w (5)), true); hpP.pon (bilineal (fs, 3, 0, 1, 0, 0, 1, w (3)), true);
        salida.pon (bilineal (fs, 20000, 0, 0, w (56000) * w (56000), 1, w (56000) / 0.86, w (56000) * w (56000)), true);
        banda.pon (bilineal (fs, 14000, 0, w (14000), 0, 1, w (14000) + w (25), w (14000) * w (25)), true);      // autotrafo del panel (25 Hz) y su capacidad (14 kHz)
        cuad.prepara (fs); cel.prepara (fs, ficha); for (auto* l : { &kv, &gan, &red, &lim, &enl }) l->prepara (fs, l == &kv ? 30 : 12); limpia();
    }
    void limpia() { te.limpia(); ts.limpia(); for (auto* b : { &hpE, &hpP, &salida, &contorno, &graves, &banda }) b->limpia(); cuad.limpia(); cel.limpia(); nn = V2 (0.0); }
    void pon (const Ajustes& a, bool salta = false)
    {
        kv.pon (kVU / dbToGain (a.cal), salta); gan.pon (ganLin (a.ganancia), salta); red.pon (redLin (a.reduccion) * panel, salta); lim.pon (a.limita ? limite : 0.0, salta); enl.pon (a.enlace ? 1.0 : 0.0, salta);
        if (salta || a.enfasis != ve)
        {   // contorno del panel de atras: 1 + a (s 75us) / (1 + s Tp)
            ve = a.enfasis; const double k = std::sqrt (std::max (0.0, (std::pow (10.0, 0.1 * enfasisDb (ve)) - 1.0) / 49.97)), T = 75.0e-6, Tp = 5.3e-6; contorno.pon (bilineal (fs, 12000, 0, Tp + k * T, 1, 0, Tp, 1), salta);
        }
        if (salta || a.graves != vg) { vg = a.graves; const double f = 2 * kPi * std::max (1.0, vg); graves.pon (vg < 5.0 ? Coef() : bilineal (fs, vg, 1, 0, 0, 1, f / 0.65, f * f), salta); }
    }
    // x en unidades de la pista (1 = 0 dBFS); sale igual
    void procesa (V2* x, int cuantas)
    {
        V2 mx (0.0), ml (0.0); const V2 ka (1.0 + cel.k.parpadeo), kb (1.0 - cel.k.parpadeo);
        for (int i = 0; i < cuantas; ++i)
        {
            const double v = kv.paso(); const V2 u = te.paso (hpE.paso (x[i] * V2 (v)));
            // divisor: la fotorresistencia no es una resistencia perfecta. Baja un poco con la tension que ve (3er armonico) y sus
            // contactos conducen algo mejor en un sentido que en el otro (2do armonico). Solo se nota cuando comprime.
            const V2 y0 = u / (V2 (1.0) + nn), y1 = u / (V2 (1.0) + nn * (V2 (1.0) + y0 * (V2 (kcon) + V2 (kcds) * y0))), p = hpP.paso (previo.paso (y1));
            // cadena lateral
            V2 s = (p + u * V2 (lim.paso())) * V2 (red.paso()); s = contorno.paso (graves.paso (s)); s = banda.paso (s); V2 a, b; cuad.paso (s, a, b);
            V2 V = vsqrt (ka * a * a + kb * b * b); const V2 q = V * V2 (1.0 / Celula::Vmax), q2 = q * q; V = V / vsqrt (vsqrt (V2 (1.0) + q2 * q2));      // el excitador no da mas de 12 V: 120 en el panel
            nn = cel.paso (V, enl.paso()); mx = vmax (mx, nn); ml = vmax (ml, cel.brillo());
            // salida
            x[i] = salida.paso (ts.paso (linea.paso (p * V2 (gan.paso())))) * V2 (1.0 / v);
        }
        nMed = mx; luzMed = ml;
    }
    V2 reduccionDb() const { return V2 (gainToDb (1.0 + nMed.l()), gainToDb (1.0 + nMed.r())); }
    V2 luz() const { return luzMed; }
    V2 ahora() const { return nn; }
    FichaCelula ficha;
private:
    double fs = 192000, ve = -1, vg = -1; Trafo te, ts; Ampli previo, linea; Bicuad hpE, hpP, salida, contorno, graves, banda; Cuadratura cuad; Celula cel; Liso kv, gan, red, lim, enl; V2 nn { 0.0 }, nMed { 0.0 }, luzMed { 0.0 };
};
} // namespace t3a
