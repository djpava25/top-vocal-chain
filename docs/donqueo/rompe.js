// El rompetobillos: amague, dos veces entre las piernas, arrancada bajito, paso atrás cruzando, y se lo queda mirando.
// El drible lleva la bola y las manos (movs.js); aquí van el recorrido, los pies, la cadera, el que lo cuida y el botón.
const Rompe = window.Rompe = {};
{
  const V = () => new THREE.Vector3(), v = V(), w_ = V();
  const sube = (a, b, t) => smooth(clamp((t - a) / (b - a)));
  const PASOS = ['rp1', 'rp2', 'rp3', 'rp4', 'rp5'], MIRADA = 1.35, ESPERA = 9;

  /* ---------- Los cinco golpes de bola (mismo formato que los demás dribles) ---------- */
  const fin = [1, -.36, .82, .31, -1, -.2, .98, 0], fin1 = [1, .36, .82, .31, 1, .2, .98, 0], C = [[0, 0, 0, 0, 0, 0], [1, 0, 0, 0, 0, 0]], P4 = [.28, -.1, .28, .1];
  const piernas = d => ({ n: 'Rompetobillos', d, cambia: 1, b: [[.22, .36, .52, .06, 1, .55, .78, -.2], [.50, -.02, 0, .02, 0], [.76, -.40, .46, .02, -1, -.6, .64, -.4], fin], c: C, p: P4 });
  Object.assign(Pa.MV, {
    rp1: { n: 'Rompetobillos', d: .46, b: [[.32, .66, .74, .14, 1, .40, .88, -.20], [.68, .54, 0, .24, 0], fin1], c: C, p: P4 },
    rp2: piernas(.32), rp3: piernas(.32),
    rp4: { n: 'Rompetobillos', d: .52, b: [[.20, .50, .66, .12, 1, .35, .80, -.45], [.48, .60, 0, .74, 0], [.76, .50, .58, .58, 1, .30, .90, .30], fin1], c: C, p: P4 },
    rp5: { n: 'Rompetobillos', d: .54, cambia: 1, b: [[.18, .40, .52, .32, 1, .50, .80, .20], [.46, -.02, 0, .04, 0], [.72, -.34, .52, .02, -1, -.55, .72, -.40], fin], c: C, p: P4 },
  });

  /* ---------- El recorrido, medido en «golpes»: 0 a 5 (u: hacia la mano que la trae, w: hacia el aro) ---------- */
  // curva suave por los puntos, sin pararse en cada uno
  const pista = K => (t, c) => {
    const n = K.length - 1; if (t <= K[0][0]) return K[0][c]; if (t >= K[n][0]) return K[n][c]; let i = 0; while (t > K[i + 1][0]) i++;
    const a = K[i], b = K[i + 1], h = b[0] - a[0], m = k => k <= 0 || k >= n ? 0 : (K[k][c] - K[k - 1][c]) * (K[k + 1][c] - K[k][c]) <= 0 ? 0 : (K[k + 1][c] - K[k - 1][c]) / (K[k + 1][0] - K[k - 1][0]);
    const x = (t - a[0]) / h, x2 = x * x, x3 = x2 * x; return a[c] * (2 * x3 - 3 * x2 + 1) + m(i) * h * (x3 - 2 * x2 + x) + b[c] * (3 * x2 - 2 * x3) + m(i + 1) * h * (x3 - x2);
  };
  const RAIZ = pista([[0, 0, 0], [.45, -.05, .01], [.9, -.10, .03], [1.6, 0, .07], [2.4, .02, .10], [3.0, .12, .16], [3.75, 1.22, .60], [4.05, 1.42, .70], [4.45, 1.25, .28], [4.8, 1.03, -.30], [5, .96, -.40]]);
  // cuerpo: bajarse, doblarse, ladearse (hacia la mano), torcer el pecho, virar entero hacia la mano
  const CUERPO = pista([[0, .07, .22, 0, 0, 0], [.5, .14, .36, .10, .16, .06], [1.0, .15, .34, .04, .02, 0], [1.6, .23, .50, -.08, -.14, -.10], [2.0, .18, .46, 0, 0, 0], [2.6, .25, .52, .06, .14, .08], [3.0, .25, .56, -.04, .04, .10], [3.5, .31, .66, .20, .24, .55], [4.05, .28, .46, -.12, .08, .46], [4.45, .10, .14, -.04, -.08, -.04], [4.75, .23, .24, 0, 0, -.06], [5, .17, .16, 0, 0, 0]]);
  const PIE1 = pista([[0, .30, .12], [.9, .34, .14], [2.0, .36, .18], [2.9, .40, .22], [3.1, .44, .26], [3.7, 1.84, .92], [4.15, 1.84, .92], [4.75, 1.34, -.12], [5, 1.32, -.14]]); // el del lado de la mano
  const PIE2 = pista([[0, -.30, -.08], [.4, -.30, -.08], [.8, -.46, -.02], [1.5, -.36, -.10], [3.05, -.34, -.12], [3.45, .08, .02], [3.75, .66, .14], [4.05, .90, .18], [4.2, .86, .14], [4.8, .60, -.68], [5, .60, -.66]]);
  const arco = (t, L) => { let y = 0; for (const [a, b, h] of L) if (t > a && t < b) y += h * Math.sin(Math.PI * (t - a) / (b - a)); return y; };
  const SUBE1 = [[3.1, 3.7, .17], [4.15, 4.75, .13]], SUBE2 = [[.4, .8, .05], [3.15, 3.75, .04], [4.2, 4.8, .14]], AIRE = [[4.2, 4.75, .07]];

  // de la jugada a la cancha
  const enCancha = (g, u, w) => { const a = g.s * u * g.k, b = w < 0 ? w * g.kw : w; return [g.x0 + g.rx * a + g.fx * b, g.z0 + g.rz * a + g.fz * b]; };

  /* ---------- Pisar bien: la rodilla va hacia la punta, el pie pisa plano y el tobillo no se dobla más de lo que da ---------- */
  const eu = new THREE.Euler(), qp = new THREE.Quaternion(), pt = V(), RAD = Math.PI / 180, gira = a => Math.atan2(Math.sin(a), Math.cos(a));
  const SUELA = [[.055, -.10, -.06], [-.055, -.10, -.06], [.065, -.10, .13], [-.065, -.10, .13], [0, -.092, .19]];
  // S: pie; (x, y, z): dónde va el tobillo, en su cuerpo; yaw: hacia dónde apunta; aire: cuánto va levantado
  const pisa = (P, S, x, y, z, yaw, w = 1, aire = 0) => {
    const mu = Jug.BI['muslo' + S] * 3, pi = Jug.BI['pierna' + S] * 3, pe = Jug.BI['pie' + S], X = P.GP, Q = P.GQ, hx = X[mu], hy = X[mu + 1], hz = X[mu + 2];
    const l1 = Math.hypot(X[pi] - hx, X[pi + 1] - hy, X[pi + 2] - hz), l2 = Math.hypot(X[pe * 3] - X[pi], X[pe * 3 + 1] - X[pi + 1], X[pe * 3 + 2] - X[pi + 2]);
    const fx = Math.sin(yaw), fz = Math.cos(yaw), lx = fz, lz = -fx, abre = S === 'L' ? .22 : -.22, kx = fx + lx * abre, kz = fz + lz * abre;
    let yy = y;
    for (let i = 0; i < 3; i++) {
      let ux = x - hx, uy = yy - hy, uz = z - hz, D = Math.hypot(ux, uy, uz); ux /= D; uy /= D; uz /= D; D = clamp(D, .15, (l1 + l2) * .997);
      const k = kx * ux + kz * uz; let px = kx - k * ux, py = -k * uy, pz = kz - k * uz; const n = Math.hypot(px, py, pz) || 1; px /= n; py /= n; pz /= n;
      const a = (l1 * l1 - l2 * l2 + D * D) / (2 * D), h = Math.sqrt(Math.max(l1 * l1 - a * a, 1e-6));
      const ex = ux * (a - D) + px * h, ey = uy * (a - D) + py * h, ez = uz * (a - D) + pz * h, m = Math.hypot(ex, ey, ez) || 1; // la espinilla, del tobillo a la rodilla
      const d = Math.atan2((ex * fx + ez * fz) / m, ey / m), lado = Math.asin(clamp((ex * lx + ez * lz) / m, -1, 1));
      let alza = d > 28 * RAD ? d - 28 * RAD : d < -28 * RAD ? d + 28 * RAD : 0; // talón arriba (o punta arriba) para que el tobillo no se quiebre
      alza = clamp(clamp(lerp(alza, Math.max(alza, 18 * RAD), aire), d - 30 * RAD, d + 40 * RAD), -1.1, .9); // en el aire la punta cae, sin pasarse
      eu.set(alza, yaw, -Math.sign(lado) * clamp(Math.abs(lado) - 14 * RAD, 0, 22 * RAD), 'YXZ'); qp.setFromEuler(eu);
      let bajo = 0; for (const [a_, b_, c_] of SUELA) bajo = Math.min(bajo, pt.set(a_, b_, c_).applyQuaternion(qp).y);
      yy = Math.max(y, .006 - bajo);
    }
    X[pi] = hx + kx * .5; X[pi + 1] = hy; X[pi + 2] = hz + kz * .5; // la rodilla se dobla para donde mira el pie
    Q[pe * 4] = qp.x; Q[pe * 4 + 1] = qp.y; Q[pe * 4 + 2] = qp.z; Q[pe * 4 + 3] = qp.w;
    P.pierna(S, x, yy, z, w);
  };

  // no deja el tobillo doblado más de lo normal, sin mover la pierna
  const qe = new THREE.Quaternion(), qs = new THREE.Quaternion(), qd = new THREE.Quaternion();
  const tobillo = (P, S) => {
    const pi = Jug.BI['pierna' + S], pe = Jug.BI['pie' + S], G = P.GQ, X = P.GP;
    qe.fromArray(G, pe * 4); pt.set(X[pi * 3] - X[pe * 3], X[pi * 3 + 1] - X[pe * 3 + 1], X[pi * 3 + 2] - X[pe * 3 + 2]).normalize().applyQuaternion(qd.copy(qe).invert());
    const d = Math.atan2(pt.z, pt.y), lado = Math.asin(clamp(pt.x, -1, 1)), de = d > 30 * RAD ? d - 30 * RAD : d < -32 * RAD ? d + 32 * RAD : 0, dl = Math.sign(lado) * Math.max(0, Math.abs(lado) - 16 * RAD);
    if (!de && !dl) return; eu.set(de, 0, -dl, 'XYZ'); qe.multiply(qd.setFromEuler(eu)); qe.toArray(G, pe * 4);
    qs.fromArray(G, pi * 4).invert().multiply(qe).toArray(P.pose.q, pe * 4); P.fk();
  };

  /* ---------- El que lo cuida desliza: un pie primero y el otro detrás, sin cruzarlos ---------- */
  const capaDef = (o, d, P) => {
    const dt = P.dt_ || 1 / 60, rot = P.g.rotation.y, c = Math.cos(rot), sn = Math.sin(rot), E = P.esc, rapido = Math.hypot(o.vx, o.vz);
    d.w = Math.min(1, (d.w || 0) + dt / .14); const w = d.wa = smooth(d.w);
    if (!d.pies) d.pies = Object.fromEntries(['L', 'R'].map(S => { const q = P.aMundo(P.junta('pie' + S, V())); return [S, { x: q.x, z: q.z, t: 1, x0: q.x, z0: q.z, x1: q.x, z1: q.z, dur: .15, yaw: rot }]; }));
    const quiere = (S, adel) => { const k = S === 'L' ? .36 : -.36, f = S === 'L' ? .10 : -.08; return [o.x + (c * k + sn * f) * E + o.vx * adel, o.z + (-sn * k + c * f) * E + o.vz * adel]; };
    let pide = null, falta = .15, enAire = 0;
    for (const S of ['L', 'R']) { const p = d.pies[S]; if (p.t < 1) { p.t = Math.min(1, p.t + dt / p.dur); const u = smooth(p.t); p.x = lerp(p.x0, p.x1, u); p.z = lerp(p.z0, p.z1, u); if (p.t < .65) enAire++; } }
    for (const S of ['L', 'R']) { const p = d.pies[S]; if (p.t < 1) continue; const [x, z] = quiere(S, .06), m = Math.hypot(x - p.x, z - p.z); if (m > falta && (!enAire || m > .55)) { falta = m; pide = S; } }
    if (pide) { const p = d.pies[pide]; p.dur = clamp(.19 - rapido * .018, .11, .19); const [x, z] = quiere(pide, p.dur * .8); p.x0 = p.x; p.z0 = p.z; p.x1 = x; p.z1 = z; p.t = 0; }
    P.pose.p[1] -= .07 * w; P.fk();
    const lateral = o.vx * c - o.vz * sn, voltea = clamp(lateral / 3, -1, 1) * 26 * RAD;
    for (const S of ['L', 'R']) {
      const p = d.pies[S], vuela = p.t < 1 ? Math.sin(Math.PI * p.t) : 0, meta = rot + voltea + (S === 'L' ? 14 : -14) * RAD;
      p.yaw += gira(meta - p.yaw) * (1 - Math.exp(-dt * (p.t < 1 ? 18 : 2))); p.yaw = meta + clamp(gira(p.yaw - meta), -.6, .6);
      const q = P.aCuerpo(V().set(p.x, P.g.position.y, p.z)), u = p.u = [q.x, .106 + .06 * vuela, q.z, gira(p.yaw - rot), vuela * .7]; pisa(P, S, u[0], u[1], u[2], u[3], w, u[4]);
    }
  };
  const viste = o => {
    const P = o.P, d = o.gd, antes = P.encima;
    const capa_ = P_ => {
      antes?.(P_); if (o.gd === d) return capaDef(o, d, P_);
      // se cayó o se le fue: los pies sueltan la posición poco a poco, sin brinco
      d.wa = (d.wa || 0) - (P.dt_ || 1 / 60) / .2;
      if (d.wa > 0 && d.pies) { const w = smooth(d.wa); P.pose.p[1] -= .07 * w; P.fk(); for (const S of ['L', 'R']) { const u = d.pies[S].u; if (u) pisa(P_, S, u[0], u[1], u[2], u[3], w, u[4]); } return; }
      if (P.encima === capa_) P.encima = antes || null; if (o.a?.n !== 'rompeCae') P.pisar = true;
    };
    P.encima = capa_; P.pisar = false;
  };

  /* ---------- En los dribles de siempre: el que dribla y el que lo marca también pisan bien ---------- */
  const acomoda = (P, S, w) => {
    const mu = Jug.BI['muslo' + S] * 3, pe = Jug.BI['pie' + S], X = P.GP, x = X[pe * 3], y = X[pe * 3 + 1], z = X[pe * 3 + 2]; if (y > .34) return; // en el aire se deja como está
    qe.fromArray(P.GQ, pe * 4); pt.set(0, 0, 1).applyQuaternion(qe);
    const tiene = Math.atan2(pt.x, pt.z), sale = clamp((x - X[mu]) * 1.6, -.8, .8); // la punta se abre hacia donde va la pierna
    pisa(P, S, x, y, z, sale + clamp(gira(tiene - sale), -.35, .35), w, clamp((y - .12) / .15));
  };
  Rompe.cuida = (j, P) => {
    const dt = Pa._dt || 1 / 60, h = Bola.due;
    const va = Pa.on && Pa.fase === 'juego' && Bola.est === 'dribla' && h && !j.gn && !j.gd && !j.a && !(j.piso > 0) && !(j.alt > .02) && !(P.ac && !P.ac.capa) && (h === j || j.eq !== h.eq && Math.hypot(j.x - h.x, j.z - h.z) < 2.6);
    j.pw = clamp((j.pw || 0) + (va ? dt / .15 : -dt / .2)); const w = smooth(j.pw) * (1 - smooth((P.v - 3) / 1.5)); // corriendo duro manda la carrera
    if (w > .001) { acomoda(P, 'L', w); acomoda(P, 'R', w); }
  };

  /* ---------- Empezar ---------- */
  const listo = j => j && Pa.on && !Pa.pausa && !Pa.repe && Pa.fase === 'juego' && !Pa.c.auto && Bola.due === j && Pa.libre(j) && !j.gn && !j.gira && !(j.ret > 0) && !(j.piso > 0) && !j.saca && Pa.lado(j.eq) * j.x > .6 && Pa.dAro(j) > 3.2;
  Rompe.puede = j => listo(j) && !((j.rompeT || -99) > Pa.reloj - ESPERA);
  Rompe.hazlo = j => {
    if (!Rompe.puede(j)) return false; if (j.mv && j.mv.va && j.mv.u < .7) return false; if (Bola.est === 'mano') Pa.pica(j); if (Bola.est !== 'dribla' || !j.dr) return false;
    j.mv = null;
    const l = Pa.lado(j.eq), a0 = angDe(l * ARO_X - j.x, -j.z), fx = Math.sin(a0), fz = Math.cos(a0), E = j.P.esc;
    const g = j.gn = { t: 0, i: 0, tau: 0, lanzado: false, te: 0, w: 0, sale: false, ocupa: true, s: j.dr.s1, a0, ang: a0, fx, fz, rx: -fz, rz: fx, x0: j.x, z0: j.z, u: 0, v: 0, k: 1, kw: 1, E, def: null, pie: {} };
    // que el paso no lo saque de la cancha: si no cabe, abre menos
    const cabe = () => [[1.84, .92], [1.42, .70], [.96, -.66]].every(([u, w]) => { const [x, z] = enCancha(g, u * E, w * E); return Math.abs(z) < CZ - .35 && l * x > .45; });
    while (g.k > .25 && !cabe()) g.k -= .15; while (g.kw > .15 && !cabe()) g.kw -= .17;
    if (!Pa.drible(j, 'rp1')) { j.gn = null; return false; } g.lanzado = true;
    j.rompeT = Pa.reloj; j.gelT = Pa.reloj + 2.6; j.tc = Pa.reloj + 2.2; j.yaw = j.yv = 0; j.P.pisar = false;
    const antes = j.P.encima; g.capa = P => { antes?.(P); capa(j, P); }; g.antes = antes; j.P.encima = g.capa;
    // el que lo cuida: el más cercano que tenga por delante
    let q = null, m = 2.9; for (const o of Pa.eq[1 - j.eq].J) { if (o.piso > 0 || o.alt > .05 || !Pa.libre(o)) continue; const dx = o.x - j.x, dz = o.z - j.z, d = Math.hypot(dx, dz); if (d < m && dx * fx + dz * fz > -.25) { m = d; q = o; } }
    if (q) { const dx = q.x - j.x, dz = q.z - j.z; g.def = q; q.gd = { h: j, u0: (dx * g.rx + dz * g.rz) * g.s / E, w0: clamp((dx * fx + dz * fz) / E, .95, 1.6), decidido: false }; q.tr = Pa.reloj + 2.6; q.brin = 0; q.manos = 0; viste(q); }
    UI.dato?.('Rompetobillos', '#ffd23a', j); Pa.ev('arranca', { j });
    return true;
  };

  const suelta = j => { const g = j.gn; if (!g) return; if (j.P.encima === g.capa) j.P.encima = g.antes || null; j.P.pisar = true; j.pro = 0; j.gn = null; if (g.def?.gd?.h === j) g.def.gd = null; };
  const sal = j => { const g = j.gn; if (g.sale) return; g.sale = true; g.ocupa = false; if (g.def?.gd && !g.def.gd.decidido) g.def.gd = null; };
  Rompe.corta = j => { if (j?.gn) suelta(j); };

  /* ---------- Cada cuadro, antes de mover al jugador (partido.js). Devuelve true si el recorrido lo pone la jugada ---------- */
  Rompe.paso = (j, dt) => j.gn ? pasoBola(j, dt) : j.gd ? pasoDef(j, dt) : false;

  const pasoBola = (j, dt) => {
    const g = j.gn; if (!Pa.on || j.piso > 0 || j.gira) { suelta(j); return false; }
    if (!g.sale && (Bola.due !== j || Pa.fase !== 'juego' || j.a)) sal(j);
    g.t += dt; g.w = g.sale ? g.w - dt / (j.a ? .12 : .24) : Math.min(1, g.w + dt / .12);
    if (g.sale) { if (g.w <= 0) suelta(j); return false; }
    if (g.i < 5) {
      if (!j.mv) {
        if (g.lanzado) { g.i++; g.lanzado = false; }
        if (g.i < 5) { if (Pa.drible(j, PASOS[g.i])) g.lanzado = true; else { sal(j); return false; } }
      }
      g.tau = Math.max(g.tau, g.i < 5 ? g.i + (j.mv && j.mv.va ? clamp(j.mv.u) : 0) : 5);
      if (g.t > 4) { sal(j); return false; }
    }
    if (g.i >= 5) { // la mirada: se queda con la bola en las dos manos viéndolo en el piso
      if (g.ocupa) { g.ocupa = false; Bola.est = 'mano'; j.dr = j.mv = null; j.tb = 0; j.pro = -g.s; }
      g.te += dt; g.tau = 5;
      if (g.te > MIRADA || Bola.est !== 'mano' || g.te > .12 && Mando.mag > .35) { sal(j); return false; }
    }
    // el recorrido, por diferencias: así los empujones del otro se respetan
    const u = RAIZ(g.tau, 1) * g.E, w0 = RAIZ(g.tau, 2) * g.E, w = w0 < 0 ? w0 * g.kw : w0, du = (u - g.u) * g.s * g.k, dw = w - g.v; g.u = u; g.v = w;
    j.vx = (g.rx * du + g.fx * dw) / Math.max(dt, .004); j.vz = (g.rz * du + g.fz * dw) / Math.max(dt, .004);
    g.ang = g.a0 - g.s * CUERPO(g.tau, 5);
    return true;
  };

  /* ---------- El que lo cuida: muerde el amague, se va con la arrancada y en el paso atrás sigue de largo ---------- */
  const pasoDef = (o, dt) => {
    const d = o.gd, j = d.h, g = j.gn; if (!g || g.sale && !d.decidido || o.piso > 0 || !Pa.libre(o) || Pa.fase !== 'juego') { o.gd = null; return false; }
    const t = g.tau, K = d.K || (d.K = pista([[0, d.u0, d.w0], [.7, .20, 1.10], [1.6, -.24, 1.08], [2.4, .18, 1.08], [3.0, .08, 1.05], [3.75, .92, 1.62], [4.1, 1.55, 1.40], [4.6, 2.00, 1.02]]));
    const [x, z] = enCancha(g, K(t, 1) * g.E, K(t, 2) * g.E), dx = x - o.x, dz = z - o.z, m = Math.hypot(dx, dz), vm = Math.min(t > 3.05 ? 4.8 : 3.2, m * 9);
    o.vx = m > .02 ? dx / m * vm : 0; o.vz = m > .02 ? dz / m * vm : 0; o.mir = j; o.corre = false; o.bajo = true; o.lag = 0; o.tr = Math.max(o.tr || 0, Pa.reloj + .5);
    if (!d.decidido && t >= 4.18) { d.decidido = true; decide(j, o); o.gd = null; }
    return true;
  };
  // ¿se cae? Depende del drible del que la trae y de las manos y piernas del que lo cuida; repetirlo seguido lo tiene avisado
  Rompe.prob = (j, o) => { const N = Pa.N; j.rompes = (j.rompes || []).filter(x => x > Pa.reloj - 60); const p = (.66 + .28 * N(j.at.dri) - .20 * N(o.at.rob) - .08 * N(o.at.vel)) * Pa.Q(j, 'tobi') - .12 * j.rompes.length; return clamp(p, .25, .93); };
  const decide = (j, o) => {
    if (dist(o, j) > 2.5) return; const p = Rompe.prob(j, o); j.rompes.push(Pa.reloj);
    const g = j.gn, dx = g.rx * g.s, dz = g.rz * g.s; // para dónde se va
    if (rnd() >= p) { j.gelT = 0; o.lag = .6; o.vx = dx * 2.2; o.vz = dz * 2.2; Pa.ev('seLeFue', { j, a: o }); return; }
    o.piso = 2.9; o.ang = angDe(j.x - o.x, j.z - o.z); o.vx = dx * 2.4; o.vz = dz * 2.4; o.manos = 0;
    { const a = o.ang, lado = dx * Math.cos(a) - dz * Math.sin(a); o.mz = lado >= 0 ? 1 : -1; o.P.mz = o.mz; } // en su cuerpo: +x es su izquierda
    o.P.pisar = false; Pa.accion(o, 'rompeCae', { n: 'cae', entra: .12, raiz: false, lib: 9, fin: () => { o.P.pisar = true; } });
    j.gelT = Pa.reloj + 1.6; Pa.ev('tobillos', { j, a: o });
  };

  /* ---------- La caída: se abre de piernas, mete la mano, se sienta y se levanta ---------- */
  Jug.VIRTUAL.rompeCae = ['sentado_', 2.9];
  Jug.GESTOS.rompeCae = (P, dt) => { caida(P, dt); tobillo(P, 'L'); tobillo(P, 'R'); };
  const caida = (P, dt) => {
    const a = P.ac; a.tt = (a.tt || 0) + (dt || 0); const t = a.tt, m = P.mz || 1;
    // el tiempo del movimiento de sentarse: entra tarde, se queda sentado y después se para
    a.t = t < .30 ? .02 : t < .80 ? lerp(.02, .52, (t - .30) / .50) : t < 2.0 ? lerp(.52, .95, (t - .80) / 1.2) : .95 + (t - 2.0) * 1.3;
    const w = sube(0, .10, t) * (1 - sube(.46, .80, t)), mano = sube(.14, .34, t) * (1 - sube(.66, .92, t)); if (w <= .001 && mano <= .001) return;
    const L = P.junta('pieL', v), lx = L.x, ly = L.y, lz = L.z, R = P.junta('pieR', w_), rx = R.x, ry = R.y, rz = R.z;
    const res = sube(0, .34, t);
    P.pose.p[1] -= .40 * w * res; P.pose.p[0] += m * .12 * w * res; P.fk();
    const cae = sube(.08, .42, t) * w; P.tuerce('col1', .16 * w + .12 * cae, 0, -m * (.16 * w * res + .26 * cae)); P.fk(); P.tuerce('col2', .14 * w + .08 * cae, -m * .18 * w, -m * (.14 * w * res + .22 * cae)); P.fk();
    // la pierna de ese lado se le va; la otra se queda atrás
    const fx = m * lerp(.28, .74, res), tx = -m * lerp(.24, .06, res);
    const afuera = m > 0 ? 'L' : 'R', adentro = m > 0 ? 'R' : 'L';
    pisa(P, afuera, lerp(m > 0 ? lx : rx, fx, w), lerp(m > 0 ? ly : ry, .11, w), lerp(m > 0 ? lz : rz, .22, w), m * .55, w);
    pisa(P, adentro, lerp(m > 0 ? rx : lx, tx, w), lerp(m > 0 ? ry : ly, .11, w), lerp(m > 0 ? rz : lz, -.24, w), -m * .30, w);
    // los brazos buscan el balance y uno va al piso
    const S = afuera, sg = m, S2 = adentro, n = V(), f = V(), pol = V(), p = V();
    if (w > .001) { p.set(-sg * .50, 1.30 - .24 * res, .22); n.set(0, -1, 0); f.set(-sg * .9, .1, .4).normalize(); pol.set(-sg * .3, -.8, -.5); P.brazo(S2, p, n, f, w, pol); }
    if (mano > .001) { p.set(sg * .50, .07, .02); n.set(0, -1, 0); f.set(sg * .5, 0, .85).normalize(); pol.set(sg * .2, .3, -1); P.brazo(S, p, n, f, mano, pol); }
    P.fluye = true;
  };

  /* ---------- Los pies, la cadera y el pecho del que la trae ---------- */
  const capa = (j, P) => {
    const g = j.gn; if (!g || Pa.fase !== 'juego' && !g.sale) return; const w = smooth(clamp(g.w)); if (w <= 0) return; const t = g.tau, s = g.s, m = g.i >= 5 ? sube(0, .45, g.te) : 0;
    const baja = lerp(CUERPO(t, 1), .035, m), inc = lerp(CUERPO(t, 2), .05, m), lado = s * lerp(CUERPO(t, 3), 0, m), tuer = -s * lerp(CUERPO(t, 4), 0, m), aire = arco(t, AIRE);
    const Q = P.pose.p; Q[1] = lerp(Q[1], aire - baja, w); Q[0] = lerp(Q[0], 0, w); Q[2] = lerp(Q[2], -.04 * clamp(inc * 2), w); P.fk();
    const X = P.GP, c2 = Jug.BI.col2 * 3, ya = Math.atan2(X[c2 + 2] - X[2], X[c2 + 1] - X[1]), i = inc - Math.max(0, ya - .20) * .7;
    P.tuerce('cadera', i * .35 * w, tuer * .25 * w, lado * .25 * w); P.fk(); P.tuerce('col1', i * .35 * w, tuer * .35 * w, lado * .40 * w); P.fk(); P.tuerce('col2', i * .30 * w, tuer * .40 * w, lado * .35 * w); P.tuerce('cuello', -Math.max(0, i) * .62 * w, -tuer * .7 * w, -lado * .6 * w); P.fk();
    const uno = s > 0 ? 'R' : 'L', dos = s > 0 ? 'L' : 'R';
    // los pies se abren hacia donde se va; el que está pisando no gira sobre el tabloncillo
    const dt = P.dt_ || 1 / 60, rot = P.g.rotation.y, voltea = clamp((j.vx * Math.cos(rot) - j.vz * Math.sin(rot)) / 2.2, -1, 1) * 38 * RAD;
    for (const [S, K, A] of [[uno, PIE1, SUBE1], [dos, PIE2, SUBE2]]) {
      const [x, z] = enCancha(g, K(t, 1) * g.E, K(t, 2) * g.E), sube_ = arco(t, A), meta = rot + voltea + (S === 'L' ? 12 : -12) * RAD, p = g.pie[S] ||= { x, z, yaw: meta };
      const mueve = sube_ > .004 || Math.hypot(x - p.x, z - p.z) > .35 * dt; p.x = x; p.z = z;
      p.yaw += gira(meta - p.yaw) * (1 - Math.exp(-dt * (mueve ? 18 : 2.5))); p.yaw = meta + clamp(gira(p.yaw - meta), -.6, .6);
      v.set(x, P.g.position.y, z); P.aCuerpo(v);
      pisa(P, S, v.x, .106 + sube_, v.z, gira(p.yaw - rot), w, clamp(sube_ / .1));
    }
    // la mirada: primero a él, y al final, clavada en el que quedó en el piso
    const o = g.def; if (o && (g.i >= 3 || m > 0)) { const c = o.P.junta('cabeza', w_); o.P.aMundo(c); P.mira = g.mira ||= V(); g.mira.copy(c); if (m > 0) { P.tuerce('cabeza', .10 * m * w, 0, 0); P.tuerce('cuello', .06 * m * w, 0, 0); P.fk(); } }
  };

  /* ---------- El botón: sale cuando tienes la bola atacando ---------- */
  let btn = null, visto = '';
  const boton = () => {
    if (btn?.isConnected) return btn; const bot = document.querySelector('#bot'); if (!bot) return null;
    const e = document.createElement('style');
    e.textContent = '#bot #bromp{width:70px;height:70px;right:108px;bottom:174px;font-size:15px;letter-spacing:.02em;background:radial-gradient(circle at 50% 24%,#b77bff,#6a2bd9 58%,#3d1488);border-color:#ffd23a;text-shadow:0 1px 2px #000b}#bot #bromp.esp{opacity:.38}#bot #bromp.ya{background:radial-gradient(circle at 50% 30%,#fff,#e6d6ff);color:#141012}';
    document.head.appendChild(e);
    btn = document.createElement('button'); btn.id = 'bromp'; btn.hidden = true; btn.setAttribute('aria-label', 'Rompetobillos'); btn.innerHTML = '<span>ROMPE</span><kbd></kbd>';
    btn.addEventListener('pointerdown', ev => { ev.preventDefault(); ev.stopPropagation(); if (ev.pointerType !== 'mouse') Mando.ult = 'dedo'; btn.classList.add('ya'); Rompe.dale(); });
    for (const n of ['pointerup', 'pointercancel', 'pointerleave']) btn.addEventListener(n, () => btn.classList.remove('ya'));
    btn.addEventListener('contextmenu', ev => ev.preventDefault()); bot.appendChild(btn); visto = ''; return btn;
  };
  Rompe.dale = () => Rompe.hazlo(Pa.on ? Pa.cu : null);
  const pinta = () => {
    const b = boton(); if (!b) return; const j = Pa.on ? Pa.cu : null, ve = !!j && UI.k === 'bola' && Bola.due === j && Pa.fase === 'juego' && Pa.lado(j.eq) * j.x > .6 && Pa.dAro(j) > 3.2;
    const esp = ve && !Rompe.puede(j), pad = Mando.ult === 'pad', letra = pad ? (Control.ps ? 'L2' : 'LT') : 'R', k = ve + '|' + esp + '|' + pad + '|' + letra; if (k === visto) return; visto = k;
    b.hidden = !ve; b.classList.toggle('esp', esp); const t = b.lastElementChild; t.className = pad ? 'l_lb' : ''; t.textContent = letra;
  };
  // se le avisa a cada jugador que, ya puesta la pose, se revise los pies (antes de acomodar las manos)
  const engancha = j => {
    const P = j.P; P.duenoPies = j; if (P.conPies) return; P.conPies = true;
    const tick = P.tick; let de = null, junto = null;
    P.tick = (dt, manos) => { if (manos && manos !== de) { de = manos; junto = Q => { Rompe.cuida(P.duenoPies, Q); de(Q); }; } return tick(dt, manos && junto); };
  };
  const tic = UI.tick; UI.tick = dt => { tic(dt); try { pinta(); if (Pa.on) Pa.J.forEach(engancha); } catch (e) { console.warn('rompe', e); } };
  addEventListener('keydown', e => { if (e.key.toLowerCase() === 'r' && !e.repeat && !e.ctrlKey && !e.metaKey && !e.altKey && Pa.on && UI.modo === 'juego' && !/^(INPUT|SELECT|TEXTAREA)$/.test(document.activeElement?.tagName || '')) { Mando.ult = 'pc'; Rompe.dale(); } });
}
