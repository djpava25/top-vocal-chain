// Dinero: contratos, agencia libre, compras y la firma ante la prensa.
const pesos = n => 'RD$' + Math.round(n || 0).toLocaleString('en-US'), millon = n => n < 1e6 ? pesos(n) : `RD$${+(n / 1e6).toFixed(n < 1e7 ? 2 : 1)} ${n < 1.005e6 ? 'millón' : 'millones'}`, enM = n => n < 1e6 ? pesos(n) : `RD$${+(n / 1e6).toFixed(n < 1e7 ? 2 : 1)} M`;
const redondo = (n, p = n > 8e6 ? 1e5 : n > 1e6 ? 5e4 : 1e4) => Math.max(p, Math.round(n / p) * p), temps = n => `${n} ${n === 1 ? 'temporada' : 'temporadas'}`;
const PLAZO = { 1: [1.06, .6], 2: [1, 1], 3: [.95, 1.7] }; // con más temporadas firmadas cobras menos cada año, pero el bono es mayor
// Lo de batear se gasta y se compra otra vez cada temporada; lo demás es para siempre
const TIENDA = [
  { k: 'bate', n: 'Bate de arce a tu medida', d: '+2 de Poder', p: 1.2e5, at: 'pod' }, { k: 'guan', n: 'Guantillas de profesional', d: '+2 de Contacto', p: 1.1e5, at: 'con' }, { k: 'spik', n: 'Spikes de competencia', d: '+2 de Velocidad', p: 1e5, at: 'vel' }, { k: 'vide', n: 'Videos de los lanzadores', d: '+2 de Ojo', p: 1.1e5, at: 'ojo' },
  { k: 'entr', n: 'Entrenador personal', d: '+1 punto en cada juego', p: 9e5, pts: 1 }, { k: 'jaul', n: 'Jaula de bateo en tu patio', d: '+1 punto en cada juego', p: 2.5e6, pts: 1 }, { k: 'fisi', n: 'Fisioterapeuta de planta', d: '+1 punto en cada juego', p: 6e6, pts: 1 },
  { k: 'casa', n: 'La casa de mamá', d: 'Lo primero es lo primero', p: 4e6, v: 1 }, { k: 'jeep', n: 'Una jeepeta nueva', d: 'Para llegar al play con estilo', p: 6.5e6, v: 1 }, { k: 'play', n: 'Arreglar el play del barrio', d: 'El derbi te da el doble de puntos', p: 1e7, v: 1 }, { k: 'acad', n: 'Tu academia de pelota', d: '+10 puntos al empezar cada temporada', p: 2.5e7, v: 1 }, { k: 'escu', n: 'Una escuela en tu barrio', d: 'Con comedor y biblioteca', p: 6e7, v: 1 }, { k: 'esta', n: 'Un estadio para tu barrio', d: 'Con luces, gradas y tu número en la pared', p: 1.5e8, v: 1 }, { k: 'liga', n: 'Una liga infantil en todo el país', d: 'Las 31 provincias y la capital, todos con uniforme', p: 3e8, v: 1 },
];
// Las caras de antes eran cuatro, con el tono de piel aparte; ahora cada una trae la suya
const caraNueva = y => { if (!y || y.cv === 2) return y; const { piel, ...z } = y; return { ...z, cara: [[3, 8], [1, 8], [0, 0], [2, 2], [7, 7]][piel ?? 1]?.[(y.cara || 0) % 2] ?? 1, barba: y.barba ? 1 : 0, medias: 1, cv: 2 }; };
const Banco = {
  /* ---------- Cuánto vales y qué te ofrecen ---------- */
  valor(y = G.yo, s = null, x = {}) { const n = nivelAt(y.at), pr = s?.vb > 7 ? s.h / s.vb : .27, f = clamp(1 + (pr - .27) * 2.2 + ((s?.hr ?? 3) - 3) * .035 + (x.mvp ? .35 : 0) + (x.campeon ? .15 : 0), .72, 2.3); return redondo(4.2e5 * Math.pow(1.075, n - 35) * f); },
  ultimo: () => G.historial[G.historial.length - 1] || null,
  numeros(o, a = o.a) { const [k, b] = PLAZO[a], sal = redondo(o.s * k), bono = redondo(o.s * o.b * b); return { sal, bono, jr: redondo(o.s * o.j, 5e3), tot: sal * a + bono }; },
  oferta(e, v, k) { return { e, s: redondo(v * k), s0: redondo(v * k), t: +rnd(1.07, 1.34).toFixed(3), p: 3, a: 2, b: +rnd(.07, .2).toFixed(3), j: +rnd(.005, .017).toFixed(4), u: 0, f: 0, d: rnd(FRASEG.length) | 0 }; },
  abre() { const h = this.ultimo(), v = this.valor(G.yo, h?.s || (G.stats.vb > 7 ? G.stats : null), h || {}), L = [0, 1, 2, 3, 4, 5].filter(i => i !== G.eq).sort(() => Math.random() - .5).slice(0, 3), ks = [rnd(1.06, 1.24), rnd(.9, 1.08), rnd(.8, .98)]; G.vale = v; G.oferta = [this.oferta(G.eq, v, rnd(.93, 1.1)), ...L.map((e, i) => this.oferta(e, v, ks[i]))]; },
  pide(o) { // pedir más: 'sube', 'ultima' (no hay más) o 'fuera' (se paran de la mesa)
    if (o.u || o.f) return 'ultima'; const n = redondo(o.s * rnd(1.05, 1.12)); o.p--; if (n <= o.s0 * o.t) { o.s = n; if (o.p < 1) o.u = 1; return 'sube'; } if (o.e === G.eq || o.p > 0 && Math.random() < .55 || G.oferta.filter(x => !x.f).length < 3) { o.u = 1; return 'ultima'; } o.f = 1; return 'fuera';
  },
  puja(o) { const L = G.oferta.filter(x => x !== o && !x.f && x.s * 1.07 <= x.s0 * x.t); if (!L.length || Math.random() > .4) return null; const x = L[rnd(L.length) | 0]; x.s = redondo(x.s * rnd(1.04, 1.07)); return x; }, // otro equipo se entera y mejora la suya
  firma(o) { const n = this.numeros(o), otro = o.e !== G.eq, nuevo = !G.con; G.con = { s: n.sal, jr: n.jr, a: o.a, q: o.a }; this.entra(n.bono); if (otro) { G.eq = o.e; G.partido = null; Object.assign(G, T.nueva(o.e, G.nv)); } delete G.oferta; guardar(); return { ...n, a: o.a, otro, nuevo }; },
  novato(eq, bono) { G.con = { s: this.valor(), jr: 1e4, a: 1, q: 1 }; G.din = 0; G.gan = 0; G.comp = {}; this.entra(bono); void eq; },
  entra(n) { G.din = Math.round((G.din || 0) + n); G.gan = Math.round((G.gan || 0) + n); },
  /* ---------- La paga de cada juego ---------- */
  cobra(m, r, c) {
    const L = [], l = m.linea, reg = m.fase === 'reg'; let t = 0; const mete = (n, v) => { v = Math.round(v / 1000) * 1000; if (v > 0) { L.push([n, v]); t += v; } };
    mete(reg ? 'Tu sueldo por este juego' : 'Tu paga de postemporada', c.s / REG * (reg ? 1 : .6)); if (l.hr) mete(`${l.hr} ${l.hr === 1 ? 'jonrón' : 'jonrones'}`, l.hr * c.jr); if (l.h > 2 || l.hr > 1) mete('Jugador del partido', c.s * .03);
    if (r?.paso === 'rr') mete('Bono por clasificar', c.s * .06); if (r?.paso === 'final') mete('Bono por llegar a la final', c.s * .1); if (r?.paso === 'campeon') mete('Bono de campeón', c.s * .25); if (r?.caribe === 'gano') mete('Premio de la Serie del Caribe', c.s * .3); this.entra(t); return { L, t };
  },
  cierre() { if (!G.con) return; G.con.q--; if (G.comp?.acad) G.yo.pts += 10; if (G.con.q < 1) this.abre(); }, // termina la temporada: se gasta un año del contrato
  /* ---------- Compras ---------- */
  precio: x => x.at ? redondo(x.p * [1, 2, 4, 8, 15, 25][G.nv], 1e4) : x.p, tiene: x => x.at ? G.comp?.[x.k] === G.temp : !!G.comp?.[x.k], extra: () => TIENDA.reduce((s, x) => s + (x.pts && G.comp?.[x.k] ? 1 : 0), 0),
  compra(x) { const p = this.precio(x); if (this.tiene(x) || (G.din || 0) < p) return false; G.din -= p; (G.comp ||= {})[x.k] = x.at ? G.temp : 1; if (x.at) G.yo.at[x.at] = Math.min(99, G.yo.at[x.at] + 2); guardar(); return true; },
  /* ---------- Carreras de antes del dinero y de las caras nuevas ---------- */
  alDia(g) {
    if (!g || g.v !== 2) return g; g.yo = caraNueva(g.yo);
    if (!g.con) { const G_ = G; G = g; g.con = { s: this.valor(), jr: 1e4, a: 1, q: 1 }; g.din = 0; g.gan = 0; g.comp = {}; this.entra(redondo(g.con.s * Math.min(12, g.carrera.jj) / REG)); this.abre(); g.estreno = 1; G = G_; } return g;
  },
  sanea(n, g) { // rearma el dinero de una carrera que llega por un enlace
    const N = (v, a, b) => Math.min(b, Math.max(a, Math.floor(Number(v) || 0))), M = 2e10, c = n.con; if (!c) return; g.con = { s: N(c.s, 1e4, 3e8), jr: N(c.jr, 0, 1e7), a: N(c.a, 1, 3), q: N(c.q, 1, 3) }; g.din = N(n.din, 0, M); g.gan = Math.max(g.din, N(n.gan, 0, M)); g.comp = {}; for (const x of TIENDA) if (n.comp?.[x.k]) g.comp[x.k] = N(n.comp[x.k], 1, 99);
    if (Array.isArray(n.oferta) && n.oferta.length && typeof n.oferta[0] === 'object') { const v = new Set(); g.vale = N(n.vale, 1e4, 3e8); g.oferta = n.oferta.slice(0, 4).map(o => ({ e: N(o?.e, 0, 5), s: N(o?.s, 1e4, 3e8), s0: N(o?.s0, 1e4, 3e8), t: clamp(Number(o?.t) || 1.1, 1, 1.5), p: N(o?.p, 0, 3), a: N(o?.a, 1, 3), b: clamp(Number(o?.b) || .1, .02, .4), j: clamp(Number(o?.j) || .01, 0, .04), u: o?.u ? 1 : 0, f: o?.f ? 1 : 0, d: N(o?.d, 0, FRASEG.length - 1) })).filter(o => !v.has(o.e) && v.add(o.e)); if (!g.oferta.some(o => o.e === g.eq && !o.f)) delete g.oferta; }
  },
};
const FRASEG = ['Te queremos de tercer bate, en el medio de la alineación.', 'Venimos a ganar este año, y nos hace falta un bate como el tuyo.', 'La fanaticada te está pidiendo. Vamos a hacerlo.', 'Contigo nos vemos en la Serie Final.', 'Te hemos seguido toda la temporada. Este es tu sitio.'];
const DUEÑO = { inicio: 'Aquí está tu gente. Queremos que te quedes.', sube: ['Está bien. Subimos hasta ahí.', 'Lo consultamos, y sí: mejoramos la oferta.', 'Tú lo vales. Aquí tienes más.'], ultima: ['Hasta ahí llegamos. Esa es la última oferta.', 'No podemos subir más. Piénsalo.'], fuera: 'Se pararon de la mesa y retiraron la oferta.' };

/* ---------- Pantallas ---------- */
const VistaBanco = {
  agencia(aviso_ = '') { // las ofertas sobre la mesa
    this.vista = 'agencia'; if (modo !== 'menu') salirAlMenu(); const nueva = !this.oido; if (nueva) { this.oido = 1; Son.habla('agencia'); } this.tema(); const L = G.oferta, mudo = G.fase !== 'reg' || G.j > 0;
    this.panel(`<div class="tit"><h2>Agencia libre</h2><span>${enM(G.din || 0)}</span></div><p class="info">${G.estreno ? 'Ahora se juega por dinero, y hay que firmar contrato.' : 'Se venció tu contrato.'} Tu bate vale cerca de <b>${millon(G.vale)}</b> por temporada.</p><div class="ofertas">${L.map((o, i) => { const e = EQ[o.e], n = Banco.numeros(o); return `<button data-o="${i}" style="${colEq(e)}" ${o.f ? 'disabled' : ''}><b>${e.ap}</b><span>${o.f ? 'Retiraron la oferta' : o.e === G.eq ? 'Tu equipo' : e.de}</span><strong>${o.f ? '' : enM(n.sal)}</strong><small>${o.f ? '' : `al año · bono ${enM(n.bono)}`}</small></button>`; }).join('')}</div><p class="nota" role="status">${aviso_ || (mudo ? 'Toca una oferta para negociar. Si cambias de equipo, tu temporada empieza de cero.' : 'Toca una oferta para negociar.')}</p>`, 'abajo'); camMenu(false);
    $$('[data-o]').forEach(x => x.onclick = () => { Son.abrir(); Son.clic(); this.mesa(L[+x.dataset.o]); });
  },
  mesa(o, dicho = '') { // cara a cara con un equipo
    this.vista = 'mesaC'; const e = EQ[o.e], n = Banco.numeros(o), mio = o.e === G.eq, cambia = this.mesaDe !== o.e; if (cambia) { this.mesaDe = o.e; this.tema(e); hacerYo(G.yo, e); yo.anim('celebra', { mezcla: .2 }); }
    this.panel(`<div class="tit"><h2>${e.n}</h2><span>${mio ? 'Tu equipo' : PARQUES[e.est].c}</span></div><blockquote role="status">${dicho || (mio ? DUEÑO.inicio : FRASEG[o.d])}</blockquote><div class="anos" role="group" aria-label="Duración del contrato">${[1, 2, 3].map(a => `<button class="chip" data-an="${a}" aria-pressed="${a === o.a}">${temps(a)}</button>`).join('')}</div><p class="monto"><b>${millon(n.sal)}</b><span>por temporada</span></p><dl><div><dt>Bono al firmar</dt><dd>${pesos(n.bono)}</dd></div><div><dt>Por cada jonrón</dt><dd>${pesos(n.jr)}</dd></div><div><dt>Total asegurado</dt><dd>${pesos(n.tot)}</dd></div></dl><button class="gran" id="firma">Firmar por ${temps(o.a)}</button><div class="dos"><button class="seg" id="mas" ${o.u ? 'disabled' : ''}>${o.u ? 'Última oferta' : 'Pedir más'}<small class="pac" aria-label="Paciencia: ${o.p} de 3">${'<i class="on"></i>'.repeat(o.p)}${'<i></i>'.repeat(3 - o.p)}</small></button><button class="seg" id="otras">Otras ofertas</button></div>`, 'abajo'); camMenu(false);
    $$('[data-an]').forEach(x => x.onclick = () => { o.a = +x.dataset.an; Son.clic(); this.mesa(o, dicho); }); $('#otras').onclick = () => { Son.clic(); this.mesaDe = null; hacerYo(); this.agencia(); };
    $('#mas').onclick = () => { const r = Banco.pide(o), x = Banco.puja(o); guardar(); if (r === 'fuera') { Son.uy(); Son.habla('nofirma'); this.mesaDe = null; hacerYo(); return this.agencia(`${EQ[o.e].art[0].toUpperCase() + EQ[o.e].art.slice(1)} ${EQ[o.e].ap} ${DUEÑO.fuera[0].toLowerCase() + DUEÑO.fuera.slice(1)}`); } if (r === 'sube') { Son.toca('aplauso', .5, { bus: 'gente' }); if (o.p === 2 || rnd() < .35) Son.habla('subeoferta'); } else Son.clic(); this.mesa(o, DUEÑO[r][rnd(DUEÑO[r].length) | 0] + (x ? ` Ojo: ${EQ[x.e].art} ${EQ[x.e].ap} subieron la suya.` : '')); };
    $('#firma').onclick = async () => { Son.clic(); this.panel(''); const viejo = G.eq, f = Banco.firma(o); delete G.estreno; guardar(); this.oido = 0; this.mesaDe = null; this.tab = 'jugar'; this.tema(); await estadioCasa(); hacerYo(); await Tele.firma(EQ[G.eq], f, viejo === G.eq); this.casa(); };
  },
  dinero() { // la pestaña de la cuenta y las compras
    const c = G.con, e = EQ[G.eq], fila = x => { const p = Banco.precio(x), ya = Banco.tiene(x); return `<div class="compra ${ya ? 'ya' : ''}"><div><b>${x.n}</b><span>${x.d}</span></div><button data-k="${x.k}" ${ya || G.din < p ? 'disabled' : ''}>${ya ? x.at ? 'Comprado' : 'Es tuyo' : enM(p)}</button></div>`; };
    return `<div class="cuenta-b"><span>En el banco</span><b>${pesos(G.din)}</b></div><div class="contrato" style="${colEq(e)}"><b>${e.n}</b><span>${millon(c.s)} por temporada</span><small>${c.q === 1 ? 'Es la última temporada de tu contrato' : `Te quedan ${temps(c.q)}`} · ${pesos(c.jr)} por jonrón</small></div><h3>Para batear mejor esta temporada</h3>${TIENDA.filter(x => x.at).map(fila).join('')}<h3>Tu gente de trabajo</h3>${TIENDA.filter(x => x.pts).map(fila).join('')}<h3>Para los tuyos</h3>${TIENDA.filter(x => x.v).map(fila).join('')}<p class="nota">Has ganado ${pesos(G.gan)} en tu carrera.</p>`;
  },
  atarDinero() { $$('[data-k]').forEach(x => x.onclick = () => { const q = TIENDA.find(z => z.k === x.dataset.k); if (!Banco.compra(q)) return; Son.toca('aplauso', .6, { bus: 'gente' }); const s = $('#panel').scrollTop; this.casa(); $('#panel').scrollTop = s; yo.anim('celebra', { mezcla: .2 }); }); },
};
