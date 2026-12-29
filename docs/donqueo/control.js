// El control de Xbox (o uno parecido): jugar, mirar y moverse por los menús. Las letras en pantalla cambian según lo que esté pasando.
const Control = { hay: false, ps: false, usa: false };
{
  const A = UI.acc, M = Mando, IDX = { a: 0, b: 1, x: 2, y: 3 }, hy = Math.hypot; if (Ajustes.vibra === undefined) Ajustes.vibra = true;
  // qué hace cada letra según el momento; «tiro», «pase» y «dri» son los tres botones del teléfono
  const QUE = { bola: { x: 'tiro', y: 'tiro', a: 'pase', b: 'dri' }, def: { y: 'tiro', x: 'pase', a: 'dri', b: 'manos' }, defS: { y: 'tiro', x: 'pase', b: 'dri', a: 'dri' }, sin: { a: 'tiro', x: 'tiro', b: 'dri' }, lib: { x: 'tiro', y: 'tiro', a: 'tiro' }, salto: { y: 'tiro', x: 'tiro', a: 'tiro' }, reb: { y: 'tiro', x: 'tiro', a: 'dri' } };
  const LET = { bola: ['x', 'a', 'b'], def: ['y', 'x', 'a'], defS: ['y', 'x', 'b'], sin: ['a', '', 'b'], lib: ['x', '', ''], salto: ['y', '', ''], reb: ['y', '', ''] }, PS = { a: '✕', b: '○', x: '□', y: '△' };
  Control.letra = (k, i) => LET[k]?.[i] || ''; Control.pinta = l => l ? (Control.ps ? PS[l] : l.toUpperCase()) : '';

  /* ---------- Leer el control ---------- */
  const ant = {}; let g = null, foco = null, clave = '', rep = 0, dirA = '', sal = null; const palo = Pa.lector(); // la palanca derecha: cada dirección es un drible (movs.js)
  const seco = (x, y) => { const m = hy(x, y); if (m < .17) return [0, 0, 0]; const k = Math.min(1, (m - .17) / .74) / m; return [x * k, y * k, Math.min(1, (m - .17) / .74)]; };
  const busca = () => { let L = []; try { L = [...(navigator.getGamepads?.() || [])].filter(q => q && q.connected && (q.mapping === 'standard' || /xbox|xinput|045e|wireless controller|054c/i.test(q.id))); } catch {} if (!L.length) return null; return L.find(q => q.buttons.some(b => b.pressed) || hy(q.axes[0] || 0, q.axes[1] || 0) > .4) || L.find(q => g && q.index === g.index) || L[0]; };
  const uso = () => { if (M.ult !== 'pad') { M.ult = 'pad'; clave = ''; foco = null; } if (!Control.usa) { Control.usa = true; document.body.classList.add('pad'); } };
  const deja = () => { Control.usa = false; document.body.classList.remove('pad'); $$('.foco').forEach(e => e.classList.remove('foco')); foco = null; };
  Control.vibra = (f, d, ms) => { if (!Ajustes.vibra || !Control.usa || !g) return; try { const v = g.vibrationActuator; if (v?.playEffect) v.playEffect('dual-rumble', { startDelay: 0, duration: ms, strongMagnitude: f, weakMagnitude: d })?.catch?.(() => {}); } catch {} };

  /* ---------- En la cancha ---------- */
  const baj = {}, marca = (q, v) => { const e = { tiro: '#btiro', pase: '#bpase', dri: '#bdri' }[q]; if (e) $(e).classList.toggle('ya', v); };
  const aprieta = l => { const q = QUE[UI.k]?.[l]; if (!q) return; if (q === 'manos') { if (Pa.cu) Pa.cu.manos = 1; return; } baj[l] = q; marca(q, true); M.boton(q, true); }, afloja = l => { const q = baj[l]; if (!q) return; delete baj[l]; marca(q, false); M.boton(q, false); };

  /* ---------- En los menús ---------- */
  const capa = () => !$('#pausa').hidden ? $('#pausa') : !$('#panel').hidden && !['juego', 'rapido', 'intro'].includes(UI.modo) ? $('#panel') : null;
  const ve = e => { if (e.disabled || e.offsetParent === null) return false; const r = e.getBoundingClientRect(); return r.width > 4 && r.height > 4; }, todo = c => [...c.querySelectorAll('button,input,.barras,a[href]')].filter(ve);
  const llave = e => [e.dataset.a, e.dataset.k, e.dataset.v, e.dataset.vb, e.id, e.className.includes('barras') ? 'v' : ''].join('|');
  const pon = (e, mueve) => { if (foco && foco !== e) foco.classList.remove('foco'); foco = e; if (!e) return; clave = llave(e); e.classList.add('foco'); if (mueve) { e.scrollIntoView({ block: 'nearest', inline: 'nearest', behavior: 'smooth' }); if (e.tagName !== 'INPUT') { const n = document.activeElement; if (n && n !== document.body) n.blur?.(); } window.Son && Son.toca?.('clic', .22); } };
  const cuida = c => { if (foco && foco.isConnected && c.contains(foco) && ve(foco)) { if (!foco.classList.contains('foco')) foco.classList.add('foco'); return; } const L = todo(c); if (!L.length) { foco = null; return; } pon((clave && L.find(e => llave(e) === clave)) || L.find(e => e.classList.contains('gran')) || L.find(e => e.getAttribute('aria-pressed') === 'true') || L.find(e => !e.classList.contains('atras')) || L[0]); };
  const camina = (c, d) => { cuida(c); if (!foco) return; if (foco.classList.contains('barras') && (d === 'i' || d === 'd')) { Vol.pon(Ajustes.vol + (d === 'd' ? 1 : -1)); return; }
    const r = Giro.caja(foco), cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2; let m = 1e9, q = null; for (const e of todo(c)) { if (e === foco) continue; const s = Giro.caja(e), ex = (s.left + s.right) / 2, ey = (s.top + s.bottom) / 2; let p, l; if (d === 'a' || d === 'b') { p = d === 'b' ? s.top - r.bottom : r.top - s.bottom; if (d === 'b' ? ey <= cy + 6 : ey >= cy - 6) continue; if (p < -Math.min(r.height, s.height) * .5) continue; l = Math.max(0, s.left - r.right, r.left - s.right) * 2 + Math.abs(ex - cx) * .12; } else { p = d === 'd' ? s.left - r.right : r.left - s.right; if (d === 'd' ? ex <= cx + 6 : ex >= cx - 6) continue; if (p < -Math.min(r.width, s.width) * .5) continue; const f = Math.max(0, s.top - r.bottom, r.top - s.bottom); if (f > 8) continue; l = Math.abs(ey - cy) * .5; } const v = Math.max(0, p) + l; if (v < m) { m = v; q = e; } }
    if (q) pon(q, true); else if (d === 'a' || d === 'b') c.scrollBy({ top: d === 'b' ? 140 : -140, behavior: 'smooth' }); };
  const toca = c => { cuida(c); if (!foco) return; if (foco.tagName === 'INPUT') { foco.focus(); foco.select?.(); return; } if (foco.classList.contains('barras')) return; foco.click(); };
  const vuelve = c => { const b = c.id === 'pausa' ? c.querySelector('[data-a="volverP"],[data-a="seguir"]') : [...c.querySelectorAll('.atras')].find(ve); if (b) b.click(); };
  const cartas = (c, n) => { const t = [...c.querySelectorAll('.tabs')].find(ve); if (!t) return; const L = [...t.children].filter(e => e.tagName === 'BUTTON'), i = L.findIndex(e => e.getAttribute('aria-pressed') === 'true'), q = L[(i + n + L.length) % L.length]; if (q) { clave = llave(q); q.click(); } };

  /* ---------- Cada cuadro ---------- */
  Control.tick = dt => {
    const n = busca(); if (!n) { if (g) { g = null; M.pad = null; Control.hay = false; } return; } g = n; Control.hay = true; Control.ps = /054c|dualsense|dualshock|playstation|^wireless controller/i.test(g.id);
    const B = i => !!g.buttons[i] && (g.buttons[i].pressed || g.buttons[i].value > .35), ax = i => g.axes[i] || 0; let [lx, ly, lm] = seco(ax(0), -ax(1)); const [rx, ry, rm] = seco(ax(2), -ax(3)); const px = (B(15) ? 1 : 0) - (B(14) ? 1 : 0), py = (B(12) ? 1 : 0) - (B(13) ? 1 : 0); if (px || py) { const l = hy(px, py); lx = px / l; ly = py / l; lm = 1; }
    let algo = lm > .3 || rm > .4; const nuevo = i => { const v = B(i), a = ant[i]; ant[i] = v; if (v) algo = true; return v && !a ? 1 : !v && a ? -1 : 0; }; const E = {}; for (let i = 0; i < 17; i++) E[i] = nuevo(i); const dormia = algo && !Control.usa; if (algo) uso(); if (Object.values(E).includes(1) && window.Son) { Son.abrir?.(); if (!Control.oido) { Control.oido = true; setTimeout(() => { if (Son.ctx && Son.ctx.state !== 'running') UI.dice('Dale un clic a la pantalla para que suene.'); }, 1800); } }
    const juega = UI.modo === 'juego' && Pa.on && !Pa.pausa, mira = juega && Pa.c.mira; M.pad = juega && !mira ? { x: lx, y: ly, t: B(7) || B(5) } : null;
    if (Pa.repe && juega) { for (const l in IDX) if (E[IDX[l]] === 1) TV.saltaRepe(); for (const l in baj) if (E[IDX[l]] === -1) afloja(l); return; }
    if (mira) { if (E[3] === 1) A.verCam(); if (E[2] === 1) A.verVel(); if (rm > 0) Ver.mueve(rx * dt * 2.6, ry * dt * 1.6, 0); if (B(7) || B(6)) Ver.mueve(0, 0, (g.buttons[6].value - g.buttons[7].value) * dt * 12); if (E[9] === 1) UI.pausa(); return; }
    if (juega) { for (const l in IDX) { const v = E[IDX[l]]; if (v === 1) aprieta(l); else if (v === -1) afloja(l); } if (E[4] === 1) { if (UI.k === 'bola' && Bola.due === Pa.cu) { $('#bpan').classList.add('ya'); M.boton('pan', true); } else if (UI.k === 'sin') M.boton('dri', true); } else if (E[4] === -1) $('#bpan').classList.remove('ya'); palo(rx, ry, performance.now()); if (E[6] === 1) window.Rompe?.dale(); if (E[8] === 1) A.cam({ dataset: { v: Ajustes.cam === 'tv' ? 'atras' : 'tv' }, parentElement: document.createElement('div') }); if (E[9] === 1) UI.pausa(); return; }
    for (const l in baj) afloja(l); if (UI.modo === 'intro') { if (E[0] === 1 || E[9] === 1 || E[2] === 1) Jue.salta?.(); return; }
    const c = capa(); if (!c) { foco = null; return; } if (!Control.usa) return; cuida(c); if (dormia) { dirA = lm > .55 ? '?' : ''; rep = .3; return; } // el primer toque solo enseña dónde uno está parado
    const d = lm > .55 ? (Math.abs(lx) > Math.abs(ly) ? (lx > 0 ? 'd' : 'i') : ly > 0 ? 'a' : 'b') : ''; if (d && (d !== dirA || (rep -= dt) <= 0)) { rep = d !== dirA ? .38 : .11; camina(c, d); } dirA = d;
    if (rm > .3) { if (Math.abs(ry) > Math.abs(rx) || !Vit.P) c.scrollTop -= ry * dt * 1100; else Vit.gira(rx * dt * 3); }
    if (E[0] === 1) toca(c); else if (E[1] === 1) vuelve(c); else if (E[4] === 1) cartas(c, -1); else if (E[5] === 1) cartas(c, 1); else if (E[9] === 1) { if (c.id === 'pausa') A.seguir(); else if (['descanso', 'final', 'tiempo'].includes(UI.modo)) c.querySelector('.gran')?.click(); } };
  Mando.pads = dt => Control.tick(dt || 1 / 60);

  /* ---------- Lo que se siente en la mano ---------- */
  Control.ev = (n, d) => { if (!Control.usa || Pa.mio < 0) return; const mia = j => j && (Pa.modo === 'jugador' ? j === Pa.cu : j.eq === Pa.mio); if (n === 'canasta' && mia(d.j)) { if (d.tipo === 'donqueo') Control.vibra(1, .7, 330); else if (d.vale === 3) Control.vibra(.35, .5, 170); } else if (n === 'tapon') { if (mia(d.j)) Control.vibra(.9, .4, 230); else if (d.a && mia(d.a)) Control.vibra(.5, .8, 200); } else if (n === 'robo' && (mia(d.j) || mia(d.a))) Control.vibra(.4, .7, 150); else if (n === 'falta' && (mia(d.j) || mia(d.a))) Control.vibra(.6, .3, 190); else if (n === 'fallaDonqueo' && mia(d.j)) Control.vibra(.9, .9, 260); else if (n === 'fuego' && mia(d.j)) Control.vibra(1, 1, 620); else if (n === 'cuarto' || n === 'fin') Control.vibra(.5, .5, 420); };
  Control.iniciar = () => {
    addEventListener('gamepadconnected', () => { setTimeout(() => { const n = busca(); if (!n) return; uso(); UI.dice(`Control conectado. ${UI.modo === 'menu' ? 'Muévete con la palanca y escoge con A.' : 'Dale para que veas.'}`); }, 60); }); addEventListener('gamepaddisconnected', () => { if (busca()) return; deja(); if (M.ult === 'pad') M.ult = 'pc'; if (UI.modo === 'juego' && !Ver.on()) UI.pausa(); UI.dice('Se desconectó el control.'); });
    // si uno vuelve al ratón, al teclado o al dedo, se quita la marca del menú
    let mx = 0, my = 0; addEventListener('pointermove', e => { if (Control.usa && e.pointerType === 'mouse' && hy(e.clientX - mx, e.clientY - my) > 24) deja(); if (!Control.usa) { mx = e.clientX; my = e.clientY; } }, { passive: true }); addEventListener('pointerdown', () => { if (Control.usa) deja(); if (M.ult === 'pad') M.ult = 'pc'; }, true); addEventListener('keydown', () => { if (Control.usa) deja(); }, true); };
}
