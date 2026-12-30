// La dificultad: cinco niveles, de Rookie a Salón de la Fama. Normal es el juego de siempre, tal cual. En línea no cuenta: ahí los dos juegan igual.
const DIF = [
  // Al bate. T: cuánto tarda la bola en llegar; mph: lo que marca el radar; r y v: el tamaño del PCI y el margen del tiempo; aro: hasta qué parte del camino te enseñan por dónde viene; ay y auto: cuánto te ayuda el PCI; tapa y br: cuánto esconden el quiebre y cuánto rompe
  // El pitcher. zona: cuánto la tira en el cuadro; esq: cuánto busca las esquinas; caza y cerca: cuánto te la pone fuera, rozando, para que la persigas; recta y mez: cuántas rectas tira y cuánto cambia; est: cuánto te estudia
  // Lo demás. x: qué tan buenos son los bateadores, los corredores y los guantes de esa liga; g: tu margen con el guante; def: lo que se aprietan las jugadas; robo y vira: el receptor y la virada; eq: lo que hacen los dos equipos cuando no estás tú
  // Lanzando tú. tol: la marca del medidor; pac: cuánto persiguen la mala; fa: cuánto fallan. pts: lo que valen los puntos. pr y nota: lo que se espera de cualquiera en ese nivel, para los premios y para los que te están mirando
  { n: 'Rookie', c: '#46c878', T: 1.16, mph: .95, r: 1.22, v: 1.25, aro: 1, ay: 1.3, auto: .8, tapa: -.14, br: .85, zona: .78, esq: 0, caza: 0, cerca: 0, recta: .62, mez: 0, est: 0, x: -1.2, g: 1.25, def: -.14, robo: -.09, vira: -.06, eq: -.018, tol: 1.3, pac: 1.25, fa: 1.12, pts: .75, pr: { avg: .04, m: 1.15, efe: -.4, l: 1.1 }, nota: 0, notaL: 0 },
  { n: 'Normal', c: '#4fc3ff', T: 1, mph: 1, r: 1, v: 1, aro: 1, ay: 1, auto: 1, tapa: 0, br: 1, x: 0, g: 1, def: 0, robo: 0, vira: 0, eq: 0, tol: 1, pac: 1, fa: 1, pts: 1, pr: { avg: 0, m: 1, efe: 0, l: 1 }, nota: 0, notaL: 0 },
  { n: 'Difícil', c: '#ffc933', T: .88, mph: 1.02, r: .92, v: .87, aro: .50, ay: .8, auto: 1.6, tapa: .08, br: 1.08, zona: .66, esq: .35, caza: .10, cerca: .35, recta: .48, mez: .35, est: .2, x: .75, g: .9, def: .09, robo: .04, vira: .03, eq: .010, tol: .88, pac: .9, fa: .97, pts: 1.25, pr: { avg: -.03, m: .9, efe: .4, l: .92 }, nota: -.35, notaL: -.3 },
  { n: 'Súper Estrella', c: '#ff8a2a', T: .78, mph: 1.04, r: .85, v: .76, aro: .22, ay: .55, auto: 2.4, tapa: .16, br: 1.16, zona: .63, esq: .58, caza: .18, cerca: .7, recta: .44, mez: .6, est: .45, x: 1.4, g: .8, def: .18, robo: .08, vira: .06, eq: .020, tol: .76, pac: .8, fa: .94, pts: 1.6, pr: { avg: -.07, m: .72, efe: .9, l: .84 }, nota: -.8, notaL: -.6 },
  { n: 'Salón de la Fama', c: '#ff4d4d', T: .70, mph: 1.06, r: .79, v: .68, aro: 0, ay: .3, auto: 3.4, tapa: .25, br: 1.25, zona: .60, esq: .78, caza: .26, cerca: 1, recta: .40, mez: .8, est: .7, x: 2, g: .7, def: .27, robo: .12, vira: .09, eq: .032, tol: .64, pac: .7, fa: .92, pts: 2, pr: { avg: -.13, m: .5, efe: 1.5, l: .75 }, nota: -1.15, notaL: -.9 },
];
// Los lanzadores de cada liga, vueltos a hacer para cada nivel. Normal usa los de siempre; b dice de qué liga salió cada uno
const NVB = NV.length, NV0 = NV.slice();
for (const [d, D] of DIF.entries()) if (d !== 1) NV0.forEach((L, b) => {
  const tipos = d < 1 ? L.tipos.filter(t => ['Recta', 'Cambio', 'Curva'].includes(t)) : [...L.tipos, ...(d > 3 ? ['Cambio', 'Slider', 'Sinker'] : d > 2 ? ['Cambio', 'Slider'] : []).filter(t => !L.tipos.includes(t))];
  const al = L.aprieta ? 1 + Math.max(0, d - 2) * .05 : 1; // los mejores del mundo ya aprietan por su cuenta
  NV.push({ ...L, b, T: Math.max(.54, L.T * D.T), mph: Math.min(104, Math.round(L.mph * D.mph)), tipos, x: xNv(b) + D.x, kr: D.r * al, kv: D.v * al, tapa: (L.tapa || 0) + D.tapa, aprieta: d < 1 ? 0 : L.aprieta, estudia: d < 1 ? 0 : Math.max(L.estudia || 0, D.est) });
});

const Dif = {
  t: '', n: 0, // el último lanzamiento, y cuántas veces lo ha repetido
  i: () => typeof Du !== 'undefined' && Du.on ? 1 : clamp(G?.dif ?? 1, 0, 4) | 0,
  d: () => DIF[Dif.i()],
  nv: b => { const i = Dif.i(); return i === 1 ? b : NVB * (i || 1) + b; }, // el lanzador de esa liga en tu nivel
  aro: (D, u) => D.aro >= 1 ? 1 : D.aro <= 0 ? 0 : 1 - smooth((u - D.aro) / .16), // cuánto se ve el aro según por dónde va la bola

  /* ---------- Qué tira el pitcher y adónde. En Normal, y en el derbi, como siempre (null). k: bolas y strikes ---------- */
  plan(L, facil, k) {
    const D = this.d(); if (facil || D === DIF[1]) return null; const [b, s] = k || [0, 0], romp = L.tipos.filter(t => t !== 'Recta'), otro = () => romp[rnd(romp.length) | 0];
    // con dos strikes, más de las que rompen; si va perdiendo la cuenta, más rectas; y mientras mejor es, menos repite
    let tipo = Math.random() < clamp(D.recta + (b > s + 1 ? .18 : 0) - (s > 1 && b < 3 ? .14 : 0), .15, .9) ? 'Recta' : otro(); if (tipo === this.t && Math.random() < D.mez * (this.n > 1 ? 1 : .5)) tipo = tipo === 'Recta' ? otro() : 'Recta'; this.n = tipo === this.t ? this.n + 1 : 1; this.t = tipo;
    const Z = ZONA, r_ = tipo === 'Recta', lado_ = () => Math.random() < .5 ? -1 : 1, esq = D.esq * (b > 2 ? .5 : 1);
    const dentro = () => {
      if (!this.i()) return [rnd(-.18, .18), rnd(Z.a + .13, Z.b - .13)]; if (Math.random() > esq) return [rnd(-.24, .24), rnd(Z.a + .06, Z.b - .06)]; // la que se le queda por donde no quería
      return Math.random() < .62 ? [lado_() * rnd(.17, .27), Math.random() < (r_ ? .42 : .8) ? rnd(Z.a + .01, Z.a + .23) : rnd(Z.b - .22, Z.b - .01)] : [lado_() * rnd(.19, .27), rnd(Z.a + .08, Z.b - .08)];
    };
    const fuera = () => { // las que rompen, abajo; la recta, arriba o por el lado
      const u = Math.random(), c = D.cerca; if (u < (r_ ? .22 : .62)) return [rnd(-.24, .24), Z.a - rnd(.07, lerp(.24, .16, c))]; if (r_ && u < .55) return [rnd(-.22, .22), Z.b + rnd(.07, lerp(.26, .15, c))]; return [lado_() * (Z.w + rnd(.06, lerp(.25, .14, c))), rnd(Z.a + .02, Z.b - .05)];
    };
    if (Math.random() > clamp(D.zona + (b > 2 ? .24 : b > s ? .08 : 0) - (s > 1 && b < 3 ? D.caza : 0), .3, .95)) { const [x, y] = fuera(); return { tipo, x, y }; }
    let [x, y] = dentro(); if (L.estudia && Math.random() < L.estudia) { let v = Mapa.vale(Mapa.z(x, y)); for (let i = 0; i < 2; i++) { const [a, q] = dentro(), w = Mapa.vale(Mapa.z(a, q)); if (w < v) { v = w; x = a; y = q; } } } return { tipo, x, y };
  },

  /* ---------- Lo que cuenta: el partido vale como el nivel más fácil que usaste en él, y la temporada igual ---------- */
  pon(i) { if (!G) return; const m = G.partido; if (m) m.dm = Math.min(m.dm ?? this.i(), i); if (G.stats.jj) G.dt ??= this.i(); G.dif = i; Lomita.ok = ''; guardar(); },
  empieza(m) { m.dm = Math.min(m.dm ?? 4, this.i()); },
  de: m => DIF[m?.dm ?? Dif.i()],
  temp: () => G?.dt ?? Dif.i(), // la de esta temporada
  puntos: (n, D) => n > 0 ? Math.max(1, Math.round(n * D.pts)) : 0,
  // La línea del rival por los premios: a él también le lanzan más duro
  rival(l, f = 1) { // f: en una temporada de 162 la diferencia entre niveles se nota menos
    const p = DIF[this.temp()].pr, q = { avg: p.avg * f, efe: p.efe * f, m: 1 - (1 - p.m) * f, l: 1 - (1 - p.l) * f }; if (p.m === 1) return l; const o = { ...l }; if (o.avg !== undefined) o.avg = Math.max(.2, o.avg + q.avg); if (o.efe !== undefined) o.efe = Math.max(.3, o.efe + q.efe); for (const k of ['hr', 'ci', 'br']) if (o[k]) o[k] = Math.max(1, Math.round(o[k] * q.m)); for (const k of ['k', 'gan']) if (o[k]) o[k] = Math.max(1, Math.round(o[k] * q.l)); return o;
  },
  valen: D => D.pts === 1 ? 'Puntos normales' : D.pts === 2 ? 'El doble de puntos' : `${D.pts > 1 ? '+' : '−'}${Math.round(Math.abs(D.pts - 1) * 100)}% de puntos`,
};

/* ---------- Cómo se ve: el dibujo de cada nivel, lo que cambia y la pantalla para escogerlo ---------- */
Object.assign(Dif, {
  DIB: ['<circle cx="12" cy="12" r="9"/><path d="M5.4 6c2.9 3.3 2.9 8.700 0 12M18.6 6c-2.9 3.300-2.900 8.700 0 12"/>', '<path d="M3.200 18.400l2.400 2.400M4.400 19.600l4.700-4.700M8.300 12.900l7-8.300c1.500-1.600 3.700-1.500 4.800-.400s1.200 3.300-.400 4.800l-8.300 7z"/>', '<path class="r" d="M12.300 2.200c.6 3.700 5.700 5.500 5.700 11.200a6 6 0 0 1-12 .200c0-2.700 1.500-4.200 2.400-5.900.6 1.300 1.400 2 2.300 2.200-.5-2.900-.1-5.600 1.600-7.700z"/>', '<path class="r" d="M12 2.400l2.900 6.100 6.700.900-4.900 4.700 1.200 6.600-5.900-3.200-5.900 3.200 1.200-6.600-4.900-4.700 6.700-.900z"/>', '<path class="r" d="M2.800 6.800l4.900 4.300L12 4l4.300 7.100 4.900-4.300-1.900 10.400H4.700z"/><path d="M4.700 20.600h14.600"/>'],
  dibujo: i => `<svg viewBox="0 0 24 24" aria-hidden="true">${Dif.DIB[i]}</svg>`,
  // t y l: para el que batea; p y q: para el que lanza
  DICE: [
    { t: 'Para aprender y para botarla', l: ['La bola viene más lenta', 'Tu PCI es más grande', 'Te dicen qué lanzamiento viene'], p: 'Para aprender y para ponchar', q: ['Los bateadores fallan más', 'Persiguen la bola mala', 'El medidor perdona'] },
    { t: 'Ni fácil ni difícil', l: ['El juego de siempre'], p: 'Ni fácil ni difícil', q: ['El juego de siempre'] },
    { t: 'Más rápida y a las esquinas', l: ['La bola llega más rápido', 'Te tiran a las esquinas', 'El aro se borra a mitad de camino'], p: 'La que dejas en el medio la pagas', q: ['Le dan mejor a la bola', 'Persiguen menos la mala', 'La marca del medidor es más chiquita'] },
    { t: 'Te tiran para engañarte', l: ['La bola llega mucho más rápido y rompe más', 'Tu PCI es más chiquito', 'El aro casi no se ve', 'Te la ponen fuera para que la persigas'], p: 'Hay que pintar las esquinas', q: ['Casi no fallan', 'Se aprenden lo que repites', 'La marca del medidor es bien chiquita'] },
    { t: 'Sin aro y sin perdón', l: ['Sin aro: a puro ojo', 'La bola te llega encima', 'El PCI más chiquito de todos', 'Los pitchers te estudian y no regalan nada'], p: 'Sin pistas y sin perdón', q: ['No ves dónde le gusta la bola', 'Bateadores que no perdonan una', 'La marca del medidor es una rayita'] },
  ],
  dice(i, y = G?.yo) { const q = this.DICE[i], z = esP(y) && !y.dos, l = z ? q.q : Pci.modo() ? q.l : q.l.map(t => /PCI/.test(t) ? i ? 'Tienes que tocar más cerca de la bola' : 'Puedes tocar más lejos de la bola' : t); return { t: z ? q.p : q.t, l: i > 1 ? [...l, 'Corredores y jugadas más apretadas'] : l }; },
  avisoAro() { const D = this.d(); return D.aro >= 1 || D.aro <= 0 ? '' : `<p class="nota"><b>En ${D.n} el aro se borra antes de que la bola llegue:</b> síguela con los ojos.</p>`; }, // en la lección de batear
  chip() { const i = this.i(), D = DIF[i]; return `<button class="ndif" id="dif" style="--c:${D.c}" aria-label="Dificultad: ${D.n}. Cambiar">${this.dibujo(i)}<small>Dificultad</small><b>${D.n}</b></button>`; }, // en la pestaña Jugar
  sello() { // en el juego, debajo del marcador: solo de Difícil para arriba
    const e = $('#sdif'), i = this.i(), ve = i > 1; if (+e.dataset.i === i && e.hidden === !ve) return; e.dataset.i = i; e.hidden = !ve; $('#juego').classList.toggle('condif', ve); if (ve) { e.style.setProperty('--c', DIF[i].c); e.innerHTML = this.dibujo(i) + DIF[i].n; }
  },
  /* en la pausa */
  pausa() { const b = $('#opd'), o = $('#opds'); b.hidden = Du.on || !G; o.hidden = true; b.setAttribute('aria-expanded', false); b.innerHTML = `Dificultad: <b>${this.d().n}</b>`; },
  ata() {
    const b = $('#opd'), o = $('#opds'); b.onclick = () => { o.hidden = !o.hidden; b.setAttribute('aria-expanded', !o.hidden); Son.clic(); if (o.hidden) return; o.innerHTML = `<div class="op"><div class="chips">${DIF.map((D, i) => `<button class="chip" data-g="dif" data-gv="${i}" aria-pressed="${i === this.i()}">${D.n}</button>`).join('')}</div></div><p class="nota">Cambia desde el próximo lanzamiento. Este partido te paga como el nivel más fácil que uses.</p>`;
      o.querySelectorAll('[data-gv]').forEach(x => x.onclick = () => { this.pon(+x.dataset.gv); Son.clic(); this.sello(); o.querySelectorAll('[data-gv]').forEach(y => y.setAttribute('aria-pressed', y === x)); b.innerHTML = `Dificultad: <b>${this.d().n}</b>`; }); o.scrollIntoView({ block: 'nearest', behavior: 'smooth' }); };
  },
});
const VistaDif = {
  // op. y: el pelotero que estás creando; estreno: la primera vez que sale en una carrera que ya existía; sigue y vuelve: a dónde ir después
  dificil(op = {}) {
    this.vista = 'dificil'; if (modo !== 'menu') salirAlMenu(); const y = op.y || G.yo, L = DIF.map((_, i) => Dif.dice(i, y)); let v = clamp((op.y ? op.y.dif : G.dif) ?? 1, 0, 4) | 0;
    this.panel(`<h2>${op.estreno ? 'Ahora tú escoges la dificultad' : '¿Qué tan difícil lo quieres?'}</h2><p class="info dinfo">${op.estreno ? 'Tu carrera sigue igual. Si la dejas en Normal, el juego es el mismo de siempre.' : 'Mientras más difícil, más puntos ganas para entrenar.'} La cambias cuando quieras.</p><div class="difs" role="group" aria-label="Dificultad">${DIF.map((D, i) => `<button data-gv="${i}" data-g="dif" style="--c:${D.c}">${Dif.dibujo(i)}<b>${D.n}</b><em>${Dif.valen(D)}</em><span>${L[i].t}</span><ul>${L[i].l.map(t => `<li>${t}</li>`).join('')}</ul></button>`).join('')}</div><button class="gran" id="ok"></button>${op.estreno ? '' : '<button class="lin" id="vuelve">Volver</button>'}<p class="nota">En línea no cuenta: ahí todos juegan igual.</p>`, 'abajo'); camMenu(false);
    const B = $$('.difs button'), pinta = () => { B.forEach((b, i) => b.setAttribute('aria-pressed', i === v)); $('#ok').textContent = op.y || op.estreno || v !== G.dif ? `Jugar en ${DIF[v].n}` : `Seguir en ${DIF[v].n}`; }; pinta();
    B.forEach(b => b.onclick = () => { v = +b.dataset.gv; Son.clic(); pinta(); b.scrollIntoView({ block: 'nearest', behavior: 'smooth' }); }); if (v > 1) B[v].scrollIntoView({ block: 'nearest' });
    $('#ok').onclick = () => { Son.clic(); if (op.y) op.y.dif = v; else Dif.pon(v); op.sigue ? op.sigue() : this.casa(); }; if ($('#vuelve')) $('#vuelve').onclick = () => { Son.clic(); if (op.y) op.y.dif = v; op.vuelve ? op.vuelve() : this.casa(); };
  },
};
