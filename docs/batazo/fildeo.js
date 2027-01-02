// Movimientos de fildeo propios: cada postura se describe (cadera, pies, guante, mano) y los huesos se calculan para llegar ahí.
// x: a la izquierda del pelotero (el lado del guante), y: alto, z: al frente. En metros.
const Fildeo = { listo: false };
{
  const FPS = 30, G_ = Math.PI / 180, v = (a, b, c) => new THREE.Vector3(a, b, c), Q = () => new THREE.Quaternion(), ARR = v(0, 1, 0), DER = v(1, 0, 0), ADE = v(0, 0, 1);
  const eje = (e, g) => Q().setFromAxisAngle(e, g * G_), gira = (yaw, pit = 0, rol = 0) => eje(ARR, yaw).multiply(eje(DER, pit)).multiply(eje(ADE, rol));
  // el giro que lleva el par (a, b) de reposo al par (c, d)
  const base = (a, b) => { const x = a.clone().normalize(), y = b.clone().addScaledVector(x, -b.dot(x)).normalize(); return new THREE.Matrix4().makeBasis(x, y, x.clone().cross(y)); };
  const apunta = (a, b, c, d) => Q().setFromRotationMatrix(base(c, d).multiply(base(a, b).transpose()));
  const N = 27, IX = { cad: 0, c1: 1, c2: 2, cue: 3, cab: 4, clavL: 5, clavR: 12 };
  const BRAZO = { L: [6, 7, 8, 9], R: [13, 14, 15, 16] }, PIERNA = { L: [19, 20, 21, 22], R: [23, 24, 25, 26] };

  // una postura completa: devuelve el giro local de cada hueso
  function postura(P) {
    const J = Pel.J.map(j => v(j[0], j[1], j[2])), padre = Pel.info.p, loc = Array.from({ length: Pel.info.h.length }, Q), mun = loc.map(Q), pos = J.map(() => v());
    const pone = (i, q) => { loc[i].copy(q); const p = padre[i]; if (p < 0) { mun[i].copy(q); pos[i].copy(J[i]).add(v(...P.pel)); } else { mun[i].copy(mun[p]).multiply(q); pos[i].copy(J[i]).sub(J[p]).applyQuaternion(mun[p]).add(pos[p]); } };
    const enMundo = (i, qw) => pone(i, mun[padre[i]].clone().invert().multiply(qw));
    pone(0, gira(P.yaw, P.cab_, P.rol));
    const esp = gira(P.tor / 2, P.esp / 2, P.lado / 2); pone(1, esp); pone(2, esp);
    // la cabeza mira al frente aunque el cuerpo vaya agachado
    const mira = gira(P.mY, P.mX, 0), cuello = mun[2].clone().slerp(mira, .5); enMundo(3, cuello); enMundo(4, mira);
    for (const S of ['L', 'R']) { // brazos
      const s = S === 'L' ? 1 : -1, [ib, ie, it, ih] = BRAZO[S], ic = S === 'L' ? 5 : 12, mk = Pel.info['m' + S];
      const f = v(...P['f' + S]).normalize(), n = v(...P['n' + S]); n.addScaledVector(f, -n.dot(f)).normalize();
      const mano = v(...P['m' + S]), M = mano.clone().addScaledVector(f, -.085).addScaledVector(n, -.03);
      // la clavícula sube cuando la mano va por encima del hombro
      pone(ic, Q()); const hy = pos[ic].y; pone(ic, eje(ADE, s * 24 * clamp((M.y - hy) / .45)));
      pone(ib, Q()); const H = pos[ib].clone(), d1 = J[ie].clone().sub(J[ib]), d2 = J[ih].clone().sub(J[ie]), L1 = d1.length(), L2 = d2.length();
      const u = M.clone().sub(H), D = clamp(u.length(), Math.abs(L1 - L2) + .05, L1 + L2 - .004); u.normalize();
      const pol = v(...P['c' + S]).applyQuaternion(gira(P.yaw + P.tor)).normalize(); pol.addScaledVector(u, -pol.dot(u)).normalize();
      const cA = clamp((L1 * L1 + D * D - L2 * L2) / (2 * L1 * D), -1, 1), u1 = u.clone().multiplyScalar(cA).addScaledVector(pol, Math.sqrt(1 - cA * cA)), codo = H.clone().addScaledVector(u1, L1), u2 = H.clone().addScaledVector(u, D).sub(codo).normalize();
      const atras = v(0, 0, -1); enMundo(ib, apunta(d1, atras, u1, pol)); enMundo(ie, apunta(d2, atras, u2, pol));
      // la mano: dedos y palma como se piden; la mitad de la torsión la toma el antebrazo
      const fr = v(...mk[2]).normalize(), nr = v(...mk[3]).normalize(), qm = apunta(fr, nr, f, n), hl = mun[ie].clone().invert().multiply(qm), e = d2.clone().normalize(), k = hl.x * e.x + hl.y * e.y + hl.z * e.z, tw = Q().set(e.x * k, e.y * k, e.z * k, hl.w).normalize(), medio = Q().slerp(tw, .5);
      pone(it, medio); pone(ih, medio.clone().invert().multiply(hl));
    }
    for (const S of ['L', 'R']) { // piernas
      const s = S === 'L' ? 1 : -1, [im, ip, ipie, ipu] = PIERNA[S];
      pone(im, Q()); const H = pos[im].clone(), T = v(...P['p' + S]), d1 = J[ip].clone().sub(J[im]), d2 = J[ipie].clone().sub(J[ip]), L1 = d1.length(), L2 = d2.length();
      const u = T.clone().sub(H), D = clamp(u.length(), Math.abs(L1 - L2) + .08, L1 + L2 - .002); u.normalize();
      const pol = v(s * P['r' + S], 0, 1).applyQuaternion(gira(P['g' + S])).normalize(); pol.addScaledVector(u, -pol.dot(u)).normalize();
      const cA = clamp((L1 * L1 + D * D - L2 * L2) / (2 * L1 * D), -1, 1), u1 = u.clone().multiplyScalar(cA).addScaledVector(pol, Math.sqrt(1 - cA * cA)), rod = H.clone().addScaledVector(u1, L1), u2 = H.clone().addScaledVector(u, D).sub(rod).normalize();
      enMundo(im, apunta(d1, ADE, u1, pol)); enMundo(ip, apunta(d2, ADE, u2, pol));
      const talon = P['t' + S]; enMundo(ipie, gira(P['g' + S], talon)); pone(ipu, eje(DER, -talon * .7));
    }
    return loc;
  }

  /* ---------- De posturas clave a movimiento ---------- */
  // curva suave que no se pasa de largo: si dos claves son iguales (un pie plantado) se queda quieto
  function curva(ts, ys, t) {
    const n = ts.length; if (t <= ts[0]) return ys[0]; if (t >= ts[n - 1]) return ys[n - 1]; let i = 0; while (t > ts[i + 1]) i++;
    const h = ts[i + 1] - ts[i], d = (ys[i + 1] - ys[i]) / h, m = k => { if (k <= 0 || k >= n - 1) return 0; const a = (ys[k] - ys[k - 1]) / (ts[k] - ts[k - 1]), b = (ys[k + 1] - ys[k]) / (ts[k + 1] - ts[k]); return a * b <= 0 ? 0 : 2 * a * b / (a + b); };
    const u = (t - ts[i]) / h, u2 = u * u, u3 = u2 * u; void d; return (2 * u3 - 3 * u2 + 1) * ys[i] + (u3 - 2 * u2 + u) * h * m(i) + (-2 * u3 + 3 * u2) * ys[i + 1] + (u3 - u2) * h * m(i + 1);
  }
  function mezcla(claves, t) {
    const ts = claves.map(c => c.t), o = {};
    for (const k in claves[0]) { if (k === 't') continue; const a = claves[0][k]; o[k] = Array.isArray(a) ? a.map((_, j) => curva(ts, claves.map(c => c[k][j]), t)) : curva(ts, claves.map(c => c[k]), t); }
    // un pie que cambia de sitio se levanta para dar el paso, no se arrastra
    let i = 0; while (i < ts.length - 2 && t > ts[i + 1]) i++; const u = clamp((t - ts[i]) / (ts[i + 1] - ts[i]));
    for (const p of ['pL', 'pR']) { const a = claves[i][p], b = claves[i + 1][p], d = Math.hypot(b[0] - a[0], b[2] - a[2]); if (d > .06) o[p][1] += Math.min(.11, d * .32) * Math.sin(u * Math.PI); }
    return o;
  }
  function graba(nombre, claves, evento, ciclo) {
    const dur = claves[claves.length - 1].t, n = Math.max(2, Math.round(dur * FPS) + (ciclo ? 0 : 1)), B = Pel.clips.b, K = B.length, q = new Int16Array(n * K * 4), p = new Int16Array(n * 3), prev = [];
    for (let i = 0; i < n; i++) {
      const P = mezcla(claves, Math.min(dur, i / FPS)), loc = postura(P);
      B.forEach((b, k) => { const c = loc[b], s = prev[k] && prev[k].dot(c) < 0 ? -1 : 1; prev[k] = c.clone(); if (s < 0) prev[k].set(-c.x, -c.y, -c.z, -c.w); const e = prev[k]; q.set([e.x, e.y, e.z, e.w].map(x => Math.round(x * 32767)), (i * K + k) * 4); });
      p.set(P.pel.map(x => Math.round(x * 4000)), i * 3);
    }
    let b = null; if (claves[0].bh) { b = new Int16Array(n * 6); for (let i = 0; i < n; i++) { const P = mezcla(claves, Math.min(dur, i / FPS)), d = v(...P.bd).normalize(); b.set([P.bh[0] - d.x * .07, P.bh[1] - d.y * .07, P.bh[2] - d.z * .07].map(x => Math.round(x * 8000)).concat([d.x, d.y, d.z].map(x => Math.round(x * 32000))), i * 6); } } // el bate, si lo lleva: bh, por dónde lo agarra; bd, para dónde apunta
    Pel.clips.c[nombre] = { q, p, b, n, f: FPS, d: n / FPS }; Pel.clips.ev[nombre + '.toca'] = evento ?? 0;
  }

  /* ---------- Las posturas ---------- */
  // de pie y suelto: de aquí parten las demás
  const PIE = { pel: [0, -.07, 0], yaw: 0, cab_: 8, rol: 0, esp: 8, tor: 0, lado: 0, mX: 8, mY: 0,
    mL: [.27, 1.02, .30], fL: [-.1, -.25, 1], nL: [-1, .2, 0], cL: [.7, -.5, -.5], mR: [-.27, 1.00, .24], fR: [.1, -.3, 1], nR: [1, .2, 0], cR: [-.7, -.5, -.5],
    pL: [.17, .106, .06], pR: [-.17, .106, -.04], gL: 8, gR: -12, rL: .15, rR: .15, tL: 0, tR: 0 };
  const c = (t, o, de = PIE) => ({ ...de, ...o, t });
  const claves = (...L) => { let ant = PIE; return L.map(([t, o]) => (ant = c(t, o, ant))); };
  Fildeo.graba = graba; Fildeo.claves = claves; Fildeo.postura = postura; Fildeo.mezcla = mezcla; // los gestos se arman igual
  // las manos al pecho con la bola, subiendo
  const PECHO = { pel: [0, -.10, 0], cab_: 8, esp: 8, mX: 6, lado: 0, rol: 0, tor: 0,
    mL: [.05, 1.22, .27], fL: [-.55, .5, .65], nL: [-.8, -.1, -.5], cL: [.8, -.6, -.2], mR: [-.05, 1.23, .25], fR: [.55, .4, .7], nR: [.8, -.2, .3], cR: [-.8, -.6, -.2] };

  /* ---------- Para usarlos en la jugada ---------- */
  // dónde cae el guante de cada movimiento cuando la coge: [a la izquierda, al frente]
  const GUANTE = { trepa: [.12, .50], rola: [.06, .62], rolaG: [.68, .48], rolaR: [-.56, .46], linea: [.13, .62], elevado: [.11, .30] };
  // cuál según la altura de la bola y para dónde venías: lado es cuánto te moviste hacia el guante (+) o al otro lado (-)
  Fildeo.escoge = (y, aire, lado) => aire && y > 1.3 ? 'elevado' : y > .55 ? 'linea' : lado > 1.3 ? 'rolaG' : lado < -1.3 ? 'rolaR' : 'rola';
  Fildeo.lado = (m, desde, hasta) => { const a = Math.atan2(-hasta.x, -hasta.z); return ((hasta.x - desde.x) * Math.cos(a) - (hasta.z - desde.z) * Math.sin(a)) * m.g.scale.x; };
  // dónde pararte, de cara al plato, para que el guante caiga justo donde llega la bola
  Fildeo.sitio = (m, clip, bola, out = v()) => { const a = Math.atan2(-bola.x, -bola.z), al = m.o?.alto || 1, x = GUANTE[clip][0] * al * m.g.scale.x, z = GUANTE[clip][1] * al; return out.set(bola.x - Math.cos(a) * x - Math.sin(a) * z, 0, bola.z + Math.sin(a) * x - Math.cos(a) * z); };
  // el brazo del guante va derecho a la bola: antes de cogerla va entrando y después se suelta
  Fildeo.guante = (m, bola, t, tI, cogida) => {
    const k = cogida === null ? smooth(clamp((t - tI + .24) / .2)) : 1 - smooth(clamp((t - cogida) / .2));
    if (k < .02) { m.alcance = null; return; } (m.alcance ||= { p: v() }).p.copy(bola); m.alcance.p.y = Math.max(.07, m.alcance.p.y); m.alcance.w = k;
  };
  // la bola que va en una mano se pone después de mover los cuerpos: si no, se queda un cuadro atrás del guante
  Fildeo.lleva = null; Fildeo.pega = () => { const q = Fildeo.lleva; if (q) { q[0].mano(q[1], Fx.bola.position); Fildeo.lleva = null; } };
  // el brinquito de todos cuando el lanzador suelta la bola
  Fildeo.alerta = (L, menos) => { Fildeo.arma(); for (const m of L) if (m && m !== menos && m.g.visible && (m.act === 'listo' || m.act === 'espera')) m.anim('alerta', { mezcla: .18 }); };
  // quién espera agachado: los cuatro del cuadro (puestos 1 a 4). Los jardineros esperan de pie, listos
  Fildeo.cual = i => Fildeo.arma() && i >= 1 && i <= 4 ? 'espera' : 'listo';
  // cuando el lanzador empieza su envío, los del cuadro que estén de pie se vuelven a agachar (una sola vez por envío)
  let enEnvio = false;
  Fildeo.envio = (L, p) => { const ya = !!p && /^lanza/.test(p.act) && p.t < .35; if (ya && !enEnvio) for (let i = 1; i <= 4; i++) { const m = L[i]; if (m && m !== p && m.g.visible && m.act === 'listo' && Fildeo.arma()) m.anim('espera', { ciclo: true, mezcla: .45 }); } enEnvio = ya; };

  Fildeo.arma = () => {
    if (Fildeo.listo || !Pel.listo) return Fildeo.listo; Fildeo.listo = true;

    // brinquito de alerta justo cuando el lanzador suelta: caer abierto y agachado
    graba('alerta', claves(
      [0, {}],
      [.14, { pel: [0, -.02, .02], pL: [.22, .17, .06], pR: [-.22, .17, -.02], cab_: 14, esp: 10, mL: [.28, .92, .34], mR: [-.26, .92, .30], tL: 16, tR: 16 }],
      [.28, { pel: [0, -.27, -.04], pL: [.34, .106, .10], pR: [-.34, .106, -.02], cab_: 30, esp: 16, mX: 6, mL: [.20, .56, .50], fL: [0, -.7, .7], nL: [0, .7, .7], cL: [.9, -.2, -.3], mR: [-.20, .60, .42], fR: [0, -.6, .8], nR: [.3, -.7, .6], cR: [-.9, -.2, -.3], gL: 14, gR: -18, rL: .45, rR: .45, tL: 6, tR: 6 }],
      [.45, { pel: [0, -.23, -.03], tL: 8, tR: 8 }],
    ));

    // rodado de frente: bajar el guante temprano, pies abiertos, la mano limpia encima, y subir con la bola al pecho
    graba('rola', claves(
      [0, { pel: [0, -.14, 0], cab_: 18, esp: 14, pL: [.14, .106, .24], pR: [-.15, .106, -.16], mL: [.24, .82, .40], fL: [0, -.5, .85], nL: [-.6, .3, .6], cL: [.9, -.2, -.3], mR: [-.24, .84, .30] }],
      [.17, { pel: [0, -.30, -.04], cab_: 34, esp: 22, pL: [.26, .106, .14], pR: [-.30, .106, -.10], mL: [.14, .40, .55], fL: [0, -.8, .6], nL: [0, .55, .85], mR: [-.16, .55, .44], fR: [.2, -.5, .85], nR: [.2, -.9, .3], gL: 12, gR: -22, rL: .4, rR: .4 }],
      [.34, { pel: [0, -.45, -.13], cab_: 46, esp: 30, mX: 30, pL: [.37, .106, .22], pR: [-.37, .106, -.04], mL: [.07, .12, .66], fL: [0, -.72, .7], nL: [0, .62, .78], cL: [1, .1, -.1], mR: [-.05, .30, .60], fR: [.4, -.35, .85], nR: [0, -1, -.1], cR: [-1, .1, -.1], gL: 16, gR: -24, rL: .6, rR: .6 }],
      [.45, { pel: [0, -.47, -.14], cab_: 48, esp: 32, mL: [.06, .10, .66], mR: [.00, .21, .64] }],
      [.60, { pel: [0, -.38, -.09], cab_: 36, esp: 24, mX: 24, mL: [.05, .46, .46], fL: [-.3, -.1, .95], nL: [-.3, .9, .2], mR: [-.02, .55, .44], fR: [.4, -.1, .9], nR: [0, -1, -.2] }],
      [.82, { ...PECHO, pel: [0, -.16, -.03], yaw: -14, pL: [.24, .106, .20], pR: [-.24, .106, -.06], rL: .3, rR: .3 }],
      [1.05, { pel: [0, -.11, 0], yaw: -20 }],
    ), .45);

    // de revés del guante (hacia la izquierda): pierna izquierda larga y el guante bien afuera
    graba('rolaG', claves(
      [0, { pel: [.02, -.16, 0], cab_: 18, esp: 14, pL: [.18, .106, .14], pR: [-.18, .106, -.10], mL: [.45, .78, .26], fL: [.3, -.4, .85], nL: [-.5, .3, .8], mR: [-.28, .84, .20] }],
      [.20, { pel: [.14, -.36, -.03], yaw: 14, cab_: 34, esp: 24, lado: 8, pL: [.54, .106, .20], pR: [-.20, .106, -.12], mL: [.66, .38, .42], fL: [.45, -.75, .5], nL: [-.1, .4, .9], cL: [.4, .5, -.7], mR: [-.30, .70, .10], cR: [-.9, -.3, -.3], gL: 30, gR: -10, rL: .5, rR: .3 }],
      [.42, { pel: [.20, -.46, -.06], yaw: 22, cab_: 44, esp: 30, lado: 12, mX: 28, mL: [.74, .11, .50], fL: [.5, -.7, .5], nL: [-.2, .55, .8], mR: [-.22, .62, .12], tR: 35 }],
      [.60, { pel: [.14, -.34, -.04], yaw: 8, cab_: 30, esp: 20, lado: 4, mX: 16, mL: [.34, .52, .46], fL: [-.1, -.2, 1], nL: [-.7, .6, .2], mR: [.10, .66, .44], fR: [.5, -.1, .85], nR: [.2, -.9, .2], tR: 16 }],
      [.84, { ...PECHO, pel: [.04, -.16, 0], yaw: -12, pL: [.28, .106, .20], pR: [-.20, .106, -.08], gL: 4, gR: -24, tR: 0, rL: .25, rR: .25 }],
      [1.05, { pel: [0, -.11, 0], yaw: -20 }],
    ), .42);

    // de revés (hacia la derecha, el lado de tirar): pie derecho plantado y el guante cruzado por delante
    graba('rolaR', claves(
      [0, { pel: [-.02, -.16, 0], cab_: 18, esp: 14, pL: [.16, .106, .10], pR: [-.20, .106, -.06], mL: [-.02, .80, .40], fL: [-.6, -.4, .7], nL: [.2, .2, .96], cL: [.3, -.8, .5], mR: [-.38, .90, .10] }],
      [.20, { pel: [-.10, -.36, -.04], yaw: -26, cab_: 32, esp: 22, tor: -10, lado: -6, pL: [.14, .106, -.16], pR: [-.52, .106, .20], mL: [-.40, .38, .46], fL: [-.65, -.7, .3], nL: [.15, .35, .92], cL: [.2, -.3, .95], mR: [-.66, .80, -.06], cR: [-.6, -.3, -.75], gL: -20, gR: -46, rL: .3, rR: .45 }],
      [.42, { pel: [-.16, -.46, -.08], yaw: -34, cab_: 42, esp: 28, tor: -14, lado: -10, mX: 28, mY: -8, mL: [-.60, .11, .48], fL: [-.6, -.75, .25], nL: [.2, .45, .87], mR: [-.62, .66, -.04], tL: 30 }],
      [.60, { pel: [-.12, -.34, -.06], yaw: -40, cab_: 28, esp: 18, tor: -6, lado: -4, mX: 14, mL: [-.30, .60, .36], fL: [-.5, .1, .85], nL: [.3, .9, .3], mR: [-.26, .70, .30], fR: [.3, -.1, .95], nR: [.3, -.9, .1], tL: 14 }],
      [.84, { ...PECHO, pel: [-.06, -.16, 0], yaw: -40, mY: 0, pL: [.14, .106, .22], pR: [-.32, .106, -.02], gL: -10, gR: -56, tL: 0, rL: .25, rR: .25 }],
      [1.05, { pel: [0, -.11, 0], yaw: -30 }],
    ), .42);

    // con la bola, listo para tirar: de lado, hombro del guante hacia la base y brincando en las puntas
    const ARMADO = { pel: [0, -.13, 0], yaw: -62, cab_: 12, rol: 0, esp: 8, tor: -6, lado: 0, mX: 4, mY: 0,
      mL: [-.04, 1.22, .28], fL: [-.6, .4, .7], nL: [-.5, .1, -.85], cL: [.5, -.8, .3], mR: [-.14, 1.24, .20], fR: [.6, .4, .65], nR: [.6, -.1, .8], cR: [-.6, -.7, -.3],
      pL: [.03, .106, .30], pR: [-.07, .106, -.28], gL: -30, gR: -80, rL: .2, rR: .2, tL: 0, tR: 8 };
    const arm = (t, o = {}) => c(t, o, ARMADO);
    graba('armado', [arm(0), arm(.22, { pel: [0, -.10, .02], tR: 16 }), arm(.45, { pel: [0, -.14, -.01] }), arm(.64, {})], 0, true);
    // los jardineros toman impulso: un brinco con el pie derecho cruzando por detrás
    graba('impulso', [
      arm(0, { pel: [0, -.16, -.02], yaw: -28, tor: 0, pL: [.14, .106, .14], pR: [-.18, .106, -.14], gL: 0, gR: -40, tR: 0 }),
      arm(.14, { pel: [0, -.03, .10], yaw: -50, pL: [.10, .36, .30], pR: [-.04, .19, .02], tR: 24 }),
      arm(.27, { pel: [0, -.14, .06], yaw: -72, pL: [.08, .22, .40], pR: [-.04, .106, -.04], tR: 0 }),
      arm(.44, { pel: [0, -.15, 0] }),
    ], 0);

    // debajo de un elevado, esperándolo: derecho y suelto, con el guante a la altura del pecho
    const DEBAJO = { pel: [0, -.06, 0], cab_: 2, esp: 2, mX: -22, mL: [.20, 1.12, .28], fL: [-.3, .2, 1], nL: [-.8, .2, .2], mR: [-.24, .96, .14], pL: [.18, .106, .14], pR: [-.18, .106, -.12], gL: 10, gR: -18 };
    const deb = (t, o = {}) => c(t, o, c(0, DEBAJO));
    graba('debajo', [deb(0), deb(.5, { pel: [.02, -.085, 0], tR: 12 }), deb(1.0, { pel: [-.01, -.06, .01], tR: 0 }), deb(1.4)], 0, true);

    // elevado: debajo de la bola, las dos manos arriba por delante de la cara, y bajarla al pecho
    graba('elevado', claves(
      [0, { pel: [0, -.09, 0], pL: [.16, .106, .16], pR: [-.18, .106, -.14], mL: [.30, 1.28, .30], fL: [-.1, .5, .85], nL: [-.6, 0, .8], mR: [-.22, 1.10, .30], mX: -14 }],
      [.24, { pel: [0, -.08, .01], cab_: 0, esp: -2, mX: -34, mL: [.17, 1.88, .30], fL: [-.3, .93, .15], nL: [0, -.2, 1], cL: [.9, -.3, .1], mR: [.01, 1.74, .26], fR: [.35, .9, .2], nR: [.25, -.1, 1], cR: [-.9, -.4, .1] }],
      [.40, { pel: [0, -.07, .01], mL: [.14, 1.94, .30], mR: [.00, 1.80, .27] }],
      [.56, { pel: [0, -.14, -.01], cab_: 8, esp: 6, mX: -10, mL: [.10, 1.62, .28], mR: [-.02, 1.58, .26] }],
      [.80, { ...PECHO, pel: [0, -.13, .02], yaw: -18, pL: [.14, .106, .30], pR: [-.20, .106, -.16], gL: -6, gR: -40 }],
      [1.00, { pel: [0, -.11, .02], yaw: -24 }],
    ), .40);

    // línea o tiro a media altura: el guante sale al frente a buscarla y la recoge contra el cuerpo
    graba('linea', claves(
      [0, { pel: [0, -.18, 0], cab_: 18, esp: 10, pL: [.28, .106, .10], pR: [-.28, .106, -.06], gL: 14, gR: -18, rL: .35, rR: .35, mL: [.22, .95, .40], fL: [0, .3, .95], nL: [-.4, 0, .9], mR: [-.22, .92, .34] }],
      [.24, { pel: [0, -.22, .03], cab_: 20, mL: [.14, 1.12, .60], fL: [-.15, .75, .65], nL: [-.1, -.6, .8], cL: [.8, -.6, 0], mR: [-.02, 1.02, .46], fR: [.4, .3, .85], nR: [.5, -.2, .85] }],
      [.36, { pel: [0, -.23, .04], mL: [.13, 1.12, .62] }],
      [.58, { ...PECHO, pel: [0, -.20, -.03], yaw: -12 }],
      [.85, { pel: [0, -.11, 0], yaw: -22, pL: [.22, .106, .22], pR: [-.24, .106, -.08] }],
    ), .30);
    // brincar en la pared: planta el pie en ella, se impulsa y saca el guante por encima. De cara a la pared; el guante llega arriba en .52
    const SUELO = { pL: [.16, .106, .02], pR: [-.18, .106, -.16] };
    graba('trepa', claves(
      [0, { pel: [0, -.12, -.10], cab_: 14, esp: 8, mX: -18, mL: [.30, .92, .34], mR: [-.30, 1.00, -.10], pL: [.13, .106, .22], pR: [-.13, .20, -.30], tR: 30, gL: 4, gR: -4 }],
      [.13, { pel: [0, -.31, .02], cab_: 26, esp: 18, mX: -30, mL: [.36, .70, -.12], fL: [0, -.8, -.5], cL: [.6, .1, -.9], mR: [-.36, .74, -.16], fR: [0, -.8, -.5], cR: [-.6, .1, -.9], pL: [.13, .106, .16], pR: [-.14, .60, .30], tR: 0, rL: .1, rR: .1 }],
      [.27, { pel: [0, .16, .06], cab_: 6, esp: 2, mX: -38, mL: [.30, 1.85, .30], fL: [0, .95, .3], nL: [0, -.3, 1], cL: [.9, -.2, -.1], mR: [-.30, 1.62, .34], fR: [0, .8, .6], nR: [0, -.5, .85], cR: [-.9, -.3, 0], pL: [.12, .30, -.02], tL: 40, pR: [-.13, .98, .40], tR: -14 }],
      [.41, { pel: [.02, .62, .10], cab_: -4, esp: -4, lado: -4, mX: -34, mL: [.16, 2.78, .34], fL: [0, .98, .2], nL: [0, -.15, 1], mR: [-.32, 2.06, .40], pL: [.13, .76, -.16], tL: 46, pR: [-.13, 1.06, .40] }],
      [.52, { pel: [.03, .84, .12], cab_: -5, esp: -5, lado: -7, mX: -30, mL: [.13, 3.18, .46], fL: [0, .93, .38], nL: [0, -.1, 1], mR: [-.34, 2.16, .40], pL: [.15, .92, -.22], tL: 50, pR: [-.12, 1.10, .38] }],
      [.64, { pel: [.02, .76, .06], mL: [.14, 2.98, .38], fL: [0, .97, .22], mR: [-.36, 1.98, .34], pL: [.15, .80, -.20], pR: [-.14, .92, .22], tR: 20 }],
      [.80, { pel: [0, .30, -.12], cab_: 6, esp: 4, lado: 0, mX: -22, mL: [.24, 2.16, .28], mR: [-.40, 1.42, .16], cR: [-.9, -.1, -.3], pL: [.18, .36, -.10], tL: 30, pR: [-.18, .40, -.10], tR: 30 }],
      [.95, { ...SUELO, pel: [0, -.30, -.22], cab_: 26, esp: 18, mX: -6, mL: [.30, 1.30, .34], fL: [0, .8, .6], mR: [-.36, .92, .20], pL: [.22, .106, -.12], pR: [-.24, .106, -.28], tL: 0, tR: 6, rL: .35, rR: .35 }],
      [1.20, { pel: [0, -.12, -.22], cab_: 10, esp: 8, mX: 4, mL: [.22, 1.28, .30], mR: [-.24, 1.05, .22] }],
      [1.45, { pel: [0, -.09, -.22] }],
    ), .52);
    // ya en el suelo, de frente al terreno, enseña la bola en el guante bien arriba
    graba('ensena', claves(
      [0, { pel: [0, -.10, 0], mL: [.24, 1.26, .30], mR: [-.24, 1.02, .22], pL: [.17, .106, .10], pR: [-.18, .106, -.10] }],
      [.22, { pel: [0, -.05, 0], cab_: -2, esp: -3, mX: -6, mL: [.30, 1.98, .14], fL: [.1, .99, 0], nL: [0, 0, 1], cL: [.9, .1, -.2], mR: [-.30, .98, .18], fR: [0, -.2, 1], nR: [1, 0, 0] }],
      [.55, { pel: [0, -.03, 0], mL: [.31, 2.10, .10] }],
      [.95, { pel: [0, -.05, 0], mL: [.29, 2.05, .13], mR: [-.18, 1.30, .34], fR: [.1, .9, .4], nR: [.7, 0, .7] }],
      [1.30, { mL: [.30, 2.10, .10], mR: [-.30, 1.02, .20], fR: [0, -.2, 1], nR: [1, 0, 0] }],
    ), .22);
    // esperando de pie, listo: pies abiertos, rodillas hacia afuera y las manos al frente (reemplaza la que metía las rodillas hacia adentro)
    const LISTO = { pel: [0, -.19, -.02], cab_: 18, esp: 14, mX: 0, mY: 0, mL: [.20, .84, .36], fL: [-.15, -.72, .68], nL: [-.25, .55, .8], cL: [.8, -.4, -.4], mR: [-.22, .84, .30], fR: [.15, -.45, .85], nR: [.8, .2, .4], cR: [-.8, -.4, -.4], pL: [.29, .106, .08], pR: [-.29, .106, -.02], gL: 14, gR: -18, rL: .6, rR: .6 };
    const li = (t, o = {}) => c(t, o, c(0, LISTO));
    graba('listo', [li(0), li(.4, { pel: [.018, -.20, -.02] }), li(.8), li(1.2, { pel: [-.018, -.20, -.02] }), li(1.6)], 0, true);
    // antes del lanzamiento, como en las Grandes Ligas: bien abierto y agachado, espalda inclinada, el guante bajo y la vista en el plato
    const ESPERA = { pel: [0, -.37, -.07], cab_: 36, esp: 22, mX: -6, mY: 0, mL: [.20, .52, .46], fL: [-.12, -.82, .55], nL: [0, .55, .83], cL: [.9, -.1, -.3], mR: [-.25, .58, .40], fR: [.18, -.82, .54], nR: [.25, -.55, .8], cR: [-.9, -.1, -.3], pL: [.43, .106, .10], pR: [-.43, .106, .0], gL: 20, gR: -24, rL: .85, rR: .85 };
    const es = (t, o = {}) => c(t, o, c(0, ESPERA));
    graba('espera', [es(0), es(.4, { pel: [.022, -.385, -.07] }), es(.8), es(1.2, { pel: [-.022, -.385, -.07] }), es(1.6)], 0, true);
    // correr como en la tele: echado adelante, zancada larga, el talón atrás, la rodilla arriba y los brazos doblados braceando
    const vuelta = (K, u) => { // curva suave que da la vuelta; K: [[fase 0..1, valores...]]
      const n = K.length; u = ((u % 1) + 1) % 1; let i = n - 1; while (i > 0 && u < K[i][0]) i--;
      const P = k => { const j = ((k % n) + n) % n; return [K[j][0] + Math.floor(k / n), ...K[j].slice(1)]; };
      const a = P(i - 1), b = P(i), d = P(i + 1), e = P(i + 2), h = d[0] - b[0], x = (u - b[0]) / h, x2 = x * x, x3 = x2 * x;
      return b.slice(1).map((y, j) => (2 * x3 - 3 * x2 + 1) * y + (x3 - 2 * x2 + x) * (d[j + 1] - a[j + 1]) / (d[0] - a[0]) * h + (-2 * x3 + 3 * x2) * d[j + 1] + (x3 - x2) * (e[j + 1] - b[j + 1]) / (e[0] - b[0]) * h);
    };
    // el pie: [fase, z, y, talón]  ·  el brazo izquierdo: [fase (0 = delante), mano, dedos, codo]
    const PIE_K = [[0, .46, .115, -12], [.07, .20, .106, 0], [.15, -.16, .106, 6], [.23, -.48, .14, 34], [.34, -.64, .36, 70], [.46, -.46, .60, 74], [.58, -.08, .58, 40], [.70, .30, .52, 6], [.82, .56, .38, -12], [.92, .58, .21, -16]];
    const BRAZO_K = [[0, .11, 1.42, .35, -.2, .84, .5, .5, -.8, -.3], [.25, .30, 1.05, .10, 0, .05, 1, .6, -.2, -.8], [.5, .33, 1.16, -.33, 0, -.65, .76, .35, .55, -.76], [.75, .28, .99, .03, 0, -.1, 1, .6, -.3, -.75]];
    const paso = f => {
      const L = vuelta(PIE_K, f), R = vuelta(PIE_K, f + .5), I = vuelta(BRAZO_K, f + .5), D = vuelta(BRAZO_K, f), co = Math.cos(f * 2 * Math.PI);
      return { ...PIE, pel: [.012 * Math.sin(f * 2 * Math.PI), -.085 - .036 * Math.cos(4 * Math.PI * (f - .1)), .02], yaw: -7 * co, tor: 13 * co, cab_: 12, esp: 20, mX: -4, mY: 0,
        mL: [I[0], I[1], I[2]], fL: [I[3], I[4], I[5]], nL: [-1, 0, 0], cL: [I[6], I[7], I[8]], mR: [-D[0], D[1], D[2]], fR: [-D[3], D[4], D[5]], nR: [1, 0, 0], cR: [-D[6], D[7], D[8]],
        pL: [.11, L[1], L[0]], pR: [-.11, R[1], R[0]], tL: L[2], tR: R[2], gL: 2, gR: -2, rL: .1, rR: .1 };
    };
    const DUR = Pel.dur('corre'), N_ = Math.round(DUR * FPS), LISTA = Array.from({ length: N_ }, (_, i) => postura(paso(i / N_))), HUESOS = Pel.clips.b;
    const q = new Int16Array(N_ * HUESOS.length * 4), pp = new Int16Array(N_ * 3), ant = [];
    LISTA.forEach((loc, i) => { HUESOS.forEach((b, k) => { const e = loc[b].clone(); if (ant[k] && ant[k].dot(e) < 0) e.set(-e.x, -e.y, -e.z, -e.w); ant[k] = e; q.set([e.x, e.y, e.z, e.w].map(x => Math.round(x * 32767)), (i * HUESOS.length + k) * 4); }); pp.set(paso(i / N_).pel.map(x => Math.round(x * 4000)), i * 3); });
    Pel.clips.c.corre = { q, p: pp, b: null, n: N_, f: N_ / DUR, d: DUR };
    // el primer paso: desde la postura de espera se echa adelante y cruza la pierna, y de ahí sale corriendo
    const SALE = { pel: [0, -.25, .04], cab_: 20, esp: 20, mX: 0, mL: [.24, .92, .30], fL: [-.1, -.4, .9], nL: [-1, .1, 0], cL: [.8, -.3, -.5], mR: [-.26, .90, .26], fR: [.1, -.4, .9], nR: [1, .1, 0], cR: [-.8, -.3, -.5], pL: [.28, .106, .02], pR: [-.28, .106, -.02], gL: 8, gR: -10, rL: .4, rR: .4 };
    graba('arranca', [c(0, SALE), c(.10, { pel: [.02, -.25, .14], cab_: 22, esp: 24, yaw: 10, tor: -14, mL: [.14, 1.28, .40], fL: [-.2, .7, .7], cL: [.5, -.8, -.3], mR: [-.34, 1.12, -.26], fR: [0, -.5, .85], cR: [-.4, .4, -.8], pL: [.14, .106, -.14], tL: 30, pR: [.02, .30, .30], tR: -8 }, c(0, SALE)), c(.20, { pel: [0, -.17, .12], cab_: 16, esp: 20, yaw: 4, tor: -8, mL: [.20, 1.30, .30], fL: [-.2, .75, .65], cL: [.5, -.8, -.3], mR: [-.32, 1.06, -.24], fR: [0, -.55, .83], cR: [-.35, .45, -.82], pL: [.12, .22, -.52], tL: 50, pR: [-.08, .11, .50], tR: -10 }, c(0, SALE)), { ...paso(.5), t: .30 }], 0, false);
    return true;
  };
}
