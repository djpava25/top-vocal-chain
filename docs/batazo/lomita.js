// El pitcher: lanzas tú las entradas que importan, contra bateadores con nombre, manías y memoria. Lo demás del juego corre solo, según tus números.
const esP = (y = G?.yo) => y?.pos === 'P', batea = (y = G?.yo) => !esP(y) || !!y?.dos, segun = (bate, brazo, y = G?.yo) => esP(y) ? brazo : bate;
const ATP = ['rec', 'ctl', 'mov', 'agu'], ATB = ['pod', 'con', 'vel', 'ojo', 'gua', 'bra'], misAt = (y = G.yo) => esP(y) ? [...ATP, ...(y.dos ? ATB.slice(0, 4) : [])] : ATB;
const mediaP = a => Math.round(ATP.reduce((s, k) => s + (a[k] ?? 34), 0) / 4), nivelY = y => { if (!esP(y)) return nivelAt(y.at); const p = mediaP(y.at), b = nivelAt(y.at); return y.dos ? Math.round(Math.max(p, b) * .6 + Math.min(p, b) * .4) : p; };
const CAMBIAT = { pod: 'rec', con: 'ctl', ojo: 'mov', vel: 'agu', gua: 'ctl', bra: 'rec' }; // en las escenas: lo que mejora un bateador, dicho para un pitcher
const entradas = s => `${Math.floor((s.lo || 0) / 3)}.${(s.lo || 0) % 3}`, enteras = s => s.lo % 3 ? entradas(s) : String((s.lo || 0) / 3), efe = s => s.lo ? (s.lc * 27 / s.lo).toFixed(2) : s.lc ? '99.00' : '0.00', record_ = s => `${s.lg || 0}-${s.lp || 0}`;
// Cada lanzamiento, en millas por debajo de tu recta
const BAJA = { Recta: 0, Sinker: 2, Slider: 8, Cambio: 10, Curva: 15, Splitter: 8 };
const ESPECP = [
  { k: 'tSlider', n: 'Aprender el slider', d: 'Viene como una recta y se va de lado al final', p: 25, t: 'Slider' }, { k: 'tSinker', n: 'Aprender el sinker', d: 'Pesada y abajo: te da rodados y doble matanza', p: 25, t: 'Sinker' }, { k: 'tSplitter', n: 'Aprender el splitter', d: 'Se cae cuando ya le tiraron', p: 45, t: 'Splitter' },
  { k: 'pfrio', n: 'Hielo en las venas', d: 'Más control con corredor en segunda o tercera', p: 45 }, { k: 'pdos', n: 'Para rematar', d: 'Con dos strikes tus lanzamientos rompen más', p: 60 }, { k: 'pbrazo', n: 'Brazo de hierro', d: 'Cada lanzamiento te cansa menos', p: 80 },
];
const azar = (...n) => { let h = 2166136261; for (const v of n) { h = Math.imul(h ^ (v + 101), 16777619); h ^= h >>> 15; } return (h >>> 0) % 9973 / 9973; }; // siempre lo mismo con los mismos números
const campana = () => Math.sqrt(-2 * Math.log(1 - Math.random())) * Math.cos(6.283 * Math.random());
const celda = (x, y) => (x > .09 ? 0 : x < -.09 ? 2 : 1) + 3 * (y > .967 ? 0 : y > .733 ? 1 : 2); // como se ve el cuadro desde la lomita: 0 arriba a la izquierda, 8 abajo a la derecha
const VACIAR = () => ({ h: 0, bb: 0, k: 0, c: 0 });

const Lomita = {
  /* ---------- Lo que tiras ---------- */
  recta: (y = G.yo) => 66 + (y.at.rec ?? 34) * .36,
  tipos(y = G.yo) { const r = this.recta(y); return Object.fromEntries(Object.keys(BAJA).filter(t => ['Recta', 'Cambio', 'Curva'].includes(t) || y.esp?.['t' + t]).map(t => [t, Math.round(r - BAJA[t])])); },
  aguanta: (y = G.yo) => (52 + (y.at.agu ?? 34) * .72) * (y.esp?.pbrazo ? 1.25 : 1), // cuántos lanzamientos trae el brazo
  gasta(m, n = 1) { m.lz.br = Math.max(0, m.lz.br - n * 100 / this.aguanta()); m.linea.ln += n; },
  rompe(t, mov) { const q = QUIEBRE[t], k = t === 'Recta' ? 1 : .62 + mov * .0066; return [q[0] * k * (G.yo.tz ? -1 : 1), q[1] * k]; },
  // Lo que cambia con tus atributos, tus especialidades y el cansancio
  op(m, str = 0, B = null) {
    const a = G.yo.at, e = G.yo.esp || {}, can = clamp((40 - (m?.lz?.br ?? 100)) / 40), lio = m && (m.bases[2] || m.bases[3]), ctl = clamp(a.ctl + (e.pfrio && lio ? 24 : 0) - can * 38, 5, 125), mov = clamp(a.mov + (e.pdos && str > 1 ? 24 : 0) - can * 26, 5, 125), x = { ctl, mov, can, tol: .024 + ctl * .00034 };
    return { libre: 1, alPedir: () => Monte.espera(), alJuntar: () => Monte.junta(), tol: x.tol, quiebre: t => this.rompe(t, mov), suelta: (t, px, py, err) => this.suelta(t, px, py, err, x), ...(B ? { pega: { s: B.zurdo ? 1 : -1, suelta: (t, y, err) => this.pegada(t, y, err, x, B.zurdo ? 1 : -1) }, guia: m.lz.mi?.q > 1 ? 'Se quedó pensando: tírale afuera' : (Ajustes.npeg | 0) < 2 && str < 2 ? 'Toca la franja para pegársela' : '', guiaP: m.lz.mi?.q > 1 ? 'Se quedó pensando: tírale afuera' : (Ajustes.npeg | 0) < 2 && str < 2 ? 'Lleva el punto a la franja para pegársela' : '' } : {}) };
  },
  // Pegada al cuerpo. Bien soltada le pasa por el pecho; temprano se va más adentro y le puede dar; tarde se queda por el medio
  pegada(t, y, err, { ctl, can, tol }, s) {
    const ab = Math.abs(err), q = clamp(1 - Math.max(0, ab - tol * .45) / .2), d = Math.max(0, ab - tol) * (3.4 - ctl * .012), sg = (.225 - ctl * .0013) * (1.25 - .5 * q) * .5, mph = this.recta() - BAJA[t] - can * 7 - 4.5 + 5.5 * q + campana() * .5, X = .505 + (err < 0 ? d : -d * 1.1) + campana() * sg;
    return { tipo: t, x: +clamp(s * X, -.8, .8).toFixed(3), y: +clamp(y + (err < 0 ? d * .7 : -d * .3) + campana() * sg, .35, 1.7).toFixed(3), T: +clamp(.98 * Math.pow(94 / mph, .85), .86, 1.5).toFixed(3), mph: Math.round(mph), q: +q.toFixed(2), br: this.rompe(t, 40), ...(X > .40 ? { peg: 1 } : {}), ...(X > .665 || X > .60 && Math.random() < .5 ? { golpe: 1 } : {}) };
  },
  suelta(t, x, y, err, { ctl, mov, can, tol }) { // temprano se queda alta; tarde se va baja; con buen control se te va menos
    const ab = Math.abs(err), q = clamp(1 - Math.max(0, ab - tol * .45) / .2), d = Math.max(0, ab - tol) * (3.4 - ctl * .012), a = err < 0 ? rnd(.3, 1.5) : rnd(3.5, 4.9), sg = (.225 - ctl * .0013) * (1.25 - .5 * q), mph = this.recta() - BAJA[t] - can * 7 - 4.5 + 5.5 * q + campana() * .5;
    return { tipo: t, x: +clamp(x - Math.cos(a) * d + campana() * sg, -.95, .95).toFixed(3), y: +clamp(y + Math.sin(a) * d + campana() * sg, .12, 1.95).toFixed(3), T: +clamp(.98 * Math.pow(94 / mph, .85), .86, 1.5).toFixed(3), mph: Math.round(mph), q: +q.toFixed(2), br: this.rompe(t, mov * (.55 + .45 * q)) };
  },

  /* ---------- Los nueve bateadores del rival: siempre los mismos en la temporada, para que los vayas conociendo ---------- */
  orden(m) {
    const k = [cat(), m.riv, G.temp].join(); if (this.ok === k) return this.ol; const s = cat() * 41 + m.riv * 7 + G.temp * 311, x = xNv(nivel()), N = [8, 4, 21, 34, 25, 44, 12, 2, 17]; this.ok = k;
    return this.ol = Array.from({ length: 9 }, (_, i) => {
      const r = q => azar(s, i, q), u = q => r(q) * 2 - 1, pot = clamp([-.5, -.2, .5, .9, .6, .2, -.1, -.4, -.7][i] + u(1) * .35, -1, 1), con = clamp([.6, .5, .6, .3, .1, 0, -.2, -.3, -.4][i] + u(2) * .35, -1, 1), pac = u(3), H = r(4) * 9 | 0, z = Array(9).fill(0), h = r(9) * 11 | 0;
      z[H] = 1; for (const [d, ok] of [[-1, H % 3 > 0], [1, H % 3 < 2], [-3, H > 2], [3, H < 6]]) if (ok && r(20 + d) < .42) z[H + d] = 1; // donde le gusta, y al otro lado lo que no alcanza
      const C = H === 4 ? [0, 2, 6, 8][r(5) * 4 | 0] : 8 - H; z[C] = -1; for (const [d, ok] of [[-1, C % 3 > 0], [1, C % 3 < 2], [-3, C > 2], [3, C < 6]]) if (ok && !z[C + d] && r(30 + d) < .5) z[C + d] = -1;
      return { nombre: apell()[(i * 7 + m.riv * 3 + 1) % 20], num: N[i] + m.riv % 10, cara: h, barba: [0, 1, 2, 3, 0, 1, 0, 2, 3, 0, 1][h], medias: r(6) < .5 ? 1 : 0, zurdo: r(7) < .34 ? 1 : 0, trenzas: r(8) < .12 ? 1 : 0, lentes: r(10) < .12 ? 1 : 0, cadena: r(11) < .35 ? 1 : 0, bate: r(12) < .7 ? 0 : 1, bt: r(15) < .3 ? 0 : 1 + (r(16) * 8 | 0), pot, con, pac, pie: u(13), z, at: { con: clamp(50 + x * 3.5 + con * 10, 20, 110), pod: clamp(46 + x * 5 + pot * 16, 15, 112), vel: 50, ojo: 50 }, avg: (.246 + con * .034 + pot * .01 + u(14) * .008).toFixed(3).slice(1) };
    });
  },
  // Lo que hace el bateador con tu lanzamiento: nada, o un swing { a, err, c }. Le cuesta más el cambio de velocidad, la esquina y lo que no le gusta; le cuesta menos si repites
  piensa(z, B, m, bol, str) {
    if (z.peg) return null; const mi = m.lz.mi?.q > 0 ? m.lz.mi.f * (m.lz.mi.q > 1 ? 1 : .5) : 0, lej = mi && z.x * (B.zurdo ? -1 : 1) > .06; // con la pegada en la cabeza se queda atrás: la de afuera la deja pasar o la busca tarde
    const x = xNv(nivel()), u = m.lz.u, romp = z.tipo !== 'Recta' && z.tipo !== 'Sinker', cae = z.tipo === 'Sinker' || romp, cz = B.z[celda(z.x, z.y)], fu = Math.hypot(Math.max(0, Math.abs(z.x) - ZONA.w - .04), Math.max(0, ZONA.a - .04 - z.y, z.y - ZONA.b - .04));
    const rv = clamp((z.mph + BAJA[z.tipo] - 83 - x * 2.52) / 9, -1.6, 1.6), rm = z.tipo === 'Recta' ? 0 : clamp((Math.hypot(...z.br) / Math.hypot(...QUIEBRE[z.tipo]) - .95 - x * .046) / .165, -1.6, 1.6); // qué tan dura y qué tan quebrada viene, para lo que se ve en esta liga
    const p = enZona(z) ? [[.48, .62, .87], [.56, .68, .88], [.54, .70, .90], [.08, .60, .91]][bol][str] + cz * .07 - (borde(z.x, z.y) < .75 ? .06 : 0) - (lej ? .16 * mi : 0) : (.36 - x * .010 - B.pac * .07 + (str > 1 ? .15 : 0) - (bol > 2 ? .18 : 0) + (romp && z.y < ZONA.a ? .10 + rm * .05 : 0)) * Math.exp(-fu / .16) * (1 - this.sabida(z) * 1.2); if (Math.random() > p) return null;
    const R = this.recta(), L = m.lz, dv = (z.mph - (u ? lerp(R, u.mph, Math.min(.85, .3 + u.rep * .18)) : lerp(R - 1, L.mv || R, Math.min(.65, L.qn / 28)))) / 10, rep = u ? (u.tipo === z.tipo ? Math.min(3, u.rep) * (romp ? .09 : .06) : -.04) + (Math.hypot(u.x - z.x, u.y - z.y) < .16 ? .06 : 0) : 0, sab = this.sabida(z);
    const nov = (G.carrera.lj || 0) < 2 ? 1.1 : 1, st = nov * (.061 + rv * .011 + (romp ? .001 + rm * .007 : 0) - B.con * .006) * (1 - rep) * (1 - sab) * (1 - x * .010) * (1 + .22 * mi), s = nov * (.095 + rv * .011 + (romp ? .009 + rm * .020 : 0) - B.con * .010) * (1 - rep) * (1 - sab) * (1 - x * .010) * (1 + (lej ? .45 : .16) * mi), err = dv * (1 - sab * 1.6) * (.032 - x * .002 - B.con * .008) + rv * .006 + campana() * st, a = V(z.x + campana() * s, z.y + campana() * s + (cae ? .023 + rm * .012 : (z.y > 1 ? -.045 : -.02) - rv * .008), 0);
    const c = F.contacto(a.x - z.x, a.y - z.y, err, B.at, DNV, false, (.52 + borde(z.x, z.y) * .52) * (1 + cz * .12 + (1 - z.q) * .15)); if (c) { const [vk, pf] = this.palo(); c.vel = 17 + (c.vel - 17) * vk * (1 + (1 - z.q) * .07); if (Math.random() < pf + (1 - c.q) * .30) c.yaw = (c.yaw < 0 ? -1 : 1) * rnd(49, 80); if (B.zurdo) c.yaw *= -1; } return { a, c, err };
  },
  palo: () => [{ barrio: .785, academia: 1, menor: 1.03, grande: 1.025 }[Est.nombre] || 1.055, .10], // en el play del barrio la cerca queda cerca
  cargo(m, e) { const L = m.lz; if (!e) return; L.r.c += e; if (m.ent > (m.inn || 9) && L.gh !== m.ent) { L.gh = m.ent; e--; } m.linea.lc += e; }, // las carreras de la entrada son tuyas, menos la del corredor que ponen en extrainning
  habitos: g => g.hab?.c?.length === 9 ? g.hab : (g.hab = { t: {}, c: Array(9).fill(0) }),
  sabida(z) { // 0 si no saben qué viene; un cuarto o más si siempre tiras lo mismo al mismo sitio
    const e = NV[nivel()].estudia || 0; if (!e) return 0; const H = this.habitos(G), t = Object.values(H.t).reduce((a, b) => a + b, 0), n = Math.min(1, t / 40); if (t < 12) return 0;
    return clamp(((H.t[z.tipo] || 0) / t - .38) * .55 + (H.c[celda(z.x, z.y)] / t - .17) * 1.1, 0, .26) * n * (.55 + e * .75);
  },
  manias() { // para avisar antes de la entrada
    if (!NV[nivel()].estudia) return ''; const H = this.habitos(G), t = Object.values(H.t).reduce((a, b) => a + b, 0); if (t < 25) return ''; const [k, v] = Object.entries(H.t).sort((a, b) => b[1] - a[1])[0], i = H.c.indexOf(Math.max(...H.c)), T = { Recta: 'la recta', Cambio: 'el cambio', Curva: 'la curva', Slider: 'el slider', Sinker: 'el sinker', Splitter: 'el splitter' }[k], S = [['arriba', '', 'abajo'][i / 3 | 0], ['a la izquierda', '', 'a la derecha'][i % 3]].filter(Boolean).join(' y ') || 'por el medio';
    return v / t > .52 && H.c[i] / t > .24 ? `${T} ${S}` : v / t > .52 ? T : H.c[i] / t > .28 ? `la bola ${S}` : '';
  },
  recuerda(m, z) { const mi = m.lz.mi; if (z.peg) m.lz.mi = { f: mi ? .6 : 1, q: 2 }; else { if (mi) mi.q--; const H = this.habitos(G); for (const k in H.t) H.t[k] = +(H.t[k] * .985).toFixed(3); H.c = H.c.map(v => +(v * .985).toFixed(3)); H.t[z.tipo] = +((H.t[z.tipo] || 0) + 1).toFixed(3); const q_ = celda(z.x, z.y); H.c[q_] = +(H.c[q_] + 1).toFixed(3); } const u = m.lz.u; m.lz.u = { tipo: z.tipo, mph: z.mph, x: z.x, y: z.y, rep: u?.tipo === z.tipo ? u.rep + 1 : 1 }; m.lz.q += z.q; m.lz.qn++; m.lz.mv = +(m.lz.mv ? lerp(m.lz.mv, z.mph, .1) : z.mph).toFixed(2); }, // mv: la velocidad que han visto hoy

  /* ---------- Qué entradas lanzas tú: la primera, la quinta y los líos. Después decides si sigues ---------- */
  nuevo(m) { const IN = m.inn || 9, e = m.ent || 1; return { ini: [e, Math.min(IN, e + (IN > 7 ? 4 : 3))], br: 100, ib: 0, act: 1, en: 0, vi: 0, lio: 0, dec: '', her: 0, q: 0, qn: 0, u: null, ho: {}, r: VACIAR(), ...(e > 1 ? { rel: 1 } : {}) }; },
  toca(m) { // ¿entras tú a lanzar ahora?
    const L = m.lz; if (!L?.act) return false; if (!esP()) { this.sale(m); return false; } if (L.vi !== m.ent) { L.vi = m.ent; L.r = VACIAR(); L.char = 0; if (G.yo.tod || L.ini.includes(m.ent)) L.en = m.ent; } if (L.en === m.ent) return true;
    if (L.no !== m.ent && L.lio < (batea() ? 1 : 2) && m.outs < 3 && (m.bases[2] || m.bases[3]) && Math.abs(m.yo - m.el) < 4 && Math.random() < .5) { L.lio++; L.en = m.ent; L.ap = 1; return true; } return false;
  },
  ventaja(m) { const a = G.yo.at, L = m.lz; return clamp((a.rec * .3 + a.ctl * .3 + a.mov * .3 + a.agu * .1 - 50 - xNv(nivel()) * 7) / 10 + (L.qn > 6 ? clamp((L.q / L.qn - .70) * 2.5, -1, .7) : 0) - clamp((35 - L.br) / 35) * 1.5, -2.5, 2.5); }, // cuánto mejor eres que esta liga, y cómo te está saliendo hoy
  simula(m) { // un bateador que se resuelve solo
    const L = m.lz, s = m.linea, B = this.orden(m)[L.ib], d = this.ventaja(m), ho = L.ho[L.ib] ||= [0, 0], P_ = [.080 - d * .013, .21 + d * .034, .027 - d * .006 + B.pot * .012, .005, .046 - d * .006 + B.pot * .006, .150 - d * .015 + B.con * .015].map(v => clamp(v, .004, .5)); let x = Math.random(), i = 0; while (i < 6 && x > P_[i]) x -= P_[i++];
    this.gasta(m, [4, 3, 2, 2, 2, 2, 2][i] + (rnd(2.5) | 0)); const el = m.el;
    if (!i) { s.lb++; L.r.bb++; P.boleto(m, B.nombre); } else { ho[1]++; if (i === 1) { s.lk++; L.r.k++; m.outs++; s.lo++; } else if (i === 6) { const dp = m.bases[1] && m.outs < 2 && Math.random() < .13; if (dp) m.bases[1] = 0; m.outs += dp ? 2 : 1; s.lo += dp ? 2 : 1; if (!dp && m.outs < 3 && m.bases[3] && Math.random() < .3) { m.bases[3] = 0; P.anota(m, 1); } }
      else { const n = [0, 0, 4, 3, 2, 1][i], nb = [0, 0, 0, 0]; let c = 0; ho[0]++; s.lh++; L.r.h++; m.hits[m.alta ? 0 : 1]++; if (n > 3) s.lr++; for (let b = 3; b > 0; b--) if (m.bases[b]) { const q = b + n + (n === 1 && b === 2 && Math.random() < .55 ? 1 : 0); if (q > 3) c++; else nb[q] = m.bases[b]; } if (n > 3) c++; else nb[n] = B.nombre; m.bases = nb; P.anota(m, c); } }
    const c = m.el - el; this.cargo(m, c); L.ib = (L.ib + 1) % 9; if (m.outs > 2) this.finEntrada(m); if ((s.lc > 6 || L.br < 2) && (m.outs > 2 || c) || m.outs > 2 && m.ent >= L.ini[L.ini.length - 1] && !G.yo.tod && !this.acaba(m) && (L.br < 24 || s.lc > 4)) this.sale(m);
  },
  cuenta: r => { const f = [r.h ? r.h === 1 ? '1 hit' : `${r.h} hits` : '', r.bb ? r.bb === 1 ? '1 boleto' : `${r.bb} boletos` : '', r.k ? r.k === 1 ? '1 ponche' : `${r.k} ponches` : '', r.hp ? r.hp === 1 ? '1 golpeado' : `${r.hp} golpeados` : ''].filter(Boolean); return `${r.c ? r.c === 1 ? '1 carrera' : `${r.c} carreras` : 'en cero'}${f.length ? ', ' + f.join(', ') : ''}`; },
  finEntrada(m) { const L = m.lz; m.log.push(`Tu entrada ${m.ent}: ${this.cuenta(L.r)}`); if (m.log.length > 4) m.log.shift(); },
  sale(m) { // le entregas la bola al bullpen
    const L = m.lz, d = m.yo - m.el, o = m.linea.lo, min = L.rel ? 1 : (m.inn || 9) > 7 ? 15 : 12; L.act = 0; L.en = 0; L.her = m.outs < 3 ? [1, 2, 3].filter(b => m.bases[b] && m.bases[b] !== 'Corredor').length : 0; L.hi = m.ent; L.dec = d > 0 ? o >= min ? 'g' : '' : d < 0 ? 'p' : ''; m.log.push(`Saliste en la ${m.ent}: ${enteras(m.linea)} entradas, ${m.linea.lc === 1 ? '1 carrera' : `${m.linea.lc} carreras`}`); if (m.log.length > 4) m.log.shift();
  },
  // Cada vez que se mueve la pizarra: los corredores que dejaste en base son tuyos, y la decisión se cae si cambia la ventaja
  marca(m, c, mio) { const L = m.lz; if (!L || L.act) return; if (!mio && L.her && L.hi === m.ent) { const t = Math.min(c, L.her); m.linea.lc += t; L.her -= t; if (t && m.el > m.yo && m.el - c <= m.yo) L.dec = 'p'; } const d = m.yo - m.el; if (L.dec === 'g' && d <= 0 || L.dec === 'p' && d >= 0) L.dec = ''; },
  cierra(m, gano) { const L = m.lz, s = m.linea; if (!L || !s.ln) return; s.lj = 1; const d = L.act ? gano ? 'g' : 'p' : L.dec; if (d === 'g' && gano) s.lg = 1; if (d === 'p' && !gano) s.lp = 1; if (L.act && !L.rel && s.lo >= (m.inn || 9) * 3 - 3) s.le = 1; },
  // ¿Sale el mánager a verte? 'habla' te deja decidir; 'fuera' no
  visita(m) { const L = m.lz, s = m.linea, n = [1, 2, 3].filter(b => m.bases[b]).length; if (s.lc > 7 || L.r.c > 4 || L.r.c > 2 && s.lc > 4 || L.br < .5) return 'fuera'; if (!L.char && (L.r.c > 1 && n || n > 1 && L.br < 28 || L.br < 7)) { L.char = 1; return 'habla'; } return ''; },
  puntos: s => s.ln ? Math.round(s.lo / 8 + s.lk * .28 + (s.lc ? 0 : s.lo > 11 ? 2 : 0) + (s.lg ? 1 : 0) + (s.le ? 1 : 0)) : 0, // lo que ganas para entrenar
  acaba: m => (m.casa ? m.yo > m.el : m.yo !== m.el) && m.ent >= (m.inn || 9), // si el juego se termina con este tercer out

  /* ---------- Lo que se ve ---------- */
  pinta(m, B) { const T = this.tipos(); if (!T[ultTipo]) ultTipo = 'Recta'; pintaBlanco(T, { calor: B?.z, pega: B ? B.zurdo ? 1 : -1 : 0 }); const h = B && m.lz.ho[m.lz.ib] || [0, 0], q = $('#bateador'); q.hidden = !B; if (B) q.innerHTML = `<b>#${B.num} ${esc(B.nombre)}</b>${B.zurdo ? 'zurdo' : 'derecho'} · ${B.avg}${h[1] ? ` · hoy ${h[0]} de ${h[1]}` : ''}`; this.brazo(m); },
  tiros(L = []) { $('#tiros').innerHTML = L.map(([x, y, c], i) => { const X = clamp(aX(x), 13, BW - 13).toFixed(1), Y = clamp(aY(y), 13, BH - 13); return `<circle class="${c}" cx="${X}" cy="${Y.toFixed(1)}" r="12"/><text x="${X}" y="${(Y + 5.8).toFixed(1)}">${i + 1}</text>`; }).join(''); }, // por dónde pasó cada lanzamiento de este turno
  brazo(m) { const e = $('#brazo'), v = Math.round(m?.lz?.br ?? 100); e.hidden = !m?.lz; $('#reloj').hidden = true; if (m?.lz) { e.innerHTML = `Brazo<i><b style="width:${v}%"></b></i>${v}%`; e.className = v < 20 ? 'mal' : v < 45 ? 'medio' : ''; } },
  pizarra(m, b, s, B) { const me = colorG(), ri = equipo(m.riv), h = m.lz.ho[m.lz.ib] || [0, 0]; pizarraJuego({ E: m.casa ? [ri, me] : [me, ri], R: m.casa ? [m.el, m.yo] : [m.yo, m.el], lin: m.lin, hits: m.hits, outs: m.outs, c: ri.c, quien: `#${B.num} ${B.nombre}`, txt: `${h[1] ? `${h[0]} DE ${h[1]}   ` : ''}AVG ${B.avg}` }, b, s); },
};

/* ---------- Un bateador completo, lanzamiento por lanzamiento ---------- */
async function unBateador(m, ses, B) {
  let bol = 0, str = 0; const L = m.lz, s = m.linea, TR = [], ho = L.ho[L.ib] ||= [0, 0], velC = 7 + clamp(52 + xNv(nivel()) * 5 + B.pie * 16, 25, 98) * .021, pone = () => { UI.hud(m, bol, str); Lomita.pizarra(m, bol, str, B); }; L.u = null; L.mi = null; pone(); if (rnd() < .4) Son.parlante(+B.num || 0);
  for (;;) {
    camLanza(false); Lomita.brazo(m); const z = await elegir(ses, Lomita.op(m, str, B)); if (ses !== sesion) return null; Lomita.gasta(m); const w = Lomita.piensa(z, B, m, bol, str), R = { pod: 0, res: z.golpe ? 'golpe' : !w ? enZona(z) ? 'cantado' : 'bola' : w.c ? 'contacto' : 'abanico', ...(w ? { a: [w.a.x, w.a.y], e: w.err, c: w.c } : {}) }; Lomita.recuerda(m, z);
    await espera(60); if (ses !== sesion) return null; await lanzamiento(DNV, false, { dado: z, at: B.at, remoto: () => R, salto: .42, pega: z.golpe ? 2 : z.peg ? 1 : 0, alMascota: () => { if (str > 1 && (R.res === 'cantado' || R.res === 'abanico')) Monte.poncha(); } }); if (ses !== sesion) return null; UI.pitch(`${z.tipo} a ${z.mph} mph`); TR.push([z.x, clamp(z.y, .12, 1.36), R.res === 'bola' || R.res === 'golpe' ? 'bo' : R.res === 'contacto' ? 'co' : 'st']); Lomita.tiros(TR);
    if (R.res === 'contacto') {
      const c = R.c, tr = F.trayecto(c.vel, c.la, c.yaw, V(z.x, z.y, 0)), j = F.jugada(tr, nivel(), velC, m.bases, m.outs), pies = Math.round(tr.dist * 3.28), antes = [m.el, m.yo]; $('#lanza').hidden = true;
      if (j.tipo === 'foul') { UI.canto('Foul', ''); Cab.lance('foul', bol, Math.min(2, str + 1), str); } else UI.pitch(`Le dio a ${Math.round(c.vel * 2.237)} mph`);
      if (j.tipo === 'hr') { Cab.seVa(tr.cruce * DT, ses); luego(tr.cruce * DT * 1000 + 60, ses, () => { CabL.jonron(j.carreras, Cab.cambio(...antes, j.carreras)); UI.canto(j.carreras > 3 ? 'Grand slam' : 'Se la llevó', `Jonrón de ${pies} pies`); Son.uy(); Est.animo = .8; }); }
      if (j.tipo === 'elevado' && tr.dist > 88 && !j.linea) Cab.larga(j.t, ses);
      if (j.tipo === 'hit') luego(Math.min(1500, (j.t || 1.5) * 800), ses, () => { Son.uy(); Cab.hit(j, Cab.cambio(...antes, j.carreras)); UI.canto(j.regla ? 'Doble por regla' : ['', 'Sencillo', 'Doblete', 'Triple'][j.n], j.carreras ? j.carreras > 1 ? `Entran ${j.carreras}` : 'Entra una' : ''); });
      j.alOut = () => { if (j.tipo === 'elevado') UI.canto(j.linea ? '¡Out de línea!' : '¡Out!', j.sac ? 'Elevado de sacrificio: entra una' : 'La atraparon'); else UI.canto(j.doble ? '¡Doble matanza!' : '¡Out en primera!', ''); Cab.out(j, tr); Son.grito(j.doble ? .7 : .4); };
      await animarJugada(j, velC); if (ses !== sesion) return null; if (j.tipo === 'foul') { if (str < 2) str++; reponer(m.bases); $('#lanza').hidden = false; camLanza(true); pone(); continue; }
      const o0 = m.outs, e0 = m.el; if (!j.sac) ho[1]++; if (j.tipo === 'hit' || j.tipo === 'hr') { ho[0]++; s.lh++; L.r.h++; m.hits[m.alta ? 0 : 1]++; if (j.tipo === 'hr') s.lr++; } P.aplica(m, j, B.nombre); s.lo += Math.min(3, m.outs) - o0; Lomita.cargo(m, m.el - e0); UI.hud(m, 0, 0); Lomita.pizarra(m, 0, 0, B); if (j.tipo === 'hr') { if (rnd() < .3) { await Tele.perreo(j, ses, 1 + (rnd(3) | 0)); if (ses !== sesion) return null; recogerBate(); } await Tele.lamento(ses); if (ses !== sesion) return null; }
      return { tipo: j.tipo, outs: j.outs };
    }
    if (z.peg && Ajustes.npeg !== 2) { Ajustes.npeg = (Ajustes.npeg | 0) + 1; pon('batazo-ajustes', Ajustes); }
    if (R.res === 'golpe') { L.r.hp = (L.r.hp || 0) + 1; const e0 = m.el; P.boleto(m, B.nombre); const e = m.el - e0; Lomita.cargo(m, e); UI.canto('¡Golpeado!', e ? 'Entra una carrera' : 'Se va para primera'); CabL.golpe(); Son.uy(); UI.hud(m, bol, str); $('#lanza').hidden = true; await Tele.batea(ses, 0); return ses === sesion ? { tipo: 'gp' } : null; }
    if (R.res === 'bola') { if (++bol > 3) { s.lb++; L.r.bb++; const e0 = m.el; P.boleto(m, B.nombre); const e = m.el - e0; Lomita.cargo(m, e); UI.canto('Base por bolas', e ? 'Entra una carrera' : ''); CabL.boleto(e); UI.hud(m, 3, str); await espera(1500); return ses === sesion ? { tipo: 'bb' } : null; } if (z.peg) { UI.canto('¡Pegada!', 'Bola'); CabL.pega(); pone(); if (Ajustes.tele && (!L.vp || rnd() < .45)) { L.vp = 1; await Tele.pegada(ses); if (ses !== sesion) return null; reponer(m.bases); $('#hud').className = 'lanza'; $('#hud').hidden = $('#lanza').hidden = false; camLanza(true); pone(); continue; } Monte.reta(); } else { UI.canto('Bola', ''); Cab.lance('bola', bol, str); Monte.vuelve(); } }
    else { str++; const K = str > 2; UI.canto(K ? '¡Ponchado!' : 'Strike', K ? s.lk ? `Van ${s.lk + 1} ponches` : m.tarde ? 'El primero del día' : 'El primero de la noche' : R.res === 'abanico' ? 'Abanicó' : 'Sin tirarle', K && pit.o.pt ? 'bajo' : ''); if (K) { L.fk = m.outs > 1 ? m.ent : 0; ho[1]++; s.lk++; L.r.k++; s.lo++; m.outs++; const PP = G.yo.pper | 0, dice_ = () => CabL.ponche(R.res === 'cantado', s.lk); if (PP) dice_(); Son.grito(.75); pone(); yo.anim('parado', { ciclo: true, mezcla: .5 }); $('#lanza').hidden = true; if (!PP) await Tele.batea(ses, m.outs > 2 ? 3 : 2, dice_); else if (PP === 1) await Tele.poncho(ses, s.lk, m.outs > 2 || rnd() < .5); else await espera(Monte.falta(2.5, 1.3) * 1000); return ses === sesion ? { tipo: 'k', outs: 1 } : null; } Cab.lance(R.res, bol, str); if (Math.random() < (str > 1 ? .8 : .45)) { Monte.reta(R.res === 'abanico' && rnd() < .4 ? 'reta2' : 'reta1'); CabL.reto(); } else Monte.vuelve(); }
    pone(); await espera(430); if (ses !== sesion) return null;
  }
}

/* ---------- Media entrada en la lomita ---------- */
async function medioLanza(m, ses) {
  const L = m.lz, me = colorG(), riv = equipo(m.riv), O = Lomita.orden(m), IN = m.inn || 9, primera = !L.vio, lio = !!L.ap; L.ap = 0; UI.vista = 'juego'; $('#pod').hidden = true; $('#lanza').hidden = true; if (!primera) { await Tele.cortina(me); if (ses !== sesion) return false; }
  cambiaLado(true); AL = { e: riv, local: !m.casa, mio: false, orden: O }; hacerYo(O[L.ib], riv, !m.casa); reponer(m.bases); $('#hud').className = 'lanza'; UI.hud(m, 0, 0); Lomita.pizarra(m, 0, 0, O[L.ib]); guardar(); Son.entre(true); Tele.loma(ses); CabL.turno(m, primera, lio); const va = await UI.previaLoma(m, lio); if (ses !== sesion) return false; Son.entre(false); paso = () => {}; if (!va) { L.en = 0; L.no = m.ent; $('#hud').className = ''; UI.pitch(''); AL = null; quitar(corr); if (batea()) { cambiaLado(false); hacerYo(G.yo, me, m.casa); } return true; } // la entrada corre sola, y si se arma un lío te vuelve a tocar
  if (!G.tutol) { await UI.tutorialLoma(); if (ses !== sesion) return false; G.tutol = 1; guardar(); } if (primera) { L.vio = 1; const g = G.stats; await Tele.abridor(ses, me, `${L.rel ? 'Entra a lanzar' : 'Abre'} por ${[me.art, me.ap].filter(Boolean).join(' ')}`, [[Math.round(Lomita.recta()), 'mph'], ...(g.lo ? [[efe(g), 'efectividad'], [g.lk, 'ponches']] : [])]); if (ses !== sesion) return false; }
  let b = L.ib; for (;;) {
    const B = O[L.ib]; if (b !== L.ib) { b = L.ib; hacerYo(B, riv, !m.casa); } reponer(m.bases); $('#hud').className = 'lanza'; Lomita.pinta(m, B); $('#lanza').hidden = false; camLanza(true); UI.pitch(''); const r = await unBateador(m, ses, B); if (ses !== sesion || !r) return false; L.ib = (L.ib + 1) % 9; guardar();
    if (m.outs > 2 || !m.alta && m.ent >= IN && m.el > m.yo) break; const v = Lomita.visita(m); if (v) { const sigue = await charla(m, ses, v); if (ses !== sesion) return false; if (!sigue) { Lomita.sale(m); await despide(m, ses); if (ses !== sesion) return false; break; } }
  }
  if (L.act && m.outs > 2) { Lomita.finEntrada(m); const r = L.r; $('#lanza').hidden = true; if (r.c) UI.canto(r.c > 1 ? `${r.c} carreras` : 'Una carrera', `Entrada ${m.ent}`); else UI.canto('¡En cero!', lio || r.h + r.bb + (r.hp | 0) > 1 ? 'Saliste del lío' : r.h + r.bb + (r.hp | 0) ? 'Dejaste uno en base' : 'Tres arriba, tres abajo', r.h || r.bb || r.hp ? '' : 'oro'); CabL.entrada(m, r, lio); Son.grito(r.c ? .3 : .8); if (!r.c && (lio || r.k > 2) && L.fk !== m.ent) await Tele.poncho(ses, 0, false); await espera(r.c ? 1500 : 900); if (ses !== sesion) return false;
    if (!Lomita.acaba(m) && m.ent >= L.ini[L.ini.length - 1]) { const sigue = await otraEntrada(m, ses); if (ses !== sesion) return false; if (sigue) L.ini.push(m.ent + 1); else { Lomita.sale(m); await despide(m, ses); if (ses !== sesion) return false; } } }
  L.en = 0; $('#lanza').hidden = true; $('#hud').className = ''; UI.pitch(''); AL = null; quitar(corr); quitar(amigos); if (batea()) { cambiaLado(false); hacerYo(G.yo, me, m.casa); } guardar(); return true;
}
// El mánager camina hasta la lomita
const VISITA = { habla: [['¿Cómo está ese brazo? Dime la verdad.', 'La bola se te está quedando arriba. Respira.'], ['Mírame a mí, no mires las bases. ¿Lo sacas tú?', 'Tengo a uno caliente en el bullpen. Tú decides.']], fuera: ['Dame la bola. Hoy no fue, y mañana sale el sol igual.', 'Hasta aquí, muchacho. Hiciste lo que pudiste.'], cansado: ['Dame la bola. Ese brazo ya trabajó bastante.', 'Se acabó la gasolina. Vete tranquilo.'] };
async function charla(m, ses, v) {
  const L = m.lz, s = m.linea, can = L.br < 28, q = v === 'habla' ? VISITA.habla[m.bases[2] || m.bases[3] ? 1 : 0] : can && L.r.c < 3 ? VISITA.cansado : VISITA.fuera; $('#lanza').hidden = true; await Tele.cortina(colorG()); if (ses !== sesion) return false; Tele.visita(ses); CabL.visita(v);
  return UI.charla(cat() ? 'El mánager' : 'El coach', q[rnd(q.length) | 0], `Llevas ${enteras(s)} entradas, ${s.lc === 1 ? '1 carrera' : `${s.lc} carreras`} y ${s.ln} lanzamientos. Brazo: ${Math.round(L.br)}%.`, v === 'habla' ? [['Déjeme sacar a este', true], ['Aquí está la bola', false]] : [['Entregar la bola', false]]);
}
// Después de tu última entrada segura: ¿una más?
async function otraEntrada(m, ses) {
  const L = m.lz, s = m.linea, n = Math.round(L.br), d = m.yo - m.el, IN = m.inn || 9; if (n < 9) return UI.charla(cat() ? 'El mánager' : 'El coach', VISITA.cansado[rnd(2) | 0], `Lanzaste ${enteras(s)} entradas con ${s.lk === 1 ? '1 ponche' : `${s.lk} ponches`}.`, [['Entregar la bola', false]]);
  Tele.loma(ses); return UI.charla(cat() ? 'El mánager' : 'El coach', s.lc ? n > 45 ? '¿Tienes una más ahí?' : 'Se te nota el cansancio. ¿Te queda algo?' : s.lh ? 'No te han hecho nada. ¿Quieres seguir?' : 'Nadie te ha dado un hit. Yo no te voy a sacar.', `Llevas ${enteras(s)} entradas, ${s.lc === 1 ? '1 carrera' : `${s.lc} carreras`} y ${s.lk === 1 ? '1 ponche' : `${s.lk} ponches`}. Brazo: <b>${n}%</b>.${!L.rel && s.lo < (IN > 7 ? 15 : 12) && d > 0 ? ' Si sales ahora no te toca la victoria.' : ''}`, [['Una entrada más', true], ['Que entre el bullpen', false]]);
}
async function despide(m, ses) { const s = m.linea, bien = s.lc < 3 && s.lo > 11; $('#lanza').hidden = true; $('#canto').className = ''; CabL.sale(bien); if (bien) Son.grito(.8); await Tele.salida(ses, colorG(), [[enteras(s), s.lo === 3 ? 'entrada' : 'entradas'], [s.lh, s.lh === 1 ? 'hit' : 'hits'], [s.lc, s.lc === 1 ? 'carrera' : 'carreras'], [s.lk, s.lk === 1 ? 'ponche' : 'ponches']], bien); }

/* ---------- La práctica y la prueba: el receptor pide y tú pones la bola ---------- */
const SITIOS = [[.20, 1.06], [-.20, 1.06], [.20, .64], [-.20, .64], [0, .62], [0, 1.08], [.21, .85], [-.21, .85]];
async function alGuante(ses, n, pone, m) { // hasta tres puntos por lanzamiento
  const T = Object.keys(Lomita.tipos()); let p = 0, ant = -1; for (let i = 0; i < n; i++) {
    let k; do k = rnd(8) | 0; while (k === ant); ant = k; const [tx, ty] = SITIOS[k], t = i < 2 || Math.random() < .42 ? 'Recta' : T[1 + rnd(T.length - 1) | 0], g = { Recta: 'la recta', Cambio: 'el cambio', Curva: 'la curva', Slider: 'el slider', Sinker: 'el sinker', Splitter: 'el splitter' }[t]; ultTipo = t; pone(p, n - i); pintaBlanco({ [t]: Lomita.tipos()[t] }, { guante: [tx, ty] }); $('#bateador').hidden = true; Lomita.brazo(m); $('#lanza').hidden = false; camLanza(!i); yo.g.visible = false; Fx.verMira(true, V(tx, ty, 0), .09, '#ffd21a');
    const z = await elegir(ses, { ...Lomita.op(null), guia: `Pide ${g}. Tócale el guante`, guiaP: `Pide ${g}. Llévala al guante con la palanca y dale a ${Control.l(0)}` }); if (ses !== sesion) return null; await espera(90); if (ses !== sesion) return null; await lanzamiento(DNV, false, { dado: z, at: DAT, remoto: () => ({ res: 'bola' }) }); if (ses !== sesion) return null;
    const d = Math.hypot(z.x - tx, z.y - ty), q = d < .11 ? 3 : d < .20 ? 2 : d < .31 ? 1 : 0; p += q; Lomita.tiros([[z.x, clamp(z.y, .12, 1.36), q > 1 ? 'bo' : q ? 'st' : 'co']]); UI.pitch(`${z.tipo} a ${z.mph} mph`); UI.canto(['Se fue lejos', 'Cerca', '¡Buena!', '¡Al guante!'][q], q ? `+${q}` : '', q > 2 ? 'oro' : ''); if (q > 2) Son.grito(.4); await espera(650); if (ses !== sesion) return null; Fx.verMira(false);
  } return p;
}
async function bullpen() {
  const c = await campoPractica(); if (!c) return; const { ses, m } = c, N = 10; limpiarCampo(); hacerRival(miEq(), true, false, { banca: 1, yo: 0 }); AL = { e: miEq(), local: true, mio: false, orden: [] }; $('#pod').hidden = true; reponer(m.bases); $('#hud').className = 'lanza'; if (!G.tutol) { Tele.loma(ses); await UI.tutorialLoma(); if (ses !== sesion) return; G.tutol = 1; guardar(); paso = () => {}; reponer(m.bases); $('#hud').className = 'lanza'; }
  const p = await alGuante(ses, N, (v, q) => UI.hudPractica('Puntos', v, q)); if (p === null) return; sesion++; AL = null; $('#lanza').hidden = true; $('#hud').className = ''; const rec_ = p > (G.bull || 0); if (rec_) G.bull = p; const pts = p > 24 ? 5 : p > 18 ? 3 : p > 12 ? 2 : 1; G.yo.pts += pts; guardar(); UI.finPractica(`${p} de ${N * 3}`, `${p > 24 ? 'La pones donde quieres' : p > 18 ? 'Buen control' : 'A seguir afinando ese brazo'}${rec_ ? ' · ¡Nuevo récord!' : ''}`, pts, bullpen);
}
// Delante de los buscones: primero el radar, después diez al guante
async function pruebaLoma(ses, c) {
  const e = c ? miEq() : PRUEBA; limpiarCampo(); hacerRival(e, true, false, { banca: 1, yo: 0 }); hacerYo(G.yo, e, true); AL = { e, local: true, mio: false, orden: [] }; $('#pod').hidden = true; reponer([0, 0, 0, 0]); yo.g.visible = false; $('#hud').className = 'lanza'; if (!G.tutol) { Tele.loma(ses); await UI.tutorialLoma(); if (ses !== sesion) return null; G.tutol = 1; paso = () => {}; reponer([0, 0, 0, 0]); yo.g.visible = false; $('#hud').className = 'lanza'; }
  let mph = 0; Son.habla('lz_radar', { dura: 5 }); for (let i = 0; i < 4; i++) { UI.hudPrueba('Radar', mph || '--', 4 - i); ultTipo = 'Recta'; pintaBlanco({ Recta: Lomita.tipos().Recta }, {}); $('#bateador').hidden = true; Lomita.brazo(null); $('#lanza').hidden = false; camLanza(!i); const z = await elegir(ses, { ...Lomita.op(null), guia: 'Tira la recta más dura que tengas', guiaP: `Tira la recta más dura que tengas con ${Control.l(0)}` }); if (ses !== sesion) return null; await espera(90); await lanzamiento(DNV, false, { dado: z, at: DAT, remoto: () => ({ res: 'bola' }) }); if (ses !== sesion) return null; const nueva = z.mph > mph; mph = Math.max(mph, z.mph); Lomita.tiros([[z.x, clamp(z.y, .12, 1.36), 'st']]); UI.canto(`${z.mph}`, 'millas por hora', nueva && i ? 'oro' : ''); if (nueva) Son.grito(.4); await espera(900); if (ses !== sesion) return null; }
  const pr = mph >= 88 ? 6 : mph >= 85 ? 5 : mph >= 82 ? 4 : mph >= 79 ? 3 : mph >= 76 ? 2 : 1; Son.habla('lz_guante', { dura: 5 }); const g = await alGuante(ses, 10, (v, q) => UI.hudPrueba('Puntos', v + pr, q)); if (g === null) return null; AL = null; $('#lanza').hidden = true; $('#hud').className = ''; return { p: pr + g, mph, g };
}

/* ---------- La cabina cuando lanzas tú ---------- */
const CabL = {
  az: p => Math.random() < p,
  turno(m, primera, lio) { const L = m.lz, F = []; if (lio) F.push('lz_lio', 'c_lz_lio'); else if (primera) F.push(L.rel ? 'lz_vuelve' : 'lz_abre', 'c_lz_abre'); else { F.push(m.ent >= (m.inn || 9) ? 'lz_ultima' : 'lz_vuelve'); if (!m.linea.lh && m.linea.lo > 14) F.push('lz_sinhit'); else if (L.br < 30) F.push('lz_cansado'); else if (this.az(.6)) F.push('c_lz_turno'); } Son.habla(F, { corta: false, dura: 6 }); },
  pega() { Son.habla('lz_pega', { dura: 2.5 }); if (this.az(.6)) Son.cola('c_lz_pega', { dura: 4 }); }, golpe() { Son.habla(['lz_golpe', 'c_lz_golpe'], { dura: 5 }); },
  reto() { if (!pit?.o.pt || !this.az(.4)) return; Son.cola(this.az(.65) ? 'lz_reta' : 'c_lz_reta', { dura: 2.5 }); },
  ponche(mira, n) { Son.habla(pit?.o.pt && Son.ix?.voz.lz_vuelta && this.az(.5) ? 'lz_vuelta' : mira ? 'lz_kmira' : 'lz_k', { dura: 3 }); if (n === 5 || n === 10) Son.cola(n === 5 ? 'lz_k5' : 'lz_k10', { dura: 4 }); else if (this.az(.55)) Son.cola('c_lz_k', { dura: 4 }); },
  boleto(e) { Son.habla(e ? 'boletoc' : 'lz_bb', { dura: 3 }); if (this.az(.5)) Son.cola('c_lz_bb', { dura: 3 }); },
  jonron(car, cambio) { if (Son.enReal()) return Cab.trasReal(car, cambio === 'alante' ? 'alante_' + Cab.apodo(equipo(G.partido.riv)) : cambio); Son.habla([car > 3 ? 'hrlleno' : 'lz_hr', ...(cambio === 'alante' ? ['alante_' + Cab.apodo(equipo(G.partido.riv))] : cambio ? [cambio] : car > 1 && car < 4 ? ['entra' + car] : [])], { dura: 5 }); if (this.az(.6)) Son.cola('c_lz_hr', { dura: 4 }); },
  entrada(m, r, lio) { const n = r.h + r.bb + (r.hp | 0), L_ = lio || n > 1; Son.cola(r.c ? 'lz_carrera' : L_ ? 'lz_cero' : n ? 'lz_colgo' : 'lz_123', { dura: 4 }); if (!r.c && this.az(.6)) Son.cola(L_ ? 'c_lz_cero' : 'c_lz_k', { dura: 4 }); void m; },
  visita(v) { Son.habla(v === 'habla' ? 'lz_visita' : 'lz_saca', { dura: 4 }); if (this.az(.6)) Son.cola('c_lz_visita', { dura: 4 }); }, sale(bien) { Son.habla(bien ? ['lz_sale', 'c_lz_sale'] : ['lz_seva'], { dura: 5 }); },
};

/* ---------- Pantallas ---------- */
const VistaLoma = {
  tutorialLoma() { const l = Control.l; return this.boton(`<h2>Cómo se lanza</h2><ol class="pasos">${Control.usa ? `<li><b>Escoge el lanzamiento</b> con su botón y apunta con la palanca izquierda.</li><li><b>Dale otra vez al mismo botón</b> y suéltala con otro toque justo cuando el aro se cierre.` : '<li><b>Escoge el lanzamiento</b> y toca el cuadro donde lo quieres.</li><li><b>Toca otra vez</b> justo cuando el aro se cierre.'} Mientras más exacto, más dura y más cerca sale.</li><li><b>Lee al bateador.</b> En lo rojo le da duro; en lo azul casi no llega.</li></ol><p class="nota">Cambia de velocidad y de sitio: si repites, te la esperan. Y cuida el brazo, que cada lanzamiento lo gasta.</p>`, 'A la lomita'); },
  previaLoma(m, lio) {
    const L = m.lz, s = m.linea, O = Lomita.orden(m), c = [1, 2, 3].filter(b => m.bases[b]).map(b => NB[b]), d = m.yo - m.el, sig = [0, 1, 2].map(i => O[(L.ib + i) % 9]); $('#canto').className = '';
    return new Promise(r => { this.panel(`<h2>${m.ent > (m.inn || 9) ? 'Extrainning' : `${m.alta ? 'Alta' : 'Baja'} del ${m.ent}`}: ${lio ? 'sal del lío' : 'a lanzar'}</h2><p class="info">${d ? `${d > 0 ? 'Ganan' : 'Pierden'} ${Math.max(m.yo, m.el)}-${Math.min(m.yo, m.el)}` : `Empate a ${m.yo}`} · ${m.outs === 1 ? '1 out' : `${m.outs} outs`} · ${c.length === 3 ? 'bases llenas' : c.length ? `corredor en ${c.join(' y ')}` : 'bases limpias'}</p>${this.lineas(m)}<p class="info">${s.ln ? `Llevas <b>${enteras(s)}</b> entradas, ${s.lh === 1 ? '1 hit' : `${s.lh} hits`}, ${s.lc === 1 ? '1 carrera' : `${s.lc} carreras`} y ${s.lk === 1 ? '1 ponche' : `${s.lk} ponches`}. Brazo: <b>${Math.round(L.br)}%</b>` : G.yo.tod ? 'Hoy las lanzas todas. El brazo es tuyo, cuídalo.' : 'Lanzas tú las entradas que deciden. Las demás corren solas, según tus números.'}</p><p class="nota">Vienen ${sig.map(b => `#${b.num} ${esc(b.nombre)}`).join(', ').replace(/, ([^,]*)$/, ' y $1')}.</p>${Lomita.manias() ? `<p class="nota estudio">Te tienen estudiado: esperan ${Lomita.manias()}. Cámbiales.</p>` : ''}${m.log.length ? `<ul class="log">${m.log.slice(-3).map(x => `<li>${esc(x)}</li>`).join('')}</ul>` : ''}<button class="gran" id="ok">A la lomita</button><button class="lin" id="sola">Que corra sola</button>`, 'abajo tarjeta'); const f = v => { Son.clic(); this.panel(''); $('#hud').hidden = modo !== 'juego'; r(v); }; $('#ok').onclick = () => f(true); $('#sola').onclick = () => f(false); });
  },
  charla(quien, frase, info, ops) { $('#canto').className = ''; let ya = false; return new Promise(r => { this.panel(`<p class="habla">${quien}</p><blockquote>${frase}</blockquote><p class="info">${info}</p>${ops.map(([t], i) => `<button class="${i ? 'seg' : 'gran'}" ${i ? '' : 'id="ok"'} data-op="${i}">${t}</button>`).join('')}`, 'abajo tarjeta'); $$('[data-op]').forEach(x => x.onclick = () => { if (ya) return; ya = true; Son.clic(); this.panel(''); $('#hud').hidden = modo !== 'juego'; r(ops[+x.dataset.op][1]); }); }); },
  brazoTxt(s) { const q = (n, u, v) => n ? n === 1 ? `1 ${u}` : `${n} ${v}` : `sin ${v}`; return `${enteras(s)} ${s.lo === 3 ? 'entrada' : 'entradas'}, ${q(s.lh, 'hit', 'hits')}, ${q(s.lc, 'carrera', 'carreras')}, ${q(s.lb, 'boleto', 'boletos')} y ${q(s.lk, 'ponche', 'ponches')}`; },
};
