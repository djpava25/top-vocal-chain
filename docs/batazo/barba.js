// Barba tupida, pelo por pelo, y trenzas finas. Solo cambian cómo se ve tu pelotero.
// La barba nace de la piel de cada cara: un bulto oscuro debajo y, encima, miles de pelitos rizados que siguen la boca cuando se ríe.
const Barba = (() => {
  const TUPIDA = 4, FINAS = 2, tel = matchMedia('(pointer:coarse)').matches, hecho = {}; let pinta = null, hilos = null;
  const azar = s => () => { s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  const sm = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
  const curva = (L, x) => { if (x <= L[0][0]) return L[0][1]; for (let i = 1; i < L.length; i++) if (x < L[i][0]) { const [a, p] = L[i - 1], [b, q] = L[i], t = (x - a) / (b - a); return p + (q - p) * t * t * (3 - 2 * t) * .5 + (q - p) * t * .5; } return L[L.length - 1][1]; };
  // El dibujo de la barba sobre el mapa de la cara (todas las caras usan el mismo mapa). x: qué tan lejos del centro; v: qué tan arriba
  const ALTO = [[0, .481], [.022, .488], [.05, .484], [.085, .474], [.112, .460], [.14, .446], [.175, .438], [.205, .445], [.230, .470], [.246, .508], [.256, .55], [.262, .64], [.30, .67]];
  const BAJO = [[0, .190], [.10, .196], [.18, .222], [.24, .262], [.28, .318], [.305, .40]];
  const LARGO = [[0, .0128], [.06, .0130], [.12, .0120], [.18, .0100], [.24, .0074], [.30, .0042]];
  // qué tan tupida sale (0 a 1) y qué largo tiene el pelo en ese punto
  const campo = (u, v) => {
    const x = Math.abs(u - .5);
    let d = sm(0, .020 + .062 * sm(.10, .18, x), curva(ALTO, x) + .018 * sm(.10, .18, x) - v) * sm(.006, .030, v - curva(BAJO, x)) * (1 - sm(.276, .310, x)) * (1 - .20 * sm(.43, .53, v) * sm(.19, .24, x)) * (1 - .8 * sm(.56, .65, v));
    const ex = x / .098, ey = (v - .4235) / (v > .4235 ? .0285 : .0315), r = Math.pow(Math.pow(ex, 2.6) + Math.pow(Math.abs(ey), 2.2), .42); d *= sm(.86, 1.02, r); // los labios
    d *= 1 - .22 * Math.exp(-Math.pow((x - .052) / .020, 2) - Math.pow((v - .376) / .012, 2)); // a los lados de la mosca sale menos
    d *= 1 - .30 * Math.exp(-Math.pow(x / .008, 2) - Math.pow((v - .476) / .014, 2)); // el canalito del bigote
    let l = curva(LARGO, x); if (v > .435 && x < .15) l = .0068 + .0016 * sm(.03, .10, x); else if (v > .30) l *= 1 - .62 * sm(.315, .46, v); if (x > .2) l *= 1 - .62 * sm(.44, .62, v);
    l *= .26 + .74 * sm(.10, .95, d); if (v < .26) l *= 1 - .35 * sm(.26, .20, v);
    return { d, l };
  };
  // La piel debajo del pelo, oscura y con el borde regado
  const textura = () => pinta ||= (() => {
    const N = 512, a = new Uint8Array(N * N * 4), q = azar(7); for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) { const k = (j * N + i) * 4, d = campo((i + .5) / N, (j + .5) / N).d, n = q(); a[k] = 255 * Math.min(1, d <= 0 ? 0 : Math.max(0, Math.pow(d, 2.1) * 1.02 - .30 * n * (1.15 - d))); a[k + 1] = a[k + 2] = 0; a[k + 3] = 255; }
    const t = new THREE.DataTexture(a, N, N); t.magFilter = THREE.LinearFilter; t.minFilter = THREE.LinearMipmapLinearFilter; t.generateMipmaps = true; t.needsUpdate = true; return t;
  })();

  // ---------- Armar una malla con piel (huesos) y gestos ----------
  const malla = n => ({ n: 0, P: new Float32Array(n * 3), N: new Int8Array(n * 3), U: new Float32Array(n * 2), J: new Uint8Array(n * 4), W: new Uint8Array(n * 4), Z: new Uint8Array(n * 2), G: [0, 1, 2].map(() => new Int8Array(n * 4)), I: [] });
  const cierra = M => {
    const g = new THREE.BufferGeometry(), n = M.n, k = (a, c, t, nz) => new THREE.BufferAttribute(a.slice(0, n * c), c, nz);
    g.setAttribute('position', k(M.P, 3)); g.setAttribute('normal', k(M.N, 3, 0, true)); g.setAttribute('uv', k(M.U, 2)); g.setAttribute('skinIndex', k(M.J, 4)); g.setAttribute('skinWeight', k(M.W, 4, 0, true)); g.setAttribute('aZ', k(M.Z, 2)); M.G.forEach((a, i) => g.setAttribute('aG' + i, k(a, 4, 0, true)));
    g.setIndex(new THREE.BufferAttribute(n > 65535 ? new Uint32Array(M.I) : new Uint16Array(M.I), 1)); g.boundingSphere = new THREE.Sphere(new THREE.Vector3(0, 1, 0), 1.6); return g;
  };
  const pon = (M, p, no, u, v, z, ao, J, W, G) => { const i = M.n++; for (let k = 0; k < 3; k++) { M.P[i * 3 + k] = p[k]; M.N[i * 3 + k] = Math.round(no[k] * 127); } M.U[i * 2] = u; M.U[i * 2 + 1] = v; M.Z[i * 2] = z; M.Z[i * 2 + 1] = Math.round(Math.min(1, Math.max(0, ao)) * 255); for (let k = 0; k < 4; k++) { M.J[i * 4 + k] = J[k]; M.W[i * 4 + k] = W[k]; if (G) for (let g = 0; g < 3; g++) M.G[g][i * 4 + k] = G[g][k]; } return i; };
  const nor = a => { const l = Math.hypot(a[0], a[1], a[2]) || 1; a[0] /= l; a[1] /= l; a[2] /= l; return a; }, cruz = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], pto = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];

  // ---------- La barba de una cara ----------
  const crece = (g, cuantos) => {
    const A = g.attributes, P = A.position.array, N = A.normal.array, U = A.uv.array, Z = A.aZ.array, J = A.skinIndex.array, W = A.skinWeight.array, G = A.aG0 ? [A.aG0.array, A.aG1.array, A.aG2.array] : null, I = g.index.array, q = azar(41);
    const v3 = (X, i, e = 1) => [X[i * 3] / e, X[i * 3 + 1] / e, X[i * 3 + 2] / e], M = malla(cuantos * 7 + 9000), T = [], medio = new Map(); let suma = 0;
    // hacia dónde crece: para abajo y para afuera; el bigote, para los lados
    const rumbo = (n, u, v) => { const x = u - .5, bi = Math.abs(x) < .125 && v > .438 ? sm(.438, .452, v) : 0, s = Math.sign(x) || 1, d = [n[0] * .62 + bi * s * .75 * sm(0, .03, Math.abs(x)), n[1] * .62 - .72 + bi * .12, n[2] * .62 + .22 - bi * .05]; return nor(d); };
    const vert = i => ({ p: v3(P, i), n: nor(v3(N, i, 127)), u: U[i * 2], v: U[i * 2 + 1], ao: Z[i * 2 + 1] / 255, J: J.slice(i * 4, i * 4 + 4), W: W.slice(i * 4, i * 4 + 4), G: G && G.map(a => a.slice(i * 4, i * 4 + 4)) });
    const mitad = (a, b) => ({ p: a.p.map((x, k) => (x + b.p[k]) / 2), n: nor(a.n.map((x, k) => x + b.n[k])), u: (a.u + b.u) / 2, v: (a.v + b.v) / 2, ao: (a.ao + b.ao) / 2, J: a.J, W: a.W, G: a.G && a.G.map((x, g) => x.map((y, k) => (y + b.G[g][k]) / 2)) });
    const V_ = new Map(), dame = i => { let w = V_.get(i); if (!w) { w = vert(i); w.id = i; V_.set(i, w); } return w; };
    // el bulto: la misma piel, salida hasta la mitad del pelo
    const bulto = w => { if (w.b === undefined) { const c = campo(w.u, w.v), r = rumbo(w.n, w.u, w.v), k = c.l * .50 * sm(.45, 1, c.d); w.b = pon(M, w.p.map((x, j) => x + r[j] * k), nor(w.n.map((x, j) => x * .8 + r[j] * .2)), w.u, w.v, 42, .30 + .5 * w.ao, w.J, w.W, w.G); } return w.b; };
    const parte = (a, b, c, n) => { if (!n) { if (campo(a.u, a.v).d + campo(b.u, b.v).d + campo(c.u, c.v).d > .05) M.I.push(bulto(a), bulto(b), bulto(c)); return; } const e = (x, y) => { const k = x.id < y.id ? `${x.id}|${y.id}` : `${y.id}|${x.id}`; let w = medio.get(k); if (!w) { w = mitad(x, y); w.id = 1e5 + medio.size; medio.set(k, w); } return w; }, ab = e(a, b), bc = e(b, c), ca = e(c, a); parte(a, ab, ca, n - 1); parte(ab, b, bc, n - 1); parte(ca, bc, c, n - 1); parte(ab, bc, ca, n - 1); };
    for (let t = 0; t < I.length; t += 3) {
      const [a, b, c] = [I[t], I[t + 1], I[t + 2]]; if (Z[a * 2] !== 20) continue; const A_ = dame(a), B = dame(b), C = dame(c), mu = (A_.u + B.u + C.u) / 3, mv = (A_.v + B.v + C.v) / 3; if (Math.abs(mu - .5) > .34 || mv > .70 || mv < .15) continue;
      const S = Math.hypot(...cruz(B.p.map((x, k) => x - A_.p[k]), C.p.map((x, k) => x - A_.p[k]))) / 2, d = Math.max(campo(mu, mv).d, campo(A_.u, A_.v).d, campo(B.u, B.v).d, campo(C.u, C.v).d); if (d < .02) continue; parte(A_, B, C, 1); T.push([A_, B, C, suma += S]);
    }
    // los pelitos
    for (let h = 0, f = 0; h < cuantos && f < cuantos * 4; f++) {
      const r = q() * suma; let lo = 0, hi = T.length - 1; while (lo < hi) { const m = lo + hi >> 1; T[m][3] < r ? lo = m + 1 : hi = m; } const [a, b, c] = T[lo]; let s = q(), t = q(); if (s + t > 1) { s = 1 - s; t = 1 - t; } const w0 = 1 - s - t, mez = k => a[k].map((x, j) => x * w0 + b[k][j] * s + c[k][j] * t), u = a.u * w0 + b.u * s + c.u * t, v = a.v * w0 + b.v * s + c.v * t, cp = campo(u, v); if (q() > cp.d * 1.05) continue; h++;
      const p = mez('p'), n = nor(mez('n')), m = w0 > s && w0 > t ? a : s > t ? b : c, ao = a.ao * w0 + b.ao * s + c.ao * t, D = rumbo(n, u, v), L = cp.l * (.72 + .5 * q()) * (q() < .06 ? 1.22 : 1);
      // se juntan en mechoncitos: cada mechón tira para su lado y riza a su ritmo
      const cu = Math.floor(u * 62 + Math.floor(v * 74) * .5), cv_ = Math.floor(v * 74), z = azar(cu * 7919 + cv_ * 104729), zx = z() - .5, zy = z() - .5, zz = z() - .5, fase = z() * 6.28 + q() * 1.2, giro = z() > .5 ? 1 : -1, rz = .55 + .9 * z(), tm = z();
      const lado = nor(cruz(D, n)), otro = cruz(lado, D), dd = nor([D[0] + zx * .80 + (q() - .5) * .34, D[1] + zy * .55 + (q() - .5) * .26, D[2] + zz * .80 + (q() - .5) * .34]), ro = (q() - .5) * 2.0, an = nor(lado.map((x, k) => x * Math.cos(ro) + otro[k] * Math.sin(ro))), vueltas = L / .0070 * 6.28 * giro, R = .00150 * rz * sm(.002, .010, L), g_ = .00052 * (.8 + .5 * q()) * (.42 + .58 * sm(.10, .75, cp.d)), br = .55 * tm + .45 * q(), no = nor(n.map((x, k) => x * .72 + D[k] * .22 + an[k] * (q() - .5) * .9)), F = []; let cara = 1;
      for (let i = 0; i < 4; i++) {
        const e = i / 3, ca = Math.cos(fase + vueltas * e) * R * e, sa = Math.sin(fase + vueltas * e) * R * e, x = p.map((y, k) => y + dd[k] * L * e + lado[k] * ca + otro[k] * sa - (k === 1 ? L * .10 * e * e : 0) - n[k] * .0006 * (1 - e)), w = g_ * (i === 3 ? 0 : 1 - .25 * e), A0 = (.52 + .48 * e) * (.55 + .45 * ao), nn = nor(no.map((y, k) => y + lado[k] * Math.cos(fase + vueltas * e) * .28));
        if (i < 3) F.push(pon(M, x.map((y, k) => y - an[k] * w), nn, br, e, 41, A0, m.J, m.W, m.G), pon(M, x.map((y, k) => y + an[k] * w), nn, br, e, 41, A0, m.J, m.W, m.G)); else F.push(pon(M, x, nn, br, e, 41, A0, m.J, m.W, m.G));
      }
      if (pto(cruz(an, dd), n) < 0) cara = 0; const tri = (x, y, k) => cara ? M.I.push(x, y, k) : M.I.push(y, x, k);
      for (let i = 0; i < 2; i++) { const o = i * 2; tri(F[o], F[o + 1], F[o + 2]); tri(F[o + 1], F[o + 3], F[o + 2]); } tri(F[4], F[5], F[6]);
    }
    return cierra(M);
  };
  // En línea, la cara nueva viaja como «cx» con una cara de las de siempre: así el que tenga el juego de antes ve una parecida y no la del ampaya
  const rostro = y => y?.cx === 12 ? 12 : y?.cara || 0, viaja = y => { const c = rostro(y), k = Math.max(0, Math.min(12, c | 0)); return k > 11 ? { cara: 8, cx: 12 } : { cara: k }; }, propio = ({ cx, ...y }) => ({ ...y, cara: rostro({ ...y, cx }) });
  const geo = (base, k, cerca) => hecho[k] ||= crece(base, cerca ? (tel ? 4600 : 6500) : 1500);

  // ---------- Trenzas finas: salen de debajo de la gorra, por detrás de las orejas, y caen hasta los hombros ----------
  const trenzas = BI => hilos ||= (() => {
    const q = azar(19), L = 38, SEG = 22, RAD = 6, M = malla(L * ((SEG + 1) * (RAD + 1) + 1)), B = [BI.cabeza, BI.cuello, BI.col2, 0];
    for (let h = 0; h < L; h++) {
      const s = h % 2 ? 1 : -1, c = Math.floor(h / 2) / (L / 2 - 1), an = (98 + 80 * c + (q() - .5) * 5) * Math.PI / 180, capa = h % 3, bo = curva([[90, 1.799], [105, 1.789], [120, 1.781], [140, 1.773], [180, 1.771]], an * 57.3), rb = curva([[90, .097], [105, .098], [120, .100], [140, .105], [180, .110]], an * 57.3), r0 = rb - .0115 + .0015 * capa, y0 = bo + .016,  largo = (.205 + .055 * q()) * (1 - .10 * c), gr = .0040 + .0010 * q(), onda = q() * 6.28, fl = (q() - .5) * .020, ba = (q() - .5) * .016, tono = q(), F = [];
      // el camino: pega a la cabeza, pasa la nuca y se abre sobre el cuello del uniforme
      const cam = t => { const y = y0 - largo * t, e = sm(.10, .62, t), a = an + (.10 - .20 * c) * e, rr = r0 + (.0125 + .0030 * capa) * sm(.07, .26, t) - .012 * sm(.30, .62, t) + .034 * sm(.62, 1, t) * (1 - .35 * c); return [(Math.sin(a) * rr + Math.sin(onda + t * 7) * .0022 * t + fl * t * t) * s, y, .020 - .008 * sm(.1, .5, t) + Math.cos(a) * rr + Math.cos(onda * 1.7 + t * 6) * .0024 * t + ba * t * t]; };
      for (let i = 0; i <= SEG; i++) {
        const t = i / SEG, p = cam(t), a = cam(Math.min(1, t + .02)), b = cam(Math.max(0, t - .02)), d = nor(a.map((x, k) => x - b[k])), e1 = nor(cruz(d, [0, 0, 1])), e2 = cruz(d, e1), g = gr * (1 - .34 * t) * (1 - .12 * Math.cos(t * 40 + onda)), wc = 1 - .62 * sm(.25, .95, t), W = [Math.round(255 * wc), Math.round(255 * (1 - wc) * .55), 0, 0]; W[2] = 255 - W[0] - W[1];
        for (let k = 0; k <= RAD; k++) { const f = k / RAD * 6.2832, n = e1.map((x, j) => x * Math.cos(f) + e2[j] * Math.sin(f)); F.push(pon(M, p.map((x, j) => x + n[j] * g), n, k / RAD, t * largo / .0100 + tono * 8, 43, (.30 + .70 * sm(0, .30, t)) * (.72 + .28 * (capa / 2)), B, W)); }
      }
      const pu = cam(1.0), tip = pon(M, [pu[0], pu[1] - .006, pu[2]], [0, -1, 0], .5, largo / .01 + tono * 8, 43, 1, B, [97, 87, 71, 0]);
      for (let i = 0; i < SEG; i++) for (let k = 0; k < RAD; k++) { const a = F[i * (RAD + 1) + k], b = F[i * (RAD + 1) + k + 1], c_ = F[(i + 1) * (RAD + 1) + k], d = F[(i + 1) * (RAD + 1) + k + 1]; M.I.push(a, b, c_, b, d, c_); }
      for (let k = 0; k < RAD; k++) M.I.push(F[SEG * (RAD + 1) + k], F[SEG * (RAD + 1) + k + 1], tip);
    }
    return cierra(M);
  })();
  // Cuelgan de verdad: buscan el suelo, se quedan atrás cuando la cabeza se mueve y se mecen hasta parar
  const qa = new THREE.Quaternion(), va = new THREE.Vector3(), vb = new THREE.Vector3(), vc = new THREE.Vector3(), es = new THREE.Vector3(), ab = new THREE.Vector3(0, -.19, 0);
  const cuelga = (P, dt) => {
    const u = P.mat.userData.u.uTre.value, ca = P.hu[Pel.BI.cabeza]; ca.updateWorldMatrix(true, false); ca.matrixWorld.decompose(va, qa, es); const sx = P.g.scale.x < 0 ? -1 : 1;
    const S = P.tre ||= { p: new THREE.Vector3(), v: new THREE.Vector3(), q: 1 }, h = Math.min(.04, Math.max(0, dt)); vb.copy(ab).applyMatrix4(ca.matrixWorld); // la punta, si no se moviera
    vc.copy(vb).sub(va); const l = vc.length(); vc.set(-vc.x, -l - vc.y, -vc.z).multiplyScalar(.42); vc.add(vb); // hacia el suelo
    if (S.q || S.p.distanceTo(vc) > .6) { S.p.copy(vc); S.v.set(0, 0, 0); S.q = 0; } else for (let i = 0; i < 2; i++) { const k = h / 2; S.v.addScaledVector(es.copy(vc).sub(S.p), 150 * k).multiplyScalar(Math.exp(-7 * k)); S.p.addScaledVector(S.v, k); }
    es.copy(S.p).sub(vb); const m = es.length(); if (m > .075) es.multiplyScalar(.075 / m); qa.invert(); if (sx < 0) { ca.matrixWorld.decompose(va, qa, vc); const M = cuelga.m ||= new THREE.Matrix3(); M.setFromMatrix4(ca.matrixWorld).invert(); es.applyMatrix3(M); } else es.applyQuaternion(qa); u.copy(es);
  };
  // La cara 13 viene con su barba tupida y sus trenzas finas; si te devuelves a otra, vuelve lo que tenías
  let antes = null; const combina = (b, an) => {
    if (b.cara === 12 && an !== 12) { antes = [b.barba || 0, b.trenzas || 0]; b.barba = TUPIDA; b.trenzas = FINAS; return true; }
    if (an === 12 && b.cara !== 12 && antes) { const [x, y] = antes; antes = null; if (b.barba === TUPIDA) b.barba = x; if (b.trenzas === FINAS) b.trenzas = y; return true; } return false;
  };
  // Al escoger cara, barba o trenzas, la cámara se acerca para verla bien, y la cabeza se vira despacio de un lado al otro
  const ensaya = (y, e) => {
    if (modo !== 'menu' || !yo) return; if (yo.o.guante) { yo.quitar(); yo = heroe(y, e, true); Mo.S.add(yo.g); ponMenu(); }
    const el = yo, t0 = reloj, s = lado(), v0 = UI.vista, r = $('#panel').getBoundingClientRect(), al = Mo.w / Mo.h < 1 && r.width > Mo.w * .85; yo.casco(false); camMenu(false); if (al) Cam.vista = clamp(.5 - (r.top / 2 + 8) / Mo.h, 0, .36); yo.g.updateMatrixWorld(true);
    const c = V().setFromMatrixPosition(yo.hu[Pel.BI.cabeza].matrixWorld), m = V(c.x, c.y + .045, c.z), p = V(c.x + .05, c.y + .06, c.z + (al ? 1.02 / clamp(r.top / Mo.h, .3, .7) : 1.75)); Cam.va_(p, m, 20, 4);
    const mio = paso = () => { const t = reloj - t0; if (yo !== el || modo !== 'menu' || UI.vista !== v0 || !$('[data-c=trenzas]') || t > 7.5) { if (paso === mio) paso = null; if (modo === 'menu' && UI.vista !== 'portada') camMenu(false); if (yo === el && modo === 'menu') ponMenu(); return; } yo.g.rotation.y = s * (.10 + .95 * Math.sin(t * .95)); };
  };
  return { TUPIDA, FINAS, ensaya, combina, rostro, viaja, propio, campo, textura, geo, trenzas, cuelga };
})();
