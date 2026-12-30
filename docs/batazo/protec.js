// Protectores del bateador: codera, espinillera, muñequeras, quijada del casco y el mitón para correr. Se moldean sobre el cuerpo del pelotero, por eso quedan pegados y se mueven con él.
const Prot = {
  L: [['cod', 'Codera'], ['esq', 'Espinillera'], ['mun', 'Muñequeras'], ['qui', 'Quijada en el casco'], ['mit', 'Mitón para correr']],
  C: ['', '#17191d', '#efede6', '#c8202c', '#1d4fc0', '#e0a42a', '#ff3f8f', '#35d873'], // el primero es el color del equipo
  G: ['#f4f3ee', '#17191d', '', '#c8202c', '#1d4fc0', '#e0a42a', '#ff3f8f', '#35d873'], // guantillas: el tercero es el del equipo
  hay: y => !!y && Prot.L.some(([k]) => y[k]),
  de(y, e) { // lo que lleva puesto, para vestirlo
    const eq = e?.osc ? '#1a1b1f' : e?.c || '#1d4fc0', o = { guantilla: Prot.G[y.gco | 0] || eq }; if (!Prot.hay(y)) return o; for (const [k] of Prot.L) o[k] = y[k] ? 1 : 0; o.prot = Prot.C[y.pco | 0] || eq; return o;
  },
  copia: y => { const o = {}; for (const [k] of Prot.L) if (y?.[k]) o[k] = 1; const n = v => clamp(Math.floor(Number(v) || 0), 0, 7); if (n(y?.pco)) o.pco = n(y.pco); if (n(y?.gco)) o.gco = n(y.gco); return o; }, // lo que se guarda y lo que viaja al otro teléfono
  azar(h) { const o = {}; if (h % 5 < 3) o.cod = 1; if (h % 7 < 4) o.esq = 1; if (h % 4 === 1) o.mun = 1; if (h % 3 === 0) o.qui = 1; if (h % 6 === 2) o.pco = 1; if (h % 5 === 4) o.gco = 1 + h % 2; return o; }, // los que no son personas también se protegen, cada uno a su manera
  clara: c => { const q = new THREE.Color(c); return q.r * .3 + q.g * .59 + q.b * .11 > .32; },
};
{
  const K = {}, n0 = V(), J = n => V(...Pel.J[Pel.BI[n]]);
  const junta = () => ({ p: [], u: [], z: [], j: [], w: [], i: [] });
  // pesos del esqueleto en un sitio: los del cuerpo que está debajo, promediados, para que la pieza no se tuerza
  const pesos_ = (S, t) => { const q = {}; for (const v of S) { const a = Math.exp(-(((v.t - t) / v.st) ** 2)); if (a < .02) continue; for (const [j, w] of v.s) q[j] = (q[j] || 0) + w * a; } const L = Object.entries(q).sort((a, b) => b[1] - a[1]).slice(0, 4), s = L.reduce((x, y) => x + y[1], 0) || 1; while (L.length < 4) L.push([0, 0]); return [L.map(x => +x[0]), L.map(x => x[1] / s)]; };
  // la piel (o la tela) que queda alrededor de un hueso: cuánto mide para cada lado
  const cerca = (mallas, zonas, A, d, L, u, w, st, sa, tope) => {
    const S = []; for (const n of mallas) { const G = Pel.geo(n).attributes, P = G.position.array, N = G.normal.array, Z = G.aZ.array, Ji = G.skinIndex.array, W = G.skinWeight.array; for (let v = 0; v < P.length / 3; v++) { if (!zonas.includes(Z[v * 2])) continue; n0.set(P[v * 3], P[v * 3 + 1], P[v * 3 + 2]).sub(A); const t = n0.dot(d); if (t < -.06 || t > L + .06) continue; n0.addScaledVector(d, -t); const r = n0.length(); if (r > tope || r < .008) continue; if ((N[v * 3] * n0.x + N[v * 3 + 1] * n0.y + N[v * 3 + 2] * n0.z) / r < 10) continue; const s = []; for (let k = v * 4; k < v * 4 + 4; k++) if (W[k]) s.push([Ji[k], W[k] / 255]); S.push({ t, a: Math.atan2(n0.dot(w), n0.dot(u)), r, s, st, sa }); } }
    return S;
  };
  const radio = (S, t, a) => { let s = 0, q = 0; for (const v of S) { let d = v.a - a; d = Math.atan2(Math.sin(d), Math.cos(d)); const e = Math.exp(-(((v.t - t) / v.st) ** 2) - (d / v.sa) ** 2); s += e; q += e * v.r; } return s > 1e-6 ? q / s : null; };
  const cose = (O, f, c, base, r) => { for (let i = 0; i < f - 1; i++) for (let k = 0; k < c - 1; k++) { const a = base + i * c + k, b = a + 1, e = a + c, g = e + 1; r ? O.i.push(a, b, e, b, g, e) : O.i.push(a, e, b, b, e, g); } };
  // una concha pegada al cuerpo. de, a: el hueso; mira: para dónde queda; ang: cuánto abraza; t0, t1: desde dónde hasta dónde, en metros
  const concha = (O, { de, a, mira, ang, t0, t1, alza = .004, gros = .010, nt = 9, na = 13, zona = 27, mallas = ['cuerpo'], zonas = [0], st = .02, sa = .30, tope = .11, forma = () => 1, filo = .10, abre = null }) => {
    const A = J(de), B = J(a), d = B.clone().sub(A), L = d.length(); d.divideScalar(L); const u = V(...mira); u.addScaledVector(d, -u.dot(d)).normalize(); const w = V().crossVectors(d, u), S = cerca(mallas, zonas, A, d, L, u, w, st, sa, tope), base = O.p.length / 3, R = [];
    for (let i = 0; i < nt; i++) { const q = []; for (let k = 0; k < na; k++) { const v = i / (nt - 1), x = k / (na - 1), t = lerp(t0, t1, v); q.push(radio(S, t, lerp(-1, 1, x) * (abre ? abre(v) : 1) * ang) ?? .05); } R.push(q); }
    for (let n = 0; n < 2; n++) { const Q = R.map(q => q.slice()); for (let i = 0; i < nt; i++) for (let k = 0; k < na; k++) { let s = 0, m = 0; for (let a_ = -1; a_ < 2; a_++) for (let b = -1; b < 2; b++) { const r = Q[i + a_]?.[k + b]; if (r !== undefined) { s += r; m++; } } R[i][k] = Math.max(Q[i][k] - .0015, s / m); } }
    const F = nt + 2, C = na + 2; // una vuelta más por fuera, que baja hasta la piel
    for (let i = 0; i < F; i++) { const ii = clamp(i - 1, 0, nt - 1), v = ii / (nt - 1), t = lerp(t0, t1, v) + (i === 0 ? -.004 : i === F - 1 ? .004 : 0) * Math.sign(t1 - t0), [jj, ww] = pesos_(S, t); for (let k = 0; k < C; k++) { const kk = clamp(k - 1, 0, na - 1), x = kk / (na - 1), borde = i === 0 || i === F - 1 || k === 0 || k === C - 1, hw = (abre ? abre(v) : 1) * ang, an = lerp(-1, 1, x) * hw + (k === 0 ? -.05 : k === C - 1 ? .05 : 0), e = Math.min(x, 1 - x, Math.min(v, 1 - v) * 1.2) / filo, al = borde ? -.004 : alza + gros * Math.sqrt(clamp(e)) * forma(x, v), r = R[ii][kk] + al; n0.copy(A).addScaledVector(d, t).addScaledVector(u, Math.cos(an) * r).addScaledVector(w, Math.sin(an) * r); O.p.push(n0.x, n0.y, n0.z); O.u.push(x, v); O.z.push(zona, borde ? 90 : 255); O.j.push(...jj); O.w.push(...ww); } }
    cose(O, F, C, base, true);
  };
  const cierra = O => { const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(O.p, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(O.u, 2)); g.setAttribute('aZ', new THREE.BufferAttribute(new Uint8Array(O.z), 2)); g.setAttribute('skinIndex', new THREE.BufferAttribute(new Uint8Array(O.j), 4)); g.setAttribute('skinWeight', new THREE.Float32BufferAttribute(O.w, 4)); g.setIndex(O.i); g.computeVertexNormals(); g.boundingSphere = new THREE.Sphere(V(0, 1, 0), 1.6); return g; };
  const PI = Math.PI;
  const codera = O => {
    const h = { de: 'antL', a: 'manoL', mira: [.92, .25, -.86] };
    concha(O, { ...h, ang: 1.30, t0: .004, t1: .148, gros: .013, nt: 11, na: 15, abre: v => .80 + .24 * Math.sin(PI * clamp(v * 1.15)) - .10 * v, forma: (x, v) => .72 + .28 * Math.exp(-(((x - .5) / .22) ** 2)) + .16 * Math.exp(-(((v - .22) / .16) ** 2)) });
    for (const t of [.040, .116]) concha(O, { ...h, ang: PI, t0: t - .011, t1: t + .011, alza: .0050, gros: .0018, nt: 3, na: 29, zona: 29, filo: .3, st: .014, sa: .22 });
  };
  const espinillera = (O, medias, zp) => {
    const M = { mallas: medias ? ['cuerpo', 'medias'] : ['cuerpo'], zonas: medias ? [17] : [2], tope: .13, st: .034, sa: .42 }, h = { de: 'piernaL', a: 'pieL', mira: [.34, 0, 1], ...M };
    concha(O, { ...h, zona: 31, ang: 1.12, t0: medias ? .108 : .085, t1: .366, alza: medias ? .005 : .010, gros: .014, nt: 15, na: 13, abre: v => 1.02 - .30 * v + .10 * Math.sin(PI * v), forma: (x, v) => .70 + .30 * Math.exp(-(((x - .5) / .20) ** 2)) });
    for (const t of [.150, .300]) concha(O, { ...h, ang: PI, t0: t - .014, t1: t + .014, alza: medias ? .004 : .010, gros: .002, nt: 3, na: 25, zona: 29, filo: .3 });
    concha(O, { zona: 31, de: 'pieL', a: 'puntaL', mira: [.10, 1, .35], ang: .86, t0: .030, t1: .118, alza: .007, gros: .009, nt: 7, na: 11, mallas: [zp ? 'cuerpo#' + zp : 'cuerpo'], zonas: [zp ? 32 : 4], tope: .12, st: .026, sa: .40 }); // la lengua que tapa el empeine
  };
  const munequera = (O, s) => concha(O, { de: 'ant' + s, a: 'mano' + s, mira: [s === 'L' ? .73 : -.73, .68, 0], ang: PI, t0: .176, t1: .236, alza: .0048, gros: .0035, nt: 5, na: 25, zona: 28, st: .03, sa: .5, filo: .22 });
  Prot.geo = o => { const k = [o.cod, o.esq, o.mun, o.esq && o.medias].map(x => x ? 1 : 0).join('') + (o.esq && o.zp || ''); if (K[k]) return K[k]; const O = junta(); if (o.cod) codera(O); if (o.esq) espinillera(O, o.medias, o.zp); if (o.mun) { munequera(O, 'L'); munequera(O, 'R'); } return K[k] = cierra(O); };
  Prot.suelta = () => K.s ||= (() => { const g = Prot.geo({ cod: 1 }).clone(); g.computeBoundingBox(); const c = g.boundingBox.getCenter(V()); g.translate(-c.x, -c.y, -c.z); g.boundingSphere = new THREE.Sphere(V(), .3); return g; })(); // la codera en el suelo
  // dos caras y su canto: para lo que se ve por los dos lados
  const lamina = (O, f, c, fuera, dentro, hueso, zona) => { const j = Pel.BI[hueso]; for (const [q, s] of [[fuera, 0], [dentro, 1]]) { const base = O.p.length / 3; for (let i = 0; i < f; i++) for (let k = 0; k < c; k++) { const p = q(k / (c - 1), i / (f - 1)); O.p.push(p.x, p.y, p.z); O.u.push(k / (c - 1), i / (f - 1)); O.z.push(zona, s ? 150 : 255); O.j.push(j, 0, 0, 0); O.w.push(1, 0, 0, 0); } const n = O.i.length; cose(O, f, c, base); if (s) for (let a = n; a < O.i.length; a += 3) { const t = O.i[a]; O.i[a] = O.i[a + 1]; O.i[a + 1] = t; } } };
  Prot.quijada = () => K.q ||= (() => { // sale de la oreja del casco y cubre la mandíbula, separada de la cara
    const O = junta(), an = x => lerp(66, 13, x) * PI / 180, ra = x => lerp(.119, .163, smooth(x * 1.02)) + .004 * Math.sin(PI * x), ab = x => lerp(1.668, 1.664, x) - .010 * Math.sin(PI * clamp(x * 1.1)) + .016 * smooth((x - .80) / .20), ar = x => lerp(1.752, 1.700, smooth(x * 1.35)) - .013 * smooth((x - .82) / .18);
    const pt = (x, y, d) => { const a = an(x), v = .5 - .5 * Math.cos(PI * y), r = ra(x) + d - .006 * (2 * y - 1) ** 2; return V(Math.sin(a) * r, lerp(ab(x), ar(x), v), Math.cos(a) * r); }; lamina(O, 9, 15, (x, y) => pt(x, y, .0030 * Math.sqrt(Math.sin(PI * clamp(y, .001, .999)))), (x, y) => pt(x, y, -.0032 * Math.sqrt(Math.sin(PI * clamp(y, .001, .999)))), 'cabeza', 9); return cierra(O);
  })();
  Prot.miton = () => K.m ||= (() => { // una paleta acolchada: la mano entra y los dedos no se doblan contra la base
    const O = junta(), [W, S, F, N] = Pel.info.mL.map(a => V(...a)), c = W.clone().addScaledVector(F, .098).addScaledVector(N, .006), f = 15, k = 21, base = 0, j = Pel.BI.manoL; for (let i = 0; i < f; i++) { const v = i / (f - 1), e = lerp(-1, 1, v), h = Math.pow(Math.max(0, 1 - Math.abs(e) ** 5), .5), an = lerp(.043, .064, smooth(v * 1.8)) * Math.max(.02, h), gr = lerp(.024, .021, v) * Math.max(.02, h); for (let q = 0; q < k; q++) { const a = q / (k - 1) * 2 * PI, x = Math.sign(Math.cos(a)) * Math.abs(Math.cos(a)) ** .62, y = Math.sign(Math.sin(a)) * Math.abs(Math.sin(a)) ** .75; n0.copy(c).addScaledVector(F, e * .138).addScaledVector(S, x * an).addScaledVector(N, y * gr); O.p.push(n0.x, n0.y, n0.z); O.u.push(q / (k - 1), v); O.z.push(30, 255); O.j.push(j, 0, 0, 0); O.w.push(1, 0, 0, 0); } } cose(O, f, k, base); return cierra(O);
  })();
}
