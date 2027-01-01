// Los premios de la temporada en la pelota dominicana y en las Grandes Ligas: quién se los gana, la carrera contra los demás y tu vitrina.
const PREMIOS = {
  mvp: { n: 'Jugador Más Valioso', p: 6, d: 'Promedio, jonrones e impulsadas. Llegar lejos con tu equipo suma' },
  lanz: { n: 'Pitcher del Año', p: 6, d: 'Ponches, juegos ganados y efectividad' },
  bate: { n: 'Bate de Plata', p: 3, d: 'El mejor bate en tu posición' },
  guante: { n: 'Guante de Oro', p: 0, d: '10 jugadas o más, un error como mucho y varias jugadas grandes' }, // sus puntos los da el torneo, como siempre
  cam: { n: 'Campeón de bateo', p: 3, d: 'El mejor promedio de la liga' },
  hr: { n: 'Rey del jonrón', p: 3, d: 'El que más la sacó' },
  ci: { n: 'Líder en impulsadas', p: 3, d: 'El que más carreras remolcó' },
  br: { n: 'Líder en robos', p: 3, d: 'El que más bases se robó' },
  efe: { n: 'Líder en efectividad', p: 3, d: 'La efectividad más baja' },
  k: { n: 'Líder en ponches', p: 3, d: 'El que más ponchó' },
  gan: { n: 'Líder en ganados', p: 3, d: 'El que más juegos ganó' },
  novato: { n: 'Novato del Año', p: 3, d: 'El mejor en su primera temporada en la liga' },
  sf: { n: 'MVP de la Serie Final', p: 3, d: 'El que decide la serie por el campeonato' },
  cm: { n: 'MVP del Clásico Mundial', p: 8, d: 'El mejor del torneo, con tu país campeón' },
  ae: { n: 'MVP del Juego de las Estrellas', p: 8, d: 'El mejor de los mejores, en un solo juego' },
  der: { n: 'Campeón del derbi', p: 9, d: 'El que más la botó en la noche del derbi' },
  te: { n: 'Todos Estrellas del Clásico', p: 3, d: 'De los mejores del torneo' },
};

/* ---------- Los trofeos, dibujados aquí ---------- */
function trofeo(k) {
  const plata = k === 'bate', a = plata ? '#dfe6f2' : '#ffd23f', b = plata ? '#8e9ab3' : '#b9831a', base = '<path d="M13 40h22l3 6H10z" fill="#3a2a1a"/><path d="M15 36h18v4H15z" fill="' + b + '"/>';
  const bola = (x, y, r) => `<circle cx="${x}" cy="${y}" r="${r}" fill="#f7f4ea"/><path d="M${x - r * .55} ${y - r * .75}q${r * .5} ${r * .75} 0 ${r * 1.5}M${x + r * .55} ${y - r * .75}q${-r * .5} ${r * .75} 0 ${r * 1.5}" fill="none" stroke="#c4141d" stroke-width="1.4"/>`;
  const estrella = (x, y, r, c = a) => `<path d="M${Array.from({ length: 10 }, (_, i) => { const q = i * Math.PI / 5 - Math.PI / 2, m = i % 2 ? r * .45 : r; return `${(x + Math.cos(q) * m).toFixed(1)} ${(y + Math.sin(q) * m).toFixed(1)}`; }).join('L')}z" fill="${c}"/>`;
  const D = {
    ae: estrella(24, 16, 16) + bola(24, 17, 6.5) + `<path d="M22 31h4v5h-4z" fill="${b}"/>`,
    der: `<path d="M36 4c3 0 5 3 4 5L22 29l-4 4-3-3 4-4z" fill="${a}"/>` + bola(13, 12, 7) + estrella(37, 27, 5) + `<path d="M22 31h4v5h-4z" fill="${b}"/>`,
    mvp: estrella(24, 17, 15) + `<path d="M22 30h4v6h-4z" fill="${b}"/>`,
    lanz: bola(24, 16, 11) + `<path d="M22 27h4v9h-4z" fill="${b}"/>` + estrella(8, 14, 5) + estrella(40, 14, 5),
    bate: `<path d="M31 3c4-1 7 2 6 6L22 32l-5 5-4-4 5-5z" fill="${a}"/><path d="M11 31l8 8" stroke="${b}" stroke-width="3.5" stroke-linecap="round"/>`,
    guante: `<path d="M13 36c-5-6-6-13-5-17 1-3 5-2 5 1l1 6V9c0-4 5-4 5 0v11V6c0-4 6-4 6 0v14V8c0-4 5-4 5 0v13l2-7c1-4 7-3 6 1l-4 15c-1 3-3 5-5 6z" fill="${a}"/><circle cx="23" cy="27" r="4.5" fill="${b}"/>`,
    cam: `<path d="M8 12l9 8 7-13 7 13 9-8-4 22H12z" fill="${a}"/><path d="M13 29h22" stroke="${b}" stroke-width="3"/>`,
    hr: bola(31, 15, 10) + `<path d="M4 33l14-10M6 24l12-6M12 37l11-11" stroke="${a}" stroke-width="3.2" stroke-linecap="round"/>`,
    ci: `<path d="M24 5l9 9-9 9-9-9zM12 19l8 8-8 8-8-8zM36 19l8 8-8 8-8-8z" fill="${a}"/>`,
    br: `<path d="M19 6l-6 20 14 3 12 2c4 1 4 7 0 7H12l-4-4 3-28z" fill="${a}"/><path d="M13 31h24" stroke="${b}" stroke-width="3"/>`,
    efe: `<circle cx="24" cy="19" r="15" fill="none" stroke="${a}" stroke-width="4"/>` + bola(24, 19, 8),
    k: `<text x="24" y="33" text-anchor="middle" font-family="'Saira Condensed','Arial Narrow',sans-serif" font-size="38" font-weight="900" font-style="italic" fill="${a}">K</text>`,
    gan: bola(24, 13, 9) + `<path d="M12 27l8 7 16-13" fill="none" stroke="${a}" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/>`,
    novato: `<path d="M9 28c0-12 7-19 16-19s14 8 14 19z" fill="${a}"/><path d="M8 28h34c3 0 3 5 0 5H8z" fill="${b}"/>` + estrella(24, 19, 6, '#fff'),
    sf: `<path d="M13 5h22v9c0 8-5 13-11 13s-11-5-11-13z" fill="${a}"/><path d="M13 9H7c0 7 3 11 8 11M35 9h6c0 7-3 11-8 11" fill="none" stroke="${a}" stroke-width="3"/><path d="M21 26h6v10h-6z" fill="${b}"/>`,
    cm: `<circle cx="24" cy="19" r="15" fill="${a}"/><path d="M9 19h30M24 4c-9 8-9 22 0 30M24 4c9 8 9 22 0 30" fill="none" stroke="${b}" stroke-width="2"/>`,
    te: estrella(24, 14, 11) + estrella(10, 27, 8) + estrella(38, 27, 8),
  };
  return `<svg class="trofeo" viewBox="0 0 48 48" aria-hidden="true">${D[k] || D.mvp}${base}</svg>`;
}

/* ---------- Las marcas y quién se las lleva ---------- */
const Premios = {
  CLAVES: ['mvp', 'lanz', 'bate', 'guante', 'cam', 'hr', 'ci', 'br', 'efe', 'k', 'gan', 'novato', 'sf'], // el orden también decide qué rival sale
  // Los rivales no se guardan: con la misma carrera, liga y temporada salen siempre iguales
  azar(k, c = cat(), t = G.temp) { let h = 7; for (const x of String(G.id || G.yo.nombre)) h = (Math.imul(h, 31) + x.charCodeAt(0)) | 0; return azar(h >>> 0, c, t, k); },
  rival(k, c = cat(), t = G.temp) {
    const i = this.CLAVES.indexOf(k), mio = G.yo.nombre.trim().split(/\s+/).pop().toLowerCase(), otros = LIGAS[c].map((e, j) => j).filter(j => j !== G.eq && (c !== 5 || cat() !== 5 || Ve.mismo(j))), eq_ = LIGAS[c][otros[Math.floor(this.azar(i * 9 + 2, c, t) * otros.length)]], L = c === 6 ? May.nombres(eq_) : c > 5 ? APUS : eq_.ve ? APEVE : APELL; let n = Math.floor(this.azar(i * 9 + 1, c, t) * L.length); if (L[n].toLowerCase() === mio) n = (n + 1) % L.length;
    return { n: L[n], e: eq_.ab };
  },
  // La línea con que el rival termina la temporada regular. j: cuántos juegos van (para la carrera a mitad de temporada)
  linea(k, c = cat(), t = G.temp, j = regs(c)) { return Dif.rival(this.linea_(k, c, t, j), this.larga(c) ? .45 : 1); },
  linea_(k, c, t, j) {
    const i = this.CLAVES.indexOf(k), u = q => this.azar(i * 9 + 3 + q, c, t), gl = c > 5 ? 1 : 0, f = Math.min(1, j / regs(c)), tot = v => Math.round(v * f), tasa = (v, q, a) => v + (u(q) - .5) * a * (1 - f), ent = (v, n) => v + Math.floor(u(n) * 1e3 % 1 * 2);
    if (this.larga(c)) { // los números de una temporada de 162
      const n = (a, b, q = 0) => tot(a + Math.floor(u(q) * b)), av = (a, b) => tasa(a + u(0) * b, 6, .05), ef = (a, b) => Math.max(.5, tasa(a + u(0) * b, 6, .9)), pz = esP() && !batea();
      return { cam: { avg: av(.322, .036) }, hr: { hr: n(43, 17) }, ci: { ci: n(114, 32) }, br: { br: n(40, 30) }, efe: { efe: ef(2.05, .8) }, k: { k: n(222, 72) }, gan: { gan: n(16, 7) }, mvp: { avg: av(.303, .036), hr: n(36, 17, 1), ci: n(102, 32, 2), br: n(6, 28, 3) }, bate: { avg: av(.29, .042), hr: n(26, 15, 1), ci: n(88, 28, 2) }, novato: pz ? { efe: ef(2.9, .8), k: n(150, 50, 1), gan: n(10, 5, 2) } : { avg: av(.268, .036), hr: n(18, 14, 1), ci: n(68, 26, 2) }, lanz: { efe: ef(2.2, .7), k: n(215, 60, 1), gan: n(15, 6, 2) } }[k];
    }
    if (k === 'cam') return { avg: tasa(.355 - gl * .01 + u(0) * .06, 6, .14) };
    if (k === 'hr') return { hr: tot(3 + gl + Math.floor(u(0) * 3)) };
    if (k === 'ci') return { ci: tot(9 + gl + Math.floor(u(0) * 5)) };
    if (k === 'br') return { br: tot(2 + Math.floor(u(0) * 4)) };
    if (k === 'efe') return { efe: Math.max(0, tasa(1.4 + gl * .2 + u(0) * 1, 6, 2.4)) };
    if (k === 'k') return { k: tot(18 + gl * 2 + Math.floor(u(0) * 11)) };
    if (k === 'gan') return { gan: tot(3 + Math.floor(u(0) * 3)) };
    if (k === 'mvp') return { avg: tasa(.345 + u(0) * .04, 6, .14), hr: tot(3 + Math.floor(u(1) * 3)), ci: tot(9 + Math.floor(u(2) * 4)), br: tot(ent(1, 5)) };
    if (k === 'bate') return { avg: tasa(.33 + u(0) * .05, 6, .14), hr: tot(2 + Math.floor(u(1) * 3)), ci: tot(7 + Math.floor(u(2) * 5)) };
    if (k === 'novato') return esP() && !batea() ? { efe: tasa(2.4 + u(0) * .8, 6, 2.4), k: tot(14 + Math.floor(u(1) * 6)), gan: tot(2) } : { avg: tasa(.29 + u(0) * .05, 6, .14), hr: tot(1 + Math.floor(u(1) * 3)), ci: tot(6 + Math.floor(u(2) * 4)) };
    return { efe: Math.max(0, tasa(1.6 + u(0) * .8, 6, 2.4)), k: tot(20 + Math.floor(u(1) * 9)), gan: tot(3 + Math.floor(u(2) * 2)) }; // lanz
  },
  // Cuánto pesa una línea, para comparar temporadas completas
  peso: l => l.avg * 100 + (l.hr || 0) * 5 + (l.ci || 0) * 1.5 + (l.br || 0),
  pesoL: l => (l.k || 0) + (l.gan || 0) * 6 + Math.max(0, 4 - l.efe) * 8,
  // Tu temporada regular. Si la carrera venía de antes y ya iba en la postemporada, se lleva a la misma cantidad de juegos
  mios(c = cat()) {
    let s = G.sreg; if (!s) { const f = Math.min(1, regs(c) / Math.max(1, G.stats.jj || 0)); s = f < 1 ? Object.fromEntries(Object.entries(G.stats).map(([k, v]) => [k, Math.round(v * f)])) : G.stats; }
    return { s, avg: s.vb ? s.h / s.vb : 0, hr: s.hr || 0, ci: s.ci || 0, br: s.br || 0, k: s.lk || 0, gan: s.lg || 0, efe: s.lo ? s.lc * 27 / s.lo : 99 };
  },
  larga: c => c === 6 && regs(6) > 40,
  turnos: c => Premios.larga(c) ? 450 : Math.ceil(regs(c) * 2.5), outs: c => Premios.larga(c) ? 435 : regs(c) * 4.5, // lo mínimo para el promedio y para la efectividad
  novato: c => !G.historial.some(h => (h.cat ?? 5) === c && !h.parte),
  guanteDe: s => Premios.larga(cat()) ? (s.dj || 0) >= 180 && (s.de || 0) <= 13 && (s.dg || 0) >= s.dj * (jardin() ? .29 : .22) : (s.dj || 0) >= 10 && (s.de || 0) <= 1 && (s.dg || 0) >= s.dj * (jardin() ? .36 : .24),
  // Los premios que te tocan a ti según cómo juegas
  miLista(c = cat()) {
    const b = batea(), p = esP(); return this.CLAVES.filter(k => k === 'sf' ? false : k === 'novato' ? this.novato(c) : k === 'guante' ? Defensa.i() > 0 : ['lanz', 'efe', 'k', 'gan'].includes(k) ? p : k === 'mvp' ? true : b);
  },
  txt(k, l) { const p = v => v.toFixed(3).replace(/^0/, ''), L = x => `${p(x.avg)}, ${x.hr} HR, ${x.ci} CI`, P = x => `${x.efe >= 99 ? '—' : x.efe.toFixed(2)} EFE, ${x.k} K, ${x.gan} G`; return k === 'cam' ? p(l.avg) : k === 'hr' ? `${l.hr} HR` : k === 'ci' ? `${l.ci} CI` : k === 'br' ? `${l.br} BR` : k === 'efe' ? (l.efe >= 99 ? '—' : `${l.efe.toFixed(2)} EFE`) : k === 'k' ? `${l.k} K` : k === 'gan' ? `${l.gan} G` : k === 'lanz' || l.avg === undefined ? P(l) : L(l); },
  como: k => !batea() && (k === 'mvp' || k === 'novato') ? 'lanz' : k, // tu línea de pitcher, si no bateas
  // ¿Te lo estás ganando? extra: lo que suma haber llegado lejos (solo para el MVP)
  gana(k, me, c, t = G.temp, j = regs(c), extra = 0) {
    const l = this.linea(k, c, t, j), s = me.s, f = Math.min(1, j / regs(c)), vb = s.vb >= this.turnos(c) * f, ip = (s.lo || 0) >= this.outs(c) * f && !!s.lo;
    if (k === 'cam') return vb && me.avg >= l.avg;
    if (['hr', 'ci', 'br', 'k', 'gan'].includes(k)) return me[k] > 0 && me[k] >= l[k];
    if (k === 'efe') return ip && me.efe <= l.efe;
    if (k === 'guante') return this.guanteDe(s);
    if (k === 'bate') return vb && this.peso(me) >= this.peso(l);
    if (k === 'lanz') return ip && this.pesoL(me) >= this.pesoL(l);
    if (k === 'mvp') return batea() && vb && me.avg >= (this.larga(c) ? .285 + DIF[Dif.temp()].pr.avg * .45 : .3 + DIF[Dif.temp()].pr.avg) && this.peso(me) + extra >= this.peso(l) || esP() && ip && this.pesoL(me) + extra >= this.pesoL(this.linea('lanz', c, t, j)) + (this.larga(c) ? 40 : 14);
    if (k === 'novato') return l.avg === undefined ? ip && this.pesoL(me) >= this.pesoL(l) : vb && this.peso(me) >= this.peso(l);
    return false;
  },
  // El MVP de la Serie Final: lo que hiciste solo en esos juegos
  serie() {
    const a = G.sfin; if (!a) return 0; const d = k => (G.stats[k] || 0) - (a[k] || 0), vb = d('vb'), q = DIF[Dif.temp()].pr;
    return batea() && (vb && d('h') / vb >= .333 + q.avg && (d('hr') >= 1 || d('ci') >= 3) || d('hr') >= 2 || d('ci') >= 5) || esP() && (d('lg') >= 1 && d('lo') > 0 && d('lc') * 27 / d('lo') <= 3 + q.efe || d('lk') >= Math.round(8 * q.l)) ? 1 : -1;
  },
  enSerie() { const a = G.sfin; if (!a) return ''; const d = k => (G.stats[k] || 0) - (a[k] || 0), p = batea() ? `${d('h')} de ${d('vb')}, ${d('hr')} HR, ${d('ci')} CI` : '', q = esP() && d('lo') ? `${entradas({ lo: d('lo') })} entradas, ${d('lk')} K` : ''; return [p, q].filter(Boolean).join(' · ') + ' en la serie'; },
  // Se cierra la temporada (r: cómo terminó el torneo). Devuelve lo que ganaste y deja la gala lista
  temporada(c, r) {
    const me = this.mios(c), t = G.temp, L = [], won = {}, extra = (r.campeon ? 8 : r.fuera === 'reg' ? 0 : 4) * (this.larga(c) ? 6 : 1);
    for (const k of this.miLista(c)) {
      const si = this.gana(k, me, c, t, regs(c), k === 'mvp' ? extra : 0); if (si) won[k] = 1;
      const rv = this.rival(k, c, t), lk = k === 'mvp' && !batea() ? 'lanz' : k, n = (v, a, b) => `${v || 0} ${v === 1 ? a : b}`;
      L.push({ k, yo: si ? 1 : 0, q: rv.n, e: rv.e, ...(k === 'guante' ? {} : { rv: this.txt(lk, this.linea(lk, c, t)) }), mv: k === 'guante' ? `${n(me.s.dj, 'jugada', 'jugadas')}, ${n(me.s.de, 'error', 'errores')}, ${n(me.s.dg, 'grande', 'grandes')}` : this.txt(this.como(k), me) });
    }
    if (G.sf) { const si = G.sf > 0; if (si) won.sf = 1; L.push({ k: 'sf', yo: si ? 1 : 0, ...(si ? { mv: this.enSerie() } : { q: 'Un compañero' }) }); }
    const pr = Object.keys(won), pts = pr.reduce((s, k) => s + PREMIOS[k].p, 0); G.yo.pts += pts;
    G.gala = { c, temp: t, ed: G.yo.edad, L: L.sort((a, b) => b.yo - a.yo), pts: pts + (won.guante ? 6 : 0) };
    return { won, pr };
  },
  // Los premios que guardas, de todas las temporadas y del Clásico
  vitrina() {
    const V = {}; const suma = (k, c, ve) => { const x = V[k] ||= { n: 0, gl: 0, ld: 0, vz: 0 }; x.n++; if (c > 5) x.gl++; else if (c === 5) x[ve ? 'vz' : 'ld']++; };
    for (const h of G.historial) { const c = h.cat ?? 5; if (c < 5 || h.parte) continue; for (const k of h.pr || [h.mvp && 'mvp', h.oro && 'guante', h.cy && 'lanz'].filter(Boolean)) suma(k, c, h.eqn === undefined && h.eq > 5); }
    for (const x of G.aes || []) { if (x.mvp) suma('ae', x.cat, x.ve); if (x.der === 'gano') suma('der', x.cat, x.ve); }
    for (const x of G.clasicos || []) { if (x.mvp) suma('cm'); if (x.te) suma('te'); } // los del Clásico no son de ninguna de las dos ligas
    return V;
  },
  sanea(n, g) { // lo que viaja en el enlace de la carrera
    const N = (v, a, b) => Math.min(b, Math.max(a, Math.floor(Number(v) || 0))), S = s => Object.fromEntries(Object.keys(vacio()).map(k => [k, N(s?.[k], 0, 99999)])); if (n.sreg) g.sreg = S(n.sreg); if (n.sfin) g.sfin = S(n.sfin); if (n.sf === 1 || n.sf === -1) g.sf = n.sf;
  },
};

/* ---------- Las pantallas ---------- */
const VistaPremios = {
  gala() { // la noche de los premios: lo que ganaste primero
    const x = G.gala; this.vista = 'gala'; if (modo !== 'menu') salirAlMenu(); this.tab = 'jugar'; const cm = !!x.cm, mios = x.L.filter(p => p.yo).length, e = cm ? RD_CLASICO : miEq(); this.tema(e); hacerYo(G.yo, e);
    const quien = p => p.yo ? '<b class="tu">¡Para ti!</b>' : `<b>${esc(p.q || 'Otro pelotero')}${p.e ? ` · ${p.e}` : ''}</b>`;
    this.panel(`<h2>${cm ? 'Los premios del Clásico' : 'La noche de los premios'}</h2><p class="info">${cm ? x.titulo : `${CATS[x.c].l} · temporada ${x.temp}`} · ${mios ? `te llevas <b>${mios}</b> ${mios === 1 ? 'premio' : 'premios'}` : 'esta vez no te tocó'}${x.pts ? ` y <b>+${x.pts}</b> puntos` : ''}</p><ul class="premios">${x.L.map(p => `<li class="${p.yo ? 'mio' : ''}">${trofeo(p.k)}<div><span>${PREMIOS[p.k].n}</span>${quien(p)}<small>${p.yo ? p.mv || '' : [p.rv, p.mv ? `tú: ${p.mv}` : ''].filter(Boolean).join(' · ')}</small></div></li>`).join('')}</ul><button class="gran" id="ok">${mios ? 'Guardar en mi vitrina' : 'Seguir'}</button>`, 'abajo'); camMenu(false);
    if (mios) { yo.anim(cm ? 'baila' : 'celebra', { mezcla: .2 }); Fx.papelitos(true, V(0, 0, -5), e.c, '#ffd23f'); Son.grito(.9); setTimeout(() => Fx.limpia(), 9000); }
    $('#ok').onclick = () => { Son.clic(); delete G.gala; guardar(); Fx.limpia(); this.tema(); hacerYo(); this.casa(); };
  },
  carreraPremios() { // en la pestaña Torneo: quién va adelante y cómo vas tú
    const c = cat(); if (c < 5) return ''; const listo = !!G.sreg, j = listo ? regs(c) : G.fase === 'reg' ? G.j : regs(c), me = Premios.mios(c), L = Premios.miLista(c);
    const filas = L.filter(k => k !== 'mvp').map(k => { const lk = k === 'mvp' && !batea() ? 'lanz' : k, va = j > 0 && Premios.gana(k, me, c, G.temp, j, 0), rv = k === 'guante' || !j ? null : Premios.rival(k, c); return `<li class="${va ? 'mio' : ''}">${trofeo(k)}<div><span>${PREMIOS[k].n}</span>${k === 'guante' ? `<small>${Premios.larga(c) ? 'Muchas jugadas, pocos errores y varias jugadas grandes' : PREMIOS[k].d}. Llevas ${G.stats.dj || 0} jugadas, ${G.stats.de || 0} errores y ${G.stats.dg || 0} grandes</small>` : rv ? `<b>${va ? '¡Vas adelante!' : `${esc(rv.n)} · ${rv.e} ${Premios.txt(lk, Premios.linea(lk, c, G.temp, j))}`}</b><small>Tú: ${Premios.txt(Premios.como(k), me)}</small>` : `<small>${PREMIOS[k].d}</small>`}</div></li>`; }).join('');
    return `<h3>La carrera por los premios</h3><p class="nota">Se deciden con la temporada regular y se entregan cuando se acaba el torneo.${batea() ? ` Para el promedio y el Bate de Plata necesitas ${Premios.turnos(c)} turnos.` : ''}${esP() ? ` Para efectividad necesitas ${Math.round(Premios.outs(c) / 3)} entradas.` : ''}</p><ul class="premios chica">${filas}</ul>`;
  },
  misPremios() { // la vitrina, en la pestaña Pelotero
    const V_ = Premios.vitrina(), ks = Object.keys(PREMIOS).filter(k => V_[k]); if (!ks.length) return cat() >= 5 || G.top >= 5 ? '<h3>Tu vitrina</h3><p class="nota">Todavía está vacía. Los premios de la LIDOM, de Venezuela y de las Grandes Ligas se guardan aquí.</p>' : '';
    return `<h3>Tu vitrina</h3><div class="vitrina">${ks.map(k => `<div>${trofeo(k)}<b>×${V_[k].n}</b><span>${PREMIOS[k].n}</span><small>${[V_[k].gl ? `${V_[k].gl} en GL` : '', V_[k].ld ? `${V_[k].ld} en LIDOM` : '', V_[k].vz ? `${V_[k].vz} en Venezuela` : ''].filter(Boolean).join(' · ')}</small></div>`).join('')}</div>`;
  },
};
