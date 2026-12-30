// Pedir un cambio en las Grandes Ligas. El dueño del equipo lo hace si le conviene; si no, te dice que no. Y si insistes, te manda para el peor equipo que haya.
const PUESTO = { P: 'un abridor', '1B': 'una primera base', '2B': 'una segunda base', '3B': 'una tercera base', SS: 'un campo corto', LF: 'un jardinero', CF: 'un jardinero', RF: 'un jardinero', BD: 'un bateador designado' };
const Cambio = {
  los: (e, M) => { const a = e.art || 'los'; return M ? a[0].toUpperCase() + a.slice(1) : a; }, a: e => `${e.art === 'las' ? 'a las' : 'a los'} ${e.n}`,
  st() { return G.cmb?.t === G.temp ? G.cmb : (G.cmb = { t: G.temp }); }, // lo que ha pasado esta temporada
  cerrado() { // por qué ahora mismo no se puede
    if (!May.va()) return 'Los cambios son cosa de las Grandes Ligas.'; if (G.fase !== 'reg') return 'En octubre no hay cambios. El mercado abre cuando termine la temporada.'; if (G.j >= May.LIM) return `El mercado cerró en el juego ${May.LIM}. Abre otra vez cuando termine la temporada.`;
    if (G.partido) return 'Termina primero el partido que tienes a medias.'; return G.cm || G.ae ? 'Cuando vuelvas con tu equipo.' : '';
  },
  valgo: () => clamp(Math.round(50 + (nivelY(G.yo) - (62 + (G.ngl || 0) * 3)) * 1.2 + ((G.med ?? 45) - 50) * .5), 2, 98), // cuánto vales para tu club, de 0 a 100
  pct(i) { const t = G.tabla[i], n = t.g + t.p; return n < 15 ? .5 + (t.f - .28) * .3 : t.g / n; },
  // Lo que piensa el dueño antes de contestar: qué lo empuja a decir que sí y qué lo frena
  mira(e) {
    const me = miEq(), el = LIGAS[6][e], v = this.valgo(), q = G.con?.q || 1, a = this.pct(G.eq), b = this.pct(e), L = [], h = this.st().hecho; let s = 52; const m = (n, k, x) => { s += n; L.push({ n, k, x }); };
    if (h !== undefined && G.j - h < 40) m(-45, 'nuevo', 'Acabas de llegar'); if (q === 1) m(16, 'vence', 'Es el último año de tu contrato, y no quiere perderte por nada'); else if (q > 2) m(-7, 'largo', `Te quedan ${temps(q)} de contrato`);
    if (v > 76) m(-24, 'figura', 'Eres la figura del equipo'); else if (v > 60) m(-9, 'bueno', 'Eres de los buenos del equipo'); else if (v < 40) m(18, 'flojo', 'El club no está contento contigo');
    if (a >= .535) m(-14, 'pelea', 'Tu equipo está peleando arriba'); else if (a <= .465) m(20, 'malo', 'Tu equipo va mal y quiere empezar de nuevo');
    if (el.li === me.li && el.dv === me.dv) m(-22, 'division', `${this.los(el, 1)} ${el.ap} son de su misma división`); const z = May.dado(May.semilla('cmb', G.temp, e, G.yo.pos))(); if (z > .72 || b >= .56 && v < 45) m(-17, 'sobra', `${this.los(el, 1)} ${el.ap} tienen lleno tu puesto`); else if (z < .32) m(17, 'falta', `A ${this.los(el)} ${el.ap} les hace falta ${PUESTO[G.yo.pos] || 'un bate'}`); else if (v > 60) m(8, 'dan', `${this.los(el, 1)} ${el.ap} dan buena gente por ti`);
    return { p: clamp(s / 100, .04, .95), L: L.sort((x, y) => Math.abs(y.n) - Math.abs(x.n)) };
  },
  dice: p => p < .2 ? 'Casi imposible' : p < .4 ? 'Difícil' : p < .6 ? 'Puede ser' : p < .8 ? 'Buen chance' : 'Casi seguro',
  // Lo que da el otro equipo por ti
  dan(e, v = this.valgo()) { const N = May.mezcla([...May.nombres(LIGAS[6][e])]), P_ = May.mezcla(['el abridor', 'el relevista', 'el receptor', 'el jardinero', 'el campo corto', 'el segunda base']); return v > 76 ? `${P_[0]} ${N[0]}, ${P_[1]} ${N[1]} y dos prospectos` : v > 55 ? `${P_[0]} ${N[0]} y un prospecto` : v > 35 ? `${P_[0]} ${N[0]}` : 'un prospecto de Clase A'; },
  pide(e) { const r = this.mira(e), s = this.st(), si = Math.random() < r.p; if (!si) { s.no = (s.no || 0) + 1; s.e = e; } return { si, ...r }; },
  hace(e, cast = 0) { // te vas con tu contrato, tus números y la temporada donde iba
    const de = G.eq, por = this.dan(cast ? e : e, cast ? 20 : undefined), s = this.st(); (G.cams ||= []).push({ t: G.temp, ed: G.yo.edad, de, a: e, j: G.j, ...(cast ? { c: 1 } : {}) }); if (G.cams.length > 20) G.cams.shift(); G.eq = e; G.org = May.filial(e); G.partido = null; G.ul = ''; G.med = cast ? 40 : Math.max(52, Math.round(((G.med ?? 50) + 50) / 2)); s.hecho = G.j; delete s.no; delete s.e; return { de, e, por, cast };
  },
  sanea(n, g) {
    const N = (v, a, b) => Math.min(b, Math.max(a, Math.floor(Number(v) || 0))); if (Array.isArray(n.cams)) g.cams = n.cams.slice(-20).map(c => ({ t: N(c?.t, 1, 99), ed: N(c?.ed, 15, 60), de: N(c?.de, 0, 29), a: N(c?.a, 0, 29), j: N(c?.j, 0, 162), ...(c?.c ? { c: 1 } : {}) }));
    if (n.cmb) g.cmb = { t: N(n.cmb.t, 1, 99), ...(n.cmb.no ? { no: N(n.cmb.no, 1, 9), e: N(n.cmb.e, 0, 29) } : {}), ...(n.cmb.hecho === undefined ? {} : { hecho: N(n.cmb.hecho, 0, 162) }) };
  },
  SI: ['Me duele, pero el negocio es el negocio. Ya está hecho.', 'Hablé con ellos y me dieron lo que yo quería. Gracias por todo.', 'Tú te quieres ir y a mí me conviene. Nos damos la mano y ya.', 'Con lo que me dan por ti armo el equipo del año que viene.'],
  NO: { nuevo: 'Acabas de llegar. Todavía no has aprendido dónde queda el baño, ¿y ya te quieres ir?', figura: 'La gente compra la taquilla para verte a ti. De aquí no te vas.', bueno: 'Me haces falta. Y lo que ofrecen no me sirve.', pelea: 'Estamos peleando arriba, ¿y tú me vienes con esto? No.', division: '¿A un equipo de mi división? ¿Para verte de frente trece veces al año? Olvídalo.', sobra: 'Los llamé yo mismo. En tu puesto están llenos.', largo: 'Tú firmaste y yo pago. Ese contrato se cumple aquí.', x: 'Me ofrecieron muy poco por ti. Así no hay negocio.' },
};

const VistaCambio = {
  botonCambio() { // en la pestaña Dinero, debajo del contrato
    if (!May.va() || G.cm) return ''; const c = Cambio.cerrado(), s = Cambio.st(); return `<button class="seg" id="camb" ${c ? 'disabled' : ''}>Pedir un cambio de equipo<small>${c || (s.no ? 'El dueño ya te dijo que no' : 'El dueño decide si le conviene')}</small></button>`;
  },
  cambio() { // para dónde te quieres ir
    if (Cambio.cerrado()) return this.casa(); if (Cambio.st().no) return this.insiste(); G.nvC = 1; if (modo !== 'menu') salirAlMenu(); this.vista = 'cambio'; const me = miEq(), li = this.ligaC ?? me.li; this.tema(); hacerYo();
    const L = LIGAS[6].map((e, i) => i).filter(i => i !== G.eq && LIGAS[6][i].li === li).sort((a, b) => G.tabla[b].g - G.tabla[a].g || Cambio.pct(b) - Cambio.pct(a));
    this.panel(`<h2>¿Para dónde te quieres ir?</h2><p class="info">Escoge un equipo y el dueño de ${Cambio.los(me)} ${me.ap} decide. Si le conviene, te vas. Si no, te dice que no.</p><div class="modos" role="group" aria-label="Liga">${LIGAN.map((n, i) => `<button data-lc="${i}" aria-pressed="${i === li}">${n}</button>`).join('')}</div><div class="ofertas">${L.map(i => { const e = LIGAS[6][i], t = G.tabla[i], r = Cambio.mira(i); return `<button data-ce="${i}" style="${colEq(e)}"><b>${e.ap}</b><strong>${t.g}-${t.p}</strong><span>${e.ciu}</span><small>${Cambio.dice(r.p)}</small></button>`; }).join('')}</div><button class="lin" id="vuelve">Volver</button>`, 'abajo'); camMenu(false);
    $$('[data-lc]').forEach(b => b.onclick = () => { this.ligaC = +b.dataset.lc; Son.clic(); this.cambio(); }); $$('[data-ce]').forEach(b => b.onclick = () => { Son.clic(); this.cambioA(+b.dataset.ce); }); $('#vuelve').onclick = () => { Son.clic(); this.tab = 'dinero'; this.casa(); };
  },
  cambioA(e) { // cómo lo ve el dueño, antes de pedírselo
    this.vista = 'cambioA'; const el = LIGAS[6][e], me = miEq(), r = Cambio.mira(e), t = G.tabla[e], l = May.lugar(e); this.tema(el); hacerYo(G.yo, el); yo.anim('celebra', { mezcla: .2 });
    this.panel(`<div class="tit"><h2>${el.n}</h2><span>${t.g}-${t.p}</span></div><p class="info">${G.j > 4 ? `${l.pos}.º en la ${May.div(el)}` : `División ${May.div(el)}`} · ${el.par}</p><h3>Cómo lo ve el dueño de ${Cambio.los(me)} ${me.ap}</h3><ul class="pesa">${r.L.map(x => `<li class="${x.n > 0 ? 'si' : 'no'}">${x.x}</li>`).join('') || '<li class="si">Le da lo mismo: depende de lo que ofrezcan</li>'}</ul><p class="chan"><span>Que diga que sí</span><b>${Cambio.dice(r.p)}</b></p><button class="gran" id="pide">Pedírselo al dueño</button><button class="seg" id="otro">Ver otro equipo</button>`, 'abajo'); camMenu(false);
    $('#otro').onclick = () => { Son.clic(); this.tema(); hacerYo(); this.cambio(); }; $('#pide').onclick = () => { Son.clic(); this.dueno_(e); };
  },
  async dueno_(e) { // contesta el teléfono
    const me = miEq(), el = LIGAS[6][e], r = Cambio.pide(e); guardar(); this.tema(); hacerYo(); await this.llaman(`El dueño de ${Cambio.los(me)} ${me.ap}`); const quien = `El dueño de ${Cambio.los(me)} ${me.ap}`;
    if (r.si) { const x = Cambio.hace(e); guardar(); return this.dialogo(quien, Cambio.SI[rnd(Cambio.SI.length) | 0], `Te vas ${Cambio.a(el)}. Tu contrato y tus números se van contigo.`, [['Recoger mis cosas', () => this.canje(x)]]); }
    const k = r.L.find(q => q.n < 0)?.k; Son.uy(); yo.anim('parado', { ciclo: true, mezcla: .3 });
    return this.dialogo(quien, Cambio.NO[k] || Cambio.NO.x, `No te cambian ${Cambio.a(el)}.`, [['Está bien, me quedo', () => { this.tab = 'jugar'; this.casa(); }], ['Insistir con el cambio', () => this.insiste(1), 'Si insistes, el equipo lo escoge él']], 'triste');
  },
  insiste(ya) { // el que insiste no escoge
    const me = miEq(), p = May.peor(), q = LIGAS[6][p], t = G.tabla[p], quien = `El dueño de ${Cambio.los(me)} ${me.ap}`;
    const va = () => { const x = Cambio.hace(p, 1); guardar(); Son.uy(); return this.dialogo(quien, '¿Te quieres ir? Pues te vas. Pero el equipo lo escojo yo.', `Te manda ${Cambio.a(q)}, el peor equipo de las Grandes Ligas${t.g + t.p > 11 ? `: ${t.g} ganados y ${t.p} perdidos` : ''}.`, [['Recoger mis cosas', () => this.canje(x), 'Tú insististe']], 'triste'); }; if (ya) return va();
    return this.dialogo(quien, 'Ya te dije que no. No me hagas perder la paciencia.', `Esta temporada ya le pediste un cambio. Si insistes, te manda para el peor equipo que hay: ${Cambio.los(q)} ${q.n}${t.g + t.p > 11 ? `, ${t.g}-${t.p}` : ''}.`, [['Mejor me quedo', () => { this.tab = 'dinero'; this.casa(); }], ['Insistir', va, `Terminas con ${Cambio.los(q)} ${q.ap}`]], 'triste');
  },
  async canje(x) { // el anuncio, y la camisa nueva
    const A = LIGAS[6][x.de], B = LIGAS[6][x.e]; this.vista = 'canje'; this.tema(B); hacerYo(G.yo, B); yo.anim(x.cast ? 'parado' : 'celebra', { ciclo: true, mezcla: .2 }); Son.toca('bate2', .5); Son.habla(x.cast ? ['cambio_mal', 'c_cambio_mal'] : ['cambio', 'c_cambio'], { dura: 7 });
    await this.boton(`<p class="habla">Cambio en las Grandes Ligas</p><div class="canje"><div style="${colEq(B)}"><small>${B.ciu} recibe</small><b>${esc(G.yo.nombre)}</b><span>${POS[G.yo.pos]?.n || 'Pelotero'}</span></div><i aria-hidden="true"></i><div style="${colEq(A)}"><small>${A.ciu} recibe</small><span>${x.por[0].toUpperCase() + x.por.slice(1)}</span></div></div>`, 'Ponerme el uniforme');
    this.oido = 0; this.mesaDe = null; this.tab = 'jugar'; this.panel(''); this.tema(); guardar(); await estadioCasa(); hacerYo(); await Tele.firma(miEq(), { cambio: A, sal: G.con.s, a: G.con.q, cast: x.cast }); this.casa();
  },
};
