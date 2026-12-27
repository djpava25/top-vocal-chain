// La bola: vuelo, piso, aro, tablero y malla. Todo a paso fijo, para que lo que se calcula antes de soltarla sea lo que pasa.
const Bola = { p: V(0, 1, 0), v: V(), w: V(), est: 'muerta', due: null, ult: null, dentro: false };
{
  const G = 9.81, H = 1 / 240, RR = ARO_R + .009, RT = .009, R = BOLA_R; Bola.G = G; Bola.H = H;
  const MR = [.142, .1277, .1316, .153, .1879, .2183, .2335], anchoM = y => { const t = clamp((y - 2.592) / .073, 0, 5.999), i = Math.floor(t); return lerp(MR[i], MR[i + 1], t - i); }; // qué tan ancha es la malla a cada altura
  const nuevo = () => ({ x: 0, y: 0, z: 0, vx: 0, vy: 0, vz: 0, aro: 0, tab: 0, piso: 0, paso: 0, malla: 0, ha: -9, ht: -9 });
  // un paso. s: estado; t: tiempo. Marca lo que tocó: aro (golpe), tab, piso; paso: 1 si cruzó el aro hacia abajo por dentro
  const da = Bola.da = (s, h) => {
    s.aro = s.tab = s.piso = 0; const y0 = s.y; s.vy -= G * h; s.x += s.vx * h; s.y += s.vy * h; s.z += s.vz * h; const L = s.x < 0 ? -1 : 1, ax = L * ARO_X, dx = s.x - ax, dz = s.z, rh = Math.hypot(dx, dz);
    if (s.y > 2.5 && s.y < 4.3 && Math.abs(s.x) > 11.6 && Math.abs(s.z) < 1.2) {
      // aro: un círculo de tubo fino
      if (rh > 1e-4) { const cx = dx / rh * RR, cz = dz / rh * RR, qx = dx - cx, qy = s.y - ARO_Y, qz = dz - cz, d = Math.hypot(qx, qy, qz); if (d < R + RT && d > 1e-5) { const nx = qx / d, ny = qy / d, nz = qz / d, vn = s.vx * nx + s.vy * ny + s.vz * nz; const pe = R + RT - d; s.x += nx * pe; s.y += ny * pe; s.z += nz * pe; if (vn < 0) { const e = vn < -2.2 ? .52 : .38; s.vx -= (1 + e) * vn * nx; s.vy -= (1 + e) * vn * ny; s.vz -= (1 + e) * vn * nz; s.vx *= .985; s.vz *= .985; s.aro = -vn; } } }
      // tablero: caja fina
      const bx = L * (s.x - L * TAB_X); if (s.y > 2.83 && s.y < 4.02 && Math.abs(s.z) < .97 && bx > -R && bx < .10 && L * s.vx > 0) { s.x = L * (TAB_X - R); s.vx *= -.66; s.vy *= .97; s.vz *= .97; s.tab = Math.abs(s.vx); }
      else if (s.y > 2.83 && s.y < 4.02 && Math.abs(s.z) < .97 && bx > .05 && bx < .04 + R && L * s.vx < 0) { s.x = L * (TAB_X + .04 + R); s.vx *= -.5; s.tab = Math.abs(s.vx); } // por la parte de atrás
      // herraje entre el aro y el tablero
      if (Math.abs(s.z) < .07 + R * .7 && s.y < ARO_Y + R * .8 && s.y > ARO_Y - .1 && bx > -.15 - R * .3 && bx < .02) { s.x = L * (TAB_X - .15 - R * .3); if (L * s.vx > 0) s.vx *= -.4; }
      // cruza el plano del aro de arriba para abajo
      if (y0 >= ARO_Y && s.y < ARO_Y && rh < ARO_R - .02) { s.paso = 1; s.malla = .30; }
    }
    if (s.malla > 0) { s.malla = s.y < 2.50 ? 0 : s.malla - h; if (s.vy < -2.6) s.vy += (-2.6 - s.vy) * Math.min(1, 13 * h); const ex = rh - Math.max(.006, anchoM(s.y) - R); if (ex > 0 && rh > 1e-4 && s.y > 2.5) { const nx = dx / rh, nz = dz / rh, vr = s.vx * nx + s.vz * nz, f = Math.max(0, vr > 0 ? 1000 * ex + 22 * vr : 350 * ex + 42 * vr) * h; s.vx -= nx * f; s.vz -= nz * f; } const k = Math.exp(-3.5 * h); s.vx *= k; s.vz *= k; } // el tejido estira, frena la bola y la suelta casi derecha para abajo
    if (s.y < R) { s.y = R; if (s.vy < 0) { s.piso = -s.vy; s.vy *= -(s.vy < -.8 ? .775 : 0); s.vx *= .93; s.vz *= .93; } if (Math.abs(s.vy) < .3) { s.vx *= 1 - .9 * h; s.vz *= 1 - .9 * h; } }
    return s;
  };
  // corre el tiro antes de tiempo. Devuelve si entra, si toca y por dónde baja
  const q = nuevo(); Bola.simula = (p, v, tm = 3.2) => { Object.assign(q, { x: p.x, y: p.y, z: p.z, vx: v.x, vy: v.y, vz: v.z, paso: 0, malla: 0 }); const r = { entra: false, t: 0, toca: 0, tab: 0, cae: V(), tc: 0, tr: 0 }; let sube = false; for (let i = 0; i * H < tm; i++) { da(q, H); if (q.aro) { r.toca++; if (!r.tr) r.tr = i * H; } if (q.tab) { r.tab++; if (!r.tr) r.tr = i * H; } if (q.paso) { r.entra = true; r.t = i * H; r.cae.set(q.x, 1, q.z); r.tc = r.t + .35; return r; } if (q.vy < 0 && q.y < 2.45) { r.t = i * H; r.cae.set(q.x + q.vx * .12, 2.45, q.z + q.vz * .12); r.tc = r.t; return r; } } r.t = tm; return r; };
  // velocidad para ir de p a m saliendo con el ángulo a (radianes)
  const vel = Bola.velA = (p, m, a, o = V()) => { const dx = m.x - p.x, dz = m.z - p.z, d = Math.hypot(dx, dz) || .001, dy = m.y - p.y, k = d * Math.tan(a) - dy; if (k <= .01) return null; const v = Math.sqrt(G * d * d / (2 * Math.cos(a) ** 2 * k)); return o.set(dx / d * v * Math.cos(a), v * Math.sin(a), dz / d * v * Math.cos(a)); };
  // de tablero: a qué altura y con qué fuerza tiene que darle al cristal para que, al devolverse, caiga por el centro del aro.
  // alto: altura preferida del toque; corto/lado: cuánto se quiere fallar
  Bola.deTabla = (p, L, entra = true, { alto = 3.50, malo = .5 } = {}) => {
    const xb = TAB_X - R, px = L * p.x; if (px > xb - .06) return null; const v = V(), C = []; let peor = null;
    for (let k = 0; k < (entra ? 2 : 10); k++) {
      const co = entra ? rnd(-.018, .03) : (rnd() < .6 ? 1 : -1) * rnd(.15, .24 + malo * .12), la = entra ? rnd(-.025, .025) : (rnd() < .5 ? 1 : -1) * rnd(.02, .12 + malo * .16), dr = xb - ARO_X + co; C.length = 0; if (dr < .03) continue;
      for (let T = .20; T < 1.2; T += .02) { const vx = (xb - px) / T, t2 = dr / (.66 * vx); if (vx < .45 || t2 > .85) continue; const a = T / (.97 * t2), yb = (p.y + .5 * G * T * T + a * (ARO_Y + .5 * G * t2 * t2)) / (1 + a), vc = (ARO_Y - yb + .5 * G * t2 * t2) / (.97 * t2); if (yb < 3.20 || yb > 3.90) continue; C.push({ c: Math.abs(yb - alto) + Math.max(0, vx - 2.4) * .10 + Math.abs(vc) * .03, T, t2, vx, vy: vc + G * T, yb }); }
      C.sort((a, b) => a.c - b.c); for (const q_ of C.slice(0, 9)) { v.set(L * q_.vx, q_.vy, (la - p.z) / (q_.T + .97 * q_.t2)); const r = Bola.simula(p, v); r.v = v.clone(); r.yb = q_.yb; if (entra ? r.entra && !r.toca && r.tab === 1 : !r.entra && r.toca && r.tab) return r; if (entra && r.entra && !peor) peor = r; } }
    return peor; };
  // busca una salida que dé el resultado que tocó. tipo: 'limpio', 'aro', 'tabla'
  Bola.apunta = (p, L, entra, { tipo = null, malo = .5, ang = null } = {}) => {
    const d = Math.hypot(L * ARO_X - p.x, p.z), a0 = ang ?? (d < 1.6 ? 66 : d < 3 ? 60 : d < 6 ? 54 : d < 8 ? 50 : d < 11 ? 47 : 45) * RAD; const m = V(), v = V(); let mejor = null;
    const ux = (L * ARO_X - p.x) / (d || 1), uz = -p.z / (d || 1); if (tipo === 'tabla') { const r = Bola.deTabla(p, L, entra, { malo, alto: d < 2 ? 3.42 + .34 * Math.random() ** 1.5 : rnd(3.36, 3.48) }); if (r) return r; tipo = null; }
    for (let i = 0; i < 70; i++) {
      const a = a0 + rnd(-.035, .035); let f, l; // f: largo (+) o corto (-), l: de lado
      if (entra) { const s = tipo === 'limpio' ? .035 : tipo === 'aro' ? .15 : (i < 8 ? .05 : .11); f = rnd(-s, s) + .012; l = rnd(-s, s) * .75; } else { const an = rnd(6.283), k = lerp(.17, .34, malo) * rnd(.75, 1.25); f = Math.cos(an) * k * 1.15; l = Math.sin(an) * k * .85; if (d < 2) { f *= .8; l *= .8; } }
      m.set(L * ARO_X + ux * f - uz * l, ARO_Y + .02, uz * f + ux * l); if (!vel(p, m, a, v)) { const T = .5; v.set((m.x - p.x) / T, (ARO_Y + .35 - p.y + .5 * G * T * T) / T, (m.z - p.z) / T); }
      const r = Bola.simula(p, v); if (r.entra === entra && (entra || r.toca || r.tab || i > 40)) { r.v = v.clone(); return r; } mejor = mejor || { ...r, v: v.clone() };
    } return mejor;
  };
  /* ---------- la bola del partido ---------- */
  const s = nuevo(); let ac = 0; Bola.s = s; Bola.ev = null; // ev(tipo, fuerza)
  Bola.lanza = (p, v, giro) => { Bola.est = 'aire'; Bola.due = null; s.x = p.x; s.y = p.y; s.z = p.z; s.vx = v.x; s.vy = v.y; s.vz = v.z; s.paso = 0; s.malla = 0; ac = 0; Bola.p.copy(p); Bola.v.copy(v); Bola.dentro = false; if (giro) Bola.w.copy(giro); else Bola.w.set(v.z, 0, -v.x).normalize().multiplyScalar(-12); };
  Bola.vuela = dt => { ac += dt; while (ac >= H) { ac -= H; da(s, H); const A = Arena.aros[s.x < 0 ? 0 : 1]; if (s.aro > .25) { Bola.ev?.('aro', s.aro); Arena.sacude(A, s.aro * .55, s.aro * .3); Bola.w.multiplyScalar(-.4); } if (s.tab) { Bola.ev?.('tabla', s.tab); Arena.sacude(A, 0, s.tab * .9); } if (s.piso > .4) { Bola.ev?.('pique', s.piso); Bola.w.set(s.vz, 0, -s.vx).multiplyScalar(1 / R); } if (s.paso) { s.paso = 0; Bola.dentro = true; Bola.ev?.('entra', Math.hypot(s.vx, s.vy, s.vz)); } if (Bola.est !== 'aire') return; } Bola.p.set(s.x + s.vx * ac, Math.max(R, s.y + s.vy * ac), s.z + s.vz * ac); Bola.v.set(s.vx, s.vy, s.vz); };
  // dónde estará dentro de t segundos (sin contar a nadie)
  Bola.futuro = (t, o = V()) => { Object.assign(q, s); q.paso = 0; const n = Math.round(t / H / 4); for (let i = 0; i < n; i++) da(q, H * 4); return o.set(q.x, q.y, q.z); };
  // cuándo y dónde baja a la altura h
  Bola.cae = (h, tm = 2.5) => { Object.assign(q, s); q.paso = 0; for (let i = 0; i * H * 2 < tm; i++) { da(q, H * 2); if (q.vy < 0 && q.y < h) return { t: i * H * 2, x: q.x, z: q.z }; } return { t: tm, x: q.x, z: q.z }; };
  const qd = new THREE.Quaternion(), ej = V(); Bola.gira = dt => { const w = Bola.w.length(); if (w > .01) { ej.copy(Bola.w).multiplyScalar(1 / w); qd.setFromAxisAngle(ej, w * dt); Fx.bola.quaternion.premultiply(qd); } };
}
