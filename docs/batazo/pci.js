// El PCI: el círculo con que se batea. Lo llevas hasta donde viene la bola y el swing sale desde ahí, con el control, el ratón, el teclado o el dedo.
const COLSW = ['#ffffff', '#ff6a32', '#4fc3ff'];
const Pci = {
  on: false, f: '', x: 0, y: .85, tx: 0, ty: .85, a: 0, k: 1, n: 0, c: '#ffffff', b: null, sw: null, d: null, rat: null, r: .2, r0: .2, bor: 1, o: [0, 0],
  modo: () => Control.usa || Ajustes.bateo !== 'toque', // si no, se batea tocando la bola, como antes
  ayuda: () => { const v = Ajustes.pci ?? 1; return Du.on && Du.real ? Math.min(1, v) : v; }, // 0: lo mueves tú solo; 1: al final te ayuda un poco; 2: se mueve solo, menos contra otra persona
  lejos: () => Pci.modo() ? 'El PCI quedó lejos de la bola' : 'Tocaste lejos de la bola',
  punto() { return V(this.x, this.y, 0); },

  /* ---------- Un lanzamiento ---------- */
  entra(at, nv, bor) {
    const a = rnd(6.283), s = Math.abs(gauss()) * (.17 - Math.min(99, at.con) * .0009); this.o = [Math.cos(a) * s, Math.sin(a) * s - .015]; // cuando se mueve solo, el bateador con mejor contacto lo pone más cerca
    this.on = true; this.sw = this.b = null; this.n = 0; this.k = 1; this.c = COLSW[0]; this.r0 = F.radio(at, nv, 0); this.bor = bor; UI.poder = 0; if (this.f !== 'raton') this.centra(); if (Tecla.pc) document.activeElement?.blur?.(); $('#mundo').style.cursor = 'none'; this.pinta();
  },
  centra() { this.tx = 0; this.ty = .85; const d = this.d; if (d) { d.x0 = d.x; d.y0 = d.y; d.px = 0; d.py = .85; } },
  topa() { this.tx = clamp(this.tx, -.52, .52); this.ty = clamp(this.ty, .2, 1.54); },
  // q: por dónde va a cruzar (X, Y), por dónde se ve venir (vx, vy) y cuánto del camino lleva (u, de 0 a 1)
  tick(dt, q) {
    if (!this.on) return; this.a += (1 - this.a) * (1 - Math.exp(-dt * 9)); const s = this.sw;
    if (s) { this.k += (SWING[s.w].r - this.k) * (1 - Math.exp(-dt * 34)); this.n += (1 - this.n) * (1 - Math.exp(-dt * 30)); if (!s.ok && q.u >= .97) this.b = { x: q.X, y: q.Y }; } // ya le tiraste: se queda donde lo dejaste y enseña por dónde pasó la bola
    else {
      const P = Control.palo, T = Tecla.on, kx = T.has('d') - T.has('a') || Control.cruz[0], ky = T.has('w') - T.has('s') || Control.cruz[1], h = this.ayuda();
      if (this.f === 'palo') { this.tx = P[0] * .37; this.ty = .85 + P[1] * .47; } else if (this.f === 'raton' && this.rat) { const p = puntoPlato(this.rat); this.tx = p.x; this.ty = p.y; }
      if (kx || ky) { this.f = 'tecla'; const v = 1.0 * dt / Math.hypot(kx, ky); this.tx += kx * v; this.ty += ky * v; } this.topa();
      let X = this.tx, Y = this.ty, v = this.f === 'raton' || this.f === 'dedo' ? 55 : 24;
      if (h === 2) { const m = P[2] > .1 ? .16 : 0; X = q.u > 0 ? q.vx + this.o[0] + P[0] * m : 0; Y = q.u > 0 ? q.vy + this.o[1] + P[1] * m : .85; v = 9; }
      else if (h && q.u > .3) { const d = Math.hypot(X - q.X, Y - q.Y), w = .45 * smooth((q.u - .3) / .5) * (1 - smooth((d - .12) / .2)); X += (q.X - X) * w; Y += (q.Y - .012 - Y) * w; } // si ya vas para donde es, la bola lo jala un poquito
      const e = 1 - Math.exp(-dt * v); this.x += (X - this.x) * e; this.y += (Y - this.y) * e;
    }
    this.r = this.r0 * lerp(1, this.bor, smooth((q.u - .1) / .6)); this.ve();
  },
  ve() { Fx.verPci(this.a > .01, this.x, this.y, this.r, this); },
  clava(w, ok) { this.sw = { w, ok }; this.c = ok ? '#ffd21a' : COLSW[w]; },
  sal(ya) { if (this.on) $('#mundo').style.cursor = ''; this.on = false; if (ya) { this.a = 0; this.ve(); } }, // ya: hubo contacto y la cámara se va con la bola
  apaga(dt) { if (this.on || !this.a) return; this.a = Math.max(0, this.a - dt * 3.2); this.ve(); }, // entre un lanzamiento y otro se va apagando
  tira(w) { // el botón, el clic o la tecla
    if (!this.on || UI.pausa || !toque) return; const b = $(`#pod [data-s="${w}"]`); if (b) { b.classList.add('ya'); setTimeout(() => b.classList.remove('ya'), 150); } toque({ tipo: w });
  },

  hueco(c, x, y, at, nv, mas) { // el swing de contacto la pone donde no hay nadie, más a menudo mientras mejor contacto tengas
    if (Math.random() > .3 + Math.min(99, at.con) * .003) return; const P = V(x, y, 0), s = Math.random() < .5 ? -1 : 1; for (const d of [0, 6 * s, -6 * s, 10 * s, -10 * s]) if (F.jugada(F.trayecto(c.vel + mas, c.la, c.yaw + d, P), nv, 8.3, [0, 0, 0, 0], 0).tipo === 'hit') { c.yaw += d; return; }
  },

  /* ---------- El dedo y el ratón ---------- */
  baja(e) {
    if (e.pointerType === 'mouse') { this.raton(e); this.tira(e.button === 2 ? 1 : e.button === 1 ? 2 : 0); return; }
    if (this.d) return; const C = V(0, .85, 0).project(Mo.C), D = V(1, .85, 0).project(Mo.C), g = 1.45 / Math.max(40, Math.abs(D.x - C.x) * .5 * Mo.w); // el dedo va por donde quiera de la pantalla y el PCI copia el movimiento, un poco más largo
    this.f = 'dedo'; this.d = { id: e.pointerId, g, x: e.clientX, y: e.clientY, x0: e.clientX, y0: e.clientY, px: this.tx, py: this.ty, t: performance.now(), n: 0 };
  },
  raton(e) { this.f = 'raton'; this.rat = { clientX: e.clientX, clientY: e.clientY }; },
  mueve(e) {
    if (e.pointerType === 'mouse') { const r = this.rat; if (e.target === $('#mundo') && (!r || Math.hypot(e.clientX - r.clientX, e.clientY - r.clientY) > (this.f === 'raton' ? 0 : 6))) this.raton(e); return; }
    const d = this.d; if (!d || d.id !== e.pointerId) return; d.n += Math.hypot(e.clientX - d.x, e.clientY - d.y); d.x = e.clientX; d.y = e.clientY; if (this.sw) return; const X = this.tx = d.px + (d.x - d.x0) * d.g, Y = this.ty = d.py - (d.y - d.y0) * d.g; this.topa(); if (X !== this.tx) { d.x0 = d.x; d.px = this.tx; } if (Y !== this.ty) { d.y0 = d.y; d.py = this.ty; }
  },
  suelta(e) { const d = this.d; if (d?.id !== e.pointerId) return; this.d = null; if (this.on && !this.sw && d.n < 7 && performance.now() - d.t < 320 && ++this.toques > 1) { this.toques = 0; UI.nota('Desliza el dedo para llevar el PCI, y toca un swing con el otro'); clearTimeout(this.tn); this.tn = setTimeout(() => { if ($('#nota').textContent.startsWith('Desliza el dedo')) UI.nota(''); }, 3200); } }, toques: 0, // el que toca la bola como antes

  /* ---------- Los tres botones y lo que pasó con tu swing ---------- */
  pinta() { // con el PCI, tocar uno es hacer ese swing; tocando la bola, es escoger con cuál le vas a dar
    const p = $('#pod'), m = this.modo(), pad = Control.usa, K = pad ? [Control.l(0), Control.l(2), Control.l(1)] : ['Clic', 'Clic der.', 'Q'], c = !m ? 'elige' : pad || Tecla.pc ? 'leg' : ''; if (p.className !== c) p.className = c;
    p.querySelectorAll('button').forEach(b => { const w = +b.dataset.s, k = b.querySelector('kbd'), t = m && c ? K[w] : ''; if (k.textContent !== t) k.textContent = t; m ? b.removeAttribute('aria-pressed') : b.setAttribute('aria-pressed', cualSw(UI.poder) === w); });
  },
  // a: dónde estaba el PCI; x, y: por dónde pasó la bola; R y W: hasta dónde y hasta cuándo llegaba ese swing
  lectura({ a, x, y, R, W, err, w, ok }) {
    this.cerca = Math.hypot(a.x - x, a.y - y) / R; const e = $('#lec'), S = 100, X = v => (62 + v * S).toFixed(1), Y = v => (150 - v * S).toFixed(1), z = ZONA, q = clamp(err / W, -1.2, 1.2), dx = clamp(x, -.52, .52), dy = clamp(y, .18, 1.46), px = clamp(a.x, -.5, .5), py = clamp(a.y, .2, 1.44);
    e.innerHTML = `<svg viewBox="0 0 124 134"><rect x="${X(-z.w)}" y="${Y(z.b)}" width="${z.w * 2 * S}" height="${(z.b - z.a) * S}"/><circle class="p" cx="${X(px)}" cy="${Y(py)}" r="${(R * S).toFixed(1)}" style="stroke:${ok ? '#ffd21a' : COLSW[w]}"/><path style="stroke:${ok ? '#ffd21a' : COLSW[w]}" d="M${X(px)} ${(+Y(py) - 4).toFixed(1)}v8M${(+X(px) - 4).toFixed(1)} ${Y(py)}h8"/><circle class="b" cx="${X(dx)}" cy="${Y(dy)}" r="4.6"/></svg><div class="tm"><u></u><i style="left:${(50 + q * 40).toFixed(1)}%"></i></div><p><span>Temprano</span><span>Tarde</span></p>`;
    e.className = ''; void e.offsetWidth; e.className = 've';
  },

  /* ---------- Las opciones de bateo, en la pausa y en Controles ---------- */
  OP: [['bateo', 'Batear', [['pci', 'Con el PCI'], ['toque', 'Tocando la bola']], 'pci'], ['pci', 'El PCI', [[0, 'Lo muevo yo solo'], [1, 'Con un poco de ayuda'], [2, 'Se mueve solo']], 1], ['aro', 'Aro que marca la bola', [[true, 'Sí'], [false, 'No']], true], ['cerca', 'Cámara al batear', [[true, 'De cerca'], [false, 'De lejos']], true], ['vibra', 'Vibración del control', [[true, 'Sí'], [false, 'No']], true]],
  opciones: () => Pci.OP.filter(o => o[0] !== 'vibra' || Control.usa).map(([k, t, L, de]) => `<div class="op" data-gk="${k}"><span>${t}</span><div class="chips">${L.map(([v, n]) => `<button class="chip" data-g="${k}" data-gv="${v}" aria-pressed="${(Ajustes[k] ?? de) === v}">${n}</button>`).join('')}</div></div>`).join(''),
  atar(r) {
    const re = () => { r.querySelectorAll('[data-g]').forEach(b => { const o = Pci.OP.find(q => q[0] === b.dataset.g); b.setAttribute('aria-pressed', String(Ajustes[o[0]] ?? o[3]) === b.dataset.gv); }); const m = Ajustes.bateo !== 'toque'; r.querySelectorAll('[data-gk=pci],[data-gk=aro]').forEach(e => { e.style.opacity = m ? '' : '.45'; }); };
    r.querySelectorAll('[data-g]').forEach(b => b.onclick = () => { const o = Pci.OP.find(q => q[0] === b.dataset.g), v = o[2].find(q => String(q[0]) === b.dataset.gv)[0]; Ajustes[o[0]] = v; pon('batazo-ajustes', Ajustes); Son.clic(); re(); Pci.pinta(); if (o[0] === 'vibra') Control.vibra(.6, .6, 200); if (o[0] === 'cerca' && modo === 'juego' && Fx.zona.visible && !(AL && !AL.mio)) camBate(); }); re();
  },

  /* ---------- La primera vez: cómo se batea, según con qué estés jugando ---------- */
  aparato: () => Control.usa ? 'pad' : Tecla.pc ? 'pc' : 'tel',
  falta() { return this.modo() && !(Ajustes.vpci || '').includes(this.aparato()); },
  vio() { const q = this.aparato(); if (!(Ajustes.vpci || '').includes(q)) { Ajustes.vpci = [Ajustes.vpci, q].filter(Boolean).join(); pon('batazo-ajustes', Ajustes); } },
  dibujo: '<svg class="dpci" viewBox="-60 -44 120 88" aria-hidden="true"><path d="M-24 -9A26 26 0 0 1 -9 -24M9 -24A26 26 0 0 1 24 -9M24 9A26 26 0 0 1 9 24M-9 24A26 26 0 0 1 -24 9"/><path class="f" d="M0 -29v7M0 22v7M-29 0h7M22 0h7"/><circle class="f" r="19"/><circle class="f" r="33" stroke-dasharray="2.5 4"/><path class="h" d="M-5 -4h10v4l-5 5l-5 -5z"/></svg>',
  leccion() {
    const q = this.aparato(), l = Control.l, auto = this.ayuda() === 2; this.vio();
    const mueve = auto ? '<b>El PCI se mueve solo</b> hasta donde viene la bola. Tú pones el tiempo.' : `<b>Lleva el PCI hasta la bola</b> ${{ pad: 'con la palanca izquierda', pc: 'con el ratón, o con W A S D', tel: 'deslizando un dedo por la pantalla' }[q]}. El aro amarillo te marca por dónde viene.`;
    const tira = { pad: `<b>Dale cuando el aro se cierre:</b> ${l(0)} es el swing normal, ${l(2)} el de poder y ${l(1)} el de contacto.`, pc: '<b>Dale cuando el aro se cierre:</b> clic o espacio es el swing normal, clic derecho o E el de poder, y Q el de contacto.', tel: '<b>Con el otro dedo, toca el swing</b> cuando el aro se cierre: normal, poder o contacto.' }[q];
    return `<h2>Cómo se batea</h2><div class="qpci">${this.dibujo}<p>Este es tu PCI. Ahí es donde va a pasar el bate.</p></div><ol class="pasos"><li>${mueve}</li><li>${tira}</li><li><b>Un poquito debajo de la bola</b> la elevas y buscas el jonrón.</li></ol><p class="nota">Con poder la bola va más lejos, pero el PCI se achica. Con contacto se agranda, y sale más suave: bueno para cuando tienes dos strikes. Si viene fuera del cuadro, no le tires. En Pausa escoges si el PCI te ayuda, si lo mueves tú solo o si se mueve solo.</p>`;
  },
};
addEventListener('pointermove', e => { if (Pci.d || e.pointerType === 'mouse' && Pci.on) Pci.mueve(e); }, { passive: true });
for (const t of ['pointerup', 'pointercancel']) addEventListener(t, e => Pci.suelta(e), { passive: true });
addEventListener('keydown', e => { // espacio o K, normal; E o L, poder; Q o J, contacto
  if (!Pci.on || UI.pausa || e.ctrlKey || e.metaKey || e.altKey) return; const w = { Space: 0, KeyK: 0, KeyE: 1, KeyL: 1, KeyQ: 2, KeyJ: 2 }[e.code]; if (w === undefined && !Tecla.C[e.code]) return; e.preventDefault(); if (w !== undefined && !e.repeat) Pci.tira(w);
}, true);
