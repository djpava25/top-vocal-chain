// Los controles: palanca y botones en el teléfono, teclado en la PC y control de juego si hay uno conectado.
const Mando = { x: 0, z: 0, mag: 0, tur: false, ult: 'dedo', teclas: new Set(), activo: false };
{
  const M = Mando, N = Pa.N, lecT = Pa.lector(); let pal = null, hold = null; M.quieto = 9; M.dedos = new Set();
  Pa.pideB = null; Pa.pideT = 0;
  const puede = () => Pa.on && !Pa.pausa && !Pa.c.auto && !Pa.repe;
  /* ---------- De la palanca a la cancha: arriba es lo que está arriba en la pantalla ---------- */
  M.lee = () => {
    M.arrastra?.();
    let x = 0, y = 0, t = false; const K = M.teclas; if (pal) { x = pal.dx; y = pal.dy; t = Math.hypot(x, y) > .90; } else { const kx = (K.has('d') || K.has('arrowright') ? 1 : 0) - (K.has('a') || K.has('arrowleft') ? 1 : 0), ky = (K.has('w') || K.has('arrowup') ? 1 : 0) - (K.has('s') || K.has('arrowdown') ? 1 : 0); if (kx || ky) { const l = Math.hypot(kx, ky); x = kx / l; y = ky / l; } t = K.has('shift'); const g = M.pad; if (g) { if (Math.hypot(g.x, g.y) > .02) { x = g.x; y = g.y; } t = t || g.t; } }
    { const R = M.dedos, kx = (R.has('l') ? 1 : 0) - (R.has('j') ? 1 : 0), ky = (R.has('i') ? 1 : 0) - (R.has('k') ? 1 : 0), ah = performance.now(); if (kx || ky) { const n = Math.hypot(kx, ky); M.tx = kx / n; M.ty = ky / n; M.tt = ah; } const v = ah - (M.tt || -999) < 70; if (v || M.tv) lecT(v ? M.tx : 0, v ? M.ty : 0, ah); M.tv = v; }
    const m = Math.min(1, Math.hypot(x, y)); M.mag = m; M.tur = t; const a = TV.rumbo; // rumbo: hacia dónde mira la cámara en el piso
    const fx = Math.sin(a), fz = Math.cos(a), rx = -fz, rz = fx; M.x = fx * y + rx * x; M.z = fz * y + rz * x; if (m > .18) { M.quieto = 0; } return m; };
  /* ---------- Lo que hace tu jugador ---------- */
  Pa.usuario = (j, dt, quien) => {
    const F = Pa.fase, D = Bola.due, m = M.mag; M.quieto += dt; j.apre = 0; if (j.piso > 0) { j.ix = j.iz = 0; return; }
    if (F !== 'juego') { quien(j, dt); if ((F === 'muerta' || F === 'saque') && m > .2 && Pa.sq?.j !== j && Pa.prox?.que !== 'libres') { j.ix = M.x; j.iz = M.z; j.turbo = M.tur; } return; }
    if (D === j) { let od = 9; for (const o of Pa.eq[1 - j.eq].J) od = Math.min(od, dist(o, j)); j.apre = clamp((2.1 - od) / 1.0); j.corre = true; j.bajo = false; j.mir = null; if (j.ret > 0 || j.gira) { j.ix = j.iz = 0; return; } if (hold && hold.va && Pa.libre(j)) { hold.va = false; tira(j); } if (m > .18) { if (Bola.est === 'mano' && Pa.libre(j) && Pa.reloj - (j.tq || 0) > .06 && !hold) Pa.pica(j); j.ix = M.x; j.iz = M.z; j.turbo = M.tur; } else { j.ix = j.iz = 0; j.turbo = false; } return; }
    if (Pa.pase?.a === j) { quien(j, dt); return; }
    const at = j.eq === Pa.pos && Bola.est !== 'aire'; if (m > .18) { let x = M.x, z = M.z; j.turbo = M.tur; j.corre = at || Bola.est === 'aire'; j.bajo = !at; j.mir = at ? null : D || Bola.p;
      if (!at && D && Pa.modo) { quien(j, dt); const ax = j.ix, az = j.iz, k = (ax * x + az * z) > .1 ? .30 : 0; x = lerp(x, ax, k); z = lerp(z, az, k); j.turbo = M.tur || j.turbo && k > 0; } j.ix = x; j.iz = z; if (Bola.est === 'aire' && !Pa.pase) { const c = Bola.cae(1.6), dx = c.x - j.x, dz = c.z - j.z, d = Math.hypot(dx, dz); if (d < 2.2 && dx * x + dz * z > 0) { j.ix = lerp(x, dx / (d || 1), .55); j.iz = lerp(z, dz / (d || 1), .55); } } }
    else quien(j, dt); };
  /* ---------- A quién va el pase ---------- */
  Pa.blanco = j => { let q = null, mv = -9; const m = M.mag, l = Pa.lado(j.eq), pl = Pa.plan[j.eq], ru = pl && pl.f === 2 ? pl.q : null; for (const k of Pa.eq[j.eq].J) { if (k === j) continue; const dx = k.x - j.x, dz = k.z - j.z, d = Math.hypot(dx, dz); if (l * j.x > .5 && l * k.x < .6) continue; let v; if (m > .3) { const c = (dx * M.x + dz * M.z) / (d * m || 1); if (c < .25) continue; v = c * 3 - Math.abs(d - 6) * .05 - Pa.linea(j, k) * .4 + (k === ru ? .35 : 0); } else v = Pa.valor(k) * 1.4 - Pa.linea(j, k) * 1.6 - d * .035 + (k === ru ? .60 : 0); if (v > mv) { mv = v; q = k; } } return q; };
  const tira = j => { const d = Pa.dAro(j), l = Pa.lado(j.eq), v = Math.hypot(j.vx, j.vz), ha = v > .6 ? (j.vx * (l * ARO_X - j.x) - j.vz * j.z) / (v * d || 1) : 0; if (Pa.t < .9 || !(d < 3.5 && (ha > .25 || d < 1.7) || d < 1.3) || !Pa.finaliza(j, true)) Pa.tira(j); };
  const suelta = () => { const j = Pa.cu, tm = j?.tm; if (hold && tm && tm.user && tm.sol === null) { if (tm.t < .13 && !tm.libre) { tm.tap = true; const g = lerp(.12, .035, N(tm.vale === 3 ? j.at.tri : j.at.med)); tm.sol = tm.meta + (rnd() + rnd() - 1) * g; } else tm.sol = tm.t; Pa.ev('solto', { j, e: tm.sol - tm.meta }); } hold = null; };
  // n: tiro, pase, dri. baja: true al tocar, false al soltar
  Mando.boton = (n, baja) => {
    if (!puede()) return; const j = Pa.cu, F = Pa.fase, D = Bola.due; M.quieto = 0; if (!j || j.piso > 0) return; if (!baja) { if (n === 'tiro') suelta(); return; }
    if (F === 'libres' && Pa.lib?.a === j) { if (n !== 'tiro') return; if (Pa.lib.est === 'espera' && Pa.lib.t > .35) { Pa.lib.pide = true; hold = {}; } return; }
    if (F === 'salto') { if (n === 'tiro' && Pa.toqueSalto == null) { const e = Math.abs(Pa.tf - 1.62); Pa.toqueSalto = e < .10 ? .35 : e < .22 ? .15 : -.12; } return; }
    if (F !== 'juego') return; if (n === 'pan') { if (D === j) M.pantalla(j); return; }
    if (D === j) {
      if (n === 'tiro') { hold = {}; if (Pa.libre(j)) tira(j); else hold.va = true; } else if (n === 'pase') { const q = Pa.blanco(j); if (q) Pa.pasa(j, q); }
      else { if (Bola.est === 'mano') { if (M.mag < .3) { Pa.finta(j); return; } Pa.pica(j); } const dx = Pa.lado(j.eq) * ARO_X - j.x, dz = -j.z, ad = (M.x * dx + M.z * dz) / (Math.hypot(dx, dz) || 1), ah = performance.now(), dos = ah - (M.ud || 0) < 430; M.ud = ah; if (M.mag > .3 && ad < -.5) Pa.atras(j); else if (dos) { M.ud = 0; Pa.vuelta(1, false); } else Pa.cruza(j); } return; }
    const at = j.eq === Pa.pos && (D || Pa.pase);
    if (at) { if (n === 'tiro' || n === 'pase') { Pa.pideB = j; Pa.pideT = Pa.reloj + 1.8; if (D) { D.ia.t = Math.min(D.ia.t, .05); if (Pa.reloj - (M.tp || 0) > .8) { M.tp = Pa.reloj; const li = Pa.linea(D, j); if (li < .55 && D !== j && Pa.libre(D) && dist(D, j) < 13 && (Pa.lado(j.eq) * D.x < .5 || Pa.lado(j.eq) * j.x > .8)) setTimeout(() => { if (Pa.on && Bola.due === D && Pa.pideB === j && Pa.libre(D)) Pa.pasa(D, j); }, 180 + 260 * Math.random()); } } Pa.ev('pide', { j }); } else if (D) { Pa.plan[j.eq] = null; const o = D; Pa.plan[j.eq] = { n: 'pr', q: j, s: j.z > o.z ? (Pa.lado(j.eq) > 0 ? 1 : -1) : (Pa.lado(j.eq) > 0 ? -1 : 1), f: 0, t: 0 }; M.pant = Pa.reloj; Pa.ev('vaPantalla', { j }); } return; }
    if (n === 'tiro') Pa.brinca(j, Bola.est === 'aire' && !!Pa.tiroI); else if (n === 'pase') { if (D && D.eq !== j.eq) Pa.roba(j); } else if (Pa.modo === 'equipo') Mando.cambia(); else { j.manos = 1.0; } };
  // pedir pantalla: la primera vez la pide (apuntando, escoge el lado); mientras viene, la quita; ya puesta, cambia entre cortar al aro y abrirse a tirar
  M.pantalla = j => { const pl = Pa.plan[j.eq]; if (pl && pl.mio) { if (pl.f === 0) { Pa.finPantalla(j.eq); Pa.ev('pidio', { j, no: 1 }); return; } pl.abre = !(pl.abre ?? pl.q.at.tri > 70); Pa.ev('pidio', { j, q: pl.q, abre: pl.abre, ya: 1 }); return; } const l = Pa.lado(j.eq), dx = l * ARO_X - j.x, dz = -j.z, d = Math.hypot(dx, dz) || 1, la = (M.x * -dz + M.z * dx) / d, q = Pa.pidePantalla(j, M.mag > .3 && Math.abs(la) > .3 * M.mag ? Math.sign(la) : 0, true); if (q) Pa.ev('pidio', { j, q }); };
  // quien uno defiende: el más cerca de la bola, y si ya es ese, el siguiente
  Mando.cambia = () => { const L = Pa.eq[Pa.mio].J.slice().sort((a, b) => Math.hypot(a.x - Bola.p.x, a.z - Bola.p.z) - Math.hypot(b.x - Bola.p.x, b.z - Bola.p.z)); Pa.cu = L[0] === Pa.cu ? L[1] : L[0]; hold = null; Pa.ev('cambiaste', { j: Pa.cu }); };
  Mando.autoCambia = () => { if (Pa.modo !== 'equipo' || Pa.pos === Pa.mio || !Bola.due) return; const q = Pa.eq[Pa.mio].J.find(j => j.h === Bola.due); if (q && q !== Pa.cu && !(Pa.cu.a && !Pa.libre(Pa.cu))) Pa.cu = q; };
  Mando.limpia = () => { hold = null; pal = null; M.teclas.clear(); M.dedos.clear(); M.mag = 0; };
  Mando.agarrado = () => !!hold;

  /* ---------- Pantalla táctil ---------- */
  Mando.iniciar = () => {
    const J = $('#juego'), Z = $('#palanca'), pi = $('#palanca i'), pb = $('#palanca b'); const R = 58; const rs = { tiro: $('#btiro'), pase: $('#bpase'), dri: $('#bdri'), pan: $('#bpan') };
    const pon_ = () => { pi.style.transform = `translate(${pal.x0}px,${pal.y0}px)`; pb.style.transform = `translate(${pal.x0 + pal.dx * R}px,${pal.y0 - pal.dy * R}px)`; };
    Z.addEventListener('pointerdown', e => { if (!puede()) return; if (e.pointerType === 'mouse') { M.ult = 'pc'; return; } M.ult = 'dedo'; if (pal) return; e.preventDefault(); const r = Z.getBoundingClientRect(); pal = { id: e.pointerId, x0: e.clientX - r.left, y0: e.clientY - r.top, dx: 0, dy: 0 }; try { Z.setPointerCapture(e.pointerId); } catch {} Z.classList.add('on'); pon_(); });
    Z.addEventListener('pointermove', e => { if (!pal || e.pointerId !== pal.id) return; const r = Z.getBoundingClientRect(), x = e.clientX - r.left - pal.x0, y = e.clientY - r.top - pal.y0, d = Math.hypot(x, y); if (d > R * 1.35) { const k = (d - R * 1.35) / d; pal.x0 += x * k; pal.y0 += y * k; } const m = Math.min(1, d / R); pal.dx = d > 4 ? x / d * m : 0; pal.dy = d > 4 ? -y / d * m : 0; pon_(); });
    const fin = e => { if (!pal || e.pointerId !== pal.id) return; pal = null; Z.classList.remove('on'); }; Z.addEventListener('pointerup', fin); Z.addEventListener('pointercancel', fin);
    { const b = rs.dri; let q = null; const RD = 34, toca = () => { if (!q || q.ya) return; q.ya = true; Mando.boton('dri', true); };
      b.addEventListener('pointerdown', e => { e.preventDefault(); e.stopPropagation(); if (e.pointerType !== 'mouse') M.ult = 'dedo'; try { b.setPointerCapture(e.pointerId); } catch {} b.classList.add('ya'); if (UI.k !== 'bola' || e.pointerType === 'mouse') { Mando.boton('dri', true); return; } q = { id: e.pointerId, x: e.clientX, y: e.clientY, lee: Pa.lector(), t: setTimeout(toca, 150) }; });
      b.addEventListener('pointermove', e => { if (!q || e.pointerId !== q.id) return; let dx = e.clientX - q.x, dy = e.clientY - q.y; const d = Math.hypot(dx, dy); if (d > 15 && !q.ya) { q.ya = true; clearTimeout(q.t); } if (d > RD * 1.35) { const k = (d - RD * 1.35) / d; q.x += dx * k; q.y += dy * k; dx -= dx * k; dy -= dy * k; } const m = Math.min(1, Math.hypot(dx, dy) / RD), n = Math.hypot(dx, dy) || 1; q.mx = dx / n * m; q.my = -dy / n * m; if (q.ya) q.lee(q.mx, q.my, performance.now()); });
      const fin = e => { b.classList.remove('ya'); if (!q || e.pointerId !== q.id) return; clearTimeout(q.t); if (e.type === 'pointerup' && !q.ya) toca(); else q.lee(0, 0, performance.now()); q = null; }; b.addEventListener('pointerup', fin); b.addEventListener('pointercancel', fin); b.addEventListener('contextmenu', e => e.preventDefault()); M.arrastra = () => { if (q && q.ya && q.mx !== undefined) q.lee(q.mx, q.my, performance.now()); }; }
    for (const n in rs) { if (n === 'dri') continue; const b = rs[n]; b.addEventListener('pointerdown', e => { e.preventDefault(); e.stopPropagation(); if (e.pointerType !== 'mouse') M.ult = 'dedo'; try { b.setPointerCapture(e.pointerId); } catch {} b.classList.add('ya'); Mando.boton(n, true); }); const s = e => { if (!b.classList.contains('ya')) return; b.classList.remove('ya'); Mando.boton(n, false); }; b.addEventListener('pointerup', s); b.addEventListener('pointercancel', s); b.addEventListener('contextmenu', e => e.preventDefault()); }
    const T = { ' ': 'tiro', e: 'pase', q: 'dri', f: 'pan' }; const libreT = e => !e.ctrlKey && !e.metaKey && !e.altKey && !/^(INPUT|SELECT|TEXTAREA)$/.test(document.activeElement?.tagName || '');
    addEventListener('keydown', e => { const k = e.key.toLowerCase(); if (!libreT(e) || !Pa.on || UI.modo !== 'juego') return; if (Pa.repe && (k === ' ' || k === 'enter')) { e.preventDefault(); TV.saltaRepe(); return; } if (/^(w|a|s|d|shift|arrow.*)$/.test(k)) { M.ult = 'pc'; UI.pinta?.(); M.teclas.add(k); if (k.startsWith('arrow')) e.preventDefault(); } else if (/^[ijkl]$/.test(k)) { M.ult = 'pc'; M.dedos.add(k); } else if (T[k]) { e.preventDefault(); M.ult = 'pc'; if (e.repeat) return; if (document.activeElement?.blur) document.activeElement.blur(); rs[T[k]].classList.add('ya'); Mando.boton(T[k], true); } });
    addEventListener('keyup', e => { const k = e.key.toLowerCase(); M.teclas.delete(k); M.dedos.delete(k); if (T[k] && rs[T[k]].classList.contains('ya')) { rs[T[k]].classList.remove('ya'); Mando.boton(T[k], false); } }); addEventListener('blur', () => { M.teclas.clear(); M.dedos.clear(); });
  };
  Mando.pads = () => {}; // lo lee control.js
}
