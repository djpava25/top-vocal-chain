// Jugadores: cuerpo, uniforme, caras de foto real, movimiento capturado y manos que de verdad agarran la bola.
const Jug = { listo: false, ES: 1.045, rim: { value: new THREE.Color(.30, .34, .42) }, amb: { value: 1 } }; // rim: la luz que les pega por detrás; amb: cuánta luz de ambiente hay
{
  let D, buf, A, abuf, nb, BI, ORD = []; const geos = {}, T = {}, HD = {}, d = 'datos/';
  Jug.VIRTUAL = {}; Jug.GESTOS = {}; // movimientos hechos por código (perreo.js): su base capturada y lo que le cambian encima
  const C3 = c => new THREE.Color(c), lin3 = a => new THREE.Vector3(a[0], a[1], a[2]);
  Jug.T = T;
  Jug.cargar = async () => {
    const lista = [Carga.json(d + 'jug.json'), Carga.bin(d + 'jug.geo.json'), Carga.json(d + 'clips.json'), Carga.bin(d + 'clips.geo.json'), Carga.tex(d + 'uni_n.webp', { an: 8 }), Carga.tex(d + 'uni_c.webp', { an: 8 }), Carga.tex(d + 'ojo.webp', { srgb: 1 }), Carga.tex(d + 'barbas.webp'), Carga.tex(d + 'caras.webp', { srgb: 1, an: 4 }), Carga.tex(d + 'cara1n.webp'), Carga.tex(d + 'tatuajes.webp', { an: 4 }), Carga.tex(d + 'poros.webp', { rep: true, an: 4 })];
    const le = letras(); [D, buf, A, abuf, T.n, T.c, T.ojo, T.bar, T.caras, T.cn, T.tat, T.por] = await Promise.all(lista); await le;
    const I = Jug.info = D._; nb = I.h.length; BI = Jug.BI = Object.fromEntries(I.h.map((h, i) => [h, i])); const falta = new Set(I.h.keys()); while (falta.size) for (const i of falta) if (I.p[i] < 0 || !falta.has(I.p[i])) { ORD.push(i); falta.delete(i); }
    molde(); prepara(); for (const [n, [base, dur]] of Object.entries(Jug.VIRTUAL)) { const b = clip(base); A.c[n] = { q: b.q, p: b.p, n: b.n, f: b.f, d: dur, r: null }; } Jug.clips = A; Jug.listo = true;
  };
  Jug.cara = i => HD[i] ||= Promise.all([Carga.json(`${d}cab${i}.json`), Carga.bin(`${d}cab${i}.geo.json`), Carga.tex(`${d}cara${i}.webp`, { srgb: 1, an: 8 }), Carga.tex(`${d}cara${i}n.webp`, { an: 8 })]).then(([j, b, c, n]) => HD[i].ok = { g: arma(j, b, '', i === 4 ? 4 : 0), c, n }).catch(e => { delete HD[i]; throw e; });
  const az = (x, y, z) => { const s = Math.sin(x * 12.99 + y * 78.23 + z * 37.72) * 43758.5; return s - Math.floor(s); }, rui = (x, y, z) => { const a = Math.floor(x), b = Math.floor(y), c = Math.floor(z), f = x - a, g = y - b, h = z - c, u = f * f * (3 - 2 * f), v = g * g * (3 - 2 * g), w = h * h * (3 - 2 * h); let s = 0; for (let k = 0; k < 8; k++) s += az(a + (k & 1), b + (k >> 1 & 1), c + (k >> 2)) * (k & 1 ? u : 1 - u) * (k >> 1 & 1 ? v : 1 - v) * (k >> 2 ? w : 1 - w); return s; };
  const raya4 = (u, v) => { const d = Math.abs(u - .5), m = (a, b, x) => { const t = clamp((x - a) / (b - a)); return t * t * (3 - 2 * t); }; let f = lerp(.835, .775, m(.10, .20, d)); f = lerp(f, .60, m(.195, .26, d)); f = lerp(f, .39, m(.365, .395, d)); return v - f; }; // la cara 4 trae el afro pegado: por encima de esta raya es pelo
  // el brazo y el hombro son dos pedazos: entre los dos se colaba la luz del fondo en puntitos. Una solapa por debajo tapa la rendija
  const solapa = (fp, n3, z, ix) => {
    const K = new Map(), M = new Int32Array(fp.length / 3), E = new Map(); for (let i = 0; i < M.length; i++) { const k = Math.round(fp[i * 3] * 2500) + ',' + Math.round(fp[i * 3 + 1] * 2500) + ',' + Math.round(fp[i * 3 + 2] * 2500); if (!K.has(k)) K.set(k, i); M[i] = K.get(k); }
    const va = i => z[i * 2] === 0 && fp[i * 3 + 1] > 1.33 && Math.abs(fp[i * 3]) > .165; for (let t = 0; t < ix.length; t += 3) for (let k = 0; k < 3; k++) { const a = ix[t + k], b = ix[t + (k + 1) % 3]; if (!va(a) || !va(b) || M[a] === M[b]) continue; const u = Math.min(M[a], M[b]), v = Math.max(M[a], M[b]), c = u * 65536 + v, q = E.get(c); if (q) q.n = 2; else E.set(c, { a, b, n: 1 }); }
    const O = new Map(), L = [...E.values()].filter(e => e.n === 1); for (const { a, b } of L) { const ex = fp[b * 3] - fp[a * 3], ey = fp[b * 3 + 1] - fp[a * 3 + 1], ez = fp[b * 3 + 2] - fp[a * 3 + 2]; for (const i of [a, b]) { const nx = n3[i * 3] / 127, ny = n3[i * 3 + 1] / 127, nz = n3[i * 3 + 2] / 127, o = O.get(i) || [0, 0, 0]; o[0] += ey * nz - ez * ny; o[1] += ez * nx - ex * nz; o[2] += ex * ny - ey * nx; O.set(i, o); } }
    const e = [...O.keys()], p = [], id = new Map(e.map((i, k) => [i, k])); for (const i of e) { const o = O.get(i), l = Math.hypot(...o) || 1; for (let j = 0; j < 3; j++) p.push(fp[i * 3 + j] + o[j] / l * .008 - n3[i * 3 + j] / 127 * .0025); } return L.length ? { e, p, L, id } : null;
  };
  const FLECO = [[30, .0045], [31, .0100]], TWIST = [[32, .0030], [33, .0065], [34, .0100], [35, .0135], [36, .0170]]; // capas de pelitos sueltos por encima del pelo, para que el borde no parezca un casco; los twists son conitos hechos con capas
  const arma = (m, b, modo, corto) => { // corto: los twists parados parecían púas; se dejan a media altura
    const g = new THREE.BufferGeometry(); let c = m.nv; const p = new Int16Array(b, m.p, c * 4), n4 = new Int8Array(b, m.n, c * 4), nu = new Uint16Array(b, m.uv, c * 2); let fp = new Float32Array(c * 3), n3 = new Int8Array(c * 3), fu = new Float32Array(c * 2), sj = new Uint8Array(b, m.j, c * 4).slice(), sw = new Uint8Array(b, m.w, c * 4).slice(), z = new Uint8Array(b, m.z, c * 2).slice(), ix = new Uint16Array(b, m.i, m.nt * 3), G = m.g !== undefined ? [0, 1, 2].map(k => new Int8Array(b, m.g + k * c * 4, c * 4)) : null;
    for (let i = 0; i < c; i++) for (let j = 0; j < 3; j++) { fp[i * 3 + j] = p[i * 4 + j] / 32767 * m.e; n3[i * 3 + j] = n4[i * 4 + j]; } for (let i = 0; i < c * 2; i++) fu[i] = nu[i] / 32768;
    { // los puntos repetidos en las costuras comparten la misma normal: si no, al engordar el músculo se abría una rendija en el hombro
      const M_ = new Map(), S = new Float32Array(c * 3), D_ = new Int32Array(c); for (let i = 0; i < c; i++) { const k = (p[i * 4] + 32768) * 4294967296 + (p[i * 4 + 1] + 32768) * 65536 + p[i * 4 + 2] + 32768; const q = M_.get(k); let d = i; if (q !== undefined) { for (const j of q) if (n3[j * 3] * n3[i * 3] + n3[j * 3 + 1] * n3[i * 3 + 1] + n3[j * 3 + 2] * n3[i * 3 + 2] > 6500) { d = j; break; } if (d === i) q.push(i); } else M_.set(k, [i]); D_[i] = d; for (let j = 0; j < 3; j++) S[d * 3 + j] += n3[i * 3 + j]; }
      for (let i = 0; i < c; i++) { const d = D_[i] * 3, l = 127 / (Math.hypot(S[d], S[d + 1], S[d + 2]) || 1); for (let j = 0; j < 3; j++) n3[i * 3 + j] = Math.round(S[d + j] * l); } }
    let aB = null; const dobla = e => { const k = e.length, mas = (a, s) => { const o = new a.constructor(a.length + k * s); o.set(a); for (let i = 0; i < k; i++) for (let j = 0; j < s; j++) o[(c + i) * s + j] = a[e[i] * s + j]; return o; }; fp = mas(fp, 3); if (aB) aB = mas(aB, 3); n3 = mas(n3, 3); fu = mas(fu, 2); sj = mas(sj, 4); sw = mas(sw, 4); z = mas(z, 2); G &&= G.map(a => mas(a, 4)); c += k; return c - k; };
    const fa = z.some((v, i) => !(i & 1) && v === 20) && faldon(fp, ix); if (fa) { const k = dobla(fa.de); fp.set(fa.p, k * 3); ix = fa.ix; }
    if (corto === 2) for (let i = 0; i < c; i++) if (z[i * 2] === 15) { const a = i * 3; fp[a] *= .56; fp[a + 1] = 1.918 + (fp[a + 1] - 1.918) * .60; fp[a + 2] = -.02 + (fp[a + 2] + .02) * .56; } if (corto === 1) for (let i = 0; i < c; i++) if (z[i * 2] === 15) { const a = i * 3, x = fp[a], y = fp[a + 1] - 1.76, w = fp[a + 2] + .01, l = Math.hypot(x, y, w), q = l > .108 ? (.108 + (l - .108) * .56) / l : 1; fp[a] = x * q; fp[a + 1] = 1.76 + y * q; fp[a + 2] = w * q - .01; } if (modo) aprieta(fp, modo); aB = fp.slice(); { const so = z.some((v, i) => !(i & 1) && v === 1) && solapa(fp, n3, z, ix); if (so) { const k = dobla(so.e); fp.set(so.p, k * 3); const T = []; for (const { a, b } of so.L) { const u = k + so.id.get(a), v = k + so.id.get(b); T.push(b, a, u, b, u, v); } const o = new Uint16Array(ix.length + T.length); o.set(ix); o.set(T, ix.length); ix = o; } }
    if (corto === 4 || z.some((v, i) => !(i & 1) && v === 16)) { // el pelo: mechones disparejos y flecos
      const es = Array.from({ length: c }, (_, i) => z[i * 2] === 16 || corto === 4 && z[i * 2] === 20 && raya4(fu[i * 2], fu[i * 2 + 1]) > .012);
      for (let i = 0; i < c; i++) if (es[i]) { const a = i * 3; let x = fp[a], y = fp[a + 1], w = fp[a + 2]; if (corto === 4) { const dx = x / .076, dy = (y - 1.775) / .098, dz = (w - .012) / .098, q = Math.hypot(dx, dy, dz); if (q > 1) { const k = (1 + (q - 1) * .80) / q; x *= k; y = 1.775 + (y - 1.775) * k; w = .012 + (w - .012) * k; } } const f = corto === 4 ? clamp(raya4(fu[i * 2], fu[i * 2 + 1]) / .10) : 1, d = ((rui(x * 40, y * 40, w * 40) - .5) * .012 + (rui(x * 85 + 7, y * 85, w * 85) - .5) * .007) * f / 127; fp[a] = x + n3[a] * d; fp[a + 1] = y + n3[a + 1] * d; fp[a + 2] = w + n3[a + 2] * d; }
      const lev = Float32Array.from({ length: c }, (_, i) => { const x = fp[i * 3] / .078, y = (fp[i * 3 + 1] - 1.775) / .100, w = (fp[i * 3 + 2] - .012) / .100, q = Math.hypot(x, y, w), d = q > 1 ? Math.hypot(fp[i * 3], fp[i * 3 + 1] - 1.775, fp[i * 3 + 2] - .012) * (1 - 1 / q) : 0; return clamp((d - .003) / .016) * (corto === 4 ? clamp(raya4(fu[i * 2], fu[i * 2 + 1]) / .06) : 1); }); // en la raya del pelo el corte es limpio: los flecos nacen más arriba
      if (modo && modo !== 'piel') for (let i = 0; i < c; i++) { const t = Math.abs(Math.atan2(fp[i * 3], fp[i * 3 + 2] + .01)) / Math.PI; lev[i] *= clamp((Math.abs(fp[i * 3 + 1] - lerp(1.836, 1.815, t)) - .018) / .03); }
      if (corto === 1) { const q = []; for (let t = 0; t < ix.length; t += 3) if (z[ix[t] * 2] !== 15) q.push(ix[t], ix[t + 1], ix[t + 2]); ix = Uint16Array.from(q); }
      const base = ix; for (const [zo, al] of corto === 1 ? TWIST : FLECO) { const ma = new Map(), e = [], T = []; for (let t = 0; t < base.length; t += 3) if (es[base[t]] && es[base[t + 1]] && es[base[t + 2]]) for (let k = 0; k < 3; k++) { const v = base[t + k]; if (!ma.has(v)) { ma.set(v, c + e.length); e.push(v); } T.push(ma.get(v)); } const k = dobla(e); for (let i = k; i < c; i++) { z[i * 2] = zo; const h = al * lev[e[i - k]] - .0015 * (1 - lev[e[i - k]]); for (let j = 0; j < 3; j++) fp[i * 3 + j] += n3[i * 3 + j] / 127 * h; } const o = new Uint16Array(ix.length + T.length); o.set(ix); o.set(T, ix.length); ix = o; } }
    estira(fp, n3, sj, sw, z, c); const pon = (n, a, s, nor) => g.setAttribute(n, new THREE.BufferAttribute(a, s, nor)); pon('aB', aB, 3); pon('position', fp, 3); pon('normal', n3, 3, true); pon('uv', fu, 2); pon('skinIndex', sj, 4); pon('skinWeight', sw, 4, true); pon('aZ', z, 2); G?.forEach((a, k) => pon('aG' + k, a, 4, true));
    g.setIndex(new THREE.BufferAttribute(ix, 1)); g.computeBoundingSphere(); g.boundingSphere.radius = 1.7; g.boundingSphere.center.set(0, 1, 0); return g;
  };
  // la cabeza traía el cuello cortado: por detrás se veía un hueco entre la nuca y la camiseta. Se le baja una falda que se mete dentro del cuerpo
  const faldon = (fp, ix) => {
    const K = new Map(), M = new Int32Array(fp.length / 3), E = new Map(); for (let i = 0; i < M.length; i++) { const k = Math.round(fp[i * 3] * 4e3) + ',' + Math.round(fp[i * 3 + 1] * 4e3) + ',' + Math.round(fp[i * 3 + 2] * 4e3); if (!K.has(k)) K.set(k, i); M[i] = K.get(k); }
    for (let t = 0; t < ix.length; t += 3) for (let k = 0; k < 3; k++) { const u = M[ix[t + k]], v = M[ix[t + (k + 1) % 3]]; if (u === v) continue; const q = E.get(v * 65536 + u); if (q) q.n = 2; else E.set(u * 65536 + v, { u, v, n: 1 }); }
    const de = [], p = [], T = [], ya = new Map(), baja = i => { if (!ya.has(i)) { const r = []; for (const [d, a] of [[.022, 1.01], [.055, .97]]) { r.push(M.length + de.length); de.push(i); p.push(fp[i * 3] * a, fp[i * 3 + 1] - d * .97, fp[i * 3 + 2] * a - d * .24); } ya.set(i, r); } return ya.get(i); };
    for (const { u, v, n } of E.values()) if (n === 1 && fp[u * 3 + 1] < 1.70 && fp[v * 3 + 1] < 1.70 && Math.hypot(fp[u * 3], fp[u * 3 + 2]) < .10) { const a = baja(u), b = baja(v); T.push(v, u, a[0], v, a[0], b[0], b[0], a[0], a[1], b[0], a[1], b[1]); }
    if (!T.length) return null; const o = new Uint16Array(ix.length + T.length); o.set(ix); o.set(T, ix.length); return { de, p, ix: o };
  };
  // la cinta aprieta: en el pelado baja hasta la piel, y el pelo se hunde por debajo de ella
  const CIN = [.140, .133, .105, .099, .099, .099, .100], aprieta = (p, modo) => { for (let a = 0; a < p.length; a += 3) { const x = p[a], z = p[a + 2] + .01, r = Math.hypot(x, z), t = Math.abs(Math.atan2(x, z)) / Math.PI * 6, i = Math.min(5, Math.floor(t)), rb = lerp(CIN[i], CIN[i + 1], t - i); let q = r; if (modo === 'piel') q = r * lerp(1, .865, sm(1.0, 2.8, t)); else { const dy = Math.abs(p[a + 1] - lerp(1.836, 1.815, t / 6)); q = Math.min(r, rb - .017 + sm(.022, .046, dy) * .06); } if (r > 1e-4) { p[a] = x * q / r; p[a + 2] = z * q / r - .01; } } };
  // la mano trae los cuatro dedos en un solo hueso: el anular y el meñique pasan a huesos propios, para que se puedan hacer señas.
  // Cada punto se va con la punta de dedo que le queda más cerca andando por la piel, así el corte cae en la membrana y no parte ningún dedo
  const parteDedos = g => { const I = Jug.info, SJ = g.attributes.skinIndex.array, SW = g.attributes.skinWeight.array, P = g.attributes.position, ix = g.index.array; for (const [S, k] of [['L', 0], ['R', 1]]) { const d1 = BI['dedos' + S], d2 = BI['dedos2' + S], M = I['m' + S], o = I.j[BI['mano' + S]], es = new Set(), rep = new Map(), de = new Map(), vec = new Map();
      const en = (i, e) => (P.getX(i) - o[0]) * e[0] + (P.getY(i) - o[1]) * e[1] + (P.getZ(i) - o[2]) * e[2];
      for (let i = 0; i < P.count; i++) for (let j = i * 4; j < i * 4 + 4; j++) if (SW[j] > 0 && (SJ[j] === d1 || SJ[j] === d2)) es.add(i);
      for (const i of es) { const c = Math.round(P.getX(i) * 4000) + ',' + Math.round(P.getY(i) * 4000) + ',' + Math.round(P.getZ(i) * 4000); if (!rep.has(c)) { rep.set(c, i); vec.set(i, new Set()); } de.set(i, rep.get(c)); }
      for (let t = 0; t < ix.length; t += 3) for (let e = 0; e < 3; e++) { const a = de.get(ix[t + e]), b = de.get(ix[t + (e + 1) % 3]); if (a !== undefined && b !== undefined && a !== b) { vec.get(a).add(b); vec.get(b).add(a); } }
      const alto = new Map([...vec.keys()].map(i => [i, en(i, M[2])])), puntas = [];
      for (const i of [...vec.keys()].filter(i => [...vec.get(i)].every(a => alto.get(a) <= alto.get(i) && [...vec.get(a)].every(b => alto.get(b) <= alto.get(i)))).sort((a, b) => alto.get(b) - alto.get(a))) { if (puntas.length < 4 && puntas.every(q => Math.abs(en(q, M[1]) - en(i, M[1])) > .013)) puntas.push(i); }
      puntas.sort((a, b) => en(a, M[1]) - en(b, M[1])); const lejos = new Map(), lado = new Map(), pend = new Set(); puntas.forEach((q, n) => { lejos.set(q, 0); lado.set(q, n >= puntas.length / 2 ? 1 : 0); pend.add(q); });
      while (pend.size) { let a = -1, m = 1e9; for (const i of pend) if (lejos.get(i) < m) { m = lejos.get(i); a = i; } pend.delete(a); for (const b of vec.get(a)) { const d = m + Math.hypot(P.getX(a) - P.getX(b), P.getY(a) - P.getY(b), P.getZ(a) - P.getZ(b)); if (d < (lejos.get(b) ?? 1e9)) { lejos.set(b, d); lado.set(b, lado.get(a)); pend.add(b); } } }
      for (const i of es) if (lado.get(de.get(i))) for (let j = i * 4; j < i * 4 + 4; j++) if (SJ[j] === d1) SJ[j] = nb + k * 2; else if (SJ[j] === d2) SJ[j] = nb + k * 2 + 1; } return g; };
  const geo = n => geos[n] ||= (n.startsWith('cuerpo') ? parteDedos : g => g)(arma(D[n.split('|')[0]], buf, n.split('|')[1], n.startsWith('pelo_twists') ? 1 : n.startsWith('pelo_mota') ? 2 : n.startsWith('cab4_') ? 4 : 0)); Jug.geo = geo;

  /* ---------- A la medida de un jugador de verdad ----------
     El molde venía de hombros anchos, brazos gruesos y piernas cortas. Cada hueso se estira a lo largo y se afina a lo ancho, y la piel lo sigue.
     La estatura no cambia, y el uniforme se pinta con la medida vieja (aB), así que ningún dibujo se corre de sitio. */
  const MED = Jug.MED = { muslo: [1.10, .97], pierna: [1.10, .93], brazo: [1.09, .87], ante: [1.05, .90], mano: [1.03, .98], cadera: [.95, 1, .90], bajo: [.93, .96, .88], pecho: [.93, .96, .88], clav: [.86, .95, .92], cuello: [.95, 1, .95], cabeza: 1.0, corto: .595 };
  let MO = null; const KP = Jug.KP = { v: 1 }; // KP: cuánto más largas quedaron las piernas; los pasos y la cadera se miden con eso
  function molde() {
    const I = Jug.info, H = I.h, J = I.j.map(j => [...j]), n = H.length, S = new Float32Array(n * 9), iS = new Float32Array(n * 9), N_ = I.j.map(j => [...j]);
    const diag = (i, a) => { for (let k = 0; k < 3; k++) { S[i * 9 + k * 4] = a[k]; iS[i * 9 + k * 4] = 1 / a[k]; } };
    const eje = (i, h, [a, b]) => { const u = J[h].map((x, k) => x - J[i][k]), l = Math.hypot(...u); for (let r = 0; r < 3; r++) for (let c = 0; c < 3; c++) { const q = u[r] * u[c] / (l * l), d = r === c ? 1 : 0; S[i * 9 + r * 3 + c] = b * d + (a - b) * q; iS[i * 9 + r * 3 + c] = d / b + (1 / a - 1 / b) * q; } };
    H.forEach((h, i) => diag(i, [1, 1, 1])); const B = k => H.indexOf(k); diag(B('cadera'), MED.cadera); diag(B('col1'), MED.bajo); diag(B('col2'), MED.pecho); diag(B('cuello'), MED.cuello); diag(B('cabeza'), [MED.cabeza, MED.cabeza, MED.cabeza]);
    for (const s of 'LR') { diag(B('clav' + s), MED.clav); eje(B('brazo' + s), B('ant' + s), MED.brazo); eje(B('ant' + s), B('antT' + s), MED.ante); eje(B('antT' + s), B('mano' + s), MED.ante); for (const k of ['mano', 'dedos', 'dedos2', 'pulgar']) eje(B(k + s), B(k === 'mano' ? 'dedos' + s : 'mano' + s), MED.mano); eje(B('muslo' + s), B('pierna' + s), MED.muslo); eje(B('pierna' + s), B('pie' + s), MED.pierna); }
    for (const i of ORD) { const p = I.p[i]; if (p < 0) continue; const d = J[i].map((x, k) => x - J[p][k]); for (let r = 0; r < 3; r++) N_[i][r] = N_[p][r] + S[p * 9 + r * 3] * d[0] + S[p * 9 + r * 3 + 1] * d[1] + S[p * 9 + r * 3 + 2] * d[2]; }
    const dy = J[B('pieL')][1] - N_[B('pieL')][1]; N_.forEach(j => { j[1] += dy; }); const ca = B('cabeza'), g = 1.88 / (N_[ca][1] + (1.88 - J[ca][1]) * MED.cabeza); N_.forEach(j => { for (let k = 0; k < 3; k++) j[k] *= g; }); for (let i = 0; i < n * 9; i++) { S[i] *= g; iS[i] /= g; }
    const lar = (A_, s) => ['musloL', 'piernaL', 'pieL'].map(B).reduce((t, i, k, a) => k ? t + Math.hypot(...A_[i].map((x, q) => x - A_[a[k - 1]][q])) : 0, 0); KP.v = lar(N_) / lar(J); MO = { J, N: N_, S, iS, B: { col2: B('col2'), cuello: B('cuello'), cabeza: B('cabeza') } }; I.j = N_;
  }
  const sm = (a, b, x) => { const t = clamp((x - a) / (b - a)); return t * t * (3 - 2 * t); };
  function estira(p, n, sj, sw, z, c) {
    const { J, N, S, iS, B } = MO; for (let i = 0; i < c; i++) {
      const a = i * 3, zo = z[i * 2]; let x = p[a], y = p[a + 1], w = p[a + 2];
      if (zo === 20) { const k = i * 2 + 1; if (y > 1.778) z[k] = Math.max(z[k], 238); else if (y > 1.655 && y < 1.750 && w > .055 && Math.abs(x) > .018 && Math.abs(x) < .075) z[k] = Math.max(z[k], 218); else if (z[k] < 16) z[k] = 205; } // la sombra calculada venía mal en la frente y en las mejillas: salían manchas como moretones
      if ((zo === 1 || zo === 20) && y > 1.53 && Math.abs(x) < .105) { // el cuello del cuerpo y el de la cabeza se doblan igual: antes se abrían y quedaba una solapa
        const y0 = 1.575 - .30 * w, y1 = 1.675 - .60 * w, u = (y - y0) / (y1 - y0); if (u < 1 && u > -.4 && zo === 20) z[i * 2 + 1] = Math.max(z[i * 2 + 1], 212); if (u > 0 && u < 1) { const h = sm(.35, 1, u), k = 1 - sm(0, .6, u); sj[i * 4] = B.col2; sj[i * 4 + 1] = B.cuello; sj[i * 4 + 2] = B.cabeza; sj[i * 4 + 3] = 0; const A_ = Math.round(k * 255), C_ = Math.round(h * 255); sw[i * 4] = A_; sw[i * 4 + 2] = C_; sw[i * 4 + 1] = Math.max(0, 255 - A_ - C_); sw[i * 4 + 3] = 0; } }
      if ((zo === 1 || zo === 20) && y > 1.47 && y < 1.70 && Math.abs(x) < .115) { const y0 = 1.575 - .30 * w, y1 = 1.675 - .60 * w, u = (y - y0) / (y1 - y0), k = zo === 1 ? sm(-1.1, -.15, u) : 1 - sm(.35, .95, u); if (k > 0) { const r = Math.hypot(x, w + .006) || 1, t = lerp(.50, .06, sm(-.7, .5, u)), m = 1 / Math.hypot(1, t), q = [x / r * m, t * m, (w + .006) / r * m]; for (let j = 0; j < 3; j++) n[a + j] = n[a + j] * (1 - k) + q[j] * 127 * k; } }
      if (zo === 2 && y < .92) { const k = sm(.92, .60, y), cx = Math.sign(x) * lerp(.108, .098, clamp((y - .57) / .3)); x = cx + (x - cx) * (1 - .12 * k); w *= 1 - .11 * k; if (y < .82) y = .82 - (.82 - y) * .84; } // el pantalón: más corto y menos ancho abajo
      let X = 0, Y = 0, Z = 0, a0 = 0, a1 = 0, a2 = 0; const n0 = n[a], n1 = n[a + 1], n2 = n[a + 2];
      for (let k = 0; k < 4; k++) { const q = sw[i * 4 + k] / 255; if (!q) continue; const h = sj[i * 4 + k], s = h * 9, e = J[h], f = N[h], dx = x - e[0], dy = y - e[1], dz = w - e[2]; X += q * (f[0] + S[s] * dx + S[s + 1] * dy + S[s + 2] * dz); Y += q * (f[1] + S[s + 3] * dx + S[s + 4] * dy + S[s + 5] * dz); Z += q * (f[2] + S[s + 6] * dx + S[s + 7] * dy + S[s + 8] * dz); a0 += q * (iS[s] * n0 + iS[s + 1] * n1 + iS[s + 2] * n2); a1 += q * (iS[s + 3] * n0 + iS[s + 4] * n1 + iS[s + 5] * n2); a2 += q * (iS[s + 6] * n0 + iS[s + 7] * n1 + iS[s + 8] * n2); }
      const l = 127 / (Math.hypot(a0, a1, a2) || 1); p[a] = X; p[a + 1] = Y; p[a + 2] = Z; n[a] = Math.round(a0 * l); n[a + 1] = Math.round(a1 * l); n[a + 2] = Math.round(a2 * l);
    }
  }

  /* ---------- Un solo material pinta todo: cada vértice dice de qué está hecho ---------- */
  const VS = `#include <common>
attribute vec2 aZ;attribute vec3 aG0,aG1,aG2,aB;varying vec3 vB;varying vec3 vBn;varying vec2 vZ;varying vec2 vU;uniform float uGor2,uFue,uLar;uniform vec3 uGes,uVue,uVuP;uniform vec4 uVuL,uVuR;`;
  const VB = `#include <begin_vertex>
vB=aB;vBn=normal;vZ=vec2(aZ.x,aZ.y/255.);vU=uv;
transformed+=(aG0*uGes.x+aG1*uGes.y+aG2*uGes.z)*.03;
{float ax=abs(aB.x),y=aB.y;float br=smoothstep(.20,.26,ax)*smoothstep(.62,.50,ax)*step(1.05,y);
 if(aZ.x<.5){transformed+=normal*(uFue*1.05*br);if(y<.80&&ax<.24)transformed+=normal*(uFue*.55*smoothstep(.10,.30,y)+uLar*(.010+.012*smoothstep(.45,.20,y))+(uLar<.5&&y<UMED?.0032:0.));}
 if(aZ.x<.5&&ax<.24&&y>.53&&y<1.02&&uLar<.5)transformed-=normal*.024*smoothstep(CORTO,CORTO+.09,y);
 if(aZ.x>.5&&aZ.x<1.5){float bar=exp(-pow((y-1.12)/.13,2.))*smoothstep(-.04,.10,aB.z);transformed+=normal*(uFue*.55*smoothstep(1.12,1.36,y)+uGor2*(.3+1.2*bar)*smoothstep(1.46,1.30,y));}
 if(aZ.x>1.5&&aZ.x<2.5)transformed+=normal*uGor2*.8*smoothstep(.72,.98,y);}`;
  // la tela se queda atrás cuando el cuerpo arranca o brinca
  const VK = `#include <skinning_vertex>
if(aZ.x>.5&&aZ.x<1.5)transformed+=uVue*(smoothstep(1.30,1.10,aB.y)*smoothstep(1.02,1.08,aB.y)*.55);
else if(aZ.x>1.5&&aZ.x<2.5){transformed+=uVue*(smoothstep(1.00,.60,aB.y)*.35);
 if(uLar<.5){vec4 d=mix(uVuR,uVuL,smoothstep(-.03,.03,aB.x));float l=length(d.xyz),k=smoothstep(.96,.58,aB.y);if(l>1e-4){float s=smoothstep(-.35,.60,dot(objectNormal,d.xyz/l));transformed+=d.xyz*k*s+objectNormal*(sin(aB.y*46.-d.w+atan(aB.z,abs(aB.x)-.1)*2.)*l*.24*k*k*(.35+.65*s));}}}
else if(aZ.x>14.5&&aZ.x<15.5)transformed+=uVuP*max(smoothstep(1.84,1.58,aB.y),smoothstep(1.915,1.985,aB.y));
else if(aZ.x>17.5&&aZ.x<18.5)transformed+=uVuP*(smoothstep(1.70,1.55,aB.y)*.8);`;
  const DIB = `float linea(float d,float w){float f=fwidth(d)+1e-5;return 1.-smoothstep(w-f,w+f,abs(d));}
float dentro(float d){float f=fwidth(d)+1e-5;return smoothstep(-f,f,d);}
float estrella(vec2 p,float r){float a=atan(p.x,p.y),l=length(p);float k=6.28318/5.;a=abs(mod(a+k*.5,k)-k*.5);vec2 q=l*vec2(sin(a),cos(a));vec2 A=vec2(0.,r),B=.40*r*vec2(sin(k*.5),cos(k*.5));vec2 e=B-A,w=q-A;float s=e.x*w.y-e.y*w.x;float h=clamp(dot(w,e)/dot(e,e),0.,1.);return length(w-e*h)*(s<0.?-1.:1.);}
// dibujo del uniforme. p.x: distancia a la costura del lado, p.y: altura, lado: qué tan de lado está
vec3 dibujo(vec3 c,vec2 p,float lado,bool sh,float hilo){int t=int(uDis.x+.5);vec3 la=sh?uPla:uLad;
 if(t==1||t==6){float w=uDis.y+(sh?.010:0.)+(t==6?.030*sin(p.y*9.+1.):.020*smoothstep(1.30,1.05,p.y)*(sh?0.:1.));float e=w-abs(p.x);c=mix(c,la,dentro(e)*lado);c=mix(c,uRib,linea(e,uDis.z)*lado);}
 else if(t==2){c=mix(c,uRi2,linea((fract(hilo/uDis.y)-.5)*uDis.y,uDis.z)*.95);float e=.034-abs(p.x);c=mix(c,la,dentro(e)*lado);c=mix(c,uRib,linea(e,.0035)*lado);}
 else if(t==3){float y=p.y;if(!sh){c=mix(c,uRib,linea(y-1.352,.0040));c=mix(c,uRib,linea(y-1.304,.0040)*step(.5,uDis.w));}float e=.030-abs(p.x)-.012*sin(y*7.);c=mix(c,uRib,linea(e,.0036)*lado);}
 else if(t==4){float y=mod(p.y,.112)-.056;float r=.046;vec2 q=vec2(p.x-.030,y);float e=estrella(q,r);float on=lado*step(uDis.w*vB.x,0.);c=mix(c,la,(1.-smoothstep(-.0012,.0012,abs(e+.0055)-.0055))*on);float e2=estrella(q,r*.52);c=mix(c,uRi2,(1.-smoothstep(-.0012,.0012,abs(e2+.0028)-.0028))*on);}
 else if(t==5){float g=smoothstep(sh?1.05:1.42,sh?.62:1.02,p.y);float dt=step(.5,fract(p.y*52.+floor(hilo*48.)*.5));c=mix(c,la,sh?1.:clamp(g*1.15,0.,1.));}
 else if(t==7){float e=abs(vB.x*.80*sign(vBn.z)+(p.y-(sh?.80:1.24))*1.)-uDis.y;c=mix(c,la,dentro(-e));c=mix(c,uRib,linea(e,uDis.z));}
 return c;}
`;
  const FC = `#include <common>
varying vec3 vB;varying vec3 vBn;varying vec2 vZ;varying vec2 vU;uniform sampler2D tN,tC,tCar,tCarN,tBar,tOjo,tTx,tTat,tPor;
uniform vec4 uCaja,uDis,uTat;uniform vec3 uTin,uTinB,uTinT,uCue,uPie,uBar,uPelo,uCam,uLad,uRib,uRi2,uPan,uPla,uZap,uZa2,uSue,uCal,uCin,uOj,uMan,uManC,uMal,uMalC,uInC,uMun;uniform float uInt,uPico,uLar,uMang,uSurco,uSudor,uAmb,uAfr,uFu,uTraje;uniform vec3 uRim;
float hs(vec3 p){return fract(sin(dot(floor(p),vec3(12.99,78.23,37.72)))*43758.5);}
float nz(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(hs(i),hs(i+vec3(1,0,0)),f.x),mix(hs(i+vec3(0,1,0)),hs(i+vec3(1,1,0)),f.x),f.y),mix(mix(hs(i+vec3(0,0,1)),hs(i+vec3(1,0,1)),f.x),mix(hs(i+vec3(0,1,1)),hs(i+vec3(1,1,1)),f.x),f.y),f.z);}
vec4 rizos(vec3 p){vec3 i=floor(p-.5);float d=9.;vec3 m=vec3(0.);for(int k=0;k<8;k++){vec3 g=i+vec3(float(k&1),float((k>>1)&1),float(k>>2));vec3 o=g+.15+.7*vec3(hs(g),hs(g+19.),hs(g+47.))-p;float e=dot(o,o);if(e<d){d=e;m=o;}}return vec4(m,sqrt(d));}
${DIB}// escote: positivo = piel, en metros
float escote(vec3 q){float x=abs(q.x),k=pow(x/.086,2.3);float yf=mix(1.412+.10*k+.10*x,1.400+1.18*x,uPico),yb=1.480+.045*k;float f=smoothstep(-.030,0.,q.z);float s=mix(1.,mix(2.67*pow(x/.086,1.3)+.1,1.18,uPico),f);return (q.y-mix(yb,yf,f))/sqrt(1.+s*s);}
float cuh(vec3 b){float a=1.575-.30*b.z;return (b.y-a)/(1.675-.60*b.z-a);} // por dónde va del cuello: 0 donde nace, 1 debajo de la quijada
float gRug,gMet,gTela,gPiel,gCav,gFor,gLej,gPor;vec2 gN,gRel;vec3 gRe3;
// piel: relieve de los poros (r), pecas de color (g) y brillo (b), proyectados por los tres lados y pegados al cuerpo
vec3 poros(vec3 p,vec3 n){vec3 w=abs(n);w=w*w*w;w/=w.x+w.y+w.z+1e-5;return texture2D(tPor,p.zy*9.).rgb*w.x+texture2D(tPor,p.xz*9.).rgb*w.y+texture2D(tPor,p.xy*9.).rgb*w.z-.5;}
// el pelo rizo: cada rulito es una celda con su espiral. De lejos se funden en un tono parejo, y así no titila
vec3 rulos(vec3 b){vec3 w=b*230.;w+=1.5*vec3(nz(b*95.),nz(b*95.+9.),nz(b*95.+23.));vec4 r=rizos(w);vec3 n=normalize(vBn),a=normalize(cross(n,vec3(.31,.95,.11))),e=cross(n,a);vec2 q=vec2(dot(r.xyz,a),dot(r.xyz,e));
 float es=.5+.5*sin(atan(q.y,q.x+1e-5)+r.w*14.),k=smoothstep(.88,.08,r.w),ma=nz(b*46.);float lu=mix((.20+.95*k)*(.55+.70*es),.62,gLej);gCav=mix(mix(.50,.92,k),.72,gLej);
 vec3 m=vec3(nz(b*46.+vec3(.12,0.,0.))-ma,nz(b*46.+vec3(0.,.12,0.))-ma,nz(b*46.+vec3(0.,0.,.12))-ma);gRe3=-m*3.2-(a*q.x+e*q.y)*.80*(1.-gLej);gRug=.86;return (uPelo*1.5+vec3(.0070,.0052,.0042))*lu*(.60+.80*ma);}
float raya4(vec2 u){float d=abs(u.x-.5);float f=mix(.835,.775,smoothstep(.10,.20,d));f=mix(f,.60,smoothstep(.195,.26,d));f=mix(f,.39,smoothstep(.365,.395,d));return u.y-f;}`;
  const FM = `{
int z=int(vZ.x+.5);vec3 c=vec3(.8);gRug=.8;gMet=0.;gTela=0.;gPiel=0.;gCav=1.;gFor=0.;gN=vec2(0.);gRel=vec2(0.);gRe3=vec3(0.);gPor=0.;vec3 q=vB/1.045;gLej=smoothstep(.30,1.05,length(fwidth(vB))*230.);
if(z==20){vec2 u=uCaja.xy+vU*uCaja.zw;c=texture2D(tCar,u).rgb;float lu=dot(c,vec3(.3,.6,.1));vec3 k=texture2D(tBar,vU).rgb;float b=clamp(dot(k,uBar),0.,1.);
 #ifdef HEROE
 {float hb=nz(vec3(vU*vec2(620.,300.),1.)),hc=nz(vec3(vU*vec2(1100.,420.),5.));b=clamp(b+(hb*.6+hc*.4-.5)*1.1*b*(1.-b)*2.,0.,1.);b*=.74+.30*hb;}
 #else
 b*=.88;
 #endif
 b*=1.-.55*uAfr;c*=uTin;c=mix(c,(uPelo*1.35+vec3(.0050,.0038,.0030))*(.40+1.2*nz(vec3(vU*vec2(420.,190.),3.))),clamp(b,0.,.93));vec3 e=texture2D(tCarN,vU).rgb;gN=e.xy*2.-1.;gFor=1.;gRug=mix(.62,.47,clamp(e.z*1.5,0.,1.));gRug=mix(gRug,.74,b);gPiel=1.-b;gRug-=.12*uSudor*(1.-b);
 {float hl=1.772-1.05*max(0.,.078-q.z);float un=smoothstep(.98,.30,cuh(vB));c=mix(c,uCue,un);gFor*=1.-.8*un;gRug=mix(gRug,.56,un);gPiel=max(gPiel,un);float pe=smoothstep(-.004,.010,q.y-hl)*smoothstep(.30,.10,lu/max(dot(uTin,vec3(.3,.6,.1)),.05))*(1.-un);gRug=mix(gRug,.86,pe);gPiel*=1.-pe;c=mix(c,uPelo*(.5+.9*nz(vB*420.)),pe*.65);}
 if(uAfr>.5){float l4=dot(texture2D(tCar,u).rgb,vec3(.3,.6,.1)),h4=smoothstep(-.012,.02,raya4(vU))*smoothstep(.12,.045,l4);if(h4>.01){float cv=gCav,rg=gRug;vec3 hc=rulos(vB);c=mix(c,hc,h4);gCav=mix(cv,gCav,h4);gRug=mix(rg,gRug,h4);gRe3*=h4;gFor*=1.-h4;gPiel*=1.-h4;}}}
else if(z==0){vec3 tp=texture2D(tC,vU).rgb;float tq=tp.r-tp.g;c=mix(pow(tp,vec3(2.2))*uTinB,uPie,max(smoothstep(.105,.045,tq),smoothstep(.37,.44,tq)));vec3 e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gFor=1.;gCav=e.z;gRug=.56-.12*uSudor;gPiel=1.;float ax=abs(q.x);
 if(q.y>.86){ // brazos: por dónde va del hombro a la muñeca
  vec3 a=vec3(ax,q.yz),S=vec3(.210,1.428,-.025),E=vec3(.416,1.230,-.019),M=vec3(.588,1.046,.081);float t1=dot(a-S,E-S)/.08167,t2=dot(a-E,M-E)/.07344;bool iz=q.x>0.;
  if(uTat.x>0.){vec2 u=vec2(vU.x<.5?(vU.x-.009)/.269:(.991-vU.x)/.269,(vU.y-.012)/.497);float on=iz?step(1.5,mod(uTat.x,4.)):step(.5,mod(uTat.x,2.));float i=texture2D(tTat,vec2((fract(u.x+uTat.z)+uTat.y)*.25,u.y)).r*step(.06,u.y);c*=mix(vec3(1.),vec3(.26,.27,.30),i*on*uTat.w*smoothstep(-.35,.0,t1));}
  float s=0.;vec3 sc=uManC;
  if(uInt>.5){s=dentro(.55-t1)*step(t2,.3);sc=uInC;}
  if(uMang>.5){s=dentro(.62-t1)*step(t2,.3);sc=uCam;}
  float m=iz?uMan.y:uMan.x;if(m>.5){float v=dentro(t1-.30)*dentro(.93-t2);sc=mix(sc,uManC,v);s=max(s,v);}
  float mu=iz?uMun.y:uMun.x;if(mu>.5){float v=dentro(t2-.80)*dentro(.945-t2);sc=mix(sc,uManC,v);s=max(s,v);}
  if(uTraje>.5){s=dentro(.93-t2);sc=uCam;if(uTraje<1.5)sc=mix(sc,vec3(.80),dentro(t2-.885));else{sc=mix(sc,uLad,dentro(.20-t1));sc=mix(sc,uRib,dentro(t2-.78));}}
  c=mix(c,sc*(.90+.14*nz(vB*620.)),s);gRug=mix(gRug,.70,s);gPiel*=1.-s;gTela=max(gTela,s);gFor=mix(gFor,.35,s);
 }else{ // piernas
  float s=0.;vec3 sc=uCal;bool iz=q.x>0.;
  if(uLar>.5){s=1.;sc=uPan;gFor=.45;}
  else{float m=iz?uMal.y:uMal.x;if(m>.5){s=1.;sc=uMalC;}else if((iz?uMal.z:0.)>.5||(!iz&&uMal.z<-.5)){float v=dentro(q.y-.40)*dentro(.60-q.y);s=v;sc=uMalC;}
   float v=dentro(UMED/1.045-q.y);sc=mix(sc,uCal*(.93+.10*step(.5,fract(atan(q.x-(iz?.113:-.113),q.z)*14.))),v);s=max(s,v);}
  c=mix(c,sc*(.92+.12*nz(vB*560.)),s);gRug=mix(gRug,.72,s);gPiel*=1.-s;gTela=max(gTela,s);gFor=mix(gFor,min(gFor,.45),s);
 }}
else if(z==1){vec3 k=texture2D(tC,vU).rgb,e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gCav=e.z;gFor=1.;gTela=1.;gRug=.80;float es=escote(q);if(uMang>.5)es=min(es,q.y-1.492);if(uTraje>.5)es=min(es,q.y-1.515);
 float ax=abs(q.x),lado=smoothstep(.095,.115,ax)*smoothstep(1.345,1.305,q.y);c=dibujo(uCam,vec2(q.z+.012,q.y),lado,false,vU.x*T_/2048.*1.48);
 vec2 u;vec4 x=vec4(0.);if(vBn.z<-.02){u=vec2(.5-vB.x/.42,(vB.y-1.105)/.42);if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.)x=texture2D(tTx,vec2(u.x,u.y*.5));}else if(vBn.z>.02){u=vec2(.5+vB.x/.42,(vB.y-1.070)/.42);if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.&&(u.x>.26||u.y>.205))x=texture2D(tTx,vec2(u.x,.5+u.y*.5));}
 float rib=max(k.g*step(es,-.02),dentro(es+.0115));if(uMang>.5)rib=dentro(es+.012);c=mix(c,uRib,rib);c=mix(c,x.rgb,x.a*(1.-rib));gRug=mix(gRug,.62,x.a);
 if(uTraje>1.5){float fr=step(0.,vBn.z);c=mix(c,uLad,max(dentro(ax-.135),dentro(q.y-1.47))*(1.-x.a));c=mix(c,uRib,linea(q.x,.0045)*fr*dentro(q.y-1.02));}
 else if(uTraje>.5){float fr=step(0.,vBn.z),h=clamp((q.y-1.17)/.34,0.,1.),an=.008+.078*h,dz=ax-an,v=dentro(-dz)*dentro(q.y-1.17)*fr;c=uCam;c=mix(c,uCam*.45,linea(dz-.016,.006)*dentro(q.y-1.17)*fr);c=mix(c,uCam*1.6+.006,(dentro(.016-dz)-dentro(-dz))*dentro(q.y-1.17)*fr*.6);c=mix(c,vec3(.78,.77,.74),v);c=mix(c,uRib,(1.-smoothstep(.015,.020,ax+max(0.,1.22-q.y)*.3))*dentro(q.y-1.17)*dentro(1.50-q.y)*fr);c=mix(c,vec3(.78,.77,.74),dentro(es+.014));c=mix(c,uCam*.3,linea(q.x,.0022)*dentro(1.17-q.y)*fr);c=mix(c,uCam*.25,(1.-smoothstep(.007,.010,length(vec2(q.x-.012,q.y-1.13))))*fr);}
 #ifdef HEROE
 if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.){float ob=vBn.z<0.?0.:.5;vec2 e2=vec2(1./700.,0.);vec2 b=vec2(u.x,ob+u.y*.5);float gx=texture2D(tTx,b-e2.xy).a-texture2D(tTx,b+e2.xy).a,gy=texture2D(tTx,b-e2.yx*.5).a-texture2D(tTx,b+e2.yx*.5).a;gRel=vec2(gx*sign(vBn.z),gy)*.45;}
 #endif
 c*=.965+.05*nz(vB*vec3(900.,700.,900.));float su=uSudor*smoothstep(.45,.75,nz(vB*vec3(15.,9.,15.))+.35*smoothstep(1.22,1.40,vB.y));c*=1.-.16*su;
 float p=dentro(es);if(p>0.){float un=smoothstep(-1.0,.05,cuh(vB));vec3 pc=mix(pow(k,vec3(2.2))*uTinT,uCue,un);gFor*=1.-.9*un*p;gCav=mix(gCav,.82,un*p);c=mix(c,pc,p);gRug=mix(gRug,.52-.10*uSudor,p);gPiel=p;gTela=1.-p;}
 gCav*=1.-.45*exp(-pow((es+.001)/.0022,2.));}
else if(z==2){vec3 k=texture2D(tC,vU).rgb,e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gCav=e.z;gFor=1.;gTela=1.;gRug=.80;float ax=abs(q.x);float cx=mix(.0,.100,smoothstep(.98,.80,q.y));float lado=smoothstep(.030,.055,ax-cx);
 c=dibujo(uPan,vec2(q.z-.010,q.y),lado,true,vU.x*T_/2048.*1.35)*(.80+.40*k.r);
 if(uLar<.5){float r=max(dentro(.0095-(q.y-.548))*step(.5,uDis.w>=0.?1.:1.),0.);c=mix(c,uRib,r);
  if(vBn.z>.2&&q.x>0.){vec2 u=vec2((q.x-.045)/.105,(q.y-.575)/.082);if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.){vec4 x=texture2D(tTx,vec2(u.x*.25,.5+u.y*.0996));c=mix(c,x.rgb,x.a);}}}
 float w=dentro(q.y-.972);c=mix(c,mix(uRib,uPan*.75,step(.5,uLar)),w);gCav*=mix(1.,.85+.25*step(.5,fract(vU.x*150.)),w);
 if(uTraje>1.5)c=mix(c,uLad,lado*(1.-smoothstep(.014,.020,abs(q.z)))*(1.-w));else if(uTraje>.5){float fa=dentro(q.y-.90);c=mix(c,uCam,fa);c=mix(c,uCam*.35,linea(q.y-.90,.006));}
 c*=.965+.05*nz(vB*vec3(900.,700.,900.));}
else if(z==17){vec3 e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gCav=e.z;gFor=1.;c=uLar>.5?uPan:uCal;gTela=1.;gRug=.9;}
else if(z==4||z==5){vec3 k=texture2D(tC,vU).rgb,e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gFor=1.;gCav=e.z;vec3 b=mix(uZap,uZa2,clamp(k.b*1.2,0.,1.));b=mix(b,uSue,clamp(k.g*1.5,0.,1.));if(q.y<.030)b=mix(b,uSue,.85);c=mix(vec3(.014),b,smoothstep(.05,.60,k.r+k.g*.5));if(z==5)c=uSue*(.25+k.r*2.2);gRug=z==4?.40:.55;}
else if(z==8){c=texture2D(tOjo,vU).rgb;float h=(vB.y-uOj.y);c*=vec3(.80,.74,.70)*mix(.30,1.,smoothstep(.0085,-.001,h))*mix(.7,1.,smoothstep(-.0105,-.004,h));gRug=.055;}
else if(z==21){c=texture2D(tOjo,vU).rgb*.8;gRug=.3;}
else if(z==16){c=rulos(vB);float nv=abs(dot(normalize(vNormal),normalize(vViewPosition)));if(nv<(.42*nz(vB*300.)+.04)*(1.-gLej))discard;}
else if(z>=32&&z<=36){float s=float(z-32)*.25;vec4 r=rizos(vB*64.);vec3 n=normalize(vBn),a=normalize(cross(n,vec3(.31,.95,.11))),e=cross(n,a);vec2 p2=vec2(dot(r.xyz,a),dot(r.xyz,e));float an=atan(p2.y,p2.x+1e-5),d=length(p2);if(d>mix(.60,.30,s*s)+.045*sin(an*2.+s*8.))discard;
 float he=.5+.5*sin(an*2.+s*8.+d*9.);c=(uPelo*1.5+vec3(.0070,.0052,.0042))*mix(.35,1.05,s)*(.62+.60*he*(1.-gLej));gRug=.84;gCav=mix(.40,.92,s);gRe3=-(a*p2.x+e*p2.y)*1.7;}
else if(z==30||z==31){float s=z==30?0.:1.;vec3 w=vB*230.;w+=1.5*vec3(nz(vB*95.),nz(vB*95.+9.),nz(vB*95.+23.));float d=rizos(w).w,f=nz(vB*560.);if(d+(f-.5)*.55>mix(.50,.30,s)-gLej*.9)discard;c=(uPelo*1.5+vec3(.0070,.0052,.0042))*(.62+.55*f)*(.60+.80*nz(vB*46.));gRug=.86;gCav=.86;}
else if(z==18){float s=abs(fract(vU.x*40.)-.5)*2.;float n=nz(vec3(vU.x*420.,vU.y*160.,2.));c=uPelo*(.35+.85*s*(.6+.8*n));gRug=.60;gRel=vec2((fract(vU.x*40.)-.5)*1.1,0.);}
else if(z==15){float h=nz(vec3(vU.x*12.,vU.y*900.,2.));c=uPelo*(.50+.8*h)*(.72+.5*step(.5,fract(vU.x+vU.y*36.)));gRug=.66;}
else if(z==19){c=uCin*(.90+.16*step(.5,fract(vU.x*150.)));gRug=.85;gTela=1.;}
else if(z==14){c=mix(vec3(.010,.012,.018),vec3(.05,.02,.09),pow(1.-abs(vBn.z),2.));gRug=.05;gMet=.55;}
else if(z==24||z==26){c=vec3(.02);gRug=.34;}
if(gTela>.5)c*=.88;if(gPiel>.5){float k=(1.-gLej)*gPiel;vec3 po=poros(vB,vBn)*k;gPor=po.r;c*=1.+po.g*.9+po.r*.03;gRug=clamp(gRug+po.b*.9-po.r*.08,.05,1.);}diffuseColor.rgb=c;}`;
  // el relieve de los poros, con las derivadas de pantalla
  const POR = `if(gPor!=0.){vec3 sx=dFdx(-vViewPosition),sy=dFdy(-vViewPosition);vec3 r1=cross(sy,normal),r2=cross(normal,sx);float det=dot(sx,r1);if(abs(det)>1e-14){vec3 g=sign(det)*(dFdx(gPor)*r1+dFdy(gPor)*r2);normal=normalize(abs(det)*normal-g*.00030);}}`;
  const FN = `if(gFor>0.){vec2 g=gN;float zz=sqrt(max(.05,1.-dot(g,g)));normal=normalize(tbn*vec3(g*gFor*normalScale,zz));}\nif(gRel!=vec2(0.)){vec3 dx=dFdx(vB),dy=dFdy(vB);vec3 vx=dFdx(-vViewPosition),vy=dFdy(-vViewPosition);float de=dx.x*dy.y-dy.x*dx.y;if(abs(de)>1e-9){vec3 tx=(vx*dy.y-vy*dx.y)/de,ty=(vy*dx.x-vx*dy.x)/de;normal=normalize(normal+normalize(tx)*gRel.x+normalize(ty)*gRel.y);}}\n{vec3 dx=dFdx(vB),dy=dFdy(vB),vx=dFdx(-vViewPosition),vy=dFdy(-vViewPosition);if(gRe3!=vec3(0.)){float a=dot(dx,dx),b=dot(dx,dy),e=dot(dy,dy),de=a*e-b*b;if(de>1e-22){vec2 s=vec2(dot(gRe3,dx),dot(gRe3,dy));normal=normalize(normal+((e*s.x-b*s.y)*vx+(a*s.y-b*s.x)*vy)/de);}}}
${POR}`;
  const FA = `float ao=vZ.y,cv=clamp(1.+(gCav-.8)*(gTela>.5?3.7:2.4),.22,1.12);{float a=mix(1.,ao,gPiel>.5?.88:.80);reflectedLight.indirectDiffuse*=a*cv;reflectedLight.indirectSpecular*=a*a*cv*(gRe3!=vec3(0.)?.30:1.);reflectedLight.directDiffuse*=mix(1.,ao,.34)*mix(1.,cv,.62);reflectedLight.directSpecular*=mix(1.,ao,.5)*min(1.,cv)*(gRe3!=vec3(0.)?.55:1.);
float f=pow(1.-saturate(dot(normal,geometryViewDir)),3.);if(gTela>.5)reflectedLight.indirectDiffuse+=diffuseColor.rgb*f*.09;if(gPiel>.5){reflectedLight.indirectDiffuse*=vec3(1.06,.99,.95);reflectedLight.indirectDiffuse+=diffuseColor.rgb*vec3(1.,.40,.22)*f*.07;}
reflectedLight.indirectDiffuse*=uAmb;reflectedLight.indirectSpecular*=uAmb;{float r=1.-saturate(dot(normal,geometryViewDir));vec3 wn=inverseTransformDirection(normal,viewMatrix);reflectedLight.directDiffuse+=uRim*r*r*r*smoothstep(-.35,.80,wn.y)*mix(.4,1.,ao)*(.10+diffuseColor.rgb*(gTela>.5?.9:1.5));if(uFu>.001)reflectedLight.directDiffuse+=vec3(1.9,.42,.045)*uFu*(r*r*r*(.35+.65*smoothstep(.8,-.45,wn.y))*.80+.010)*mix(.35,1.,ao);}}`; // el que está prendido coge la claridad del fuego por los bordes
  // la piel deja pasar un poco de luz roja por el borde de la sombra
  const FL = () => THREE.ShaderChunk.lights_physical_pars_fragment.replace('reflectedLight.directDiffuse += irradiance * BRDF_Lambert( material.diffuseColor );', `if(gPiel>.5){float w=dot(geometryNormal,directLight.direction);vec3 k=vec3(.36,.15,.09);vec3 e=clamp((w+k)/(1.+k),0.,1.);reflectedLight.directDiffuse+=e*e*(1.+.35*(1.-e))*directLight.color*BRDF_Lambert(material.diffuseColor);}else reflectedLight.directDiffuse+=irradiance*BRDF_Lambert(material.diffuseColor);`);
  const TONOS = [[.632, .358, .214], [.515, .232, .087], [.396, .138, .057], [.244, .066, .024], [.123, .037, .016], [.057, .014, .008]];
  Jug.tonoDe = i => { const m = Jug.info.caras[i].mejilla; let b = 0, e = 9; TONOS.forEach((t, k) => { const q = Math.abs(Math.log(m[1] / t[1])); if (q < e) { e = q; b = k; } }); return b; };
  const pielDe = o => { const I = Jug.info, F = I.caras[o.cara || 0], m = F.mejilla; let k = [1, 1, 1]; if (o.piel !== undefined && o.piel !== null) { const t = TONOS[clamp(Math.round(o.piel), 0, 5)], n = Jug.tonoDe(o.cara || 0); if (n !== Math.round(o.piel)) k = m.map((x, j) => lerp(1, t[j] / x, .88)); } const cu = m.map((x, j) => lerp(x, F.cuello[j], .10)); return { cara: k, brazo: m.map((x, j) => x * k[j] * .94 / I.brazo[j]), torso: cu.map((x, j) => x * k[j] * .94 / I.torso[j]), cuello: cu.map((x, j) => x * k[j] * .92), pie: m.map((x, j) => x * k[j] * .90) }; };
  Jug.material = o => {
    const p = pielDe(o), h = o.tipo === 'heroe', c = o.cara || 0, b = [[0, 0, 0], [0, 0, 1], [0, 1, 0], [1, 0, 0]][o.barba || 0], ds = o.dibujo || [0, 0, 0, 0], v2 = (a, x = 0) => V(a?.[0] || x, a?.[1] || x, a?.[2] || x);
    const u = { tN: { value: T.n }, tC: { value: T.c }, tCar: { value: T.caras }, tCarN: { value: T.cn }, tBar: { value: T.bar }, tOjo: { value: T.ojo }, tTx: { value: o.texto }, tTat: { value: T.tat }, tPor: { value: T.por }, uCaja: { value: new THREE.Vector4((c % 4) / 4, 1 - (Math.floor(c / 4) + 1) / 4, 1 / 4, 1 / 4) },
      uTin: { value: lin3(p.cara) }, uTinB: { value: lin3(p.brazo) }, uTinT: { value: lin3(p.torso) }, uCue: { value: lin3(p.cuello) }, uPie: { value: lin3(p.pie) }, uBar: { value: V(...b) }, uPelo: { value: C3(o.pelo || '#120d0b') }, uCam: { value: C3(o.camisa) }, uLad: { value: C3(o.lado || o.camisa) }, uRib: { value: C3(o.ribete) }, uRi2: { value: C3(o.ribete2 || o.ribete) }, uPan: { value: C3(o.pantalon || o.camisa) }, uPla: { value: C3(o.ladoP || o.lado || o.camisa) },
      uDis: { value: new THREE.Vector4(...ds) }, uTat: { value: new THREE.Vector4(...(o.tatuaje || [0, 0, 0, 0])) }, uZap: { value: C3(o.zapato || '#f0f0f0') }, uZa2: { value: C3(o.zapato2 || '#8a8d94') }, uSue: { value: C3(o.suela || '#d8322c') }, uCal: { value: C3(o.media || '#f2f2f2') }, uCin: { value: C3(o.cinta || '#fff') }, uMan: { value: v2(o.mangas) }, uManC: { value: C3(o.mangaC || '#f2f2f2') }, uMun: { value: v2(o.munequeras) }, uMal: { value: v2(o.mallas) }, uMalC: { value: C3(o.mallaC || '#f2f2f2') }, uInC: { value: C3(o.interiorC || '#101114') }, uInt: { value: o.interior ? 1 : 0 },
      uTraje: { value: o.traje || 0 }, uPico: { value: o.pico ?? 1 }, uLar: { value: o.largo ? 1 : 0 }, uMang: { value: o.polo ? 1 : 0 }, uSudor: { value: o.sudor || 0 }, uGor2: { value: o.gordo || 0 }, uFue: { value: ((o.fuerte ?? .006) - .008) * .65 }, uOj: { value: V(...Jug.info.ojos[0]) }, uGes: { value: V() }, uVue: { value: V() }, uVuP: { value: V() }, uVuL: { value: new THREE.Vector4() }, uVuR: { value: new THREE.Vector4() }, uRim: Jug.rim, uAmb: Jug.amb, uAfr: { value: c === 4 ? 1 : 0 }, uFu: { value: 0 } };
    const m = new THREE.MeshStandardMaterial({ normalMap: T.n, roughness: 1, metalness: 1 }); m.userData.u = u; m.normalScale.set(1.15, 1.15); m.defines = { ...m.defines, T_: '2048.', UMED: (o.mediaAlto ?? .27).toFixed(3), CORTO: MED.corto.toFixed(3) }; if (h) m.defines.HEROE = 1;
    m.onBeforeCompile = s => {
      Object.assign(s.uniforms, u); s.vertexShader = s.vertexShader.replace('#include <common>', VS).replace('#include <begin_vertex>', VB).replace('#include <skinning_vertex>', VK);
      s.fragmentShader = s.fragmentShader.replace('#include <common>', FC).replace('#include <map_fragment>', FM).replace('#include <roughnessmap_fragment>', 'float roughnessFactor=gRug;').replace('#include <metalnessmap_fragment>', 'float metalnessFactor=gMet;').replace('#include <normal_fragment_maps>', FN).replace('#include <aomap_fragment>', FA).replace('#include <lights_physical_pars_fragment>', FL());
      Mo.gancho?.(s);
    };
    m.customProgramCacheKey = () => 'jug2' + (h ? 'h' : '') + m.defines.UMED + (Mo.ganchoK || ''); return m;
  };
  /* ---------- Jugadores 3D: los modelos del dueño. Una sola malla con su foto; el equipo pone los colores, el número y el apellido ----------
     cada uno trae una foto por cada tono de piel (mod<n>p1..p6); piel: el tono con que sale si no se escoge. geo: el cuerpo que usa. foto: de quién toma las fotos. unico: sale con su piel.
     cintura y zapato: alturas. tela y ribete: qué tan claros venían, para conservar los pliegues al pintarlos */
  const MODS = { 1: { geo: 1, piel: 3, bajo: .712, cintura: 1.148, zapato: .128, tela: .0142, ribete: .787 }, 2: { geo: 2, piel: 3, bajo: .668, cintura: 1.153, zapato: .124, tela: .0143, ribete: .736 }, 3: { geo: 1, foto: 1, piel: 3, bajo: .712, cintura: 1.148, zapato: .128, tela: .0142, ribete: .787 }, 4: { geo: 4, piel: 4, bajo: .690, cintura: 1.148, zapato: .150, tela: .0142, ribete: .787, unico: 1, cabeza: { cara: 5, piel: 4, barba: 3, peinado: 'nada', pelo: '#120d0b' } } };
  Jug.MODS = MODS; const MD = {}, MG = {};
  const tonoDe3 = (n, t) => MODS[n].unico ? MODS[n].piel : clamp(Math.round(t ?? MODS[n].piel), 0, 5);
  Jug.tonoModelo = n => MODS[n]?.piel ?? 2;
  Jug.modeloYa = (n, t) => MD[n + '_' + tonoDe3(n, t)]?.ok;
  const malla = (m, b) => { const g = new THREE.BufferGeometry(), c = m.nv, p = new Int16Array(b, m.p, c * 4), n4 = new Int8Array(b, m.n, c * 4), nu = new Uint16Array(b, m.uv, c * 2), fp = new Float32Array(c * 3), n3 = new Int8Array(c * 3), fu = new Float32Array(c * 2);
    for (let i = 0; i < c; i++) for (let j = 0; j < 3; j++) { fp[i * 3 + j] = p[i * 4 + j] / 32767 * m.e; n3[i * 3 + j] = n4[i * 4 + j]; } for (let i = 0; i < c * 2; i++) fu[i] = nu[i] / 65535;
    const pon = (n, a, s, nor) => g.setAttribute(n, new THREE.BufferAttribute(a, s, nor)); pon('position', fp, 3); pon('normal', n3, 3, true); pon('uv', fu, 2); pon('skinIndex', new Uint8Array(b, m.j, c * 4).slice(), 4); pon('skinWeight', new Uint8Array(b, m.w, c * 4).slice(), 4, true);
    g.setIndex(new THREE.BufferAttribute(new Uint16Array(b, m.i, m.nt * 3).slice(), 1)); g.computeBoundingSphere(); g.boundingSphere.radius = 1.7; g.boundingSphere.center.set(0, 1, 0); return g; };
  const cuerpo3 = g => MG[g] ||= Promise.all([Carga.json(`${d}mod${g}.json`), Carga.bin(`${d}mod${g}.geo.json`), Carga.tex(`${d}mod${g}n.webp`, { an: 8 }), Carga.tex(`${d}mod${g}z.webp`, { an: 4 })]).then(([m, b, nm, z]) => ({ g: parteDedos(malla(m, b)), nm, z })).catch(e => { delete MG[g]; throw e; });
  Jug.modelo = (n, tono) => { const t = tonoDe3(n, tono), k = n + '_' + t; return MD[k] ||= Promise.all([cuerpo3(MODS[n].geo), Carga.tex(`${d}mod${MODS[n].foto || n}p${t + 1}.webp`, { srgb: 1, an: 8 })]).then(([G, c]) => { for (const j in MD) if (j !== k) MD[j].ok?.c.dispose(); /* los otros tonos sueltan la memoria de video; si se vuelven a usar, se suben solos */ return MD[k].ok = { n, c, ...G }; }).catch(e => { delete MD[k]; throw e; }); };
  const MVS = `#include <common>
varying vec3 vB;varying vec3 vBn;`;
  const MFC = `#include <common>
varying vec3 vB;varying vec3 vBn;uniform sampler2D tZona,tTx,tPor;uniform vec3 uCam,uRib,uPan,uZap,uZa2,uSue,uRim,uMod;uniform vec2 uTel;uniform float uAmb,uFu,uSudor;uniform vec4 uDis;uniform vec3 uLad,uRi2,uPla;
float gRug,gPiel,gTela,gPor;
${DIB}
vec3 poros(vec3 p,vec3 n){vec3 w=abs(n);w=w*w*w;w/=w.x+w.y+w.z+1e-5;return texture2D(tPor,p.zy*9.).rgb*w.x+texture2D(tPor,p.xz*9.).rgb*w.y+texture2D(tPor,p.xy*9.).rgb*w.z-.5;}`;
  const MFM = `#include <map_fragment>
{vec3 c=diffuseColor.rgb;vec3 z=texture2D(tZona,vMapUv).rgb;float lu=dot(c,vec3(.3,.6,.1));vec3 n=normalize(vBn);gRug=.66;gPiel=0.;gTela=0.;gPor=0.;
 float largo=1.-smoothstep(uMod.x-.008,uMod.x+.008,vB.y);
 float tel=smoothstep(.2,.8,z.r),rib=smoothstep(.2,.55,z.g);{float q0=rib*step(uMod.z,vB.y)*step(vB.y,1.32);tel=max(tel,q0);rib-=q0;lu=mix(lu,uTel.x,q0);} // del modelo quedan los bajos, el cuello y las sisas; lo demás lo pone el dibujo del equipo
 tel*=1.-rib;
 vec3 v=vec3(vB.x/.889,(vB.y-.116)/.934,vB.z/.86); // el mismo punto, medido sobre el cuerpo de los demás
 if(tel>0.){vec3 q=v/1.045;float ax=abs(q.x),cx=mix(.0,.100,smoothstep(.98,.80,q.y));
  vec3 d=largo<.5?dibujo(uCam,vec2(q.z+.012,q.y),smoothstep(.095,.115,ax)*smoothstep(1.345,1.305,q.y),false,atan(q.x,q.z)*.16):dibujo(uPan,vec2(q.z-.010,q.y),smoothstep(.030,.055,ax-cx),true,atan(ax-cx,q.z)*.10);
  c=mix(c,d*mix(1.,clamp(lu/uTel.x,.55,1.45),.42)*.88,tel);
  c=mix(c,uRib*.88,linea(vB.y-(uMod.x-.022),.012)*tel*step(.5,largo));} // la pretina
 c=mix(c,uRib*mix(1.,clamp(lu/uTel.y,.55,1.12),.35)*.88,rib);
 gTela=clamp(tel+rib,0.,1.);gRug=mix(gRug,.80,gTela);
 float piel=smoothstep(.25,.75,z.b);gPiel=piel;gRug=mix(gRug,.52-.10*uSudor,piel);
 if(vB.y<uMod.y&&piel<.5){float su=1.-smoothstep(.026,.030,vB.y);vec3 b=mix(uZap,uSue,su);float punta=smoothstep(.135,.150,vB.z)*(1.-su);b=mix(b,uZa2,punta);b=mix(b,uZa2,smoothstep(.052,.056,vB.y)*(1.-smoothstep(.068,.072,vB.y))*step(vB.z,-.01));c=b*clamp(lu/.578,.45,1.12);gRug=.42;}
 // el número, el apellido y el nombre del equipo, donde los lleva el uniforme de los demás
 if(tel+rib>.5&&largo<.5){vec2 u;vec4 x=vec4(0.);if(n.z<-.15){u=vec2(.5-v.x/.42,(v.y-1.105)/.42);if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.)x=texture2D(tTx,vec2(u.x,u.y*.5));}else if(n.z>.15){u=vec2(.5+v.x/.42,(v.y-1.070)/.42);if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.&&(u.x>.26||u.y>.205))x=texture2D(tTx,vec2(u.x,.5+u.y*.5));}c=mix(c,x.rgb*.9,x.a*(1.-rib*.6));}
 if(tel>.5&&largo>.5&&n.z>.2&&v.x>0.){vec3 q=v/1.045;vec2 u=vec2((q.x-.045)/.105,(q.y-.575)/.082);if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.){vec4 x=texture2D(tTx,vec2(u.x*.25,.5+u.y*.0996));c=mix(c,x.rgb,x.a);}}
 if(gPiel>.5){float k=(1.-smoothstep(.30,1.05,length(fwidth(vB))*230.))*gPiel;vec3 po=poros(vB,n)*k;gPor=po.r;c*=1.+po.g*.9+po.r*.03;gRug=clamp(gRug+po.b*.9-po.r*.08,.05,1.);}
 diffuseColor.rgb=c;}`;
  const MFA = `float ao=1.;{reflectedLight.indirectDiffuse*=uAmb;reflectedLight.indirectSpecular*=uAmb;float f=pow(1.-saturate(dot(normal,geometryViewDir)),3.);if(gTela>.5)reflectedLight.indirectDiffuse+=diffuseColor.rgb*f*.09;if(gPiel>.5){reflectedLight.indirectDiffuse*=vec3(1.06,.99,.95);reflectedLight.indirectDiffuse+=diffuseColor.rgb*vec3(1.,.40,.22)*f*.07;}
float r=1.-saturate(dot(normal,geometryViewDir));vec3 wn=inverseTransformDirection(normal,viewMatrix);reflectedLight.directDiffuse+=uRim*r*r*r*smoothstep(-.35,.80,wn.y)*(.10+diffuseColor.rgb*(gTela>.5?.9:1.5));if(uFu>.001)reflectedLight.directDiffuse+=vec3(1.9,.42,.045)*uFu*(r*r*r*(.35+.65*smoothstep(.8,-.45,wn.y))*.80+.010);}`;
  const materialModelo = (o, base, M) => {
    const u = base.userData.u, I = MODS[M.n];
    const mio = { tZona: { value: M.z }, uMod: { value: V(I.cintura, I.zapato, I.bajo) }, uTel: { value: new THREE.Vector2(I.tela, I.ribete) } };
    const m = new THREE.MeshStandardMaterial({ map: M.c, normalMap: M.nm, roughness: 1, metalness: 0, side: THREE.DoubleSide });
    m.onBeforeCompile = s => {
      Object.assign(s.uniforms, u, mio); s.vertexShader = s.vertexShader.replace('#include <common>', MVS).replace('#include <begin_vertex>', '#include <begin_vertex>\nvB=position;vBn=normal;');
      s.fragmentShader = s.fragmentShader.replace('#include <common>', MFC).replace('#include <map_fragment>', MFM).replace('#include <roughnessmap_fragment>', 'float roughnessFactor=gRug;').replace('#include <normal_fragment_maps>', '#include <normal_fragment_maps>\n' + POR).replace('#include <aomap_fragment>', MFA).replace('#include <lights_physical_pars_fragment>', FL());
      Mo.gancho?.(s);
    };
    m.customProgramCacheKey = () => 'jugm' + (Mo.ganchoK || ''); return m;
  };
  const letras = async () => { try { const L = await Carga.json(d + 'letras.json'); await Promise.all(Object.entries(L).map(async ([n, b]) => { const t = atob(b), u = new Uint8Array(t.length); for (let i = 0; i < u.length; i++) u[i] = t.charCodeAt(i); const f = new FontFace(n, u.buffer); await f.load(); document.fonts.add(f); })); } catch (e) { console.warn('letras', e); } };
  /* Letras del uniforme. 512 = 42 cm de tela. Mitad de arriba: el pecho; de abajo: la espalda */
  Jug.texto = o => lienzo(o.grande ? 1024 : 512, o.grande ? 2048 : 1024, (x, w) => {
    x.setTransform(w / 512, 0, 0, w / 512, 0, 0); x.clearRect(0, 0, 512, 1024); x.textAlign = 'center'; x.textBaseline = 'alphabetic'; const F = o.fuente || 'Graduate', FN_ = o.fuenteNum || F, ne = (n, v) => { if (n in x) x[n] = v; };
    const letra = (t, px, X, Y, max, { f = F, gor = .06, bor = 0, col = o.letra, cb = o.borde, esp = 0, arco = 0, incl = 0 } = {}) => {
      x.font = `${px}px "${f}","Anton",sans-serif`; ne('letterSpacing', '0px'); const an = [...t].map(c => x.measureText(c).width + esp), W = an.reduce((a, b) => a + b, -esp), k = Math.min(1, max / W); x.lineJoin = 'miter'; x.miterLimit = 2.5;
      for (const pa of bor && cb ? [1, 0] : [0]) { let u = -W / 2; [...t].forEach((c, i) => { const cx = u + (an[i] - esp) / 2; u += an[i]; x.save(); x.translate(X, Y); x.scale(k, k > .7 ? 1 : (k + .3)); if (arco) { const a = cx / arco; x.translate(arco * Math.sin(a), arco * (1 - Math.cos(a))); x.rotate(a); } else x.translate(cx, 0); x.transform(1, 0, incl, 1, 0, 0); x.lineWidth = px * gor + (pa ? px * bor * 2 : 0); x.strokeStyle = pa ? cb : col; x.fillStyle = col; x.strokeText(c, 0, 0); if (!pa) x.fillText(c, 0, 0); x.restore(); }); }
    };
    const est = (X, Y, r, c) => { x.fillStyle = c; x.beginPath(); for (let i = 0; i < 10; i++) { const a = -Math.PI / 2 + i * Math.PI / 5, q = i % 2 ? r * .42 : r; x[i ? 'lineTo' : 'moveTo'](X + Math.cos(a) * q, Y + Math.sin(a) * q); } x.fill(); };
    const P = (o.pecho || '').toUpperCase().split('|'), n = String(o.num ?? '');
    // pecho
    if (o.arte === 'estrellas') { for (let i = -4; i <= 4; i++) est(256 + i * 34, 166, 12, o.letra); letra(P[0], 62, 256, 252, 262, { bor: .03, esp: 1 }); letra(P[1] || '', 104, 256, 352, 262, { bor: .03, esp: 2 }); if (n) letra(n, 44, 172, 122, 60, { f: FN_ }); }
    else if (P.length > 1) { letra(P[0], 44, 256, 208, 270, { bor: o.borde ? .06 : 0, esp: 2 }); letra(P[1], 66, 256, 270, 300, { bor: o.borde ? .06 : 0, esp: 2, arco: o.arco || 0 }); if (n) letra(n, 130, 256, 402, 180, { f: FN_, bor: .05, col: o.numC || o.letra, cb: o.numB ?? o.borde }); }
    else if (P[0]) { letra(P[0], o.px || 92, 256, o.arco ? 206 : 220, 352, { gor: .03, bor: o.borde ? .045 : 0, esp: 4, arco: o.arco || 0, incl: o.incl || 0 }); if (n) letra(n, 172, 256, 388, 210, { f: FN_, gor: .03, bor: .045, col: o.numC || o.letra, cb: o.numB ?? o.borde }); }
    else if (n) letra(n, 170, 256, 340, 220, { f: FN_, bor: .05 });
    // espalda
    x.save(); x.translate(0, 512); const e = (o.apellido || '').toUpperCase(); if (e) letra(e, 46, 256, 124, 310, { f: o.fuenteAp || 'Anton', gor: .01, esp: 3 }); if (n) letra(n, 322, 256, 402, 330, { f: FN_, bor: .035, gor: .05, col: o.numC || o.letra, cb: o.numB ?? o.borde, esp: 4 }); x.restore();
    // el escudo del pantalón: 128x102 en la esquina de abajo del pecho
    x.clearRect(0, 410, 130, 102); if (o.sigla) { x.save(); letra(o.sigla, 56, 64, 484, 112, { bor: .06, col: o.sigC || o.letra, cb: o.sigB ?? o.borde }); x.restore(); }
  });

  /* ---------- Movimiento ---------- */
  const N27 = () => new Float32Array(29 * 4).map((_, i) => i % 4 === 3 ? 1 : 0), nueva = () => ({ q: N27(), p: new Float32Array(3) });
  const clip = n => { const c = A.c[n]; if (!c) throw new Error('movimiento ' + n); if (c.q) return c; const N = c[0], r = A.r?.[n]; return A.c[n] = { q: new Int16Array(abuf, c[2], N * A.b.length * 4), p: new Int16Array(abuf, c[3], N * 3), n: N, f: c[1], d: N / c[1], r: r ? Float32Array.from(r, v => v / 1000) : null }; };
  Jug.dur = n => clip(n).d; Jug.ev = n => A.ev[n]; Jug.vel = n => A.vel[n]; Jug.clip = clip;
  Jug.raiz = (n, t, o) => { const c = clip(n); if (!c.r) { o[0] = o[1] = o[2] = 0; return o; } const f = clamp(t * c.f, 0, c.n - 1.0001), i = Math.floor(f), u = f - i; for (let k = 0; k < 3; k++) o[k] = (c.r[i * 3 + k] * (1 - u) + c.r[Math.min(i + 1, c.n - 1) * 3 + k] * u) * (k < 2 ? KP.v : 1); return o; };
  function muestra(n, t, ciclo, o) {
    const c = clip(n), B = A.b, K = B.length; let f = t * c.f; if (ciclo) { f %= c.n; if (f < 0) f += c.n; } else f = clamp(f, 0, c.n - 1.0001); const i = Math.floor(f), j = ciclo ? (i + 1) % c.n : Math.min(i + 1, c.n - 1), u = f - i, Q = c.q, O = o.q;
    for (let k = 0; k < K; k++) { const a = (i * K + k) * 4, b = (j * K + k) * 4, e = B[k] * 4; let s = Q[a] * Q[b] + Q[a + 1] * Q[b + 1] + Q[a + 2] * Q[b + 2] + Q[a + 3] * Q[b + 3]; const v = s < 0 ? -u : u, w = 1 - u; const x = Q[a] * w + Q[b] * v, y = Q[a + 1] * w + Q[b + 1] * v, z = Q[a + 2] * w + Q[b + 2] * v, r = Q[a + 3] * w + Q[b + 3] * v, l = 1 / Math.sqrt(x * x + y * y + z * z + r * r); O[e] = x * l; O[e + 1] = y * l; O[e + 2] = z * l; O[e + 3] = r * l; }
    for (let m = 0; m < 3; m++) o.p[m] = (c.p[i * 3 + m] * (1 - u) + c.p[j * 3 + m] * u) / 4000 * KP.v; o.p[1] -= FLOTA[n] || 0; return o;
  }
  // mezcla b sobre a con peso w; m: peso por hueso
  function funde(a, b, w, o, m) {
    const X = a.q, Y = b.q, O = o.q; for (let k = 0; k < 29; k++) { const d = k * 4, v = m ? w * m[k] : w; if (v <= 0) { if (O !== X) { O[d] = X[d]; O[d + 1] = X[d + 1]; O[d + 2] = X[d + 2]; O[d + 3] = X[d + 3]; } continue; } const s = X[d] * Y[d] + X[d + 1] * Y[d + 1] + X[d + 2] * Y[d + 2] + X[d + 3] * Y[d + 3], q = s < 0 ? -v : v, p = 1 - v; const x = X[d] * p + Y[d] * q, y = X[d + 1] * p + Y[d + 1] * q, z = X[d + 2] * p + Y[d + 2] * q, r = X[d + 3] * p + Y[d + 3] * q, l = 1 / Math.sqrt(x * x + y * y + z * z + r * r || 1); O[d] = x * l; O[d + 1] = y * l; O[d + 2] = z * l; O[d + 3] = r * l; }
    const v = m ? w * m[0] : w; for (let k = 0; k < 3; k++) o.p[k] = a.p[k] + (b.p[k] - a.p[k]) * v; return o;
  }
  const copia = (a, o) => { o.q.set(a.q); o.p.set(a.p); return o; };
  // cuaterniones a mano, sin fabricar objetos
  const qm = (o, i, a, j, b, k) => { const ax = a[j], ay = a[j + 1], az = a[j + 2], aw = a[j + 3], bx = b[k], by = b[k + 1], bz = b[k + 2], bw = b[k + 3]; o[i] = ax * bw + aw * bx + ay * bz - az * by; o[i + 1] = ay * bw + aw * by + az * bx - ax * bz; o[i + 2] = az * bw + aw * bz + ax * by - ay * bx; o[i + 3] = aw * bw - ax * bx - ay * by - az * bz; };
  const qi = (o, a, j) => { o[0] = -a[j]; o[1] = -a[j + 1]; o[2] = -a[j + 2]; o[3] = a[j + 3]; };
  const rv = (o, i, q, j, x, y, z) => { const a = q[j], b = q[j + 1], c = q[j + 2], w = q[j + 3], u = 2 * (b * z - c * y), v = 2 * (c * x - a * z), t = 2 * (a * y - b * x); o[i] = x + w * u + b * t - c * v; o[i + 1] = y + w * v + c * u - a * t; o[i + 2] = z + w * t + a * v - b * u; };
  let OF, ARR, MASK = {}, RB = {}, BRZ = [], BRA = [];
  // marco: rotación que lleva dos ejes de reposo (a, b) a (A, B)
  const mk3 = (ax, ay, az, bx, by, bz) => { let l = 1 / (Math.hypot(ax, ay, az) || 1); ax *= l; ay *= l; az *= l; let cx = ay * bz - az * by, cy = az * bx - ax * bz, cz = ax * by - ay * bx; l = 1 / (Math.hypot(cx, cy, cz) || 1); cx *= l; cy *= l; cz *= l; const dx = cy * az - cz * ay, dy = cz * ax - cx * az, dz = cx * ay - cy * ax; return [ax, ay, az, dx, dy, dz, cx, cy, cz]; };
  const m2q = (o, i, A_, B_) => { // q de la matriz M = A * B^T (columnas)
    const a = A_, b = B_; const m = (r, c) => a[r] * b[c] + a[3 + r] * b[3 + c] + a[6 + r] * b[6 + c]; const m00 = m(0, 0), m11 = m(1, 1), m22 = m(2, 2), t = m00 + m11 + m22; let x, y, z, w;
    if (t > 0) { const s = .5 / Math.sqrt(t + 1); w = .25 / s; x = (m(2, 1) - m(1, 2)) * s; y = (m(0, 2) - m(2, 0)) * s; z = (m(1, 0) - m(0, 1)) * s; } else if (m00 > m11 && m00 > m22) { const s = 2 * Math.sqrt(1 + m00 - m11 - m22); w = (m(2, 1) - m(1, 2)) / s; x = .25 * s; y = (m(0, 1) + m(1, 0)) / s; z = (m(0, 2) + m(2, 0)) / s; } else if (m11 > m22) { const s = 2 * Math.sqrt(1 + m11 - m00 - m22); w = (m(0, 2) - m(2, 0)) / s; x = (m(0, 1) + m(1, 0)) / s; y = .25 * s; z = (m(1, 2) + m(2, 1)) / s; } else { const s = 2 * Math.sqrt(1 + m22 - m00 - m11); w = (m(1, 0) - m(0, 1)) / s; x = (m(0, 2) + m(2, 0)) / s; y = (m(1, 2) + m(2, 1)) / s; z = .25 * s; }
    o[i] = x; o[i + 1] = y; o[i + 2] = z; o[i + 3] = w; };
  function prepara() {
    const I = Jug.info, J = I.j; OF = new Float32Array(nb * 3); I.p.forEach((p, i) => { for (let k = 0; k < 3; k++) OF[i * 3 + k] = J[i][k] - (p < 0 ? 0 : J[p][k]); });
    const arr = h => /^(col|cuello|cabeza|clav|brazo|ant|mano|dedos|pulgar)/.test(h); MASK.arriba = Float32Array.from(I.h, h => h === 'col1' ? .55 : arr(h) ? 1 : 0); MASK.abajo = Float32Array.from(I.h, h => h === 'col1' ? .45 : h === 'col2' ? .15 : arr(h) ? 0 : 1); MASK.brazos = Float32Array.from(I.h, h => h === 'col2' ? .35 : /^(clav|brazo|ant|mano|dedos|pulgar)/.test(h) ? 1 : 0); BRZ = I.h.map((h, i) => /^(clav|brazo|ant|mano|dedos|pulgar)/.test(h) ? i : -1).filter(i => i >= 0); BRA = ['L', 'R'].map(s => ['clav', 'brazo', 'ant', 'antT', 'mano'].map(n => I.h.indexOf(n + s))); MASK.izq = Float32Array.from(I.h, h => /^(clav|brazo|ant|mano|dedos|pulgar).*L$/.test(h) ? 1 : 0); MASK.der = Float32Array.from(I.h, h => /^(clav|brazo|ant|mano|dedos|pulgar).*R$/.test(h) ? 1 : 0); MASK.tronco = Float32Array.from(I.h, h => h === 'cadera' ? .4 : /^(col|cuello|cabeza)/.test(h) ? 1 : 0);
    const di = (a, b) => J[b].map((x, k) => x - J[a][k]);
    for (const S of 'LR') { const b = BI['brazo' + S], a = BI['ant' + S], m = BI['mano' + S], mu = BI['muslo' + S], pi = BI['pierna' + S], pe = BI['pie' + S], M = I['m' + S]; const u = di(b, a), v = di(a, m), h = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]; const c = M[2].map((y, k) => y * .085 + M[3][k] * .022);
      RB[S] = { b, a, t: BI['antT' + S], m, l1: Math.hypot(...u), l2: Math.hypot(...v), U: mk3(...u, ...cruz(h, u)), V: mk3(...v, ...cruz(h, v)), H: mk3(...M[2], ...M[3]), c, ej: v.map(x => x / Math.hypot(...v)), n: M[3], y: M[2], x: M[1], cl: BI['clav' + S], sg: S === 'L' ? 1 : -1 };
      const p = di(mu, pi), r = di(pi, pe); RB['p' + S] = { mu, pi, pe, pu: BI['punta' + S], l1: Math.hypot(...p), l2: Math.hypot(...r), U: mk3(...p, 0, 0, 1), V: mk3(...r, 0, 0, 1) }; }
    Jug.BR = RB.R.l1 + RB.R.l2 + .087; Jug.DR = Jug.BR - .668 + J[BI.brazoR][1] - 1.492; // lo que alcanza el brazo estirado hasta la palma, y cuánto más que antes
  }
  const cruz = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
  // cuánto flotaban los pies en cada movimiento capturado: se baja la cadera eso mismo
  const FLOTA = Jug.FLOTA = { camina: .021, trote: .013, corre: .017, driblaC: .022, correB: .018, ladoR: .018, ladoL: .018, atras: .013, tiro: .021, libre: .018, finta: .015, giroR: .012, giroL: .034, bandeja: .015, bandejaL: .015, celebra: .013, baila: .014, baila2: .009, festeja: .013 }, SINP = { guinda: 1, sentado_: 1 };
  const SIN = [['camina', .97], ['trote', 2.6], ['corre', 4.56]], CON = [['driblaC', 1.3], ['trote', 2.6], ['correB', 4.54]];
  const tA = nueva(), tB = nueva(), tC = nueva(), tD = nueva(), tE = nueva(), tQ = new Float32Array(8), tP = new Float32Array(6), r4 = new Float32Array(4), q0 = new THREE.Quaternion(), q1 = new THREE.Quaternion(), va = V(), vb = V(), vc = V(), eu = new THREE.Euler();

  Jug.crear = o => {
    if (MODS[o.modelo]?.cabeza) o = { ...o, ...MODS[o.modelo].cabeza };
    const I = Jug.info, g = new THREE.Group(), hu = [], h = o.tipo === 'heroe', mat = Jug.material(o), cu = new THREE.Group(); g.userData.o = o; g.add(cu);
    for (let i = 0; i < nb; i++) { const b = new THREE.Bone(); b.position.set(OF[i * 3], OF[i * 3 + 1], OF[i * 3 + 2]); hu.push(b); } I.p.forEach((p, i) => p >= 0 && hu[p].add(hu[i]));
    const ex = []; for (const S of 'LR') { const a = new THREE.Bone(), b = new THREE.Bone(); a.position.copy(hu[BI['dedos' + S]].position); b.position.copy(hu[BI['dedos2' + S]].position); hu[BI['mano' + S]].add(a); a.add(b); ex.push(a, b); } // anular y meñique
    const inv = I.j.map(j => new THREE.Matrix4().makeTranslation(-j[0], -j[1], -j[2])), sk = new THREE.Skeleton([...hu, ...ex], [...inv, ...['dedosL', 'dedos2L', 'dedosR', 'dedos2R'].map(n => inv[BI[n]].clone())]), I4 = new THREE.Matrix4(); cu.add(hu[0]);
    const piezas = {}, pieza = (n, k = n) => { const m = new THREE.SkinnedMesh(geo(n), mat); m.bind(sk, I4); m.castShadow = !o.lejos; m.receiveShadow = true; m.frustumCulled = false; if (k !== 'lentes' && !o.lejos) m.layers.enable(1); cu.add(m); return piezas[k] = m; };
    const c = o.cara || 0, fino = h || o.fino; pieza(o.lejos ? 'cuerpo_l' : fino ? 'cuerpo' : 'cuerpo_n', 'cuerpo'); pieza(`cab${c}_n`, 'cabeza'); if (o.peinado && o.peinado !== 'nada' && c !== 4) { const p = pieza('pelo_' + o.peinado + (o.cinta ? '|cinta' : ''), 'pelo'); if (h && ['dreads', 'twists', 'trenzas', 'mota', 'mono'].includes(o.peinado)) p.castShadow = false; } /* de cerca, las hebras sueltas dejaban manchas en la frente */ if (o.cinta) pieza('pelo_cinta' + (!o.peinado || o.peinado === 'nada' || c === 4 ? '|piel' : ''), 'cinta'); if (o.lentes) pieza('lentes');
    let yaP = null; if (h) { const alta = q => { if (yaP?.fuera) return; piezas.cabeza.geometry = q.g; const u = mat.userData.u; u.tCar.value = q.c; u.tCarN.value = q.n; u.uCaja.value.set(0, 0, 1, 1); }; HD[c]?.ok ? alta(HD[c].ok) : Jug.cara(c).then(alta).catch(() => {}); }
    g.scale.setScalar(o.escala || 1); hu[BI.cabeza].scale.setScalar(1 / Math.pow(o.escala || 1, .75));
    let matM = null; if (MODS[o.modelo] && !o.lejos) { const viste = M => { if (yaP?.fuera) return; matM = materialModelo(o, mat, M); const m = new THREE.SkinnedMesh(M.g, matM); m.bind(sk, I4); m.castShadow = m.receiveShadow = true; m.frustumCulled = false; m.layers.enable(1); cu.add(m); for (const k in piezas) piezas[k].visible = !!MODS[o.modelo].cabeza && /^(cabeza|pelo|cinta|lentes)$/.test(k); piezas.modelo = m; }; const ya = Jug.modeloYa(o.modelo, o.piel); if (ya) queueMicrotask(() => viste(ya)); else Jug.modelo(o.modelo, o.piel).then(viste).catch(e => console.warn('jugador 3D', e)); }
    const P = { g, cu, hu, ex, mat, o, piezas, esc: o.escala || 1, pose: nueva(), qa: nueva().q, pa: new Float32Array(3), qb: nueva().q, pb: new Float32Array(3), rb: nueva().q, rc: nueva().q, ob: nueva().q, oc: nueva().q, wl: .5, fl: rnd(1), dtA: 1 / 60, sx: 0, sz: 0, qi: 1, wf: 1, wa: 0, rev: false, modoA: 'sin', bnA: null, repA: null, GQ: new Float32Array(nb * 4), GP: new Float32Array(nb * 3), v: 0, vd: 0, tw: 0, modo: 'sin', fase: rnd(1), quieto: 0, ac: null, alza: 0, agache: 0, golpe: 0, gv: 0, puno: [.30, .30], ik: { L: { w: 0, p: V(), n: V(), f: V() }, R: { w: 0, p: V(), n: V(), f: V() } }, brazos: null, wb: 0, cuer: { w: 0, baja: 0, dx: 0, incl: 0, lado: 0, tuer: 0, pies: 0, L: [.24, .08], R: [-.24, -.08] }, tq: rnd(3), pest: rnd(1, 4), mira: null, reposo: 'alerta', inc: 0, incz: 0, hv: V(), hp: null, vu: V() }; yaP = P;
    const I_ = P.iner = { on: false, pend: false, t: 0, d: .2, ax: new Float32Array(120), c: new Float32Array(40 * 7), t2: [9, 9] }; // por hueso (el 29 es la cadera): eje, y x0 v0 a0 A B C T de la curva que se apaga
    P.corta = (d = .14) => { I_.pend = true; I_.d = clamp(d * 1.9, .17, .36); return P; };
    const curvaI = (k, x, v, d) => { const c = I_.c, o = k * 7; if (x < 1e-4) { c[o + 6] = 0; return; } v = clamp(v, -16, x * 4); const T = v < 0 ? clamp(-5 * x / v, .05, d) : d, a = Math.max(0, (-8 * v * T - 20 * x) / (T * T)), T2 = T * T, T3 = T2 * T; c[o] = x; c[o + 1] = v; c[o + 2] = a; c[o + 3] = -(a * T2 + 6 * v * T + 12 * x) / (2 * T3 * T2); c[o + 4] = (3 * a * T2 + 16 * v * T + 30 * x) / (2 * T2 * T2); c[o + 5] = -(3 * a * T2 + 12 * v * T + 20 * x) / (2 * T3); c[o + 6] = T; };
    const enI = (k, t) => { const c = I_.c, o = k * 7; return t >= c[o + 6] ? 0 : c[o] + t * (c[o + 1] + t * (c[o + 2] * .5 + t * (c[o + 5] + t * (c[o + 4] + t * c[o + 3])))); };
    const empiezaI = s => { const A_ = P.qb, B_ = P.qa, S = s.q, ax = I_.ax, dt = P.dtA; for (let k = 0; k < 29; k++) { const d = k * 4, x = -S[d], y = -S[d + 1], z = -S[d + 2], w = S[d + 3]; const rel_ = Q => { const a = Q[d], b = Q[d + 1], c = Q[d + 2], e = Q[d + 3]; r4[0] = a * w + e * x + b * z - c * y; r4[1] = b * w + e * y + c * x - a * z; r4[2] = c * w + e * z + a * y - b * x; r4[3] = e * w - a * x - b * y - c * z; if (r4[3] < 0) for (let i = 0; i < 4; i++) r4[i] = -r4[i]; };
        rel_(A_); const n = Math.hypot(r4[0], r4[1], r4[2]), an = 2 * Math.atan2(n, r4[3]); if (n < 1e-6) { I_.c[k * 7 + 6] = 0; continue; } const u = r4[0] / n, v = r4[1] / n, q = r4[2] / n; ax[k * 3] = u; ax[k * 3 + 1] = v; ax[k * 3 + 2] = q; rel_(B_); curvaI(k, an, (an - 2 * Math.atan2(r4[0] * u + r4[1] * v + r4[2] * q, r4[3])) / dt, I_.d); }
      const a = P.pb, b = P.pa, c = s.p, x = a[0] - c[0], y = a[1] - c[1], z = a[2] - c[2], n = Math.hypot(x, y, z); if (n > 1e-5) { ax[87] = x / n; ax[88] = y / n; ax[89] = z / n; curvaI(29, n, ((a[0] - b[0]) * x + (a[1] - b[1]) * y + (a[2] - b[2]) * z) / n / dt, I_.d); } else I_.c[209] = 0; I_.pend = false; I_.on = true; I_.t = 0; };
    // brazos: si la mano tuvo que cambiar de sitio de golpe (agarrar, soltar, cambiar de mano), llega con el impulso que traía
    const braI = dt => { const Q = P.pose.q, R1 = P.rb, R2 = P.rc, O1 = P.ob, O2 = P.oc, ang = (A_, B_, d) => { const w = Math.abs(A_[d] * B_[d] + A_[d + 1] * B_[d + 1] + A_[d + 2] * B_[d + 2] + A_[d + 3] * B_[d + 3]); return 2 * Math.acos(Math.min(1, w)); }; let mu = false;
      for (let s = 0; s < 2; s++) { const L = BRA[s], n0 = 30 + s * 5; let sa = 0; if (P.nb > 1) for (let i = 1; i < 3; i++) { const d = L[i] * 4; sa = Math.max(sa, ang(Q, R1, d) - ang(R1, R2, d)); } const nuevo = !P.fluye && sa > .085 + .05 * Math.pow(dt * 60, 1.4); for (const k of L) { const d = k * 4; for (let i = 0; i < 4; i++) { R2[d + i] = R1[d + i]; R1[d + i] = Q[d + i]; } }
        if (nuevo) { I_.t2[s] = 0; L.forEach((k, i) => { const d = k * 4, x = -Q[d], y = -Q[d + 1], z = -Q[d + 2], w = Q[d + 3], rel_ = T => { const a = T[d], b = T[d + 1], c = T[d + 2], e = T[d + 3]; r4[0] = a * w + e * x + b * z - c * y; r4[1] = b * w + e * y + c * x - a * z; r4[2] = c * w + e * z + a * y - b * x; r4[3] = e * w - a * x - b * y - c * z; if (r4[3] < 0) for (let q = 0; q < 4; q++) r4[q] = -r4[q]; }; rel_(O1); const n = Math.hypot(r4[0], r4[1], r4[2]), an = 2 * Math.atan2(n, r4[3]), m = n0 + i; if (n < 1e-6) { I_.c[m * 7 + 6] = 0; return; } const u = r4[0] / n, v = r4[1] / n, q = r4[2] / n; I_.ax[m * 3] = u; I_.ax[m * 3 + 1] = v; I_.ax[m * 3 + 2] = q; rel_(O2); curvaI(m, an, (an - 2 * Math.atan2(r4[0] * u + r4[1] * v + r4[2] * q, r4[3])) / P.dtA, .16); }); }
        if (I_.t2[s] < .17) { const t = I_.t2[s] += dt; mu = true; L.forEach((k, i) => { const m = n0 + i, d = k * 4, x = enI(m, t); if (!x) return; const h_ = Math.sin(x / 2), w = Math.cos(x / 2), u = I_.ax[m * 3] * h_, v = I_.ax[m * 3 + 1] * h_, q = I_.ax[m * 3 + 2] * h_, a = Q[d], b = Q[d + 1], c = Q[d + 2], e = Q[d + 3]; Q[d] = u * e + w * a + v * c - q * b; Q[d + 1] = v * e + w * b + q * a - u * c; Q[d + 2] = q * e + w * c + u * b - v * a; Q[d + 3] = w * e - u * a - v * b - q * c; }); cadena(L[0]); }
        for (const k of L) { const d = k * 4; for (let i = 0; i < 4; i++) { O2[d + i] = O1[d + i]; O1[d + i] = Q[d + i]; } } }
      P.nb = Math.min(2, (P.nb || 0) + 1); };
    const sigueI = (s, o, dt) => { I_.t += dt; const t = I_.t, ax = I_.ax, S = s.q, O = o.q; for (let k = 0; k < 29; k++) { const d = k * 4, x = enI(k, t); if (!x) { O[d] = S[d]; O[d + 1] = S[d + 1]; O[d + 2] = S[d + 2]; O[d + 3] = S[d + 3]; continue; } const h_ = Math.sin(x / 2), w = Math.cos(x / 2), u = ax[k * 3] * h_, v = ax[k * 3 + 1] * h_, q = ax[k * 3 + 2] * h_, a = S[d], b = S[d + 1], c = S[d + 2], e = S[d + 3]; O[d] = u * e + w * a + v * c - q * b; O[d + 1] = v * e + w * b + q * a - u * c; O[d + 2] = q * e + w * c + u * b - v * a; O[d + 3] = w * e - u * a - v * b - q * c; } const x = enI(29, t); for (let k = 0; k < 3; k++) o.p[k] = s.p[k] + x * ax[87 + k]; if (t >= I_.d) I_.on = false; return o; };
    P.fina = on => { if (h) return; const u = mat.userData.u; if (on) { const pon = q => { if (!P.toma || !piezas.cabeza) return; P.antes_ ||= { g: piezas.cabeza.geometry, c: u.tCar.value, n: u.tCarN.value, k: u.uCaja.value.clone() }; piezas.cabeza.geometry = q.g; u.tCar.value = q.c; u.tCarN.value = q.n; u.uCaja.value.set(0, 0, 1, 1); }; HD[c]?.ok ? pon(HD[c].ok) : Jug.cara(c).then(pon).catch(() => {}); } else if (P.antes_) { const a = P.antes_; P.antes_ = null; piezas.cabeza.geometry = a.g; u.tCar.value = a.c; u.tCarN.value = a.n; u.uCaja.value.copy(a.k); u.uGes.value.set(0, 0, 0); } };
    P.accion = (n, { vel = 1, desde = 0, entra = .12, sale = .18, capa = null, ciclo = false, alFin = null } = {}) => { P.corta(entra); P.ac = { n, t: desde, vel, sale, capa, ciclo, alFin, d: Jug.dur(n), w: 1 }; return P; };
    P.suelta = (d = .2) => { if (P.ac) { P.corta(d); P.ac = null; } return P; };
    // gira un hueso en los ejes del cuerpo: x hacia adelante, y torcer, z hacia los lados
    const tuerce = (n, x, y, z) => { const i = BI[n], p = I.p[i], G = P.GQ, Q = P.pose.q; eu.set(x, y, z, 'YXZ'); q0.setFromEuler(eu); tQ[0] = q0.x; tQ[1] = q0.y; tQ[2] = q0.z; tQ[3] = q0.w; if (p >= 0) { const a = G[p * 4], b = G[p * 4 + 1], c = G[p * 4 + 2], w = G[p * 4 + 3]; qm(tQ, 4, tQ, 0, [a, b, c, w], 0); qm(tQ, 0, [-a, -b, -c, w], 0, tQ, 4); } qm(tQ, 4, tQ, 0, Q, i * 4); Q.set(tQ.subarray(4, 8), i * 4); };
    P.tuerce = tuerce; const PI_ = P.pisa = [0, 1].map(() => ({ on: false, x: 0, z: 0, a: 0, ox: 0, oz: 0, oa: 0, vx: 0, vz: 0, va: 0, px: 1e9, pz: 0, pa: 0, t: 9, h: 0 }));
    const planta = dt => {
      const gx = g.position.x, gz = g.position.z, an = g.rotation.y, c = Math.cos(an), s = Math.sin(an), E = P.esc, X = P.GP, aire = P.alza > .012, viva = dt > 1e-4, v = P.v;
      for (let k = 0; k < 2; k++) {
        const L = PI_[k], S = k ? 'R' : 'L', b = RB['p' + S].pe * 3, lx = X[b], ly = X[b + 1], lz = X[b + 2], wx = gx + (lx * c + lz * s) * E, wz = gz + (lz * c - lx * s) * E;
        if (viva) {
          const jx = wx - L.px, jz = wz - L.pz, da = Math.atan2(Math.sin(an - L.pa), Math.cos(an - L.pa)); L.px = wx; L.pz = wz; L.pa = an; if (jx * jx + jz * jz > .16 || Math.abs(da) > 1) { L.on = false; L.ox = L.oz = L.oa = L.vx = L.vz = L.va = 0; L.t = 9; L.h = 0; continue; }
          const ux = jx / dt, uz = jz / dt;
          if (L.on) { L.ox = L.x - wx; L.oz = L.z - wz; L.oa = Math.atan2(Math.sin(L.a - an), Math.cos(L.a - an)); const e = Math.hypot(L.ox, L.oz); if (aire || ly > .164 || e > .115 + .035 * Math.min(v, 4) || Math.abs(L.oa) > .50) { L.on = false; L.vx = -ux; L.vz = -uz; L.va = -da / dt; L.t = 0; L.h = aire || ly > .164 ? 0 : clamp(.02 + Math.max(e * .30, Math.abs(L.oa) * .09), 0, .07); } }
          if (!L.on) { const w = 17, n = 2, h_ = dt / n; for (let i = 0; i < n; i++) { L.vx += (-w * w * L.ox - 2 * w * L.vx) * h_; L.vz += (-w * w * L.oz - 2 * w * L.vz) * h_; L.va += (-w * w * L.oa - 2 * w * L.va) * h_; L.ox += L.vx * h_; L.oz += L.vz * h_; L.oa += L.va * h_; } L.t += dt; if (!aire && ly < .146 && L.t > .16 && Math.hypot(L.ox, L.oz) < .035 && Math.abs(L.oa) < .10 && Math.hypot(ux, uz) < 1.5) { L.on = true; L.x = wx + L.ox; L.z = wz + L.oz; L.a = an + L.oa; } }
        }
        const sube = L.t < .22 && L.h > 0 ? L.h * Math.sin(Math.PI * L.t / .22) : 0; if (Math.abs(L.ox) + Math.abs(L.oz) > .003 || Math.abs(L.oa) > .012 || sube > .002) { const dx = wx + L.ox - gx, dz = wz + L.oz - gz; P.pierna(S, (dx * c - dz * s) / E, ly + sube, (dx * s + dz * c) / E); if (Math.abs(L.oa) > .012) { tuerce('pie' + S, 0, L.oa, 0); fk1(RB['p' + S].pe); } }
      } };
    // las piernas apuntan para donde uno va y el pecho se queda mirando a lo suyo: sin esto, al ir en diagonal los pies patinaban
    const vuelta = a => Math.atan2(Math.sin(a), Math.cos(a)), orienta = dt => {
      const v = Math.hypot(P.sx, P.sz); let th = 0;
      if (v > .05) { const m = Math.atan2(P.sx, P.sz); const q = (d, t) => Math.abs(d) > 1.75 ? 0 : clamp(d, -t, t); th = q(m, 1.15) * P.wf + q(vuelta(m - Math.PI), 1.15) * P.wa + q(vuelta(m - Math.sign(P.sx) * Math.PI / 2), .7) * Math.max(0, 1 - P.wf - P.wa); } // si el paso que suena va para otro lado (mientras cambia), no se tuerce
      th *= smooth((v - .12) / .55) * (P.ac && !P.ac.capa ? 1 - smooth(P.ac.w) : 1); // en un tiro o un donqueo mandan sus propias piernas
      P.tw += (th - P.tw) * (1 - Math.exp(-dt / .09)); if (Math.abs(P.tw) < .012) return;
      tuerce('cadera', 0, P.tw, 0); P.fk(); tuerce('col1', 0, -P.tw * .45, 0); P.fk(); tuerce('col2', 0, -P.tw * .55, 0); P.fk(); };
    const postura = C => { const w = C.w; let L = P.junta('pieL', va); const lx = L.x, ly = L.y, lz = L.z; L = P.junta('pieR', va); const rx = L.x, ry = L.y, rz = L.z, p = C.pies * w; const X = P.GP, c2 = BI.col2 * 3, ya = Math.atan2(X[c2 + 2] - X[2], X[c2 + 1] - X[1]), inc = C.incl - Math.max(0, ya - .20) * .7, baja = C.baja < 0 ? C.baja : Math.max(0, C.baja - Math.max(0, OF[1] - .052 - X[1]) * .9); P.pose.p[0] += C.dx * w; P.pose.p[1] -= baja * w; tuerce('cadera', inc * .35 * w, C.tuer * .25 * w, C.lado * .25 * w); P.fk(); tuerce('col1', inc * .35 * w, C.tuer * .35 * w, C.lado * .40 * w); P.fk(); tuerce('col2', inc * .30 * w, C.tuer * .40 * w, C.lado * .35 * w); tuerce('cuello', -Math.max(0, inc) * .62 * w, -C.tuer * .7 * w, -C.lado * .6 * w); P.fk();
      const Lx = lerp(lx, C.L[0], p), Lz = lerp(lz, C.L[1], p), Rx = lerp(rx, C.R[0], p), Rz = lerp(rz, C.R[1], p); P.pierna('L', Lx, lerp(ly, C.aL || .106, p), Lz); P.pierna('R', Rx, lerp(ry, C.aR || .106, p), Rz); };
    P.fk = () => { const Q = P.pose.q, G = P.GQ, X = P.GP, pr = I.p; for (const i of ORD) { const p = pr[i], a = i * 4, b = i * 3; if (p < 0) { G[a] = Q[a]; G[a + 1] = Q[a + 1]; G[a + 2] = Q[a + 2]; G[a + 3] = Q[a + 3]; X[b] = OF[b] + P.pose.p[0]; X[b + 1] = OF[b + 1] + P.pose.p[1] + P.alza; X[b + 2] = OF[b + 2] + P.pose.p[2]; continue; } qm(G, a, G, p * 4, Q, a); rv(X, b, G, p * 4, OF[b], OF[b + 1], OF[b + 2]); X[b] += X[p * 3]; X[b + 1] += X[p * 3 + 1]; X[b + 2] += X[p * 3 + 2]; } };
    // centro de la palma en el espacio del cuerpo; r: separación hacia donde mira la palma
    P.palma = (S, out, r = 0) => { const R = RB[S], b = R.m * 3; rv(tP, 0, P.GQ, R.m * 4, R.c[0] + R.n[0] * r, R.c[1] + R.n[1] * r, R.c[2] + R.n[2] * r); return out.set(P.GP[b] + tP[0], P.GP[b + 1] + tP[1], P.GP[b + 2] + tP[2]); };
    P.palmaN = (S, out) => { const R = RB[S]; rv(tP, 0, P.GQ, R.m * 4, ...R.n); return out.set(tP[0], tP[1], tP[2]); };
    P.dedos = (S, out) => { const R = RB[S]; rv(tP, 0, P.GQ, R.m * 4, ...R.y); return out.set(tP[0], tP[1], tP[2]); };
    P.junta = (n, out) => { const b = BI[n] * 3; return out.set(P.GP[b], P.GP[b + 1], P.GP[b + 2]); };
    P.aMundo = v => { const e = P.esc, a = g.rotation.y, c = Math.cos(a), s = Math.sin(a), x = v.x * e, z = v.z * e; return v.set(g.position.x + x * c + z * s, g.position.y + v.y * e, g.position.z - x * s + z * c); };
    P.aCuerpo = v => { const e = 1 / P.esc, a = g.rotation.y, c = Math.cos(a), s = Math.sin(a), x = v.x - g.position.x, z = v.z - g.position.z; return v.set((x * c - z * s) * e, (v.y - g.position.y) * e, (x * s + z * c) * e); };
    // mira cómo estará el cuerpo en el segundo t de un movimiento, sin tocar lo que está haciendo
    P.enClip = (n, t, f) => { const q = Float32Array.from(P.pose.q), p = Float32Array.from(P.pose.p), al = P.alza; muestra(n, t, false, P.pose); P.alza = 0; P.fk(); const r = f(P); P.pose.q.set(q); P.pose.p.set(p); P.alza = al; P.fk(); return r; };
    // brazo: lleva la palma a p, mirando hacia n, con los dedos hacia f
    P.brazo = (S, p, n, f, w = 1, polo = null) => {
      if (w <= .001) return; const R = RB[S], Q = P.pose.q, G = P.GQ, X = P.GP; let sx = X[R.b * 3], sy = X[R.b * 3 + 1], sz = X[R.b * 3 + 2];
      // el hombro ayuda cuando la mano va para arriba
      const up = smooth((p.y - sy + .02) / .45) * w * .45; if (up > .01) { const cl = R.cl; tQ[0] = 0; tQ[1] = 0; tQ[2] = Math.sin(R.sg * up * .5); tQ[3] = Math.cos(R.sg * up * .5); qm(tQ, 4, Q, cl * 4, tQ, 0); Q.set(tQ.subarray(4, 8), cl * 4); cadena(cl); sx = X[R.b * 3]; sy = X[R.b * 3 + 1]; sz = X[R.b * 3 + 2]; }
      const A3 = mk3(f.x, f.y, f.z, n.x, n.y, n.z), qh = [0, 0, 0, 0]; m2q(qh, 0, A3, R.H); rv(tP, 0, qh, 0, R.c[0], R.c[1], R.c[2]); let dx = p.x - tP[0] - sx, dy = p.y - tP[1] - sy, dz = p.z - tP[2] - sz, L = Math.hypot(dx, dy, dz) || 1e-4; const mx = (R.l1 + R.l2) * .992, ux = dx / L, uy = dy / L, uz = dz / L; L = clamp(L, .10, mx);
      let px, py, pz; if (polo) { px = polo.x; py = polo.y; pz = polo.z; } else { px = R.sg * .55; py = -.75; pz = -.45; } let k = px * ux + py * uy + pz * uz; px -= k * ux; py -= k * uy; pz -= k * uz; k = 1 / (Math.hypot(px, py, pz) || 1); px *= k; py *= k; pz *= k;
      const a = (R.l1 * R.l1 - R.l2 * R.l2 + L * L) / (2 * L), y = Math.sqrt(Math.max(R.l1 * R.l1 - a * a, 1e-6)), ex = ux * a + px * y, ey = uy * a + py * y, ez = uz * a + pz * y, fx = ux * L - ex, fy = uy * L - ey, fz = uz * L - ez; const hx = py * uz - pz * uy, hy = pz * ux - px * uz, hz = px * uy - py * ux; // eje del codo
      const qu = [0, 0, 0, 0], qf = [0, 0, 0, 0], qx = [0, 0, 0, 0], ql = [0, 0, 0, 0]; const c1 = cruz([hx, hy, hz], [ex, ey, ez]), c2 = cruz([hx, hy, hz], [fx, fy, fz]); m2q(qu, 0, mk3(ex, ey, ez, ...c1), R.U); m2q(qf, 0, mk3(fx, fy, fz, ...c2), R.V);
      const pon = (i, par, gq) => { qi(qx, G, par * 4); qm(ql, 0, qx, 0, gq, 0); mezcla(Q, i * 4, ql, w); };
      pon(R.b, I.p[R.b], qu); fk1(R.b); pon(R.a, R.b, qf); fk1(R.a);
      // la torsión de la mano se reparte en el antebrazo
      qi(qx, G, R.a * 4); qm(ql, 0, qx, 0, qh, 0); const e = R.ej; let tw = 2 * Math.atan2(ql[0] * e[0] + ql[1] * e[1] + ql[2] * e[2], ql[3]); if (tw > Math.PI) tw -= 2 * Math.PI; if (tw < -Math.PI) tw += 2 * Math.PI; tw = clamp(tw, -2.2, 2.2) * .6; ql[0] = e[0] * Math.sin(tw / 2); ql[1] = e[1] * Math.sin(tw / 2); ql[2] = e[2] * Math.sin(tw / 2); ql[3] = Math.cos(tw / 2); mezcla(Q, R.t * 4, ql, w); fk1(R.t); pon(R.m, R.t, qh); fk1(R.m);
    };
    const mezcla = (Q, i, b, w) => { const s = Q[i] * b[0] + Q[i + 1] * b[1] + Q[i + 2] * b[2] + Q[i + 3] * b[3], v = s < 0 ? -w : w, p = 1 - w; const x = Q[i] * p + b[0] * v, y = Q[i + 1] * p + b[1] * v, z = Q[i + 2] * p + b[2] * v, r = Q[i + 3] * p + b[3] * v, l = 1 / Math.sqrt(x * x + y * y + z * z + r * r || 1); Q[i] = x * l; Q[i + 1] = y * l; Q[i + 2] = z * l; Q[i + 3] = r * l; };
    const fk1 = i => { const p = I.p[i], a = i * 4, b = i * 3; qm(P.GQ, a, P.GQ, p * 4, P.pose.q, a); rv(P.GP, b, P.GQ, p * 4, OF[b], OF[b + 1], OF[b + 2]); P.GP[b] += P.GP[p * 3]; P.GP[b + 1] += P.GP[p * 3 + 1]; P.GP[b + 2] += P.GP[p * 3 + 2]; const h1 = HIJ[i]; if (h1 !== undefined) { const q = h1 * 3; rv(P.GP, q, P.GQ, a, OF[q], OF[q + 1], OF[q + 2]); P.GP[q] += P.GP[b]; P.GP[q + 1] += P.GP[b + 1]; P.GP[q + 2] += P.GP[b + 2]; } };
    const HIJ = {}; for (const S of 'LR') { const R = RB[S]; HIJ[R.cl] = R.b; HIJ[R.b] = R.a; HIJ[R.a] = R.t; HIJ[R.t] = R.m; const L = RB['p' + S]; HIJ[L.mu] = L.pi; HIJ[L.pi] = L.pe; } const cadena = i => { let k = i; while (k !== undefined) { fk1(k); k = HIJ[k]; } };
    // pierna: el tobillo a (x,y,z), la rodilla hacia adelante; el pie conserva su giro
    P.pierna = (S, x, y, z, w = 1) => { const R = RB['p' + S], Q = P.pose.q, G = P.GQ, X = P.GP, b = R.mu * 3; const gp = [G[R.pe * 4], G[R.pe * 4 + 1], G[R.pe * 4 + 2], G[R.pe * 4 + 3]]; let dx = x - X[b], dy = y - X[b + 1], dz = z - X[b + 2], L = Math.hypot(dx, dy, dz); const ux = dx / L, uy = dy / L, uz = dz / L; L = clamp(L, .15, (R.l1 + R.l2) * .997); const kx = X[R.pi * 3] - X[b], ky = X[R.pi * 3 + 1] - X[b + 1], kz = X[R.pi * 3 + 2] - X[b + 2]; let k = kx * ux + ky * uy + kz * uz, px = kx - k * ux, py = ky - k * uy, pz = kz - k * uz; if (Math.hypot(px, py, pz) < .03) { rv(tP, 0, G, 0, 0, 0, 1); k = tP[0] * ux + tP[1] * uy + tP[2] * uz; px = tP[0] - k * ux; py = tP[1] - k * uy; pz = tP[2] - k * uz; } k = 1 / (Math.hypot(px, py, pz) || 1); px *= k; py *= k; pz *= k;
      const a = (R.l1 * R.l1 - R.l2 * R.l2 + L * L) / (2 * L), h_ = Math.sqrt(Math.max(R.l1 * R.l1 - a * a, 1e-6)), ex = ux * a + px * h_, ey = uy * a + py * h_, ez = uz * a + pz * h_, fx = ux * L - ex, fy = uy * L - ey, fz = uz * L - ez, qu = [0, 0, 0, 0], qx = [0, 0, 0, 0], ql = [0, 0, 0, 0]; m2q(qu, 0, mk3(ex, ey, ez, px, py, pz), R.U); qi(qx, G, 0); qm(ql, 0, qx, 0, qu, 0); mezcla(Q, R.mu * 4, ql, w); fk1(R.mu); m2q(qu, 0, mk3(fx, fy, fz, px, py, pz), R.V); qi(qx, G, R.mu * 4); qm(ql, 0, qx, 0, qu, 0); mezcla(Q, R.pi * 4, ql, w); fk1(R.pi); qi(qx, G, R.pi * 4); qm(ql, 0, qx, 0, gp, 0); mezcla(Q, R.pe * 4, ql, w); fk1(R.pe); };
    // agarra la bola con las dos manos: b en el cuerpo, r radio; ej: de la derecha a la izquierda
    P.dosManos = (b, w = 1, giro = 0, r = .118) => { const c = Math.cos(giro), s = Math.sin(giro); for (const [S, k] of [['L', 1], ['R', -1]]) { va.set(c * k * r, 0, -s * k * r + (k > 0 ? 0 : -.0)); vb.copy(b).add(va); vc.set(-c * k, .05, s * k); P.brazo(S, vb, vc, vv.set(s * .55 + k * .12, .55, c * .80), w); } P.puno[0] = P.puno[1] = .22; };
    const vv = V();
    /* cada cuadro: 1) piernas según la velocidad, 2) la acción encima, 3) lo que haga falta con las manos, 4) a los huesos */
    P.tick = (dt, manos) => {
      P.tq += dt; { const al = P.alza, va_ = (al - (P.al0 || 0)) / Math.max(dt, .004); if (dt > 1e-4) { if (al <= 0 && P.al0 > 0 && P.al0 < .30) P.gv += clamp(-(P.alv || 0) * .80, 0, 4.0); P.alv = al > 0 ? va_ : 0; P.al0 = al; } if (P.golpe > 1e-4 || P.gv > 1e-3) for (let i = 0; i < 2; i++) { const h_ = dt / 2; P.gv += (-13 * 13 * P.golpe - 26 * P.gv) * h_; P.golpe = Math.max(0, P.golpe + P.gv * h_); } else P.golpe = P.gv = 0; }
      const vr = P.v / KP.v, kx = 1 - Math.exp(-dt / (P.pisar ? .045 : .085)), kv_ = 1 - Math.exp(-dt / .13); P.sx += (vr * Math.sin(P.vd) - P.sx) * kx; P.sz += (vr * Math.cos(P.vd) - P.sz) * kx; const v = Math.hypot(P.sx, P.sz), def = P.modo === 'def', an = v > .05 ? Math.abs(Math.atan2(P.sx, P.sz)) : P.wa > .5 ? 3 : P.wf > .5 ? 0 : 1.4, W = P.modo === 'bola' ? CON : SIN; const kw = kv_ * clamp((v - .15) / 1.1); P.wf += (1 - smooth((an - .87) / .55) - P.wf) * kw; P.wa += (smooth((an - 1.95) / .55) - P.wa) * kw; const fr = P.wf, at = P.wa, la = Math.max(0, 1 - fr - at); let s;
      if (P.modo !== P.modoA || P.reposo !== P.repA) { if (P.modoA !== null && !(P.ac && !P.ac.capa)) P.corta(P.modo !== P.modoA ? .13 : .18); P.modoA = P.modo; P.repA = P.reposo; } if (P.rev ? at < .42 : at > .58) { P.rev = !P.rev; P.fase = 1 - P.fase; } P.qi += clamp(1 - smooth((v - .10) / .70) - P.qi, -dt / .20, dt / .26);
      if (P.ac && !P.ac.capa && P.ac.w >= 1 && (P.ac.ciclo || P.ac.t + dt * P.ac.vel < P.ac.d - P.ac.sale)) s = null; else {
        let i = 0; while (i < 1 && v > W[i + 1][1]) i++; const [n0, v0] = W[i], [n1, v1] = W[i + 1], u = clamp((v - v0) / (v1 - v0)), d0 = Jug.dur(n0), d1 = Jug.dur(n1); let paso = lerp(v0 * d0, v1 * d1, u); if (v > v1) paso *= Math.pow(v / v1, .12); const pl = 2.15 * Jug.dur('ladoR'); paso = 1 / ((fr + at) / paso + la / pl); P.fase = (P.fase + dt * vr / paso) % 1; P.fl = (P.fl + dt * vr / paso) % 1; const f = P.fase;
        s = tA; const base = (o_, fa) => { if (u <= 0) return muestra(n0, fa * d0, true, o_); if (u >= 1) return muestra(n1, fa * d1, true, o_); muestra(n0, fa * d0, true, o_); muestra(n1, fa * d1, true, tB); return funde(o_, tB, u, o_); };
        base(tA, P.rev ? 1 - f : f); if (la > .01) { P.wl += ((P.sx > 0 ? 1 : 0) - P.wl) * (1 - Math.exp(-dt / .075)); { const w = P.wl; muestra(w > .5 ? 'ladoL' : 'ladoR', P.fl * Jug.dur('ladoR'), true, tB); if (w > .03 && w < .97) { muestra(w > .5 ? 'ladoR' : 'ladoL', P.fl * Jug.dur('ladoR'), true, tD); funde(tB, tD, w > .5 ? 1 - w : w, tB); } } funde(tA, tB, la, tA, P.modo === 'bola' ? MASK.abajo : null); }
        const q = smooth(P.qi); if (q > .001) { muestra(def ? 'defiende' : P.modo === 'bola' ? 'amenaza' : P.reposo, P.tq, true, tB); funde(tA, tB, q, tA); }
        if (P.brazos) P.wb = Math.min(1, P.wb + dt * 6); else P.wb = Math.max(0, P.wb - dt * 6); if (P.brazos) { if (P.bn && P.bn !== P.brazos && P.wb > .1) P.corta(.12); P.bn = P.brazos; } if (P.wb > 0 && P.bn) { muestra(P.bn, P.tq, true, tB); funde(tA, tB, P.wb * (1 - la * .8), tA, MASK.brazos); }
      }
      if (P.ac) { const a = P.ac; a.t += dt * a.vel; muestra(a.n, a.t, a.ciclo, tC); if (a.capa) { const w = a.ciclo ? 1 : Math.min(1, (a.d - a.t) / a.sale / 1); funde(tA, tC, clamp(w), tA, MASK[a.capa]); s = tA; } else { const w = a.ciclo ? 1 : clamp((a.d - a.t) / a.sale); a.w = w; if (s && w < 1) { funde(tA, tC, smooth(w), tA); s = tA; } else if (w < 1) { s = tC; } else s = tC; } if (!a.ciclo && a.t >= a.d) { const f = a.alFin; if (P.ac === a) { P.corta(.12); P.ac = null; } f?.(); } }
      if (P.ya) for (const k of BRZ) { const d = k * 4, Q = P.pose.q, L = P.qb; L[d] = Q[d]; L[d + 1] = Q[d + 1]; L[d + 2] = Q[d + 2]; L[d + 3] = Q[d + 3]; } if (I_.pend) { if (P.ya) empiezaI(s); else I_.pend = false; } if (I_.on) s = sigueI(s, tE, dt); if (dt > 1e-4) { P.qa.set(P.qb); P.pa.set(P.pb); P.dtA = dt; } P.qb.set(s.q); P.pb.set(s.p); P.ya = true;
      copia(s, P.pose); P.fk(); if (P.pisar) orienta(dt);
      const ga = P.agache + P.golpe; if (ga > .004) { const L = P.junta('pieL', va), lx = L.x, ly = L.y, lz = L.z, R = P.junta('pieR', vb), rx = R.x, ry = R.y, rz = R.z; P.pose.p[1] -= ga; P.fk(); P.pierna('L', lx, ly, lz); P.pierna('R', rx, ry, rz); }
      if (P.cuer.w > .004) postura(P.cuer);
      if (P.encima) { P.dt_ = dt; P.encima(P); } // lo que un tiro le cambia al cuerpo
      if (P.pisar && !(P.ac && SINP[P.ac.n])) planta(dt);
      { const pu = P.v > 2 && !P.ac ? .55 : .32; P.puno[0] += (pu - P.puno[0]) * .2; P.puno[1] += (pu - P.puno[1]) * .2; } P.fluye = false; if (P.ac && Jug.GESTOS[P.ac.n]) Jug.GESTOS[P.ac.n](P, dt); else if (P.ges) Jug.quitaGesto(P); manos?.(P); if (dt > 1e-4) braI(dt); { const q = P.pose.q; let s = 0; for (let k = 0; k < 116; k++) s += q[k]; if (!isFinite(s)) { for (let k = 0; k < 116; k++) q[k] = k % 4 === 3 ? 1 : 0; muestra(P.reposo, P.tq, true, P.pose); P.qb.set(q); P.qa.set(q); I_.on = false; I_.t2[0] = I_.t2[1] = 9; P.nb = 0; P.fk(); } } P.aplica(dt);
    };
    const RISA = { celebra: [.35, .9], baila: [.22, 1], baila2: [.22, 1], festeja: [.4, .9], brinca: [.5, .9], brinca2: [.5, .9], desafora: [.85, .45], abraza: [.35, 1], fuerza: [.8, .3], llama: [.45, .9], tres: [.25, .7], hielo: [0, .5], musculo: [.8, .2], pecho: [.7, .4], donque1: [.55, 0], donque2: [.55, 0], donque3: [.55, 0], lamenta: [.2, -.4], corre: [.2, 0] };
    const gesto = dt => { const e = mat.userData.u.uGes.value, [b, r] = P.cara || RISA[P.ac?.n] || (P.v > 4 ? [.18, 0] : [0, 0]); P.pest -= dt; if (P.pest < -.16) P.pest = rnd(1.6, 5); e.x = .13 + .87 * (P.pest < 0 ? Math.sin(clamp(-P.pest / .16) * Math.PI) : 0); const k = 1 - Math.exp(-7 * Math.max(0, dt)); e.y += (b * (.75 + .25 * Math.sin(P.tq * 9)) - e.y) * k; e.z += (r - e.z) * k; };
    // cada pierna del pantalón y las trenzas son un resorte: se quedan atrás, llegan, se pasan un chin y se asientan
    const TL = [['L', 17, .34, .0068, .042], ['R', 17, .34, .0068, .042], ['P', 11.5, .24, .0105, .060]].map(([n, w, z, k, m]) => ({ n, w, z, k, m, a: null, x: V(), v: V(), f: 0 }));
    const tela = (dt, c0, s0) => { const u = mat.userData.u; for (const T of TL) {
      if (T.n === 'P') { P.junta('cabeza', va); va.y += .06; } else { P.junta('muslo' + T.n, va); P.junta('pierna' + T.n, vb); va.lerp(vb, .78); } P.aMundo(va); if (!T.a) { T.a = va.clone(); continue; }
      vb.copy(va).sub(T.a).multiplyScalar(1 / Math.max(dt, .002)); T.a.copy(va); const s = vb.length(); if (s > 14) vb.multiplyScalar(0); const n = Math.min(4, Math.ceil(dt / .009)), h_ = Math.min(dt, .05) / n; vc.copy(vb).multiplyScalar(-T.k); const l = vc.length(); if (l > T.m) vc.multiplyScalar(T.m / l);
      for (let i = 0; i < n; i++) { T.v.x += ((vc.x - T.x.x) * T.w * T.w - 2 * T.z * T.w * T.v.x) * h_; T.v.y += ((vc.y - T.x.y) * T.w * T.w - 2 * T.z * T.w * T.v.y) * h_; T.v.z += ((vc.z - T.x.z) * T.w * T.w - 2 * T.z * T.w * T.v.z) * h_; T.x.addScaledVector(T.v, h_); } const q = T.x.length(); if (q > T.m * 1.25) T.x.multiplyScalar(T.m * 1.25 / q); if (!isFinite(q)) { T.x.set(0, 0, 0); T.v.set(0, 0, 0); }
      const e = u['uVu' + T.n].value, x = T.x.x * c0 - T.x.z * s0, z = T.x.x * s0 + T.x.z * c0; if (T.n === 'P') e.set(x, T.x.y * .7, z); else { T.f = (T.f + dt * (3 + Math.min(s, 6) * 2.6)) % 6.2832; e.set(x, T.x.y * .6, z, T.f); } } };
    P.aplica = dt => {
      const Q = P.pose.q; for (const k of A.b) hu[k].quaternion.set(Q[k * 4], Q[k * 4 + 1], Q[k * 4 + 2], Q[k * 4 + 3]); hu[0].position.set(OF[0] + P.pose.p[0], OF[1] + P.pose.p[1] + P.alza, OF[2] + P.pose.p[2]);
      const G = P.ges && (P.toma || !(typeof Pa !== 'undefined' && Pa.repe)) ? P.ges : null; if (P.lengua) P.lengua.visible = !!G && G.len > .03; // en las repeticiones no sale: ahí se ve lo grabado
      for (const [S, k, sg, mk] of [['L', 0, 1, I.mL], ['R', 1, -1, I.mR]]) { const c = P.puno[k], de = v => G ? lerp(c, v, G.m) : c; va.set(...mk[1]); hu[BI['dedos' + S]].quaternion.setFromAxisAngle(va, sg * de(G?.d1) * 1.45); hu[BI['dedos2' + S]].quaternion.setFromAxisAngle(va, sg * de(G?.d2) * 1.75); ex[k * 2].quaternion.setFromAxisAngle(va, sg * de(G?.o1) * 1.45); ex[k * 2 + 1].quaternion.setFromAxisAngle(va, sg * de(G?.o2) * 1.75); vb.set(...mk[2]); hu[BI['pulgar' + S]].quaternion.setFromAxisAngle(vb, -sg * de(G?.t) * .75); }
      // la cabeza busca lo que hay que mirar
      if (P.mira) { P.junta('cabeza', va); vb.copy(P.mira); P.aCuerpo(vb); vb.sub(va); rv(tP, 0, P.GQ, BI.col2 * 4, 0, 0, 1); let y = Math.atan2(vb.x, vb.z) - Math.atan2(tP[0], tP[2]); y = Math.atan2(Math.sin(y), Math.cos(y)); const pt = clamp(-Math.atan2(vb.y, Math.hypot(vb.x, vb.z)) - P.cuer.incl * P.cuer.w * .5, -.42, .5); if (Math.abs(y) > 2.2) y = 0; y = clamp(y, -1.0, 1.0); const k = 1 - Math.exp(-9 * (dt || .016)); P.my = lerp(P.my || 0, y, k); P.mp = lerp(P.mp || 0, pt, k); q1.setFromEuler(eu.set(P.mp * .45, P.my * .45, 0, 'YXZ')); const sm_ = .8 * (1 - (G ? G.c : 0)); hu[BI.cuello].quaternion.slerp(q1, sm_); hu[BI.cabeza].quaternion.slerp(q1, sm_); }
      if (G) { q1.setFromEuler(eu.set(G.hx * .5 * G.c, G.hy * .5 * G.c, G.hz * .5 * G.c, 'YXZ')); hu[BI.cuello].quaternion.multiply(q1); hu[BI.cabeza].quaternion.multiply(q1); } // la cabeza del gesto
      cu.rotation.set(P.inc, 0, P.incz);
      // la tela: un resorte que persigue la cadera
      const c0 = Math.cos(g.rotation.y), s0 = Math.sin(g.rotation.y); va.set(g.position.x, g.position.y + (P.pose.p[1] + P.alza) * P.esc, g.position.z); if (P.hp && dt > 0) { vb.copy(va).sub(P.hp).multiplyScalar(1 / dt); vc.copy(vb).sub(P.hv).multiplyScalar(1 / Math.max(dt, .008)); P.hv.copy(vb); const L = P.vu, k = Math.min(1, dt * 14); const tx = clamp(-vb.x * .0045 - vc.x * .0011, -.045, .045), ty = clamp(-vb.y * .010, -.02, .035), tz = clamp(-vb.z * .0045 - vc.z * .0011, -.045, .045); L.x += (tx - L.x) * k; L.y += (ty - L.y) * k; L.z += (tz - L.z) * k; mat.userData.u.uVue.value.set(L.x * c0 - L.z * s0, L.y, L.x * s0 + L.z * c0); if (!o.lejos) tela(dt, c0, s0); } P.hp = (P.hp || V()).copy(va);
      if (h || o.fino || P.toma) gesto(dt || 0);
    };
    P.hueso = (n, out = V()) => { hu[BI[n]].updateWorldMatrix(true, false); return hu[BI[n]].getWorldPosition(out); };
    P.quitar = () => { P.fuera = true; g.parent?.remove(g); mat.dispose(); matM?.dispose(); const t = o.texto; if (!o.textoFijo) { t?.dispose?.(); if (t?.image?.getContext) t.image.width = t.image.height = 0; } sk.dispose?.(); };
    P.ver = v => { g.visible = v; }; return P;
  };
}
