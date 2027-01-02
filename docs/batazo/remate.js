// El remate del swing: la mano de arriba suelta el bate, la otra lo sube por detrás de la cabeza y el cuerpo termina de girar.
// Se le pega una sola vez a los nueve swings grabados, desde T0; antes de ese momento el swing queda igual.
// Todo se escribe para un derecho; al zurdo lo voltea el propio pelotero.
// SIGUE: cuánto después del batazo suelta el bate y arranca (o se queda mirando el jonrón)
// VUELVE: desde ahí regresa a la guardia, si no salió corriendo
const Remate = { listo: false, T0: .25, VUELVE: 1.35, DUR: 2.0, SIGUE: .66 };
(() => {
  'use strict';
  const F = 60, v = (a = 0, b = 0, c = 0) => new THREE.Vector3(a, b, c), Q = () => new THREE.Quaternion(), ARR = v(0, 1, 0), ATRAS = v(0, 0, -1);
  const BRAZO = { L: [5, 6, 7, 8, 9], R: [12, 13, 14, 15, 16] };
  // el giro que lleva el par (a, b) de reposo al par (c, d)
  const base = (a, b) => { const x = a.clone().normalize(), y = b.clone().addScaledVector(x, -b.dot(x)).normalize(); return new THREE.Matrix4().makeBasis(x, y, x.clone().cross(y)); };
  const apunta = (a, b, c, d) => Q().setFromRotationMatrix(base(c, d).multiply(base(a, b).transpose()));

  // dónde queda cada hueso: a partir de los giros locales de la postura
  function fk(P) {
    const J = Pel.J, padre = Pel.info.p, mun = [], pos = [];
    for (let i = 0; i < 27; i++) {
      const p = padre[i], q = P.q[i];
      if (p < 0) { mun[i] = q.clone(); pos[i] = v(J[i][0] + P.p.x, J[i][1] + P.p.y, J[i][2] + P.p.z); }
      else { mun[i] = mun[p].clone().multiply(q); pos[i] = v(J[i][0] - J[p][0], J[i][1] - J[p][1], J[i][2] - J[p][2]).applyQuaternion(mun[p]).add(pos[p]); }
    }
    return { mun, pos };
  }
  // la postura grabada en el segundo t
  function lee(c, t) {
    const B = Pel.clips.b, K = B.length, f = clamp(t * c.f, 0, c.n - 1), i = Math.floor(f), j = Math.min(i + 1, c.n - 1), u = f - i;
    const P = { q: Array.from({ length: 27 }, Q), p: v(), k: v(), d: v() };
    B.forEach((b, n) => { const a = Q().fromArray([0, 1, 2, 3].map(m => c.q[(i * K + n) * 4 + m])).normalize(), z = Q().fromArray([0, 1, 2, 3].map(m => c.q[(j * K + n) * 4 + m])).normalize(); P.q[b].copy(a.slerp(z, u)); });
    const tres = (A, s, o) => v(...[0, 1, 2].map(m => (A[i * s + o + m] * (1 - u) + A[j * s + o + m] * u)));
    P.p.copy(tres(c.p, 3, 0)).divideScalar(4000); P.k.copy(tres(c.b, 6, 0)).divideScalar(8000); P.d.copy(tres(c.b, 6, 3)).normalize();
    return P;
  }
  // el marco del pecho: derecha, arriba y frente, según para dónde miran los hombros
  function pecho(K) { const R = K.pos[13].clone().sub(K.pos[6]); R.y = 0; R.normalize(); const Fr = ARR.clone().cross(R).normalize(), O = K.pos[2].clone(); return { O, R, Fr, punto: a => O.clone().addScaledVector(R, a[0]).addScaledVector(ARR, a[1]).addScaledVector(Fr, a[2]), dir: a => R.clone().multiplyScalar(a[0]).addScaledVector(ARR, a[1]).addScaledVector(Fr, a[2]).normalize(), de: p => { const d = p.clone().sub(O); return [d.dot(R), d.y, d.dot(Fr)]; }, ded: d => [d.dot(R), d.y, d.dot(Fr)] }; }
  // curva suave entre claves [t, [x, y, z]]
  function curva(C, t) {
    const n = C.length; if (t <= C[0][0]) return C[0][1].slice(); if (t >= C[n - 1][0]) return C[n - 1][1].slice(); let i = 0; while (t > C[i + 1][0]) i++;
    const h = C[i + 1][0] - C[i][0], u = (t - C[i][0]) / h, u2 = u * u, u3 = u2 * u;
    return [0, 1, 2].map(k => { const m = a => a <= 0 || a >= n - 1 ? (a <= 0 ? (C[1][1][k] - C[0][1][k]) / (C[1][0] - C[0][0]) : 0) : (C[a + 1][1][k] - C[a - 1][1][k]) / (C[a + 1][0] - C[a - 1][0]); return (2 * u3 - 3 * u2 + 1) * C[i][1][k] + (u3 - 2 * u2 + u) * h * m(i) + (-2 * u3 + 3 * u2) * C[i + 1][1][k] + (u3 - u2) * h * m(i + 1); });
  }
  // lleva la muñeca a M con el codo hacia pol, y deja la mano con el giro qm (en el espacio del pelotero)
  function brazo(P, S, M, pol, qm, peso) {
    const J = Pel.J, [, ib, ie, it, ih] = BRAZO[S], K = fk(P), H = K.pos[ib], j = n => v(...J[n]), d1 = j(ie).sub(j(ib)), d2 = j(ih).sub(j(ie)), L1 = d1.length(), L2 = d2.length();
    const u = M.clone().sub(H), D = clamp(u.length(), Math.abs(L1 - L2) + .05, L1 + L2 - .004); u.normalize(); pol = pol.clone().addScaledVector(u, -pol.dot(u)).normalize();
    const cA = clamp((L1 * L1 + D * D - L2 * L2) / (2 * L1 * D), -1, 1), u1 = u.clone().multiplyScalar(cA).addScaledVector(pol, Math.sqrt(1 - cA * cA)), codo = H.clone().addScaledVector(u1, L1), u2 = H.clone().addScaledVector(u, D).sub(codo).normalize();
    const qs = apunta(d1, ATRAS, u1, pol), qe = apunta(d2, ATRAS, u2, pol), padre = K.mun[Pel.info.p[ib]];
    const lb = padre.clone().invert().multiply(qs), le = qs.clone().invert().multiply(qe), hl = qe.clone().invert().multiply(qm), e = d2.clone().normalize(), k = hl.x * e.x + hl.y * e.y + hl.z * e.z, tw = Q().set(e.x * k, e.y * k, e.z * k, hl.w).normalize(), medio = Q().slerp(tw, .5), lh = medio.clone().invert().multiply(hl);
    P.q[ib].slerp(lb, peso); P.q[ie].slerp(le, peso); P.q[it].slerp(medio, peso); P.q[ih].slerp(lh, peso);
  }

  function alarga(nombre) {
    const viejo = Pel.clips.c[nombre], c = viejo.q ? viejo : null; if (!c) return; (Remate.crudo ||= {})[nombre] = c;
    const T0 = Remate.T0, FIN = c.d - 1 / c.f, VUELVE = Remate.VUELVE, n = Math.round(Remate.DUR * F) + 1, B = Pel.clips.b, K = B.length, q = new Int16Array(n * K * 4), p = new Int16Array(n * 3), b = new Int16Array(n * 6), prev = [];
    // de dónde salen las manos y el bate en T0
    const P0 = lee(c, T0), K0 = fk(P0), C0 = pecho(K0), wL0 = K0.pos[9].clone(), wR0 = K0.pos[16].clone(), qL0 = K0.mun[9].clone(), qR0 = K0.mun[16].clone(), agarre = P0.k.clone().sub(wL0), d0 = P0.d.clone();
    const mk = Pel.info.mR, libre = (C) => apunta(v(...mk[2]).normalize(), v(...mk[3]).normalize(), C.dir([.62, -.18, .76]), C.dir([0, -1, -.2]));
    // sube por el lado, pasa por detrás de la cabeza y baja al costado, donde lo suelta si sale corriendo
    const muneca = [[T0, C0.de(wL0)], [.34, [-.34, .06, .30]], [.47, [-.47, .28, .10]], [.64, [-.43, .40, -.08]], [.82, [-.48, .10, -.08]], [1.02, [-.43, -.12, -.02]], [VUELVE, [-.41, -.16, .02]]];
    const punta = [[T0, C0.ded(d0)], [.34, [-.82, .25, .50]], [.47, [-.60, .62, -.40]], [.64, [.62, .42, -.66]], [.82, [.30, -.30, -.90]], [1.02, [-.05, -.70, -.70]], [VUELVE, [-.10, -.76, -.64]]];
    // la mano suelta se abre hacia el lado del lanzador: así se ve completa desde las dos cámaras, sin taparse con el torso
    const suelta = [[T0, C0.de(wR0)], [.34, [.10, .03, .45]], [.47, [.36, .03, .36]], [.64, [.47, -.04, .25]], [1.0, [.44, -.18, .22]], [VUELVE, [.36, -.32, .18]]];
    let dAnt = d0.clone(), ultima = null; const delta = Q();
    // la guardia de partida y cómo se agarra el bate en cada punta: el bate siempre va pegado a la mano de abajo
    const G = lee(Pel.clips.c.guardia, 0), agarrado = P => { const Kp = fk(P), m = Kp.mun[9].clone().invert(); return { k: P.k.clone().sub(Kp.pos[9]).applyQuaternion(m), d: P.d.clone().applyQuaternion(m) }; }, AG = agarrado(G); let AF = null;
    for (let i = 0; i < n; i++) {
      const t = i / F, P = lee(c, Math.min(t, FIN));
      if (t > VUELVE && ultima) {
        // de vuelta a la guardia
        AF ||= agarrado(ultima); const w = smooth(clamp((t - VUELVE) / (Remate.DUR - VUELVE - 1 / F)));
        for (const h of B) P.q[h].copy(ultima.q[h]).slerp(G.q[h], w); P.p.copy(ultima.p).lerp(G.p, w);
        const Kv = fk(P); P.k.copy(AF.k).lerp(AG.k, w).applyQuaternion(Kv.mun[9]).add(Kv.pos[9]); P.d.copy(AF.d).lerp(AG.d, w).normalize().applyQuaternion(Kv.mun[9]);
      } else if (t > T0) {
        // el torso sigue girando un poco y el peso se asienta adelante; nunca queda como una estatua
        const s = smooth(clamp((t - .42) / .45)), vivo = smooth(clamp((t - .8) / .3)) * Math.sin((t - .8) * 5.2);
        for (const h of [1, 2]) { const K1 = fk(P), pm = K1.mun[Pel.info.p[h]], giro = Q().setFromAxisAngle(ARR, (6 * s + 1.4 * vivo) * Math.PI / 180); P.q[h].premultiply(pm.clone().invert().multiply(giro).multiply(pm)); }
        P.p.x += .035 * s; P.p.y += -.012 * s + .006 * vivo;
        const Kc = fk(P), C = pecho(Kc), w = smooth(clamp((t - T0) / .11));
        const d = C.dir(curva(punta, t)); delta.premultiply(Q().setFromUnitVectors(dAnt, d)); dAnt = d;
        // al principio las manos siguen donde iban y enseguida se pegan al pecho
        const ML = C.punto(curva(muneca, t)), MR = C.punto(curva(suelta, t));
        brazo(P, 'L', ML, C.dir([-.55, -.8, .12]), delta.clone().multiply(qL0), w);
        brazo(P, 'R', MR, C.dir([.3, -.9, -.25]), qR0.clone().slerp(libre(C), smooth(clamp((t - T0) / .2))), w);
        // el bate va en la mano de abajo, con el mismo agarre que traía
        const K2 = fk(P), k = K2.pos[9].clone().add(agarre.clone().applyQuaternion(delta));
        P.k.lerp(k, w); P.d.lerp(d, w).normalize(); ultima = P;
      }
      B.forEach((h, m) => { const e = P.q[h].clone(); if (prev[m] && prev[m].dot(e) < 0) e.set(-e.x, -e.y, -e.z, -e.w); prev[m] = e; q.set([e.x, e.y, e.z, e.w].map(x => Math.round(x * 32767)), (i * K + m) * 4); });
      p.set([P.p.x, P.p.y, P.p.z].map(x => Math.round(x * 4000)), i * 3);
      b.set([...[P.k.x, P.k.y, P.k.z].map(x => Math.round(x * 8000)), ...[P.d.x, P.d.y, P.d.z].map(x => Math.round(x * 32000))], i * 6);
    }
    Pel.clips.c[nombre] = { q, p, b, n, f: F, d: n / F };
  }
  Object.assign(Remate, { fk, lee, pecho, curva, brazo, apunta }); // con esto se arman los estilos que traen su propio remate
  Remate.arma = () => {
    if (Remate.listo || !Pel.listo) return Remate.listo; Remate.listo = true;
    Pel.dur('guardia'); for (const a of [0, 1, 2]) for (const b of [0, 1, 2]) { Pel.dur(`sw${a}${b}`); alarga(`sw${a}${b}`); } // Pel.dur deja el movimiento abierto para leerlo
    return true;
  };
})();
