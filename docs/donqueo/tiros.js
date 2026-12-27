// Los tiros. Cada estilo es un camino medido de la bola, de las manos y del cuerpo: dónde la arma, dónde la suelta y cómo brinca.
const Tiros = window.Tiros = {};
{
  const va = V(), vb = V(), M = V(), PO = V(), NN = V(), FF = V(), LO = V(), pol = V(), D2 = 180 / Math.PI;
  // bola: [momento del movimiento, hacia la mano que tira, alto, adelante], medido desde el medio de los hombros; el último punto es por donde seguiría después de soltarla
  // cuerpo: [momento, doblar la espalda, virar entero, ladear, torcer] en grados; se suma al movimiento grabado (+ es hacia adelante)
  // pies: [momento, levantar el pie del suelo, llevarlo atrás o alante, punta] cuando va en el aire
  // sal: cuánto brinca comparado con lo normal; baja: cuánto se agacha; ritmo: por dónde va más despacio
  // mu: cuánto dobla la muñeca al armar; codo: hacia dónde apunta; sube: a qué ángulo queda el brazo después de soltarla; otra: si la otra mano también se queda arriba
  // en el juego: ce, cuánto le estorba la mano del otro; zona, qué tan grande es lo verde
  const T = Tiros.T = {
    clasico: { n: 'De escuela', t: 'El de toda la vida: limpio y de frente.', q: [3, 3, 4], rel: .592, vel: 1, ce: 1, zona: 1.04, mu: -50, codo: [.22, -.62, .30], sube: [60, 50],
      bola: [[0, .02, -.44, .17], [.16, .05, -.41, .34], [.34, .12, .215, .35], [.46, .14, .47, .285], [.592, .13, .71, .40], [.65, .13, .87, .56]] },
    altisimo: { n: 'Rascacielos', t: 'La sube por encima de la cabeza y la suelta en lo más alto. Es difícil que te la tapen.', q: [5, 3, 3], rel: .592, vel: .94, ce: .86, zona: .97, mu: -62, codo: [.50, -.10, .85], sube: [76, 62], otra: 1, sal: 1.16, ritmo: [[.34, 1], [.40, .86], [.54, .86], [.59, 1]],
      bola: [[0, .03, -.43, .25], [.09, .04, -.50, .40], [.17, .05, -.14, .45], [.24, .06, .21, .40], [.31, .075, .43, .26], [.38, .085, .53, .175], [.46, .09, .55, .15], [.525, .095, .58, .155], [.592, .105, .805, .235], [.64, .105, 1.00, .36]],
      cuerpo: [[0, 3], [.08, 10], [.15, 12], [.22, 9], [.30, 3], [.38, -2], [.52, -2], [.60, 1], [.72, 5], [.90, 3], [1.03, 0]] },
    relampago: { n: 'Relámpago', t: 'De un solo tirón. Sale antes de que el otro suba la mano.', q: [2, 5, 2], rel: .47, vel: 1.14, ce: .98, zona: .86, mu: -42, codo: [.30, -.60, .30], sube: [52, 44], sal: .50, baja: .7,
      bola: [[0, .03, -.36, .26], [.08, .05, -.35, .35], [.17, .09, .02, .37], [.26, .12, .28, .33], [.35, .135, .44, .31], [.47, .135, .65, .45], [.53, .135, .82, .64]],
      cuerpo: [[0, 2], [.10, 6], [.25, 5], [.35, 5], [.47, 7], [.60, 9], [.85, 5], [1.03, 0]] },
    colgado: { n: 'Colgado', t: 'Se queda en el aire y la suelta tarde, cuando el otro ya viene bajando.', q: [5, 1, 3], rel: .68, vel: .98, ce: .84, zona: .96, mu: -52, codo: [.28, -.50, .45], sube: [68, 58], otra: 1, sal: 1.30, ritmo: [[.38, 1], [.45, .74], [.64, .74], [.72, 1]],
      bola: [[0, .02, -.43, .20], [.12, .05, -.44, .37], [.24, .09, .02, .41], [.34, .12, .36, .31], [.42, .135, .50, .245], [.60, .135, .525, .225], [.68, .125, .775, .31], [.74, .125, .97, .46]],
      cuerpo: [[0, 2], [.10, 7], [.25, 3], [.40, -6], [.60, -9], [.70, 1], [.80, 9], [.95, 4], [1.03, 0]], pies: [[.36, 0, 0, 0], [.48, .19, -.24, 34], [.62, .20, -.26, 36], [.74, .05, -.05, 8], [.82, 0, 0, 0]] },
    catapulta: { n: 'Catapulta', t: 'La lleva detrás de la cabeza y desde ahí la dispara.', q: [4, 2, 3], rel: .60, vel: .96, ce: .88, zona: .98, mu: -92, codo: [.34, .35, .90], sube: [68, 36], otra: 1, sal: .95,
      bola: [[0, .02, -.42, .22], [.10, .04, -.42, .39], [.19, .05, .06, .43], [.27, .06, .42, .27], [.335, .065, .565, .07], [.40, .065, .56, -.12], [.47, .065, .54, -.17], [.53, .085, .62, -.06], [.60, .115, .775, .29], [.65, .115, .90, .50]],
      cuerpo: [[0, 2], [.10, 7], [.22, 2], [.36, -8], [.49, -11], [.60, 5], [.70, 13], [.85, 7], [1.03, 0]] },
    cadera: { n: 'De cadera', t: 'Arranca abajo, del otro lado, y sube cruzándote la cara.', q: [3, 4, 3], rel: .56, vel: 1.04, ce: .97, zona: .95, mu: -50, codo: [.70, -.25, .35], sube: [60, 50], sal: .85,
      bola: [[0, -.10, -.46, .16], [.10, -.23, -.54, .22], [.20, -.21, -.20, .39], [.29, -.14, .19, .40], [.37, -.07, .41, .32], [.45, -.01, .51, .275], [.56, .05, .71, .39], [.62, .05, .87, .55]],
      cuerpo: [[0, 2, 0, 0, 4], [.10, 9, 0, 3, 17], [.20, 7, 0, 3, 12], [.33, 0, 0, 0, 0], [.48, -2, 0, -3, -7], [.60, 1, 0, -3, -8], [.80, 3, 0, 0, -2], [1.03, 0]] },
    firme: { n: 'Pies en el piso', t: 'Casi no brinca. Es el más fácil de medir, pero también el más fácil de tapar.', q: [1, 4, 5], rel: .52, vel: 1.06, ce: 1.10, zona: 1.16, mu: -46, codo: [.22, -.62, .30], sube: [58, 48], sal: .16, baja: .85,
      bola: [[0, .03, -.38, .24], [.12, .05, -.40, .35], [.24, .10, .08, .37], [.34, .125, .38, .31], [.42, .135, .475, .275], [.52, .13, .705, .39], [.58, .13, .86, .55]],
      cuerpo: [[0, 2], [.15, 4], [.30, 1], [.50, -1], [.70, 2], [1.0, 0]] } };
  // según cómo viene: cayéndose para atrás o de lado. patea: [momento, hacia afuera, arriba, adelante, punta] de la pierna que se levanta
  const F = Tiros.F = {
    atras: { n: 'De caída', vel: .97, cuerpo: [[.14, 0, 0], [.30, -3, -5], [.44, -5, -12], [.62, -6, -15], [.76, -4, -13], [.90, 3, -3], [1.0, 0, 0]], patea: [[.40, 0, 0, 0, 0], [.56, 0, .06, .05, 0], [.68, .04, .26, .46, -34], [.78, .04, .17, .40, -26], [.88, 0, 0, 0, 0]], queda: [[.36, 0, 0, 0, 0], [.52, 0, .05, -.10, 14], [.70, 0, 0, -.06, 6], [.82, 0, 0, 0, 0]], ritmo: [[.36, 1], [.44, .86], [.58, .86], [.66, 1]] },
    lado: { n: 'De lado', vel: 1, cuerpo: [[.14, 0, 0, 0], [.30, -1, -2, 4], [.44, -2, -4, 11], [.62, -2, -5, 14], [.76, -1, -3, 11], [.92, 2, 0, 1], [1.0, 0, 0, 0]], patea: [[.40, 0, 0, 0, 0], [.54, .05, .05, -.04, 8], [.68, .30, .17, .04, 6], [.78, .24, .10, .02, 4], [.88, 0, 0, 0, 0]], queda: [[.36, 0, 0, 0, 0], [.52, 0, .04, -.08, 12], [.70, 0, 0, 0, 0]] } };
  // qué tan rápido la suelta: lo escoge cada quien, y mientras más rápido, más chiquito lo verde
  Tiros.RAP = [[.88, 1.14], [1, 1], [1.12, .88]]; Tiros.rap = d => Tiros.RAP[(d?.vtiro || 0) + 1] || Tiros.RAP[1];
  Tiros.orden = ['clasico', 'altisimo', 'relampago', 'colgado', 'catapulta', 'cadera', 'firme']; for (const k in T) T[k].k = k;

  /* ---------- Cuál le toca a cada quien ---------- */
  const REP = { 1: { relampago: 28, clasico: 24, cadera: 18, firme: 12, catapulta: 10, altisimo: 8 }, 2: { clasico: 22, altisimo: 26, relampago: 18, catapulta: 14, cadera: 10, colgado: 10 }, 3: { altisimo: 34, clasico: 20, colgado: 22, catapulta: 12, relampago: 12 }, 4: { altisimo: 32, clasico: 24, colgado: 14, firme: 16, catapulta: 14 }, 5: { firme: 40, clasico: 24, altisimo: 20, catapulta: 16 } }, FIG = { altisimo: 30, colgado: 14 }; // a las figuras les toca más el que la suelta bien arriba
  const suerte = s => { let h = 2166136261; for (let i = 0; i < s.length; i++) h = Math.imul(h ^ s.charCodeAt(i), 16777619); h ^= h >>> 13; h = Math.imul(h, 0x5bd1e995); return ((h ^ h >>> 15) >>> 0) / 4294967296; };
  Tiros.de = d => { if (T[d.tiro]) return T[d.tiro]; if (d.yo) return T.altisimo; if (!T[d.tiro_]) { const R = { ...REP[d.pos] || REP[2] }; if (d.fig) for (const k in FIG) R[k] = (R[k] || 0) + FIG[k]; let u = suerte(`${d.nom || ''}${d.ape || ''}${d.num || ''}`) * Object.values(R).reduce((a, b) => a + b, 0); d.tiro_ = 'clasico'; for (const k in R) { u -= R[k]; if (u < 0) { d.tiro_ = k; break; } } } return T[d.tiro_]; };

  /* ---------- Curvas ---------- */
  // pasa por todos los puntos sin pararse en ninguno y sin pasarse
  const pend = (K, k, c) => { const x = K[k - 1], y = K[k], z = K[k + 1]; if (!x) return 0; if (!z) return ((y[c] || 0) - (x[c] || 0)) / (y[0] - x[0]); const h0 = y[0] - x[0], h1 = z[0] - y[0], d0 = ((y[c] || 0) - (x[c] || 0)) / h0, d1 = ((z[c] || 0) - (y[c] || 0)) / h1; return d0 * d1 <= 0 ? 0 : 3 * (h0 + h1) / ((2 * h1 + h0) / d0 + (h1 + 2 * h0) / d1); };
  const cu = Tiros.curva = (K, t, c) => { if (!K) return 0; const n = K.length; if (t <= K[0][0]) return K[0][c] || 0; if (t >= K[n - 1][0]) return K[n - 1][c] || 0; let i = 0; while (t > K[i + 1][0]) i++; const a = K[i], b = K[i + 1], H = b[0] - a[0], u = (t - a[0]) / H, q = u * u, r = q * u, pa = a[c] || 0, pb = b[c] || 0; return pa * (2 * r - 3 * q + 1) + pend(K, i, c) * H * (r - 2 * q + u) + pb * (3 * q - 2 * r) + pend(K, i + 1, c) * H * (r - q); };
  // en el tiro libre se agacha más despacio: el mismo camino de la bola, con otro reloj
  const LIB = [[0, 0], [.28, .15], [.50, .31], [.64, .56], [.72, .80], [.80, 1], [.88, 1.10]];

  /* ---------- Preparar un tiro ---------- */
  // e: el estilo; forma: null, 'atras', 'lado' o 'libre'; s: hacia dónde queda la mano que tira (-1 la derecha); sd: para dónde se cae (1 a su izquierda)
  Tiros.plan = (e, forma, vel, s = -1, sd = 1) => { const li = forma === 'libre', f = F[forma] || null, q = { e, f, forma, li, s, sd, clip: li ? 'libre' : 'tiro', rel: li ? Jug.ev('libre.suelta') : e.rel, vel: li ? vel : vel * e.vel * (f ? f.vel : 1), w: 0, v: new Float32Array(12), vivo: true, ritmo: 1 }; q.sal = li ? 1 : e.sal ?? 1; let t = 0, r = 0; while (t < q.rel) { const h = Math.min(.004, q.rel - t); r += h / (q.vel * paso(q, t)); t += h; } q.real = r; return q; };
  const paso = (q, t) => q.li ? 1 : Math.min(q.e.ritmo ? cu(q.e.ritmo, t, 1) : 1, q.f?.ritmo ? cu(q.f.ritmo, t, 1) : 1);
  const mio = (P, q) => P.ac && P.ac.tr === q ? P.ac.t : null; // el momento en que va, o nada si ya está en otra cosa
  Tiros.alza = (q, t) => { const u = (t - .31) / .53; return q.sal > 1 && u > 0 && u < 1 ? 4 * (q.sal - 1) * .36 * u * (1 - u) * smooth(.12 + u / .17) : 0; }; // lo que brinca de más
  Tiros.pon = (P, q) => { P.ac.tr = q; P.encima = P => Tiros.cuerpo(P, q); q.dt = 0; return q; };

  /* ---------- El cuerpo ---------- */
  Tiros.cuerpo = (P, q) => {
    const t = mio(P, q), v = q.v, dt = P.dt_ || 0, e = q.e, f = q.f; if (t === null) { q.w = Math.max(0, q.w - dt / .16); if (q.w <= 0) { P.encima = null; return; } } else {
      q.w = 1; P.ac.vel = q.vel * paso(q, t); const k = q.li ? cu(LIB, t, 1) * e.rel : t, m = q.li ? .55 : 1, sg = -q.s; // sg: 1 si tira con la derecha
      v[0] = cu(e.cuerpo, k, 1) * m; v[1] = 0; v[2] = cu(e.cuerpo, k, 3) * sg * m; v[3] = cu(e.cuerpo, k, 4) * sg * m; v[4] = q.li ? 0 : cu(e.pies, t, 1); v[5] = q.li ? 0 : cu(e.pies, t, 2); v[6] = q.li ? 0 : cu(e.pies, t, 3); v[7] = 0;
      if (f) { v[0] += cu(f.cuerpo, t, 1); v[1] = cu(f.cuerpo, t, 2); v[7] = -cu(f.cuerpo, t, 3) * q.sd; } }
    const w = smooth(q.w), vuela = t !== null && !q.li;
    if (vuela) { // cuánto se agacha y cuánto brinca
      if ((e.baja ?? 1) < 1) { const X = P.junta('cadera', M).y, u = Math.max(0, .99 - X) * (1 - e.baja) * (1 - smooth((t - .24) / .06) + smooth((t - .82) / .06)); if (u > .002) { P.junta('pieL', va); P.junta('pieR', vb); const ax = va.x, ay = va.y, az = va.z, bx = vb.x, by = vb.y, bz = vb.z; P.pose.p[1] += u; P.fk(); P.pierna('L', ax, ay, az); P.pierna('R', bx, by, bz); } }
      if (q.sal < 1) { const h = Math.min(P.junta('pieL', va).y, P.junta('pieR', vb).y) - .128 - P.alza; if (h > 0) { P.pose.p[1] -= h * (1 - q.sal); P.fk(); } } }
    if (Math.abs(v[0]) + Math.abs(v[1]) + Math.abs(v[2]) + Math.abs(v[3]) + Math.abs(v[7]) + v[4] < .05 && !f) return;
    P.junta('pieL', va); P.junta('pieR', vb); let Lx = va.x, Ly = va.y, Lz = va.z, Rx = vb.x, Ry = vb.y, Rz = vb.z; const aire = vuela ? smooth((t - .29) / .09) * (1 - smooth((t - .79) / .08)) : 0;
    if (v[1] || v[7]) { P.tuerce('cadera', v[1] * RAD * w, 0, v[7] * .65 * RAD * w); P.fk(); P.junta('pieL', va); P.junta('pieR', vb); Lx = lerp(Lx, va.x, aire); Ly = lerp(Ly, va.y, aire); Lz = lerp(Lz, va.z, aire); Rx = lerp(Rx, vb.x, aire); Ry = lerp(Ry, vb.y, aire); Rz = lerp(Rz, vb.z, aire); }
    const es = v[0] * RAD * w, la = (v[2] + v[7] * .35) * RAD * w, to = v[3] * RAD * w; P.tuerce('col1', es * .55, to * .5, la * .5); P.fk(); P.tuerce('col2', es * .45, to * .5, la * .5); P.tuerce('cuello', -(es + v[1] * RAD * w) * .55, -to * .8, -la * .7); P.fk();
    if (!(v[4] > .004 || f || aire < 1)) return; const pL = [0, 0, 0, 0], pR = [0, 0, 0, 0]; if (vuela) { for (const p of [pL, pR]) { p[1] = v[4]; p[2] = v[5]; p[3] = v[6]; } if (f) { const k = f === F.lado ? (q.sd > 0 ? pR : pL) : q.s < 0 ? pR : pL, o = k === pL ? pR : pL, sx = k === pL ? 1 : -1; k[0] += cu(f.patea, t, 1) * sx; k[1] += cu(f.patea, t, 2); k[2] = k[2] * .3 + cu(f.patea, t, 3); k[3] = k[3] * .3 + cu(f.patea, t, 4); o[1] += cu(f.queda, t, 2); o[2] += cu(f.queda, t, 3); o[3] += cu(f.queda, t, 4); } }
    P.pierna('L', Lx + pL[0], Ly + pL[1], Lz + pL[2]); P.pierna('R', Rx + pR[0], Ry + pR[1], Rz + pR[2]); if (Math.abs(pL[3]) + Math.abs(pR[3]) > .5) { P.tuerce('pieL', pL[3] * RAD, 0, 0); P.tuerce('pieR', pR[3] * RAD, 0, 0); P.fk(); }
  };

  /* ---------- Las manos y la bola ---------- */
  const mu = (g, o, n) => { const a = g * RAD; o.set(0, Math.cos(a), Math.sin(a)); n.set(0, -Math.sin(a), Math.cos(a)); }; // g: 0 dedos al cielo y palma al aro
  const NQ = V(), FQ = V(), otra = (s, tf, p, n, f) => { const u = smooth(tf / .42); p.set(M.x - s * lerp(.125, .25, u), M.y + lerp(.61, .50, u) - .10 * smooth((tf - .45) / .5), M.z + lerp(.20, .27, u)); n.set(s * .85, -.10, .45).normalize(); f.set(-s * .08, .97, .18 + .2 * u).normalize(); }; // la mano que no tira, después
  // antes de soltarla: las dos en la bola. Deja en o dónde va, en el cuerpo
  Tiros.sube = (P, q, t, o) => {
    const e = q.e, s = q.s, k = q.li ? cu(LIB, t, 1) * e.rel : t, S = s < 0 ? 'R' : 'L', O = s < 0 ? 'L' : 'R'; P.junta('brazoL', va); P.junta('brazoR', vb); M.copy(va).add(vb).multiplyScalar(.5); const alto = cu(e.bola, k, 2);
    LO.set(M.x + s * cu(e.bola, k, 1), M.y + alto, M.z + cu(e.bola, k, 3)); const a = smooth((alto + .34) / .62), fin = smooth((k - e.rel + .085) / .085), co = e.codo, C = e.otra ? 1 : .5; P.fluye = t > .15;
    mu(lerp(e.mu, -8, fin), FF, NN); NN.x -= s * .10; const dx = NN.x, dy = NN.y, dz = NN.z, fy = FF.y, fz = FF.z; NN.set(lerp(-s * .75, dx, a), lerp(.15, dy, a), lerp(.35, dz, a)).normalize(); FF.set(0, lerp(.35, fy, a), lerp(.90, fz, a)); FF.addScaledVector(NN, -FF.dot(NN)).normalize();
    PO.copy(LO).addScaledVector(NN, -.118 + .012 * fin).addScaledVector(FF, -.070 * fin); P.brazo(S, PO, NN, FF, 1, pol.set(s * lerp(.6, co[0], a), lerp(-.62, co[1], a), lerp(-.5, co[2], a)));
    // la otra acompaña por el lado y se abre justo antes, donde mismo la va a dejar
    const ab = smooth((k - e.rel + .085) / .085); NN.set(s, -.08, lerp(-.10, .12, a)).normalize(); PO.copy(LO).addScaledVector(NN, -.120); FF.set(s * .10, lerp(.5, .92, a), lerp(.8, .20, a)).normalize(); otra(s, 0, vb, NQ, FQ); PO.lerp(vb, ab); NN.lerp(NQ, ab).normalize(); FF.lerp(FQ, ab); FF.addScaledVector(NN, -FF.dot(NN)).normalize(); const g = 1 - smooth((k - e.rel + .10) / .10); P.brazo(O, PO, NN, FF, C + (1 - C) * g, pol.set(-s * .7, lerp(-.55, e.otra ? -.15 : -.55, a), lerp(.10, e.otra ? .60 : .10, a))); P.puno[0] = P.puno[1] = .20; if (o) o.copy(LO); };
  // después: la muñeca se quiebra y el brazo se queda arriba. tf: segundos desde que salió; w: cuánto manda
  Tiros.queda = (P, q, tf, w) => {
    if (w <= .002) return; const e = q.e, s = q.s, S = s < 0 ? 'R' : 'L', O = s < 0 ? 'L' : 'R'; P.junta('brazoL', va); P.junta('brazoR', vb); M.copy(va).add(vb).multiplyScalar(.5); const c = tf < .06 ? lerp(-8, 52, tf / .06) : lerp(52, 96, smooth((tf - .06) / .10)); mu(lerp(c, 74, smooth((tf - .30) / .5)), FF, NN);
    const el = lerp(lerp(e.sube[0], e.sube[1], smooth(tf / .34)), e.sube[1] - 10, smooth((tf - .5) / .7)) * RAD, L = Jug.BR * .98; P.fluye = w > .98; NN.x -= s * .10; NN.normalize(); FF.addScaledVector(NN, -FF.dot(NN)).normalize(); PO.set(M.x + s * .150, M.y + .050 + L * Math.sin(el), M.z + L * Math.cos(el)).addScaledVector(FF, .087); P.brazo(S, PO, NN, FF, w, pol.set(s * lerp(.35, e.codo[0], .5), -.6, .2)); P.puno[S === 'R' ? 1 : 0] = lerp(.20, .08, smooth(tf / .08));
    const u = smooth(tf / (e.otra ? .42 : .26)), wo = w * (e.otra ? lerp(1, .88, u) : .5 * (1 - u)); if (wo > .002) { otra(s, tf, PO, NN, FF); P.brazo(O, PO, NN, FF, wo, pol.set(-s * .7, lerp(-.15, -.45, u), lerp(.60, .25, u))); P.puno[O === 'R' ? 1 : 0] = .10; } };
}
