// Las Grandes Ligas completas: 30 equipos en dos ligas y seis divisiones, 162 juegos, la postemporada de octubre, y simular los juegos que no quieras jugar.
/* ---------- Los equipos. Los seis de siempre conservan su número; los nuevos van detrás ---------- */
const LIGAN = ['Liga del Este', 'Liga del Oeste'], DIVI = [['Norte', 'Centro', 'Sur'], ['Norte', 'Centro', 'Pacífico']];
{
  [[0, 0], [0, 0], [0, 2], [1, 0], [1, 1], [1, 2]].forEach(([li, dv], i) => Object.assign(LIGAS[6][i], { li, dv, fi: i }));
  // apodo, ciudad, siglas, letra de la gorra, color, color de las letras, muro, estadio, giro del cielo, de qué organización suben, liga y división
  const N = [
    ['Glaciares', 'Toronto', 'GLA', 'T', '#8fd0e8', '#12384f', '#12384f', 'Estadio Glaciar', 8, 0, 0, 0, { osc: 1, go: '#12384f' }], ['Castores', 'Montreal', 'CAS', 'M', '#7a2e1f', '#ffe3b0', '#3a1912', 'Parque de los Castores', 15, 1, 0, 0, { l2: 1 }], ['Campaneros', 'Filadelfia', 'CAM', 'F', '#96692a', '#fff3d6', '#3b2a12', 'Parque de la Campana', 29, 0, 0, 0, { l2: 1, blo: 1 }],
    ['Almirantes', 'Baltimore', 'ALM', 'B', '#163a63', '#f2b632', '#0f2845', 'Muelle Almirante', 36, 1, 0, 1, { l2: 1 }], ['Centinelas', 'Washington', 'CEN', 'W', '#6b1f3a', '#f3e3c2', '#3a1020', 'Parque Centinela', 50, 1, 0, 1, { l2: 1, blo: 1 }], ['Fundidores', 'Pittsburgh', 'FUN', 'P', '#1d1d20', '#ff8a1f', '#141416', 'La Fundición', 57, 0, 0, 1, { l2: 1, blo: 1 }],
    ['Rockeros', 'Cleveland', 'ROC', 'C', '#6a2fb0', '#ffffff', '#2a1450', 'Parque del Rock', 71, 3, 0, 1, {}], ['Vapores', 'Cincinnati', 'VAP', 'C', '#5c7f95', '#ffffff', '#24353f', 'Muelle del Vapor', 78, 3, 0, 1, { blo: 1 }], ['Barracudas', 'Tampa', 'BAR', 'T', '#00a3a1', '#ffffff', '#053f49', 'Bahía Barracuda', 92, 2, 0, 2, { art: 'las' }],
    ['Locomotoras', 'Atlanta', 'LOC', 'A', '#2b2b2f', '#ff5a3c', '#1a1a1d', 'La Gran Estación', 99, 2, 0, 2, { art: 'las', l2: 1, blo: 1 }], ['Trovadores', 'Nashville', 'TRO', 'N', '#2c3f8f', '#ffd24a', '#18225a', 'Parque Trovador', 113, 2, 0, 2, { l2: 1 }], ['Trompetas', 'Nueva Orleans', 'TRP', 'NO', '#146b3a', '#f0c23b', '#2b1650', 'Parque de las Trompetas', 120, 4, 0, 2, { art: 'las', l2: 1, pe: 'Orleans' }],
    ['Toneleros', 'Milwaukee', 'TON', 'M', '#6f4319', '#ffe2a8', '#3b230e', 'La Tonelería', 12, 3, 1, 0, { l2: 1 }], ['Búhos', 'Minnesota', 'BUH', 'M', '#34435c', '#ffd766', '#1b2435', 'El Nido', 26, 3, 1, 0, { l2: 1 }], ['Motores', 'Detroit', 'MOT', 'D', '#c8102e', '#ffffff', '#3a0a12', 'Estadio Motor', 33, 3, 1, 0, { blo: 1 }],
    ['Arqueros', 'San Luis', 'ARQ', 'SL', '#1f7a4d', '#ffffff', '#0d3a24', 'Parque del Arco', 47, 3, 1, 0, {}], ['Satélites', 'Houston', 'SAT', 'H', '#2a1f6b', '#ff9f1c', '#150f3a', 'Estadio Satélite', 54, 4, 1, 1, { l2: 1, blo: 1 }], ['Tornados', 'Kansas City', 'TOR', 'KC', '#718c2b', '#ffffff', '#2f3a12', 'El Ojo del Tornado', 61, 4, 1, 1, { blo: 1 }],
    ['Pumas', 'Colorado', 'PUM', 'C', '#c9a46a', '#1d1d1d', '#3a2c18', 'Parque de las Cumbres', 75, 4, 1, 1, { osc: 1, blo: 1, go: '#3a2c18' }], ['Cactus', 'Arizona', 'CAC', 'A', '#3f8f3a', '#ffe9c9', '#5b2d16', 'El Jardín del Cactus', 82, 5, 1, 1, { l2: 1 }], ['Surfistas', 'San Diego', 'SUR', 'SD', '#f0684a', '#ffffff', '#0e5a78', 'Parque de la Ola', 96, 5, 1, 2, {}],
    ['Tranvías', 'San Francisco', 'TRA', 'SF', '#8a2432', '#f6e3b4', '#40121a', 'Parque del Tranvía', 103, 5, 1, 2, { l2: 1 }], ['Orcas', 'Seattle', 'ORC', 'S', '#101c26', '#7fe0d0', '#0b2a2e', 'Bahía de las Orcas', 117, 5, 1, 2, { art: 'las', l2: 1 }], ['Luceros', 'Las Vegas', 'LUC', 'LV', '#b81f93', '#ffe95c', '#3a0a2f', 'Estadio Lucero', 5, 5, 1, 2, { l2: 1 }],
  ];
  N.forEach(([ap, ci, ab, ini, c, c2, m, par, g, fi, li, dv, x], k) => LIGAS[6].push({ id: 'l6' + (k + 6), n: `${ap} de ${ci}`, ap, art: 'los', de: `de ${ci}`, co: ci, ab, c, c2, ini, est: 'grande', par, ciu: ci, m, g, us: 1, li, dv, fi, ...x }));
}
// Peloteros inventados: a cada equipo le tocan veinte
const APGL = [...APUS, 'Anderson', 'Carter', 'Hughes', 'Foster', 'Bennett', 'Reed', 'Coleman', 'Brooks', 'Hayes', 'Parker', 'Figueroa', 'Herrera', 'Núñez', 'Valdez', 'Jiménez', 'Medina', 'Rojas', 'Cordero', 'Salas', 'Quintero', 'Nakamura', 'Sato', 'Park', 'Lee', 'Choi', 'Walsh', 'Murphy', 'Sullivan', 'Fischer', 'Weber', 'Novak', 'Kowalski', 'Rossi', 'Moretti', 'Tremblay', 'Leblanc', 'Ortega', 'Lozano', 'Sandoval', 'Ferreira'];
const RONDA = [null, { n: 'Serie de Comodín', g: 2, en: 'en la Serie de Comodín', a: 'a la Serie de Comodín' }, { n: 'Serie Divisional', g: 3, en: 'en la Serie Divisional', a: 'a la Serie Divisional' }, { n: 'Serie de Campeonato', g: 4, en: 'en la Serie de Campeonato', a: 'a la Serie de Campeonato' }, { n: 'Serie Final', g: 4, en: 'en la Serie Final', a: 'a la Serie Final' }];

const May = {
  N: 162, LIM: 108, // juegos de la temporada, y en cuál se cierra el mercado de cambios
  va: (g = G) => (g?.cat ?? 5) === 6 && !!g.nj,
  dos: () => G?.yo?.pos === 'P' && !!G.yo.dos, puro: () => G?.yo?.pos === 'P' && !G.yo.dos, // el que lanza y batea; y el que solo lanza
  des: () => typeof Sim !== 'undefined' && !!Sim.des || !!G?.partido?.des && modo !== 'menu', // hoy no lanza: es bateador designado
  filial: e => LIGAS[6][e]?.fi ?? 0, // en qué organización está cuando lo bajan
  div: e => `${['Este', 'Oeste'][e.li]} ${DIVI[e.li][e.dv]}`,
  nombres(e) { return e.nm ||= (() => { const i = Math.max(0, LIGAS[6].indexOf(e)), r = this.dado(i * 77 + 5); return this.mezcla([...APGL], r).slice(0, 20); })(); },
  dado(s) { let a = s >>> 0; return () => { a = (a + 0x6D2B79F5) | 0; let t = Math.imul(a ^ (a >>> 15), 1 | a); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }; }, // siempre lo mismo con el mismo número
  mezcla(L, r = Math.random) { for (let i = L.length - 1; i > 0; i--) { const k = Math.floor(r() * (i + 1)); [L[i], L[k]] = [L[k], L[i]]; } return L; },
  semilla(...n) { let h = 7; for (const x of [String(G.id || G.yo.nombre), ...n].join('/')) h = (Math.imul(h, 31) + x.charCodeAt(0)) | 0; return h >>> 0; },

  /* ---------- La tabla y el calendario ---------- */
  // f: qué tan bueno es cada equipo. De un año para otro cambia, pero el malo no amanece campeón
  tabla() { const v = G?.tabla?.length === 30 ? G.tabla : null; return LIGAS[6].map((_, i) => ({ g: 0, p: 0, f: +(.28 + clamp((v ? (v[i].f - .28) * .55 : 0) + rnd(-.42, .42), -.55, .55)).toFixed(2) })); },
  ayuda: (m, brazos) => May.va() && ['reg', 'semi', 'final'].includes(m.fase) ? (G.tabla[G.eq].f - .28) * (brazos ? .045 : .075) - (brazos ? 0 : .017) : 0, // qué tan buenos son tus compañeros: con el bate y con el brazo
  prob: (a, b) => clamp(.5 + (G.tabla[a].f - G.tabla[b].f) * .28, .2, .8),
  uno(a, b) { const w = Math.random() < this.prob(a, b); G.tabla[w ? a : b].g++; G.tabla[w ? b : a].p++; return w; },
  dia(...fuera) { const L = this.mezcla(LIGAS[6].map((_, i) => i).filter(i => !fuera.includes(i))); for (let k = 0; k + 1 < L.length; k += 2) this.uno(L[k], L[k + 1]); }, // los demás juegan el mismo día
  // Las 54 series de tu temporada: contra los de tu división más veces, y al final, solo contra ellos
  cal(eq = G.eq) {
    const k = [G.id, G.temp, eq].join(); if (this.ck === k) return this.cl; const E = LIGAS[6], me = E[eq], r = this.dado(this.semilla(G.temp, eq)), q = f => this.mezcla(E.map((_, i) => i).filter(i => i !== eq && f(E[i])), r);
    const D = q(e => e.li === me.li && e.dv === me.dv), L = q(e => e.li === me.li && e.dv !== me.dv), O = q(e => e.li !== me.li), H = [], A = [], m = [...D];
    for (const i of D) { H.push(i, i); A.push(i, i); } for (const i of L) { H.push(i); A.push(i); } O.forEach((i, n) => (n % 2 ? H : A).push(i)); while (H.length + A.length < 54) (H.length <= A.length ? H : A).push(m.pop());
    const saca = (B, i) => { B.splice(B.indexOf(i), 1); return i; }, fin = [[saca(A, D[0]), 0], [saca(H, D[1]), 1], [saca(H, D[2]), 1], [saca(A, D[3]), 0]]; this.mezcla(H, r); this.mezcla(A, r); const S = []; for (let b = 0; b < 50; b++) S.push((b < 48 ? b % 4 < 2 : b === 48) ? [H.pop(), 1] : [A.pop(), 0]); S.push(...fin);
    for (let v = 0; v < 3; v++) for (let b = 1; b < 51; b++) if (S[b][0] === S[b - 1][0]) { const ok = z => z > 0 && S[z][1] === S[b][1] && S[z][0] !== S[b - 1][0] && S[z][0] !== S[b + 1]?.[0] && S[z - 1][0] !== S[b][0] && S[z + 1][0] !== S[b][0]; for (let d = 2; d < 50; d++) { const z = [b + d, b - d].find(z => z < 50 && z > 0 && ok(z)); if (z) { [S[b], S[z]] = [S[z], S[b]]; break; } } } // dos series seguidas contra el mismo, no
    this.ck = k; return this.cl = S;
  },
  par(j = G.j) { const [r, c] = this.cal()[Math.min(53, Math.floor(j / 3))]; return [r, !!c]; },
  hoy() { // el juego que toca
    const f = G.fase; if (f === 'reg') { const [riv, casa] = this.par(), k = G.j % 3; return { fase: f, riv, casa, est: 'grande', tarde: k === 2 && (G.j / 3 | 0) % 2 === 0, inn: 9, f: G.tabla[riv].f, ...(this.dos() && G.j % 5 ? { des: 1 } : {}), tit: `Juego ${G.j + 1} de ${G.nj}` }; }
    const s = G.serie, n = s.g + s.p, casa = 'HHHHHHH,HHAAHHH,HHAAAHH'.split(',')[s.n - 2][n] === 'H' ? s.casa : !s.casa; return { fase: f, riv: s.riv, casa, est: 'grande', tarde: false, inn: 9, f: Math.max(.2, G.tabla[s.riv].f + (s.r > 3 ? .2 : .12)), ...(this.dos() && n % 3 ? { des: 1 } : {}), tit: `${s.r > 3 ? 'Serie Final de las Grandes Ligas' : RONDA[s.r].n}, juego ${n + 1}` };
  },
  orden(f) { const t = G.tabla; return LIGAS[6].map((e, i) => i).filter(i => f(LIGAS[6][i])).sort((a, b) => t[b].g - t[a].g || (a === G.eq ? -1 : b === G.eq ? 1 : t[b].f - t[a].f)); },
  enDiv: (li, dv) => May.orden(e => e.li === li && e.dv === dv),
  jd: (a, b) => ((G.tabla[a].g - G.tabla[a].p) - (G.tabla[b].g - G.tabla[b].p)) / 2, // cuántos juegos le lleva a a b
  jds: v => v <= 0 ? '—' : `${Math.floor(v) || ''}${v % 1 ? '½' : ''}`, juegosDe: v => v === .5 ? 'medio juego' : v === 1 ? 'un juego' : `${May.jds(v)} juegos`,
  cuadro(li) { const D = [0, 1, 2].map(d => this.enDiv(li, d)[0]), t = this.orden(e => e.li === li); return [...t.filter(i => D.includes(i)), ...t.filter(i => !D.includes(i)).slice(0, 3)]; }, // los tres primeros de división y tres comodines
  lugar(eq = G.eq) { const e = LIGAS[6][eq], L = this.enDiv(e.li, e.dv), pos = L.indexOf(eq) + 1, C = this.cuadro(e.li), k = C.indexOf(eq), jd = pos > 1 ? this.jd(L[0], eq) : 0; return { pos, jd, k, com: k < 0 ? this.jd(C[5], eq) : 0 }; },
  peor(no = G.eq) { const t = G.tabla, v = i => { const n = t[i].g + t[i].p; return n < 12 ? t[i].f : t[i].g / n; }; return LIGAS[6].map((_, i) => i).filter(i => i !== no).sort((a, b) => v(a) - v(b) || t[a].f - t[b].f)[0]; }, // el sótano de las dos ligas

  /* ---------- Se acabó un juego ---------- */
  apunta(g) { G.ul = ((G.ul || '') + (g ? 'g' : 'p')).slice(-10); },
  // El que solo lanza va cada cinco días: los juegos que siguen los juega su equipo sin él
  descansa(n) { const R = []; while (R.length < n && G.j < G.nj) { const [r] = this.par(), w = this.uno(G.eq, r); this.dia(G.eq, r); this.apunta(w); G.j++; R.push(w ? 1 : 0); } return R; },
  cierra(m, gano) {
    if (m.fase === 'reg') { G.tabla[G.eq][gano ? 'g' : 'p']++; G.tabla[m.riv][gano ? 'p' : 'g']++; this.dia(G.eq, m.riv); this.apunta(gano); G.j++; const des = this.puro() ? this.descansa(4) : null; if (G.j < G.nj) return des ? { des } : null; return { ...this.finReg(), ...(des ? { des } : {}) }; }
    const s = G.serie, des = []; s[gano ? 'g' : 'p']++; if (this.puro()) while (des.length < 2 && s.g < s.n && s.p < s.n) { const w = Math.random() < this.prob(G.eq, s.riv); s[w ? 'g' : 'p']++; des.push(w ? 1 : 0); }
    const x = { ...(des.length ? { des } : {}), ...(s.r > 3 ? { fs: [s.g, s.p] } : {}) }; if (s.g < s.n && s.p < s.n) return des.length ? x : null; if (s.p >= s.n) return { ...T.fin({ fuera: s.r > 3 ? 'final' : 'semi', ronda: s.r }), ...x }; return { ...this.avanza(), ...x };
  },
  finReg() { // se acabaron los 162: quién entra
    G.sreg = { ...G.stats }; const C = [this.cuadro(0), this.cuadro(1)], li = LIGAS[6][G.eq].li, k = C[li].indexOf(G.eq), l = this.lugar(), x = { pos: l.pos, jd: l.jd, com: l.com, div: this.div(LIGAS[6][G.eq]), g: G.tabla[G.eq].g, p: G.tabla[G.eq].p }; if (k < 0) return T.fin({ fuera: 'reg', ...x });
    G.pos = { c: C, v: [{}, {}], s: [] }; let r = 1; if (k < 2) { this.ronda(li, 1); r = 2; } this.serie(li, r); return { paso: 'semi', ...x, r, bye: k < 2 };
  },
  /* ---------- Octubre: seis por liga; los dos mejores descansan la primera ronda ---------- */
  llaves(l, r) { const c = G.pos.c[l], v = G.pos.v[l]; return r === 1 ? [[c[2], c[5]], [c[3], c[4]]] : r === 2 ? [[c[0], v[1][1]], [c[1], v[1][0]]] : [v[2]]; },
  duelo(a, b, n) { let g = 0, p = 0; const w = this.prob(a, b); while (g < n && p < n) Math.random() < w ? g++ : p++; return g === n ? [a, b, p] : [b, a, g]; }, // gana, pierde, y cuántos le ganaron
  ronda(l, r, mio) { G.pos.v[l][r] = this.llaves(l, r).map(([a, b]) => { const x = mio && (a === G.eq || b === G.eq) ? mio : this.duelo(a, b, RONDA[r].g); G.pos.s.push([l, r, ...x]); return x[0]; }); },
  serie(l, r) { const [a, b] = this.llaves(l, r).find(q => q.includes(G.eq)), riv = a === G.eq ? b : a, c = G.pos.c[l]; G.fase = 'semi'; G.serie = { r, riv, g: 0, p: 0, n: RONDA[r].g, casa: c.indexOf(G.eq) < c.indexOf(riv) }; },
  avanza() {
    const s = G.serie, l = LIGAS[6][G.eq].li, r = s.r; if (r > 3) { G.pos.s.push([2, 4, G.eq, s.riv, s.p]); G.sf = Premios.serie(); G.anillos = (G.anillos || 0) + 1; return T.fin({ campeon: true }); }
    this.ronda(l, r, [G.eq, s.riv, s.p]); if (r < 3) { this.serie(l, r + 1); return { paso: 'semi', r: r + 1 }; }
    for (const q of [1, 2, 3]) this.ronda(1 - l, q); const riv = G.pos.v[1 - l][3][0]; G.fase = 'final'; G.sfin = { ...G.stats }; G.serie = { r: 4, riv, g: 0, p: 0, n: 4, casa: G.tabla[G.eq].g >= G.tabla[riv].g }; return { paso: 'final', r: 4 };
  },

  /* ---------- Carreras que venían con seis equipos y diez juegos ---------- */
  alDia(g) {
    if (!g || (g.cat ?? 5) !== 6 || g.nj || g.fase !== 'reg' || !Array.isArray(g.tabla)) return g; const G_ = G; G = g; const v = g.tabla, t = this.tabla(); v.slice(0, 6).forEach((x, i) => { if (t[i]) t[i] = { g: x.g | 0, p: x.p | 0, f: i === g.eq ? .28 : +clamp(Number(x.f) || .28, -.27, .83).toFixed(2) }; }); g.tabla = t; g.nj = this.N; g.j = Math.max(0, g.j | 0);
    for (let i = 6; i < 30; i++) for (let k = 0; k < g.j; k++) t[i][Math.random() < .5 + (t[i].f - .28) * .28 ? 'g' : 'p']++; if (g.carrera?.jj) g.nuevagl = 1; G = G_; return g;
  },
  // Lo que llega por un enlace o de la nube se rearma dato por dato
  sanea(n, g) {
    const N = (v, a, b) => Math.min(b, Math.max(a, Math.floor(Number(v) || 0))), E = v => N(v, 0, 29), S = s => Object.fromEntries(Object.keys(vacio()).map(k => [k, N(s?.[k], 0, 99999)])); if (g.cat !== 6 || !n.nj || !Array.isArray(n.tabla) || n.tabla.length !== 30) return false;
    Object.assign(g, { nj: this.N, stats: S(n.stats), tabla: n.tabla.map(x => ({ g: N(x?.g, 0, 162), p: N(x?.p, 0, 162), f: +clamp(Number(x?.f) || 0, -.6, .9).toFixed(2) })), ul: String(n.ul || '').replace(/[^gp]/g, '').slice(-10) });
    const s = n.serie, c = n.pos?.c, bien = Array.isArray(c) && c.length === 2 && c.every(L => Array.isArray(L) && L.length === 6 && L.every(i => Number.isInteger(i) && i >= 0 && i < 30)); if (n.fase === 'reg' || !bien || !s || !RONDA[s.r] || !Number.isInteger(s.riv) || s.riv < 0 || s.riv > 29 || s.riv === g.eq) { g.j = N(n.j, 0, this.N - 1); return true; }
    const V_ = v => Object.fromEntries([1, 2, 3].filter(r => Array.isArray(v?.[r])).map(r => [r, v[r].slice(0, 2).map(E)])), k = RONDA[s.r].g; Object.assign(g, { j: this.N, fase: s.r > 3 ? 'final' : 'semi', pos: { c: c.map(L => L.map(E)), v: [V_(n.pos.v?.[0]), V_(n.pos.v?.[1])], s: (Array.isArray(n.pos.s) ? n.pos.s : []).slice(0, 14).map(x => [N(x?.[0], 0, 2), N(x?.[1], 1, 4), E(x?.[2]), E(x?.[3]), N(x?.[4], 0, 3)]) }, serie: { r: N(s.r, 1, 4), riv: E(s.riv), g: N(s.g, 0, k - 1), p: N(s.p, 0, k - 1), n: k, casa: !!s.casa } }); return true;
  },
  voces(m = G?.partido) { return ['w_may', G?.eq, m && m.riv < 30 ? m.riv : -1].map(v => v === 'w_may' ? v : v > 5 ? 'w_g' + v : '').filter(Boolean); }, // los nombres de los dos equipos que juegan
};

/* ---------- Simular: el mismo juego, con las mismas reglas, resuelto con tus números ---------- */
const Sim = {
  on: 0, des: 0, para: 0,
  // Lo que haces en un turno, según tus atributos y a quién te enfrentas
  prob() {
    const a = G.yo.at, x = xNv(nivel()), z = k => (Math.min(99, a[k] ?? 40) - (52 + x * 5.2)) / 20, c = z('con'), p = z('pod'), o = z('ojo'), v = z('vel');
    return { bb: clamp(.085 + .028 * o + .006 * p, .03, .19), k: clamp(.215 - .045 * c - .010 * o, .07, .42), hr: clamp(.034 + .022 * p + .006 * c, .004, .105), en: clamp(.300 + .028 * c + .008 * v, .2, .4), d3: clamp(.025 + .012 * v, .004, .06), v };
  },
  mueve(m, n, quien) { // cuántos anotan con un batazo de n bases
    let c = 0; const nb = [0, 0, 0, 0]; for (let b = 3; b > 0; b--) if (m.bases[b]) { const d = b + n + (n === 1 && b === 2 && Math.random() < .55 || n === 2 && b === 1 && Math.random() < .4 ? 1 : 0); if (d > 3) c++; else nb[d] = m.bases[b]; } if (n > 3) c++; else nb[n] = quien; m.bases = nb; return c;
  },
  turno(m) {
    const l = m.linea, q = this.prob(), yo_ = G.yo.nombre, y0 = m.yo; m.idx = 3; l.pa = (l.pa || 0) + 1; if (Math.random() < q.bb) { l.bb++; P.boleto(m, yo_); l.ci += m.yo - y0; return this.robo(m, q); }
    const x = Math.random(); if (x < q.k) { l.vb++; l.k++; m.outs++; return; }
    if (x < q.k + q.hr || Math.random() < q.en) { const u = Math.random(), n = x < q.k + q.hr ? 4 : u < q.d3 ? 3 : u < q.d3 + .22 ? 2 : 1; l.vb++; l.h++; if (n > 1) l[['d2', 'd3', 'hr'][n - 2]]++; m.hits[m.alta ? 0 : 1]++; const c = this.mueve(m, n, yo_); l.ci += c; P.anota(m, c); if (n < 3) this.robo(m, q); return; }
    if (m.bases[3] && m.outs < 2 && Math.random() < .34) { m.bases[3] = 0; m.outs++; l.ci++; P.anota(m, 1); return; } // elevado de sacrificio
    l.vb++; if (m.bases[1] && m.outs < 2 && Math.random() < .16) { m.bases[1] = 0; m.outs += 2; } else { m.outs++; if (m.outs < 3 && Math.random() < .5) for (let b = 2; b > 0; b--) if (m.bases[b] && !m.bases[b + 1]) { m.bases[b + 1] = m.bases[b]; m.bases[b] = 0; } }
  },
  robo(m, q) { const l = m.linea, b = m.bases[1] === G.yo.nombre && !m.bases[2] ? 1 : m.bases[2] === G.yo.nombre && !m.bases[3] ? 2 : 0; if (!b || m.outs > 2 || Math.random() > clamp((b === 1 ? .16 : .05) + q.v * .12, 0, .4)) return; if (Math.random() < clamp(.73 + q.v * .07, .5, .92)) { m.bases[b + 1] = m.bases[b]; m.bases[b] = 0; l.br++; } else { m.bases[b] = 0; m.outs++; l.cr++; } },
  // Una bola que va para tu puesto
  fildea(m) {
    if (Defensa.i() === 8) return Catcher.simula(m);
    const l = m.linea, g = (Math.min(99, G.yo.at.gua ?? 40) - 60) / 40, x = Math.random(), er = clamp(.036 - g * .022, .008, .08), ok = clamp(.80 + g * .10, .6, .92); m.dn = (m.dn || 0) + 1; m.dv = 0; l.dj++;
    if (x < ok) { l.dh++; if (Math.random() < (jardin() ? .27 : .20) + g * .10) l.dg++; const dp = Defensa.i() < 5 && m.bases[1] && m.outs < 2 && Math.random() < .2; if (dp) m.bases[1] = 0; m.outs = Math.min(3, m.outs + (dp ? 2 : 1)); }
    else if (x < ok + er) { l.de++; P.boleto(m, 'x'); } else { m.hits[m.alta ? 0 : 1]++; const c = this.mueve(m, jardin() && Math.random() < .5 ? 2 : 1, 'x'); P.anota(m, c); }
  },
  corre(m) { // el partido entero, o lo que le falte
    this.des = m.des ? 1 : 0; this.on = 1; if (esP() && !m.lz) m.lz = Lomita.nuevo(m); try { for (let s = 0; s < 700; s++) { const q = P.turno(m); if (q === 'fin') break; if (q === 'yo') this.turno(m); else if (q === 'def') this.fildea(m); else { m.lz.en = 0; m.lz.no = m.ent; } } } finally { this.on = 0; this.des = 0; } delete m.linea.pa; return m;
  },
  // Lo juega y lo anota donde va: tabla, números, sueldo y cómo te ve el club
  uno() { const m = G.partido || P.nuevo(T.hoy()), j0 = G.j; Dif.empieza(m); this.corre(m); this.des = m.des ? 1 : 0; this.on = 1; let x; try { x = anotaJuego(m, 1); } finally { this.on = 0; this.des = 0; } return { ...x, m, n: G.fase === 'reg' && !x.r?.cierre ? G.j - j0 : 1 }; },
};

/* ---------- Pantallas ---------- */
const nivelMay = e => `<i style="background:${e.c}"></i>`;
const VistaMay = {
  // En la pestaña Jugar: cómo va el equipo
  vaGL() {
    if (!May.va() || G.fase !== 'reg') return ''; const l = May.lugar(), e = miEq(), [r] = May.par(), k = G.j % 3, u = G.ul || '', nada = G.j < 5; return `<div class="vagl"><span>${nada ? `${LIGAN[e.li]}, división ${DIVI[e.li][e.dv]}` : `<b>${l.pos}.º</b> en la ${May.div(e)}${l.pos > 1 && l.jd > 0 ? `, a ${May.juegosDe(l.jd)}` : ''}${l.k >= 0 ? l.pos > 1 ? ', con un comodín' : '' : l.com > 0 && l.com < l.jd ? `, y a ${May.juegosDe(l.com)} del comodín` : ''}`}</span>${u ? `<span class="ult" role="img" aria-label="Últimos ${u.length} juegos: ganaron ${[...u].filter(c => c === 'g').length}">${[...u].map(c => `<i class="${c}"></i>`).join('')}</span>` : ''}</div>${May.dos() ? `<p class="nota">${G.j % 5 ? `Hoy no lanzas: bateas de designado. Te toca la lomita en ${5 - G.j % 5 === 1 ? 'el próximo juego' : `${5 - G.j % 5} juegos`}.` : 'Hoy te toca lanzar y batear.'}</p>` : ''}${May.puro() ? '<p class="nota">Lanzas cada cinco juegos. Los otros cuatro los juega tu equipo.</p>' : `<p class="nota">Serie contra ${LIGAS[6][r].art} ${LIGAS[6][r].ap}: juego ${k + 1} de 3.</p>`}`;
  },
  conSim(b) { return May.va() && !G.cm && !(G.partido && G.partido.fase !== G.fase) ? `<div class="jsim">${b}<button class="seg" id="sim">Simular<small>${G.partido ? 'lo que falta' : G.fase === 'reg' ? 'los que quieras' : 'este juego'}</small></button></div>` : b; }, // al lado de Jugar
  // Hasta dónde se simula
  simular() {
    if (G.partido || G.fase !== 'reg') return this.simula(1); this.vista = 'simula'; const q = G.nj - G.j, S = Math.ceil(G.nj / 2) - G.j, ops = []; const ya = new Set(), pon_ = (n, t, s) => { if (n > 0 && n <= q && !ya.has(n)) { ya.add(n); ops.push([n, t, s]); } };
    if (May.puro()) { pon_(Math.min(q, 5), 'Tu próxima salida', 'Y los juegos en que descansas'); pon_(25, 'Cinco salidas', '25 juegos'); } else { pon_(1, 'Este juego', ''); if (G.j % 3 < 2) pon_(3 - G.j % 3, 'Lo que queda de la serie', `${3 - G.j % 3} juegos`); pon_(10, 'Diez juegos', ''); pon_(30, 'Un mes', '30 juegos'); }
    if (S > 0) pon_(S, 'Hasta el Juego de las Estrellas', `${S} juegos`); if (May.LIM > G.j) pon_(May.LIM - G.j, 'Hasta que cierre el mercado de cambios', `${May.LIM - G.j} juegos`); pon_(q, 'Hasta el final de la temporada', `${q} juegos`);
    this.panel(`<h2>¿Hasta dónde?</h2><p class="info">Lo que simulas cuenta para la tabla, tus números y tu sueldo. Los puntos para entrenar solo salen de los juegos que juegas tú.</p>${ops.map(([n, t, s]) => `<button class="seg" data-n="${n}">${t}${s ? `<small>${s}</small>` : ''}</button>`).join('')}<button class="lin" id="vuelve">Volver</button>`, 'abajo'); camMenu(false);
    $$('[data-n]').forEach(b => b.onclick = () => { Son.clic(); this.simula(+b.dataset.n); }); $('#vuelve').onclick = () => { Son.clic(); this.casa(); };
  },
  async simula(n) {
    Son.abrir(); const ses = ++sesion, e = miEq(), de = { ...G.stats }, med0 = G.med ?? 45, post = G.fase !== 'reg', viejo = !!G.partido, antes = { cat: 6, eq: G.eq, e, r: e }; this.vista = 'sim'; Sim.para = 0; let hechos = 0, din = 0, u = null, mejor = null, g = 0, p = 0, R = []; const V0 = Math.max(26, Math.min(240, 2600 / Math.max(1, n)));
    const cuenta = l => (l.hr * 4 + l.h + l.ci * .8 + (l.lo ? l.lk * .8 + (l.lo >= 18 && !l.lc ? 6 : 0) - l.lc : 0)), dice_ = l => [l.vb || l.bb ? `${l.h} de ${l.vb}${l.hr ? `, ${l.hr > 1 ? l.hr + ' HR' : 'jonrón'}` : ''}${l.ci ? `, ${l.ci} CI` : ''}` : '', l.lo ? `${enteras(l)} entradas, ${l.lk} K, ${l.lc} ${l.lc === 1 ? 'carrera' : 'carreras'}` : ''].filter(Boolean).join(' · ');
    if (n > 2) { this.panel(`<div class="tit"><h2 id="sj"></h2><span id="sr"></span></div><div class="simr" id="su"></div><div class="simc" id="sc" aria-hidden="true"></div><p class="info" id="st"></p><button class="seg" id="par">Parar aquí</button>`, 'abajo'); camMenu(false); $('#par').onclick = () => { Son.clic(); Sim.para = 1; }; }
    const pinta = x => { if (!$('#sj')) return; const a = x.m; $('#sj').textContent = `Juego ${Math.min(G.nj, G.fase === 'reg' && !x.r?.cierre ? G.j : G.nj)} de ${G.nj || May.N}`; $('#sr').textContent = `${g}-${p}`; const me = e, ri = x.antes.r; $('#su').innerHTML = (a.casa ? [[ri, a.el], [me, a.yo]] : [[me, a.yo], [ri, a.el]]).map(([q, c]) => `<div style="${colEq(q)}"><b>${q.ap}</b><strong>${c}</strong></div>`).join(''); $('#sc').innerHTML = R.slice(-162).map(c => `<i class="${c}"></i>`).join(''); $('#st').textContent = `Tú: ${dice_(a.linea)}`; };
    while (hechos < n && !Sim.para) {
      const x = u = Sim.uno(); hechos += x.n; din += x.paga.t; g += x.gano ? 1 : 0; p += x.gano ? 0 : 1; R.push(x.gano ? 'g' : 'p'); for (const q of x.r?.des || []) { R.push(q ? 'g' : 'p'); q ? g++ : p++; } const c = cuenta(x.m.linea); if (!mejor || c > mejor.c) mejor = { c, l: { ...x.m.linea }, r: x.antes.r, gano: x.gano }; if (n > 2) { pinta(x); await espera(V0); if (ses !== sesion) { guardar(); return; } } if (G.paso || x.r?.cierre || x.r?.paso || Estrellas.toca()) break;
    }
    guardar(); if (ses !== sesion) return; const fg = Campeones.toca(u.m, u.r, u.antes); if (fg && Baile.quiere()) { if (!await Campeones.desdeMenu(fg, u, ses)) return; } if (n < 3 || u.r?.cierre || u.r?.paso) { if (n < 3) mejor = null; this.finSim({ hechos, g, p, din, u, mejor, de, med0, antes, e, dice_, corto: n < 3, post, viejo }); return; } this.finSim({ hechos, g, p, din, u, mejor, de, med0, antes, e, dice_ });
  },
  finSim(o) { // lo que pasó en esos juegos
    const { u, e } = o, r = u.r, C = r?.cierre, s = C ? C.s : G.stats, d = Object.fromEntries(Object.keys(vacio()).map(k => [k, (s[k] || 0) - (o.de[k] || 0)])), lin = [d.vb || !d.lo ? `${avg(d)}, ${d.hr} HR, ${d.ci} CI${d.br ? `, ${d.br} BR` : ''}` : '', d.lo ? `${record_(d)}, ${efe(d)} EFE, ${d.lk} K` : ''].filter(Boolean).join(' · '), l = C || r?.paso ? null : May.lugar(); this.vista = 'finsim'; const gano = o.g >= o.p; pizarraMenu();
    let h = o.corto ? `<h2>${u.gano ? '¡Ganaron' : 'Perdieron'} ${Math.max(u.m.yo, u.m.el)}-${Math.min(u.m.yo, u.m.el)}${u.gano ? '!' : ''}</h2>${this.lineas(u.m, u.antes)}<p class="info">Tú: ${o.dice_(u.m.linea) || 'sin turnos'}</p>${this.desTxt(r)}` : `<h2>${o.g} ${o.g === 1 ? 'ganado' : 'ganados'} y ${o.p} ${o.p === 1 ? 'perdido' : 'perdidos'}</h2><p class="info">En esos ${o.g + o.p} juegos: <b>${lin}</b>.${o.mejor ? `<br>Tu mejor día, contra ${o.mejor.r.art || ''} ${o.mejor.r.ap}: ${o.dice_(o.mejor.l)}.` : ''}</p>`;
    h += `${l && G.fase === 'reg' ? `<p class="info">Van <b>${G.tabla[G.eq].g}-${G.tabla[G.eq].p}</b>, de ${this.puesto_(l.pos)} en la ${May.div(e)}${l.pos > 1 && l.jd > 0 ? `, a ${May.juegosDe(l.jd)} del primero` : ''}.</p>` : ''}<p class="pts"><b>+${pesos(o.din)}</b> de sueldo</p>${C || !u.med ? '' : this.medidor({ ...u.med, de: o.med0, L: o.corto ? u.med.L : [] })}${this.pasoTxt(r, u.antes)}${Estrellas.toca() ? '<p class="nota">Es la pausa de media temporada: ya salió la lista del Juego de las Estrellas.</p>' : ''}`;
    yo.anim(gano || C?.campeon ? 'celebra' : 'parado', { ciclo: true, mezcla: .25 }); if (C?.campeon) { Fx.papelitos(true, V(0, 0, -5), e.c, '#ffd23f'); Fx.fuegos(10, [[e.c, '#fff'], ['#ffd23f', '#fff6e0']]); Son.grito(1); Son.habla(['campeones', 'c_campeon'], { dura: 6 }); setTimeout(() => Fx.limpia(), 9000); } else if (gano) Son.toca('aplauso', .6, { bus: 'gente' });
    this.boton(h, 'Seguir').then(async () => { this.tab = 'jugar'; await Cuenta.pregunta?.(); this.casa(); });
  },
  puesto_: n => ['', 'primero', 'segundo', 'tercero', 'cuarto', 'quinto'][n] || `${n}.º`,
  desTxt(r) { const D = r?.des; if (!D?.length) return ''; const g = D.filter(Boolean).length, n = D.length; return `<p class="nota">${n === 1 ? `Al otro día descansaste el brazo, y tu equipo ${g ? 'ganó' : 'perdió'}.` : `Mientras descansabas el brazo, tu equipo ${g === n ? `ganó los ${n} juegos` : g ? `ganó ${g} de ${n}` : `perdió los ${n} juegos`}.`}</p>`; },
  // Los avisos de la temporada larga: quién clasifica, qué ronda sigue y cómo terminó
  pasoTxt(f, ant) {
    if (!f) return ''; const C = f.cierre, s = G.serie, r = s && !C ? equipo(s.riv) : null; let h = '';
    if (f.paso === 'semi' && f.pos) h += `<div class="aviso oro"><h3>¡Están en la postemporada!</h3><p>Terminaron ${f.g}-${f.p}, de ${this.puesto_(f.pos)} en la ${f.div}. ${f.bye ? `Con ese récord descansan la primera ronda. En la ${RONDA[2].n} van contra ${r.art} ${r.n}, a ganar tres.` : `Empiezan ${RONDA[1].en} contra ${r.art} ${r.n}, a ganar dos.`}</p></div>`;
    else if (f.paso === 'semi') h += `<div class="aviso oro"><h3>¡Pasaron ${RONDA[f.r].a}!</h3><p>Contra ${r.art} ${r.n}, a ganar ${['', '', 'dos', 'tres', 'cuatro'][s.n]}.</p></div>`; else if (f.paso === 'final') h += `<div class="aviso oro"><h3>¡A la Serie Final!</h3><p>Campeones de la ${LIGAN[miEq().li]}. Ahora ${r.art} ${r.n}: el primero que gane cuatro es campeón de las Grandes Ligas.</p></div>`;
    if (C) h += `<div class="aviso ${f.campeon ? 'oro' : ''}"><h3>${f.campeon ? '¡Campeones de las Grandes Ligas!' : f.fuera === 'final' ? 'Subcampeones de las Grandes Ligas' : f.fuera === 'semi' ? `Llegaron hasta la ${RONDA[f.ronda]?.n || 'semifinal'}` : `Terminaron ${f.g}-${f.p}, de ${this.puesto_(f.pos)} en la ${f.div}`}</h3><p>${f.fuera === 'reg' && f.com > 0 ? `Se quedaron a ${May.juegosDe(f.com)} de la postemporada. ` : ''}Cerraste con ${[C.s.lo ? `${record_(C.s)}, ${efe(C.s)} de efectividad y ${C.s.lk} ponches` : '', C.s.vb || !C.s.lo ? `${avg(C.s)}, ${C.s.hr} jonrones y ${C.s.ci} impulsadas` : ''].filter(Boolean).join('; al bate, ')}. Ahora vienen los premios.${G.paso ? '' : G.oferta ? ' Se venció tu contrato: eres agente libre.' : G.con?.q ? ` Te ${G.con.q === 1 ? 'queda' : 'quedan'} ${temps(G.con.q)} de contrato.` : ''}</p></div>`; void ant; return h;
  },
  /* ---------- La tabla: tu liga y la otra, por divisiones ---------- */
  tablaGL(ver) {
    const me = miEq(), li = ver ?? this.ligaV ?? me.li, C = May.cuadro(li), t = G.tabla, hay = G.j > 0; let h = this.octubre(); h += `<div class="modos" role="group" aria-label="Liga">${LIGAN.map((n, i) => `<button data-li="${i}" aria-pressed="${i === li}">${n}</button>`).join('')}</div>`;
    const D = [0, 1, 2]; if (li === me.li) D.sort((a, b) => (b === me.dv) - (a === me.dv) || a - b);
    for (const d of D) { const L = May.enDiv(li, d); h += `<table class="tgl"><thead><tr><th>${DIVI[li][d]}<th>G<th>P<th>JD</tr></thead><tbody>${L.map((i, n) => { const e = LIGAS[6][i], k = C.indexOf(i); return `<tr class="${i === G.eq ? 'mio' : ''}"><td>${nivelMay(e)}${e.ap}<small>${hay && k > 2 ? 'comodín' : hay && !n && G.j > 20 ? 'líder' : e.ciu}</small><td>${t[i].g}<td>${t[i].p}<td>${n ? May.jds(May.jd(L[0], i)) : '—'}`; }).join('')}</tbody></table>`; }
    const px = []; if (G.fase === 'reg') for (let b = Math.floor(G.j / 3) + 1; b < 54 && px.length < 4; b++) { const [r, c] = May.cal()[b]; px.push(`${c ? 'contra' : 'en la casa de'} ${LIGAS[6][r].art} ${LIGAS[6][r].ap}`); }
    return h + `<p class="nota">A octubre van los tres primeros de división y tres comodines por liga. JD: a cuántos juegos están del primero.${px.length ? ` Después de esta serie: ${px.join(', ').replace(/, ([^,]*)$/, ' y $1')}.` : ''} ${batea() ? `Lanzadores ${NV[nivel()].n}, de hasta ${NV[nivel()].mph + 2} mph.` : `Bateadores ${NV[nivel()].n}.`}</p>`;
  },
  atarTabla() { $$('[data-li]').forEach(b => b.onclick = () => { this.ligaV = +b.dataset.li; Son.clic(); const y = $('#panel').scrollTop; this.casa(); $('#panel').scrollTop = y; }); },
  octubre() { // los resultados de la postemporada
    if (G.fase === 'reg' || !G.pos) return ''; const s = G.serie, me = miEq(), r = LIGAS[6][s.riv], q = (i, g, n) => { const e = LIGAS[6][i]; return `<span class="${i === G.eq ? 'tu' : ''}">${nivelMay(e)}${e.ab} <b>${g}</b></span>`; };
    const F = [1, 2, 3].map(k => { const L = G.pos.s.filter(x => x[1] === k); return L.length ? `<li><small>${RONDA[k].n}</small>${L.map(([, , a, b, p]) => `<div>${q(a, RONDA[k].g)}${q(b, p)}</div>`).join('')}</li>` : ''; }).join('');
    return `<h3>${s.r > 3 ? 'Serie Final de las Grandes Ligas' : RONDA[s.r].n}</h3><p class="serie"><b>${s.g}</b> ${me.ap} · ${r.ap} <b>${s.p}</b></p><p class="nota">Gana el primero que llegue a ${['', '', 'dos', 'tres', 'cuatro'][s.n]}.</p>${F ? `<ul class="octu">${F}</ul>` : ''}`;
  },
  crecio() { // la primera vez: para quien ya era grandeliga, y para el que acaba de llegar
    const ya = G.nuevagl || G.historial.some(h => h.cat === 6), sigue = G.nuevagl ? ` La tuya sigue donde iba: te toca el juego ${G.j + 1}, y no se te borró nada.` : ''; this.vista = 'novedad'; this.tema(); camMenu(true);
    this.boton(`<h2>${ya ? 'Las Grandes Ligas crecieron' : 'Así es en las Grandes Ligas'}</h2><p class="info">${ya ? 'Ahora son' : 'Son'} <b>30 equipos</b> en dos ligas, y la temporada es de <b>162 juegos</b>, con postemporada en octubre.${sigue}</p><p class="info">Juega los que quieras y simula los demás: el botón está en Jugar.</p><p class="info">Y si no estás a gusto, en Dinero puedes <b>pedir un cambio</b>. El dueño decide.</p>`, 'Vamos').then(() => { G.nvM = 1; delete G.nuevagl; guardar(); this.casa(); });
  },
};
