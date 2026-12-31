// El control de Xbox (o uno parecido): batear, lanzar, fildear, robar bases y moverse por los menús. Las letras en pantalla salen solo cuando lo estás usando.
const Control = {
  hay: false, ps: false, usa: false, palo: [0, 0, 0], cruz: [0, 0], // palo: la palanca izquierda y cuánto la empujas; cruz: la cruceta
  l: i => (Control.ps ? ['✕', '○', '□', '△', 'L1', 'R1', 'L2', 'R2'] : ['A', 'B', 'X', 'Y', 'LB', 'RB', 'LT', 'RT'])[i],
  k: i => `<kbd data-kp="${i}">${Control.l(i)}</kbd>`, letras() { $$('[data-kp]').forEach(e => { e.textContent = Control.l(+e.dataset.kp); }); Pci.pinta(); },
  vibra() {}, tick() {}, iniciar() {},
};
{
  const hy = Math.hypot, ant = [], E = [], TIP = [0, 1, 2, 3, 5, 4]; let g = null, foco = null, clave = '', rep = 0, dirA = '', lz = null, arma = false, corre = false, oido = false;
  const seco = (x, y, z) => { const m = hy(x, y); if (m < z) return [0, 0, 0]; const k = Math.min(1, (m - z) / (.93 - z)); return [x / m * k, y / m * k, k]; };
  const busca = () => { let L = []; try { L = [...(navigator.getGamepads?.() || [])].filter(q => q && q.connected && (q.mapping === 'standard' || /xbox|xinput|045e|wireless controller|054c/i.test(q.id))); } catch {} if (!L.length) return null; return L.find(q => q.buttons.some(b => b.pressed) || hy(q.axes[0] || 0, q.axes[1] || 0) > .4) || L.find(q => g && q.index === g.index) || L[0]; };
  const uso = () => { if (Control.usa) return; Control.usa = true; clave = ''; foco = null; document.documentElement.classList.add('pad'); if (modo === 'juego') Tecla.ve(false); Control.letras(); };
  const deja = () => { if (!Control.usa) return; Control.usa = false; Control.palo = [0, 0, 0]; Control.cruz = [0, 0]; document.documentElement.classList.remove('pad'); $$('.foco').forEach(e => e.classList.remove('foco')); foco = null; if (Pci.f === 'palo') Pci.f = ''; Pci.pinta(); };
  Control.vibra = (f, d, ms) => { if (Ajustes.vibra === false || !Control.usa || !g) return; try { const v = g.vibrationActuator; if (v?.playEffect) v.playEffect('dual-rumble', { startDelay: 0, duration: ms, strongMagnitude: Math.min(1, f), weakMagnitude: Math.min(1, d) })?.catch?.(() => {}); } catch {} };

  /* ---------- En los menús: la palanca salta al botón que quede para ese lado ---------- */
  const hay = e => { if (e.offsetParent === null) return false; const r = e.getBoundingClientRect(); return r.width > 4 && r.height > 4; }, ve = e => !e.disabled && hay(e), todo = c => [...c.querySelectorAll('button,input,.barras,a[href]')].filter(ve);
  const capa = () => { for (const q of ['#pausa', '#viaje', '#panel', '#frases']) { const e = $(q); if (!e.hidden && e.offsetParent !== null && todo(e).length) return e; } return null; };
  const llave = e => { const d = e.dataset; return [e.id, d.v, d.a, d.x, d.c, d.i, d.t, d.dos, d.e, d.p, d.o, d.an, d.op, d.g, d.gv, d.j, d.k, d.vb, d.f, d.li, d.ce, d.n, e.classList.contains('barras') ? 'vol' : ''].join('|'); };
  const pon_ = (e, mueve) => { if (foco && foco !== e) foco.classList.remove('foco'); foco = e; if (!e) return; clave = llave(e); e.classList.add('foco'); if (!mueve) return; e.scrollIntoView({ block: 'nearest', inline: 'nearest', behavior: 'smooth' }); if (e.tagName !== 'INPUT') { const n = document.activeElement; if (n && n !== document.body) n.blur?.(); } Son.toca('clic', .25); };
  const cuida = c => { if (foco && foco.isConnected && c.contains(foco) && hay(foco)) { foco.classList.add('foco'); return; } const L = todo(c); if (!L.length) { foco = null; return; } pon_((clave.replace(/\|/g, '') && [...c.querySelectorAll('button,.barras')].find(e => hay(e) && llave(e) === clave)) || // aunque se haya apagado, te quedas ahí: así no gastas puntos en otra cosa sin querer
    L.find(e => e.classList.contains('gran')) || L.find(e => e.getAttribute('aria-pressed') === 'true' && !e.closest('nav')) || L.find(e => !e.classList.contains('lin') && !e.closest('nav')) || L[0]); };
  const camina = (c, d) => {
    cuida(c); if (!foco) return; if (foco.classList.contains('barras') && (d === 'i' || d === 'd')) { Vol.pon(Ajustes.vol + (d === 'd' ? 1 : -1)); return; }
    const r = Giro.caja(foco), cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2, ver = d === 'a' || d === 'b'; let m = 1e9, q = null;
    for (const e of todo(c)) {
      if (e === foco) continue; const s = Giro.caja(e), ex = (s.left + s.right) / 2, ey = (s.top + s.bottom) / 2; let p, l;
      if (ver) { p = d === 'b' ? s.top - r.bottom : r.top - s.bottom; if (d === 'b' ? ey <= cy + 6 : ey >= cy - 6) continue; if (p < -Math.min(r.height, s.height) * .5) continue; l = Math.max(0, s.left - r.right, r.left - s.right) * 2 + Math.abs(ex - cx) * .12; }
      else { p = d === 'd' ? s.left - r.right : r.left - s.right; if (d === 'd' ? ex <= cx + 6 : ex >= cx - 6) continue; if (p < -Math.min(r.width, s.width) * .5) continue; if (Math.max(0, s.top - r.bottom, r.top - s.bottom) > 8) continue; l = Math.abs(ey - cy) * .5; }
      const v = Math.max(0, p) + l; if (v < m) { m = v; q = e; }
    }
    if (q) pon_(q, true); else if (ver) c.scrollBy({ top: d === 'b' ? 140 : -140, behavior: 'smooth' });
  };
  const toca_ = c => { cuida(c); if (!foco || foco.disabled || foco.classList.contains('barras')) return; if (foco.tagName === 'INPUT') { foco.focus(); foco.select?.(); return; } foco.click(); };
  const vuelve = c => { const L = todo(c), b = c.id === 'pausa' ? $('#seguir') : L.find(e => ['vuelve', 'noro', 'para'].includes(e.id)) || L.find(e => /^(Volver|Cancelar)/.test(e.textContent.trim())) || (L.filter(e => e.tagName === 'BUTTON').length === 1 ? L[0] : null); if (b) b.click(); };
  const pestaña = (c, n) => { const L = [...c.querySelectorAll('nav button')].filter(ve); if (!L.length) return; const q = L[(L.findIndex(e => e.getAttribute('aria-pressed') === 'true') + n + L.length) % L.length]; clave = llave(q); q.click(); };
  const menu = (c, dt, [x, y, m], ry, dormia) => {
    cuida(c); if (dormia) { dirA = m > .55 ? '?' : ''; rep = .3; return; } // lo primero que tocas solo enseña dónde estás parado
    const d = m > .55 ? (Math.abs(x) > Math.abs(y) ? (x > 0 ? 'd' : 'i') : y > 0 ? 'a' : 'b') : ''; if (d && (d !== dirA || (rep -= dt) <= 0)) { rep = d !== dirA ? .36 : .11; camina(c, d); } dirA = d;
    if (Math.abs(ry) > .2) c.scrollTop -= ry * dt * 1000; if (E[0] === 1) toca_(c); else if (E[1] === 1) vuelve(c); else if (E[4] === 1) pestaña(c, -1); else if (E[5] === 1) pestaña(c, 1); else if (E[9] === 1 && c.id === 'pausa') $('#seguir').click();
  };

  /* ---------- Jugando ---------- */
  const batea_ = algo => { if (algo && Pci.f !== 'tecla') Pci.f = 'palo'; if (Control.palo[2] > .12) Pci.f = 'palo'; if (E[0] === 1) Pci.tira(0); else if (E[2] === 1) Pci.tira(1); else if (E[1] === 1) Pci.tira(2); if (E[3] === 1) Shuffle.pide(); };
  const lanza_ = dt => { // el botón del lanzamiento lo escoge; el mismo botón otra vez lo empieza, y otra vez lo suelta
    const z = Juego.lz, T = [...$$('#tipos button')], [x, y, m] = Control.palo, [cx, cy] = Control.cruz; if (z !== lz) { lz = z; arma = T.length < 2; z.mueve(0, 0); }
    if (z.est === 'aro') { if ([0, 1, 2, 3, 4, 5, 7].some(i => E[i] === 1)) z.suelta(); return; } if (z.est !== 'apunta') return;
    if (m || cx || cy) { const k = m ? .95 * m : .8, a = m ? x / m : cx / hy(cx, cy), b = m ? y / m : cy / hy(cx, cy); z.mueve(-a * k * dt, b * k * dt); } // el cuadro se ve desde la lomita: la derecha es la tercera base
    TIP.forEach((i, n) => { if (E[i] !== 1 || !T[n]) return; if (arma && T[n].getAttribute('aria-pressed') === 'true') z.empieza(); else { arma = true; T[n].click(); } }); if (E[7] === 1) z.empieza();
  };
  const fildea = () => {
    const d = Juego.def; if (d.fase === 'tira') { for (const [i, b] of [[1, 1], [3, 2], [2, 3], [0, 4]]) if (E[i] === 1) d.tecla(String(b)); if (E[7] === 1) d.tecla('e'); return; }
    const m = Control.palo[2] > .22 || Control.cruz[0] || Control.cruz[1]; if (m && !corre) d.tecla('w'); corre = !!m; if (E[0] === 1 || E[2] === 1) d.tecla('e');
  };
  const roba = () => { const r = Juego.rob; if (E[0] === -1) r.suelta(); if (r.est === 'vira') { if (E[0] === 1 || E[1] === 1 || E[2] === 1) r.vuelve(); } else if (r.est === 'corre') { if (E[0] === 1 || E[1] === 1) toque?.({}); } else if (r.est === 'ventaja' || r.est === 'lanza') { if (E[0] === 1) r.abre(true); if (E[2] === 1) r.sale(); } else if (E[0] === 1) toque?.({}); };

  Control.tick = dt => {
    const n = busca(); if (!n) { if (g) { g = null; Control.hay = false; Control.palo = [0, 0, 0]; Control.cruz = [0, 0]; } return; } g = n; Control.hay = true; const ps = /054c|dualsense|dualshock|playstation|^wireless controller/i.test(g.id); if (ps !== Control.ps) { Control.ps = ps; Control.letras(); }
    const B = i => !!g.buttons[i] && (g.buttons[i].pressed || g.buttons[i].value > .4), ax = i => g.axes[i] || 0, P = seco(ax(0), -ax(1), .10), D = seco(ax(2), -ax(3), .18), cx = (B(15) ? 1 : 0) - (B(14) ? 1 : 0), cy = (B(12) ? 1 : 0) - (B(13) ? 1 : 0);
    let algo = P[2] > .28 || D[2] > .35, nuevo = false; for (let i = 0; i < 17; i++) { const v = B(i); E[i] = v && !ant[i] ? 1 : !v && ant[i] ? -1 : 0; ant[i] = v; if (v) algo = true; if (E[i] === 1) nuevo = true; }
    const dormia = algo && !Control.usa; if (algo) uso(); if (!Control.usa) return; Control.palo = P; Control.cruz = [cx, cy];
    if (nuevo) { Son.abrir(); if (!oido) { oido = true; setTimeout(() => { if (Son.ctx && Son.ctx.state !== 'running') dice('Dale un clic a la pantalla para que suene'); }, 1800); } }
    const c = capa(); if (c) return menu(c, dt, cx || cy ? [cx, cy, 1] : P, D[1], dormia); if (foco) { foco.classList.remove('foco'); foco = null; } clave = '';
    if (E[9] === 1 && Campeones.on) return $('#camps').click(); if (E[9] === 1 && !$('#hud').hidden && $('#sal').offsetParent !== null) return $('#sal').click(); if (E[8] === 1 && !$('#fra').hidden && !$('#hud').hidden) return $('#fra').click();
    if (E[6] === 1 && Abs.puede) return Abs.pideYa(); if (Abs.v && !Abs.v.bateo && [0, 1, 2, 3, 4, 5, 7].some(i => E[i] === 1) && reloj - Abs.v.t0 > .7) return Abs.v.fin(false);
    if (Juego.rob) return roba(); if (Juego.def) return fildea(); corre = false; if (Juego.corre?.op.mio) { for (const [i, b] of [[3, 2], [2, 3], [0, 4]]) if (E[i] === 1) Juego.corre.orden(b); return; } if (Juego.lz) return lanza_(dt); if (Pci.on) return batea_(algo && !cx && !cy); if (E[3] === 1 && Shuffle.puede) return Shuffle.pide();
    if (toque && [0, 1, 2, 3].some(i => E[i] === 1)) toque({}); // correr las 60 yardas o saltar una escena
  };
  Control.iniciar = () => {
    addEventListener('gamepadconnected', () => setTimeout(() => { if (!busca()) return; uso(); dice(modo === 'juego' ? 'Control conectado' : `Control conectado: palanca para moverte, ${Control.l(0)} para escoger`); }, 80));
    addEventListener('gamepaddisconnected', () => { if (busca()) return; const u = Control.usa; deja(); if (u && modo === 'juego' && !UI.pausa && !$('#hud').hidden && !Du.real) $('#sal').click(); dice('Se desconectó el control'); });
    let mx = 0, my = 0; addEventListener('pointermove', e => { if (!Control.usa) { mx = e.clientX; my = e.clientY; } else if (e.pointerType === 'mouse' && hy(e.clientX - mx, e.clientY - my) > 24) deja(); }, { passive: true }); addEventListener('pointerdown', deja, true); addEventListener('keydown', deja, true); // si vuelves al ratón, al teclado o al dedo, se quitan las letras y la marca
  };
}
