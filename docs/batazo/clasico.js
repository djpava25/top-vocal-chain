// El Clásico Mundial: te convoca la selección cuando ya jugaste en las Grandes Ligas, y vuelve cada cuatro temporadas.
const CLASICO_CADA = 4;
const CLAS = [ // países con peloteros inventados. f: qué tan fuerte es
  { id: 'usa', n: 'Estados Unidos', co: 'Estados Unidos', ab: 'USA', c: '#14264f', c2: '#ffffff', ini: 'USA', f: .68, nombres: ['Smith', 'Johnson', 'Williams', 'Brown', 'Jones', 'Miller', 'Davis', 'Wilson', 'Anderson', 'Taylor', 'Thomas', 'Moore', 'Jackson', 'Martin', 'Thompson', 'White', 'Harris', 'Clark', 'Lewis', 'Walker'] },
  { id: 'jpn', n: 'Japón', co: 'Japón', ab: 'JPN', c: '#a5102c', c2: '#ffffff', ini: 'J', f: .7, nombres: ['Sato', 'Suzuki', 'Takahashi', 'Tanaka', 'Watanabe', 'Ito', 'Yamamoto', 'Nakamura', 'Kobayashi', 'Kato', 'Yoshida', 'Yamada', 'Sasaki', 'Yamaguchi', 'Matsumoto', 'Inoue', 'Kimura', 'Hayashi', 'Shimizu', 'Mori'] },
  { id: 've', n: 'Venezuela', co: 'Venezuela', ab: 'VEN', c: '#7d1733', c2: '#f3bd12', ini: 'V', f: .48, nombres: ['Pérez', 'González', 'Rodríguez', 'Hernández', 'García', 'Blanco', 'Salazar', 'Márquez', 'Colmenares', 'Villalobos', 'Rangel', 'Urdaneta', 'Chacón', 'Briceño', 'Zambrano', 'Montilla', 'Arteaga', 'Lugo', 'Parra', 'Graterol'] },
  { id: 'pr', n: 'Puerto Rico', co: 'Puerto Rico', ab: 'PUR', c: '#c4141d', c2: '#ffffff', ini: 'PR', f: .42, nombres: ['Rivera', 'Ortiz', 'Vélez', 'Cintrón', 'Figueroa', 'Colón', 'Santiago', 'Maldonado', 'Burgos', 'Negrón', 'Ocasio', 'Lebrón', 'Arroyo', 'Pagán', 'Quiñones', 'Cotto', 'Delgado', 'Marrero', 'Torres', 'Berríos'] },
  { id: 'mx', n: 'México', co: 'México', ab: 'MEX', c: '#0c5b3a', c2: '#ffffff', ini: 'M', f: .34, nombres: ['López', 'Ramírez', 'Flores', 'Gutiérrez', 'Chávez', 'Mendoza', 'Aguilar', 'Vázquez', 'Castañeda', 'Arredondo', 'Treviño', 'Meneses', 'Olivas', 'Cazares', 'Valdez', 'Romo', 'Quintana', 'Barreda', 'Urías', 'Solís'] },
  { id: 'cuba', n: 'Cuba', co: 'Cuba', ab: 'CUB', c: '#0a3d91', c2: '#ffffff', ini: 'C', f: .28, nombres: ['Díaz', 'Cruz', 'Fonseca', 'Lamar', 'Valdés', 'Leyva', 'Duarte', 'Ibáñez', 'Morejón', 'Quesada', 'Rondón', 'Sardiñas', 'Tamayo', 'Urrutia', 'Verdecia', 'Zayas', 'Benítez', 'Carvajal', 'Lorenzo', 'Mesa'] },
  { id: 'kor', n: 'Corea del Sur', co: 'Corea', ab: 'KOR', c: '#2f5fb8', c2: '#ffffff', ini: 'K', f: .26, nombres: ['Kim', 'Lee', 'Park', 'Choi', 'Jung', 'Kang', 'Cho', 'Yoon', 'Jang', 'Lim', 'Han', 'Oh', 'Seo', 'Shin', 'Kwon', 'Hwang', 'Ahn', 'Song', 'Yoo', 'Hong'] },
].map(e => ({ ...e, ap: e.co, art: '', de: 'Selección', pais: 1, est: 'grande' }));
const PARQUE_CLASICO = { id: 'clasico', c: '#10254a', c2: '#ffd23f', m: '#10254a', co: 'Clásico', par: 'Clásico Mundial', ciu: 'Miami', us: true }; // donde se juega
const RD_CLASICO = { ...PAIS[0], de: 'Selección', pais: 1 }; // tu camisa en el torneo
const FIN_CLASICO = { campeon: '¡Campeones del Clásico Mundial!', sub: 'Subcampeones del Clásico', semi: 'Llegaron a la semifinal', grupos: 'Se quedaron en la fase de grupos' };

const Clasico = {
  on: () => !!G?.cm,
  // Temporadas completas en las Grandes Ligas
  mayores: () => G.nGL ?? G.historial.filter(h => h.cat === 6 && !h.parte).length,
  debe() { const n = this.mayores(); return n >= 1 && (G.cmUlt === undefined || n - G.cmUlt >= CLASICO_CADA); },
  // Se convoca antes de que empiece una temporada en las Grandes Ligas, como en marzo
  toca() { return cat() === 6 && G.fase === 'reg' && !G.j && !G.partido && !G.cm && !G.paso && !G.oferta && this.debe(); },
  falta() { const n = this.mayores(); if (!n) return 'El Clásico Mundial llega cuando termines tu primera temporada en las Grandes Ligas.'; if (this.debe()) return 'El próximo Clásico Mundial es antes de tu próxima temporada en las Grandes Ligas.'; const f = G.cmUlt + CLASICO_CADA - n; return `El próximo Clásico Mundial llega en ${temps(f)} de Grandes Ligas.`; },
  empieza() {
    const R = CLAS.map((e, i) => i).sort(() => Math.random() - .5), n = this.mayores();
    G.cm = { fase: 'g', j: 0, ed: G.yo.edad, A: R.slice(0, 3), B: R.slice(3), t: [0, 1, 2, 3].map(() => ({ g: 0, p: 0 })), s: vacio() }; G.cmUlt = n;
  },
  // El juego que toca
  hoy() {
    const c = G.cm, g = c.fase === 'g', i = g ? c.A[c.j] : c.riv, casa = g ? c.j !== 1 : c.fase === 'f';
    return { fase: 'cm', riv: 120 + i, casa, est: 'grande', tarde: g && c.j === 0, inn: 9, f: CLAS[i].f + (g ? 0 : .12), tit: g ? `Clásico Mundial · grupo, juego ${c.j + 1} de 3` : c.fase === 's' ? 'Clásico Mundial · semifinal' : 'Final del Clásico Mundial' };
  },
  gana: (a, b) => Math.random() < .5 + (CLAS[a].f - CLAS[b].f) * .5 ? a : b,
  // Anota el resultado y dice qué pasó
  cierra(gano) {
    const c = G.cm;
    if (c.fase === 'g') {
      c.t[0][gano ? 'g' : 'p']++; c.t[c.j + 1][gano ? 'p' : 'g']++; const [x, y] = [0, 1, 2].filter(k => k !== c.j), w = this.gana(c.A[x], c.A[y]) === c.A[x] ? x : y, l = w === x ? y : x; c.t[w + 1].g++; c.t[l + 1].p++; // los otros dos del grupo juegan el mismo día
      if (++c.j < 3) return { cm: 'sigue' };
      const o = this.orden(), pos = o.findIndex(e => e.i === 0); if (pos > 1) return this.fin('grupos');
      const B = [...c.B].sort((a, b) => CLAS[b].f + Math.random() * .6 - (CLAS[a].f + Math.random() * .6)), otroA = c.A[o[pos ? 0 : 1].i - 1];
      c.fase = 's'; c.riv = B[pos ? 0 : 1]; c.otro = this.gana(otroA, B[pos ? 1 : 0]); return { cm: 'pasa_semi' };
    }
    if (!gano) return this.fin(c.fase === 's' ? 'semi' : 'sub');
    if (c.fase === 's') { c.fase = 'f'; c.riv = c.otro; return { cm: 'pasa_final' }; }
    return this.fin('campeon');
  },
  // La tabla del grupo: en empate, pasas tú y después el más fuerte
  orden() { const c = G.cm; return c.t.map((x, i) => ({ ...x, i })).sort((a, b) => b.g - a.g || (a.i === 0 ? -1 : b.i === 0 ? 1 : CLAS[c.A[b.i - 1]].f - CLAS[c.A[a.i - 1]].f)); },
  fin(como) {
    const c = G.cm, s = c.s, pr = s.vb ? s.h / s.vb : 0, ef = s.lo ? s.lc * 27 / s.lo : 99, q = DIF[c.d ?? Dif.i()].pr;
    const bueno = batea() && s.vb >= 8 && (pr >= .35 + q.avg || s.hr >= 2 || s.ci >= 5) || esP() && s.lo >= 9 && ef <= 2.5 + q.efe && s.lk >= 5;
    const mejor = como === 'campeon' && (batea() && s.vb >= 8 && (pr >= .4 + q.avg || s.hr >= 3 || s.ci >= 7) || esP() && s.lg >= 1 && ef <= 2.5 + q.efe);
    const x = { ed: c.ed, fin: como, s: { ...s }, ...(mejor ? { mvp: true } : {}), ...(bueno ? { te: true } : {}) }; (G.clasicos ||= []).push(x); delete G.cm;
    const pts = (como === 'campeon' ? 10 : 0) + (mejor ? PREMIOS.cm.p : 0) + (bueno ? PREMIOS.te.p : 0); G.yo.pts += pts;
    const mv = [s.vb || !s.lo ? `${avg(s)}, ${s.hr} HR, ${s.ci} CI` : '', s.lo ? `${efe(s)} EFE, ${s.lk} K` : ''].filter(Boolean).join(' · ');
    if (mejor) Entrega.pide('cm', { mio: mv }); const gana = como === 'campeon' ? null : CLAS[c.riv ?? c.B[rnd(c.B.length) | 0]], suyo = gana ? { q: gana.nombres[rnd(20) | 0], e: gana.ab } : { q: APELL[rnd(APELL.length) | 0], e: 'DOM' }; // el MVP sale del equipo que te ganó
    G.gala = { cm: 1, titulo: FIN_CLASICO[como], L: [{ k: 'cm', yo: mejor ? 1 : 0, mv, ...(mejor ? {} : suyo) }, { k: 'te', yo: bueno ? 1 : 0, mv, ...(bueno ? {} : { q: 'Esta vez no entraste' }) }].sort((a, b) => b.yo - a.yo), pts };
    return { cm: como };
  },
  // Lo que paga la selección
  cobra(m, r) {
    const l = m.linea, L = [['Premio de la selección', 5e5]]; if (l.hr) L.push([`${l.hr} ${l.hr === 1 ? 'jonrón' : 'jonrones'}`, l.hr * 25e4]); if (r.cm === 'campeon') L.push(['Premio de campeones', 1e7]); else if (r.cm === 'sub') L.push(['Premio de subcampeones', 4e6]);
    const t = L.reduce((s, x) => s + x[1], 0); Banco.entra(t); return { L, t };
  },
  sanea(n, g) { // lo que viaja en el enlace de la carrera
    const N = (v, a, b) => Math.min(b, Math.max(a, Math.floor(Number(v) || 0))), S = s => Object.fromEntries(Object.keys(vacio()).map(k => [k, N(s?.[k], 0, 99999)]));
    if (n.nGL !== undefined) g.nGL = N(n.nGL, 0, 99); if (n.cmUlt !== undefined) g.cmUlt = N(n.cmUlt, 0, 99);
    if (Array.isArray(n.clasicos)) g.clasicos = n.clasicos.slice(-12).map(x => ({ ed: N(x?.ed, 15, 60), fin: FIN_CLASICO[x?.fin] ? x.fin : 'grupos', s: S(x?.s), ...(x?.mvp ? { mvp: true } : {}), ...(x?.te ? { te: true } : {}) }));
    const c = n.cm, eq = v => N(v, 0, CLAS.length - 1); if (!c || g.cat !== 6 || !['g', 's', 'f'].includes(c.fase)) return; const A = (c.A || []).map(eq), B = (c.B || []).map(eq); if (new Set([...A, ...B]).size !== 7 || A.length !== 3) return;
    g.cm = { fase: c.fase, j: c.fase === 'g' ? N(c.j, 0, 2) : 3, ed: N(c.ed, 15, 60), A, B, t: [0, 1, 2, 3].map(i => ({ g: N(c.t?.[i]?.g, 0, 3), p: N(c.t?.[i]?.p, 0, 3) })), s: S(c.s), ...(c.fase === 'g' ? {} : { riv: eq(c.riv), otro: eq(c.otro) }) };
  },
};

const VistaClasico = {
  convoca() { // la llamada de la selección
    this.tema(RD_CLASICO); hacerYo(G.yo, RD_CLASICO);
    return this.dialogo('El dirigente de la selección', 'Te quiero en el Clásico Mundial. Es antes de que empiece la temporada, y el país entero va a estar pendiente de ti.', 'Tres juegos de grupo. Pasan los dos primeros a la semifinal, y de ahí a la final.', [['Me pongo la de la República', () => { Clasico.empieza(); guardar(); this.tab = 'jugar'; hacerYo(); this.casa(); }], ['Esta vez no', () => { G.cmUlt = Clasico.mayores(); guardar(); this.tema(); hacerYo(); this.casa(); }, 'El próximo es en cuatro temporadas']]);
  },
  tablaClasico() { // en la pestaña Torneo, mientras dura
    const c = G.cm, o = Clasico.orden(), nom = i => i ? CLAS[c.A[i - 1]] : RD_CLASICO;
    return `<h3>Clásico Mundial</h3><ol class="fases tres">${[['g', 'Grupo'], ['s', 'Semifinal'], ['f', 'Final']].map(([k, n], i) => `<li class="${i < 'gsf'.indexOf(c.fase) ? 'ya' : k === c.fase ? 'aqui' : ''}">${n}</li>`).join('')}</ol><table><thead><tr><th>Tu grupo<th>G<th>P</tr></thead><tbody>${o.map((x, i) => { const q = nom(x.i); return `<tr class="${x.i ? '' : 'mio'} ${i === 1 ? 'corte' : ''}"><td><i style="background:${q.c}"></i>${q.n}<td>${x.g}<td>${x.p}`; }).join('')}</tbody></table><p class="nota">${c.fase === 'g' ? 'Los dos primeros van a la semifinal.' : c.fase === 's' ? `Semifinal contra ${CLAS[c.riv].n}. El que gane va a la final.` : `La final es contra ${CLAS[c.riv].n}. Un solo juego.`}</p>${c.s.jj ? `<p class="info">En el Clásico llevas ${[c.s.vb || !c.s.lo ? `${avg(c.s)}, ${c.s.hr} HR y ${c.s.ci} CI` : '', c.s.lo ? `${efe(c.s)} de efectividad y ${c.s.lk} ponches` : ''].filter(Boolean).join('; ')}.</p>` : ''}`;
  },
};
