// El Jugador Más Valioso como en las Grandes Ligas: la lista de nominados, que se pone al día cada semana de la temporada, y el premio que te entregan en persona en el terreno.
const Nominados = {}, Entrega = {};
{
  const FT = '"Saira Condensed","Arial Narrow",sans-serif';
  const p3 = v => v.toFixed(3).replace(/^0/, ''), lanzador = () => esP() && !batea(); // el que solo lanza se mide por el brazo
  const linea = l => lanzador() ? `${l.efe >= 99 ? '—' : l.efe.toFixed(2)} EFE · ${l.k} K · ${l.gan} G` : `${p3(l.avg)} · ${l.hr} HR · ${l.ci} CI`;
  const peso = l => lanzador() ? Premios.pesoL(l) : Premios.peso(l);
  const yoSoy = () => G.yo.nombre;

  /* ---------- Los nominados ---------- */
  const porSemana = () => regs() > 20 ? 6 : 1, semanas = () => Math.ceil(regs() / porSemana()); // en las temporadas cortas cada juego es una semana
  const semana = () => G.fase === 'reg' ? Math.floor(G.j / porSemana()) : semanas();
  const equipo_ = (c, i) => LIGAS[c][i];
  // Los candidatos de la liga: el primero es el mismo que te disputa el premio en la noche de los premios
  const candidatos = (c, t) => {
    const az = k => Premios.azar(700 + k, c, t), usados = new Set([G.yo.nombre.trim().split(/\s+/).pop().toLowerCase()]), L = [];
    const otros = LIGAS[c].map((e, j) => j).filter(j => j !== G.eq && (c !== 5 || cat() !== 5 || Ve.mismo(j))), primero = Premios.rival('mvp', c, t);
    L.push({ n: primero.n, ab: primero.e }); usados.add(primero.n.toLowerCase());
    const cogidos = new Set([primero.e]);
    for (let i = 1; i < 7; i++) {
      let j = Math.floor(az(i) * otros.length); for (let k = 0; k < otros.length && cogidos.has(equipo_(c, otros[j]).ab); k++) j = (j + 1) % otros.length;
      const e = equipo_(c, otros[j]), N = c === 6 ? May.nombres(e) : c > 5 ? APUS : e.ve ? APEVE : APELL; let n = Math.floor(az(20 + i) * N.length); for (let k = 0; k < N.length && usados.has(N[n].toLowerCase()); k++) n = (n + 1) % N.length;
      usados.add(N[n].toLowerCase()); cogidos.add(e.ab); if (cogidos.size >= otros.length) cogidos.clear(); L.push({ n: N[n], ab: e.ab });
    }
    return L;
  };
  // Con qué números termina cada uno
  const final_ = (c, t, i) => {
    const az = k => Premios.azar(1000 + i * 20 + k, c, t), q = DIF[Dif.temp()].pr;
    if (c < 5) { const hr = Math.round(4 * q.m); return { avg: .38 + q.avg - .004 - az(0) * .012 - i * .012, hr: Math.max(0, hr - 1 - Math.floor(i / 2)), ci: Math.max(2, 10 - i + Math.floor(az(2) * 3)), br: Math.floor(az(3) * 3), efe: 2, k: 10, gan: 2 }; }
    const L = Premios.linea(lanzador() ? 'lanz' : 'mvp', c, t, regs(c)); if (!i) return L; const lg = Premios.larga(c);
    return lanzador() ? { efe: L.efe + i * .14 + az(0) * .25, k: Math.round(L.k * (1 - i * .05 - az(1) * .04)), gan: Math.max(0, L.gan - Math.ceil(i / 2) + (az(2) > .6 ? 1 : 0)) }
      : { avg: L.avg - i * .008 - az(0) * .012, hr: Math.max(0, L.hr - Math.round(i * (lg ? 2.2 : .45) + az(1) * (lg ? 4 : .7))), ci: Math.max(1, Math.round(L.ci * (1 - i * .05 - az(2) * .05))), br: Math.round((L.br || 0) * (.4 + az(3))) };
  };
  // Cómo va al cierre de la semana w: lo que suma va creciendo y el promedio sube y baja, hasta llegar a su número final
  const alCierre = (L, i, w, c, t) => {
    const f = Math.min(1, w * porSemana() / regs(c)), az = k => Premios.azar(3000 + i * 97 + w * 7 + k, c, t) - .5, suma = (v, k, a) => Math.max(0, Math.round((v || 0) * f * (1 + az(k) * a * (1 - f))));
    if (lanzador()) return { efe: Math.max(0, L.efe + az(0) * 2.2 * (1 - f)), k: suma(L.k, 1, .6), gan: suma(L.gan, 2, .8) };
    return { avg: Math.max(.12, L.avg + az(0) * .06 * (1 - f)), hr: suma(L.hr, 1, 1.1), ci: suma(L.ci, 2, .8), br: suma(L.br, 3, .8) };
  };
  // Lo tuyo. En las menores el premio cuenta también la postemporada
  const mio = c => { if (c >= 5) { const m = Premios.mios(c); return { avg: m.avg, hr: m.hr, ci: m.ci, br: m.br, k: m.k, gan: m.gan, efe: m.efe, vb: m.s.vb || 0, lo: m.s.lo || 0 }; } const s = G.stats; return { avg: s.vb ? s.h / s.vb : 0, hr: s.hr || 0, ci: s.ci || 0, br: s.br || 0, k: s.lk || 0, gan: s.lg || 0, efe: s.lo ? s.lc * 27 / s.lo : 99, vb: s.vb || 0, lo: s.lo || 0 }; };
  // Además de pasar a los demás, te piden esto. Devuelve lo que te falta
  const falta = (me, w, c) => {
    const f = Math.min(1, w * porSemana() / regs(c)), q = DIF[Dif.temp()].pr;
    if (c < 5) { if (lanzador()) return 'En esta liga el MVP es para los bateadores. Lo tuyo es el Pitcher del Año.'; const av = .38 + q.avg, hr = Math.round(4 * q.m); return me.avg >= av && me.hr >= Math.floor(hr * f) ? '' : `Para ganarlo necesitas promedio de ${p3(av)} o más y ${hr} jonrones en la temporada.`; }
    if (lanzador()) return me.lo && me.lo >= Premios.outs(c) * f ? '' : `Para ganarlo necesitas ${Math.round(Premios.outs(c) / 3)} entradas en la temporada.`;
    const av = Premios.larga(c) ? .285 + q.avg * .45 : .3 + q.avg; return me.avg < av ? `Para ganarlo necesitas promedio de ${p3(av)} o más.` : me.vb >= Premios.turnos(c) * f ? '' : `Para ganarlo necesitas ${Premios.turnos(c)} turnos al bate en la temporada.`;
  };
  // La tabla de esa semana, contigo puesto donde vas
  const tabla = (me, w, c, t) => {
    const L = candidatos(c, t).map((x, i) => ({ ...x, l: alCierre(final_(c, t, i), i, w, c, t) })).sort((a, b) => peso(b.l) - peso(a.l));
    if (c < 5 && lanzador()) return L;
    const margen = c >= 5 && lanzador() ? (Premios.larga(c) ? 40 : 14) : 0; let p = L.findIndex(x => peso(me) >= peso(x.l) + margen); if (p < 0) p = L.length; if (p === 0 && (!w || falta(me, w, c))) p = 1;
    L.splice(p, 0, { n: yoSoy(), ab: (G.cm ? RD_CLASICO : miEq()).ab, l: me, yo: 1 }); return L;
  };
  const escudo = ab => LIGAS[cat()].find(e => e.ab === ab) || miEq();
  // La lista vigente. Solo cambia cuando se cierra una semana
  Nominados.lista = () => {
    if (!G || G.cm || !POS[G.yo.pos]) return null; const c = cat(), t = G.temp, w = semana(), k = `${c}/${t}/${lanzador() ? 'p' : 'b'}`, vivo = c < 5 && G.fase !== 'reg';
    let N = G.nomi; if (!N || N.k !== k || N.s !== w) { const antes = N && N.k === k ? N.r : null; N = G.nomi = { k, s: w, yo: mio(c), r: {}, a: antes }; tabla(N.yo, w, c, t).forEach((x, i) => { N.r[x.n] = i + 1; }); }
    const me = vivo ? mio(c) : N.yo, L = tabla(me, w, c, t).map((x, i) => ({ ...x, pos: i + 1, mov: !w || !N.a ? 0 : N.a[x.n] ? N.a[x.n] - (i + 1) : 0 }));
    const yo = L.find(x => x.yo), nota = falta(me, w, c) || (lanzador() && yo?.pos > 1 && w ? 'Como lanzador, para ganarlo tienes que sacarle ventaja clara al primero.' : '');
    return { L, sem: w, total: semanas(), finalistas: G.fase !== 'reg', nota, yo };
  };
  const titulo = x => x.finalistas ? 'Finalistas' : !x.sem ? 'Antes de empezar' : `Semana ${x.sem} de ${x.total}`;
  const flecha = m => m > 0 ? `<u class="sube">▲${m}</u>` : m < 0 ? `<u class="baja">▼${-m}</u>` : '<u></u>';
  const fila = (r, x) => `<li class="${r.yo ? 'mio' : ''}" style="${colEq(escudo(r.ab))}"><b>${r.pos}</b><i></i><span>${esc(r.n)} <small>${esc(r.ab)}</small></span><em>${x.sem ? linea(r.l) : ''}</em>${flecha(r.mov)}</li>`;
  const cortas = (x, n) => { const L = x.L.slice(0, n); if (x.yo && x.yo.pos > n) L[n - 1] = x.yo; return L; };
  // En la pestaña Jugar: los tres primeros y tú
  Nominados.tarjeta = () => {
    const x = Nominados.lista(); if (!x) return '';
    return `<button class="nom" id="nomv"><span class="nom-t"><strong>Nominados al MVP</strong><span>${titulo(x)}</span></span><ol>${cortas(x, 3).map(r => fila(r, x)).join('')}</ol><small>Ver la lista completa</small></button>`;
  };
  // En la pestaña Torneo: la lista entera
  Nominados.completa = () => {
    const x = Nominados.lista(); if (!x) return '';
    return `<h3>Nominados al MVP · ${titulo(x)}</h3><div class="nom"><ol>${cortas(x, x.finalistas ? 3 : 5).map(r => fila(r, x)).join('')}</ol></div><p class="nota">${x.finalistas ? 'La temporada regular se acabó: el ganador se anuncia cuando termine el torneo.' : `La lista se pone al día cada semana de la temporada${porSemana() > 1 ? ` (cada ${porSemana()} juegos)` : ' (cada juego es una semana)'}.`}${x.nota ? ` ${x.nota}` : ''}</p>`;
  };
  // Después de un juego que cierra la semana
  Nominados.aviso = (m, f) => {
    if (m.fase !== 'reg' || f?.cierre || G.fase !== 'reg' || !G.j || G.j % porSemana()) return ''; const x = Nominados.lista(); if (!x) return ''; const yo = x.yo, uno = x.L[0];
    const voy = !yo ? '' : yo.pos > 5 ? `Todavía no entras entre los cinco: vas ${yo.pos}.º. ` : `Vas <b>${yo.pos}.º</b>${yo.mov > 0 ? `, subiste ${yo.mov}` : yo.mov < 0 ? `, bajaste ${-yo.mov}` : ''}. `;
    return `<div class="aviso ${yo?.pos === 1 ? 'oro' : ''}"><h3>Semana ${x.sem}: nominados al MVP</h3><p>${voy}${uno.yo ? 'Por ahora el premio es tuyo.' : `Adelante va ${esc(uno.n)} (${esc(uno.ab)}): ${linea(uno.l)}.`}</p></div>`;
  };
  // Los finalistas, cuando se cierra la temporada: tú y los dos que más cerca quedaron
  Nominados.finalistas = () => { const c = cat(), t = G.temp; return candidatos(c, t).map((x, i) => ({ ...x, l: final_(c, t, i) })).sort((a, b) => peso(b.l) - peso(a.l)).slice(0, 2).map(x => [x.n, x.ab, linea(x.l)]); };

  /* ---------- Lo que se guarda para la entrega ---------- */
  const TIT = { mvp: 'Jugador Más Valioso', ae: 'MVP del Juego de las Estrellas', cm: 'MVP del Clásico Mundial', sf: 'MVP de la Serie Final' };
  // Lo llama el juego en el momento en que te ganas un MVP
  Entrega.pide = (k, x = {}) => {
    const c = cat(), d = { k, temp: x.temp || G.temp, c, eq: G.eq, ...(x.sf ? { sf: 1 } : {}), mio: x.mio || linea(mio(c)) };
    if (k === 'mvp') d.noms = Nominados.finalistas();
    G.entrega = d;
  };
  Entrega.toca = () => !!G?.entrega && !!TIT[G.entrega.k] && Baile.quiere() && Pel.listo;
  Entrega.ultima = () => G?.ulte || null;
  Entrega.sanea = (n, g) => {
    const N = (v, a, b) => Math.min(b, Math.max(a, Math.floor(Number(v) || 0))), T = v => String(v ?? '').slice(0, 40);
    for (const q of ['entrega', 'ulte']) { const d = n[q]; if (d && Object.hasOwn(TIT, d.k)) g[q] = { k: d.k, temp: N(d.temp, 1, 99), c: N(d.c, 0, 6), eq: N(d.eq, 0, 29), mio: T(d.mio), ...(d.sf ? { sf: 1 } : {}), ...(Array.isArray(d.noms) ? { noms: d.noms.slice(0, 3).map(r => [T(r?.[0]), T(r?.[1]), T(r?.[2])]) } : {}) }; }
  };

  /* ================= La entrega ================= */
  const E = () => Campeones.escena, M = (color, o) => new THREE.MeshStandardMaterial({ color, roughness: .6, metalness: 0, ...o });
  const malla = (g, m) => { const q = new THREE.Mesh(g, m); q.castShadow = true; q.receiveShadow = true; return q; };
  const torno = (L, n = 40) => new THREE.LatheGeometry(L.map(p => new THREE.Vector2(...p)), n);
  // El trofeo del MVP: una pelota de oro entre dos ramas de laurel, sobre una base de madera con tu nombre grabado
  const trofeo = d => {
    const g = new THREE.Group(), oro = M('#ffc14a', { metalness: 1, roughness: .2 }), oro2 = M('#b9801c', { metalness: 1, roughness: .34 }), mad = M('#3a1d10', { roughness: .28, metalness: .1 });
    const pl = lienzo(1024, 128, (x, w, h) => { x.fillStyle = '#c99a34'; x.fillRect(0, 0, w, h); x.fillStyle = '#f7dc8e'; x.fillRect(0, 7, w, h - 14); x.fillStyle = '#241804'; x.textAlign = 'center'; x.textBaseline = 'middle'; for (const k of [0, 1]) { const X = w * (.25 + k * .5); x.font = `900 40px ${FT}`; x.fillText(TIT[d.k].toUpperCase(), X, 40, w * .46); x.font = `italic 900 52px ${FT}`; x.fillText(`${yoSoy().toUpperCase()} · ${d.temp}`, X, 91, w * .46); } });
    g.add(malla(torno([[0, 0], [.118, 0], [.118, .016], [.108, .024], [.104, .102], [.112, .108], [.112, .120], [0, .122]]), mad));
    g.add(malla(new THREE.CylinderGeometry(.1075, .1095, .056, 40, 1, true).translate(0, .064, 0), M('#ffffff', { map: pl, roughness: .34, metalness: .45 })));
    g.add(malla(torno([[0, .122], [.082, .122], [.082, .134], [.052, .146], [.028, .175], [.022, .235], [.031, .285], [.058, .302], [.058, .312], [0, .314]]), oro));
    const R = .098, Y = .412; g.add(malla(new THREE.SphereGeometry(R, 40, 28).translate(0, Y, 0), oro));
    const cu = [], A = .44; for (let i = 0; i < 140; i++) { const t = i / 140 * 4 * Math.PI, lo = t / 2 + A * Math.sin(2 * t), la = (Math.PI / 2 - A) * Math.cos(t); cu.push(V(Math.cos(lo) * Math.cos(la) * (R + .001), Math.sin(la) * (R + .001), Math.sin(lo) * Math.cos(la) * (R + .001))); }
    g.add(malla(new THREE.TubeGeometry(new THREE.CatmullRomCurve3(cu, true), 220, .0026, 6, true).rotateX(.5).translate(0, Y, 0), oro2));
    const hoja = new THREE.SphereGeometry(1, 10, 8);
    for (const s of [-1, 1]) {
      const p = []; for (let i = 0; i <= 10; i++) { const a = -1.45 + i / 10 * 2.35; p.push(V(s * Math.cos(a) * (R + .034), Y + Math.sin(a) * (R + .034), 0)); }
      g.add(malla(new THREE.TubeGeometry(new THREE.CatmullRomCurve3(p), 40, .0034, 6), oro2));
      for (let i = 1; i <= 10; i++) { const a = -1.45 + i / 10.4 * 2.35; for (const k of [-1, 1]) { const h = malla(hoja, oro); h.scale.set(.0085, .021, .0035); h.position.set(s * Math.cos(a) * (R + .034 + k * .011), Y + Math.sin(a) * (R + .034 + k * .011), .004 * k); h.rotation.z = s > 0 ? a - k * .55 : -a + k * .55; g.add(h); } }
    }
    return g;
  };
  const ligaDe = d => d.k === 'cm' ? 'Clásico Mundial' : CATS[d.c].l;
  // La mesa del premio, con su paño del equipo
  const mesa = (e, d) => {
    const g = new THREE.Group(), pano = lienzo(512, 512, (x, w, h) => { x.fillStyle = e.c; x.fillRect(0, 0, w, h); x.fillStyle = '#ffffff14'; for (let i = 0; i < 24; i++) x.fillRect(i * 22, 0, 7, h); x.textAlign = 'center'; x.textBaseline = 'middle'; x.fillStyle = '#ffd75e'; x.font = `italic 900 190px ${FT}`; x.fillText('MVP', w / 2, h * .40); x.fillStyle = '#fff'; x.font = `800 46px ${FT}`; x.fillText((d.k === 'ae' ? 'Juego de las Estrellas' : ligaDe(d)).toUpperCase(), w / 2, h * .66, w - 40); x.fillText(`TEMPORADA ${d.temp}`, w / 2, h * .78, w - 40); });
    g.add(malla(new THREE.BoxGeometry(.46, .92, .46).translate(0, .46, 0), M('#ffffff', { map: pano, roughness: .8 })), malla(new THREE.BoxGeometry(.52, .045, .52).translate(0, .943, 0), M('#15171d', { roughness: .4, metalness: .3 }))); return g;
  };
  const pizarra = (e, d, fase, filas) => Est.pizarra((x, w, h) => {
    const q = x.createLinearGradient(0, 0, 0, h); q.addColorStop(0, '#04070f'); q.addColorStop(1, e.c); x.fillStyle = q; x.fillRect(0, 0, w, h); x.textAlign = 'center'; x.textBaseline = 'middle';
    if (fase === 'noms') { x.fillStyle = '#ffd75e'; x.font = `italic 900 82px ${FT}`; x.fillText('NOMINADOS AL MVP', w / 2, 76, w - 50); x.font = `900 66px ${FT}`; filas.forEach(([n, ab], i) => { x.fillStyle = '#ffffff1a'; x.fillRect(90, 160 + i * 112, w - 180, 92); x.fillStyle = '#fff'; x.fillText(`${n.toUpperCase()}  ·  ${ab}`, w / 2, 210 + i * 112, w - 240); }); return; }
    x.fillStyle = '#ffd75e'; x.font = `italic 900 250px ${FT}`; x.fillText('¡MVP!', w / 2, 158); x.fillStyle = '#fff'; x.font = `italic 900 112px ${FT}`; x.fillText(yoSoy().toUpperCase(), w / 2, 340, w - 60); x.fillStyle = '#ffd75e'; x.font = `800 56px ${FT}`; x.fillText(`${TIT[d.k].toUpperCase()} · TEMPORADA ${d.temp}`, w / 2, 446, w - 60);
  });
  let puesta = false;
  const posturas = () => {
    if (puesta) return; puesta = true; const G_ = Gesto.L;
    const ABAJO = { mL: [.27, .93, .12], fL: [0, -1, .15], nL: [-1, 0, 0], cL: [.6, -.3, -1], mR: [-.27, .93, .12], fR: [0, -1, .15], nR: [1, 0, 0], cR: [-.6, -.3, -1], esp: 2, mX: 0, cab_: 0, pel: [0, 0, 0], pL: [.15, .106, .05], pR: [-.15, .106, -.05] };
    const DOS = (y, z, s = .118) => ({ mL: [s, y, z], mR: [-s, y, z], fL: [-.1, .35, .95], nL: [-1, 0, .05], cL: [1, -.75, -.1], fR: [.1, .35, .95], nR: [1, 0, .05], cR: [-1, -.75, -.1] });
    // la mano derecha al frente para saludar, dándole arriba y abajo
    const MANO = { mR: [-.06, 1.08, .44], fR: [.12, 0, 1], nR: [1, 0, 0], cR: [-1, -.7, -.2] };
    G_.mvp_saluda = () => [[[0, ABAJO], [.34, { ...MANO, esp: 7, mX: 3 }], [.54, { mR: [-.06, 1.01, .45] }], [.74, { mR: [-.06, 1.12, .44] }], [.94, { mR: [-.06, 1.01, .45] }], [1.14, { mR: [-.06, 1.11, .44] }], [1.5, { mR: [-.06, 1.07, .44], mX: -3 }], [1.95, { mR: [-.27, .93, .12], fR: [0, -1, .15], mX: 0, esp: 2 }]], .34];
    // recoge el premio de la mesa
    G_.mvp_toma = () => [[[0, ABAJO], [.45, { ...DOS(1.03, .40), esp: 14, mX: 22, pel: [0, -.03, .01] }], [.8, { ...DOS(1.04, .40), esp: 14 }], [1.3, { ...DOS(1.14, .34), esp: 3, mX: 4, pel: [0, 0, 0] }]], .6];
    // lo extiende con las dos manos
    G_.mvp_da = () => [[[0, { ...ABAJO, ...DOS(1.14, .34) }], [.55, { ...DOS(1.13, .45), esp: 7, mX: 4 }], [1.6, { ...DOS(1.13, .45), mX: -2 }]], .55];
    // para la foto: el brazo por detrás de tu espalda
    G_.mvp_foto = () => [[[0, ABAJO], [.5, { mL: [.50, 1.38, -.10], fL: [.80, -.12, .50], nL: [.05, -1, .05], cL: [.2, -.5, -1], mX: -2 }], [1.6, { mX: 2 }]], .5];
    // estira las manos para recibirlo
    G_.mvp_recibe = () => [[[0, ABAJO], [.55, { ...DOS(1.12, .45), esp: 7, mX: 8, cab_: 3 }], [1.6, { ...DOS(1.12, .45), mX: 4 }]], .55];
  };
  const equipoDe = d => d.k === 'cm' ? RD_CLASICO : d.k === 'ae' ? Estrellas.lado(0) : miEq();
  const alEstadio = (d, e) => { const l = ['Antes del juego', 'Día del MVP']; if (d.k === 'cm') return irEstadio('grande', false, '#1f4fc4', '#d3152b', .5, l, '#f1f0ea', '#d3152b', PARQUE_CLASICO); return e.est !== 'quisqueya' && !EQ.includes(e) ? irEstadio(e.est, false, e.c, '#e9e6dc', .12, l, undefined, undefined, e) : irEstadio(e.est, false, e.c, e.est === 'quisqueya' ? EQ[e.id === 'licey' ? 1 : 0].c : '#e9e6dc', .12, l); };

  // Desde el menú: se va al estadio, te lo entregan y se vuelve
  Entrega.desdeMenu = async (d = G.entrega, repite = false) => {
    const ses = ++sesion; UI.vista = 'juego'; UI.panel(''); UI.tema(); Son.abrir(); const e = equipoDe(d); quitar(amigos); await alEstadio(d, e); if (ses !== sesion) return; Son.ambiente('juego', e);
    if (!await Entrega.va(d, e, repite)) return; modo = 'menu'; const me = G.cm ? RD_CLASICO : miEq(); Son.ambiente('menu', me); hacerYo(G.yo, me, true); ponMenu(); camMenu(false); await estadioCasa(); if (ses !== sesion) return; UI.casa();
  };
  // En el terreno que ya está puesto. Devuelve false si la persona se fue a otra cosa
  Entrega.va = async (d, e = equipoDe(d), repite = false) => {
    const ses = sesion; if (!Pel.listo) return true; posturas(); Gesto.arma('foto', 'foto2', 'telecam', 'abrazados', 'alza', 'arriba', 'besa', 'posa', 'gorra_', 'choca', 'mvp_saluda', 'mvp_toma', 'mvp_da', 'mvp_recibe', 'mvp_foto'); const X = E(), Bu = Campeones.Bulla, Fl = Campeones.Flash;
    limpiarCampo(); recogerBate(); limpiaBolas(); modo = 'final'; UI.vista = 'juego'; UI.panel(''); $('#hud').hidden = true; UI.pitch(''); UI.nota(''); Fx.zona.visible = false; Cam.vista = 0; Cam.vx = 0; Tele.limpia(); paso = () => {};
    const S = X.abre({ ses, op: d }); Fl.arma(); await Tele.cortina(e); if (ses !== sesion) return false;
    const v = () => Mo.w / Mo.h < 1, viva = () => X.va() === S && !S.salta && S.ses === sesion;
    const chico = d.c < 2 && d.k !== 'cm', nombre = yoSoy(), liga = ligaDe(d), sub = d.sf ? 'MVP de la temporada y de la Serie Final' : TIT[d.k];
    try {
      if (yo) yo.quitar(); yo = heroe(G.yo, e, true); Mo.S.add(yo.g); yo.casco(false); yo.lleva = false; yo.prote?.(false); if (yo.piezas.guante) yo.piezas.guante.visible = false; yo.vel = 1; yo.mira = null; yo.puno = [.4, .4];
      // los compañeros: tres haciendo calle y los demás atrás
      const calle = [], atras = [], NA = Mo.nivel > 2 ? 5 : 8;
      for (let i = 0; i < 3; i++) calle.push(Momento.gente(e, true, i, { fino: 1 }));
      for (let i = 0; i < NA; i++) atras.push(Momento.gente(e, true, i + 3));
      calle.forEach((m, i) => { const x = [4.9, 3.6, 2.3][i], s = i % 2 ? -1 : 1, z = [-4.55, -6.05, -6.35][i] + (s > 0 ? .25 : -.2); X.pon(m, x, z, 0); mirarA(m, x + .5, s > 0 ? -6.2 : -4.6); X.hace(m, 'aplaude', i * .23); });
      atras.forEach((m, i) => { const k = i - (NA - 1) / 2, x = k * .98 + (k > 0 ? .25 : -.25), z = -9.4 - (i % 2) * .55; X.pon(m, x, z, -x * .07); X.hace(m, i % 3 === 1 ? 'palmea' : 'aplaude', i * .19); });
      // el que lo entrega, de traje
      const J = Pel.crear({ camisa: '#121826', pantalon: '#121826', ribete: '#121826', manga: '#121826', mangas: 1, franja: 0, letra: '#fff', borde: '#0000', gorra: '#222', visera: '#222', casco: '#222', tipo: 'npc', sinGuante: 1, cara: 7, barba: 0, chico: 1, zap: 0, texto: X.traje() }); J.casco(null); Mo.S.add(J.g); amigos.push(J); X.pon(J, -.72, -7.02, .34); X.hace(J, 'parado'); J.puno = [.3, .3];
      const fotos = [[0, 'foto2', -2.15, -4.9], [1, 'foto2', 2.0, -4.15], [3, 'tele', -2.9, -5.7]].slice(0, chico ? 2 : 3).map(([i, q, x, z]) => { const m = X.reportero(i, q); X.pon(m, x, z, Math.atan2(-x, -7 - z)); m.anim(q === 'tele' ? 'telecam' : q, { ciclo: true, t: i * .4, mezcla: 0 }); return m; });
      // el premio, esperando en su mesa
      const MX = -1.02, MZ = -7.5, me_ = mesa(e, d); me_.position.set(MX, 0, MZ); Mo.S.add(me_); S.cosas.push(me_);
      const T = trofeo(d); T.position.set(MX, .966, MZ); Mo.S.add(T); S.cosas.push(T);
      $('#camp').hidden = false; $('#campb').hidden = true; $('#campf').hidden = true; $('#campn').hidden = true; $('#campm').hidden = true; $('#camps').innerHTML = `Saltar${Control.usa ? ` ${Control.k(9)}` : ''}`; $('#camps').onclick = () => { Son.clic(); S.salta = true; };
      const foco = () => { Est.foco(V(0, .5, -6.8), 5.6); };
      Est.animo = 1.6; S.dispara = .7; S.grada = chico ? 0 : 3;

      /* 1. Los nominados, y el ganador */
      const filas = d.noms?.length ? [[nombre, e.ab, d.mio, 1], ...d.noms.map(r => [r[0], r[1], r[2], 0])].sort((a, b) => a[0].localeCompare(b[0])) : null;
      if (filas) {
        pizarra(e, d, 'noms', filas); const C = $('#campn'); C.innerHTML = `<h3>Nominados al Jugador Más Valioso</h3><p>${esc(liga)} · temporada ${d.temp}</p><ol>${filas.map(([n, ab, l, g]) => `<li class="${g ? 'g' : ''}"><span>${esc(n)} <small>${esc(ab)}</small></span><em>${esc(l)}</em></li>`).join('')}</ol><strong></strong>`; C.className = ''; C.hidden = false;
        const li = [...C.querySelectorAll('li')], dice = C.querySelector('strong'); let pas = 0, redoble = 0;
        yo.g.visible = false;
        await X.plano(6.4, (t, u, dt) => {
          Cam.vx = v() ? 0 : -.19; foco(); li.forEach((o, i) => o.classList.toggle('ya', t > .25 + i * .55));
          if (!pas && t > 2.5) { pas = 1; dice.textContent = 'Y el MVP es…'; }
          if (pas === 1 && t < 4.1 && reloj > redoble) { redoble = reloj + .06; Bu.sopla(1700, 1300, .9, .08 + (t - 2.5) * .07, .055, .002); }
          if (pas === 1 && t > 4.15) { pas = 2; C.className = 'gano'; dice.textContent = `¡${nombre}!`; pizarra(e, d, 'gana'); Bu.canon(); Son.grito(1); Est.animo = 4; Fx.fuegos(chico ? 5 : 9, [[e.c, '#fff'], ['#ffd23f', '#fff6e0']]); S.dispara = 2.4; Fl.k = 1; }
          X.cam(V(v() ? 0 : -.4, 2.25, v() ? 4.2 : 2.2), V(v() ? 0 : .2, 2.05, v() ? 3.2 : 1.3), V(0, v() ? 1.5 : 2.0, -14), V(0, v() ? 1.4 : 1.9, -14), v() ? 45 : 32, smooth(u), .010, [9.5, 6, .5]);
        }, { min: 4.4 });
        C.hidden = true; Cam.vx = 0; yo.g.visible = true; if (!viva()) return cierra_(S, ses, e, d, repite);
      } else { Son.grito(.9); Est.animo = 3; }
      pizarra(e, d, 'gana'); S.dispara = .45; // pocos flashes: los fotógrafos están pegados a la cámara

      /* 2. Sales a recogerlo, chocando manos */
      const desde = V(6.4, 0, -5.1), hasta = V(.72, 0, -6.4); let dio = new Set();
      X.pon(yo, desde.x, desde.z, -Math.PI / 2); X.hace(yo, 'trote'); yo.puno = [.2, .2]; Son.parlante(+G.yo.num || 0); Son.grito(.8); Tele.rotulo(e, G.yo.num, nombre, d.k === 'mvp' ? `${sub} · ${liga}` : sub);
      const dir = hasta.clone().sub(desde), largo = dir.length(); dir.normalize();
      await X.plano(2.9, (t, u, dt) => {
        foco(); const s = Math.min(largo, t * 2.35), p = yo.g.position; p.copy(desde).addScaledVector(dir, s);
        if (s < largo) { marcha(yo, 2.35); girar(yo, Math.atan2(dir.x, dir.z), dt); } else { if (yo.act !== 'parado') yo.anim('parado', { ciclo: true, mezcla: .25 }); girar(yo, .05, dt, 7); }
        calle.forEach((m, i) => { if (!dio.has(i) && Math.abs(m.g.position.x - p.x) < .75 && s > 0) { dio.add(i); m.puno = [.05, .05]; Gesto.encima(m, 'choca', { max: .9 }); if (i !== 1) Gesto.encima(yo, 'choca', { max: .8 }); Son.toca('mascota', .3, { vel: 1.7 }); } });
        const cx = clamp(p.x, .7, 5); X.cam(V(cx - (v() ? 1.6 : 2.2), 1.62, -1.7), V(cx - (v() ? 1.0 : 1.3), 1.55, -2.0), V(cx - .2, 1.18, -6.1), V(cx - .2, 1.18, -6.1), v() ? 36 : 30, smooth(u), .016, [0, 1.4, .8]);
      }); if (!viva()) return cierra_(S, ses, e, d, repite); Tele.rotulo();

      /* 3. La gorra para la gente */
      fotos.forEach((m, i) => X.pon(m, [-2.7, 2.75, -3.2][i], [-4.9, -4.8, -6.0][i], [.7, -.7, .9][i])); X.pon(yo, hasta.x, hasta.z, .06); const D = Gesto.hace(yo, 'gorra_', { mezcla: .2 }), go = yo.gorraSuelta?.(Mo.S); if (go) S.cosas.push(go); yo.gestoFijo = [.1, .7]; Son.grito(1); Est.animo = 3.5; S.grada = chico ? 0 : 7;
      await X.plano(D + .1, (t, u) => {
        foco(); if (go) { const en = yo.act === 'gorra_' && yo.t > .52 && yo.t < 2.06; go.visible = en; if (yo.piezas.gorra) yo.piezas.gorra.visible = !en; if (en) { yo.mano('R', go.position); go.position.y += .05; go.rotation.set(-.5, yo.g.rotation.y + .3, .5); } }
        if (yo.act === 'gorra_' && yo.t > D - .06) yo.anim('parado', { ciclo: true, mezcla: .3 });
        X.cam(V(hasta.x + (v() ? .35 : .9), 1.5, -2.5), V(hasta.x + (v() ? .2 : .55), 1.56, -2.9), V(hasta.x - .1, 1.4, hasta.z), V(hasta.x - .1, 1.46, hasta.z), v() ? 33 : 26, smooth(u), .008, [0, .9, 1]);
      }); go?.removeFromParent(); if (yo.piezas.gorra) yo.piezas.gorra.visible = true; yo.gestoFijo = [.05, .8]; if (!viva()) return cierra_(S, ses, e, d, repite);

      /* 4. Te dan la mano */
      const zE = -6.75; X.pon(J, -.28, zE, Math.PI / 2 - .22); X.pon(yo, .68, zE, -Math.PI / 2 + .22); Gesto.hace(J, 'mvp_saluda', { mezcla: .18 }); Gesto.hace(yo, 'mvp_saluda', { mezcla: .18 }); J.puno = [.3, .55]; yo.puno = [.3, .55]; S.dispara = 2.2; S.grada = chico ? 0 : 5;
      Tele.rotulo(e, '★', d.c < 1 ? 'El presidente de la liga' : 'El comisionado', `Le entrega el premio a ${nombre}`);
      const a_ = V(), b_ = V(), junta = k => { J.mano('R', a_); yo.mano('R', b_); yo.g.position.x += (a_.x - b_.x) * k; yo.g.position.z += (a_.z - b_.z) * k; };
      await X.plano(2.0, (t, u, dt) => {
        foco(); if (t > .15) junta(Math.min(1, dt * 9));
        X.cam(V(.2, 1.42, v() ? -2.3 : -3.5), V(.2, 1.38, v() ? -2.7 : -3.8), V(.2, 1.16, zE), V(.2, 1.16, zE), v() ? 34 : 29, smooth(u), .007, [0, .9, 1]);
      }); Tele.rotulo(); if (!viva()) return cierra_(S, ses, e, d, repite);

      /* 5. Y te lo entregan en las manos */
      X.pon(J, -.72, -7.02, Math.atan2(MX + .72, MZ + 7.02)); Gesto.hace(J, 'mvp_toma', { mezcla: .12 }); J.puno = [.6, .6]; X.pon(yo, .62, zE, -Math.PI / 2 + .42); X.hace(yo, 'parado', 0, .2); yo.puno = [.4, .4];
      const m1 = V(), m2 = V(), l = V(), r = V(), enManos = (m, o) => { m.mano('L', l); m.mano('R', r); o.copy(l).add(r).multiplyScalar(.5); o.y -= .046; return o; };
      const base = V(MX, .966, MZ); let f = 0, sono = false;
      await X.plano(4.2, (t, u, dt) => {
        foco();
        if (f === 0 && t > 1.45) { f = 1; J.g.position.set(-.3, 0, zE); J.g.rotation.y = Math.PI / 2 - .42; Gesto.hace(J, 'mvp_da', { mezcla: .45 }); Gesto.hace(yo, 'mvp_recibe', { mezcla: .25 }); yo.puno = [.6, .6]; }
        // de la mesa a sus manos, y de sus manos a las tuyas
        const toma = smooth(clamp((t - .55) / .45)), pasa = smooth(clamp((t - 2.6) / .6));
        enManos(J, m1); enManos(yo, m2); T.position.lerpVectors(base, m1, toma); if (pasa > 0) T.position.lerp(m2, pasa); T.rotation.y = .1 * Math.sin(t);
        if (!sono && pasa > .5) { sono = true; Son.grito(1); Son.toca('aplauso', .7, { bus: 'gente' }); Est.animo = 4; S.dispara = 3.6; if (d.k === 'ae') Son.habla(['ae_mvp'], { dura: 5 }); }
        const k = smooth(clamp((t - 1.4) / 1.4));
        X.cam(V(lerp(-.15, .1, k), lerp(1.55, 1.42, k), v() ? lerp(-2.4, -2.5, k) : lerp(-3.4, -3.75, k)), V(lerp(-.15, .1, k), lerp(1.55, 1.42, k), v() ? lerp(-2.4, -2.7, k) : lerp(-3.4, -3.95, k)), V(lerp(-.45, .16, k), 1.16, lerp(-7.1, zE, k)), V(lerp(-.45, .16, k), 1.16, lerp(-7.1, zE, k)), v() ? 36 : 29, smooth(u), .006, [0, .9, 1]);
      }); if (!viva()) return cierra_(S, ses, e, d, repite);

      /* 6. Arriba con él */
      const copa = (m, o) => X.conCopa(m, o); J.gesto?.(null); X.pon(J, -1.25, -7.15, .45); X.hace(J, 'aplaude', 0, 0); J.puno = [.15, .15];
      X.pon(yo, .1, -6.35, 0); yo.puno = [.4, .4]; yo.anim('alza', { t: .6, mezcla: 0, igual: true }); X.sigue(yo, T, copa); yo.gestoFijo = [.6, .85];
      let boom = false, palma = 0, n = 0; const coro = $('#campm'); fotos.forEach((m, i) => X.pon(m, [-3.1, 2.9, -3.4][i], [-5.6, -5.3, -6.6][i], [.75, -.75, 1][i])); S.dispara = 3; S.grada = chico ? 0 : 10;
      await X.plano(4.6, (t, u, dt) => {
        foco(); Est.animo = 4;
        if (!boom && yo.t > 1.5) { boom = true; Bu.canon(); Son.grito(1); Fx.papelitos(true, V(0, 0, -6.4), e.c, '#ffd23f'); Fx.fuegos(chico ? 6 : 12, [[e.c, '#fff'], ['#ffd23f', '#fff6e0'], ['#ffffff', '#ffd23f']]); Control.vibra?.(1, .8, 420); [...atras, ...calle].forEach((m, i) => m.anim(['brinca', 'celebra', 'aplaude', 'brinca2', 'festeja'][i % 5], { ciclo: true, t: i * .11, mezcla: .25 })); coro.textContent = '¡M-V-P!'; coro.hidden = false; }
        if (yo.act === 'alza' && yo.t > Pel.dur('alza') - .08) yo.anim('arriba', { ciclo: true, mezcla: .3 });
        // las palmas de la grada: "¡M-V-P!"
        if (boom && reloj > palma) { palma = reloj + (n % 4 === 3 ? .5 : .27); if (n % 4 !== 3) { coro.className = ''; void coro.offsetWidth; coro.className = 've'; Bu.sopla(1500, 900, .7, .34, .09, .002, 0, 'gente'); Bu.sopla(2600, 1800, 1.2, .18, .06, .002, .012, 'gente'); } n++; }
        X.cam(V(v() ? -.4 : -1.0, 1.0, v() ? -2.4 : -3.2), V(v() ? .35 : .8, 1.15, v() ? -2.5 : -3.35), V(.1, v() ? 1.85 : 1.8, -6.35), V(.1, v() ? 1.92 : 1.9, -6.35), v() ? 44 : 40, smooth(u), .016, [0, 1.6, .55]);
      }); coro.hidden = true; if (!viva()) return cierra_(S, ses, e, d, repite);

      /* 7. La foto */
      X.pon(yo, .16, -6.25, -.08); X.hace(yo, 'posa', 0, 0); yo.puno = [.35, .35]; yo.gestoFijo = [.25, 1]; X.pon(J, -.34, -6.42, .1); Gesto.hace(J, 'mvp_foto', { mezcla: 0 }); J.puno = [.2, .2]; atras.forEach((m, i) => { m.gestoFijo = [.25, 1]; X.hace(m, ['aplaude', 'celebra', 'abrazados', 'abrazados', 'festeja'][i % 5], i * .2); }); S.dispara = 4; S.grada = chico ? 0 : 8; Fx.papelitos(true, V(0, 0, -6.4), e.c, '#ffd23f');
      fotos.forEach((m, i) => { X.pon(m, [-2.05, 2.15, -2.9][i], [-4.7, -4.45, -5.9][i], [.6, -.65, .8][i]); m.anim(i === 2 ? 'telecam' : 'foto2', { ciclo: true, t: i * .5, mezcla: 0 }); });
      let foto = false; const B = $('#campb'), fin = { ya: null };
      await X.plano(9, (t, u, dt, acaba) => {
        foco(); Est.animo = 4;
        if (!foto && t > 1.4) {
          foto = true; Bu.foto(1.6); Bu.foto(1.2); const F = $('#campf'); F.className = 'mvp'; F.innerHTML = `<i></i><div style="${colEq(e)}"><small>${esc(liga)} · temporada ${d.temp}</small><h2>¡MVP!</h2><p>${esc(nombre)} <b>${esc(d.mio)}</b></p></div>`; F.hidden = false;
          fin.ya = () => acaba(true); B.className = 'mvp'; B.textContent = `Seguir${Control.usa ? ` ${Control.k(0)}` : ''}`; B.hidden = false; B.onclick = () => { Son.clic(); fin.ya?.(); };
        }
        X.cam(V(0, 1.42, v() ? -1.1 : -2.3), V(0, 1.40, v() ? -1.5 : -2.65), V(-.14, v() ? 1.06 : 1.02, -6.35), V(-.14, v() ? 1.08 : 1.04, -6.35), v() ? 33 : 30, smooth(clamp(t / 5)), foto ? .002 : .008, [4.2, 4, .4]);
      }, { min: 2.2, toca: t => { if (t > 2.4) fin.ya?.(); } });
    } catch (x) { console.warn('entrega', x); }
    return cierra_(S, ses, e, d, repite);
  };
  // Se recoge todo. Si la persona se fue a otra pantalla a mitad, el premio queda pendiente
  const cierra_ = async (S, ses, e, d, repite) => {
    const X = E(), sigue = sesion === ses; $('#campn').hidden = true; $('#campm').hidden = true; $('#campb').className = ''; $('#campf').className = ''; if (sigue && S.salta) { Son.silencio(); await Tele.cortina(e); }
    if (yo) { yo.gestoFijo = null; yo.mira = null; if (yo.piezas.gorra) yo.piezas.gorra.visible = true; }
    if (X.va() === S) Campeones.bota(); Cam.vista = 0; Cam.vx = 0; $('#canto').className = '';
    if (sigue) { quitar(amigos); Fx.limpia?.(); if (!repite) { G.ulte = d; delete G.entrega; guardar(); } }
    return sigue;
  };
}
