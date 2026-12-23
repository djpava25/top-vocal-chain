#pragma once
// El rack: ocho espacios en serie donde cabe cualquier aparato, y al final el recortador y el limitador.
// Cada espacio tiene siempre la misma demora, este lo que este puesto: cambiar de aparato no mueve la latencia ni
// descuadra la mezcla con la senal seca.
#include <atomic>
#include <memory>
#include "Aparatos.h"
#include "Fichas.h"
#include "Final.h"

namespace tfr
{
struct Osciloscopio      // lo que dibuja la pantalla redonda del MS-1
{
    static constexpr int N = 1024; std::array<std::atomic<float>, N> l, r; std::atomic<uint32_t> w { 0 };
    Osciloscopio() { for (int i = 0; i < N; ++i) { l[(size_t) i] = 0; r[(size_t) i] = 0; } }
    void mete (float a, float b) { const uint32_t p = w.load (std::memory_order_relaxed); l[p & (N - 1)].store (a, std::memory_order_relaxed); r[p & (N - 1)].store (b, std::memory_order_relaxed); w.store (p + 1, std::memory_order_release); }
};

class Motor
{
public:
    static constexpr int kDem = Cinta::kDem, kBloque = 128;

    void prepara (double fsBase, int factor)
    {
        os = factor; fs = fsBase * factor;
        for (auto& e : esp)
        {
            e.ap[tMid] = std::make_unique<MatrizMS>(); e.ap[tPeq] = std::make_unique<PasivoValvulas>(); e.ap[tLcr] = std::make_unique<Bobinas>(); e.ap[tSeq] = std::make_unique<Parametrico>(); e.ap[tBax] = std::make_unique<RepisasAnchas>();
            e.ap[tBus] = std::make_unique<BusVCA>(); e.ap[tVmu] = std::make_unique<VariMu>(); e.ap[tOpt] = std::make_unique<Optico>(); e.ap[tDbr] = std::make_unique<PuenteDiodos>(); e.ap[tCin] = std::make_unique<Cinta>(); e.ap[tTub] = std::make_unique<Armonicos>(); e.ap[tMul] = std::make_unique<TresBandas>();
            for (auto& a : e.ap) if (a) { a->escala (kv); a->prepara (fs, fsBase); }
            e.w.prepara (fs, 25); e.w.salta (false); e.vivo = false; e.previo = 0; e.demora.fill (V2 (0.0)); e.pd = 0;
        }
        kvS.prepara (fs, 30); kvS.salta (kv); lim.prepare (fs, factor); cw.prepara (fs, 25); limpia();
    }
    void limpia() { for (auto& e : esp) { e.vivo = false; e.w.salta (false); e.demora.fill (V2 (0.0)); } lim.reset(); clip.reset(); arranca = true; }
    int demoraInterna() const { return kEspacios * kDem + lim.latency(); }

    // 0 VU del equipo puesto en estos dBFS: decide cuanto se calientan los aparatos con la misma mezcla
    void calibre (double dbfs) { const double k = kVU / dbToGain (dbfs); if (k == kv) return; kv = k; kvS.pon (k); for (auto& e : esp) { for (auto& a : e.ap) if (a) a->escala (kv); e.nuevos = true; } }
    void espacio (int i, int tipo, bool on, const std::array<float, kControles>& v)
    {
        auto& e = esp[(size_t) i]; e.pide = tipo; e.on = on; if (v != e.val) { e.val = v; e.nuevos = true; }
    }
    void solo (int mascara) { soloM = mascara; }
    void final (bool clipOn, const clip::Params& c, bool limOn, const lim::Params& l) { clipP = c; limP = l; lim.set (l); lim.bypass (! limOn); clip.set (c, lim.ceilingGain()); cw.pon (clipOn && limOn); if (arranca) { cw.salta (clipOn && limOn); lim.snapPush(); } }

    void procesa (V2* x, int n)
    {
        for (int i = 0; i < n; ++i) x[i] *= V2 (kvS.paso());
        const double inv = 1.0 / kvS.v;
        for (int p = 0; p < n; p += kBloque) { const int m = std::min (kBloque, n - p); for (int k = 0; k < kEspacios; ++k) tramo (k, x + p, m); }
        for (int i = 0; i < n; ++i)
        {
            double v[2] { x[i].l() * inv, x[i].r() * inv }; lim.applyPush (v); const double c = cw.paso(); if (c > 0) { double q[2] { v[0], v[1] }; clip.process (q); v[0] += (q[0] - v[0]) * c; v[1] += (q[1] - v[1]) * c; }
            lim.process (v); x[i] = V2 (v[0], v[1]);
        }
        arranca = false;
    }

    // ---- para la ventana
    struct Lectura { std::array<std::atomic<float>, 3> m { { { 0.f }, { 0.f }, { 0.f } } }; };
    std::array<Lectura, kEspacios> agujas; std::array<Osciloscopio, kEspacios> scope;
    double recorteDb() { return clip.takeShavedDb(); }
    double limiteDb() { return lim.takeGrDb(); }

private:
    struct Espacio
    {
        std::array<std::unique_ptr<Aparato>, kTipos> ap; std::array<float, kControles> val {}; std::array<V2, kDem> demora; int tipo = 0, pide = 0, pd = 0, previo = 0; bool on = true, vivo = false, nuevos = false; Rampa w;
    };
    void tramo (int k, V2* x, int n)
    {
        auto& e = esp[(size_t) k]; auto& ag = agujas[(size_t) k];
        const bool suena = e.on && e.pide != tVacio && (soloM == 0 || (soloM >> k & 1)), debe = suena && e.pide == e.tipo;
        if (e.w.cero() && ! (e.vivo && debe))
        {   // nada sonando aqui: es el momento de cambiar de aparato
            if (e.vivo) { e.vivo = false; for (auto& q : ag.m) q.store (0.f, std::memory_order_relaxed); }
            e.tipo = e.pide;
            if (suena) { auto& a = *e.ap[(size_t) e.tipo]; a.limpia(); a.pon (e.val.data(), true); e.nuevos = false; e.vivo = true; e.previo = arranca ? 0 : (int) (0.040 * fs); if (arranca) e.w.salta (true); }
        }
        if (! e.vivo) { for (int i = 0; i < n; ++i) { std::swap (e.demora[(size_t) e.pd], x[i]); if (++e.pd == kDem) e.pd = 0; } return; }
        auto& a = *e.ap[(size_t) e.tipo]; if (e.nuevos && e.pide == e.tipo) { a.pon (e.val.data(), false); e.nuevos = false; }
        V2 y[kBloque]; std::copy (x, x + n, y); a.procesa (y, n);
        if (e.previo > 0) e.previo -= n;      // el aparato se calienta antes de entrar
        e.w.pon (debe && e.previo <= 0);
        if (a.demora() > 0) for (int i = 0; i < n; ++i) { V2 s = x[i]; std::swap (e.demora[(size_t) e.pd], s); if (++e.pd == kDem) e.pd = 0; const double w = e.w.paso(); x[i] = s + (y[i] - s) * V2 (w); }
        else                for (int i = 0; i < n; ++i) { const double w = e.w.paso(); V2 s = x[i] + (y[i] - x[i]) * V2 (w); std::swap (e.demora[(size_t) e.pd], s); if (++e.pd == kDem) e.pd = 0; x[i] = s; }
        const bool vu = a.esVU(); for (size_t q = 0; q < 3; ++q) if (vu || (float) a.med[q] > ag.m[q].load (std::memory_order_relaxed)) ag.m[q].store ((float) a.med[q], std::memory_order_relaxed);
        if (e.tipo == tMid) for (int i = 0; i < n; i += os) scope[(size_t) k].mete ((float) (x[i].l() / kv), (float) (x[i].r() / kv));
        if (! debe && e.w.cero()) { e.vivo = false; for (auto& q : ag.m) q.store (0.f, std::memory_order_relaxed); }
    }
    double fs = 192000, kv = kVU / 0.199526; int os = 4, soloM = 0; bool arranca = true; Liso kvS; std::array<Espacio, kEspacios> esp; clip::Stage clip; clip::Params clipP; lim::Stage lim; lim::Params limP; Rampa cw;
};
} // namespace tfr
