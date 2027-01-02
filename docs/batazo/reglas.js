// Equipos, calendario, física del batazo y reglas del partido. Aquí no se dibuja nada.
const EQ = [
  { id: 'licey', n: 'Tigres del Licey', ap: 'Tigres', art: 'los', de: 'del Licey', co: 'Licey', ab: 'LIC', c: '#1746b3', c2: '#ffffff', ini: 'L', est: 'quisqueya' },
  { id: 'escogido', n: 'Leones del Escogido', ap: 'Leones', art: 'los', de: 'del Escogido', co: 'Escogido', ab: 'ESC', c: '#c4141d', c2: '#ffffff', ini: 'E', est: 'quisqueya' },
  { id: 'aguilas', n: 'Águilas Cibaeñas', ap: 'Águilas', art: 'las', de: 'Cibaeñas', co: 'Águilas', ab: 'AGU', c: '#f3bd12', c2: '#111111', ini: 'A', est: 'cibao', osc: 1 },
  { id: 'estrellas', n: 'Estrellas Orientales', ap: 'Estrellas', art: 'las', de: 'Orientales', co: 'Estrellas', ab: 'EST', c: '#0f7a3d', c2: '#ffffff', ini: 'E', est: 'tetelo' },
  { id: 'toros', n: 'Toros del Este', ap: 'Toros', art: 'los', de: 'del Este', co: 'Toros', ab: 'TOR', c: '#e8651a', c2: '#ffffff', ini: 'T', est: 'micheli' },
  { id: 'gigantes', n: 'Gigantes del Cibao', ap: 'Gigantes', art: 'los', de: 'del Cibao', co: 'Gigantes', ab: 'GIG', c: '#7a2531', c2: '#ffffff', ini: 'G', est: 'javier' },
];
const PAIS = [
  { id: 'rd', n: 'República Dominicana', ap: 'Dominicana', de: 'Selección campeona', co: 'Dominicana', ab: 'DOM', c: '#0b2f82', c2: '#cf1226', ini: 'RD', est: 'quisqueya' },
  { id: 've', n: 'Venezuela', ap: 'Venezuela', de: 'Campeón de Venezuela', co: 'Venezuela', ab: 'VEN', c: '#7d1733', c2: '#f3bd12', ini: 'V', est: 'quisqueya' },
  { id: 'pr', n: 'Puerto Rico', ap: 'Puerto Rico', de: 'Campeón de Puerto Rico', co: 'Puerto Rico', ab: 'PUR', c: '#c4141d', c2: '#ffffff', ini: 'PR', est: 'quisqueya' },
  { id: 'mx', n: 'México', ap: 'México', de: 'Campeón de México', co: 'México', ab: 'MEX', c: '#0c5b3a', c2: '#ffffff', ini: 'M', est: 'quisqueya' },
];
const equipo = i => i >= 130 ? Estrellas.lado(1) : i >= 120 ? CLAS[i - 120] : i >= 110 ? PAIS[i - 110] : liga()[i]; // el rival, en la liga donde estás; del 110 en adelante, los de los torneos aparte
// Nivel de los lanzadores: sube con cada temporada
const NV = [
  { n: 'Novato', T: 1.26, mph: 88, tipos: ['Recta', 'Cambio', 'Curva'] },
  { n: 'Regular', T: 1.15, mph: 90, tipos: ['Recta', 'Cambio', 'Curva', 'Slider'] },
  { n: 'Titular', T: 1.05, mph: 92, tipos: ['Recta', 'Cambio', 'Curva', 'Slider', 'Sinker'] },
  { n: 'Estrella', T: .96, mph: 94, tipos: ['Recta', 'Cambio', 'Curva', 'Slider', 'Sinker'] },
  { n: 'Leyenda', T: .88, mph: 96, tipos: ['Recta', 'Cambio', 'Curva', 'Slider', 'Sinker'] },
  { n: 'Inmortal', T: .80, mph: 98, tipos: ['Recta', 'Cambio', 'Curva', 'Slider', 'Sinker', 'Splitter'], aprieta: 1, tapa: .26, estudia: .5 }, // para quien ya lo tiene todo: menos margen, esconden mejor la bola y te estudian
];
const APELL = ['Rosario', 'Peralta', 'De los Santos', 'Encarnación', 'Mejía', 'Tavárez', 'Polanco', 'Familia', 'Castillo', 'Ureña', 'Paulino', 'Liriano', 'Brito', 'Ogando', 'Severino', 'Arias', 'Mateo', 'Abreu', 'Guzmán', 'Báez'];
const PIELES = ['#c98f66', '#a06a45', '#7a4b30', '#5b3522', '#3a2118'], BATES = ['#b98245', '#231914', '#7a1d1d', '#1c4d6b', '#d8b06a'];
// Estilos de bateo: cambia la postura, el bate y la pierna; el swing pega igual en todos
const ESTILOP = ['Clásico', 'Candela']; // cómo lanza el pitcher
const ESTILO = ['Clásico', 'Manos arriba', 'Plantado', 'De frente', 'Bate al pitcher', 'Patada alta', 'Bate inquieto', 'Agachado', 'Toquecito', 'Bien abierto', 'Base ancha', 'Dile adiós'];
const NOMAT = { pod: 'Poder', con: 'Contacto', vel: 'Velocidad', ojo: 'Ojo', gua: 'Guante', bra: 'Brazo', rec: 'Recta', ctl: 'Control', mov: 'Quiebre', agu: 'Aguante' }, DESC = { pod: 'Batazos más lejos', con: 'PCI más grande: más margen al batear', vel: 'Corres y robas más rápido', ojo: 'Lees mejor los lanzamientos', gua: 'Llegas a más bolas y no se te caen', bra: 'Tiras más duro y más derecho', rec: 'Lanzas más duro', ctl: 'La bola va donde apuntas', mov: 'Tus lanzamientos rompen más', agu: 'El brazo te dura más entradas' };
// Especialidades: lo que se compra con puntos cuando ya entrenaste lo básico
const ESPEC = [{ k: 'frio', n: 'Sangre fría', d: 'Más margen con corredor en segunda o tercera', p: 45 }, { k: 'pared', n: 'Contra la pared', d: 'Más margen cuando tienes dos strikes', p: 60 }, { k: 'lector', n: 'Lector de lanzadores', d: 'Sabes qué viene desde que suelta la bola', p: 80 }, { k: 'cierre', n: 'Dueño del cierre', d: 'Tus batazos salen más duros desde la séptima', p: 100 }];
const atributos = (m, str) => { const a = { ...G.yo.at }, e = G.yo.esp || {}; if (e.frio && (m.bases[2] || m.bases[3])) a.con += 24; if (e.pared && str > 1) a.con += 24; if (e.cierre && m.ent > (m.inn || 9) - 3) a.pod += 24; return a; };
const vacio = () => ({ jj: 0, vb: 0, h: 0, d2: 0, d3: 0, hr: 0, ci: 0, bb: 0, k: 0, br: 0, cr: 0, dj: 0, de: 0, dg: 0, dh: 0, ri: 0, cs: 0, lj: 0, lo: 0, lh: 0, lc: 0, lb: 0, lk: 0, lr: 0, lg: 0, lp: 0, ln: 0, le: 0 }); // las que empiezan con l son de lanzar: juegos, outs, hits, carreras, boletos, ponches, jonrones, ganados, perdidos, lanzamientos y completos. br y cr: bases robadas y cogido robando; dj, de y dg: jugadas, errores y jugadas grandes a la defensa
const gauss = () => (Math.random() + Math.random() + Math.random() - 1.5) * .82;
const avg = s => s.vb ? (s.h / s.vb).toFixed(3).replace(/^0/, '') : '.000', nivelAt = a => Math.round((a.pod + a.con + a.vel + a.ojo) / 4), costo = v => v >= 99 ? 0 : v < 50 ? 1 : v < 70 ? 2 : 3;

const borde = (x, y) => 1.2 - .6 * smooth((Math.max(Math.abs(x) / .27, Math.abs(y - .85) / .35) - .35) / .75); // en los duelos, el margen del bateador: 1.2 por el medio, .6 en las esquinas

/* ---------- Física del batazo ---------- */
const xNv = nv => NV[nv].x ?? nv, xB = nv => xNv(NV[nv].b ?? nv); // qué tan dura es una liga, en una sola medida: los niveles 0 a 5 y los de las otras ligas. xB: sin contar la dificultad que escogiste
const G0 = 9.81, ROCE = .0046, DT = 1 / 60, TIRO = 32;
// Los tres swings. 0 normal; 1 de poder: sale más duro y más alto, con menos margen; 2 de contacto: más margen, pero sale más suave y más baja
const SWING = [{ n: 'Normal', t: 1, r: 1, v: 1, la: 0 }, { n: 'Poder', t: .68, r: .76, v: 1, la: 5 }, { n: 'Contacto', t: 1.2, r: 1.3, v: .88, la: -2 }], cualSw = p => p === 2 ? 2 : p ? 1 : 0;
const F = {
  ventana: (at, nv, poder) => (.092 + at.con * .00034 - xB(nv) * .006 - (NV[nv].aprieta ? .010 : 0)) * SWING[cualSw(poder)].t * (NV[nv].kv || 1),
  radio: (at, nv, poder) => (.168 + at.con * .00072 - xB(nv) * .008 - (NV[nv].aprieta ? .018 : 0)) * SWING[cualSw(poder)].r * (NV[nv].kr || 1),
  // dx, dy: distancia del toque a la bola. terr: segundos, negativo = temprano
  contacto(dx, dy, terr, at, nv, poder, bor = 1) {
    const w = cualSw(poder), S = SWING[w], W = this.ventana(at, nv, w) * bor, Rr = this.radio(at, nv, w) * bor, d = Math.hypot(dx, dy) / Rr, tt = Math.abs(terr) / W;
    if (d > 1 || tt > 1) return null;
    const q = clamp(1 - .5 * d * d - .5 * tt * tt);
    const vel = 17 + 32.6 * S.v * Math.pow(q, 1.3) * (.908 + at.pod * .0014) + (w === 1 ? 2.9 * q : 0) + gauss();
    const la = 13 - dy / Rr * 42 + S.la + gauss() * 5; // tocar debajo de la bola la eleva
    const yaw = clamp(terr / W, -1, 1) * 60 + gauss() * 6;
    return { q, vel, la: clamp(la, -35, 78), yaw, tt: terr / W };
  },
  trayecto(vel, la, yaw, p0) {
    const a = la * RAD, y = yaw * RAD, v = V(Math.sin(y) * Math.cos(a) * vel, Math.sin(a) * vel, -Math.cos(y) * Math.cos(a) * vel), p = p0.clone(), pts = [p.clone()];
    const o = { pts, bote: -1, hr: false, regla: false, dist: 0, cruce: -1, muro: -1 };
    for (let i = 1; i < 780; i++) {
      const s = v.length(); v.multiplyScalar(1 - ROCE * s * DT); v.y -= G0 * DT * (o.bote < 0 && la > 8 ? .93 : 1); p.addScaledVector(v, DT); // el efecto de la bola la sostiene un poco
      if (p.y < .04) { p.y = .04; if (o.bote < 0) { o.bote = i; o.dist = Math.hypot(p.x, p.z); } if (Math.abs(v.y) > 1.2) { v.y *= -.42; v.x *= .72; v.z *= .72; } else { v.y = 0; const f = Math.max(0, 1 - 1.1 * DT - 2.2 * DT / Math.max(.3, s)); v.x *= f; v.z *= f; } }
      const ang = Math.atan2(p.x, -p.z), r = Math.hypot(p.x, p.z), rm = Est.radio(ang);
      if (o.cruce < 0 && r > rm - .15) { const enj = Math.abs(ang) <= Math.PI / 4; if (p.y > (enj ? Est.muro() + .1 : 1.2)) { o.cruce = i; if (enj && o.bote < 0) o.hr = true; else if (o.bote >= 0) o.regla = true; } else { if (o.muro < 0) o.muro = i; const n = V(Math.sin(ang), 0, -Math.cos(ang)), vr = v.dot(n); if (vr > 0) v.addScaledVector(n, -1.35 * vr); p.x = n.x * (rm - .2); p.z = n.z * (rm - .2); } }
      pts.push(p.clone()); if (v.length() < .25 && p.y < .1) break; if (o.cruce > 0 && i > o.cruce + 170) break;
    }
    if (o.bote < 0) o.dist = Math.hypot(p.x, p.z);
    const b = pts[Math.max(1, o.bote < 0 ? pts.length - 1 : o.bote)], ab = Math.atan2(b.x, -b.z); o.foul = !o.hr && Math.abs(Math.hypot(b.x, b.z) < 20 ? yaw * RAD : ab) > Math.PI / 4 || Math.abs(yaw) > 47; if (o.foul) o.hr = false;
    if (o.hr) { // distancia que habría recorrido sin gradas
      const q = pts[Math.min(pts.length - 1, o.cruce)].clone(), w = pts[Math.min(pts.length - 1, o.cruce)].clone().sub(pts[o.cruce - 1]).divideScalar(DT); for (let i = 0; i < 400 && q.y > 0; i++) { w.multiplyScalar(1 - ROCE * w.length() * DT); w.y -= G0 * DT * .93; q.addScaledVector(w, DT); } o.dist = Math.hypot(q.x, q.z); }
    return o;
  },
  puestos: () => { const r = Est.radio(0) / 125; return [[0, -17.6, 'P'], [18.6, -25, '1B'], [9, -38, '2B'], [-9.5, -38, 'SS'], [-19, -25, '3B'], [-39 * r, -80 * r, 'LF'], [0, -98 * r, 'CF'], [39 * r, -80 * r, 'RF']]; },
  tBase: (n, v) => .55 + n * 27.4 / (v * (n > 2 ? 1.05 : 1)) + (n > 1 ? .3 * (n - 1) : 0),
  jugada(tr, nv, velC, bases, outs) {
    const ps = this.puestos(), vf = 5.4 + xNv(nv) * .12, vo = 6.9 + xNv(nv) * .15, r = { tipo: '', n: 0, movs: [], carreras: 0, outs: 0, tiros: [], tr };
    const mueve = (de, a) => { r.movs.push([de, a]); if (a >= 4) r.carreras++; };
    if (tr.foul) { r.tipo = 'foul'; return r; }
    if (tr.hr) { r.tipo = 'hr'; r.n = 4; for (let b = 3; b > 0; b--) if (bases[b]) mueve(b, 4); mueve(0, 4); return r; }
    let best = null; const lim = tr.regla ? tr.cruce : tr.pts.length;
    const mira = i => { const p = tr.pts[Math.min(i, tr.pts.length - 1)], t = i * DT; if (p.y > 2.5) return; ps.forEach((f, j) => { if (best) return; const d = Math.hypot(p.x - f[0], p.z - f[1]), reac = j ? .38 : .62; if (reac + Math.max(0, d - 1.1) / (j > 4 ? vo : vf) <= t) best = { j, t, p, aire: tr.bote < 0 || i < tr.bote }; }); };
    for (let i = 4; i < lim && !best; i += 2) mira(i); if (!tr.regla) for (let i = lim; i < lim + 900 && !best; i += 4) mira(i);
    if (!best) { r.tipo = 'hit'; r.n = 2; r.regla = true; for (let b = 3; b > 0; b--) if (bases[b]) mueve(b, Math.min(4, b + 2)); mueve(0, 2); return r; }
    r.f = best.j; r.t = best.t; r.p = best.p.clone(); r.aire = best.aire; const inf = best.j < 5, dTiro = b => Math.hypot(best.p.x - BASES[b].x, best.p.z - BASES[b].z); r.pase = inf ? .85 : 1.3 + (tr.muro > 0 && !best.aire ? rnd(.2, 2.3) : 0);
    if (best.aire) { r.tipo = 'elevado'; r.linea = best.t < 1.5; r.outs = 1; if (bases[3] && outs < 2 && !inf && Math.hypot(best.p.x, best.p.z) > 68 && Math.random() < .85) { mueve(3, 4); r.sac = true; r.tiros = [4]; } return r; }
    const llega = b => best.t + r.pase + dTiro(b) / TIRO;
    let n = 0; while (n < 3 && this.tBase(n + 1, velC) + (n ? .35 : 0) < llega(n + 1)) n++;
    if (!n && !inf) n = 1;
    if (!n) { r.tipo = 'rodado'; r.outs = 1; if (bases[1] && outs < 2 && best.j && Math.random() < .42) { r.outs = 2; r.doble = true; r.tiros = [2, 1]; if (outs + 2 < 3) { if (bases[3]) mueve(3, 4); if (bases[2]) mueve(2, 3); } } else { r.tiros = [1]; if (outs < 2) { if (bases[3] && (bases[2] && bases[1] || Math.random() < .55)) mueve(3, 4); else if (bases[3]) r.q3 = 1; if (bases[2] && !r.q3) mueve(2, 3); if (bases[1]) { if (!(r.q3 && bases[2])) mueve(1, 2); } } } return r; }
    r.tipo = 'hit'; r.n = n; r.tiros = [Math.min(3, n + 1)]; if (bases[3]) mueve(3, 4); if (bases[2]) mueve(2, n > 1 || Math.random() < (outs === 2 ? .85 : .6) ? 4 : 3); const tapa = r.movs.some(m => m[0] === 2 && m[1] === 3);
    if (bases[1]) mueve(1, n === 1 ? (!tapa && Math.random() < .22 ? 3 : 2) : n === 2 ? (Math.random() < .45 ? 4 : 3) : 4); mueve(0, n); return r;
  },
};

/* ---------- Los lanzadores buenos aprenden dónde no le das ----------
   El cuadro en nueve partes: n, cuántas te tiraron ahí hace poco; s, qué tan bien le diste. Adentro y afuera se miden desde tu lado del plato */
const Mapa = {
  z(x, y) { const u = x * lado(), v = (y - ZONA.a) / (ZONA.b - ZONA.a); return (u < -.085 ? 0 : u > .085 ? 2 : 1) + 3 * (v < .36 ? 0 : v < .68 ? 1 : 2); },
  de(g = G) { return g.mapa?.length === 9 ? g.mapa : (g.mapa = Array.from({ length: 9 }, () => [0, 0])); },
  anota(r) { if (!G || r.res === 'bola') return; const M = this.de(), z = this.z(r.x, r.y), q = r.res === 'contacto' ? r.c.q : 0; for (const c of M) { c[0] *= .975; c[1] *= .975; } M[z][0] = +(M[z][0] + 1).toFixed(3); M[z][1] = +(M[z][1] + q).toFixed(3); },
  vale(z) { const c = this.de()[z]; return (c[1] + 1.1) / (c[0] + 2); }, // sin datos suficientes, todas valen parecido
  flojas() { const M = this.de(), t = M.reduce((s, c) => s + c[0], 0); if (t < 14) return null; const L = M.map((_, z) => [this.vale(z), z]).sort((a, b) => a[0] - b[0]), z = L[0][1]; return L[4][0] - L[0][0] < .07 ? null : [['pegado', '', 'afuera'][z % 3], ['abajo', '', 'arriba'][z / 3 | 0]].filter(Boolean).reverse().join(' y ') || 'por el medio'; },
};

/* ---------- Partido: estado guardable, se retoma en tu turno ---------- */
const P = {
  nuevo: h => ({ riv: h.riv, casa: h.casa, est: h.est, tarde: h.tarde, fase: h.fase, f: h.f, ...(h.inn && h.inn !== 9 ? { inn: h.inn } : {}), ...(h.des ? { des: 1 } : {}), ent: 1, alta: true, outs: 0, bases: [0, 0, 0, 0], idx: 0, yo: 0, el: 0, lin: [[0], []], hits: [0, 0], linea: vacio(), log: [], fin: false, intro: 0 }),
  mio: m => m.alta !== m.casa,
  turno(m) { // avanza hasta que te toque batear ('yo'), lanzar ('lanza'), fildear ('def') o termine ('fin')
    const IN = m.inn || 9;
    for (let s = 0; s < 900; s++) {
      if (m.outs >= 3) { m.outs = 0; m.bases = [0, 0, 0, 0]; if (m.alta) { m.alta = false; if (m.ent >= IN && (m.casa ? m.yo > m.el : m.el > m.yo)) return this.cerrar(m); m.lin[1][m.ent - 1] = 0; } else { if (m.ent >= IN && m.yo !== m.el) return this.cerrar(m); m.alta = true; m.ent++; m.lin[0][m.ent - 1] = 0; if (m.ent > IN) m.bases[2] = 'Corredor'; } }
      if (!m.alta && m.ent >= IN && (m.casa ? m.yo > m.el : m.el > m.yo)) return this.cerrar(m);
      const mio = this.mio(m); if (mio && m.idx === 2 && batea()) return 'yo'; if (!mio && m.lz?.act) { if (Lomita.toca(m)) return 'lanza'; if (m.lz.act) { Lomita.simula(m); continue; } } if (!mio && Defensa.toca(m)) return 'def'; const y0 = m.yo;
      const quien = mio ? apell()[(m.idx * 2 + G.eq * 3) % 20] : ''; if (mio) m.idx = (m.idx + 1) % 9;
      const a = (mio ? .02 - Dif.d().eq + May.ayuda(m) : m.f * .09 - .03 + (Defensa.i() > 0 ? .012 : 0) + Dif.d().eq - May.ayuda(m, 1)), x = Math.random(); let n = 0, t = '';
      if (x < .085) { this.boleto(m, quien || 'x'); t = 'base por bolas'; } else if (x < .24 + a) { n = 1; t = 'sencillo'; } else if (x < .285 + a) { n = 2; t = 'doble'; } else if (x < .29 + a) { n = 3; t = 'triple'; } else if (x < .315 + a) { n = 4; t = 'jonrón'; } else { m.outs++; t = ['ponchado', 'rodado y out', 'elevado y out'][rnd(3) | 0]; if (mio && t === 'ponchado') m.lanz = { k: (m.lanz?.k || 0) + 1 }; }
      if (n) { m.hits[m.alta ? 0 : 1]++; let c = 0; const nb = [0, 0, 0, 0]; for (let b = 3; b > 0; b--) if (m.bases[b]) { const d = b + n + (n === 1 && b === 2 && Math.random() < .55 ? 1 : 0); if (d > 3) c++; else nb[d] = m.bases[b]; } if (n > 3) c++; else nb[n] = quien || 'x'; m.bases = nb; this.anota(m, c); if (c) t += c > 1 ? `, ${c} carreras` : ', 1 carrera'; }
      if (mio && (batea() || m.yo > y0)) m.log.push(`${quien}: ${t}`); if (m.log.length > 4) m.log.shift();
    } return this.cerrar(m);
  },
  anota(m, c) { if (!c) return; if (this.mio(m)) m.yo += c; else m.el += c; Lomita.marca(m, c, this.mio(m)); const l = m.lin[m.alta ? 0 : 1]; l[m.ent - 1] = (l[m.ent - 1] || 0) + c; },
  boleto(m, q) { if (m.bases[1]) { if (m.bases[2]) { if (m.bases[3]) this.anota(m, 1); m.bases[3] = m.bases[2]; } m.bases[2] = m.bases[1]; } m.bases[1] = q; },
  cerrar(m) { m.fin = true; return 'fin'; },
  aplica(m, j, quien = G.yo.nombre) { const nb = m.bases.slice(); const mv = [...j.movs].sort((a, b) => b[0] - a[0]); for (const [d] of mv) if (d) nb[d] = 0; if (j.viva) { for (const d of j.fuera) if (d) nb[d] = 0; } else if (j.doble) nb[1] = 0; for (const [d, a] of mv) if (a < 4) nb[a] = d ? m.bases[d] : quien; m.bases = nb; m.outs += j.outs; if (j.viva || m.outs < 3 || j.tipo !== 'rodado') this.anota(m, j.carreras); }, // viva: la jugada en que tú mandaste a los corredores ya trae las cuentas hechas
};

/* ---------- Torneo: serie regular, Round Robin, Serie Final y Serie del Caribe ---------- */
let G = null;
const REG = 10, RRJ = 6, regs = (c = cat()) => c === 6 ? G?.cat === 6 ? G.nj || 10 : May.N : c === 5 && Ve.on() ? Ve.REG : CATS[c].reg; // juegos de la temporada regular en tu liga; nj: en las Grandes Ligas, los de la temporada larga
const CAL = (() => { const R = []; let r = [1, 2, 3, 4, 5]; for (let v = 0; v < 5; v++) { const o = [0, ...r]; R.push([0, 1, 2].map(i => (v + i) % 2 ? [o[i], o[5 - i]] : [o[5 - i], o[i]])); r = [r[4], ...r.slice(0, 4)]; } return R.concat(R.map(j => j.map(([a, b]) => [b, a]))); })();
const RR4 = [[[0, 3], [1, 2]], [[2, 0], [3, 1]], [[0, 1], [2, 3]], [[3, 0], [2, 1]], [[0, 2], [1, 3]], [[1, 0], [3, 2]]]; // [visita, casa]
const T = {
  nueva: (eq, nv, extra = {}) => ({ fase: 'reg', j: 0, sreg: null, sfin: null, sf: 0, tabla: cat() > 5 ? May.tabla() : Array.from({ length: cat() === 5 && eq > 5 ? EQ.length : 6 }, (_, i) => ({ g: 0, p: 0, f: i === eq ? 0 : clamp(rnd(-.55, .55) + (cat() === 5 ? nv * .07 : 0), -.6, .85) })), rr: null, serie: null, nj: cat() > 5 ? May.N : undefined, pos: undefined, ul: undefined, dt: undefined, stats: vacio(), ...extra }), // dt: el nivel más fácil que has usado en la temporada
  orden(t = G.tabla, ids) { return t.map((x, i) => ({ ...x, i: ids ? ids[i] : i })).filter(x => ids || cat() !== 5 || Ve.mismo(x.i)).sort((a, b) => b.g - a.g || (a.i === G.eq ? -1 : b.i === G.eq ? 1 : b.f - a.f)); },
  par() { if (G.fase === 'reg') return Ve.dia().find(p => p.includes(G.eq)); if (Ve.on()) return Ve.ronda().find(p => p.includes(G.eq)); return RR4[G.j].map(p => p.map(k => G.rr.eqs[k])).find(p => p.includes(G.eq)); },
  hoy() { // el juego que toca
    if (G.cm) return Clasico.hoy(); if (G.ae) return Estrellas.hoy(); if (May.va()) return May.hoy(); const f = G.fase; if (f === 'reg' || f === 'rr') { const [v, c] = this.par(), casa = c === G.eq, riv = casa ? v : c; return { fase: f, riv, casa, est: liga()[c].est, tarde: cat() < 2 || (cat() === 2 ? G.j % 2 === 0 : f === 'reg' && G.j % 5 === 4), inn: CT().inn, f: G.tabla[riv].f + (f === 'rr' ? .12 : 0), tit: f === 'reg' ? `Juego ${G.j + 1} de ${regs()}` : `Round Robin, juego ${G.j + 1} de ${Ve.on() ? Ve.RRJ : RRJ}` }; }
    if (f === 'comodin') return Ve.hoyCom();
    if (f === 'final' && cat() < 5) { const s = G.serie; return { fase: f, riv: s.riv, casa: s.casa, est: liga()[s.casa ? G.eq : s.riv].est, tarde: cat() < 3, inn: CT().inn, f: Math.max(.15, G.tabla[s.riv].f + .15), tit: `La final ${cat() ? 'de ' + CT().n.replace('La a', 'la a') : 'del barrio'}` }; }
    if (f === 'semi') { const s = G.serie, n = s.g + s.p, casa = n % 2 === 0 ? s.casa : !s.casa; return { fase: f, riv: s.riv, casa, est: liga()[casa ? G.eq : s.riv].est, tarde: false, f: Math.max(.2, G.tabla[s.riv].f + .15), tit: `Semifinal, juego ${n + 1}` }; }
    if (f === 'final') { const s = G.serie, n = s.g + s.p, casa = n % 2 === 0 ? s.casa : !s.casa; return { fase: f, riv: s.riv, casa, est: liga()[casa ? G.eq : s.riv].est, tarde: false, f: Math.max(.2, G.tabla[s.riv].f + .2), tit: `${cat() > 5 ? 'Serie Final de las Grandes Ligas' : 'Serie Final'}, juego ${n + 1}` }; }
    const s = G.serie; return { fase: 'caribe', riv: s.riv, casa: s.g % 2 === 0, est: Ve.sede(), tarde: false, f: .45 + s.g * .15, tit: s.g ? 'Final de la Serie del Caribe' : 'Semifinal de la Serie del Caribe' };
  },
  otros(pares, t, ids) { for (const [a, b] of pares) { const A = ids ? ids.indexOf(a) : a, B = ids ? ids.indexOf(b) : b; if (a === G.eq || b === G.eq) continue; const w = Math.random() < .5 + (G.tabla[a].f - G.tabla[b].f) * .35; t[w ? A : B].g++; t[w ? B : A].p++; } },
  // Anota el resultado y dice qué pasó en el torneo
  cierra(m, gano) {
    if (m.fase === 'cm') return Clasico.cierra(gano); if (m.fase === 'ae') return Estrellas.cierra(m, gano); if (May.va()) return May.cierra(m, gano);
    if (m.fase === 'reg') { G.tabla[G.eq][gano ? 'g' : 'p']++; G.tabla[m.riv][gano ? 'p' : 'g']++; this.otros(Ve.dia(), G.tabla); G.j++; if (G.j < regs()) return null; if (cat() >= 5) G.sreg = { ...G.stats }; const o = this.orden(), pos = o.findIndex(x => x.i === G.eq); /* los premios se deciden con esta foto */
      if (Ve.on()) return Ve.cierraReg(o, pos);
      if (cat() < 5) { if (pos > 1) return this.fin({ fuera: 'reg', pos: pos + 1 }); G.fase = 'final'; G.serie = { riv: o[pos ? 0 : 1].i, g: 0, p: 0, casa: pos === 0 }; return { paso: 'final', pos: pos + 1 }; }
      if (pos > 3) return this.fin({ fuera: 'reg', pos: pos + 1 }); if (cat() > 5) { G.fase = 'semi'; G.serie = { riv: o[3 - pos].i, sig: o[pos === 0 || pos === 3 ? (Math.random() < .6 ? 1 : 2) : (Math.random() < .6 ? 0 : 3)].i, g: 0, p: 0, casa: pos < 2 }; return { paso: 'semi', pos: pos + 1 }; } G.fase = 'rr'; G.j = 0; G.rr = { eqs: o.slice(0, 4).map(x => x.i), t: [0, 1, 2, 3].map(() => ({ g: 0, p: 0, f: 0 })) }; return { paso: 'rr', pos: pos + 1 }; }
    if (m.fase === 'comodin') return Ve.cierraCom(gano);
    if (m.fase === 'rr') { const { eqs, t } = G.rr, y = eqs.indexOf(G.eq), r = eqs.indexOf(m.riv); t[y][gano ? 'g' : 'p']++; t[r][gano ? 'p' : 'g']++; if (Ve.on()) { this.otros(Ve.ronda(), t, eqs); G.rr.r++; Ve.salta(); G.j++; if (G.rr.r < Ve.RR.length) return null; } else { this.otros(RR4[G.j].map(p => p.map(k => eqs[k])), t, eqs); G.j++; if (G.j < RRJ) return null; } const o = this.orden(t, eqs), pos = o.findIndex(x => x.i === G.eq); if (pos > 1) return this.fin({ fuera: 'rr', pos: pos + 1 }); G.fase = 'final'; G.sfin = { ...G.stats }; G.serie = { riv: o[pos ? 0 : 1].i, g: 0, p: 0, casa: pos === 0 }; return { paso: 'final' }; }
    if (m.fase === 'final' && cat() < 5) return this.fin(gano ? { campeon: true } : { fuera: 'final' });
    if (m.fase === 'semi') { const s = G.serie; s[gano ? 'g' : 'p']++; if (s.g < 2 && s.p < 2) return null; if (s.p > 1) return this.fin({ fuera: 'semi' }); G.fase = 'final'; G.sfin = { ...G.stats }; G.serie = { riv: s.sig, g: 0, p: 0, casa: Math.random() < .5 }; return { paso: 'final' }; }
    if (m.fase === 'final') { const s = G.serie; s[gano ? 'g' : 'p']++; if (s.g < 2 && s.p < 2) return null; if (s.p > 1) return this.fin({ fuera: 'final' }); if (cat() >= 5) G.sf = Premios.serie(); if (cat() > 5) { G.anillos = (G.anillos || 0) + 1; return this.fin({ campeon: true }); } G.titulos++; G.fase = 'caribe'; const r = Ve.rivales().sort(() => Math.random() - .5); G.serie = { riv: r[0], sig: r[1], g: 0, p: 0 }; return { paso: 'campeon' }; }
    const s = G.serie; if (!gano) return this.fin({ campeon: true, caribe: 'perdio' }); s.g++; if (s.g > 1) { G.caribes = (G.caribes || 0) + 1; return this.fin({ campeon: true, caribe: 'gano' }); } s.riv = s.sig; return { paso: 'caribe2' };
  },
  fin(r) { // cierra la temporada
    const k = cat(), s = G.stats, pr = s.vb ? s.h / s.vb : 0, ef = s.lo > (k < 5 ? 45 : May.va() ? 300 : 90) ? s.lc * 27 / s.lo : 99, vino = (G.cams || []).filter(c => k === 6 && c.t === G.temp).map(c => c.de); const P_ = k >= 5 ? Premios.temporada(k, r) : null; // en la pelota dominicana y en las Grandes Ligas los premios se compiten
    const D = DIF[Dif.temp()], q = D.pr, mvp = P_ ? !!P_.won.mvp : pr >= .38 + q.avg && s.hr >= Math.round(4 * q.m), oro = P_ ? !!P_.won.guante : (s.dj || 0) >= 16 && (s.de || 0) < 2 && (s.dg || 0) >= s.dj * (jardin() ? .36 : .24), cy = P_ ? !!P_.won.lanz : ef <= 2 + q.efe && s.lk * 3 >= s.lo * q.l; if (k === 6) G.nGL = Clasico.mayores() + 1; const sube = k === 5 && G.nv < 5 && (!['reg', 'comodin'].includes(r.fuera) || pr >= .3 + q.avg || ef <= 3 + q.efe); if (k > 5 && (r.campeon || pr >= .33 + q.avg || ef <= 2.6 + q.efe)) G.ngl = Math.min(4, (G.ngl || 0) + 1); const f = { ed: G.yo.edad, eq: G.eq, cat: k, temp: G.temp, s: { ...s }, mvp, campeon: !!r.campeon, caribe: r.caribe === 'gano', fuera: r.fuera, ...(D === DIF[1] ? {} : { d: Dif.temp() }), ...(oro ? { oro } : {}), ...(cy ? { cy } : {}), ...(P_ ? { pr: P_.pr } : {}), ...(vino.length ? { de: vino } : {}) }; if (cy) G.cy = (G.cy || 0) + 1; if (oro) { G.oros = (G.oros || 0) + 1; G.yo.pts += 6; } G.historial.push(f); if (mvp) G.mvp++; if (mvp || P_?.won.sf) Entrega.pide(mvp ? 'mvp' : 'sf', { sf: mvp && !!P_?.won.sf }); if (r.campeon) G.yo.pts += 6; if (r.caribe === 'gano') G.yo.pts += 6; const de = G.nv; if (sube) G.nv++; if (!(k === 5 && G.gl)) G.yo.edad++; G.temp++; Object.assign(G, this.nueva(G.eq, G.nv)); Banco.cierre(); return { ...r, cierre: f, sube, de };
  },
};
