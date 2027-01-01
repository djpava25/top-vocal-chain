// La vista de lanzar: la cámara detrás del pitcher a pantalla completa, la rueda de lanzamientos, el blanco encima de la zona y el medidor del brazo.
const ES = 300, BW = 228, BH = 330, BY = .26, aX = x => BW / 2 - x * ES, aY = y => BH - (y - BY) * ES; // el cuadro se ve desde el montículo: la derecha del dibujo es la tercera base
let ultTipo = 'Recta', ultSitio = { x: 0, y: .85 }; // el último lanzamiento y el último sitio
const SIGLA = { Recta: 'REC', Cambio: 'CAM', Curva: 'CUR', Slider: 'SLI', Sinker: 'SIN', Splitter: 'SPL' }, LLENA = .9, SEPASA = LLENA + .24; // en cuántos segundos llega el medidor a la marca, y cuándo se te va
const MITAD = V(0, .85, 0), AUNLADO = V(-.5, .85, 0);

/* ---------- La cámara: fija, con lente largo, unos 27 metros detrás de la goma ---------- */
function camLanza(ya) {
  const a = Mo.w / Mo.h, alto = a < 1, v = Math.max(alto ? 8.5 : Giro.tel ? 7 : 8.1, alto ? 2 * Math.atan(.0378 / a) / RAD : 0), f = alto ? 2 * Math.atan(Math.tan(v * RAD / 2) * a) / RAD : v / 1.12, tl = !alto && Giro.tel, c = (10 - (alto ? .432 : .445) * v - (tl ? .32 : 0)) * RAD; // en el teléfono manda el ancho, para que quepan el bateador y su bate
  Cam.vista = 0; Cam.vx = tl ? -.045 : 0; const p = V(alto ? pit?.o.pt && !pit.zurdo ? -.88 : -1.36 : -1.95, 5.1, -46), m = V(.06, 5.1 - 46 * Math.tan(c), 0); ya ? Cam.corte(p, m, f) : Cam.va_(p, m, f, 6); Est.foco(V(0, 0, -8), 13); verReceptor(true); Mo.calidad > 1 ? Mo.lente.set(38, 17, .95, 0) : Tele.nitido(); // lo de atrás, un poquito fuera de foco
}

/* ---------- El receptor: te enseña el mascotín donde la quieres, y lo lleva hasta donde llega la bola ---------- */
const Receptor = {
  p: V(0, .7, 1.02), o: V(0, .7, 1.02), w: 0, W: 0, k: 9, x: 0, u: null, fin: 0, lejos: V(0, 1.7, -17),
  va(x, y, k = 9, dura = 1.1) { if (!this.W && this.w < .02) this.p.set(x, y, .95); this.W = 1; this.k = k; this.fin = reloj + dura; this.o.set(clamp(x, -.95, .95), clamp(y, .16, 1.75), 1.02); }, suelta() { this.W = 0; },
  deja() { if (this.u === null && !rec?.alcance) return; this.w = this.W = this.x = 0; this.u = null; if (rec) { rec.alcance = null; rec.mira = null; } },
  tick(dt) {
    if (Catcher.activo()) return;
    const q = rec?.g; if (!q || !q.visible || rec.act !== 'cuclillas' || this.u !== null && Math.abs(q.position.x - this.u) > 1e-5) return this.deja(); // si otra escena lo mueve, manda ella
    if (reloj > this.fin) this.W = 0; if (!this.W && this.w < .004 && Math.abs(this.x) < .004) { if (this.u !== null) { q.position.x = 0; this.deja(); } return; }
    this.w += (this.W - this.w) * (1 - Math.exp(-(this.W ? this.k : 4.5) * dt)); this.p.lerp(this.o, 1 - Math.exp(-this.k * dt)); const X = clamp(this.o.x * .62 + .10, -.34, .34) * this.W; this.x += (X - this.x) * (1 - Math.exp(-Math.min(7, this.k * .7) * dt)); // se corre un poco para el lado
    this.u = q.position.x = this.x; (rec.alcance ||= {}).p = this.p; rec.alcance.w = smooth(this.w); const b = Fx.bola; rec.mira = b.visible && b.position.z > -15 ? b.position : this.lejos; // y no le quita el ojo a la bola
  },
};

/* ---------- Lo que se dibuja: los lanzamientos en la rueda y el cuadro ---------- */
function pintaBlanco(tipos = LANZA, { calor, guante, pega } = {}) { // calor: las nueve partes del cuadro, 1 donde le da duro y -1 donde no llega; guante: dónde lo pide el receptor; pega: de qué lado está el bateador, para la franja de la bola pegada
  const x0 = aX(ZONA.w), x1 = aX(-ZONA.w), y0 = aY(ZONA.b), y1 = aY(ZONA.a), l = (a, b, c, d) => `<path d="M${a} ${b}L${c} ${d}"/>`, w = (x1 - x0) / 3, h = (y1 - y0) / 3, T = Object.entries(tipos), n = T.length, ab = Math.min(41, 168 / Math.max(1, n - 1)); ultSitio = { x: 0, y: .85 };
  $('#blanco').innerHTML = `<rect class="fon" width="${BW}" height="${BH}" rx="10"/><g class="cua">${(calor || []).map((v, i) => v ? `<rect class="${v > 0 ? 'cal' : 'fri'}" x="${x0 + i % 3 * w}" y="${y0 + (i / 3 | 0) * h}" width="${w}" height="${h}"/>` : '').join('')}<g class="mar"><rect x="${x0}" y="${y0}" width="${x1 - x0}" height="${y1 - y0}"/>${[1, 2].map(i => l(x0 + w * i, y0, x0 + w * i, y1) + l(x0, y0 + h * i, x1, y0 + h * i)).join('')}</g></g>${pega ? `<g class="pega"><rect x="${pega < 0 ? x1 + 6 : 2}" y="${aY(1.31)}" width="${BW - x1 - 8}" height="${aY(.62) - aY(1.31)}" rx="5"/><text transform="translate(${pega < 0 ? (x1 + BW + 4) / 2 - 5 : x0 / 2 - 6} ${(aY(1.31) + aY(.62)) / 2}) rotate(90)">PEGADA</text></g>` : ''}<path class="home" d="M49 312h130l5 7-70 10-70-10z"/><rect id="bcas"/><path id="bcruz" d=""/>${guante ? `<circle class="mitt" r="27" cx="${aX(guante[0])}" cy="${aY(guante[1])}"/>` : ''}<g id="tiros"></g><path id="cola" d=""/><circle id="aroL" r="0"/><circle id="punto" r="0"/>`;
  if (n < 2) ultTipo = T[0][0]; $('#tipos').innerHTML = T.map(([t, m], i) => { const g = (6 + (i - (n - 1) / 2) * ab) * RAD; return `<button data-l="${t}" style="--cx:${Math.cos(g).toFixed(3)};--cy:${Math.sin(g).toFixed(3)}" aria-pressed="${t === ultTipo}" aria-label="${t}, ${m} millas"><b>${SIGLA[t]}</b><small>${m}</small>${Control.k([0, 1, 2, 3, 5, 4][i])}<kbd class="kt">${i + 1}</kbd></button>`; }).join('');
}
const Medidor = { // sube del suelo a la marca dorada; e es el elemento
  pon(u, c = '') { const e = $('#med'); if (e.dataset.c !== c) { e.dataset.c = c; e.className = c; } e.style.setProperty('--u', clamp(u / SEPASA).toFixed(4)); }, dice(t) { $('#med b').textContent = t; },
};

/* ---------- Escoges, arrastras para apuntar, y tocas cuando el medidor llega a la marca ---------- */
// op, cuando lanzas en la carrera: libre (sin reloj), tol (el margen que te da el control), suelta y quiebre propios, y lo que dice la guía
function elegir(ses, op = {}) {
  return new Promise(fin => {
    const L = $('#lanza'), sv = $('#blanco'), pu = $('#punto'), ha = $('#aroL'), co = $('#cola'), md = $('#med'), ah = Du.real ? () => performance.now() : () => reloj * 1000, t0 = ah(), fino = op.tol ? clamp(op.tol * 1.1, .034 * Math.min(1, op.fino || 1), .06 * Math.max(1, op.fino || 1)) : .04, sue = op.suelta || sueltaDe, qu = op.quiebre || (t => QUIEBRE[t]); // practicando, la pausa también para el reloj
    let est = 'apunta', p = null, tA = 0, dedo = null, listo = false, tAnt = '', gr = 0, sobre = false, tMov = -9, C = { x: Mo.w / 2, y: Mo.h / 2, k: 100 }, sB = 1, vis = '';
    L.className = ''; L.dataset.est = 'apunta'; L.dataset.z = pit?.zurdo ? 1 : 0; md.style.setProperty('--f0', ((LLENA - fino) / SEPASA).toFixed(4)); md.style.setProperty('--f1', ((LLENA + fino) / SEPASA).toFixed(4)); Medidor.pon(0); Medidor.dice(''); Tecla.prepara();
    const guia = t => { $('#guia').textContent = t; };
    const pinta = () => {
      $$('#tipos button').forEach(b => { const v = b.dataset.l === ultTipo; b.setAttribute('aria-pressed', v); if (v) $('#tnom').innerHTML = `<b>${ultTipo}</b><small>${b.querySelector('small').textContent} mph</small>`; }); $('#blanco .pega')?.classList.toggle('on', !!p?.peg); if (!p) return;
      const q = qu(ultTipo), X = aX(p.x), Y = aY(p.y), x0 = aX(ZONA.w), y0 = aY(ZONA.b), w = ZONA.w * 2 * ES / 3, h = (ZONA.b - ZONA.a) * ES / 3, i = Math.floor((X - x0) / w), j = Math.floor((Y - y0) / h), d = i >= 0 && i < 3 && j >= 0 && j < 3, cs = $('#bcas'); for (const e of [pu, ha]) { e.setAttribute('cx', X); e.setAttribute('cy', Y); }
      co.setAttribute('d', `M${aX(p.x - q[0] * .9)} ${aY(p.y - q[1] * .9)}Q${aX(p.x - q[0] * .25)} ${aY(p.y - q[1] * .55)} ${X} ${Y}`); cs.setAttribute('width', d ? w : 0); cs.setAttribute('height', d ? h : 0); if (d) { cs.setAttribute('x', x0 + i * w); cs.setAttribute('y', y0 + j * h); } $('#bcruz').setAttribute('d', `M0 ${Y}H${BW}M${X} 0V${BH}`);
    };
    const ir = (x, y) => { const s = op.pega?.s || 0, u = ultSitio; u.x = clamp(x, s < 0 ? -.44 : -.37, s > 0 ? .44 : .37); u.y = clamp(y, .28, 1.34); p = s && u.x * s > .35 ? { x: s * .327, y: clamp(u.y, .68, 1.26), peg: 1 } : { x: s ? s * Math.min(.285, u.x * s) : u.x, y: u.y }; if (op.guante) Receptor.va(op.guante[0], op.guante[1] - .02, 7); else Receptor.va(p.x, p.y - .03, 7); pinta(); };
    // el cuadro va pegado a la zona de verdad. Mientras apuntas crece, para que veas bien dónde la vas a poner
    const coloca = dt => {
      const c = aPantalla(MITAD), cx = c.x, cy = c.y, k = Math.max(24, (aPantalla(AUNLADO).x - cx) * 2), W = Mo.w, H = Mo.h; C = { x: cx, y: cy, k }; sB = Math.min(.48 * W / BW, Math.max(.36 * H, 205) / BH, 1.05);
      const q = est === 'apunta' && (dedo?.movio || sobre || ah() / 1000 - tMov < .75) ? 1 : 0; gr = Math.abs(q - gr) < .01 || !dt ? q : gr + (q - gr) * (1 - Math.exp(-dt * 17)); const s = lerp(k / ES, sB, gr), t = `translate(${(cx - aX(0) * s).toFixed(1)}px,${(cy - aY(.85) * s).toFixed(1)}px) scale(${s.toFixed(4)})`;
      if (t !== vis) { vis = t; sv.style.transform = t; L.style.setProperty('--g', gr.toFixed(3)); L.classList.toggle('gr', gr > .02); pu.setAttribute('r', (lerp(5.4, 9.5, gr) / s).toFixed(1)); const l = lado(), al = clamp(1.62 * k, 118, .3 * H), dx = Math.max(.80 * k, 60); md.style.height = al.toFixed(0) + 'px'; md.style.transform = `translate(${(cx - dx * l).toFixed(1)}px,${Math.max(32, cy + .56 * k - al).toFixed(1)}px)`; }
      Fx.zona.visible = gr < .03; Receptor.fin = Math.max(Receptor.fin, reloj + .5); const la = Math.abs(ah() / 1000 * 1.25 % 1); ha.setAttribute('r', ((lerp(5.4, 9.5, gr) + la * 11) / s).toFixed(1)); ha.style.opacity = est === 'apunta' ? (1 - la) * .9 : 0;
    };
    const dentro = e => { const x = Math.abs(Giro.x(e) - C.x), y = Giro.y(e) - C.y; return x < BW / 2 * sB && y > -aY(.85) * sB && y < (BH - aY(.85)) * sB; }, directo = e => ir(-(Giro.x(e) - C.x) / (sB * ES), .85 - (Giro.y(e) - C.y) / (sB * ES));
    const acaba = (err, solo) => {
      if (listo) return; listo = true; Juego.lz = null; L.onpointerdown = L.onpointermove = L.onpointerup = L.onpointercancel = L.onpointerleave = null; dedo = null; sobre = false; tMov = -9; est = ''; coloca(0); L.className = 'quieto'; L.dataset.est = ''; $('#reloj i').style.transform = 'scaleX(0)'; toque = null; if (ses !== sesion) return;
      const z = p?.peg && !solo ? op.pega.suelta(ultTipo, p.y, err) : p && !solo ? sue(ultTipo, p.x, p.y, err) : sue('Recta', p?.x || rnd(-.08, .08), p?.y || rnd(.75, .95), .13), ab = Math.abs(err), per = ab < fino && !solo, bien = ab < .1 && !solo; if (tAnt) ultTipo = tAnt;
      Medidor.pon(solo ? 0 : err + LLENA, solo ? '' : per ? 'perf' : bien ? 'bien' : 'mal'); Medidor.dice(solo ? 'Sin tiempo' : per ? p?.peg ? '¡Pegadita!' : '¡Perfecto!' : bien ? 'Bien' : err < 0 ? 'Temprano' : 'Tarde'); if (per) { Son.toca('clic', .8); Control.vibra(.2, .7, 90); } fin(z);
    };
    const suelta = () => { const e = (ah() - tA) / 1000 - LLENA; if (e > -LLENA + .16) acaba(e); };
    const arranca = () => { if ((Ajustes.nlan | 0) < 6) { Ajustes.nlan = (Ajustes.nlan | 0) + 1; pon('batazo-ajustes', Ajustes); } dedo = null; sobre = false; tMov = -9; est = 'aro'; L.dataset.est = 'aro'; L.style.cursor = ''; tA = ah(); if (p.peg && !/Recta|Sinker/.test(ultTipo)) { tAnt = ultTipo; ultTipo = 'Recta'; } op.alJuntar?.(); pinta(); guia(p.peg ? 'Suéltala a tiempo o le das' : Control.usa ? 'Dale otra vez cuando llegue a la marca dorada' : Tecla.pc ? 'Clic o espacio cuando llegue a la marca dorada' : 'Toca cuando llegue a la marca dorada'); };
    const escoge = t => { if (est !== 'apunta') return; ultTipo = t; Son.clic(); pinta(); };
    $$('#tipos button').forEach(b => b.onclick = () => escoge(b.dataset.l));
    // El dedo va por donde quiera y la bola copia el movimiento, así no la tapas. También puedes salir desde el botón del lanzamiento, o tocar el cuadro directamente
    L.onpointerdown = e => {
      if (e.button > 0) return; if (est === 'aro') { e.preventDefault(); return suelta(); } if (est !== 'apunta' || dedo) return; const b = e.target.closest?.('#tipos button'); if (b) { if (b.dataset.l !== ultTipo) escoge(b.dataset.l); } else e.preventDefault();
      dedo = { id: e.pointerId, x0: Giro.x(e), y0: Giro.y(e), ux: ultSitio.x, uy: ultSitio.y, movio: !b, dir: !b && dentro(e) }; if (!b) { try { L.setPointerCapture(e.pointerId); } catch {} } if (dedo.dir) directo(e); if (!b) guia('Suelta y empieza el medidor');
    };
    L.onpointermove = e => {
      const d = dedo; if (!d) { if (e.pointerType === 'mouse' && est === 'apunta') { sobre = dentro(e) && !e.target.closest?.('#tipos button'); L.style.cursor = sobre ? 'none' : ''; if (sobre) directo(e); } return; } if (d.id !== e.pointerId || est !== 'apunta') return;
      const X = Giro.x(e), Y = Giro.y(e), dx = X - d.x0, dy = Y - d.y0; if (!d.movio) { if (Math.hypot(dx, dy) < 9) return; d.movio = true; d.x0 = X; d.y0 = Y; try { L.setPointerCapture(e.pointerId); } catch {} guia('Suelta y empieza el medidor'); return; }
      if (d.dir) return directo(e); const g = 1.12 / (sB * ES), x = d.ux - dx * g, y = d.uy - dy * g; ir(x, y); if (Math.abs(ultSitio.x - x) > .001) { d.x0 = X; d.ux = ultSitio.x; } if (Math.abs(ultSitio.y - y) > .001) { d.y0 = Y; d.uy = ultSitio.y; }
    };
    L.onpointerup = e => { const d = dedo; if (!d || d.id !== e.pointerId) return; dedo = null; if (est === 'apunta' && d.movio) arranca(); }; L.onpointercancel = () => { dedo = null; }; L.onpointerleave = () => { if (!dedo) sobre = false; };
    Juego.lz = { get est() { return est; }, get p() { return p; }, suelta, pon: ir, empieza() { if (est !== 'apunta') return; arranca(); }, // con el control y el teclado, la bola se mueve y se queda donde la dejas
      mueve(dx, dy) { if (est !== 'apunta') return; if (dx || dy) tMov = ah() / 1000; ir(ultSitio.x + dx, ultSitio.y + dy); } };
    toque = () => { if (est === 'aro') suelta(); };
    guia(Control.usa ? op.guiaP || 'Escoge con su botón y apunta con la palanca. El mismo botón otra vez, y lanzas' : op.guia || (Tecla.pc ? 'Escoge, apunta con el ratón y dale un clic' : 'Escoge, arrastra para apuntar y suelta')); ir(ultSitio.x, ultSitio.y); coloca(0); op.alPedir?.();
    paso = (t, dt) => {
      const a = ah(); if (listo) return; if (ses !== sesion) return acaba(0, 1);
      if (est === 'apunta') { const T = Tecla.on, kx = T.has('d') - T.has('a'), ky = T.has('w') - T.has('s'); if ((kx || ky) && Tecla.pc) Juego.lz.mueve(-kx * dt * .85, ky * dt * .85); coloca(dt); if (op.libre) return; const r = CUENTA - (a - t0) / 1000; $('#reloj i').style.transform = `scaleX(${clamp(r / CUENTA)})`; if (r < 0) acaba(0, 1); }
      else { const u = (a - tA) / 1000; coloca(dt); Medidor.pon(u, Math.abs(u - LLENA) < fino ? 'ya' : ''); if (u > SEPASA) acaba(.24); }
    };
  });
}
addEventListener('keydown', e => { // en la computadora: los números escogen, W A S D o las flechas apuntan, y el espacio lanza
  const z = Juego.lz; if (!z || UI.pausa || e.ctrlKey || e.metaKey || e.altKey) return; const n = +(/^(?:Digit|Numpad)([1-6])$/.exec(e.code)?.[1] || 0), q = n && $$('#tipos button')[n - 1];
  if (q) q.click(); else if (e.code === 'Space' || e.code === 'Enter') { if (!e.repeat) z.est === 'aro' ? z.suelta() : z.empieza(); } else if (!Tecla.C[e.code]) return; e.preventDefault();
}, true);
