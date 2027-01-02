// Defensa y robo de bases: escoges tu puesto, llegas a la bola, la coges y tiras. Y cuando estás en base, te puedes ir al robo.
const POS = {
  P: { n: 'Pitcher', i: 0, en: 'en la lomita' }, C: { n: 'Catcher', i: 8, en: 'de catcher' },
  '1B': { n: 'Primera base', i: 1, en: 'en primera base' }, '2B': { n: 'Segunda base', i: 2, en: 'en segunda base' }, '3B': { n: 'Tercera base', i: 4, en: 'en tercera base' },
  SS: { n: 'Campo corto', i: 3, en: 'en el campo corto' }, LF: { n: 'Jardín izquierdo', i: 5, en: 'en el jardín izquierdo' }, CF: { n: 'Jardín central', i: 6, en: 'en el jardín central' }, RF: { n: 'Jardín derecho', i: 7, en: 'en el jardín derecho' },
  BD: { n: 'Solo batear', i: -1, en: 'de bateador designado' },
};
const NB = ['', 'primera', 'segunda', 'tercera', 'home'];
const jardin = () => { const i = Defensa.i(); return i > 4 && i < 8; }; // juegas en los jardines

const Defensa = {
  i: () => May.des() ? -1 : POS[G?.yo?.pos]?.i ?? -1,
  nueva: () => !G.yo.defn || (Control.usa ? !Ajustes.tdefp : Tecla.pc && !Ajustes.tdef), // la primera vez, o la primera vez con el teclado o con el control, se explica
  gua: () => G.yo.at.gua ?? 40, bra: () => G.yo.at.bra ?? 40,
  // cuánto corres detrás de la bola y qué tan duro tiras (metros por segundo)
  corre: (i = Defensa.i()) => (i < 5 ? 5.0 : 5.9) + G.yo.at.vel * .019 + Defensa.gua() * .008, tiro: () => 28 + Defensa.bra() * .10,
  /* ---------- Cuándo te toca: unas tres jugadas por partido, más cuando el juego está apretado ---------- */
  toca(m) {
    const i = this.i(); if (i < 1) return false; if (i === 8) return Catcher.toca(m); m.dv = (m.dv || 0) + 1; if (m.dv < 4) return false;
    const IN = m.inn || 9, meta = (i === 1 ? 3.8 : 3.2) * IN / 9, quedan = Math.max(3, (IN - m.ent) * 4.1 + (3 - m.outs) * 1.3), gente = m.bases[1] || m.bases[2] || m.bases[3] ? 1.25 : 1, cerca = m.ent >= IN - 2 && Math.abs(m.yo - m.el) < 3 ? 1.35 : 1;
    return Math.random() < clamp(Math.max(0, meta - (m.dn || 0)) / quedan * 1.15, m.ent > IN ? .16 : 0, .5) * gente * cerca;
  },
  /* ---------- Qué jugada es: el batazo sale de verdad y se escoge uno que tenga chance ---------- */
  // dónde se cruzan el pelotero y la bola: el primer punto al que llega de pie, o tirándose
  cruce(tr, F0, vf, { alto = 1.3, reac = .74, desde = 6, piso = false, tope = 9, lejos = 7.6, tir = false } = {}) {
    let lance = null; const lim = tr.regla ? tr.cruce : tr.pts.length, r0 = Math.hypot(F0.x, F0.z);
    for (let k = desde; k < lim + 500; k += 2) {
      const p = tr.pts[Math.min(k, tr.pts.length - 1)], t = k * DT; if (tr.regla && k >= lim) break; if (p.y > alto || piso && (tr.bote < 0 || k < tr.bote)) continue; if (Math.hypot(p.x, p.z) > r0 + tope) break;
      const d = Math.hypot(p.x - F0.x, p.z - F0.z); if (d > lejos) continue; if (tir) { const [ra, rb] = t < 1.3 ? [.47, .58] : [.56, .80]; if (p.y < 1.35 && ra + (d - .35) / vf > t && rb + Math.max(0, d - 2.35) / vf <= t) return { p: p.clone(), t, d, lance: true }; continue; } if (reac + Math.max(0, d - .35) / vf <= t) return { p: p.clone(), t, d, lance: false }; if (!lance && p.y < 1.4 && reac + Math.max(0, d - 2.35) / vf <= t) lance = { p: p.clone(), t, d, lance: true };
    } return lance;
  },
  rodado(F0, vf, lim1, fac, tir) { // un rodado que pase cerca del puesto y deje tiempo para el out; tir: de los que hay que tirarse
    const h = Math.atan2(F0.x, -F0.z), reac = Math.abs(F0.x) > 15 ? .96 : .78; for (let k = 0; k < 90; k++) { // a las esquinas la bola llega más rápido
      const x = Math.random(), s = (Math.random() < .5 ? -1 : 1) * (tir ? rnd(3.4, 6) : x < .4 ? rnd(0, 1.5) : x < .78 ? rnd(1.5, 3.6) : rnd(3.6, 5.6)) * (fac ? .6 : 1), yaw = Math.atan2(F0.x + Math.cos(h) * s, -(F0.z + Math.sin(h) * s)) / RAD; if (Math.abs(yaw) > 43) continue;
      const tr = F.trayecto(rnd(25, 41), rnd(-7, 3), yaw, V(0, .85, 0)); if (tr.foul || tr.hr) continue; const I = this.cruce(tr, F0, vf, { reac, tir }); if (!I || I.lance && fac || tir && !I.lance) continue;
      const d1 = Math.hypot(I.p.x - BASES[1].x, I.p.z - BASES[1].z); if (lim1 && I.t + (I.lance ? 1.18 : .72) + d1 / this.tiro() > lim1 - .04) continue; return { tr, I };
    } return null;
  },
  elevado(F0, vf, inf, fac) { // alto y con tiempo; a veces hay que tirarse
    const dif = Math.random(), tirar = !fac && !inf && dif > .70, hh = Math.atan2(F0.x, -F0.z); for (let k = 0; k < 70; k++) {
      const a = rnd(6.283), la = inf ? rnd(62, 73) : rnd(27, 50), en = (tr, y) => { for (let j = tr.bote; j > 8; j--) if (tr.pts[j].y >= y) return j; return tr.bote; };
      const cae = d => { // el batazo que cae a d metros de tu puesto, para el lado a
        const dl = clamp(Math.cos(a) * d, -11.5, 11.5), df = Math.sin(a) * d, x = F0.x + Math.cos(hh) * dl + Math.sin(hh) * df, z = F0.z + Math.sin(hh) * dl - Math.cos(hh) * df, r = Math.hypot(x, z), ang = Math.atan2(x, -z); if (Math.abs(ang) > .76 || r < (inf ? 13 : 40) || r > Est.radio(ang) - 3.5) return null;
        let lo = 9, hi = 60, tr; for (let j = 0; j < 12; j++) { const v = (lo + hi) / 2; tr = F.trayecto(v, la, ang / RAD, V(0, .9, 0)); tr.dist > r || tr.hr ? hi = v : lo = v; } return tr.foul || tr.hr || tr.bote < 0 ? null : tr; };
      const mira = (tr, y) => { const j = en(tr, y), p = tr.pts[j], t = j * DT; return { p: p.clone(), t, d: Math.hypot(p.x - F0.x, p.z - F0.z) }; };
      if (tirar && k < 45) { let tr = cae(rnd(.7, 1) * vf * 3), q; for (let j = 0; tr && j < 3; j++) { q = mira(tr, .42); if (.93 + Math.max(0, q.d - 2.35) / vf <= q.t && .70 + (q.d - .35) / vf > q.t) return { tr, I: { ...q, lance: true }, aire: true }; tr = cae(vf * (q.t - .815) + 1.35); } continue; }
      const tr = cae((fac ? rnd(.15, .7) : dif < .35 ? rnd(.2, .65) : rnd(.65, 1.02)) * vf * 3.2); if (!tr) continue; const q = mira(tr, 1.95); if (1.15 + Math.max(0, q.d - .35) / vf <= q.t) return { tr, I: { ...q, lance: false }, aire: true };
    } return null;
  },
  linea(F0, vf, inf, fac) {
    const h = Math.atan2(F0.x, -F0.z), r0 = Math.hypot(F0.x, F0.z), dif = fac || Math.random() < .68, e0 = .50 - this.gua() * .0022, [ra, rb] = inf ? [e0 - .03, e0] : [.64, .80]; let otra = null; for (let k = 0; k < 130; k++) {
      const s = (Math.random() < .5 ? -1 : 1) * (dif ? rnd(0, inf ? 3.6 : 11) : inf ? rnd(vf * (r0 / 38 - ra) + .3, vf * (r0 / 34 - rb) + 2.3) : rnd(7, 14)) * (fac ? .4 : 1), yaw = Math.atan2(F0.x + Math.cos(h) * s, -(F0.z + Math.sin(h) * s)) / RAD; if (Math.abs(yaw) > 43) continue; const tr = F.trayecto(inf ? rnd(33, 40) : rnd(33, 43), inf ? rnd(2, 10) : rnd(12, 21), yaw, V(0, .95, 0)); if (tr.foul || tr.hr) continue;
      for (let j = 10; j < (tr.bote < 0 ? tr.pts.length : tr.bote); j++) { const p = tr.pts[j], r = Math.hypot(p.x, p.z), t = j * DT; if (inf ? r < r0 - .4 : r < r0 - 24) continue; if (inf && r > r0 + 1) break; const d = Math.hypot(p.x - F0.x, p.z - F0.z); if (p.y > 2.15 || p.y < .3) continue; const re = inf ? .62 : .86; if (re + Math.max(0, d - .35) / vf <= t) { const x = { tr, I: { p: p.clone(), t, d, lance: false }, aire: true, linea: true }; if (dif) return x; otra ||= x; break; } if (!dif && p.y < 1.25 && rb + Math.max(0, d - 2.35) / vf <= t && ra + (d - .35) / vf > t) return { tr, I: { p: p.clone(), t, d, lance: true }, aire: true, linea: true }; }
    } return otra;
  },
  sencillo(F0, vf) { // cae delante: hay que cogerla y tirar a la base
    const h = Math.atan2(F0.x, -F0.z); for (let k = 0; k < 90; k++) { const s = rnd(-9, 9), yaw = Math.atan2(F0.x + Math.cos(h) * s, -(F0.z + Math.sin(h) * s)) / RAD; if (Math.abs(yaw) > 42) continue; const tr = F.trayecto(rnd(28, 37), rnd(6, 13), yaw, V(0, .9, 0)); if (tr.foul || tr.hr || tr.bote < 0 || tr.dist < 42) continue; const I = this.cruce(tr, F0, vf, { piso: true, alto: 1.1, reac: .8, tope: 6, lejos: 22 }); if (I && !I.lance && I.t > 1.8 && I.t < 4.2) return { tr, I }; } return null;
  },
  plan(m, op = {}) {
    const i = op.i ?? this.i(), inf = i < 5, nv = xNv(nivel()), P0 = F.puestos()[i], F0 = V(P0[0], 0, P0[1]), vf = this.corre(i), vR = 6.95 + nv * .12 + gauss() * .3, B = m.bases, fac = op.facil, x = Math.random(); let lim1 = F.tBase(1, vR), tipo, j = null;
    const dob = B[1] && m.outs < 2;
    if (op.tipo) tipo = op.tipo; else if (i === 1) tipo = x < .44 ? 'recibe' : x < .81 ? 'rodado' : x < .93 ? 'linea' : 'globo'; else if (inf) tipo = dob && (i === 2 || i === 3) && x < .34 ? 'pivote' : x < .78 ? 'rodado' : x < .92 ? 'linea' : 'globo'; else tipo = !fac && Math.random() < (m.drb ? .05 : .13) && Pared.busca(i) ? 'robo' : (B[1] || B[2]) && x < .42 ? 'sencillo' : x < (B[1] || B[2] ? .76 : .64) ? 'elevado' : 'linea';
    if (tipo === 'robo') { const q = Pared.q || Pared.busca(i); Pared.q = null; if (q) { m.drb = 1; return { tr: q.tr, rb: q.rb, I: { p: q.rb.p.clone(), t: q.rb.T, lance: false }, tipo, i, F0, vf, vR, inf: false, aire: true, lim1, R: [] }; } tipo = 'elevado'; }
    if (tipo === 'recibe' || tipo === 'pivote') { // la bola va a un compañero y te toca recibir su tiro
      const cu = tipo === 'recibe' ? [3, 3, 4, 2, 2][rnd(5) | 0] : i === 2 ? (Math.random() < .7 ? 3 : 4) : (Math.random() < .7 ? 2 : 1), Q = F.puestos()[cu], q = this.rodado(V(Q[0], 0, Q[1]), 6.6, 0, true); if (q && q.I.t < 2.6) { const b = tipo === 'recibe' ? 1 : 2, A = BASES[b], dir = V(q.I.p.x - A.x, 0, q.I.p.z - A.z).normalize(), malo = Math.random(), lado = rnd(-1, 1), y = tipo === 'pivote' ? 1.25 : malo < .4 ? rnd(.95, 1.4) : malo < .72 ? rnd(.22, .42) : rnd(1.85, 2.15); j = { tr: q.tr, I: q.I, cu, b, dir, alto: y, ds: lado * (tipo === 'pivote' ? .3 : .62), t: q.I.t + (tipo === 'pivote' ? .62 : .82) + Math.hypot(q.I.p.x - A.x, q.I.p.z - A.z) / (tipo === 'pivote' ? 24 : 33) }; if (j.t > (b === 1 ? lim1 : F.tBase(1, vR) - .35) - .12) j.t = (b === 1 ? lim1 : lim1 - .35) - rnd(.14, .4); } else tipo = 'rodado'; }
    if (tipo === 'rodado') j = !fac && Math.random() < .2 && this.rodado(F0, vf, lim1, fac, true) || this.rodado(F0, vf, lim1, fac); if (tipo === 'linea') j = this.linea(F0, vf, inf, fac); if (tipo === 'sencillo') j = this.sencillo(F0, vf); if (op.tipo === 'robo') return null; if (tipo === 'globo' || tipo === 'elevado' || !j) { if (!j && !['globo', 'elevado'].includes(tipo)) tipo = inf ? 'globo' : 'elevado'; j ||= this.elevado(F0, vf, inf, fac); }
    if (!j) return null; if (tipo === 'rodado') { const u = Math.random(), m_ = fac ? rnd(.8, 1.1) : (u < .5 ? rnd(.22, .5) : u < .86 ? rnd(.5, .85) : rnd(.85, 1.2)) - Dif.d().def; lim1 = clamp(j.I.t + (j.I.lance ? 1.27 : .73) + Math.hypot(j.I.p.x - BASES[1].x, j.I.p.z - BASES[1].z) / (32.6 + nv * .9) + m_, 3.8, 4.75);
      if (dob) lim1 = clamp(Math.max(lim1, j.I.t + (j.I.lance ? 1.27 : .73) + Math.hypot(j.I.p.x - BASES[2].x, j.I.p.z - BASES[2].z) / (32.6 + nv * .9) + 1.49 + rnd(-.34, .42)), 3.8, 4.85); } // con hombre en primera, la doble matanza sale apretada
    const pl = { ...j, tipo, i, F0, vf, vR, inf, lim1 }; pl.R = this.corredores(pl, m); return pl;
  },
  // Quién corre, hacia dónde y cuánto tarda en llegar. de 0 es el bateador
  corredores(pl, m) {
    const B = m.bases, v = pl.vR, R = [], pon = (de, a, lim, forz) => R.push({ de, a, lim, forz: !!forz }), uno = .3 + (27.4 - 3.4) / v, dos = .3 + (54.8 - 4.2) / v + .28, tC = pl.t ?? pl.I.t, x = pl.I.p.x, r = Math.hypot(pl.I.p.x, pl.I.p.z), nv = xNv(nivel());
    // lo que tarda la bola en llegar a la base con un brazo normal de esta liga: así la jugada sale apretada
    const bola = a => { const d = Math.hypot(pl.I.p.x - BASES[a].x, pl.I.p.z - BASES[a].z); return tC + 1.14 + d / ((32.6 + nv * .9) * (d > 45 ? .97 : 1)) - Dif.d().def; };
    if (['rodado', 'recibe', 'pivote'].includes(pl.tipo)) { pon(0, 1, pl.lim1, true); if (B[1]) pon(1, 2, uno, true); if (B[1] && B[2]) pon(2, 3, uno + .05, true); else if (B[2] && (m.outs === 2 || x > 0)) pon(2, 3, uno + .1); if (B[3]) { if (B[1] && B[2]) pon(3, 4, uno + .1, true); else if (m.outs === 2 || Math.random() < .5) pon(3, 4, uno + .15); } return R; }
    if (pl.tipo === 'sencillo') { pon(0, 1, 0, true); const va = B[2] && (m.outs === 2 || Math.random() < .82); if (B[3]) pon(3, 4, 0, true); if (B[2]) va ? pon(2, 4, clamp(bola(4) + rnd(-.48, .42), dos - 1.6, dos + .3)) : pon(2, 3, 0, true); if (B[1]) !B[2] || va ? pon(1, 3, clamp(bola(3) + rnd(-.48, .42), dos - 1.8, dos + .4)) : pon(1, 2, 0, true); return R; }
    // en el aire: el de tercera sale con el pisicorre si es profundo; en una línea, los corredores tienen que volver
    if (pl.linea && pl.inf) { for (let b = 1; b < 4; b++) if (B[b]) R.push({ de: b, a: b, lim: tC + 1.5, vuelve: true }); return R; }
    if (!pl.inf && m.outs < 2) { const pi = tC + 27.4 / v + .05; if (B[3] && r > 60 && pi < bola(4) + .5) pon(3, 4, Math.max(pi, bola(4) + rnd(-.45, .5))); if (B[2] && r > 70 && x > -10 && pi < bola(3) + .5) pon(2, 3, Math.max(pi, bola(3) + rnd(-.45, .5))); } return R;
  },
  // Lo que quedó: outs, bases, carreras. fuera: de dónde salió cada out; paso: se te fue la bola; malo: tiro malo
  aplica(m, pl, r) {
    const B = m.bases, nb = [0, 0, 0, 0]; let c = 0; const o0 = m.outs, va = (de, a) => { if (a > 3) c++; else nb[a] = de ? B[de] : 'x'; };
    if (pl.tipo === 'robo' && !r.fuera1) { for (let b = 3; b > 0; b--) if (B[b]) c++; c++; m.hits[m.alta ? 0 : 1]++; r.n = 4; } // se fue: anotan todos
    else if (r.paso) { const n = pl.inf ? 1 : pl.I.lance || pl.linea ? (Math.random() < .25 ? 3 : 2) : 2; for (let b = 3; b > 0; b--) if (B[b]) va(b, Math.min(4, b + n + (n === 1 && b === 2 && Math.random() < .6 ? 1 : 0) + (n === 2 && b === 1 && Math.random() < .5 ? 1 : 0))); va(0, n); r.n = n; if (!r.error) m.hits[m.alta ? 0 : 1]++; }
    else if (pl.aire) { m.outs++; const q = new Map(pl.R.map(x => [x.de, x])); for (let b = 3; b > 0; b--) if (B[b]) { const x = q.get(b); if (r.fuera.includes(b)) { m.outs++; continue; } va(b, Math.min(4, (x ? x.a : b) + (r.malo ? 1 : 0))); } }
    else { const q = new Map(pl.R.map(x => [x.de, x])); for (let b = 3; b >= 0; b--) if (b ? B[b] : true) { const x = q.get(b); if (r.fuera.includes(b)) { m.outs++; continue; } let a = x ? x.a : b; if (pl.tipo === 'sencillo' && !b && r.lento) a = 2; if (r.malo) a = Math.min(4, a + 1); while (a < 4 && nb[a]) a--; va(b, a); } if (pl.tipo === 'sencillo') m.hits[m.alta ? 0 : 1]++; else if (!r.fuera.length && !r.malo && !r.error) m.hits[m.alta ? 0 : 1]++; }
    m.outs = Math.min(3, m.outs); if (m.outs > 2 && (!pl.aire && pl.tipo !== 'sencillo' || o0 > 1)) c = 0; m.bases = nb; P.anota(m, c); r.c = c; r.outs = m.outs - o0;
    const l = m.linea; l.dj = (l.dj || 0) + 1; if (r.error) l.de = (l.de || 0) + 1; if (r.grande) l.dg = (l.dg || 0) + 1; if (r.outs > 0 || pl.tipo === 'sencillo' && !r.lento && !r.malo && !r.paso) l.dh = (l.dh || 0) + 1; return r; // dh: las que hiciste
  },
};

/* ---------- Tu equipo en el terreno: se arma una vez por partido y espera escondido ---------- */
let banca = null;
const ladoCampo = () => ({ campo: campo.slice(), pit, rec, amp }), verLado = (L, v) => { for (const m of [...L.campo, L.rec, L.amp]) if (m) m.g.visible = v; };
const ponLado = L => { campo.length = 0; campo.push(...L.campo); pit = L.pit; rec = L.rec; amp = L.amp; };
function hacerMiEquipo(e, local, i) { const r = ladoCampo(); campo.length = 0; hacerRival(e, local, false, { banca: 1, yo: i }); const m = ladoCampo(); verLado(m, false); ponLado(r); banca = { mio: m, riv: r }; }
function cambiaLado(mio) { if (!banca) return; const v = mio ? banca.mio : banca.riv; if (campo[0] === v.campo[0]) return; verLado(mio ? banca.riv : banca.mio, false); ponLado(v); verLado(v, true); }
function defensor(y, e, local, arreos) { // tu pelotero con guante y gorra (con arreos: careta, peto, canilleras y mascotín); de pitcher no comparte las letras, porque el que batea va cambiando
  const ape = (y.nombre || '').trim().split(/\s+/).pop().slice(0, 12), o = { ...uniforme(e, local), tipo: 'heroe', piel: y.piel, barba: y.barba || 0, cara: Barba.rostro(y), medias: y.medias, lentes: y.lentes, cadena: y.cadena, trenzas: y.trenzas, ...(arreos ? { receptor: 1 } : { guante: 1 }), ...(y.mun ? { mun: 1, prot: Prot.de(y, e).prot } : {}), num: String(y.num ?? 27), apellido: ape || 'Prospecto', zapato: '#1b1c20', zap: Zap.de(y), ...Cr.viste(y), ...Cuerpo.de(y), ...(esP(y) && y.tz ? { zurdo: 1 } : {}), ...(esP(y) && y.pt !== 0 ? { pt: 1 } : {}) };
  const v = yo?.o, igual = v?.texto && !v.zurdo && !esP(y) && ['camisa', 'letra', 'borde', 'num', 'apellido', 'pecho', 'ini', 'gLetra', 'gBorde', 'blo', 've', 'bv'].every(k => v[k] === o[k]), m = Pel.crear(igual ? Object.assign(o, { texto: v.texto }) : conTexto(o)); // las letras son las mismas que las del que batea: no se pintan dos veces
  if (igual) { const q = m.quitar; m.quitar = () => { o.texto = null; q(); }; } m.casco(false); m.yo = true; if (o.zurdo) { m.g.scale.x = -1; m.zurdo = true; } return m;
}
function bateadorNpc(e, local, k = 0) { // el que batea cuando tú no
  const m = Pel.crear(conTexto({ ...uniforme(e, local, k), tipo: 'corr', cara: [2, 5, 7, 9, 0, 3][k % 6], barba: k % 4, num: String([9, 28, 14, 6, 41, 33][k % 6]), apellido: apell(e)[(k * 7 + 3) % 20], chico: 1, bate: 1, madera: BATES[k % 5], bt: [0, 1, 10, 2, 5, 0, 7, 6, 3, 0, 8, 4][k % 12] }));
  m.base = 0; m.g.position.set(-.98, 0, .62); m.g.rotation.y = Math.PI / 2; m.puno = [1, 1]; m.anim(Pel.guardia(m), { ciclo: true, mezcla: 0 }); Mo.S.add(m.g); return m;
}
const DESL = { desliza: { x: 3.5, fin: 1.24 }, zambulle: { x: 3.14, fin: 1.55 } }, esDesl = m => !!DESL[m.act]; // de pies o de cabeza: hasta dónde llega y cuándo ya está de pie
const deCabeza = m => { const o = m === yo ? (AL && !AL.mio ? 0 : (Du.on ? miPerfil() : G?.yo)?.des | 0) : 0; return o === 1 ? false : o === 2 ? true : Math.random() < (m === yo ? .45 : .3); };
// Deslizarse: el cuerpo recorre lo que falta y los pies (o las manos) llegan a la base .62 s después
function desliza(m, B, t = 0) { const d = V(B.x - m.g.position.x, 0, B.z - m.g.position.z), L = d.length(); d.divideScalar(L || 1); m.g.rotation.y = Math.atan2(d.x, d.z); const cl = deCabeza(m) ? 'zambulle' : 'desliza'; if (cl === 'zambulle') m.puno = [.08, .12]; m.anim(cl, { t, mezcla: .09 }); Son.toca('bate2', .12, { vel: .6 }); return { d, P0: m.g.position.clone(), extra: L - DESL[cl].x, t0: reloj, polvo: 0 }; }
function seDesliza(c, m, dt) { const q = c.des, u = clamp((reloj - q.t0) / .62); if (esDesl(m)) { m.g.position.copy(q.P0).addScaledVector(q.d, q.extra * smooth(u)); if (u > .25 && u < .98 && reloj > q.polvo) { q.polvo = reloj + .05; Fx.polvo(m.hueso('cadera', _v2).setY(.1), 3, .9); } if (m.t > DESL[m.act].fin) { asienta(m); m.anim('parado', { ciclo: true, mezcla: .3 }); return true; } } void dt; return !esDesl(m); }
const _v2 = V();
// Los movimientos que avanzan solos (tirarse, deslizarse) dejan el cuerpo lejos de su punto: esto lo asienta donde quedó
function asienta(m) { const p = m.pose.p, a = m.g.rotation.y, al = m.o.alto || 1, x = p[0] * al * m.g.scale.x, z = p[2] * al; m.g.position.x += Math.cos(a) * x + Math.sin(a) * z; m.g.position.z += -Math.sin(a) * x + Math.cos(a) * z; p[0] = 0; p[2] = 0; }

/* ---------- Lo que se dibuja encima: el aro que se cierra, las bases para tirar y los botones del robo ---------- */
const _v = V();
const aPantalla = p => { _v.copy(p).project(Mo.C); return { x: (_v.x * .5 + .5) * Mo.w, y: (-_v.y * .5 + .5) * Mo.h, ok: _v.z < 1 }; };
const Capa = {
  aro(p, k, c = '', t = '') { const e = $('#aroD'); if (!p) { e.hidden = true; return; } const q = aPantalla(p); e.hidden = !q.ok; e.className = c; e.style.transform = `translate(${q.x.toFixed(1)}px,${q.y.toFixed(1)}px)`; e.firstElementChild.style.transform = `scale(${clamp(k, .3, 3.2).toFixed(3)})`; const l = e.lastElementChild; if (l.textContent !== t) l.textContent = t; },
  bases(op, mejor, f) { // el diamante: solo se encienden las bases donde hay out
    const e = $('#tira'); if (!op) { e.hidden = true; e.innerHTML = ''; return; } e.innerHTML = [2, 3, 1, 4].map(b => `<button data-b="${b}" class="b${b}${b === mejor ? ' mejor' : ''}" ${op.includes(b) ? '' : 'disabled'} aria-label="Tirar a ${NB[b]}"><i></i>${b === 4 ? 'Home' : b + 'ª'}<kbd class="kt">${' DWAS'[b]}</kbd>${Control.k([0, 1, 3, 2, 0][b])}</button>`).join(''); e.hidden = false; e.querySelectorAll('button:not(:disabled)').forEach(x => x.onpointerdown = ev => { ev.preventDefault(); ev.stopPropagation(); f(+x.dataset.b); });
  }, ritmo(k) { $('#tira').style.setProperty('--r', k.toFixed(3)); },
  limpia() { this.aro(null); this.bases(null); $('#rob').hidden = true; Fx.marca(false); Tecla.ve(false); },
};

/* ---------- El teclado, solo en la computadora: W A S D o las flechas para correr y para tirar, espacio para coger ---------- */
const Tecla = {
  on: new Set(), mq: matchMedia('(hover:hover) and (pointer:fine)'), movil: /Android|iPhone|iPad|iPod|Mobile/i.test(navigator.userAgent), get pc() { return this.mq.matches && !this.movil; },
  C: { KeyW: 'w', ArrowUp: 'w', KeyA: 'a', ArrowLeft: 'a', KeyS: 's', ArrowDown: 's', KeyD: 'd', ArrowRight: 'd', Space: 'e', Digit1: '1', Digit2: '2', Digit3: '3', Digit4: '4', Numpad1: '1', Numpad2: '2', Numpad3: '3', Numpad4: '4' },
  BASE: { w: 2, a: 3, d: 1, s: 4, 1: 1, 2: 2, 3: 3, 4: 4 }, eje: (a, b) => Tecla.on.has(a) - Tecla.on.has(b) || (a === 'd' ? Control.palo[0] || Control.cruz[0] : Control.palo[1] || Control.cruz[1]), // con el control, la palanca
  luz() { $$('#teclas kbd').forEach(q => q.classList.toggle('on', Tecla.on.has(q.dataset.k))); }, ve(v, solo) { const e = $('#teclas'); e.className = solo ? 'solo' : ''; if (e.hidden === !v) return; e.hidden = !v; if (v) this.luz(); },
  prepara() { document.documentElement.classList.toggle('pc', this.pc); if (this.pc) document.activeElement?.blur?.(); },
};
addEventListener('keydown', e => {
  const k = Tecla.C[e.code]; if (!k || e.ctrlKey || e.metaKey || e.altKey) return; const f = Juego.def?.tecla; if (!e.repeat) Tecla.on.add(k); if (!f || UI.pausa) return;
  e.preventDefault(); e.stopPropagation(); if (!e.repeat) { Tecla.luz(); f(k); }
}, true);
addEventListener('keyup', e => { const k = Tecla.C[e.code]; if (!k) return; Tecla.on.delete(k); if (Juego.def?.tecla && !UI.pausa) { e.preventDefault(); e.stopPropagation(); Tecla.luz(); } }, true);
addEventListener('blur', () => { Tecla.on.clear(); Tecla.luz(); });

/* ---------- La jugada completa: lanzamiento, batazo, llegar, coger y tirar ---------- */
function escenaDef(pl, m, ses, op = {}) {
  return new Promise(fin => {
    Fildeo.arma(); const mio = colorMio(), r = op.riv || equipo(m.riv), local = localMio(), f = campo[pl.i], b = Fx.bola, tr = pl.tr, gua = Defensa.gua(), bra = Defensa.bra(), h = V(pl.F0.x, 0, pl.F0.z).normalize(), lat = V(-h.z, 0, h.x);
    UI.vista = 'juego'; $('#pod').hidden = true; Tele.nitido(); limpiaBolas(); yo.g.visible = false; quitar(corr); hacerCorredores(m.bases, r, !local); const bat = bateadorNpc(r, !local, (m.ent || 0) * 3 + (m.dv || 0) + (m.outs || 0)); corr.push(bat);
    for (const q of campo) { q.g.visible = true; q.mira = null; q.alcance = null; if (q !== pit) { q.g.position.copy(q.casa); mirarA(q, 0, 0); q.anim(Fildeo.cual(campo.indexOf(q)), { ciclo: true, t: rnd(1.6), mezcla: 0 }); q.mezcla = 0; } } rec.g.visible = amp.g.visible = true; posReceptor(); pit.g.position.copy(pit.casa); pit.g.rotation.y = 0;
    const PRE = op.abre ? 2.9 : op.seguido ? 1.35 : 1.75, t0 = reloj + PRE, tS = -.46, VP = V(0, 1.7, -17), BB = V(0, .9, 0); pit.anim('set', { ciclo: true, mezcla: 0 });
    const recibe = pl.tipo === 'recibe' || pl.tipo === 'pivote', base = recibe ? BASES[pl.b] : null, com = recibe ? campo[pl.cu] : null; // recibes el tiro de un compañero
    let I = pl.I; const izq = recibe ? V(pl.dir.z, 0, -pl.dir.x) : null, est_ = recibe ? pl.alto > 1.6 ? 'estiraa' : pl.alto < .6 ? 'estirab' : 'estira' : ''; let gd = recibe ? base.clone().addScaledVector(pl.dir, .18 + { estira: 1.48, estirab: 1.40, estiraa: .42 }[est_]).addScaledVector(izq, pl.ds).setY(pl.alto) : I.p, tI = recibe ? pl.t : I.t, alta = !recibe && pl.aire && I.p.y > 1.25;
    const M_ = recibe ? base.clone().addScaledVector(pl.dir, .18) : V(I.p.x + h.x * (alta ? .30 : .42), 0, I.p.z + h.z * (alta ? .30 : .42)); if (recibe) { const s = pl.F0.clone().sub(base).setY(0); f.g.position.copy(base).addScaledVector(s.normalize(), Math.min(5.5, pl.F0.distanceTo(base))); }
    let Q = recibe ? M_ : null, v = 0, tap = null, est = 'espera', lanceT = null, quien = null, tC = null, cal = 0, S = null, t = -PRE, listoYa = false, nota = '', pasoYa = false, dirL = null, L0 = null, lej = 0, tiro = null, segundo = null, ops = [], mejor = 0, tPerf = 0, res = null, tFin = null, cam = 0, relevo = false, swing = false, golpe = false, sono = {}, corta = false, carga = false;
    const cgT = -(bat.o.bt ? Pel.dur(Pel.carga(bat)) - .04 : .42) - .16, una = (k, g) => { if (!sono[k]) { sono[k] = 1; g(); } }, corredores = corr.filter(x => x !== bat).map(x => ({ m: x, R: pl.R.find(y => y.de === x.base), s: x.base + 2.8 / 27.4 })), CB = { m: bat, R: pl.R.find(y => y.de === 0) || { de: 0, a: 1, lim: pl.lim1 }, s: 0, bat: true }; corredores.push(CB);
    const reac = .46 - gua * .0022, vT = Defensa.tiro(), dHasta = a => Math.hypot(a.x - f.g.position.x + aj.x, a.z - f.g.position.z + aj.z), ayuda = (G.yo.defn || 0) < 4, sola = pl.linea && pl.inf ? -.1 : !pl.aire && I.t < 1.3 ? .04 : (pl.aire && !pl.linea ? .42 : .28) + clamp(xNv(nivel()), 0, 5) * .025; // si no tocas, arranca solo un poco después; tocar rápido te gana pasos
    const suelto = g => pl.R.filter(x => !res?.fuera.includes(x.de) && g(x));
    // cl: con qué movimiento la coges. aj: lo que se corre el dibujo para que el guante caiga en la bola (la jugada sigue contando desde tu sitio de siempre)
    let cl = null, imp = false, alerta = false, mc = null; const aj = V(), sitio = V(), real = () => _r.copy(f.g.position).sub(aj), _r = V(), quieto = () => f.act === 'alerta' && f.t < .62;
    Juego.def = { get fase() { return est; }, get t() { return t; }, get lej() { return lej; }, get lanceT() { return lanceT; }, get I() { return I; }, get tI() { return tI; }, get punto() { return I.p; }, get M() { return M_; }, get man() { return man && !fijo; }, get hay() { return hay; }, f, pl, ideal: null, ops: null, tecla: k => {
      if (est === 'tira') { const a = k === 'e' ? mejor : Tecla.BASE[k]; if (a) lanza(a); return; } if (k === 'e') { if (toque) toque(null); return; }
      if ('wasd'.includes(k) && !recibe && !fijo && tap === null && est !== 'lance') { clava = false; toco = true; if (!man) { if (cl) { f.g.position.sub(aj); aj.set(0, 0, 0); cl = null; } man = true; Q = null; vel.set(0, 0, 0); if (v > .5) vel.set(Math.sin(f.g.rotation.y) * v, 0, Math.cos(f.g.rotation.y) * v); } }
    } };

    /* con el teclado corres tú, y el punto donde se cruzan la bola y tú cambia según para dónde vas */
    const AD = V(-h.x, 0, -h.z), DE = V(-lat.x, 0, -lat.z), vel = V(), mk = I.p.clone(), r0 = Math.hypot(pl.F0.x, pl.F0.z), vK = pl.vf * 1.04, pad = Control.usa, ayudaK = (pad || Tecla.pc) && ((pad ? Ajustes.tdefp : Ajustes.tdef) || 0) < 8; let man = (pad || Tecla.pc && !Ajustes.raton) && !recibe, raton = false, fijo = false, clava = false, toco = false, hay = true, iman = 0, lanK = null; Tecla.prepara(); Tecla.ve(Tecla.pc && !pad, recibe);
    const cruza = n => { // si sigues como vas, ¿te pasa por el lado? Si no, lo más pronto que puedes llegar, de pie o tirándote
      const P = tr.pts, g = f.g.position, fin_ = pl.aire && tr.bote > 0 ? tr.bote : tr.regla ? tr.cruce : P.length + 400, tope = r0 + (pl.inf ? 9 : 16), T_ = n ? 9 : 14, ex = n ? n.x * vK : 0, ez = n ? n.z * vK : 0, lx = (vel.x - ex) / T_, lz = (vel.z - ez) / T_, tarda = vK * .11 * (1 - clamp(vel.length() / vK)); let s = null, ds = .62, pie = null; lanK = null;
      for (let k = Math.ceil(t / DT) + 2; k < fin_; k++) {
        const p = P[Math.min(k, P.length - 1)], q = k * DT - t; if (!pl.aire && Math.hypot(p.x, p.z) > tope || pie !== null && k > pie + 60) break; if (pl.aire ? p.y > 2.1 || p.y < .1 : pl.tipo === 'sencillo' ? k < tr.bote || p.y > 1.1 : p.y > 1.3) continue;
        const o = pl.aire && p.y > 1.25 ? .30 : .42, x = p.x + h.x * o - g.x, z = p.z + h.z * o - g.z, d = Math.hypot(x, z), a = 1 - Math.exp(-T_ * q), e = Math.hypot(x - ex * q - lx * a, z - ez * q - lz * a);
        if (e < ds) { ds = e; s = k; } if (pie === null && d <= .35 + vK * q - tarda) pie = k; if (lanK === null && q > .34 && p.y < 1.35 && d <= 2.35 + (n ? vK * q - tarda : Math.max(0, vel.x * x + vel.z * z) / Math.max(.1, d) / T_)) lanK = k;
      }
      if (s !== null) return [s, false]; if (lanK !== null && (pie === null || pl.tipo !== 'sencillo' && (pie - lanK) * DT > .4 || !n && lanK * DT - t < .55)) return [lanK, true]; return pie === null ? null : [pie, false];
    };
    const fija = (k, lance) => { const p = tr.pts[Math.min(k, tr.pts.length - 1)]; I = { p: p.clone(), t: k * DT, lance }; gd = I.p; tI = I.t; alta = !!pl.aire && p.y > 1.25; const o = alta ? .30 : .42; M_.set(p.x + h.x * o, 0, p.z + h.z * o); };
    const conTeclas = dt => {
      const g = f.g.position, kx = Tecla.eje('d', 'a'), kz = Tecla.eje('w', 's'); let n = kx || kz ? V().addScaledVector(DE, kx).addScaledVector(AD, kz).normalize() : null, solo = false; if (n) toco = true; else clava = false; if (clava) n = null; else if (!n && !toco && pl.linea && pl.inf && t > reac - .1) { n = V(M_.x - g.x, 0, M_.z - g.z); solo = n.length() > .15; n = solo ? n.normalize() : null; } const c = cruza(n); // en las líneas al cuadro no da tiempo: el primer paso lo da él solo
      hay = !!c; if (c) fija(c[0], c[1]);
      const x = M_.x - g.x, z = M_.z - g.z, D = Math.hypot(x, z); iman = 0; if (solo) iman = 1; else if (n && hay && D > .02) { // si vas más o menos para el aro, las piernas te llevan derecho
        const A = aPantalla(g), B = aPantalla(M_), sx = B.x - A.x, sy = A.y - B.y, sl = Math.hypot(sx, sy), co = Math.max((n.x * x + n.z * z) / D, A.ok && B.ok && sl > 6 ? (kx * sx + kz * sy) / sl / Math.hypot(kx, kz) : -1); iman = smooth(clamp((co - .42) / .30)); n.x = lerp(n.x, x / D, iman); n.z = lerp(n.z, z / D, iman); n.normalize(); }
      const u = 1 - Math.exp(-dt * (n ? 9 : 14)); vel.x += ((n ? n.x * vK : 0) - vel.x) * u; vel.z += ((n ? n.z * vK : 0) - vel.z) * u; v = Math.hypot(vel.x, vel.z);
      if (n && iman > .5 && D <= Math.max(.12, v * dt * 1.2)) { g.x = M_.x; g.z = M_.z; vel.set(0, 0, 0); v = 0; clava = true; } else { g.x += vel.x * dt; g.z += vel.z * dt; const R = Math.hypot(g.x, g.z), L = Est.radio(clamp(Math.atan2(g.x, -g.z), -.78, .78)) - 1.1; if (R > L) { g.x *= L / R; g.z *= L / R; } const fo = (Math.abs(g.x) + g.z) / Math.SQRT2 - 5; if (fo > 0) { g.x -= Math.sign(g.x) * fo / Math.SQRT2; g.z -= fo / Math.SQRT2; } }
      if (v > .8) { girar(f, Math.atan2(vel.x, vel.z), dt, 13); marcha(f, v); } else { girar(f, Math.atan2(b.position.x - g.x, b.position.z - g.z), dt); if (!quieto()) f.anim('listo', { ciclo: true, mezcla: .25 }); }
      const D1 = Math.hypot(M_.x - g.x, M_.z - g.z), ha = D1 > .01 ? Math.max(0, (vel.x * (M_.x - g.x) + vel.z * (M_.z - g.z)) / D1) : 0; lej = hay ? Math.max(0, D1 - Math.max(0, tI - t) * (iman > .5 ? vK : ha)) : 9; if (hay && !I.lance && t > tI - .44 && lej < .95 && D1 < 1.4) { fijo = true; Q = M_; }
    };

    /* tocar: primero el sitio, después el momento de cerrar el guante, y al final la base */
    toque = ev => { // ev: el toque o el clic; con la barra de espacio no viene nada
      if (est === 'corre' || est === 'espera' && t > 0) {
        if (man && !fijo) { if (hay && !I.lance && lej > .95 && lanK !== null && lanK * DT - t < .64) fija(lanK, true); if (!hay && !ev) return; } const lan = !recibe && (man && !fijo ? I.lance : lej > .5 && lej <= 2.55), id = lan ? tI - .38 : tI; // el momento bueno: de cerrar el guante o de tirarse
        if (t < id - (lan ? .25 : pl.linea && pl.inf ? .38 : .33)) { if (!recibe && Q !== M_ && (ev || !man)) { raton = !!ev; if (man && !toco) fija(Math.round(pl.I.t / DT), pl.I.lance); man = false; Q = M_; Fx.marca(true, I.p, .8, '#ffffff'); Son.toca('clic', .5); } return; } // falta: es para arrancar
        if (tap === null) { tap = t; if (man && !lan) { fijo = true; Q = M_; } if (est === 'corre' && lan) seTira(); else Capa.aro(gd, 1, Math.abs(tap - tI) < .08 ? 'bien' : 'ya'); }
      } else if (est === 'tira') lanza(mejor);
    };
    const seTira = () => { est = 'lance'; lanceT = t; dirL = V(I.p.x - f.g.position.x, 0, I.p.z - f.g.position.z); L0 = f.g.position.clone(); const d = Math.max(.2, dirL.length()); dirL.normalize(); L0.k = d - 2.8; f.g.rotation.y = Math.atan2(dirL.x, dirL.z); f.anim('zambulle', { t: .02, mezcla: .08 }); Son.abanico(); ritmo = .55; Capa.aro(null); };
    const atrapa = (c, ya) => { // c: 3 perfecta, 2 buena, 1 se le movió
      quien = f; tC = t; cal = c; est = 'tira'; Tecla.ve(false); Son.mascota(); Fx.marca(false); try { navigator.vibrate?.(c > 2 ? 30 : 14); } catch {} Control.vibra(.25, .5, c > 2 ? 130 : 70); if (alta || pl.aire) { res = { fuera: [], aire: true }; } else res = { fuera: [] };
      if (recibe) { const lim = pl.b === 1 ? pl.lim1 : pl.R.find(x => x.a === 2)?.lim ?? 9; if (t < lim) { res.fuera.push(pl.b === 1 ? 0 : 1); una('out', () => cantaOut(pl.b)); } else una('quieto', () => { UI.canto('¡Quieto!', 'Llegó primero'); }); }
      else if (pl.aire) una('aire', () => { UI.canto(lanceT !== null ? '¡Qué atrapada!' : '¡Out!', lanceT !== null ? 'Te tiraste y la cogiste' : pl.linea ? 'De línea' : 'La atrapaste', lanceT !== null ? 'oro' : ''); Son.grito(lanceT !== null ? 1 : .6); Est.animo = 1.4; Voz.coge(pl, lanceT !== null); }); else Voz.coge(pl, lanceT !== null);
      const o0 = m.outs + (pl.aire ? 1 : 0) + res.fuera.length; ops = o0 > 2 ? [] : opciones(); if (lanceT !== null) res.lance = true; if (!ops.length) { tFin = t + (pl.aire || recibe ? 1.5 : .5); est = 'cierra'; toque = () => { if (reloj - t0 > tC + .4) tFin = t; }; return; }
      const ya_ = lanceT !== null ? .80 : recibe ? .16 : pl.inf ? .26 : .42; S = tC + ya_ + (c < 2 ? .42 : c < 3 ? .08 : 0) + (ya ? .12 : 0); tPerf = S + .2; mejor = elMejor(); if (Control.usa) UI.nota(ayudaK ? `Cuando el aro se cierre: ${Control.l(1)} primera, ${Control.l(3)} segunda, ${Control.l(2)} tercera, ${Control.l(0)} home` : ''); else if (Tecla.pc && ayudaK) UI.nota('Tira con W A S D cuando el aro se cierre, o con espacio a la que brilla'); else if (ayuda) UI.nota('Toca la base cuando el aro se cierre'); Capa.bases(ops, mejor, lanza); Juego.def.ops = ops; Juego.def.mejor = mejor; Juego.def.ideal = tPerf; if (c < 2) UI.pitch('Se te movió en el guante');
    };
    const opciones = () => { const L = new Set(); for (const x of pl.R) { if (res.fuera.includes(x.de) || x.lim <= t + .35) continue; if (x.vuelve || pl.aire || x.forz || pl.tipo === 'sencillo' || x.lim > t + .5) if (x.lim) L.add(x.a); } if (pl.tipo === 'sencillo') L.add(2); return [...L].filter(a => a > 0 && !(recibe && a === pl.b)).sort(); };
    const llega = (a, extra = 0) => { const B = BASES[a], d = dHasta(B); return Math.max(t, S) + .28 + extra + d / vT; };
    const elMejor = () => { let k = ops[0], w = -9; for (const a of ops) { const x = pl.R.find(y => y.a === a && !res.fuera.includes(y.de)); const g = x ? Math.min(.8, x.lim - llega(a) - (x.forz ? 0 : .2)) + (a === 4 ? .5 : a === 2 && x.forz && m.outs < 2 ? .35 : a === 3 ? .1 : 0) - (x.lim - llega(a) < .02 ? 1.4 : 0) : -.9; if (g > w) { w = g; k = a; } } return k; };
    const lanza = a => {
      if (est !== 'tira' || t < S - .04 || !ops.includes(a)) return; const ciclo = .56, e = t < tPerf ? tPerf - t : Math.abs(((t - tPerf + ciclo / 2) % ciclo) - ciclo / 2), kg = Dif.d().g, q = e < .075 * kg ? 3 : e < .16 * kg ? 2 : 1, B = BASES[a], d = dHasta(B), sal = t + (pl.inf ? .25 : .36), vb = vT * [0, .93, 1, 1.04][q] * (d > 45 ? .97 : 1), pm = q > 2 ? 0 : q > 1 ? .015 : clamp(.30 - bra * .0024 + (d > 30 ? .06 : 0), .05, .32), malo = Math.random() < pm;
      est = 'vuela'; UI.nota(''); Capa.bases(null); tiro = { a, de: null, t: sal, dur: d / vb, q, malo, B: B.clone().setY(1.2) }; Juego.def.ops = null; f.anim('tira', { t: Math.max(0, .39 - (sal - t)), mezcla: f.act === 'armado' ? .12 : .18 }); UI.pitch(q > 2 ? 'Tiro perfecto' : q > 1 ? 'Buen tiro' : malo ? 'Se te fue el tiro' : 'Tiro forzado'); Voz.tira(a);
      const x = pl.R.find(y => y.a === a && !res.fuera.includes(y.de)), tA = sal + tiro.dur + (q < 2 ? .06 : 0); tiro.x = x; tiro.out = !malo && !!x && x.lim > 0 && tA + (x.forz ? 0 : .16) < x.lim; tiro.lleg = tA; if (pl.tipo === 'sencillo' && t > tC + 2.1) res.lento = true;
    };
    const cantaOut = a => { UI.canto('¡Out!', a === 4 ? '¡Lo sacaste en el plato!' : `Out en ${NB[a]}`, a > 2 && !pl.R.find(x => x.a === a)?.forz ? 'oro' : ''); Son.grito(a > 2 ? 1 : .6); Est.animo = 1.3; };
    const cierra = () => { ritmo = 1; Tele.nitido(); for (const q of campo) q.alcance = null; toque = null; paso = () => {}; Fx.estela(false); b.visible = false; Capa.limpia(); UI.nota(''); Juego.def = null; if (Control.usa) { Ajustes.tdefp = Math.min(99, (Ajustes.tdefp || 0) + 1); pon('batazo-ajustes', Ajustes); } else if (Tecla.pc) { Ajustes.tdef = Math.min(99, (Ajustes.tdef || 0) + 1); if (toco) delete Ajustes.raton; else if (raton) Ajustes.raton = 1; pon('batazo-ajustes', Ajustes); } $('#pod').hidden = false; res.grande = !!(res.fuera.length + (pl.aire ? 1 : 0) > 1 || res.lance && (res.fuera.length || pl.aire) || tiro?.out && tiro.a > 2 && !tiro.x.forz); fin(res); };

    paso = (_, dt) => {
      if (ses !== sesion) { Capa.limpia(); Juego.def = null; return fin(null); } t = reloj - t0; if (UI.vista !== 'juego') return;
      /* lanzamiento y batazo */
      if (t < 0) { const ini = tS - 1.525; if (t > ini && pit.act !== 'lanza') pit.anim('lanza', { t: Math.max(0, t - ini), mezcla: .2 }); if (t < tS) { b.visible = t > ini + .3; pit.mano('R', b.position); } else { const u = (t - tS) / -tS; VP.y > 0 && una('sale', () => { pit.mano('R', VP); }); b.visible = true; b.position.lerpVectors(VP, BB, u); b.position.y += u * (1 - u) * .5; } if (t > -.36 && !alerta) { alerta = true; Fildeo.alerta(campo, pit); } if (t > cgT && !carga) { carga = true; bat.anim(Pel.carga(bat), { mezcla: .16 }); } if (t > -.24 && !swing) { swing = true; bat.swing(.4, .4, SW0, (Pel.clips.tc - SW0) / .24, .06); } }
      else if (!golpe && pl.tipo === 'robo') { golpe = true; bat.vel = 1; Son.batazo(1); Fx.chispas(BB, 20, ['#fff', '#ffd23f'], 5, 4); Son.uy(); rec.anim('parado', { ciclo: true, mezcla: .5 }); amp.anim('parado', { ciclo: true, mezcla: .5 }); Tecla.ve(false); Pared.juega({ tr, rb: pl.rb, f, qte: true, mio: true, ses, scene: 1, bat, vf: pl.vf }).then(ok => { if (ok === null) return fin(null); res = { fuera: [], fuera1: ok, lance: ok, aire: true, paso: !ok }; if (!ok) UI.hud(m, 0, 0); cierra(); res.grande = ok; }); return; }
      else if (!golpe) { golpe = true; est = recibe ? 'espera' : 'corre'; bat.vel = 1; Son.batazo(.75); Fx.chispas(BB, 14, ['#fff', '#ffd23f'], 4, 3); Voz.sale(pl); rec.anim('parado', { ciclo: true, mezcla: .5 }); amp.anim('parado', { ciclo: true, mezcla: .5 }); }
      /* la bola */
      if (t >= 0) { const i = t / DT, k = Math.min(i | 0, tr.pts.length - 1), z = Math.min(k + 1, tr.pts.length - 1);
        if (relevo) { const w = relevo, u = clamp((t - w.t) / w.dur); if (t < w.t) w.rc.mano(t > w.t - .3 ? 'R' : 'L', b.position); else if (u < 1) { w.de ||= b.position.clone(); b.position.lerpVectors(w.de, w.B, u); b.position.y += 4 * u * (1 - u) * .35; } else w.re.mano('L', b.position); }
        else if (tiro && t >= tiro.t) { tiro.de ||= b.position.clone(); const u = (t - tiro.t) / tiro.dur, B = tiro.malo ? tiro.fuera_ || (tiro.fuera_ = tiro.B.clone().add(V(rnd(-1, 1) > 0 ? 2.4 : -2.4, rnd(-.6, 1.6), rnd(-1.5, 1.5)))) : tiro.B; if (u < 1 || tiro.malo) { b.position.lerpVectors(tiro.de, B, Math.min(u, 1.9)); b.position.y = Math.max(.06, b.position.y + 4 * Math.min(u, 1) * (1 - Math.min(u, 1)) * Math.min(3.2, tiro.dur * tiro.dur * 1.25)); } else tiro.rc?.mano('L', b.position); }
        else if (quien) Fildeo.lleva = [f, est === 'vuela' || f.act === 'armado' || f.act === 'impulso' || f.act === 'tira' ? 'R' : 'L'];
        else if (recibe && t > I.t) { if (!com.tiene) { com.tiene = 1; Son.mascota(); } const s = pl.t - Math.hypot(I.p.x - base.x, I.p.z - base.z) / (pl.tipo === 'pivote' ? 24 : 33); if (t < s) com.mano(t > s - .3 ? 'R' : 'L', b.position); else { com.de ||= b.position.clone(); const u = (t - s) / (pl.t - s); b.position.lerpVectors(com.de, gd, Math.min(u, 1.25)); b.position.y += 4 * Math.min(u, 1) * (1 - Math.min(u, 1)) * .9; if (pl.alto < .5 && u > .82) b.position.y = Math.max(.05, lerp(.05, pl.alto, (u - .82) / .18)); } }
        else { b.position.lerpVectors(tr.pts[k], tr.pts[z], clamp(i - k)); b.rotation.x -= dt * 30; if (tr.bote > 0 && k > tr.bote) una('bote', () => { Son.bote(); Fx.polvo(tr.pts[tr.bote], 6, .7, Math.hypot(tr.pts[tr.bote].x, tr.pts[tr.bote].z) > 46 ? '#76805a' : '#a07a58'); }); }
      }
      const dc = Mo.C.position.distanceTo(b.position); b.scale.setScalar(clamp(dc * (pl.aire ? .075 : .06), 1.25, 9)); if (b.visible && !quien && !recibe && Fx.sube(b.position)) Fx.estela(true, b.position, '#ffffff', .8, .05, .35); else Fx.estela(false);
      if (UI.ultB !== b.position) f.mira = est === 'corre' || est === 'espera' ? b.position : null;

      /* tu pelotero */
      if (recibe) { // en la base, esperando el tiro
        const d = dHasta(M_); if (t > .25 && !quien) { if (d > .14 && t < tI - .42) ir(f, M_.x, M_.z, 6.2, dt); else { girar(f, Math.atan2(pl.dir.x, pl.dir.z), dt, 14); if (t < tI - .40) f.anim('listo', { ciclo: true, mezcla: .2 }); else { f.anim(est_, { t: clamp(.36 - (tI - t), 0, .36), mezcla: .12 }); f.g.position.lerp(_v.copy(M_).addScaledVector(izq, pl.ds - .17), 1 - Math.exp(-11 * dt)); } } }
      } else if (est === 'corre' && man && !fijo) conTeclas(dt);
      else if (est === 'corre') {
        if (!Q && t > reac + sola) Q = M_; // si te quedas pensando, las piernas arrancan solas
        const vm = pl.vf * (Q ? 1 : 0); v += (vm - v) * (1 - Math.exp(-dt * (Q ? 7 : 10))); const falta = Math.hypot(M_.x - real().x, M_.z - real().z); lej = Math.max(0, falta - Math.max(0, tI - t) * pl.vf * (Q === M_ ? 1 : 0));
        if (!cl && lej < .5 && falta < 1.45) { const n = Fildeo.escoge(gd.y, pl.aire, Fildeo.lado(f, pl.F0, M_)); if (t > tI - Pel.ev(n + '.toca') - .02) { cl = n; mc = Fildeo.sitio(f, n, I.p, sitio); f.anim(n, { t: Math.max(0, Pel.ev(n + '.toca') - (tI - t)), mezcla: .16 }); } }
        if (cl) { const L = real(); L.lerp(_v.set(M_.x, 0, M_.z), 1 - Math.exp(-14 * dt)); aj.set(mc.x - M_.x, 0, mc.z - M_.z).multiplyScalar(smooth(clamp((t - tI + Pel.ev(cl + '.toca')) / .3))); f.g.position.copy(L).add(aj); girar(f, Math.atan2(-f.g.position.x, -f.g.position.z), dt, 14); }
        else if (Q) { if (ir(f, Q.x, Q.z, Math.max(.6, v), dt)) { girar(f, Math.atan2(b.position.x - f.g.position.x, b.position.z - f.g.position.z), dt); f.anim(pl.aire && !pl.linea ? 'debajo' : 'listo', { ciclo: true, mezcla: .3 }); } } else { girar(f, Math.atan2(b.position.x - f.g.position.x, b.position.z - f.g.position.z), dt); if (!quieto()) f.anim('listo', { ciclo: true }); }
      } else if (est === 'lance') { const u = clamp((t - lanceT) / .40); f.g.position.copy(L0).addScaledVector(dirL, L0.k * smooth(u)); if (t > lanceT + .55) ritmo = 1; }
      if (f.act === 'zambulle' && f.t > Pel.ev('zambulle.arriba') + .2 && est !== 'lance') { asienta(f); f.anim('parado', { ciclo: true, mezcla: .3 }); }
      if (quien === f && est === 'tira') { if (f.act === 'zambulle' ? f.t > 1.0 : true) { const B = BASES[mejor]; if (f.act === 'zambulle') { if (f.t > 1.30) { asienta(f); f.anim('armado', { ciclo: true, mezcla: .25 }); } } else { const sube = cl ? f.act === cl && f.t < Pel.dur(cl) - .22 : t < tC + .22; if (!sube || cl && f.t > Pel.ev(cl + '.toca') + .18) girar(f, Math.atan2(B.x - f.g.position.x, B.z - f.g.position.z), dt, 9); if (!sube) { if (!pl.inf && !imp) { imp = true; f.anim('impulso', { mezcla: .18 }); } else if (f.act !== 'armado' && !(f.act === 'impulso' && f.t < Pel.dur('impulso') - .03)) f.anim('armado', { ciclo: true, mezcla: .22 }); } } } }
      if (est === 'cierra' && quien === f && cl && f.act === cl && f.t > Pel.dur(cl) + .15) f.anim('parado', { ciclo: true, mezcla: .45 });
      if (f.act === 'tira' && f.t > Pel.dur('tira') - .04) f.anim('listo', { ciclo: true, mezcla: .4 });
      if (est === 'vuela' && t < tiro.t + .3) girar(f, Math.atan2(tiro.B.x - f.g.position.x, tiro.B.z - f.g.position.z), dt, 18);

      if (!recibe && lanceT === null && t > 0 && (tC !== null || !pasoYa && hay && lej <= (man ? 1 : .6))) Fildeo.guante(f, tC !== null ? f.alcance?.p || I.p : I.p, t, tI, tC);
      if (est === 'cierra' && pasoYa && !recibe && f.act !== 'zambulle' && tFin - t < 1.45 && tFin - t > .15) ir(f, b.position.x, b.position.z, pl.vf * .8, dt);
      /* el momento de coger */
      if ((est === 'corre' || est === 'espera') && t > 0 && !quien && !pasoYa) {
        const vista = t > (man ? .06 : reac) && !recibe; if (man) { if (t < .1) mk.copy(I.p); else mk.lerp(I.p, 1 - Math.exp(-dt * 14)); } if (vista) Fx.marca(true, man ? mk : Q && Q !== M_ ? Q : I.p, pl.inf ? .75 : 1.15, (man ? fijo || clava || iman > .5 || lej < .95 : Q === M_) ? '#ffffff' : '#ffd21a', .55 + .35 * Math.sin(reloj * 11)); const lance = !recibe && (man && !fijo ? hay && I.lance : lej > .5), id = lance ? tI - .38 : tI, puede = recibe || lej <= 2.55; Juego.def.ideal = puede ? id : null; Juego.def.lance = lance;
        if (t > id - .66 && puede && tap === null) Capa.aro(gd, 1 + (id - t) / .66 * 1.9, lance ? 'lance' : '', lance ? '¡Tírate!' : ''); else if (tap === null) Capa.aro(null);
        if (!listoYa && t > .02) { listoYa = true; } if (Control.usa) { const A = Control.l(0); UI.nota(!ayudaK || tap !== null ? '' : recibe ? `Te viene el tiro: ${A} cuando el aro se cierre` : lance ? `¡${A} para tirarte!` : lej < .95 && (t > tI - 1 || v < .5) ? `${A} cuando el aro se cierre` : 'Corre al aro con la palanca'); } else if (Tecla.pc && (man || recibe)) { if (!document.hasFocus()) UI.nota('Haz clic en el juego para usar el teclado'); else if (!ayudaK) UI.nota(''); else UI.nota(recibe ? 'Te viene el tiro: espacio cuando el aro se cierre' : tap !== null ? '' : lance ? '¡Espacio para tirarte!' : lej < .95 && (t > tI - 1 || v < .5) ? 'Espacio cuando el aro se cierre' : 'Corre al aro con W A S D'); } else if (ayuda) UI.nota(recibe ? 'Toca cuando el aro se cierre' : t < tI - (lance ? 1.05 : .66) && Q !== M_ ? 'Toca el aro del terreno: ahí llega la bola' : puede && tap === null ? lance ? 'Toca para tirarte' : 'Toca cuando el aro se cierre' : '');
        if (recibe && t >= tI || !recibe && t >= tI && lej <= (man ? 1 : .5)) {
          const e = tap === null ? 9 : Math.abs(tap - tI), dif = recibe && pl.alto !== undefined && (pl.alto < .6 || pl.alto > 1.6), auto = tap === null, an = (pl.linea && pl.inf ? 1.45 : 1) * Dif.d().g, bien = e < (.075 + gua * .0005) * an ? 3 : e < (.16 + gua * .0009) * an ? 2 : e < .30 * an ? 1 : 0;
          if (auto && t < tI + .11) { /* todavía hay tiempo de cerrar el guante */ if (recibe || pl.aire) b.position.copy(gd); }
          else { const p = auto ? man ? clamp(.06 - gua * .0006, .005, .06) : clamp((dif ? .55 : pl.aire ? .10 : .20) - gua * .0021, .02, .5) : bien > 1 ? 0 : bien ? clamp(.22 - gua * .0018, .03, .2) : .5; if (Math.random() < p) sePaso(true); else { if (bien > 2) UI.pitch('Justo a tiempo'); else if (auto && !man) UI.pitch('La cogiste, pero lento'); atrapa(auto ? man ? 2 : 1 : Math.max(1, bien), auto && man); } }
        } else if (!recibe && (t >= tI + .02 && lej > .5 || man && !fijo && !hay && !pl.aire && Math.hypot(b.position.x, b.position.z) > Math.hypot(f.g.position.x, f.g.position.z) + 1.5)) sePaso(false);
      }
      if (est === 'lance' && !quien && !pasoYa && t >= tI - .02) { const e = Math.abs(lanceT - (tI - .38)), kg = Dif.d().g, ok = e < (.07 + gua * .0005) * kg ? 1 : e < (.16 + gua * .0007) * kg ? .55 : .05; if (Math.random() < ok) atrapa(2); else sePaso(false); }
      /* escoger la base */
      if (est === 'tira') { const k = t < S ? 2 : t < tPerf ? 1 + (tPerf - t) / .56 * 1.1 : 1 + ((.56 - (t - tPerf) % .56) % .56) / .56 * 1.1; Capa.ritmo(k); if (pl.R.every(x => !x.lim || t > x.lim - .1) && t > S + 1.4 || t > S + 3.4) { est = 'cierra'; Capa.bases(null); tFin = t + .6; if (!res.fuera.length && !pl.aire) { UI.canto(pl.tipo === 'sencillo' ? 'Sencillo' : '¡Quieto!', 'Te quedaste con la bola'); if (pl.tipo === 'sencillo') res.lento = true; } } }
      /* llegó el tiro */
      if (est === 'vuela') { const rc = tiro.rc ||= cubre(tiro.a); void rc; const fa = tiro.lleg - t; if (Math.abs((tiro.x?.lim ?? 99) - tiro.lleg) < .4 && fa < .34 && fa > -.05) ritmo = .42; else if (fa <= -.05) ritmo = 1; if (t > tiro.t + .12 && !corta && tiro.dur > .45) { corta = true; camBase(tiro.a, tiro.x); }
        if (fa <= 0) una('llego', () => { if (tiro.malo) { res.malo = res.error = true; UI.canto('Tiro malo', 'Avanzan los corredores'); Son.uy(); Voz.error(); tFin = t + 1.5; est = 'cierra'; return; } Son.mascota(); Fx.polvo(BASES[tiro.a], 6, .8);
          if (tiro.out) { res.fuera.push(tiro.x.de); const dm = pl.tipo === 'pivote' && res.fuera.length > 1; if (dm) { UI.canto('¡Doble matanza!', 'Dos outs con un batazo', 'oro'); Son.grito(1); Est.animo = 1.7; Voz.doble(); } else cantaOut(tiro.a); const o = m.outs + (pl.aire ? 1 : 0) + res.fuera.length, bx = pl.R.find(x => x.de === 0 && x.a === 1 && !res.fuera.includes(0)); if (tiro.a > 1 && tiro.x.forz && o < 3 && bx && !pl.aire && pl.tipo !== 'sencillo' && t + .66 + BASES[tiro.a].distanceTo(BASES[1]) / 33 < bx.lim + .05) { const re = campo[1] === f ? pit : campo[1]; relevo = { rc: tiro.rc, re, t: t + .60, dur: BASES[tiro.a].distanceTo(BASES[1]) / 33, B: BASES[1].clone().setY(1.2), x: bx }; est = 'relevo'; } else { if (!dm) Voz.out(tiro.a, res); tFin = t + 1.6; est = 'cierra'; } }
          else { UI.canto('¡Quieto!', tiro.x ? `Por ${Math.max(.02, tiro.lleg - tiro.x.lim).toFixed(2)} s` : 'No había a quién sacar'); Voz.quieto(); tFin = t + 1.4; est = 'cierra'; } }); }
      if (est === 'relevo') { const w = relevo, fa = w.t + w.dur - t; if (t > w.t + .02) una('cam2', () => { corta = true; camBase(1, w.x); }); ritmo = fa < .3 && fa > 0 ? .45 : 1; if (fa <= 0) una('doble', () => { Son.mascota(); if (w.t + w.dur < w.x.lim) { res.fuera.push(0); UI.canto('¡Doble matanza!', 'Dos outs con un batazo', 'oro'); Son.grito(1); Est.animo = 1.7; Voz.doble(); } else { UI.canto('¡Quieto en primera!', 'Cayó un out'); Voz.out(tiro.a, res); } tFin = t + 1.7; est = 'cierra'; }); }
      if (est === 'cierra' && ritmo < 1 && t > (relevo ? relevo.t + relevo.dur : tiro ? tiro.lleg : 0) + .10) ritmo = 1;
      if (tC !== null && t > tC + .28) Capa.aro(null); if (tFin !== null && t >= tFin) return cierra();

      /* compañeros */
      const va = tiro ? tiro.a : est === 'tira' ? mejor : 0; for (const q of campo) { if (q === f) continue;
        if (q === com && recibe) { const s = pl.t - Math.hypot(I.p.x - base.x, I.p.z - base.z) / (pl.tipo === 'pivote' ? 24 : 33); if (t > .3 && t < I.t + .02) { const hh = V(q.casa.x, 0, q.casa.z).normalize(), X = I.p.x + hh.x * .62, Z = I.p.z + hh.z * .62, D = Math.hypot(X - q.casa.x, Z - q.casa.z), vv = D / Math.max(.4, I.t - .5); if (t < I.t - .45 && D > .3) ir(q, X, Z, Math.max(1.6, vv), dt); else { q.g.position.lerp(_v.set(X, 0, Z), 1 - Math.exp(-12 * dt)); girar(q, Math.atan2(-q.g.position.x, -q.g.position.z), dt, 13); const n = I.p.y > .55 ? 'linea' : 'rola'; if (q.act !== n) q.anim(n, { t: Math.max(0, Pel.ev(n + '.toca') - Math.max(0, I.t - t)), mezcla: .18 }); } } else if (t >= s - .40 && t < s + .5) { girar(q, Math.atan2(base.x - q.g.position.x, base.z - q.g.position.z), dt, 16); q.anim('tira', { mezcla: .1 }); } else if (t > I.t + .02) girar(q, Math.atan2(base.x - q.g.position.x, base.z - q.g.position.z), dt, 9); continue; }
        const bs = [1, 2, 3].find(a => cubre(a) === q); if (bs && t > .3 && !(recibe && bs === pl.b)) { const B = BASES[bs], w = relevo && relevo.rc === q ? 'pasa' : relevo && relevo.re === q ? 'fin' : va === bs ? 'viene' : ''; if (ir(q, B.x + (f.g.position.x - B.x > 0 ? .3 : -.3), B.z + (f.g.position.z - B.z > 0 ? .3 : -.3), 6.4, dt) || w && tiro) { const fa = w === 'fin' ? relevo.t + relevo.dur - t : tiro ? tiro.lleg - t : 9, de = w === 'fin' ? relevo.rc.g.position : f.g.position; if (w === 'pasa' && t > relevo.t - .4) { girar(q, Math.atan2(BASES[1].x - q.g.position.x, BASES[1].z - q.g.position.z), dt, 18); q.anim('tira', { mezcla: .08 }); } else { girar(q, Math.atan2(de.x - q.g.position.x, de.z - q.g.position.z), dt, 12); if (w && w !== 'pasa' && fa < .36 && fa > -.6) { const tag = tiro?.x && !tiro.x.forz && w === 'viene'; if (tag ? fa < .10 : true) q.anim(tag ? 'toque' : 'estira', { t: tag ? 0 : clamp(.36 - fa, 0, .36), mezcla: .1 }); } else if (!['estira', 'toque'].includes(q.act)) q.anim('listo', { ciclo: true, mezcla: .25 }); } } continue; }
        if (q === pit) { if (pit.act === 'lanza' && pit.t > Pel.dur('lanza') - .3) pit.anim('parado', { ciclo: true, mezcla: .5 }); if (pit.act !== 'lanza') girar(q, Math.atan2(b.position.x - q.g.position.x, b.position.z - q.g.position.z), dt, 4); continue; } if (t > 0) girar(q, Math.atan2(b.position.x - q.g.position.x, b.position.z - q.g.position.z), dt, 5);
      }
      if (va === 4 && tiro) { const fa = tiro.lleg - t; rec.g.position.set(.25, 0, .3); girar(rec, Math.atan2(f.g.position.x, f.g.position.z), dt, 12); if (fa < .08) rec.anim('toque', { mezcla: .08 }); else rec.anim('parado', { ciclo: true, mezcla: .2 }); }
      /* corredores: llegan a su base justo cuando dice el reloj de cada uno */
      if (t > .12) for (const c of corredores) { const R = c.R, x = c.m; if (c.bat) { if (t < .34) continue; una('suelta', () => { x.lleva = false; x.puno = [.45, .45]; c.sale = 1; x.sale = { o: x.g.position.clone(), k: 0 }; }); }
        if (!R || R.vuelve || pl.aire && !c.bat && t < tI + .1) { if (!c.bat) { girar(x, Math.atan2(b.position.x - x.g.position.x, b.position.z - x.g.position.z), dt, 5); if (R?.vuelve && t > tI) { if (ir(x, BASES[x.base].x, BASES[x.base].z, 5.6, dt)) x.anim('parado', { ciclo: true, mezcla: .3 }); } else x.anim('listo', { ciclo: true, mezcla: .3 }); } if (R || !c.bat) continue; }
        const meta = pasoYa ? Math.max(R.a, R.de + 1) : R.a, lim = R.lim > 0 ? R.lim : R.de ? 3.4 + (R.a - R.de - 1) * 3.7 : pl.lim1, fuera = res?.fuera.includes(R.de) && t > (tiro?.lleg ?? 0), falta = meta - c.s, vv = c.s < meta ? clamp(falta * 27.4 / Math.max(.25, lim - t), 4.6, 8.6) : 0;
        if (pl.aire && c.bat && t > tI + .1) { x.anim('trote', { ciclo: true, vel: .8, mezcla: .3 }); continue; }
        if (c.des) { if (seDesliza(c, x, dt)) c.s = meta; continue; } if (!R.forz && meta > 1 && !pasoYa && c.s < meta && lim - t < .64 && falta * 27.4 > 1.2) { ruta(meta - .0001, meta, _v); c.des = desliza(x, _v.copy(BASES[meta])); continue; }
        if (c.s < meta) { if (!c.bat && !x.sale) x.sale = { o: x.g.position.clone().sub(ruta(c.s, meta, V())), k: 0 }; c.s = Math.min(meta, c.s + vv / 27.4 * dt); correr(x, Math.min(c.s, 3.9999), meta, dt, vv); if (fuera && c.s > meta - .12) c.s = meta; }
        else if (R.de === 0 && R.a === 1 && !c.fin) { c.fin = 1; c.dir = BASES[1].clone().normalize(); } if (c.fin && c.fin < 2) { if (ir(x, BASES[1].x + c.dir.x * 7, BASES[1].z + c.dir.z * 7, 5.4, dt)) { c.fin = 2; } } else if (c.s >= meta && !c.fin) { if (meta > 3) ir(x, -7, 5, 3, dt); else x.anim('parado', { ciclo: true, mezcla: .3 }); } }

      /* cámara */
      if (corta) { if (camS) { const [p, q, ff] = camS; Cam.va_(p, q, ff, 3); } }
      else if (tiro || est === 'tira') tras();
      else if (est === 'cierra' && quien) { /* el plano se queda donde está */ }
      else if (recibe) { const a = f.g.position, d = pl.dir, p = V(a.x - d.x * 4.2 - izq.x * .55, 2.0, a.z - d.z * 4.2 - izq.z * .55), q = V(a.x + d.x * 9, 1.05, a.z + d.z * 9); cam ? Cam.va_(p, q, 37, 6) : (Cam.vista = 0, Cam.vx = 0, Cam.corte(p, q, 37)); cam = 1; Est.foco(a, 9); }
      else { const fp = f.g.position, pt = man ? mk : I.p, w = t < 0 ? 0 : clamp(t / .5), dl = ((pt.x - fp.x) * lat.x + (pt.z - fp.z) * lat.z) * w, fo = ((pt.x - fp.x) * h.x + (pt.z - fp.z) * h.z) * w, mx = fp.x + lat.x * dl * .5, mz = fp.z + lat.z * dl * .5, sep = Math.abs(dl), D = clamp((sep / 2 + 2.1) / .394, (pl.inf ? 7.4 : 8.6) + (pl.aire && !pl.linea ? 1.6 : 0), 19) + Math.max(0, fo) * .9, H_ = (pl.inf ? 2.7 : 3.2) + (D - 7.4) * .24 + (man && pl.aire && !pl.linea ? 1.5 : 0), ff = clamp(2 * Math.atan((sep / 2 + 2.1) / D) / RAD, 31, 43), alto = clamp((b.position.y - 3) / 24) * (t > 0 ? 1 : 0), an = Mo.w > Mo.h, fz = an && !man ? ff * (1 + .22 * alto) : ff;
        if (est === 'lance') { const c = f.hueso('cadera', cu_), al = Mo.w < Mo.h; Cam.va_(V(c.x + h.x * (al ? 6.2 : 4.6) + lat.x * .4, 1.15, c.z + h.z * (al ? 6.2 : 4.6) + lat.z * .4), V(c.x + dirL.x * .5 - h.x * 2, .62, c.z + dirL.z * .5 - h.z * 2), 34, 8); Est.foco(V(c.x, 0, c.z), 7); return; } // en el aire, la cámara se mete
        const p = V(mx + h.x * D, H_, mz + h.z * D), q = V(mx - h.x * (7 + Math.max(0, -fo) * .5), .7 + alto * (man ? 1 : an ? 3.7 : 7.5), mz - h.z * (7 + Math.max(0, -fo) * .5)); if (!cam) { cam = 1; Cam.vista = 0; Cam.vx = 0; Cam.corte(p, q, fz); } else Cam.va_(p, q, fz, 6); Est.foco(V(mx, 0, mz), 9); }
    };
    let camS = null; const cu_ = V(), cuerpo = () => f.act === 'zambulle' ? f.hueso('cadera', cu_).setY(0) : cu_.copy(f.g.position); // tirado en el suelo, el cuerpo está lejos de su punto
    const tras = () => { const a = tiro ? tiro.a : mejor, B = BASES[a], c = cuerpo(), d = V(B.x - c.x, 0, B.z - c.z).normalize(), o = Mo.w > Mo.h ? -1.9 : 1.3, p = V(c.x - d.x * 5.6 + d.z * o, 2.15, c.z - d.z * 5.6 - d.x * o), q = V(c.x + d.x * 14, 1.25, c.z + d.z * 14); Cam.va_(p, q, 30, 7); Est.foco(c, 7); };
    const camBase = (a, x) => { const B = BASES[a], o = a === 4 ? BASES[3] : BASES[a - 1], d = V(B.x - o.x, 0, B.z - o.z).normalize(), s = a === 1 ? 1 : -1, p = V(B.x + d.x * 5.6 - d.z * 2.3 * s, 1.45, B.z + d.z * 5.6 + d.x * 2.3 * s), q = V(B.x - d.x * 1.2, 1.0, B.z - d.z * 1.2); Cam.vista = 0; Cam.corte(p, q, 33); camS = [p.clone().addScaledVector(d, -.7), q, 30]; Est.foco(B, 6); void x; };
    const cubre = a => { const L = a === 1 ? [campo[1], pit] : a === 2 ? (pl.F0.x < 0 ? [campo[2], campo[3]] : [campo[3], campo[2]]) : a === 3 ? [campo[4], campo[3]] : [rec]; return L.find(x => x && x !== f) || pit; };
    const sePaso = err => { if (pasoYa) return; pasoYa = true; f.alcance = null; UI.nota(''); Tecla.ve(false); ritmo = 1; Capa.aro(null); Fx.marca(false); res = { fuera: [], paso: true, error: err && !I.lance && !(pl.linea && pl.inf) }; est = 'cierra'; tFin = t + 1.7; if (recibe) { res.malo = false; UI.canto('Se te fue la bola', 'Avanza el corredor'); } else UI.canto(res.error ? 'Error' : 'Pasó la bola', res.error ? 'Se te fue del guante' : pl.inf ? 'Se va al jardín' : 'Se va hasta la pared'); Son.uy(); res.error ? Voz.error() : Voz.paso(pl); if (est !== 'lance' && f.act !== 'zambulle' && !recibe) f.anim('parado', { ciclo: true, mezcla: .4 }); };
    paso(reloj, 0);
  });
}
const posReceptor = () => { if (!rec) return; rec.g.position.set(0, 0, 1.55); rec.g.rotation.y = Math.PI; rec.anim('cuclillas', { ciclo: true, mezcla: 0 }); amp.g.position.set(-.22, 0, 2.45); amp.g.rotation.y = Math.PI; amp.anim('ampaya', { ciclo: true, mezcla: 0 }); };

/* ---------- Lo que dice la cabina en cada jugada ---------- */
const Voz = {
  k: () => (G.yo.pos || 'SS').toLowerCase(), entra() { if (!Son.enReal()) Son.habla('d_en_' + this.k(), { dura: 3 }); },
  sale(pl) { const t = pl.tipo; if (t === 'recibe') return Son.habla('d_corto', { dura: 2 }); if (t === 'pivote') return Son.habla('d_dobleop', { dura: 2 }); Son.habla((t === 'elevado' || t === 'globo' ? 'd_ele_' : t === 'linea' ? 'd_lin_' : t === 'sencillo' ? 'd_sen_' : 'd_rod_') + (t === 'globo' ? 'inf' : this.k()), { dura: 2 }); },
  coge(pl, lance) { Son.habla(lance ? 'd_lance' : pl.aire ? 'd_out' : 'd_tiene', { dura: 2 }); if (lance) Son.cola('c_guante', { dura: 5 }); },
  tira(a) { if (a !== 1) Son.cola('d_tira' + a, { dura: 1.6 }); },
  out(a, r) { Son.habla(a > 2 && r.fuera.length ? 'd_asiste' : 'd_out' + (a < 3 ? a : ''), { dura: 3 }); if (a > 2 || Math.random() < .3) Son.cola(a > 2 ? 'c_brazo' : 'c_guante', { dura: 5 }); },
  quieto() { Son.habla('r_llega', { dura: 3 }); }, doble() { Son.habla(['d_doble', 'c_doblep'], { dura: 5 }); }, error() { Son.habla(['d_error', 'c_error'], { dura: 5 }); }, paso(pl) { Son.habla(pl.inf ? 'd_paso' : 'd_pared', { dura: 3 }); },
};

/* ---------- Robo de bases: abres ventaja, lees al lanzador, arrancas y te deslizas ---------- */
const Robo = {
  base: m => [1, 2].find(b => m.bases[b] === G.yo.nombre) || 0,
  puede(m) { const b = this.base(m), ya = m.casa && !m.alta && m.ent >= (m.inn || 9) && m.yo > m.el; return b && !ya && m.outs < 3 && !m.bases[b + 1] && !m.fin && (m.noro || 0) < 3 ? b : 0; },
  vel: () => 7.15 + G.yo.at.vel * .0195,
  // de la primera señal del lanzador hasta que te tocan: lanzamiento, receptor y tiro
  toque(m, b) { const t = m.bat ||= { p: +rnd(-.11, .11).toFixed(3), r: +rnd(-.10, .10).toFixed(3) }; return [4.20, 4.15, 4.08, 4.01, 3.94, 3.88, 3.82][cat()] - (b === 2 ? .24 : 0) + t.p + t.r - Dif.d().robo; },
  tarda(ven, v = this.vel()) { return (27.4 - ven - 4.1) / v + .32 + .62; }, // desde que arrancas hasta la base
  virada: () => [1.34, 1.29, 1.25, 1.22, 1.19, 1.16, 1.13][cat()] - Dif.d().vira, // lo que tarda el lanzador en ponerla en tu base
  segura: b => 2.6 + (Robo.virada() - .97) * 5.2 + (b === 2 ? 1.5 : 0), // hasta dónde puedes abrirte y regresar a tiempo
  chance(m, b) { const x = (this.toque(m, b) - .47 - this.tarda(this.segura(b) - .1)) / .10; return 1 / (1 + Math.exp(-x)); },
  dicho(m, b) { const p = this.chance(m, b), t = m.bat, L = [t.p > .04 ? 'El lanzador es lento al plato' : t.p < -.04 ? 'El lanzador saca la bola rápido' : '', t.r > .035 ? 'el receptor tiene el brazo flojo' : t.r < -.035 ? 'el receptor tiene un cañón' : ''].filter(Boolean); return [p > .86 ? 'Se ve fácil' : p > .66 ? 'Tienes buena chance' : p > .45 ? 'Está parejo' : p > .25 ? 'Está difícil' : 'Está muy difícil', L.length ? L.join(' y ').replace(/^./, c => c.toUpperCase()) + '.' : 'Entre el lanzador y el receptor se defienden.']; },
};
function escenaRobo(m, b, ses, op = {}) { // termina con { quieto, sorpresa, nada }
  return new Promise(fin => {
    const A = BASES[b], B = BASES[b + 1], dir = B.clone().sub(A).normalize(), per = V(-dir.z, 0, dir.x), MO = V(0, 0, -18.4), v = Robo.vel(), seg = Robo.segura(b), mx = b === 2 ? 6.6 : 5.2, TT = Robo.toque(m, b), pick = Robo.virada(), bo = Fx.bola, ayuda = (G.yo.rbn || 0) < 3;
    cambiaLado(false); UI.vista = 'juego'; $('#pod').hidden = true; Tele.nitido(); limpiaBolas(); posDefensa(true); const bs = m.bases.slice(); bs[b] = 0; hacerCorredores(bs); const bat = bateadorNpc(colorMio(), localMio(), (m.ent || 1) + 2); corr.push(bat);
    recogerBate(); yo.lleva = false; yo.g.visible = true; yo.casco(true); yo.puno = [.4, .4]; yo.mira = null; yo.sale = null; yo.vel = 1;
    const cu = b === 1 ? (m.idx % 2 ? campo[3] : campo[2]) : campo[4], ag = b === 1 ? campo[1] : campo[cu === campo[3] ? 2 : 3]; if (b === 1) { ag.g.position.set(A.x - .55, 0, A.z + .45); mirarA(ag, MO.x, MO.z); } amp.g.visible = true;
    let t0 = reloj, est = 'ventaja', ven = b === 2 ? 2.4 : 1.7, pis = false, tM = 0, tA = null, viradas = 0, espera_ = rnd(2.1, 4.2), run = 0, vv = 0, tD = null, adj = .16, tB = null, tTag = null, res = null, tFin = null, sono = {}, cam = 0, P0 = null, antes = false, rem = 0, vuelta = null, lanz = 0, des = null, dq = 0;
    const una = (k, g) => { if (!sono[k]) { sono[k] = 1; g(); } }, pos = s => _v.copy(A).addScaledVector(dir, s), e = $('#rob');
    const texto = () => ven > seg ? 'Peligrosa' : ven > seg - .55 ? 'Buena' : 'Corta';
    e.innerHTML = `<div class="venta"><p><span>Ventaja</span><b id="vt"></b></p><div class="tubo" style="--v1:${((seg - .55) / mx * 100).toFixed(0)}%;--v2:${(seg / mx * 100).toFixed(0)}%"><i></i></div></div><button id="abre"><span>Abrir ventaja</span>${Control.k(0)}</button><button id="sale"><span>¡Arrancar!</span>${Control.k(2)}</button>`; e.hidden = false; const ab = $('#abre'), sa = $('#sale'), tu = e.querySelector('.tubo i'), vt = $('#vt');
    const abre = x => { if (est === 'vira') return vuelve(); pis = x; ab.classList.toggle('pisa', x); }, suelta = () => { pis = false; ab.classList.remove('pisa'); };
    ab.onpointerdown = ev => { ev.preventDefault(); try { ab.setPointerCapture(ev.pointerId); } catch {} abre(true); }; ab.onpointerup = () => { if (est === 'vira') vuelve(); suelta(); }; ab.onpointercancel = suelta; sa.onpointerdown = ev => { ev.preventDefault(); sale(); };
    const sale = () => { if (est === 'vira') return vuelve(true); if (est !== 'ventaja' && est !== 'lanza' || tA !== null) return; tA = reloj; antes = est === 'ventaja'; est = 'corre'; suelta(); e.hidden = true; UI.nota(''); run = 0; vv = 0; Fildeo.arma() && yo.anim('arranca', { mezcla: .08 }); Son.abanico(); Voz.arranca(b); if (antes) { tM = reloj; } };
    const vuelve = mal => { if (vuelta !== null) return; vuelta = reloj - tM; ab.classList.remove('vira'); if (mal) vuelta = 9; };
    toque = () => { if (est === 'vira') vuelve(); else if (est === 'corre' && tD === null && run > 6) seDesl(); };
    const seDesl = () => { const q = Math.abs(reloj - idD()); tD = reloj; adj = q < .07 ? -.05 : q < .16 ? 0 : q < .32 ? .07 : .16; rem = 27.4 - ven - run; Capa.aro(null); UI.nota(''); if (adj < 0) UI.pitch('Deslizamiento perfecto'); tB = tD + .62 + Math.max(adj, 0) + Math.max(0, rem - 4.6) / 7 + (adj < 0 ? adj : 0); des = { des: desliza(yo, B) }; cam = 9; };
    const idD = () => { const falta = 27.4 - ven - 4.1 - run; return reloj + falta / Math.max(3, vv + (v - vv) * .6); };
    const cierra = () => { ritmo = 1; Tele.nitido(); toque = null; paso = () => {}; Fx.estela(false); bo.visible = false; Capa.limpia(); e.hidden = true; UI.nota(''); Juego.rob = null; $('#pod').hidden = false; fin(res); };
    yo.miton?.(true); // ya en base se pone el mitón
    Juego.rob = { get est() { return est; }, get ven() { return ven; }, seg, abre, suelta, sale, vuelve, get ideal() { return est === 'corre' && tD === null && run > 4 ? idD() : null; }, desliza: seDesl, get tM() { return tM; } };
    pit.anim('set', { ciclo: true, mezcla: 0 }); pit.g.rotation.y = 0; if (ayuda) UI.nota(Control.usa ? `Mantén ${Control.l(0)} para abrir ventaja. Arranca con ${Control.l(2)} cuando el lanzador levante la pierna` : 'Mantén «Abrir ventaja». Arranca cuando el lanzador levante la pierna');
    const LEV = .62, SUE = 1.525; // en el movimiento del lanzador: cuándo levanta la pierna y cuándo suelta
    const sorpresa = () => { e.hidden = true; UI.nota(''); res = { sorpresa: true }; UI.canto('¡Out!', antes ? 'Saliste antes de tiempo' : 'Te sorprendieron fuera de la base'); Son.uy(); Voz.cogido(0); est = 'cierra'; tFin = reloj + 1.7; amp.g.position.copy(A).addScaledVector(per, b === 1 ? -3 : 3).addScaledVector(dir, -1); mirarA(amp, A.x, A.z); amp.anim('sacado', { mezcla: .1 }); };
    paso = (_, dt) => {
      if (ses !== sesion) { Capa.limpia(); Juego.rob = null; return fin(null); } const t = reloj - t0;
      /* ventaja */
      if (est === 'ventaja' || est === 'lanza') {
        const s0 = ven; if (pis && est === 'ventaja') ven = Math.min(mx, ven + 1.25 * dt); yo.g.position.copy(pos(ven)); yo.g.rotation.y = Math.atan2(MO.x - yo.g.position.x, MO.z - yo.g.position.z); ven > s0 ? yo.anim('lateral', { ciclo: true, vel: 1.1, mezcla: .16 }) : yo.anim('ventaja', { ciclo: true, mezcla: .22 }); tu.style.left = (ven / mx * 100).toFixed(1) + '%'; const x = texto(); if (vt.textContent !== x) vt.textContent = x;
        if (est === 'ventaja' && t > espera_) { const p = viradas > 1 ? 0 : clamp(.10 + (ven - seg + .3) * .4, .03, .6) * (b === 2 ? .6 : 1); tM = reloj; suelta(); if (Math.random() < p) { est = 'vira'; viradas++; vuelta = null; P0 = null; pit.anim('tira', { t: .02, mezcla: .1 }); UI.nota(''); Voz.vira(); } else { est = 'lanza'; lanz++; P0 = null; pit.anim('lanza', { t: LEV, mezcla: .18 }); ab.disabled = true; if (ayuda) UI.nota(Control.usa ? `¡Ahora! Arranca con ${Control.l(2)}` : '¡Ahora! Arranca'); } }
        if (est === 'lanza' && reloj - tM > .95) { // no arrancaste: el lanzamiento se fue al plato
          if (lanz > 1 || op.practica) { res = { nada: true }; est = 'cierra'; UI.nota(''); e.hidden = true; UI.canto('Te quedaste', op.practica ? 'Tenías que arrancar' : ''); tFin = reloj + 1.0; } else if (reloj - tM > 1.9) { est = 'ventaja'; ab.disabled = false; t0 = reloj; espera_ = rnd(1.8, 3.6); pit.anim('set', { ciclo: true, mezcla: .4 }); bo.visible = false; if (ayuda) UI.nota('Se fue el lanzamiento. Prueba en el próximo'); } }
      }
      /* virada: el lanzador tira a tu base */
      if (est === 'vira') { const q = reloj - tM; girar(pit, Math.atan2(A.x - pit.g.position.x, A.z - pit.g.position.z), dt, 16); if (q > .10) una('v' + viradas, () => { ab.classList.add('vira'); ab.firstChild.textContent = '¡Regresa!'; Son.toca('clic', .8); try { navigator.vibrate?.(30); } catch {} Control.vibra(.7, .7, 220); }); if (vuelta === null && q > (ayuda && ven <= seg ? .40 : .62)) vuelta = q; // las primeras veces regresa casi solo
        const sal = pick * .42; if (q < sal) { bo.visible = q > .08; pit.mano('R', bo.position); } else { P0 ||= bo.position.clone(); const u = Math.min(1, (q - sal) / (pick - sal)); if (u < 1) { bo.position.lerpVectors(P0, _v2.copy(A).setY(.75), u); } else { Fx.estela(false); ag.mano('L', bo.position); una('m' + viradas, () => Son.mascota()); } }
        if (q > pick - .34) ag.anim('toque', { t: 0, mezcla: .12 });
        if (vuelta !== null) { const d0 = Math.max(0, ven - 2.6), tR = vuelta + .12 + d0 / 5.2 + .36; if (!des) { const s = Math.max(2.45, ven - Math.max(0, q - vuelta - .12) * 5.2); if (q > vuelta + .1) { if (ven > 2.6 && s > 2.62) { yo.g.position.copy(pos(s)); girar(yo, Math.atan2(-dir.x, -dir.z), dt, 22); marcha(yo, 5.2); } else { des = { v: 1 }; yo.g.position.copy(pos(Math.min(ven, 2.75))); yo.g.rotation.y = Math.atan2(-dir.x, -dir.z); yo.anim('zambulle', { t: .04, mezcla: .07 }); Son.abanico(); } } }
          if (q > Math.max(tR, pick) + .04) { if (tR <= pick + .02 && vuelta < 9) { una('q' + viradas, () => { UI.canto('¡Quieto!', 'Regresaste a tiempo'); Voz.regresa(); amp.g.position.copy(A).addScaledVector(per, b === 1 ? -3 : 3); mirarA(amp, A.x, A.z); amp.anim('quieto', { mezcla: .1 }); }); if (q > tR + 1.5) { est = 'ventaja'; des = null; ven = b === 2 ? 2.4 : 1.7; t0 = reloj; espera_ = rnd(1.9, 3.8); ab.firstChild.textContent = 'Abrir ventaja'; ab.classList.remove('vira'); bo.visible = false; ag.anim('listo', { ciclo: true, mezcla: .3 }); pit.anim('set', { ciclo: true, mezcla: .4 }); } } else una('x', sorpresa); } } }
      if (est === 'ventaja') girar(pit, 0, dt, 8);
      /* a correr */
      if (est === 'corre') { const q = reloj - tA; if (tD === null) { if (q > .06) { vv += (v - vv) * (1 - Math.exp(-dt / .32)); run += vv * dt; } yo.g.position.copy(pos(ven + run)); girar(yo, Math.atan2(dir.x, dir.z), dt, 15); marcha(yo, Math.max(3, vv)); const falta = 27.4 - ven - run, id = idD(); if (falta < 12) { const k = id - reloj; Capa.aro(_v2.copy(B).setY(.12), 1 + Math.max(-.6, k) / .62 * 1.7, '', ''); if (ayuda) UI.nota(Control.usa ? `Dale a ${Control.l(0)} cuando el aro se cierre para deslizarte` : 'Toca cuando el aro se cierre para deslizarte'); } if (falta < 2.3) { seDesl(); adj = .16; tB = reloj + .50; } } }
      if (des?.des) seDesliza(des, yo, dt);
      /* la batería: lanzamiento, receptor y tiro a la base */
      if (est === 'lanza' || est === 'corre' || est === 'cierra' && tA !== null) { const q = reloj - tM; let h;
        if (antes) { const s1 = .34, s2 = .72, s3 = 1.42; if (q > .12) girar(pit, Math.atan2(B.x - pit.g.position.x, B.z - pit.g.position.z), dt, 14); if (q > s1) una('ti', () => pit.anim('tira', { t: .02, mezcla: .1 })); tTag = tM + Math.max(s3 + .25, 1.7); h = [s2, tTag - tM - .1, pit]; }
        else { const sR = SUE - LEV, sP = sR + .45, sT = sP + .72; tTag ??= tM + TT + gauss() * .07; if (q < sR) { bo.visible = true; pit.mano('R', bo.position); } else if (q < sP) { P0 ||= pit.mano('R').clone(); bo.position.lerpVectors(P0, _v2.set(.15, .85, .75), (q - sR) / .45); } else if (q < sT) { una('mas', () => { Son.mascota(); }); rec.mano(q > sT - .3 ? 'R' : 'L', bo.position); if (q > sP + .1 && tA !== null) una('rt', () => { rec.g.rotation.y = Math.atan2(B.x - rec.g.position.x, B.z - rec.g.position.z); rec.anim('tira', { t: .0, mezcla: .16, vel: .68 }); }); } h = [sT, tTag - tM - .10, rec]; if (tA === null && q > sP) h = null; }
        if (h && q >= h[0]) { h[2].tiro_ ||= bo.position.clone(); const u = (q - h[0]) / (h[1] - h[0]); if (u < 1) { bo.position.lerpVectors(h[2].tiro_, _v2.copy(B).addScaledVector(dir, -.35).setY(.85), u); bo.position.y += 4 * u * (1 - u) * 1.5; } else { Fx.estela(false); cu.mano('L', bo.position); una('gu', () => Son.mascota()); } }
      }
      if (tA !== null) { const X = B.x + (b === 1 ? .1 : .5), Z = B.z + (b === 1 ? .62 : .35); if (ir(cu, X, Z, 6.6, dt)) { const fa = (tTag ?? 1e9) - reloj; girar(cu, Math.atan2(-dir.x, -dir.z), dt, 12); if (fa < .24) cu.anim('toque', { t: Math.max(0, .22 - fa), mezcla: .1 }); else cu.anim('listo', { ciclo: true, mezcla: .2 }); } }
      /* ¿quieto u out? */
      if (tB !== null && !res) { const fin_ = Math.max(tB, tTag); if (Math.abs(tB - tTag) < .5 && reloj > Math.min(tB, tTag) - .42 && reloj < fin_ + .12) ritmo = .4; else ritmo = 1; if (reloj > fin_ + .05) { const ok = tB < tTag; res = { quieto: ok, margen: Math.abs(tB - tTag) }; est = 'cierra'; amp.anim(ok ? 'quieto' : 'sacado', { mezcla: .12 }); setTimeout(() => { ritmo = 1; }, 260); UI.canto(ok ? '¡Quieto!' : '¡Out!', ok ? `Te robaste la ${NB[b + 1]}` : `Te cogieron por ${Math.max(.01, res.margen).toFixed(2)} s`, ok ? 'oro' : ''); if (ok) { Son.grito(1); Est.animo = 1.7; Voz.robada(b + 1); } else { Son.uy(); Voz.cogido(b + 1); } tFin = reloj + 2.3; } }
      if (est === 'cierra' && antes && !res) { /* no pasa */ } if (tFin !== null && reloj >= tFin) return cierra();
      for (const q of [bat]) if (reloj - tM > .7 && est !== 'ventaja' && q.act.startsWith('guardia') && tA !== null) q.anim('parado', { ciclo: true, mezcla: .5 });
      /* cámara */
      const y = yo.g.position; if (vuelta !== null && (est === 'vira' || est === 'cierra' && tA === null)) { if (cam !== 5 && reloj - tM > Math.min(vuelta, .62) + .05) { cam = 5; Cam.vista = 0; Cam.vx = 0; Cam.corte(V(A.x + per.x * 5.0 + dir.x * 1.9, 1.15, A.z + per.z * 5.0 + dir.z * 1.9), V(A.x + dir.x * 1.1, .72, A.z + dir.z * 1.1), 38); Est.foco(A, 6); } }
      else if (tA === null) { if (cam === 5) cam = 0; const c = pos(Math.max(ven, 2.4)).clone(), d = V(MO.x - c.x, 0, MO.z - c.z).normalize(), s = V(-d.z, 0, d.x), z = b === 1 ? 1 : -1, p = V(c.x - d.x * 6.6 + s.x * 1.15 * z, 2.05, c.z - d.z * 6.6 + s.z * 1.15 * z), q = V(c.x + d.x * 12, 1.15, c.z + d.z * 12); cam ? Cam.va_(p, q, 25, 5) : (Cam.vista = -.03, Cam.vx = Mo.w > Mo.h ? Giro.tel ? -.09 : .17 : 0, Cam.corte(p, q, 25)); cam ||= 1; Est.foco(c, 8); }
      else if (cam < 9) { if (cam === 5) cam = 1; const p = V(y.x - dir.x * 5.4 + per.x * 1.1, 2.0, y.z - dir.z * 5.4 + per.z * 1.1), q = V(y.x + dir.x * 13, .9, y.z + dir.z * 13); if (cam !== 2) { cam = 2; Cam.vista = 0; Cam.vx = 0; } Cam.va_(p, q, 32, 7); Est.foco(y, 8); if (sono.amp !== 1) { sono.amp = 1; amp.g.position.copy(B).addScaledVector(per, -3.3).addScaledVector(dir, -2.0); mirarA(amp, B.x, B.z); amp.anim('listo', { ciclo: true, mezcla: 0 }); } }
      else { const p = V(B.x + per.x * 4.9 + dir.x * .5, 1.0, B.z + per.z * 4.9 + dir.z * .5), q = V(B.x - dir.x * 1.0, .80, B.z - dir.z * 1.0); if (dq === 0) { dq = 1; Cam.corte(p, q, 38); } else Cam.va_(V(p.x - per.x * .8, p.y, p.z - per.z * .8), q, 33, 1.6); Est.foco(B, 5); }
    };
    paso(reloj, 0);
  });
}
Object.assign(Voz, {
  arranca() { Son.habla('r_arranca', { dura: 2 }); }, vira() { Son.habla('r_vira', { dura: 1.5 }); }, regresa() { Son.cola('r_regresa', { dura: 2 }); },
  robada(b) { Son.habla(b === 3 ? 'r_robada3' : 'r_robada', { dura: 3 }); Son.cola('c_robo', { dura: 5 }); }, cogido(b) { Son.habla(b ? 'r_out' : 'r_sorpresa', { dura: 3 }); Son.cola('c_cogido', { dura: 5 }); },
});

/* ---------- Dentro del partido ---------- */
const cuantos = (n, u, v) => `${n === 1 ? 'un' : n} ${n === 1 ? u : v}`;
async function medioDef(m, ses) { // batean ellos y la bola va para donde ti
  if (Defensa.i() === 8) return Catcher.medio(m, ses);
  if (!banca) hacerMiEquipo(colorMio(), localMio(), Defensa.i()); const pl = Defensa.plan(m, { facil: (G.yo.defn || 0) < 2 }); m.dv = 0; if (!pl) return true; UI.vista = 'juego'; $('#pod').hidden = true;
  const otra = m.dent !== m.ent; await Tele.cortina(); if (ses !== sesion) return false; cambiaLado(true); yo.g.visible = false; quitar(corr); UI.hud(m, 0, 0); UI.pitch(''); Son.entre(false); pintaPizarra(m);
  if (Defensa.nueva()) { paso = () => {}; const f = campo[pl.i], h = f.casa.clone().normalize(); Cam.vista = 0; Cam.vx = 0; Cam.corte(V(f.casa.x + h.x * 7, 2.6, f.casa.z + h.z * 7), V(f.casa.x - h.x * 7, .8, f.casa.z - h.z * 7), 34); await UI.tutorialDef(); if (ses !== sesion) return false; }
  m.dn = (m.dn || 0) + 1; m.dent = m.ent; const p = POS[G.yo.pos]; Tele.rotulo(colorMio(), G.yo.num, G.yo.nombre, `${m.alta ? 'Alta' : 'Baja'} del ${m.ent}, ${m.outs === 1 ? '1 out' : m.outs + ' outs'} · ${p.en}`); luego(1500, ses, () => Tele.rotulo());
  if (m.dn === 1) Voz.entra(); else if (otra) Son.cola(Cab.entrada(m), { dura: .5 }); else if (Math.random() < .55) Son.cola('o_' + Math.min(2, m.outs), { dura: .35 }); const r = await escenaDef(pl, m, ses, { seguido: !otra, abre: m.dn === 1 }); if (ses !== sesion || !r) return false; Defensa.aplica(m, pl, r); G.yo.defn = (G.yo.defn || 0) + 1;
  m.log.push(`Tú, ${p.en}: ${pl.tipo === 'robo' ? r.fuera1 ? '¡te robaste un jonrón!' : 'jonrón por encima de la pared' : r.error ? 'error' : r.paso ? 'no llegaste' : r.outs > 1 ? 'doble matanza' : r.grande ? 'jugada grande' : r.outs ? 'out' : pl.tipo === 'sencillo' ? 'aguantaste el sencillo' : 'llegó el corredor'}${r.c ? `, ${cuantos(r.c, 'carrera', 'carreras').replace('un ', 'una ')}` : ''}`); if (m.log.length > 4) m.log.shift();
  UI.hud(m, 0, 0); Tele.rotulo(); guardar(); cambiaLado(false); return true;
}
async function irAlRobo(m, ses) { // después de embasarte, y otra vez si llegas quieto
  for (;;) {
    const b = Robo.puede(m); if (!b) return true; Robo.vista(b); if (!await UI.preguntaRobo(m, b)) { if (ses !== sesion) return false; m.noro = (m.noro || 0) + 1; $('#pod').hidden = false; return true; } if (ses !== sesion) return false; m.noro = 0;
    if (!G.yo.rbn) { await UI.tutorialRobo(); if (ses !== sesion) return false; } UI.hud(m, 0, 0); const r = await escenaRobo(m, b, ses); if (ses !== sesion || !r) return false; if (!r.nada || G.yo.rbn) G.yo.rbn = (G.yo.rbn || 0) + 1; const l = m.linea; if (r.nada) return true;
    if (r.quieto) { m.bases[b + 1] = m.bases[b]; m.bases[b] = 0; l.br = (l.br || 0) + 1; } else { m.bases[b] = 0; m.outs++; l.cr = (l.cr || 0) + 1; }
    m.log.push(`Tú: ${r.quieto ? `te robaste la ${NB[b + 1]}` : r.sorpresa ? `te sorprendieron en ${NB[b]}` : `out robando la ${NB[b + 1]}`}`); if (m.log.length > 4) m.log.shift(); UI.hud(m, 0, 0); guardar(); if (!r.quieto) return true;
  }
}
Robo.vista = b => { // tu pelotero parado en la base mientras decides
  const A = BASES[b], d = V(-A.x, 0, -18.4 - A.z).normalize(), s = V(-d.z, 0, d.x), z = b === 1 ? 1 : -1; Tele.limpia(); UI.pitch(''); $('#canto').className = ''; $('#pod').hidden = true; limpiaBolas(); cambiaLado(false); posDefensa(true); quitar(corr); recogerBate(); yo.lleva = false; yo.g.visible = true; yo.casco(true); yo.puno = [.4, .4]; yo.mira = null; yo.sale = null; yo.vel = 1; yo.g.position.set(A.x, .09, A.z); yo.g.rotation.y = Math.atan2(d.x, d.z) + .5 * z; yo.anim('parado', { ciclo: true, mezcla: 0 }); Fx.zona.visible = false; paso = () => {}; toque = null;
  const p = V(A.x + d.x * 5.2 + s.x * 1.6 * z, 1.55, A.z + d.z * 5.2 + s.z * 1.6 * z), q = V(A.x - d.x * 2, .95, A.z - d.z * 2), alto = Mo.w < Mo.h; Cam.vista = alto ? .17 : 0; Cam.vx = alto ? 0 : .22; Cam.corte(p, q, 27); Tele.enfoca(5.4, 1.2, 1.2); Est.foco(A, 5);
};

/* ---------- Prácticas: rolatas y elevados a tu puesto, y robos ---------- */
const campoPractica = async () => { const e = miEq(), ses = ++sesion; UI.panel(''); await estadioCasa(); if (ses !== sesion) return null; let r = 0; while (r === G.eq) r++; modo = 'juego'; Son.ambiente(['barrio', 'academia'][cat()] || 'juego', e); hacerRival(liga()[r], false); hacerYo(G.yo, e, true); const m = { riv: r, casa: true, ent: 1, alta: true, outs: 0, bases: [0, 0, 0, 0], yo: 0, el: 0, lin: [[0], [0]], hits: [0, 0], linea: vacio(), log: [], idx: 3 }; return { ses, m }; };
async function fongo() {
  const c = await campoPractica(); if (!c) return; const { ses, m } = c, N = 10; hacerMiEquipo(miEq(), true, Defensa.i()); let n = 0, bien = 0, gr = 0; UI.hudPractica('Jugadas', 0, N); cambiaLado(true); if (Defensa.nueva()) { const f = campo[Defensa.i()], h = f.casa.clone().normalize(); paso = () => {}; Cam.vista = 0; Cam.vx = 0; Cam.corte(V(f.casa.x + h.x * 7, 2.6, f.casa.z + h.z * 7), V(f.casa.x - h.x * 7, .8, f.casa.z - h.z * 7), 34); await UI.tutorialDef(); if (ses !== sesion) return; }
  while (n < N) {
    const x = Math.random(); m.outs = rnd(3) | 0; m.bases = x < .45 ? [0, 0, 0, 0] : x < .75 ? [0, 'x', 0, 0] : x < .9 ? [0, 0, 'x', 0] : [0, 0, 0, 'x']; m.ent = 1; m.dv = n; const pl = Defensa.plan(m, { facil: n < 2 && (G.yo.defn || 0) < 3 }); if (!pl) continue; if (n) { await Tele.cortina(); if (ses !== sesion) return; } cambiaLado(true); UI.hudPractica('Jugadas', bien, N - n);
    const r = await escenaDef(pl, m, ses, { seguido: true }); if (ses !== sesion || !r) return; n++; G.yo.defn = (G.yo.defn || 0) + 1; if (!r.paso && !r.error && (r.fuera.length || pl.aire || pl.tipo === 'sencillo' && !r.lento)) bien++; if (r.grande) gr++; UI.hudPractica('Jugadas', bien, N - n);
  }
  sesion++; const rec_ = bien > (G.fongo || 0); if (rec_) G.fongo = bien; const pts = bien > 8 ? 5 : bien > 6 ? 3 : bien > 4 ? 2 : 1; G.yo.pts += pts; guardar(); UI.finPractica(`${bien} de ${N}`, `${bien > 8 ? 'Manos de seda' : bien > 6 ? 'Buen fildeo' : 'A seguir cogiendo rolatas'}${gr ? ` · ${gr} ${gr === 1 ? 'jugada grande' : 'jugadas grandes'}` : ''}${rec_ ? ' · ¡Nuevo récord!' : ''}`, pts, fongo);
}
async function practicaRobo() {
  const c = await campoPractica(); if (!c) return; const { ses, m } = c, N = 5; m.casa = false; let n = 0, bien = 0; UI.hudPractica('Robadas', 0, N); if (!G.yo.rbn) { Robo.vista(1); await UI.tutorialRobo(); if (ses !== sesion) return; }
  while (n < N) { const b = n % 3 === 2 ? 2 : 1; delete m.bat; m.bases = [0, 0, 0, 0]; m.bases[b] = G.yo.nombre; m.outs = 0; if (n) { await Tele.cortina(); if (ses !== sesion) return; } const r = await escenaRobo(m, b, ses, { practica: 1 }); if (ses !== sesion || !r) return; n++; G.yo.rbn = (G.yo.rbn || 0) + 1; if (r.quieto) bien++; UI.hudPractica('Robadas', bien, N - n); }
  sesion++; const rec_ = bien > (G.rrobo || 0); if (rec_) G.rrobo = bien; const pts = Math.max(1, bien); G.yo.pts += pts; guardar(); UI.finPractica(`${bien} de ${N}`, `${bien > 3 ? 'Nadie te coge' : bien > 1 ? 'Vas leyendo al lanzador' : 'Arranca cuando levante la pierna, ni antes ni después'}${rec_ ? ' · ¡Nuevo récord!' : ''}`, pts, practicaRobo);
}

/* ---------- Pantallas ---------- */
const VistaDef = {
  tutorialDef() { const l = Control.l; return this.boton(Control.usa ? `<h2>Te toca la defensa</h2><ol class="pasos"><li><b>Corre con la palanca</b> hasta el aro del terreno. Ahí llega la bola.</li><li><b>Dale a ${l(0)} cuando el aro se cierre</b> para cogerla. Si el aro sale naranja, es para tirarte.</li><li><b>Tira a la base con su botón:</b> ${l(1)} primera, ${l(3)} segunda, ${l(2)} tercera y ${l(0)} home. Con ${l(7)} va a la que brilla.</li></ol>` : Tecla.pc ? `<h2>Te toca la defensa</h2><ol class="pasos"><li><b>Corre con W A S D</b> o con las flechas hasta el aro del terreno. Ahí llega la bola.</li><li><b>Dale a la barra de espacio cuando el aro se cierre</b> para cogerla. Si el aro sale naranja, es para tirarte.</li><li><b>Tira con las mismas teclas:</b> D primera, W segunda, A tercera y S home. Con espacio va a la base que brilla.</li></ol>` : `<h2>Te toca la defensa</h2><ol class="pasos"><li><b>Toca el aro del terreno.</b> Ahí llega la bola: mientras más rápido lo toques, antes arrancas.</li><li><b>Toca otra vez cuando el aro se cierre</b> para cogerla. Si el aro sale naranja, te tienes que tirar.</li><li><b>Toca la base</b> cuando el aro se cierre, para que el tiro salga duro y derecho.</li></ol>`, 'Al terreno'); },
  tutorialRobo() { const l = Control.l; return this.boton(Control.usa ? `<h2>Cómo se roba una base</h2><ol class="pasos"><li><b>Mantén ${l(0)}</b> para abrir ventaja. En la raya roja, el lanzador te puede sorprender.</li><li><b>Si se vira, dale a ${l(0)}</b> para regresar, sin pensarlo.</li><li><b>Arranca con ${l(2)}</b> en cuanto levante la pierna para lanzar.</li><li><b>Dale a ${l(0)} cuando el aro se cierre</b> para deslizarte.</li></ol>` : `<h2>Cómo se roba una base</h2><ol class="pasos"><li><b>Mantén «Abrir ventaja».</b> En la raya roja, el lanzador te puede sorprender.</li><li><b>Si se vira, toca «¡Regresa!»</b> sin pensarlo.</li><li><b>Toca «¡Arrancar!»</b> en cuanto levante la pierna para lanzar.</li><li><b>Toca cuando el aro se cierre</b> para deslizarte.</li></ol>`, 'Vamos'); },
  preguntaRobo(m, b) { const [a, d] = Robo.dicho(m, b), x = m.yo - m.el; return new Promise(r => { this.panel(`<h2>Estás en ${NB[b]}</h2><p class="info"><b>${a}.</b> ${d}</p><p class="info">${x ? `${x > 0 ? 'Ganan' : 'Pierden'} ${Math.max(m.yo, m.el)}-${Math.min(m.yo, m.el)}` : `Empate a ${m.yo}`} · ${m.outs === 1 ? '1 out' : m.outs + ' outs'}</p><button class="gran" id="ok" data-robo="1">Robar la ${NB[b + 1]}</button><button class="seg" id="noro">Quedarme en ${NB[b]}</button>`, 'abajo tarjeta'); $('#hud').hidden = false; const f = v => { Son.clic(); this.panel(''); $('#hud').hidden = modo !== 'juego'; r(v); }; $('#ok').onclick = () => f(true); $('#noro').onclick = () => f(false); }); },
  hudPractica(t, n, q) { Dif.sello(); $('#hud').hidden = false; $('#marca').className = 'derbi'; $('#marca').innerHTML = `<div class="eqs"><div style="${colEq(miEq())}"><b>${t}</b><strong>${n}</strong></div></div><div class="cuenta">${q === 1 ? 'Queda' : 'Quedan'} ${q}</div>`; },
  finPractica(a, b, p, otra) { this.vista = 'juego'; this.panel(`<h2>${a}</h2><p class="info">${b}</p><p class="pts"><b>+${p}</b> ${p === 1 ? 'punto' : 'puntos'} para entrenar</p><button class="gran" id="ok">Continuar</button><button class="seg" id="otrav">Otra vez</button>`, 'abajo tarjeta'); $('#hud').hidden = true; $('#ok').onclick = () => { Son.clic(); this.panel(''); salirAlMenu(); this.casa(); }; $('#otrav').onclick = () => { Son.clic(); this.panel(''); this.vista = 'juego'; limpiarCampo(); otra(); }; },
  puestos: v => Object.entries(POS).map(([k, p]) => `<button class="chip" data-p="${k}" aria-pressed="${k === v}" aria-label="${p.n}">${k === 'BD' ? 'Solo batear' : k === 'P' ? 'Pitcher' : k}</button>`).join(''),
  atarPuestos(f) { $$('[data-p]').forEach(x => x.onclick = () => { $$('[data-p]').forEach(y => y.setAttribute('aria-pressed', y === x)); Son.clic(); f(x.dataset.p); }); },
  puesto() { // para el que ya venía jugando: ahora también se juega la defensa
    this.vista = 'puesto'; this.tema(); let k = 'SS'; const bt = () => k === 'BD' ? 'Solo batear' : k === 'P' ? 'Ser el pitcher' : `Jugar ${POS[k].en.replace('en ', '')}`; this.panel(`<h2>Escoge tu posición</h2><p class="info">Ahora también juegas la defensa: durante el partido te van a llegar batazos a tu puesto. Y cuando te embases, puedes irte al robo. Si prefieres lanzar, escoge pitcher.</p><div class="puestos">${Object.entries(POS).map(([q, p]) => `<button data-p="${q}" aria-pressed="${q === k}"><b>${q}</b><span>${p.n}</span></button>`).join('')}</div><button class="gran" id="ok">${bt()}</button><button class="seg" id="prac">Practicar primero</button><p class="nota">La puedes cambiar cuando quieras en Pelotero.</p>`, 'abajo'); camMenu(false); const pone = () => { G.yo.pos = k; guardar(); };
    this.atarPuestos(q => { k = q; $('#ok').textContent = bt(); $('#prac').hidden = k === 'BD'; }); $('#ok').onclick = () => { Son.clic(); pone(); this.tab = 'jugar'; this.casa(); }; $('#prac').onclick = () => { Son.abrir(); Son.clic(); pone(); this.tab = 'jugar'; this.vista = 'juego'; esP() ? bullpen() : Catcher.es() ? Catcher.practica() : fongo(); };
  },
  campoTxt(s) { const j = s.dj || 0, e = s.de || 0; if (!j) return 'ninguna jugada todavía'; return `${s.dh || 0} de ${j} ${j === 1 ? 'jugada' : 'jugadas'}, ${e ? `${e} ${e === 1 ? 'error' : 'errores'}` : 'sin errores'}${s.dg ? `, ${s.dg} ${s.dg === 1 ? 'grande' : 'grandes'}` : ''}${s.ri ? `. Sacaste ${s.cs || 0} de ${s.ri} robando` : ''}`; },
};
