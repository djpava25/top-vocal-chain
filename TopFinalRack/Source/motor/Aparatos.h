#pragma once
// Los aparatos del rack. Cada uno recibe los valores ya en sus unidades (dB, Hz, posiciones) y procesa voltios de linea.
#include "Nucleo.h"

namespace tfr
{
// Los umbrales en dB se cuentan desde 14 dB por encima de 0 VU. Van en voltios, no en digital: al mover el calibre
// (cuantos dBFS son 0 VU) todos los compresores del rack se acomodan juntos al volumen de la mezcla.
constexpr double kTecho = 8.7044;
class Aparato
{
public:
    virtual ~Aparato() = default;
    virtual void prepara (double fs, double fsBase) = 0;              // fs: frecuencia interna (sobremuestreada)
    virtual void limpia() = 0;
    virtual void pon (const float* v, bool salta) = 0;                // valores nuevos; salta = sin deslizar
    virtual void procesa (V2* x, int n) = 0;
    virtual int demora() const { return 0; }                          // muestras internas
    void escala (double voltiosPorPleno) { vfs = voltiosPorPleno; }   // cuantos voltios son 0 dBFS
    std::array<double, 4> med {};                                     // agujas: dB de compresion (el maximo del tramo) o VU
    virtual bool esVU() const { return false; }
protected:
    double vfs = 8.7;
};

inline V2 aMS (V2 x) { const double a = x.l(), b = x.r(); return { 0.5 * (a + b), 0.5 * (a - b) }; }
inline V2 deMS (V2 x) { const double m = x.l(), s = x.r(); return { m + s, m - s }; }
struct Mezcla { Liso w; void prepara (double fs) { w.prepara (fs, 10); } inline V2 paso (V2 seco, V2 mojado) { const double a = w.paso(); return seco + (mojado - seco) * V2 (a); } };
struct Ganancia { Liso g; void prepara (double fs) { g.prepara (fs, 10); } void pon (double db, bool s) { s ? g.salta (dbToGain (db)) : g.pon (dbToGain (db)); } inline V2 paso (V2 x) { return x * V2 (g.paso()); } };
// filtro del detector: para que el 808 no mande sobre todo lo demas
struct FiltroSC { Bicuad f; void prepara (double s) { fs = s; f.prepara (s); } void limpia() { f.limpia(); } void pon (double hz, bool salta) { const Coef c = hz < 21 ? Coef() : filtro::pasaAltos2 (fs, hz); salta ? f.salta (c) : f.pon (c); } inline V2 paso (V2 x) { return f.paso (x); } double fs = 192000; };
// diferencia real entre los dos canales: resistencias al 0.4 %, condensadores al 1 %
inline double tol (int canal, int pieza, double pct) { static const double q[8] { 0.55, -0.80, 0.35, 0.90, -0.60, -0.25, 0.75, -0.45 }; return 1.0 + (canal == 0 ? 0.5 : -0.5) * q[pieza & 7] * pct * 0.01; }

// ============================================================================================ MS-1  matriz M/S
class MatrizMS : public Aparato
{
public:
    void prepara (double fs, double) override { sr = fs; for (auto* f : { &hp, &ap }) f->prepara (fs); ent.prepara (fs); bal.prepara (fs, 10); anc.prepara (fs, 10); cen.prepara (fs, 10); tr.prepara (fs, 30); t1.pon (Trafo::acero, 1.25); t1.prepara (fs); t2.pon (Trafo::hierro, 1.3); t2.prepara (fs); limpia(); }
    void limpia() override { hp.limpia(); ap.limpia(); t1.limpia(); t2.limpia(); }
    void pon (const float* v, bool s) override
    {
        ent.pon (v[0], s); auto q = [s] (Liso& l, double x) { s ? l.salta (x) : l.pon (x); }; q (bal, v[1]); q (anc, v[3]); q (cen, dbToGain (v[5]));
        if (s || v[2] != u[2]) { const Coef c = v[2] < 21 ? Coef() : filtro::pasaAltos2 (sr, v[2]); s ? hp.salta (Coef(), c) : hp.pon (Coef(), c); }
        if (s || v[4] != u[4]) { const Coef c = v[4] < 0.02 ? Coef() : filtro::repisaAlta1 (sr, 4200, v[4]); s ? ap.salta (Coef(), c) : ap.pon (Coef(), c); }
        s ? tr.salta (v[6] > 0.5f) : tr.pon (v[6] > 0.5f); for (int i = 0; i < 7; ++i) u[(size_t) i] = v[i];
    }
    void procesa (V2* x, int n) override
    {
        for (int i = 0; i < n; ++i)
        {
            V2 y = ent.paso (x[i]); const double k = tr.paso(); if (k > 0) y += (t1.paso (y) - y) * V2 (k);
            y = aMS (y); y = ap.paso (hp.paso (y)); y *= V2 (cen.paso(), anc.paso()); y = deMS (y);
            const double b = bal.paso() * 0.5; if (std::abs (b) > 1.0e-6) y *= V2 (fdb (-b), fdb (b));
            if (k > 0) y += (t2.paso (y) - y) * V2 (k);
            x[i] = y;
        }
    }
private:
    double sr = 192000; Bicuad hp, ap; Ganancia ent; Liso bal, anc, cen; Rampa tr; Trafo t1, t2; std::array<float, 14> u {};
};

// ============================================================================================ PEQ-2  EQ pasiva de valvulas
class PasivoValvulas : public Aparato
{
public:
    void prepara (double fs, double) override { sr = fs; red.prepara (fs); e1.prepara (fs); e2.prepara (fs); e1.tabla (TablaValvula::ax7()); e2.tabla (TablaValvula::linea()); ti.pon (Trafo::niquel, 1.25); to.pon (Trafo::hierro, 1.0); ti.prepara (fs); to.prepara (fs); sal.prepara (fs); gr.prepara (fs, 25); limpia(); }
    void limpia() override { red.limpia(); e1.limpia(); e2.limpia(); ti.limpia(); to.limpia(); }
    void pon (const float* v, bool s) override
    {
        bool eq = s; for (int i = 0; i < 8; ++i) eq = eq || v[i] != u[(size_t) i];
        if (eq) { double A[5][5], B[5], C[5], D; for (int c = 0; c < 2; ++c) { arma (v, c, A, B, C, D); red.destino (c, A, B, C, D); } s ? red.salta() : red.desliza(); }
        const double g = 0.011 * dbToGain (v[8] * 3.75); s ? gr.salta (g) : gr.pon (g); sal.pon (v[9], s); for (int i = 0; i < 10; ++i) u[(size_t) i] = v[i];
    }
    void procesa (V2* x, int n) override
    {
        for (int i = 0; i < n; ++i)
        {
            V2 y = red.paso (ti.paso (x[i])) * V2 (15.4882); const double g = gr.paso();
            y = e1.paso (y, g); y = e2.paso (y, g * 1.7); x[i] = sal.paso (to.paso (y));
        }
    }
    // el circuito: potenciometro de realce de agudos con su serie L-C, atenuador de agudos, y la escalera de graves
    static void arma (const float* v, int canal, double (&A)[5][5], double (&B)[5], double (&C)[5], double& D)
    {
        static const double cb[4] { 2.2e-6, 1.1e-6, 560e-9, 330e-9 }, ca[3] { 270e-9, 135e-9, 68e-9 }, fh[7] { 3000, 4000, 5000, 8000, 10000, 12000, 16000 };
        const int iF = std::clamp ((int) (v[0] + 0.5f), 0, 3), iH = std::clamp ((int) (v[3] + 0.5f), 0, 6), iA = std::clamp ((int) (v[6] + 0.5f), 0, 2);
        auto tc = [canal] (int p) { return tol (canal, p, 1.0); }; auto tr_ = [canal] (int p) { return tol (canal, p + 3, 0.4); };
        const double lb = realceG (v[1] * 0.1) * 8200, la = atenuaG (v[2] * 0.1) * 110000, hb = realceA (v[5] * 0.1), ha = atenuaA (v[7] * 0.1), c1 = std::sqrt (1.0 / (12.0e6 * std::pow (2 * kPi * fh[iH], 2.0)));
        Circuito k; k.nuevo(); const int a = k.nodo(), b = k.nodo(), p = k.nodo(), q = k.nodo(), e = k.nodo(), f = k.nodo(), g = k.nodo(), d = k.nodo();
        k.R (1, a, (1.0 - hb) * 12000 * tr_ (0) + 1); k.R (a, b, hb * 12000 * tr_ (0) + 1);                                    // realce de agudos
        k.C (a, p, c1 * tc (0)); k.L (p, q, 12.0e6 * c1 * tc (1)); k.R (q, b, 390 + 3900 * std::pow (clampd (v[4] * 0.1, 0, 1), 1.4));      // serie L-C y ancho de banda
        k.R (b, e, (1.0 - ha) * 1000 * tr_ (1) + 1); k.R (e, d, ha * 1000 * tr_ (1) + 1); k.C (e, d, ca[iA] * tc (2));                       // atenuador de agudos
        k.R (b, f, la + 60); k.C (b, f, cb[iF] / 30.0 * tc (3)); k.R (f, g, 1000 * tr_ (2)); k.R (g, d, 10000 * tr_ (2));                    // atenuador de graves
        k.R (d, 0, lb + 1); k.C (d, 0, cb[iF] * tc (4));                                                                                      // realce de graves
        k.ecuaciones (g, A, B, C, D);
    }
    // recorrido de los potenciometros, elegido para que cada numero del panel reparta parejo los dB
    static double realceG (double t) { return (std::pow (10.0, 0.79 * t) - 1.0) / (std::pow (10.0, 0.79) - 1.0); }
    static double atenuaG (double t) { return (std::pow (10.0, 1.05 * t) - 1.0) / (std::pow (10.0, 1.05) - 1.0); }
    static double realceA (double t) { const double g = std::pow (10.0, 18.0 * t / 20.0); return clampd ((g - 1.0) / g * 1.143, 0, 1); }
    static double atenuaA (double t) { return 1.0 - std::pow (10.0, -20.0 * t / 20.0) * (1.0 - 0.1 * t) - 0.0 * t; }
private:
    double sr = 192000; Red<5> red; Etapa e1, e2; Trafo ti, to; Ganancia sal; Liso gr; std::array<float, 14> u {};
};

// ============================================================================================ LCR-3  EQ de bobinas en paralelo
// Las tres bandas cuelgan del mismo punto: dos realces en la misma zona no se suman, se reparten. Con poco realce la
// campana es ancha y se estrecha al subir, porque la propia ganancia es la resistencia que amortigua la bobina.
class Bobinas : public Aparato
{
public:
    void prepara (double fs, double) override { sr = fs; red.prepara (fs); e1.prepara (fs); e1.tabla (TablaValvula::linea()); e2.prepara (fs); e2.tabla (TablaValvula::ax7()); ti.pon (Trafo::niquel, 1.0); to.pon (Trafo::niquel, 1.35); ti.prepara (fs); to.prepara (fs); sal.prepara (fs); limpia(); }
    void limpia() override { red.limpia(); e1.limpia(); e2.limpia(); ti.limpia(); to.limpia(); }
    void pon (const float* v, bool s) override
    {
        bool eq = s; for (int i = 0; i < 11; ++i) eq = eq || v[i] != u[(size_t) i];
        sal.pon (v[11], s); for (int i = 0; i < 12; ++i) u[(size_t) i] = v[i];
        if (s) { hacia = 0; mete (v, true); } else if (eq) camina();
    }
    void procesa (V2* x, int n) override { if (hacia == 1 && red.quieta()) camina(); for (int i = 0; i < n; ++i) { V2 y = red.paso (ti.paso (x[i])) * V2 (kRec); y = e2.paso (e1.paso (y, 0.12), 0.0095); x[i] = sal.paso (to.paso (y)); } }
    static constexpr double kRs = 10000, kRl = 1100, kRec = (kRs + kRl) / kRl;
    static double hz (int banda, int i) { static const double a[11] { 560, 820, 1200, 1800, 2700, 3900, 5600, 8200, 12000, 18000, 27000 }, m[10] { 220, 330, 470, 680, 1000, 1500, 2200, 3300, 4700, 6800 }, g[11] { 22, 33, 47, 68, 100, 150, 220, 330, 470, 680, 1000 }; return banda == 0 ? a[std::clamp (i, 0, 10)] : banda == 1 ? m[std::clamp (i, 0, 9)] : g[std::clamp (i, 0, 10)]; }
    static void arma (const float* v, int canal, double (&A)[6][6], double (&B)[6], double (&C)[6], double& D)
    {
        const double rp = kRs * kRl / (kRs + kRl), g0 = kRl / (kRs + kRl); double Rb[3], eL[3], eC[3], sg[3]; for (auto& f : A) for (auto& q : f) q = 0;
        for (int b = 0; b < 3; ++b)
        {
            const double db = v[b * 3], anc = clampd (v[b * 3 + 2], 0, 1), f = hz (b, (int) (v[b * 3 + 1] + 0.5f)), mag = std::max (0.004, std::abs (db)); const bool sube = db >= 0, rep = b == 0 ? v[9] > 0.5f : (b == 2 ? v[10] > 0.5f : false);
            // resistencia que da exactamente esos dB en el centro
            const double k = dbToGain (mag), Rs2 = kRl * (1.0 / (k * g0) - 1.0), Rsube = 1.0 / (1.0 / std::max (1.0, Rs2) - 1.0 / kRs), q0 = g0 / k, Rl2 = kRs * q0 / (1.0 - q0), Rbaja = 1.0 / (1.0 / Rl2 - 1.0 / kRl), R = sube ? Rsube : Rbaja;
            const double w = 2 * kPi * f, Rt = R + rp; double L, Cc;
            if (! rep) { const double Q = 0.42 * std::pow (6.6, 1.0 - anc), Z = Q * (0.30 * std::min (Rsube + rp, 40000.0) + 0.70 * 2.4 * rp) * (sube ? 1.0 : (Rbaja + rp) / (Rsube + kRs)); L = Z / w; Cc = 1.0 / (Z * w); }
            else
            {   // repisa: el condensador (o la bobina) manda, y 'banda' acerca una resonancia que le hace joroba al hombro
                const double Z = sube ? std::sqrt (Rt * (R + kRs)) : std::sqrt (std::max (R, 1.0) * Rt), cola = 2.6 * std::pow (12.0, anc);
                if (b == 0) { Cc = 1.0 / (Z * w); L = 1.0 / (w * w * cola * cola * Cc); } else { L = Z / w; Cc = cola * cola / (w * w * L); }
            }
            Rb[b] = R; eL[b] = std::sqrt (L * tol (canal, b, 0.8)); eC[b] = std::sqrt (Cc * tol (canal, b + 4, 1.0)); sg[b] = sube ? 1.0 : -1.0;
        }
        // i' = (E - Vn - R i - vc) / L ; vc' = i / C ; Vn = g0 Vs + rp (suma de corrientes con su signo). Estados en unidades de energia.
        for (int b = 0; b < 3; ++b)
        {
            const int i = 2 * b, q = i + 1; for (int j = 0; j < 3; ++j) A[i][2 * j] = -sg[b] * sg[j] * rp / (eL[b] * eL[j]);
            A[i][i] -= Rb[b] / (eL[b] * eL[b]); A[i][q] = -1.0 / (eL[b] * eC[b]); A[q][i] = 1.0 / (eL[b] * eC[b]); B[i] = (sg[b] > 0 ? 1.0 - g0 : g0) / eL[b]; B[q] = 0; C[i] = rp * sg[b] / eL[b]; C[q] = 0;
        }
        D = g0;
    }
private:
    void mete (const float* v, bool salta) { double A[6][6], B[6], C[6], D; for (int c = 0; c < 2; ++c) { arma (v, c, A, B, C, D); red.destino (c, A, B, C, D); } salta ? red.salta() : red.desliza(); for (int i = 0; i < 12; ++i) puesto[(size_t) i] = v[i]; }
    // pasar de realzar a atenuar cambia la banda de sitio en el circuito: primero se lleva a cero y luego se cruza
    void camina()
    {
        auto m = u; bool cruza = false; for (int b = 0; b < 3; ++b) { const size_t k = (size_t) b * 3; if ((u[k] >= 0) != (puesto[k] >= 0) && std::abs (puesto[k]) > 0.0041f) { m[k] = puesto[k] >= 0 ? 0.0f : -0.004f; cruza = true; } }
        hacia = cruza ? 1 : 0; mete (m.data(), false);
    }
    double sr = 192000; int hacia = 0; Red<6> red; Etapa e1, e2; Trafo ti, to; Ganancia sal; std::array<float, 14> u {}, puesto {};
};

// ============================================================================================ SEQ-4  parametrico clase A
class Parametrico : public Aparato
{
public:
    void prepara (double fs, double) override { sr = fs; for (auto& b : f) b.prepara (fs); a1.prepara (fs); a2.prepara (fs); aire.prepara (fs, 88000); a1.a2 = 0.00010; a2.a2 = 0.00022; limpia(); }
    void limpia() override { for (auto& b : f) b.limpia(); a1.limpia(); a2.limpia(); aire.limpia(); }
    void pon (const float* v, bool s) override
    {
        for (int b = 0; b < 4; ++b)
        {
            const int p = b * 3; if (! s && v[p] == u[(size_t) p] && v[p + 1] == u[(size_t) p + 1] && v[p + 2] == u[(size_t) p + 2]) continue;
            Coef c[2]; for (int k = 0; k < 2; ++k)
            {
                const double hz = v[p] * tol (k, b, 0.7), db = v[p + 1]; if (std::abs (db) < 0.01) { c[k] = Coef(); continue; }
                if (b == 1 || b == 2) c[k] = filtro::campana (sr, hz, db, v[p + 2]);
                else if (v[p + 2] > 0.5f) c[k] = b == 0 ? filtro::repisaAlta2 (sr, hz, db, 0.62) : filtro::repisaBaja2 (sr, hz, db, 0.62);
                else c[k] = filtro::campana (sr, hz, db, 0.75);
            }
            s ? f[(size_t) b].salta (c[0], c[1]) : f[(size_t) b].pon (c[0], c[1]);
        }
        for (int i = 0; i < 12; ++i) u[(size_t) i] = v[i];
    }
    void procesa (V2* x, int n) override { for (int i = 0; i < n; ++i) { V2 y = a1.paso (x[i]); for (auto& b : f) y = b.paso (y); x[i] = aire.bajo (a2.paso (y)); } }
private:
    double sr = 192000; std::array<Bicuad, 4> f; ClaseA a1, a2; Polo1 aire; std::array<float, 14> u {};
};

// ============================================================================================ BAX-2  repisas anchas
class RepisasAnchas : public Aparato
{
public:
    void prepara (double fs, double) override { sr = fs; for (auto& b : f) b.prepara (fs); limpia(); }
    void limpia() override { for (auto& b : f) b.limpia(); }
    void pon (const float* v, bool s) override
    {
        bool c = s; for (int i = 0; i < 7; ++i) c = c || v[i] != u[(size_t) i]; if (! c) return;
        static const double lc[8] { 0, 12, 18, 24, 30, 36, 43, 54 }, lf[8] { 74, 84, 98, 116, 131, 166, 230, 361 }, hf[8] { 1600, 1800, 2100, 2500, 3400, 4800, 7100, 18000 }, hc[8] { 7500, 9000, 11100, 12600, 18000, 28000, 70000, 0 };
        auto ix = [&] (int i) { return (size_t) std::clamp ((int) (v[i] + 0.5f), 0, 7); };
        const Coef k[4] { lc[ix (0)] > 0 ? filtro::pasaAltos2 (sr, lc[ix (0)]) : Coef(), std::abs (v[2]) > 0.01f ? filtro::repisaBaja1 (sr, lf[ix (1)], v[2]) : Coef(), std::abs (v[3]) > 0.01f ? filtro::repisaAlta1 (sr, hf[ix (4)], v[3]) : Coef(), hc[ix (5)] > 0 ? filtro::pasaBajos2 (sr, hc[ix (5)]) : Coef() };
        const int modo = std::clamp ((int) (v[6] + 0.5f), 0, 2);      // 0 lados, 1 centro, 2 estereo
        for (size_t b = 0; b < 4; ++b) { const Coef m = modo == 0 ? Coef() : k[b], l = modo == 1 ? Coef() : k[b]; s ? f[b].salta (m, l) : f[b].pon (m, l); }
        for (int i = 0; i < 7; ++i) u[(size_t) i] = v[i];
    }
    void procesa (V2* x, int n) override { for (int i = 0; i < n; ++i) { V2 y = aMS (x[i]); for (auto& b : f) y = b.paso (y); x[i] = deMS (y); } }
private:
    double sr = 192000; std::array<Bicuad, 4> f; std::array<float, 14> u {};
};

// ============================================================================================ BC-2  compresor de bus VCA
// El detector escucha por un VCA gemelo (realimentacion): por eso la relacion crece sola segun aprieta y el ataque real
// es mas rapido que su condensador. El AUTO son dos condensadores en serie: uno se vacia en 43 ms y el otro en 5 s.
class BusVCA : public Aparato
{
public:
    void prepara (double fs, double) override { sr = fs; sc.prepara (fs); mk.prepara (fs); mz.prepara (fs); um.prepara (fs, 15); out.prepara (fs); out.a2 = 0.00020; out.techo = 21.0; limpia(); }
    void limpia() override { sc.limpia(); out.limpia(); v1 = v2 = 0; g = 1; }
    void pon (const float* v, bool s) override
    {
        static const double st[4] { 3.6, 8.6, 27.0, 84.0 }, at[6] { 0.1, 0.3, 1, 3, 10, 30 }, re[4] { 0.1, 0.3, 0.6, 1.2 };
        const double a = kTecho * dbToGain (v[0]); s ? um.salta (1.0 / a) : um.pon (1.0 / a); S = st[std::clamp ((int) (v[1] + 0.5f), 0, 3)]; ka = polo (sr, at[std::clamp ((int) (v[2] + 0.5f), 0, 5)] * 0.001 * 3.7);
        const int r = std::clamp ((int) (v[3] + 0.5f), 0, 4); aut = r == 4; kr = polo (sr, aut ? 0.043 : re[r]); kr2 = polo (sr, 5.1); if (! aut) v2 = 0; if (s || v[4] != uf) { uf = v[4]; sc.pon (v[4], s); } mk.pon (v[5], s); s ? mz.w.salta (v[6]) : mz.w.pon (v[6]);
    }
    void procesa (V2* x, int n) override
    {
        double mx = 0;
        for (int i = 0; i < n; ++i)
        {
            const V2 q = vabs (sc.paso (x[i])); const double a = q.top() * g * um.paso(), e = S * (a - 1.0), t = v1 + v2;
            if (e > t) { const double c = (e - t) * ka; v1 += c; if (aut) v2 += c * 0.0691; }
            v1 -= v1 * kr; v2 -= v2 * kr2; const double gr = std::min (v1 + v2, 40.0); g = fdb (-gr); if (gr > mx) mx = gr;
            // el VCA deja un poco de 2do y 3er armonico, mas cuanto mas aprieta
            V2 y = x[i] * V2 (g); y += y * y * V2 (0.00022 + 0.000012 * gr); y -= y * y * y * V2 (0.0000060 + 0.0000009 * gr);
            x[i] = mz.paso (x[i], out.paso (mk.paso (y)));
        }
        med[0] = mx;
    }
private:
    double sr = 192000, S = 26, ka = 0.001, kr = 0.0001, kr2 = 0, v1 = 0, v2 = 0, g = 1; bool aut = true; float uf = -1; FiltroSC sc; Ganancia mk; Mezcla mz; Liso um; ClaseA out;
};

// ============================================================================================ VMU-2  valvulas de ganancia variable
// Par en contrafase de triodos de corte remoto. La curva sale de los datos del fabricante de la valvula clasica de estos
// equipos: 4000 uS a -1.9 V de reja, 100 uS a -16 V. Comprimir es llevar la reja a negativo: la ganancia baja porque la
// valvula cambia, y la distorsion cambia con ella.
class Remoto      // tabla de corriente de placa contra reja
{
public:
    static constexpr int N = 4096; static constexpr double lo = -56.0, hi = 8.0, reposo = -1.92;
    Remoto() { double s = 0, ant = gm (lo); const double h = (hi - lo) / N; for (int i = 0; i < N + 4; ++i) { y[(size_t) i] = s; const double v = lo + h * (i + 1), a = gm (v); s += 0.5 * (ant + a) * h; ant = a; } const double g0 = gm (reposo); for (auto& q : y) q /= 2.0 * g0; }
    static double gm (double v) { const double d = v - reposo; return (3.174 * std::exp (0.774 * std::min (d, 6.0)) + 0.826 * std::exp (0.150 * d)) / (1.0 + std::pow (std::exp ((v + 1.35) / 0.95), 1.0)) * (1.0 + std::exp ((reposo + 1.35) / 0.95)) / 1.0; }
    inline double de (double v) const { const double p = (clampd (v, lo + 0.05, hi - 0.05) - lo) * ((double) N / (hi - lo)); const int i = (int) p; const double f = p - i, a = y[(size_t) std::max (0, i - 1)], b = y[(size_t) i], c = y[(size_t) i + 1], d = y[(size_t) i + 2]; return b + 0.5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a))); }
    static const Remoto& una() { static const Remoto r; return r; }
private:
    std::array<double, N + 4> y {};
};
class VariMu : public Aparato
{
public:
    void prepara (double fs, double) override
    {
        sr = fs; tb = &Remoto::una(); ti.pon (Trafo::niquel, 1.1); to.pon (Trafo::hierro, 1.0); ti.prepara (fs); to.prepara (fs); et.prepara (fs); et.tabla (TablaValvula::linea()); sc.prepara (fs, 100); for (auto* l : { &gi, &go }) l->prepara (fs); mz.prepara (fs); um.prepara (fs, 15); msw.prepara (fs, 20); lnk.prepara (fs, 20); hpw.prepara (fs, 20); limpia();
    }
    void limpia() override { ti.limpia(); to.limpia(); et.limpia(); sc.limpia(); vc1 = vc2 = y1 = V2 (0.0); }
    void pon (const float* v, bool s) override
    {
        static const double re[5] { 0.2, 0.4, 0.6, 4.0, 8.0 }; gi.pon (v[0], s); const double u = 7.6 * dbToGain (-3.0 * v[1]) * 1.0; s ? um.salta (1.0 / u) : um.pon (1.0 / u);
        const bool comp = v[6] > 0.5f; K = comp ? 0.80 : 4.6; Kq = comp ? 0.08 : 9.0; ka = polo (sr, 0.001 * v[2] * (comp ? 1.75 : 14.5)); const int r = std::clamp ((int) (v[3] + 0.5f), 0, 5); aut = r == 5; kr = polo (sr, aut ? 0.26 : re[r]); kr2 = polo (sr, 9.0); if (! aut) vc2 = V2 (0.0);
        go.pon (v[4], s); s ? mz.w.salta (v[5]) : mz.w.pon (v[5]); const int en = std::clamp ((int) (v[7] + 0.5f), 0, 2); if (s) { msw.salta (en == 1); lnk.salta (en == 2); hpw.salta (v[8] > 0.5f); } else { msw.pon (en == 1); lnk.pon (en == 2); hpw.pon (v[8] > 0.5f); }
    }
    void procesa (V2* x, int n) override
    {
        V2 mx (0.0); constexpr double kg = 0.115;
        for (int i = 0; i < n; ++i)
        {
            const double m = msw.paso(), lk = lnk.paso(), h = hpw.paso(); V2 u = ti.paso (gi.paso (x[i])); if (m > 0) u += (aMS (u) - u) * V2 (m);
            // detector: escucha lo que ya salio comprimido
            V2 d = y1; const V2 lo = sc.bajo (d); d -= lo * V2 (h); d = vabs (d) * V2 (um.paso()); if (lk > 0) d += (vmax (d, d.swapped()) - d) * V2 (lk);
            const V2 q = vmax (d - V2 (1.0), V2 (0.0)), e = q * (V2 (K) + q * V2 (Kq)), sube = vmax (e - vc1 - vc2, V2 (0.0)) * V2 (ka); vc1 += sube; if (aut) vc2 += sube * V2 (0.045);
            vc1 -= vc1 * V2 (kr); vc2 -= vc2 * V2 (kr2); const V2 vc = vmin (vc1 + vc2, V2 (42.0)); if (vc.l() > mx.l() || vc.r() > mx.r()) mx = vmax (mx, vc);
            // las dos mitades en contrafase, con 2 % de desigualdad entre ellas
            const V2 g = u * V2 (kg), b = V2 (Remoto::reposo) - vc; const double yl = tb->de (b.l() + g.l() * 1.02) - tb->de (b.l() - g.l() * 0.98), yr = tb->de (b.r() + g.r() * 1.02) - tb->de (b.r() - g.r() * 0.98); V2 y = V2 (yl, yr) * V2 (1.0 / kg); y1 = y;
            if (m > 0) y += (deMS (y) - y) * V2 (m);
            y = go.paso (to.paso (et.paso (y, 0.11))); x[i] = mz.paso (x[i], y);
        }
        auto db = [&] (double vc) { const double k = 1.0e-3; return -gainToDb ((tb->de (Remoto::reposo - vc + k) - tb->de (Remoto::reposo - vc - k)) / (tb->de (Remoto::reposo + k) - tb->de (Remoto::reposo - k))); }; med[0] = db (mx.l()); med[1] = db (mx.r());
    }
private:
    double sr = 192000, K = 1, Kq = 0, ka = 0.001, kr = 0.0001, kr2 = 0; bool aut = false; const Remoto* tb = nullptr; Trafo ti, to; Etapa et; Polo1 sc; Ganancia gi, go; Mezcla mz; Liso um; Rampa msw, lnk, hpw; V2 vc1 { 0.0 }, vc2 { 0.0 }, y1 { 0.0 };
};

// ============================================================================================ OPT-2  compresor optico
// Una luz y una fotocelula. La celula abre en milisegundos pero se cierra en dos tiempos: la mitad en unos 60 ms y el
// resto en segundos, y tarda mas cuanto mas tiempo lleva iluminada.
class Optico : public Aparato
{
public:
    void prepara (double fs, double) override { sr = fs; ti.pon (Trafo::niquel, 1.0); ti.prepara (fs); to.prepara (fs); et.prepara (fs); et.tabla (TablaValvula::ax7()); en.prepara (fs); sc.prepara (fs, 100); ga.prepara (fs); mz.prepara (fs); pr.prepara (fs, 15); hi.prepara (fs, 20); hpw.prepara (fs, 20); lim.prepara (fs, 20); nuc = -1; kl = polo (fs, 0.0016); limpia(); }
    void limpia() override { ti.limpia(); to.limpia(); et.limpia(); en.limpia(); sc.limpia(); luz = cf = cs = hist = 0; g = 1; }
    void pon (const float* v, bool s) override
    {
        const double p = v[0] < 0.02f ? 0.0 : dbToGain (-27.0 + 5.0 * v[0]) / 1.9; s ? pr.salta (p) : pr.pon (p); ga.pon (v[1], s); const int k = std::clamp ((int) (v[3] + 0.5f), 0, 2); if (k != nuc) { nuc = k; to.pon ((Trafo::Nucleo) k, k == 0 ? 1.0 : 1.05); }
        const double h = dbToGain (1.7 * v[4]); s ? hi.salta (h) : hi.pon (h); if (s || v[5] != ue) { ue = v[5]; const Coef c = v[5] < 0.02 ? Coef() : filtro::repisaAlta1 (sr, 3200, v[5] * 1.3); s ? en.salta (c) : en.pon (c); }
        s ? mz.w.salta (v[6]) : mz.w.pon (v[6]); if (s) { hpw.salta (v[7] > 0.5f); lim.salta (v[2] < 0.5f); } else { hpw.pon (v[7] > 0.5f); lim.pon (v[2] < 0.5f); }
    }
    void procesa (V2* x, int n) override
    {
        double mx = 0; const double af = polo (sr, 0.0065), rf = polo (sr, 0.058), as = polo (sr, 0.130), ah = polo (sr, 6.0);
        for (int i = 0; i < n; ++i)
        {
            const V2 u = ti.paso (x[i]), y0 = u * V2 (g); const double L = lim.paso(), h = hpw.paso(); V2 d = y0 + (u * V2 (0.55) + y0 * V2 (0.45) - y0) * V2 (L); d -= sc.bajo (d) * V2 (h); d = vabs (en.paso (d));
            const double e = d.top() * pr.paso(); luz += (e * e / (1.0 + 0.10 * e) - luz) * kl;      // panel de luz
            const double t = std::sqrt (std::max (0.0, luz)) * std::sqrt (std::sqrt (std::max (0.0, luz)));      // la celula responde como luz^0.75
            cf += (0.56 * t - cf) * (0.56 * t > cf ? af * (1.0 + 0.8 * t) : rf); const double rs = polo_ (0.55 + 3.6 * hist); cs += (0.44 * t - cs) * (0.44 * t > cs ? as * (1.0 + 0.8 * t) : rs); hist += ((t > 0.05 ? std::min (1.0, t * 1.2) : 0.0) - hist) * ah;
            const double c = cf + cs; g = 1.0 / (1.0 + c); if (c > mx) mx = c;
            const double q = hi.paso(); V2 y = et.paso (u * V2 (g), 0.024); y = to.paso (y * V2 (q)) * V2 (1.0 / q); x[i] = mz.paso (x[i], ga.paso (y));
        }
        med[0] = gainToDb (1.0 + mx);
    }
private:
    inline double polo_ (double seg) const { return 1.0 / (seg * sr); }
    double sr = 192000, kl = 0.001, luz = 0, cf = 0, cs = 0, hist = 0, g = 1; int nuc = -1; float ue = -1; Trafo ti, to; Etapa et; Bicuad en; Polo1 sc; Ganancia ga; Mezcla mz; Liso pr, hi; Rampa hpw, lim;
};

// ============================================================================================ DBR-2  puente de diodos
// La ganancia es un puente de diodos en paralelo con la senal: cuanta mas corriente de control, menos resistencia. La
// senal pasa por los mismos diodos, y ahi nace su 3er armonico. Se resuelve la ecuacion del puente en cada muestra.
class PuenteDiodos : public Aparato
{
public:
    void prepara (double fs, double) override { sr = fs; ti.pon (Trafo::hierro, 1.0); to.pon (Trafo::hierro, 1.1); ti.prepara (fs); to.prepara (fs); sc.prepara (fs); ga.prepara (fs); mz.prepara (fs); am.prepara (fs); am.a2 = 0.00055; am.techo = 17.0; limpia(); }
    void limpia() override { ti.limpia(); to.limpia(); sc.limpia(); am.limpia(); c1 = c2 = l1 = 0; y1 = V2 (0.0); vv = V2 (0.0); }
    void pon (const float* v, bool s) override
    {
        static const double ra[5] { 1.5, 2, 3, 4, 6 }, re[4] { 0.1, 0.4, 0.8, 1.5 }; um = 1.0 / (1.0954 * dbToGain (v[0])); k = (ra[std::clamp ((int) (v[1] + 0.5f), 0, 4)] - 1.0) * 1.12; ka = polo (sr, (v[2] > 0.5f ? 0.003 : 0.006) * (1.0 + 0.55 * k));
        const int r = std::clamp ((int) (v[3] + 0.5f), 0, 5); aut = r >= 4; kr = polo (sr, r < 4 ? re[r] : (r == 4 ? 0.10 : 0.05)); kr2 = polo (sr, r == 4 ? 2.0 : 5.0); if (! aut) c2 = 0; ga.pon (v[4], s); lm = v[5] > 15.05f ? 0.0 : 1.0 / (1.0954 * dbToGain (v[5])); if (s || v[6] != uf) { uf = v[6]; sc.pon (v[6], s); } s ? mz.w.salta (v[7]) : mz.w.pon (v[7]);
    }
    void procesa (V2* x, int n) override
    {
        double mx = 0; const double kal = polo (sr, 0.0022), krl = polo (sr, 0.080); constexpr double kv = 0.075;      // voltios de linea -> unidades de 2nVt en el puente
        for (int i = 0; i < n; ++i)
        {
            const double d = vabs (sc.paso (y1)).top() * um, od = d > 0.5 ? fgdb (d) : -6.0, sua = od < -5 ? 0.0 : (od > 5 ? od : (od + 5) * (od + 5) * 0.05), e = k * sua, t = c1 + c2;      // rodilla ancha
            if (e > t) { const double c = (e - t) * ka; c1 += c; if (aut) c2 += c * 0.10; } c1 -= c1 * kr; c2 -= c2 * kr2;
            double gr = c1 + c2; if (lm > 0) { const double p = vabs (y1).top() * lm * gaN; const double el = p > 1.0 ? 14.0 * fgdb (p) : 0.0; if (el > l1) l1 += (el - l1) * kal; l1 -= l1 * krl; gr = std::max (gr, l1); } else l1 = 0;
            gr = std::min (gr, 36.0); if (gr > mx) mx = gr; const double rho = fdb (gr) - 1.0;
            // v + rho tanh(v + d) = u : dos pasos de Newton desde la muestra anterior escalada
            const V2 u = ti.paso (x[i]) * V2 (kv); V2 v = u * V2 (1.0 / (1.0 + rho)); constexpr double de = 0.012; const V2 t0 = V2 (0.011999424);
            for (int q = 0; q < 2; ++q) { const V2 h = vtanh (v + V2 (de)); v -= (v + V2 (rho) * (h - t0) - u) / (V2 (1.0) + V2 (rho) * (V2 (1.0) - h * h)); }
            V2 y = v * V2 (1.0 / kv); y1 = y; gaN = ga.g.v; y = to.paso (am.paso (ga.paso (y))); x[i] = mz.paso (x[i], y);
        }
        med[0] = mx;
    }
private:
    double sr = 192000, um = 1, k = 1, ka = 0.001, kr = 0.0001, kr2 = 0, c1 = 0, c2 = 0, l1 = 0, lm = 0, gaN = 1; bool aut = true; float uf = -1; FiltroSC sc; Trafo ti, to; Ganancia ga; Mezcla mz; ClaseA am; V2 y1 { 0.0 }, vv { 0.0 };
};

// ============================================================================================ TM-30  cinta de master
class Cinta : public Aparato
{
public:
    static constexpr int kDem = 32;      // hueco para el vaiven de la velocidad (0.17 ms)
    int demora() const override { return kDem; }
    bool esVU() const override { return true; }
    void prepara (double fs, double) override
    {
        sr = fs; for (auto* b : { &pre, &de, &bump, &dip, &hpf, &gap, &tono, &bi }) b->prepara (fs); rec.prepara (fs, 20); inv.prepara (fs, 20); sal.prepara (fs); his.prepara (fs, 40); flu.prepara (fs, 60); ti.pon (Trafo::hierro, 0.9); ti.prepara (fs); to.pon (Trafo::hierro, 0.9); to.prepara (fs); dc.prepara (fs, 4.0); hN.prepara (fs, 3000); asp.prepara (fs, 900); limpia();
    }
    void limpia() override { for (auto* b : { &pre, &de, &bump, &dip, &hpf, &gap, &tono, &bi }) b->limpia(); ti.limpia(); to.limpia(); dc.limpia(); hN.limpia(); asp.limpia(); for (auto& q : m) q = V2 (0.0); for (auto& q : buf) q = V2 (0.0); w = 0; f1 = f2 = f3 = 0; med.fill (0); }
    void pon (const float* v, bool s) override
    {
        bool c = s; for (int i = 2; i < 7; ++i) c = c || v[i] != u[(size_t) i]; const int ips = std::clamp ((int) (v[2] + 0.5f), 0, 2), tp = std::clamp ((int) (v[3] + 0.5f), 0, 2);
        // techo de la cinta: el 3 % de 3er armonico cae a +9, +11 o +13.5 dB sobre 0 VU segun la formula
        static const double mol[3] { 9.0, 11.0, 13.5 }; const double a = kVU * dbToGain (mol[tp]) * 0.68, g = dbToGain (v[0]); s ? rec.salta (g / a) : rec.pon (g / a); s ? inv.salta (a / g) : inv.pon (a / g); sal.pon (v[1], s); s ? his.salta (v[8] > 0.5f) : his.pon (v[8] > 0.5f); s ? flu.salta (v[7] * 0.1) : flu.pon (v[7] * 0.1);
        if (c)
        {
            // ecualizacion de grabacion y su inversa al leer; con mas velocidad hace falta menos
            static const double tau[3] { 90e-6, 50e-6, 17.5e-6 }, fb[3] { 28, 48, 92 }, hb[3] { 1.5, 1.7, 1.15 }, qb[3] { 1.10, 1.12, 0.98 }, cut[3] { 13000, 22000, 38000 };
            const double w0 = 1.0 / tau[ips], w1 = 2 * kPi * 30000; auto p = [&] (Bicuad& b, const Coef& k) { s ? b.salta (k) : b.pon (k); };
            p (pre, filtro::bilineal (sr, 9000, 0, 1.0 / w0, 1, 0, 1.0 / w1, 1)); p (de, filtro::bilineal (sr, 9000, 0, 1.0 / w1, 1, 0, 1.0 / w0, 1));
            const double gr = v[5]; p (bump, filtro::campana (sr, fb[ips] * 1.16, hb[ips] * (1.0 + gr * 1.6), 0.95)); p (dip, filtro::campana (sr, fb[ips] * 2.25, -0.62 * (1.0 + 0.4 * gr), 1.3)); p (hpf, filtro::pasaAltos2 (sr, fb[ips] * 0.36, qb[ips] * 0.80));
            p (gap, filtro::pasaBajos2 (sr, cut[ips], 0.62)); p (tono, std::abs (v[6]) < 0.01f ? Coef() : filtro::repisaAlta1 (sr, 7500, v[6] * 4.5));
            const double bias = v[4]; p (bi, std::abs (bias) < 0.01 ? Coef() : filtro::repisaAlta2 (sr, ips == 0 ? 7000 : (ips == 1 ? 11000 : 15000), -2.6 * bias, 0.6)); dur = 0.0016 * std::pow (7.0, -bias); fuera = 1.0 + 0.10 * std::abs (bias) - 0.05 * bias; vel = ips;
        }
        for (int i = 0; i < 9; ++i) u[(size_t) i] = v[i];
    }
    void procesa (V2* x, int n) override
    {
        V2 e (0.0);
        const double d1 = 2 * kPi * 0.62 / sr, d2 = 2 * kPi * (vel == 0 ? 4.1 : vel == 1 ? 8.2 : 16.4) / sr, d3 = 2 * kPi * 73.0 / sr; static const double pr[3] { 1.9, 1.0, 0.55 };
        for (int i = 0; i < n; ++i)
        {
            const double g = rec.paso(), gi = inv.paso(); V2 y = pre.paso (ti.paso (x[i])) * V2 (g); e += vabs (y); y += asp.bajo (V2 (ruido(), ruido())) * y * V2 (0.0052);      // aspereza: el grano tiembla con la senal
            // iman con friccion: cuatro granos con distinta dureza; el bias los afloja (mas bias, menos memoria)
            V2 s (0.0); static const double c[4] { 0.35, 0.8, 1.5, 2.7 }, pe[4] { 0.34, 0.30, 0.22, 0.14 };
            for (int k = 0; k < 4; ++k) { const V2 h (c[k] * dur); m[k] = vmin (vmax (m[k], y - h), y + h); s += m[k] * V2 (pe[k]); }
            const V2 h = y * V2 (0.72) + s * V2 (0.28); y = langevin (h * V2 (fuera)) * V2 (1.0 / fuera);
            y = de.paso (y); y = gap.paso (bi.paso (y)); y = dip.paso (bump.paso (hpf.paso (y))) * V2 (gi);
            // velocidad que nunca es perfecta
            const double fl = flu.paso(); buf[(size_t) w] = y; if (fl > 1.0e-5) { f1 += d1; f2 += d2; f3 += d3; if (f1 > 2 * kPi) f1 -= 2 * kPi; if (f2 > 2 * kPi) f2 -= 2 * kPi; if (f3 > 2 * kPi) f3 -= 2 * kPi; }
            const double q = kDem + clampd (fl * pr[vel] * (16.0 * std::sin (f1) + 2.6 * std::sin (f2) + 0.10 * std::sin (f3)), -28.0, 28.0) * (sr / 192000.0) * 0.999, r0 = (double) w - q; int ir = (int) std::floor (r0); const double fr = r0 - ir;
            const V2 a = buf[(size_t) ((ir - 1) & 127)], b = buf[(size_t) (ir & 127)], cc = buf[(size_t) ((ir + 1) & 127)], dd = buf[(size_t) ((ir + 2) & 127)], fv (fr); y = b + V2 (0.5) * fv * (cc - a + fv * (V2 (2.0) * a - V2 (5.0) * b + V2 (4.0) * cc - dd + fv * (V2 (3.0) * (b - cc) + dd - a))); w = (w + 1) & 127;
            const double hh = his.paso(); if (hh > 0) y += hN.alto (V2 (ruido(), ruido())) * V2 (hh * 0.0024);
            x[i] = sal.paso (to.paso (tono.paso (dc.alto (y))));
        }
        // VU: valor medio, con la inercia de una aguja de verdad (300 ms)
        const double q = 1.5707963 / (std::max (1.0e-9, rec.to) * kVU) * dbToGain (u[0]) / std::max (1, n), k = 1.0 - std::exp (-(double) n / (0.065 * sr)); med[0] += (e.l() * q - med[0]) * k; med[1] += (e.r() * q - med[1]) * k;
    }
private:
    // magnetizacion sin memoria: coth(x) - 1/x, normalizada a pendiente 1
    static inline V2 langevin (V2 x) { const V2 q = x * x; return x * (V2 (1.0) + q * (V2 (0.1155) + q * V2 (0.00090))) / (V2 (1.0) + q * (V2 (0.1820) + q * (V2 (0.0040) + q * V2 (0.0)))) / vsqrt (V2 (1.0) + q * q * V2 (0.0010)); }
    inline double ruido() { s1 ^= s1 << 13; s1 ^= s1 >> 17; s1 ^= s1 << 5; return (double) (int32_t) s1 * 4.656612873e-10; }
    double sr = 192000, dur = 0.05, fuera = 1, f1 = 0, f2 = 0, f3 = 0; int w = 0, vel = 2; uint32_t s1 = 0x9e3779b9u; Bicuad pre, de, bump, dip, hpf, gap, tono, bi; Liso rec, inv, flu; Rampa his; Ganancia sal; Trafo ti, to; Polo1 dc, hN, asp; std::array<V2, 4> m; std::array<V2, 128> buf; std::array<float, 14> u {};
};

// ============================================================================================ TUB-3  armonicos a valvulas
class Armonicos : public Aparato
{
public:
    void prepara (double fs, double) override { sr = fs; tr.prepara (fs); tr.tabla (TablaValvula::ax7()); pe.prepara (fs); pe.tabla (TablaValvula::pent()); pa.prepara (fs); pa.tabla (TablaValvula::ax7()); fo.prepara (fs); ai.prepara (fs); lp.prepara (fs, 26000); for (auto* l : { &gt, &gp, &pp }) l->prepara (fs, 20); sal.prepara (fs); mz.prepara (fs); to.pon (Trafo::hierro, 1.0); to.prepara (fs); limpia(); }
    void limpia() override { tr.limpia(); pe.limpia(); pa.limpia(); fo.limpia(); ai.limpia(); lp.limpia(); to.limpia(); }
    void pon (const float* v, bool s) override
    {
        auto q = [s] (Liso& l, double x) { s ? l.salta (x) : l.pon (x); }; q (gt, 0.0080 * dbToGain (3.9 * v[0])); q (gp, 0.0060 * dbToGain (3.9 * v[1])); q (pp, std::pow (v[2] * 0.1, 1.5));
        const int f = std::clamp ((int) (v[3] + 0.5f), 0, 2); if (s || f != uf) { uf = f; const Coef c = f == 0 ? filtro::pasaBajos2 (sr, 260, 0.6) : f == 1 ? filtro::bilineal (sr, 900, 0, 1, 0, 0, 1, 2 * kPi * 25) : filtro::pasaAltos2 (sr, 2600, 0.6); s ? fo.salta (c) : fo.pon (c); }
        if (s || v[4] != ua) { ua = v[4]; const Coef c = v[4] < 0.02f ? Coef() : filtro::repisaAlta1 (sr, 13500, v[4] * 0.9); s ? ai.salta (c) : ai.pon (c); } sal.pon (v[5], s); s ? mz.w.salta (v[6]) : mz.w.pon (v[6]);
    }
    void procesa (V2* x, int n) override
    {
        for (int i = 0; i < n; ++i)
        {
            const double p = pp.paso(); V2 y = tr.paso (pe.paso (x[i], gp.paso()), gt.paso());
            const V2 f = fo.paso (x[i]); if (p > 1.0e-6) y += (pa.paso (f, 0.62) - f) * V2 (p);      // paralelo: solo lo que ensucia, enfocado
            x[i] = mz.paso (x[i], sal.paso (to.paso (ai.paso (y))));
        }
    }
private:
    double sr = 192000; int uf = -1; float ua = -1; Etapa tr, pe, pa; Bicuad fo, ai; Polo1 lp; Liso gt, gp, pp; Ganancia sal; Mezcla mz; Trafo to;
};

// ============================================================================================ MB-3  tres bandas
class TresBandas : public Aparato
{
public:
    void prepara (double fs, double) override { sr = fs; for (auto* b : { &l1, &l2, &h1, &h2, &m1, &m2, &a1, &a2, &t1, &t2 }) b->prepara (fs); for (auto& l : ni) l.prepara (fs, 12); mz.prepara (fs); km = polo (fs, 0.0); limpia(); }
    void limpia() override { for (auto* b : { &l1, &l2, &h1, &h2, &m1, &m2, &a1, &a2, &t1, &t2 }) b->limpia(); rm.fill (0); gr.fill (0); }
    void pon (const float* v, bool s) override
    {
        if (s || v[0] != u[0]) { const Coef lo = filtro::pasaBajos2 (sr, v[0]), hi = filtro::pasaAltos2 (sr, v[0]); for (auto* b : { &l1, &l2 }) s ? b->salta (lo) : b->pon (lo); for (auto* b : { &h1, &h2 }) s ? b->salta (hi) : b->pon (hi); }
        if (s || v[1] != u[1]) { const Coef lo = filtro::pasaBajos2 (sr, v[1]), hi = filtro::pasaAltos2 (sr, v[1]), w = todoPaso (v[1]); for (auto* b : { &m1, &m2 }) s ? b->salta (lo) : b->pon (lo); for (auto* b : { &a1, &a2 }) s ? b->salta (hi) : b->pon (hi); s ? t1.salta (w) : t1.pon (w); }
        for (int b = 0; b < 3; ++b) { th[(size_t) b] = gainToDb (kTecho) + v[2 + b]; const double g = dbToGain (v[5 + b]); s ? ni[(size_t) b].salta (g) : ni[(size_t) b].pon (g); }
        sl = 1.0 - 1.0 / v[8]; static const double at[3] { 0.030, 0.012, 0.004 }, re[3] { 0.260, 0.160, 0.090 }, ve[3] { 0.030, 0.012, 0.005 }; const double k = std::pow (4.0, 0.5 - v[9]); for (size_t b = 0; b < 3; ++b) { ka[b] = polo (sr, at[b] * k); kr[b] = polo (sr, re[b] * k * 1.4); kd[b] = polo (sr, ve[b]); }
        s ? mz.w.salta (v[10]) : mz.w.pon (v[10]); for (int i = 0; i < 11; ++i) u[(size_t) i] = v[i];
    }
    void procesa (V2* x, int n) override
    {
        std::array<double, 3> mx {};
        for (int i = 0; i < n; ++i)
        {
            const V2 lo = t1.paso (l2.paso (l1.paso (x[i]))), r = h2.paso (h1.paso (x[i])); V2 b[3] { lo, m2.paso (m1.paso (r)), a2.paso (a1.paso (r)) }; const V2 seco = b[0] + b[1] + b[2]; V2 y (0.0);
            for (size_t k = 0; k < 3; ++k)
            {
                const V2 q = b[k] * b[k]; rm[k] += (0.5 * (q.l() + q.r()) + 0.5 * q.top() - rm[k]) * kd[k];      // detector RMS verdadero
                if ((cnt & 3) == 0) { const double d = 0.5 * fgdb (std::max (1.0e-12, rm[k])) + 1.5 - th[k]; const double o = d < -4 ? 0.0 : (d > 4 ? d : (d + 4) * (d + 4) * 0.0625); obj[k] = o * sl; }
                gr[k] += (obj[k] - gr[k]) * (obj[k] > gr[k] ? ka[k] : kr[k]); if (gr[k] > mx[k]) mx[k] = gr[k]; V2 z = b[k] * V2 (fdb (-gr[k]) * ni[k].paso()); z += z * z * z * V2 (-0.0000035 * gr[k]); y += z;
            }
            ++cnt; x[i] = mz.paso (seco, y);
        }
        for (size_t k = 0; k < 3; ++k) med[k] = mx[k];
    }
private:
    Coef todoPaso (double hz) const { const double w = 2 * kPi * hz, q = 0.70710678; return filtro::bilineal (sr, hz, 1, -w / q, w * w, 1, w / q, w * w); }
    double sr = 192000, sl = 0.5, km = 0; unsigned cnt = 0; Bicuad l1, l2, h1, h2, m1, m2, a1, a2, t1, t2; std::array<Liso, 3> ni; Mezcla mz; std::array<double, 3> th {}, rm {}, gr {}, obj {}, ka {}, kr {}, kd {}; std::array<float, 14> u {};
};
} // namespace tfr
