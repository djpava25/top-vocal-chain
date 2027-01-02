// «Dile adiós», el estilo de bateo 11: guardia abierta con el bate acostado atrás, sube la pierna hasta la cintura enseñándole la espalda
// al pitcher, termina arriba con las dos manos, deja caer el bate por detrás y levanta el brazo para despedir la bola.
// Es solo apariencia: hasta T0 el swing es el mismo de todos, así que el bate llega a la bola en el mismo instante.
// Todo se escribe para un derecho; al zurdo lo voltea el propio pelotero.
const Adios = { N: 11, listo: false, ABRE: .43, DESDE: .36, SUELTA: .10, ARRIBA: .78 }; // ABRE: cuándo la mano de arriba deja el bate. DESDE: cuánto después del batazo empieza la despedida
{
  const F = 60, v = (a = 0, b = 0, c = 0) => new THREE.Vector3(a, b, c), Q = () => new THREE.Quaternion(), de = a => v(a[0], a[1], a[2]), ARR = v(0, 1, 0), G_ = Math.PI / 180;
  const sm = (a, b, t) => smooth(clamp((t - a) / (b - a)));

  // cómo agarran el bate las dos manos: se copia de una guardia grabada y se lleva completo, como una sola pieza
  let AG = null;
  const agarre = () => { Pel.dur('guardia1'); const P = Remate.lee(Pel.clips.c.guardia1, 0), K = Remate.fk(P), L = K.pos[9]; return AG = { k: P.k.clone().sub(L), d: P.d.clone(), r: K.pos[16].clone().sub(L), qL: K.mun[9], qR: K.mun[16] }; };
  // manos y bate a partir de la muñeca de abajo (W), para dónde apunta el bate (d) y cuánto gira el puño (r, en grados)
  const empuna = (W, d, r) => { const D = de(d).normalize(), B = Q().setFromAxisAngle(D, r * G_).multiply(Q().setFromUnitVectors(AG.d, D)), w = de(W); return { L: w, R: w.clone().add(AG.r.clone().applyQuaternion(B)), qL: B.clone().multiply(AG.qL), qR: B.clone().multiply(AG.qR), k: w.clone().add(AG.k.clone().applyQuaternion(B)), d: D }; };
  // una postura descrita (P) a giros de huesos, con las manos puestas en el bate
  function cuerpo(P) {
    const M = empuna(P.W, P.d, P.r), o = { ...P }; for (const S of ['L', 'R']) { const mk = Pel.info['m' + S], q = M['q' + S], f = de(mk[2]).normalize().applyQuaternion(q), n = de(mk[3]).normalize().applyQuaternion(q); o['f' + S] = f.toArray(); o['n' + S] = n.toArray(); o['m' + S] = M[S].clone().addScaledVector(f, .085).addScaledVector(n, .03).toArray(); }
    return { q: Fildeo.postura(o), p: de(P.pel), k: M.k, d: M.d };
  }
  const graba = (nombre, n, cada) => {
    const B = Pel.clips.b, K = B.length, q = new Int16Array(n * K * 4), p = new Int16Array(n * 3), b = new Int16Array(n * 6), prev = [];
    for (let i = 0; i < n; i++) {
      const P = cada(i / F, i); B.forEach((h, m) => { const e = P.q[h].clone(); if (prev[m] && prev[m].dot(e) < 0) e.set(-e.x, -e.y, -e.z, -e.w); prev[m] = e; q.set([e.x, e.y, e.z, e.w].map(x => Math.round(x * 32767)), (i * K + m) * 4); });
      p.set([P.p.x, P.p.y, P.p.z].map(x => Math.round(x * 4000)), i * 3); b.set([...[P.k.x, P.k.y, P.k.z].map(x => Math.round(x * 8000)), ...[P.d.x, P.d.y, P.d.z].map(x => Math.round(x * 32000))], i * 6);
    }
    Pel.clips.c[nombre] = { q, p, b, n, f: F, d: n / F };
  };

  /* ---------- La guardia y la pierna ---------- */
  // x: hacia el pitcher, y: alto, z: hacia el plato
  const PIE = { pel: [.01, -.08, -.09], yaw: 16, cab_: 13, rol: 2, esp: 11, tor: -12, lado: 3, mX: 4, mY: 62,
    W: [-.12, 1.49, .29], d: [-.34, .34, -.88], r: 0, cL: [.35, -.9, .1], cR: [-.8, -.35, -.55],
    pL: [.25, .106, -.25], pR: [-.18, .106, -.03], gL: 34, gR: -8, rL: .12, rR: .10, tL: 0, tR: 0 };
  const CARGA = [
    [0, {}],
    [.14, { pel: [-.03, -.06, -.08], yaw: 10, tL: 22, d: [-.34, .30, -.89] }],
    [.30, { pel: [-.07, -.055, -.05], yaw: -12, tor: -14, pL: [.15, .40, .01], gL: 4, tL: 34, d: [-.36, .60, -.72], W: [-.17, 1.46, .28], mY: 66 }],
    [.50, { pel: [-.085, -.055, -.04], yaw: -32, tor: -16, cab_: 7, esp: 12, pL: [.05, .55, .20], gL: -24, rL: -.28, tL: 30, gR: -22, d: [-.34, .80, -.50], W: [-.24, 1.41, .24], mY: 72 }],
    [.68, { pel: [-.05, -.06, -.04], yaw: -32, tor: -18, pL: [.17, .41, .15], gL: -16, tL: 24, d: [-.20, .95, -.22], W: [-.29, 1.36, .20], cR: [-.75, .15, -.65] }],
    [.84, { pel: [.08, -.065, -.04], yaw: -18, tor: -17, cab_: 13, esp: 14, lado: 8, pL: [.48, .17, .02], gL: 8, rL: .1, tL: 10, gR: -16, d: [-.38, .88, -.28], W: [-.27, 1.33, .23], mY: 62 }],
    [1.0, { pel: [.19, -.06, -.04], yaw: 0, tor: -14, cab_: 14, esp: 16, lado: 18, rol: -2, pL: [.57, .125, 0], gL: 30, tL: 4, gR: -14, tR: 8, pR: [-.18, .13, -.03], d: [-.58, .74, -.35], W: [-.18, 1.29, .26], mY: 46 }],
  ];
  const claves = () => { let a = PIE; return CARGA.map(([t, o]) => (a = { ...a, ...o, t })); };

  /* ---------- El remate ---------- */
  // con las dos manos arriba; la de arriba suelta y queda extendida al frente, y la otra pasa el bate por detrás
  const MUNECA = [[.34, [-.09, .29, .34]], [.42, [-.11, .36, .24]], [.50, [-.33, .32, .00]], [.60, [-.46, .06, -.16]], [.72, [-.45, -.12, -.16]]];
  const PUNTA = [[.32, [-.62, .36, .70]], [.38, [-.66, .74, .12]], [.44, [-.24, .80, -.55]], [.52, [.46, .22, -.86]], [.60, [.24, -.58, -.78]], [.72, [-.02, -.90, -.42]]];
  const LIBRE = [[.56, [.02, .36, .42]], [.66, [-.02, .18, .49]], [.86, [0, .12, .49]]];

  const mano = (C, S, f, n) => { const mk = Pel.info['m' + S]; return Remate.apunta(de(mk[2]).normalize(), de(mk[3]).normalize(), C.dir(f), C.dir(n)); };
  // la pierna S con el tobillo en M, la rodilla hacia pol, y el pie mirando a g grados con el talón levantado t
  function pierna(P, S, M, pol, g, t, peso) {
    const J = Pel.J, [im, ip, ie, iu] = S === 'L' ? [19, 20, 21, 22] : [23, 24, 25, 26], K = Remate.fk(P), H = K.pos[im], d1 = de(J[ip]).sub(de(J[im])), d2 = de(J[ie]).sub(de(J[ip])), L1 = d1.length(), L2 = d2.length(), Z = v(0, 0, 1);
    const u = M.clone().sub(H), D = clamp(u.length(), .3, L1 + L2 - .002); u.normalize(); pol = pol.clone().addScaledVector(u, -pol.dot(u)).normalize(); const a = clamp((L1 * L1 + D * D - L2 * L2) / (2 * L1 * D), -1, 1), u1 = u.clone().multiplyScalar(a).addScaledVector(pol, Math.sqrt(1 - a * a)), u2 = u.clone().multiplyScalar(D).addScaledVector(u1, -L1).normalize();
    const q1 = Remate.apunta(d1, Z, u1, pol), q2 = Remate.apunta(d2, Z, u2, pol), q3 = Q().setFromAxisAngle(ARR, g * G_).multiply(Q().setFromAxisAngle(v(1, 0, 0), t * G_));
    P.q[im].slerp(K.mun[0].clone().invert().multiply(q1), peso); P.q[ip].slerp(q1.clone().invert().multiply(q2), peso); P.q[ie].slerp(q2.clone().invert().multiply(q3), peso); P.q[iu].slerp(Q().setFromAxisAngle(v(1, 0, 0), -t * .7 * G_), peso);
  }
  const gira = (P, hs, g) => { for (const h of hs) { const K = Remate.fk(P), pm = h ? K.mun[Pel.info.p[h]] : Q(); P.q[h].premultiply(pm.clone().invert().multiply(Q().setFromAxisAngle(ARR, g * G_)).multiply(pm)); } };

  function swing(nombre) {
    const c = Remate.crudo[nombre], T0 = Remate.T0, FIN = c.d - 1 / c.f, VU = Remate.VUELVE, n = Math.round(Remate.DUR * F) + 1;
    const P0 = Remate.lee(c, T0), K0 = Remate.fk(P0), C0 = Remate.pecho(K0), wL = K0.pos[9].clone(), wR = K0.pos[16].clone(), qL0 = K0.mun[9].clone(), qR0 = K0.mun[16].clone(), ag = P0.k.clone().sub(wL), d0 = P0.d.clone(), rR = wR.clone().sub(wL);
    const mu = [[T0, C0.de(wL)], ...MUNECA, [1.0, [-.43, -.16, -.03]], [VU, [-.41, -.16, .02]]], pu = [[T0, C0.ded(d0)], ...PUNTA, [1.0, [-.06, -.80, -.58]], [VU, [-.10, -.76, -.64]]];
    let ant = d0.clone(), ult = null, AF = null; const dl = Q(), G = Remate.lee(Pel.clips.c.guardia11, 0), pegado = P => { const K = Remate.fk(P), m = K.mun[9].clone().invert(); return { k: P.k.clone().sub(K.pos[9]).applyQuaternion(m), d: P.d.clone().applyQuaternion(m) }; }, GA = pegado(G);
    graba(nombre + 'k', n, t => {
      const P = Remate.lee(c, Math.min(t, FIN)); if (t <= T0) return P;
      if (t > VU && ult) { AF ||= pegado(ult); const w = smooth(clamp((t - VU) / (Remate.DUR - VU - 1 / F))); for (const h of Pel.clips.b) P.q[h].copy(ult.q[h]).slerp(G.q[h], w); P.p.copy(ult.p).lerp(G.p, w); const K = Remate.fk(P); P.k.copy(AF.k).lerp(GA.k, w).applyQuaternion(K.mun[9]).add(K.pos[9]); P.d.copy(AF.d).lerp(GA.d, w).normalize().applyQuaternion(K.mun[9]); return P; }
      const s = sm(.42, .87, t), vivo = sm(.8, 1.1, t) * Math.sin((t - .8) * 5.2); gira(P, [1, 2], 3 * s + 1.4 * vivo); P.p.x += .035 * s; P.p.y += -.012 * s + .006 * vivo;
      const C = Remate.pecho(Remate.fk(P)), w = sm(T0, T0 + .11, t), d = C.dir(Remate.curva(pu, t)); dl.premultiply(Q().setFromUnitVectors(ant, d)); ant = d;
      const ML = C.punto(Remate.curva(mu, t)), x = sm(Adios.ABRE - .02, Adios.ABRE + .12, t), MR = ML.clone().add(rR.clone().applyQuaternion(dl)).lerp(C.punto(Remate.curva([...LIBRE, [1.1, [.24, -.10, .38]], [VU, [.36, -.32, .18]]], t)), x);
      Remate.brazo(P, 'L', ML, C.dir([-.55, -.8, .12]), dl.clone().multiply(qL0), w); Remate.brazo(P, 'R', MR, C.dir([.5, -.85, -.1]), dl.clone().multiply(qR0).slerp(mano(C, 'R', [-.15, .05, 1], [0, -1, .05]), x), w);
      const k = Remate.fk(P).pos[9].clone().add(ag.clone().applyQuaternion(dl)); P.k.lerp(k, w); P.d.lerp(d, w).normalize(); return ult = P;
    });
  }

  /* ---------- La despedida ---------- */
  // el cuerpo es el de quien se queda mirándola; los brazos son otros
  const A_L = [[0, [-.43, .16, -.12]], [.10, [-.46, -.06, -.18]], [.30, [-.40, -.24, -.10]], [.46, [-.40, -.06, .20]], [.60, [-.44, .26, .32]], [.78, [-.50, .52, .20]], [.95, [-.51, .55, .17]], [3.4, [-.50, .55, .17]]];
  const A_D = [[0, [.30, -.40, -.85]], [.10, [-.02, -.92, -.38]], [.3, [-.05, -.95, -.2]]];
  // parado sobre la pierna de alante, con la otra suelta atrás en la punta del pie; después la trae y la asienta
  const P_L = [[0, [.565, .15, .01]], [.35, [.55, .108, -.01]], [3.4, [.55, .106, -.01]]], P_R = [[0, [-.13, .29, .11]], [.45, [-.02, .22, .13]], [.95, [.06, .175, .15]], [1.25, [.14, .21, .16]], [1.55, [.27, .150, .19]], [3.4, [.27, .145, .19]]], PEL = [[0, [.37, -.02, .05]], [.5, [.42, -.045, .02]], [1.1, [.46, -.05, .01]], [1.6, [.475, -.045, .02]], [3.4, [.475, -.045, .02]]];
  const A_R = [[0, [.02, .34, .43]], [.12, [-.02, .17, .49]], [.45, [0, .12, .49]], [.66, [.06, .02, .45]], [.90, [.16, -.22, .32]], [1.25, [.30, -.40, .10]], [3.4, [.31, -.41, .07]]];
  function despedida() {
    Pel.dur('admira'); const c = Pel.clips.c.admira, n = Math.round(3.2 * F), sw = Pel.clips.c.sw11k, t0 = Pel.clips.tc + Adios.DESDE, S = Remate.lee(sw, t0), KS = Remate.fk(S), g = { k: S.k.clone().sub(KS.pos[9]).applyQuaternion(KS.mun[9].clone().invert()), d: S.d.clone().applyQuaternion(KS.mun[9].clone().invert()) }; let ant = S.d.clone(); const dl = Q(), q0 = KS.mun[9].clone();
    graba('adios', n, t => {
      const P = Remate.lee(c, Math.min(t * .92, 1.75)), u = 1 - sm(0, .22, t); // sale de donde venía el swing
      for (const h of Pel.clips.b) P.q[h].slerp(S.q[h], u); P.p.lerp(S.p, u); const aire = sm(.9, 1.3, t), b = Math.sin(t * 2.1);
      const pe = Remate.curva(PEL, t); P.p.lerp(v(pe[0] + .006 * aire * Math.sin(t * 1.3), pe[1] + .004 * aire * b, pe[2]), 1 - u); gira(P, [0], 8 * (1 - u)); gira(P, [1], -6 * (1 - u));
      pierna(P, 'L', de(Remate.curva(P_L, t)), v(1, 0, -.05), 62, 0, sm(0, .3, t)); pierna(P, 'R', de(Remate.curva(P_R, t)), v(1, 0, .22), 76, Remate.curva([[0, [42, 0, 0]], [.95, [30, 0, 0]], [1.25, [34, 0, 0]], [1.6, [17, 0, 0]], [3.4, [16, 0, 0]]], t)[0], sm(0, .3, t));
      const sube = sm(.42, .8, t); { const K = Remate.fk(P), C1 = Remate.pecho(K), pm = K.mun[2]; P.q[5].premultiply(pm.clone().invert().multiply(Q().setFromAxisAngle(C1.Fr, 15 * G_ * sube)).multiply(pm)); } // el hombro sube con el brazo
      const C = Remate.pecho(Remate.fk(P)), L = Remate.curva(A_L, t), R = Remate.curva(A_R, t); if (aire) { L[0] += .012 * aire * Math.sin(t * 2.6); L[1] += .010 * aire * b; R[2] += .012 * aire * Math.sin(t * 1.7); }
      const d = C.dir(Remate.curva(A_D, t)); dl.premultiply(Q().setFromUnitVectors(ant, d)); ant = d; const w = sm(0, .10, t), x = sm(Adios.SUELTA, .55, t);
      Remate.brazo(P, 'L', C.punto(L), C.dir([-.5, -.85, .1].map((q, i) => lerp(q, [-.75, -.6, -.15][i], sm(.15, .6, t)))), dl.clone().multiply(q0).slerp(mano(C, 'L', [-.22, .92, .30], [.10, -.30, .95]), x), w);
      Remate.brazo(P, 'R', C.punto(R), C.dir([.5, -.85, -.1]), mano(C, 'R', [-.15, .05, 1], [0, -1, .05]).slerp(mano(C, 'R', [-.05, -1, .25], [-.95, 0, -.1]), sm(.55, 1.15, t)), w);
      const K = Remate.fk(P); P.k.copy(g.k).applyQuaternion(K.mun[9]).add(K.pos[9]); P.d.copy(g.d).applyQuaternion(K.mun[9]).normalize(); return P;
    });
    Object.assign(Pel.clips.ev, { 'adios.suelta': Adios.SUELTA, 'adios.mira': 1.95 });
  }

  Adios.arma = () => {
    if (Adios.listo || !Pel.listo) return Adios.listo; Adios.listo = true; Remate.arma(); Fildeo.arma(); agarre();
    // respira, mece el bate y cambia el peso de un pie al otro
    const n = 120; graba('guardia11', n, t => { const a = t / 2 * 2 * Math.PI, P = { ...PIE, pel: PIE.pel.slice(), W: PIE.W.slice(), d: PIE.d.slice() }; P.pel[0] += .010 * Math.sin(a); P.pel[1] += .006 * Math.sin(2 * a + .6); P.W[1] += .010 * Math.sin(2 * a); P.W[2] += .008 * Math.sin(a + .8); P.d[1] += .13 * Math.sin(2 * a - .5); P.d[0] += .05 * Math.sin(a); P.tor += 1.5 * Math.sin(a); P.tL = 3 + 3 * Math.sin(2 * a); return cuerpo(P); });
    const L = claves(), dur = 1.1, Z = Remate.lee(Remate.crudo.sw11, 0), AZ = (() => { const K = Remate.fk(Z), m = K.mun[9].clone().invert(); return { k: Z.k.clone().sub(K.pos[9]).applyQuaternion(m), d: Z.d.clone().applyQuaternion(m) }; })();
    graba('carga11', Math.round(dur * F), t => { // al final cae exactamente donde arranca el swing de todos
      const P = cuerpo(Fildeo.mezcla(L, Math.min(t, 1))), w = sm(.86, 1.05, t); if (!w) return P; const A = Remate.fk(P), m = A.mun[9].clone().invert(), k = P.k.clone().sub(A.pos[9]).applyQuaternion(m), d = P.d.clone().applyQuaternion(m);
      for (const h of Pel.clips.b) P.q[h].slerp(Z.q[h], w); P.p.lerp(Z.p, w); const K = Remate.fk(P); P.k.copy(k.lerp(AZ.k, w)).applyQuaternion(K.mun[9]).add(K.pos[9]); P.d.copy(d.lerp(AZ.d, w)).normalize().applyQuaternion(K.mun[9]); return P;
    });
    Pel.clips.ev['carga11.alto'] = .50; for (const a of [0, 1, 2]) for (const b of [0, 1, 2]) swing(`sw${a}${b}`); despedida(); return true;
  };

  /* ---------- En el juego ---------- */
  // en la despedida el bate se le cae solo, por detrás. Se mira en cada cuadro, así sale igual en la jugada, en la repetición y en el menú
  Adios.cuida = () => {
    const m = yo; if (m?.act !== 'adios' || m.t < Adios.SUELTA || m.t > Adios.SUELTA + .3 || !m.lleva || !m.bate) return; const a = m.g.rotation.y, s = m.g.scale.x, w = (x, y, z) => V(Math.cos(a) * x * s + Math.sin(a) * z, y, -Math.sin(a) * x * s + Math.cos(a) * z);
    sueltaBate(w(-.85, .30, -.25), w(.35, 0, 1.5).multiplyScalar(s < 0 ? -1 : 1)); m.puno = [.06, .10];
  };
  // De frente, como lo ve la cámara del jardín central: el final del swing, el bate que cae, el brazo arriba, y arranca
  Adios.escena = async (j, ses) => {
    const k = lado(), al = Mo.w / Mo.h < 1, c = Pel.clips.tc, P = j.tr.pts, q = P[Math.min(P.length - 1, Math.max(1, j.tr.cruce))], va = V(.62, 0, -.78).normalize(); let f = 0, g = 0, T = 0;
    Perreo.parados(); recogerBate(); yo.g.visible = true; yo.casco(true); yo.g.position.set(-.98 * k, 0, .62); yo.g.rotation.y = Math.PI / 2 * k; yo.puno = [1, 1]; yo.vel = 1; yo.mira = V(q.x, 15, q.z); yo.swing(.5, .5, c - .03, 1, 0); Est.animo = Math.max(Est.animo, 1.6); Son.abanico();
    await Tele.toma(4.5, ses, (t, u, dt) => {
      if (!f && t > .03 + Adios.DESDE) { f = 1; yo.anim('adios', { mezcla: .12 }); yo.puno = [1, .2]; } if (f === 1 && !g && yo.t > .55) { g = 1; Son.grito(.8); Cab.perreo?.(5); }
      if (f < 2 && !(f && yo.t > 2.45)) { ritmo = t < .03 + Adios.DESDE ? .42 : yo.t < .95 ? .62 : 1; const w = smooth(clamp(t / 2.6)); Tele.pone(V(-3.5 * k, 1.52, -8.4), V(-3.2 * k, 1.50, -7.9), V(-.84 * k, 1.16, .12), V(-.86 * k, 1.22, .06), al ? lerp(15.5, 16.5, w) : lerp(14.5, 15.5, w), w); Est.foco(V(-.8 * k, .9, 0), 3); return; }
      ritmo = 1; if (f < 2) { f = 2; T = t; yo.asienta(); yo.mira = null; yo.puno = [.4, .4]; yo.anim('camina', { ciclo: true, mezcla: .42 }); } // baja el brazo y sale caminando, con el pecho afuera
      const p = yo.g.position, d = al ? 4.4 : 3.9; yo.vel = .95 / Pel.vel('camina'); p.addScaledVector(va, .95 * smooth((t - T) / .4) * dt); girar(yo, Math.atan2(va.x, va.z), dt, 4); Tele.pone(V(p.x + va.x * d + .5, 1.12, p.z + va.z * d), V(p.x + va.x * d + .5, 1.12, p.z + va.z * d), V(p.x, 1.28, p.z), V(p.x, 1.28, p.z), al ? 25 : 27, 0); Est.foco(V(p.x, .9, p.z), 3);
    }); ritmo = 1; yo.vel = 1;
  };
  const { guardia, carga } = Pel; Pel.guardia = m => { if (m.o.bt === Adios.N) Adios.arma(); return guardia(m); }; Pel.carga = m => { if (m.o.bt === Adios.N) Adios.arma(); return carga(m); };
  Adios.es = m => !!m && m.o?.bt === Adios.N && Adios.arma();
}
