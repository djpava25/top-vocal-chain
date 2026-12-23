#pragma once
// Bloques con los que se arman los aparatos: filtros analogicos, redes de bobinas y condensadores resueltas como
// circuito, transformadores con nucleo de verdad y valvulas calculadas con su curva de placa.
// Todo trabaja en VOLTIOS de linea: 0 VU = +4 dBu = 1.737 V de pico en un tono.
#include "Vec2.h"

namespace tfr
{
constexpr double kVU = 1.7368;      // V de pico de un tono a 0 VU

// ------------------------------------------------------------------ controles suaves
struct Rampa      // encendido y apagado sin chasquido
{
    double v = 0, to = 0, st = 0;
    void prepara (double fs, double ms = 30.0) { st = 1.0 / (ms * 0.001 * fs); }
    void salta (bool b) { v = to = b ? 1.0 : 0.0; }
    void pon (bool b) { to = b ? 1.0 : 0.0; }
    bool quieta() const { return v == to; }
    bool cero() const { return v == 0.0 && to == 0.0; }
    inline double paso() { if (v < to) v = std::min (to, v + st); else if (v > to) v = std::max (to, v - st); return v * v * (3.0 - 2.0 * v); }
};
struct Liso       // valor que persigue a su destino en unos 20 ms
{
    double v = 0, to = 0, a = 0.001;
    void prepara (double fs, double ms = 12.0) { a = 1.0 - std::exp (-1.0 / (ms * 0.001 * fs)); }
    void pon (double x) { to = x; }
    void salta (double x) { v = to = x; }
    inline double paso() { v += (to - v) * a; return v; }
};
inline double polo (double fs, double seg) { return 1.0 - std::exp (-1.0 / (std::max (1.0e-6, seg) * fs)); }

// ------------------------------------------------------------------ filtros de 2do orden
struct Coef { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
namespace filtro
{
// de H(s) = (B2 s^2 + B1 s + B0) / (A2 s^2 + A1 s + A0), con s en rad/s, por la bilineal ajustada en 'hz'
inline Coef bilineal (double fs, double hz, double B2, double B1, double B0, double A2, double A1, double A0)
{
    hz = std::min (hz, 0.47 * fs); const double w = 2 * kPi * hz, k = w / std::tan (w / (2 * fs)), k2 = k * k, n = 1.0 / (A2 * k2 + A1 * k + A0);
    return { (B2 * k2 + B1 * k + B0) * n, 2 * (B0 - B2 * k2) * n, (B2 * k2 - B1 * k + B0) * n, 2 * (A0 - A2 * k2) * n, (A2 * k2 - A1 * k + A0) * n };
}
inline Coef campana (double fs, double f, double db, double q) { const double w = 2 * kPi * f, A = std::pow (10.0, db / 40.0); return bilineal (fs, f, 1, w * A / q, w * w, 1, w / (A * q), w * w); }
inline Coef pasaAltos2 (double fs, double f, double q = 0.70710678) { const double w = 2 * kPi * f; return bilineal (fs, f, 1, 0, 0, 1, w / q, w * w); }
inline Coef pasaBajos2 (double fs, double f, double q = 0.70710678) { const double w = 2 * kPi * f; return bilineal (fs, f, 0, 0, w * w, 1, w / q, w * w); }
inline Coef pasaAltos1 (double fs, double f) { const double w = 2 * kPi * f; return bilineal (fs, f, 0, 1, 0, 0, 1, w); }
inline Coef pasaBajos1 (double fs, double f) { const double w = 2 * kPi * f; return bilineal (fs, f, 0, 0, w, 0, 1, w); }
// repisas de primer orden: la mitad de los dB cae justo en f (curva de tono clasica, muy ancha)
inline Coef repisaBaja1 (double fs, double f, double db) { const double w = 2 * kPi * f, g = std::pow (10.0, db / 40.0); return bilineal (fs, f, 0, 1, w * g, 0, 1, w / g); }
inline Coef repisaAlta1 (double fs, double f, double db) { const double w = 2 * kPi * f, g = std::pow (10.0, db / 40.0); return bilineal (fs, f, 0, g, w, 0, 1 / g, w); }
// repisas de segundo orden (q = 0.5..0.9)
inline Coef repisaBaja2 (double fs, double f, double db, double q) { const double w = 2 * kPi * f, A = std::pow (10.0, db / 40.0), s = std::sqrt (A); return bilineal (fs, f, 1, w * s / q, w * w * A, 1, w / (s * q), w * w / A); }
inline Coef repisaAlta2 (double fs, double f, double db, double q) { const double w = 2 * kPi * f, A = std::pow (10.0, db / 40.0), s = std::sqrt (A); return bilineal (fs, f, A, w * s / q, w * w, 1 / A, w / (s * q), w * w); }
} // namespace filtro

class Bicuad      // forma directa 1: sus estados son senal, asi que las perillas se mueven sin ruido
{
public:
    void prepara (double fs) { pasos = std::max (1, (int) (0.018 * fs)); }
    void limpia() { x1 = x2 = y1 = y2 = V2 (0.0); }
    void salta (const Coef& L, const Coef& R) { carga (t, L, R); c = t; quedan = 0; }
    void salta (const Coef& k) { salta (k, k); }
    void pon (const Coef& L, const Coef& R) { carga (t, L, R); quedan = pasos; const V2 k (1.0 / pasos); d.b0 = (t.b0 - c.b0) * k; d.b1 = (t.b1 - c.b1) * k; d.b2 = (t.b2 - c.b2) * k; d.a1 = (t.a1 - c.a1) * k; d.a2 = (t.a2 - c.a2) * k; }
    void pon (const Coef& k) { pon (k, k); }
    inline V2 paso (V2 x)
    {
        if (quedan > 0) { if (--quedan == 0) c = t; else { c.b0 += d.b0; c.b1 += d.b1; c.b2 += d.b2; c.a1 += d.a1; c.a2 += d.a2; } }
        const V2 y = c.b0 * x + c.b1 * x1 + c.b2 * x2 - c.a1 * y1 - c.a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y;
    }
private:
    struct K { V2 b0 { 1.0 }, b1 { 0.0 }, b2 { 0.0 }, a1 { 0.0 }, a2 { 0.0 }; };
    static void carga (K& k, const Coef& L, const Coef& R) { k.b0 = V2 (L.b0, R.b0); k.b1 = V2 (L.b1, R.b1); k.b2 = V2 (L.b2, R.b2); k.a1 = V2 (L.a1, R.a1); k.a2 = V2 (L.a2, R.a2); }
    K c, t, d; int quedan = 0, pasos = 1; V2 x1 { 0.0 }, x2 { 0.0 }, y1 { 0.0 }, y2 { 0.0 };
};

struct Polo1      // paso bajo de un polo, barato
{
    V2 z { 0.0 }; double a = 0.1;
    void prepara (double fs, double hz) { a = 1.0 - std::exp (-2 * kPi * hz / fs); }
    void limpia() { z = V2 (0.0); }
    inline V2 bajo (V2 x) { z += (x - z) * V2 (a); return z; }
    inline V2 alto (V2 x) { return x - bajo (x); }
};

// ------------------------------------------------------------------ redes pasivas como circuito
// Resuelve R, L y C por nodos y deja la red lista como matriz de estado (tension de cada condensador y corriente de cada
// bobina). Se integra por trapecios; al mover una perilla la matriz se desliza muestra a muestra. No pide memoria.
class Circuito
{
public:
    // nodo 0 = masa, nodo 1 = entrada
    void nuevo() { n = 2; nr = nc = nl = 0; }
    int nodo() { return n++; }
    void R (int a, int b, double v) { rs[nr++] = { a, b, std::max (v, 1.0e-3) }; }
    void C (int a, int b, double v) { cs[nc++] = { a, b, v }; }
    void L (int a, int b, double v) { ls[nl++] = { a, b, v }; }
    // A, B, C, D continuas: dx/dt = A x + B u ; y = Cq x + D u  (salida: tension del nodo 'sal')
    template <int N> void ecuaciones (int sal, double (&A)[N][N], double (&B)[N], double (&Cq)[N], double& D) const
    {
        const int m = n - 2 + nc, rhs = nc + nl + 1;      // incognitas: nodos libres y corriente de cada C
        double M[kM][kM] = {}, X[kM][kE + 1] = {};
        for (int k = 0; k < nr; ++k)
        {
            const int a = rs[k].a, b = rs[k].b; const double g = 1.0 / rs[k].v;
            if (a >= 2) M[a - 2][a - 2] += g;
            if (b >= 2) M[b - 2][b - 2] += g;
            if (a >= 2 && b >= 2) { M[a - 2][b - 2] -= g; M[b - 2][a - 2] -= g; }
            if (a >= 2 && b == 1) X[a - 2][rhs - 1] += g;
            if (b >= 2 && a == 1) X[b - 2][rhs - 1] += g;
        }
        for (int k = 0; k < nc; ++k)
        {   // C: fuente de tension v_k entre a y b, con su corriente de incognita
            const int a = cs[k].a, b = cs[k].b, f = n - 2 + k;
            if (a >= 2) { M[a - 2][f] += 1; M[f][a - 2] += 1; } else if (a == 1) X[f][rhs - 1] -= 1;
            if (b >= 2) { M[b - 2][f] -= 1; M[f][b - 2] -= 1; } else if (b == 1) X[f][rhs - 1] += 1;
            X[f][k] += 1;
        }
        for (int k = 0; k < nl; ++k) { if (ls[k].a >= 2) X[ls[k].a - 2][nc + k] -= 1; if (ls[k].b >= 2) X[ls[k].b - 2][nc + k] += 1; }
        for (int c = 0; c < m; ++c)      // eliminacion con pivote
        {
            int p = c; for (int i = c + 1; i < m; ++i) if (std::abs (M[i][c]) > std::abs (M[p][c])) p = i;
            if (p != c) { for (int j = 0; j < m; ++j) std::swap (M[p][j], M[c][j]); for (int k = 0; k < rhs; ++k) std::swap (X[p][k], X[c][k]); }
            const double q = 1.0 / M[c][c];
            for (int i = 0; i < m; ++i) if (i != c && M[i][c] != 0) { const double f = M[i][c] * q; for (int j = c; j < m; ++j) M[i][j] -= f * M[c][j]; for (int k = 0; k < rhs; ++k) X[i][k] -= f * X[c][k]; }
            for (int j = c; j < m; ++j) M[c][j] *= q;
            for (int k = 0; k < rhs; ++k) X[c][k] *= q;
        }
        auto vn = [&] (int nd, int k) { return nd == 0 ? 0.0 : (nd == 1 ? (k == rhs - 1 ? 1.0 : 0.0) : X[nd - 2][k]); };
        for (int i = 0; i < N; ++i) { for (int j = 0; j < N; ++j) A[i][j] = 0; B[i] = Cq[i] = 0; }
        for (int i = 0; i < nc + nl; ++i)
        {
            for (int k = 0; k < rhs; ++k) { const double d = i < nc ? X[n - 2 + i][k] / cs[i].v : (vn (ls[i - nc].a, k) - vn (ls[i - nc].b, k)) / ls[i - nc].v; if (k < rhs - 1) A[i][k] = d; else B[i] = d; }
            Cq[i] = vn (sal, i);
        }
        D = vn (sal, rhs - 1);
        // estados en unidades de energia (v raiz(C), i raiz(L)): asi la red es una contraccion y cualquier punto intermedio
        // entre dos posiciones de las perillas tambien es estable
        double e[kE]; for (int i = 0; i < nc + nl; ++i) e[i] = std::sqrt (i < nc ? cs[i].v : ls[i - nc].v);
        for (int i = 0; i < nc + nl; ++i) { for (int k = 0; k < nc + nl; ++k) A[i][k] *= e[i] / e[k]; B[i] *= e[i]; Cq[i] /= e[i]; }
    }
private:
    static constexpr int kE = 10, kM = 16;
    struct E { int a, b; double v; };
    int n = 2, nr = 0, nc = 0, nl = 0; E rs[20], cs[kE], ls[kE];
};

template <int N>
class Red         // la red corriendo: x+ = Ad x + Bd (u + u_antes)
{
public:
    void prepara (double sr) { fs = sr; pasos = std::max (1, (int) (0.020 * sr)); limpia(); }
    void limpia() { for (auto& q : x) q = V2 (0.0); u1 = V2 (0.0); }
    void destino (int canal, const double (&A)[N][N], const double (&B)[N], const double (&C)[N], double D)
    {
        const double h = 0.5 / fs; double M[N][2 * N + 1];
        for (int i = 0; i < N; ++i) { for (int j = 0; j < N; ++j) { M[i][j] = (i == j ? 1.0 : 0.0) - h * A[i][j]; M[i][N + j] = (i == j ? 1.0 : 0.0) + h * A[i][j]; } M[i][2 * N] = h * B[i]; }
        for (int c = 0; c < N; ++c)
        {
            int p = c; for (int i = c + 1; i < N; ++i) if (std::abs (M[i][c]) > std::abs (M[p][c])) p = i;
            if (p != c) for (int j = 0; j <= 2 * N; ++j) std::swap (M[p][j], M[c][j]);
            const double q = 1.0 / M[c][c]; for (int j = c; j <= 2 * N; ++j) M[c][j] *= q;
            for (int i = 0; i < N; ++i) if (i != c && M[i][c] != 0) { const double f = M[i][c]; for (int j = c; j <= 2 * N; ++j) M[i][j] -= f * M[c][j]; }
        }
        for (int i = 0; i < N; ++i) { for (int j = 0; j < N; ++j) pon (t.A[i][j], canal, M[i][N + j]); pon (t.B[i], canal, M[i][2 * N]); pon (t.C[i], canal, C[i]); } pon (t.D, canal, D);
    }
    void salta() { c = t; quedan = 0; }
    bool quieta() const { return quedan == 0; }
    void desliza() { quedan = pasos; const V2 k (1.0 / pasos); for (int i = 0; i < kN; ++i) d.todo()[i] = (t.todo()[i] - c.todo()[i]) * k; }
    inline V2 paso (V2 u)
    {
        if (quedan > 0) { if (--quedan == 0) c = t; else for (int i = 0; i < kN; ++i) c.todo()[i] += d.todo()[i]; }
        const V2 s = u + u1; u1 = u; V2 y = c.D * u; V2 nx[N];
        for (int i = 0; i < N; ++i) { V2 a = c.B[i] * s; for (int j = 0; j < N; ++j) a += c.A[i][j] * x[j]; nx[i] = a; }
        for (int i = 0; i < N; ++i) { x[i] = nx[i]; y += c.C[i] * nx[i]; } return y;
    }
private:
    static void pon (V2& q, int canal, double v) { q = canal == 0 ? V2 (v, q.r()) : V2 (q.l(), v); }
    struct K { V2 A[N][N], B[N], C[N], D; V2* todo() { return &A[0][0]; } K() { for (int i = 0; i < kN; ++i) todo()[i] = V2 (0.0); } };
    static constexpr int kN = N * N + 2 * N + 1;
    double fs = 192000; int pasos = 1, quedan = 0; K c, t, d; V2 x[N], u1 { 0.0 };
};

// ------------------------------------------------------------------ transformador
// El nucleo guarda FLUJO (la integral de la tension): los graves lo llenan antes que los agudos, y la corriente que pide
// crece de golpe cerca de la saturacion. Tambien tiene friccion magnetica: un poco de memoria que tine lo suave.
class Trafo
{
public:
    enum Nucleo { niquel, hierro, acero };
    void prepara (double sr) { T = 1.0 / sr; fs = sr; pon (nuc, esc); limpia(); }
    void limpia() { fl = fr = z1 = z2 = V2 (0.0); }
    // 'escala' > 1: nucleo mas chico (satura antes)
    void pon (Nucleo n, double escala = 1.0)
    {
        nuc = n; esc = escala; double sat, hp, hz;
        // sat: flujo (V.s) donde aprieta; hp: corte por la inductancia; mem: friccion; hz: por donde se van los agudos
        if (n == niquel)      { sat = 0.150; hp = 0.55; mem = 0.0011; hz = 95000; }
        else if (n == hierro) { sat = 0.092; hp = 1.10; mem = 0.0030; hz = 72000; }
        else                  { sat = 0.062; hp = 1.90; mem = 0.0062; hz = 52000; }
        inv = escala / sat; w0 = 2 * kPi * hp; coer = 0.060 * sat / escala; hf = 1.0 - std::exp (-2 * kPi * hz / fs);
    }
    inline V2 paso (V2 x)
    {
        // corriente magnetizante ~ flujo (1 + a u^2 + b u^6), mas la friccion (operador de juego)
        const V2 u = fl * V2 (inv), u2 = u * u;
        fr = vmin (vmax (fr, fl - V2 (coer)), fl + V2 (coer));
        const V2 im = fl * V2 (w0) * (V2 (1.0) + u2 * (V2 (0.9) + u2 * u2 * V2 (2.6))) + (fl - fr) * V2 (mem / coer);
        const V2 v = x - im; fl = vclamp (fl + v * V2 (T), V2 (-3.0 / inv), V2 (3.0 / inv));
        z1 += (v - z1) * V2 (hf); return z1;
    }
private:
    double T = 1.0 / 192000, fs = 192000, inv = 10, w0 = 5, mem = 0.002, coer = 0.004, hf = 0.9, esc = 1.0; Nucleo nuc = niquel; V2 fl { 0.0 }, fr { 0.0 }, z1 { 0.0 }, z2 { 0.0 };
};

// ------------------------------------------------------------------ valvulas
// Tabla de una etapa: se resuelve la recta de carga con la ecuacion de placa y se guarda la salida normalizada
// (pendiente 1 en reposo) contra la tension de reja.
class TablaValvula
{
public:
    static constexpr int N = 2048; static constexpr double X = 8.0;      // reja de -8 a +8 V alrededor del reposo
    enum Tipo { triodo12AX7, triodo12AU7, pentodo };
    explicit TablaValvula (Tipo t, bool empuje = false, double desbalance = 0.0)
    {
        double Vb, Rp, vk;      // alimentacion, carga y tension de catodo en reposo
        if (t == triodo12AX7) { Vb = 300; Rp = 100000; vk = 1.45; } else if (t == triodo12AU7) { Vb = 280; Rp = 22000; vk = 6.2; } else { Vb = 280; Rp = 68000; vk = 1.66; }
        const double vx = t == triodo12AU7 ? 2.4 : 1.0;                 // la 12AU7 recorre mas reja
        auto placa = [&] (double vg) { double lo = 0.5, hi = Vb; for (int i = 0; i < 60; ++i) { const double m = 0.5 * (lo + hi); if ((Vb - m) / Rp > corriente (t, vg - vk, m)) lo = m; else hi = m; } return 0.5 * (lo + hi); };
        const double e = 1.0e-3, p0 = placa (0), g0 = (placa (-e) - placa (e)) / (2 * e);
        std::vector<double> crudo ((size_t) N + 4);
        auto uno = [&] (double v) { v *= vx; const double s = 0.16, d = (v - vk + 0.30) / s, sp = d > 40 ? d : std::log1p (std::exp (d)); return (p0 - placa (v - 0.97 * s * sp)) / (g0 * vx); };      // la reja positiva pide corriente y aplasta
        for (int i = 0; i < N + 4; ++i) { const double v = ((double) (i - 1) / N * 2.0 - 1.0) * X; crudo[(size_t) i] = empuje ? 0.5 * (uno (v) * (1.0 + desbalance) - uno (-v) * (1.0 - desbalance)) : uno (v); }
        const double y0 = val (crudo, 0.0), dy = (val (crudo, 0.01) - val (crudo, -0.01)) / 0.02;
        for (int i = 0; i < N + 4; ++i) y[(size_t) i] = (crudo[(size_t) i] - y0) / dy;
    }
    inline double de (double v) const { return val (y, v); }
    static const TablaValvula& ax7() { static const TablaValvula t (triodo12AX7); return t; }
    static const TablaValvula& linea() { static const TablaValvula t (triodo12AU7, true, 0.10); return t; }
    static const TablaValvula& pent() { static const TablaValvula t (pentodo); return t; }
private:
    static double corriente (Tipo t, double vg, double vp)
    {   // ecuaciones de Koren con los datos publicos de cada valvula
        if (t == pentodo) { const double mu = 40.8, ex = 1.35, kg = 2648, kp = 222, kvb = 4.7, vs = 140; const double e1 = vs / kp * std::log1p (std::exp (std::min (60.0, kp * (1.0 / mu + vg / vs)))); return e1 > 0 ? 2.0 * std::pow (e1, ex) / kg * std::atan (vp / kvb) : 0.0; }
        const bool x = t == triodo12AX7; const double mu = x ? 100 : 21.5, ex = x ? 1.4 : 1.3, kg = x ? 1060 : 1180, kp = x ? 600 : 84, kvb = 300;
        const double e1 = vp / kp * std::log1p (std::exp (std::min (60.0, kp * (1.0 / mu + vg / std::sqrt (kvb + vp * vp))))); return e1 > 0 ? 2.0 * std::pow (e1, ex) / kg : 0.0;
    }
    template <class T> static inline double val (const T& q, double v)
    {
        const double p = (clampd (v, -X + 0.01, X - 0.01) / X + 1.0) * 0.5 * N; const int i = (int) p; const double f = p - i; const double a = q[(size_t) i], b = q[(size_t) i + 1], c = q[(size_t) i + 2], d = q[(size_t) i + 3];
        return b + 0.5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)));
    }
    std::array<double, N + 4> y {};
};

class Etapa      // una etapa a valvulas con su catodo: si le entra mucho, el punto de reposo se corre
{
public:
    void prepara (double fs) { ac = polo (fs, 0.045); cor.prepara (fs, 3.0); limpia(); }
    void limpia() { cat = V2 (0.0); cor.limpia(); }
    void tabla (const TablaValvula& t) { tb = &t; }
    // g: voltios de reja por voltio de linea
    inline V2 paso (V2 x, double g, double polariza = 0.0)
    {
        const V2 u = x * V2 (g) - cat; const double l = tb->de (u.l() + polariza), r = tb->de (u.r() + polariza); const V2 y (l, r);
        cat += ((y - u) * V2 (-0.55) - cat) * V2 (ac); return cor.alto (y) * V2 (1.0 / g);
    }
private:
    const TablaValvula* tb = nullptr; double ac = 1.0e-4; V2 cat { 0.0 }; Polo1 cor;
};

// amplificador de clase A con transistores: curva apenas torcida (2do armonico) y techo suave
struct ClaseA
{
    double a2 = 0.0016, techo = 19.0; Polo1 cor;
    void prepara (double fs) { cor.prepara (fs, 1.6); }
    void limpia() { cor.limpia(); }
    inline V2 paso (V2 x)
    {
        const V2 u = x * V2 (1.0 / techo), w = u + u * u * V2 (a2 * techo), q = w * w;
        return cor.alto (w / vsqrt (vsqrt (V2 (1.0) + q * q)) * V2 (techo));
    }
};
} // namespace tfr
