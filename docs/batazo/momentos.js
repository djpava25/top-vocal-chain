// Momentos: lo que pasa entre una jugada y otra, y la vida del pelotero. El ritual en la caja, la rabia del ponche, la base por bolas, el pelotazo, la fila de saludos,
// la entrevista con el cubo de hielo, los autógrafos y la salida al terreno. Todo se salta con un toque.
const RITOS = [['A veces distinto', ''], ['Las guantillas', 'rit_guantes'], ['Tocar el plato', 'rit_plato'], ['El casco', 'rit_casco'], ['La mano al cielo', 'rit_cielo'], ['El bate al frente', 'rit_frente'], ['Ninguno', '']];
const Momento = {
  C: [], // lo que quedó suelto en el terreno
  limpia() { for (const q of this.C) q.o.removeFromParent(); this.C.length = 0; },
  cae(dt) { for (const q of this.C) { if (q.quieto) continue; q.v.y -= 9.8 * dt; q.o.position.addScaledVector(q.v, dt); q.o.rotation.x += q.w[0] * dt; q.o.rotation.z += q.w[1] * dt; if (q.o.position.y < q.y) { q.o.position.y = q.y; if (q.v.y < -1.2) { q.v.y *= -.28; q.v.x *= .5; q.v.z *= .5; q.w = [q.w[0] * .4, q.w[1] * .4]; } else q.quieto = true; } } },
  rito(y) { const r = y?.rit | 0; return r ? RITOS[r]?.[1] || '' : Math.random() < .5 ? RITOS[1 + (rnd(5) | 0)][1] : ''; },
};
{
  const alto = () => Mo.w / Mo.h < 1, toma = (...a) => Tele.toma(...a), pone = (...a) => Tele.pone(...a), hud = v => $('#hud').classList.toggle('baila', !v);
  const seacabo = ses => { Tele.nitido(); hud(true); return ses === sesion; };
  // un compañero o un rival, sin guante, para las escenas
  const gente = (e, local, i, x = {}) => { const m = Pel.crear(conTexto({ ...uniforme(e, local, i), tipo: 'npc', sinGuante: 1, cara: [1, 7, 5, 3, 9, 2, 10, 8, 4, 0, 6][i % 11], barba: [0, 1, 2, 0, 3, 0, 1][i % 7], medias: i % 3 === 1 ? 1 : 0, num: String([10, 23, 44, 28, 5, 17, 31, 13, 2, 38, 21][i % 11]), apellido: apell(e)[(i * 5 + 2) % 20], chico: 1, ...x })); m.puno = [.2, .2]; Mo.S.add(m.g); amigos.push(m); return m; };
  const camina = (m, v, clip = 'camina') => m.anim(clip, { ciclo: true, vel: v / (Pel.vel(clip) || 1.3), mezcla: .25 });
  Momento.gente = gente; Momento.camina = camina;

  /* ---------- En la caja de bateo ---------- */
  Momento.ritual = async (ses, y = G.yo) => {
    const n = Momento.rito(y); if (!n || Ajustes.tele === false || !yo?.bate) return; const k = lado(), v = alto(); hud(false); Fx.zona.visible = false; Cam.vista = 0; Cam.vx = 0; yo.mira = null; yo.puno = n === 'rit_guantes' ? [.25, .35] : [.3, 1]; const D = Gesto.hace(yo, n, { mezcla: 0 }), plato = n === 'rit_plato'; verReceptor(true); let g = 0;
    await toma(D - .22, ses, (t, u) => { pone(V(2.0 * k, 1.05, -3.3), V(1.6 * k, 1.12, -2.9), V(-.70 * k, plato ? .92 : 1.10, .5), V(-.74 * k, 1.16, .5), v ? 33 : 26, u); Est.foco(V(-.8 * k, .9, .5), 2.6); if (plato && (g === 0 && t > .62 || g === 1 && t > .95)) { g++; Son.toca('flojo', .22, { vel: 1.7 }); } });
    if (!seacabo(ses)) return; yo.puno = [1, 1]; yo.mira = V(0, 1.7, -18); yo.anim(Pel.guardia(yo), { ciclo: true, mezcla: .38 }); verReceptor(false); camTurno(true); Fx.zona.visible = true;
  };
  // en línea no se espera a nadie: hace su ritual mientras el otro escoge el lanzamiento
  Momento.rapido = y => { const n = Momento.rito(y); if (!n || !yo?.bate) return; yo.puno = [.3, 1]; yo.mira = null; Gesto.hace(yo, n, { mezcla: .25 }); };
  // si estaba en su ritual y viene la bola, se cuadra
  Momento.cuadra = () => { if (!yo) return; if (/^rit_/.test(yo.act)) { yo.puno = [1, 1]; yo.mira = V(0, 1.7, -18); yo.anim(Pel.guardia(yo), { ciclo: true, mezcla: .2 }); } };

  /* ---------- Ponchado ---------- */
  Momento.ponchado = async ses => {
    const k = lado(), v = alto(), n = Math.random() < .5 ? 'rabia' : 'suspira', ev = .44; yo.mira = null; yo.lleva = true; yo.casco(true); yo.puno = [.35, 1]; yo.g.rotation.y = 2.35 * k; Gesto.hace(yo, n, { mezcla: 0 }); let dio = n !== 'rabia';
    await toma(n === 'rabia' ? 2.2 : 2.4, ses, (t, u) => { if (!dio && t > ev) { dio = true; Son.bote(1); Son.toca('flojo', .5, { vel: 1.2 }); yo.bb.updateWorldMatrix(true, false); Fx.polvo(_v2.set(0, .79, 0).applyMatrix4(yo.bb.matrixWorld).setY(.06), 12, .9); Cam.golpe = .03; } pone(V(.95 * k, 1.28, -3.3), V(.70 * k, 1.34, -2.9), V(-.95 * k, 1.16, .6), V(-.95 * k, 1.24, .6), v ? 33 : 29, u); Est.foco(V(-.95 * k, .9, .6), 2.6); });
  };

  /* ---------- Para primera sin batear: cuatro bolas o un pelotazo ---------- */
  const codera = m => { const g = m.piezas.prot; if (!g || !m.o.cod) return; m.prote(false); const o = new THREE.Mesh(Prot.suelta(), m.mat); o.castShadow = true; m.hueso('antL', o.position); o.rotation.set(.6, m.g.rotation.y, .4); Mo.S.add(o); const a = m.g.rotation.y; Momento.C.push({ o, v: V(Math.sin(a) * .7 + Math.cos(a) * .3, .6, Math.cos(a) * .7), w: [5, -4], y: .05 }); };
  Momento.embasa = async (ses, golpe) => {
    if (Ajustes.tele === false) return espera(golpe ? 900 : 1500); const k = lado(), v = alto(), O = yo.g.position.clone(); if (golpe) await espera(1250); else await espera(520); if (ses !== sesion) return; hud(false); Fx.zona.visible = false; Cam.vista = 0; Cam.vx = 0; verReceptor(true); rec?.anim('parado', { ciclo: true, mezcla: .4 }); amp?.anim('parado', { ciclo: true, mezcla: .4 });
    yo.mira = null; sueltaBate(V(-.9 * k, 1.3, 1.5), V(1.6, .4 * k, 1.1)); yo.puno = [.3, .3]; const cod = !!yo.o.cod, D = cod ? Gesto.hace(yo, 'descodera', { mezcla: .34 }) : (yo.anim('parado', { ciclo: true, mezcla: .3 }), .55), ev = cod ? Pel.ev('descodera.toca') : 9; let solto = false;
    await toma(D - .05, ses, (t, u, dt) => { if (!solto && t > ev) { solto = true; codera(yo); } const a = V(.60 * k, 0, -.80); pone(O.clone().addScaledVector(a, 3.7).setY(1.30), O.clone().addScaledVector(a, 3.3).setY(1.34), O.clone().setY(1.16), O.clone().setY(1.18), v ? 32 : 26, u); Est.foco(O, 2.6); }); if (ses !== sesion) return;
    let s = .0; yo.sale = { o: yo.g.position.clone().sub(ruta(0, 1, V())), k: 0 }; const d = V(.707, 0, -.707); await toma(1.9, ses, (t, u, dt) => { s = Math.min(.9, s + 3.4 / 27.4 * dt); correr(yo, s, 1, dt || .001, 3.4); const p = yo.g.position; Cam.corte(p.clone().addScaledVector(d, lerp(4.6, 3.9, u)).add(V(-.9, 1.30, -.9)), p.clone().setY(1.15), v ? 31 : 25); Tele.enfoca(4.5); Est.foco(p, 2.8); }); yo.sale = null; Tele.nitido();
  };

  /* ---------- Lo que hace en la base después del hit ---------- */
  Momento.base = (m, n, j) => { // n: a cuál llegó; 0, lo sacaron
    if (m.eb?.j !== j) { const L = !n ? ['parado'] : n > 1 ? ['celebra', 'migente', 'frio', 'fuerza', 'migente'] : ['migente', 'frio', 'parado', 'migente']; m.eb = { j, c: Gesto.arma(L[rnd(L.length) | 0]) }; if (m.eb.c !== 'parado') m.puno = m.eb.c === 'fuerza' ? [.8, .8] : [.12, .12]; }
    const c = m.eb.c; if (c === 'parado' || m.act === c && m.t > Pel.dur(c) - .06 && c !== 'celebra') { m.eb.c = 'parado'; m.anim('parado', { ciclo: true, mezcla: .35 }); } else m.anim(c, { ciclo: c === 'fuerza', mezcla: .28 });
  };

  /* ---------- Antes del partido ---------- */
  // sale del dugout entre dos filas de compañeros, y el locutor dice su número
  Momento.salida = async (ses, m) => {
    const e = colorMio(), casa = m.casa, v = alto(), z0 = -15.5, F = []; quitar(amigos); hud(false); $('#hud').hidden = true; Fx.zona.visible = false; Cam.vista = 0; Cam.vx = 0; Est.animo = 1.2; const era = [campo, corr].flat().filter(q => q && q !== yo && q.g.visible); era.forEach(q => { q.g.visible = false; }); verReceptor(false);
    for (let i = 0; i < 6; i++) { const s = i % 2 ? 1 : -1, q = gente(e, casa, i + 1); q.g.position.set(s * 1.12, 0, -4.2 - (i >> 1) * 1.7); q.g.rotation.y = -s * Math.PI / 2 + s * .35; q.anim('aplaude', { ciclo: true, t: i * .13, mezcla: 0 }); F.push(q); }
    yo.lleva = false; yo.casco(false); yo.puno = [.15, .15]; yo.mira = null; yo.g.position.set(0, 0, z0); yo.g.rotation.y = 0; yo.sale = null; yo.anim('trote', { ciclo: true, mezcla: 0 }); Gesto.arma('choca'); let z = z0, h = 0; const da = new Set(); Son.parlante(+G.yo.num || 0); Son.grito(.7); Tele.rotulo(e, G.yo.num, G.yo.nombre, `${POS[G.yo.pos]?.n || 'Pelotero'} · ${e.n}`, batea() ? [[avg(G.stats), 'AVG'], [G.stats.hr, 'HR'], [G.stats.ci, 'CI']] : [[record_(G.stats), 'G-P'], [efe(G.stats), 'EFE'], [G.stats.lk || 0, 'K']]);
    await toma(4.1, ses, (t, u, dt) => {
      z = Math.min(-1.6, z + 3.5 * dt); yo.g.position.z = z; marcha(yo, 3.5); for (const [i, q] of F.entries()) { const d = q.g.position.z - z; if (d < .95 && !da.has(i)) { da.add(i); q.puno = [.05, .05]; Gesto.encima(q, 'choca', { max: .9 }); if (i % 2 === 0) Gesto.encima(yo, 'choca', { max: .8 }); h = .3; } } if (h > 0 && (h -= dt) <= 0) Son.toca('mascota', .3, { vel: 1.7 });
      const a = clamp((z + 15.5) / 13); Cam.vx = v ? 0 : -.13; Cam.corte(V(lerp(1.0, .55, a), lerp(1.15, 1.42, a), lerp(-1.0, 2.2, a)), V(0, lerp(1.25, 1.18, a), z - .1), v ? lerp(16, 30, a) : lerp(12, 25, a)); Est.foco(V(0, 0, z), 4);
    });
    Cam.vx = 0; Tele.rotulo(); quitar(amigos); era.forEach(q => { q.g.visible = true; }); yo.gesto(null); seacabo(ses);
  };
  // unos niños del barrio le piden la firma antes de empezar
  Momento.firmas = async ses => {
    const v = alto(), e = colorMio(), N = [], R = colorMio(); quitar(amigos); hud(false); $('#hud').hidden = true; Fx.zona.visible = false; Cam.vista = 0; Cam.vx = 0; const era = [campo, corr].flat().filter(q => q && q !== yo && q.g.visible); era.forEach(q => { q.g.visible = false; }); verReceptor(false);
    for (let i = 0; i < 4; i++) { const c = [e.c, '#e8e4da', '#d8402f', '#f0c03a'][i], q = gente(R, true, i + 3, { camisa: i ? c : e.c, ribete: '#22242a', pecho: '', num: '', apellido: '', franja: 0, pantalon: ['#39465c', '#c9c4b6', '#2b2f38', '#55606e'][i], cara: [2, 8, 3, 7][i], barba: 0, medias: 0 }), x = [.98, -1.04, -.62, 1.66][i], z = [-3.62, -3.86, -3.12, -4.35][i]; q.g.scale.setScalar([.74, .70, .62, .78][i]); q.huesoDe('cabeza').scale.setScalar([1.16, 1.18, 1.24, 1.12][i]); q.g.position.set(x, 0, z); mirarA(q, 0, -4.2); q.puno = [.1, .1]; Gesto.arma('pide'); q.anim(i === 3 ? 'aplaude' : 'pide', { ciclo: true, t: i * .21, mezcla: 0 }); q.risa = 1; N.push(q); }
    yo.lleva = false; yo.casco(false); yo.puno = [.55, .8]; yo.mira = null; yo.sale = null; yo.g.position.set(0, 0, -4.2); yo.g.rotation.y = .28; yo.gestoFijo = [.05, .85]; const D = Gesto.hace(yo, 'firma_', { mezcla: 0 }), b = Fx.bola, ev = Pel.ev('firma_.toca'); b.visible = true; b.scale.setScalar(1.05); const pl = Momento.pluma(); Mo.S.add(pl); Est.animo = .8; Son.grito(.25);
    await toma(D + .25, ses, (t, u) => {
      if (yo.t > D - .06) yo.anim('parado', { ciclo: true, mezcla: .3 }); const n = N[0]; if (t < ev + .32) { yo.mano('L', b.position); b.position.y += .035; pl.visible = t < 1.75; yo.mano('R', pl.position); pl.position.y += .02; pl.rotation.set(.5, yo.g.rotation.y, .5); } else { if (n.act !== 'celebra') { n.anim('celebra', { ciclo: true, mezcla: .25 }); n.puno = [.2, .85]; Son.toca('aplauso', .35, { bus: 'gente' }); } n.mano('R', b.position); }
      pone(V(1.15, 1.18, -.75), V(.80, 1.26, -.95), V(.10, 1.06, -4.1), V(.06, 1.12, -4.15), v ? 38 : 32, u); Est.foco(V(0, .8, -4), 3.4);
    });
    b.visible = false; pl.removeFromParent(); yo.gestoFijo = null; quitar(amigos); era.forEach(q => { q.g.visible = true; }); seacabo(ses);
  };
  Momento.pluma = () => { const g = new THREE.Group(), a = new THREE.Mesh(new THREE.CylinderGeometry(.0055, .0055, .12, 10), new THREE.MeshStandardMaterial({ color: '#15171c', roughness: .4 })), p = new THREE.Mesh(new THREE.CylinderGeometry(.0058, .0058, .03, 10), new THREE.MeshStandardMaterial({ color: '#d9b04a', roughness: .3, metalness: .8 })); p.position.y = .055; g.add(a, p); return g; };

  /* ---------- Se acabó el juego y ganaron: las dos filas se cruzan y se chocan las manos ---------- */
  Momento.fila = async (ses, e, r, casa) => {
    const v = alto(), n = 5, A = [], B = [], sep = 1.35, vel = 1.35; quitar(amigos); Cam.vista = 0; Cam.vx = 0; $('#hud').hidden = true; Gesto.arma('choca');
    for (let i = 0; i < n; i++) { const a = i === 1 ? yo : gente(e, casa, i), b = gente(r, !casa, i + 5); a.g.position.set(-1.0 - i * sep, 0, -4.75); a.g.rotation.y = Math.PI / 2; b.g.position.set(1.0 + i * sep, 0, -4.02); b.g.rotation.y = -Math.PI / 2; for (const q of [a, b]) { q.puno = [.25, .06]; q.mira = null; q.vel = 1; camina(q, vel); q.t = i * .31; } A.push(a); B.push(b); }
    yo.lleva = false; yo.casco(false); yo.gestoFijo = [.05, .8]; const da = new Set(); let pr = 0;
    await toma(4.4, ses, (t, u, dt) => {
      for (const a of A) { a.g.position.x += vel * dt; camina(a, vel); } for (const b of B) { b.g.position.x -= vel * dt; camina(b, vel); }
      A.forEach((a, i) => B.forEach((b, k) => { const d = b.g.position.x - a.g.position.x, id = i * 9 + k; if (d < .86 && d > 0 && !da.has(id)) { da.add(id); for (const q of [a, b]) if (!q.encima || q.encima.t > .5) Gesto.encima(q, 'choca', { max: .95, tronco: .3 }); if (t > pr) { pr = t + .14; luego(300, ses, () => Son.toca('mascota', .16, { vel: 1.9 })); } } }));
      const x = yo.g.position.x; Cam.corte(V(x + 3.6, 1.55, -1.25), V(x + .35, 1.22, -4.5), v ? 40 : 34); Tele.enfoca(4.4, 1.6, 1.6); Est.foco(V(x, .8, -4.4), 4);
    });
    yo.gesto(null); yo.gestoFijo = null; quitar(amigos); Tele.nitido();
  };

  /* ---------- La figura del partido: el micrófono y el cubo de hielo ---------- */
  const PREG = [
    ['¿Cómo te sientes después de este juegazo?', ['Gracias a mi equipo, esto es de todos', 'Yo sabía que hoy me tocaba', 'Esto es para mi barrio']],
    ['¿Qué estabas buscando en ese turno?', ['Una recta por el medio, y me la dieron', 'Nada, solo darle duro', 'El coach me había dicho cuál venía']],
    ['La gente está loca contigo. ¿Qué les dices?', ['Que mañana vengan otra vez', 'Que sin ustedes no hay pelota', 'Que esto apenas empieza']],
    ['¿A quién le dedicas este juego?', ['A mi mamá, que me compró mi primer guante', 'A los muchachos del play', 'A todos los que no creían']],
  ], PREGP = [
    ['¿Qué te funcionó hoy en la lomita?', ['La recta estaba caminando', 'Le hice caso a mi receptor', 'Las esquinas, todo en las esquinas']],
    ['¿En algún momento pensaste que te sacaban?', ['El mánager sabe que ese juego era mío', 'Yo le pedí la bola', 'Lo que él diga, yo estoy para el equipo']],
  ];
  const mic = () => { const g = new THREE.Group(), n = new THREE.MeshStandardMaterial({ color: '#14161b', roughness: .5 }), p = new THREE.Mesh(new THREE.CylinderGeometry(.013, .011, .17, 14), n), c = new THREE.Mesh(new THREE.SphereGeometry(.029, 18, 12), new THREE.MeshStandardMaterial({ color: '#2a2d34', roughness: .95 })), q = new THREE.Mesh(new THREE.BoxGeometry(.062, .046, .062), new THREE.MeshStandardMaterial({ color: '#ffd21a', roughness: .5 })); c.position.y = .105; q.position.y = .058; g.add(p, c, q); g.traverse(o => { o.castShadow = true; }); return g; };
  const cubo = () => { const g = new THREE.Group(), o = new THREE.MeshStandardMaterial({ color: '#e2611c', roughness: .42 }), w = new THREE.MeshStandardMaterial({ color: '#f1efe9', roughness: .5 }), c = new THREE.Mesh(new THREE.CylinderGeometry(.165, .145, .40, 26, 1, true), o), f = new THREE.Mesh(new THREE.CylinderGeometry(.146, .146, .012, 26), w), r = new THREE.Mesh(new THREE.TorusGeometry(.166, .011, 8, 30), w), b = new THREE.Mesh(new THREE.CylinderGeometry(.162, .160, .085, 26, 1, true), w); o.side = THREE.DoubleSide; f.position.y = -.20; r.rotation.x = Math.PI / 2; r.position.y = .20; b.position.y = .02; b.scale.set(1.01, 1, 1.01); g.add(c, f, r, b); for (const s of [-1, 1]) { const h = new THREE.Mesh(new THREE.TorusGeometry(.05, .009, 6, 14, Math.PI), w); h.position.set(s * .165, .09, 0); h.rotation.set(0, 0, -s * Math.PI / 2); g.add(h); } g.traverse(q => { q.castShadow = true; }); return g; };
  Momento.entrevista = async (ses, m, e, casa) => {
    const v = alto(), L = !batea() || m.linea.ln && !m.linea.h ? PREGP : PREG, [q, R] = L[rnd(L.length) | 0]; quitar(amigos); $('#hud').hidden = true; Cam.vista = v ? .20 : 0; Cam.vx = v ? 0 : Math.min(.25, 210 / Mo.w); Gesto.arma('habla', 'empapado', 'echa_', 'mic_yo', 'mic_otro');
    yo.lleva = false; yo.casco(false); yo.puno = [.15, .15]; yo.g.position.set(-.05, 0, -4.2); yo.g.rotation.y = .30; yo.gestoFijo = [.03, .45]; yo.anim('parado', { ciclo: true, mezcla: 0 });
    const p = gente(e, true, 6, { camisa: '#20242c', ribete: '#20242c', pantalon: '#4a4f59', franja: 0, pecho: '', num: '', apellido: '', cara: 6, barba: 0, medias: 0 }); p.casco(null); p.g.position.set(.92, 0, -3.95); mirarA(p, -.05, -4.2); p.anim('mic_yo', { ciclo: true, mezcla: 0 }); p.puno = [.3, .95]; const mi = mic(); Mo.S.add(mi); const d1 = V(), tgt = V();
    const plano = () => { Cam.corte(V(.95, 1.52, -1.35), V(.36, 1.36, -4.15), v ? 34 : 27); Tele.enfoca(2.9, 1.2, 1.2); Est.foco(V(.3, .9, -4.1), 3); }; const enMano = h => { p.mano('R', mi.position); mi.lookAt(h); mi.rotateX(Math.PI / 2); mi.translateY(.05); }; void tgt; let hab = 0; // hab: quién tiene el micrófono, 0 el que pregunta y 1 tú
    const cuadroE = dt => { const b = hab ? yo : p; p.anim(hab ? 'mic_otro' : 'mic_yo', { ciclo: true, mezcla: .3 }); enMano(hab ? b.hueso('cabeza', d1).setY(d1.y + .06) : b.hueso('cabeza', d1).setY(d1.y + .10)); void dt; p.mira = yo.hueso('cabeza', V()); yo.mira = p.hueso('cabeza', V()); plano(); };
    paso = (_, dt) => { if (ses === sesion) cuadroE(dt); }; plano(); Son.cola('entrev', { dura: 5 });
    const r = await new Promise(ok => { UI.panel(`<h2>La figura del partido</h2><p class="info">${esc(q)}</p>${R.map((x, i) => `<button class="seg" data-r="${i}">${esc(x)}</button>`).join('')}`, 'abajo tarjeta'); $$('[data-r]').forEach(x => x.onclick = () => { Son.clic(); ok(+x.dataset.r); }); }); if (ses !== sesion) { mi.removeFromParent(); return; } UI.panel(''); $('#hud').hidden = true;
    hab = 1; yo.anim('habla', { ciclo: true, mezcla: .3 }); yo.gestoFijo = [.35, .5]; Cam.vista = 0; Cam.vx = 0; Tele.rotulo(e, G.yo.num, G.yo.nombre, `“${R[r]}”`); await toma(2.7, ses, (t, u, dt) => { yo.gestoFijo[0] = .12 + .35 * Math.abs(Math.sin(t * 8.5)) * (Math.sin(t * 2.3) > -.6 ? 1 : 0); cuadroE(dt || .001); }); if (ses !== sesion) { mi.removeFromParent(); return; }
    /* el cubo: dos compañeros vienen por detrás */
    Tele.rotulo(); const cu = cubo(), T = [gente(e, casa, 1), gente(e, casa, 4)], b0 = V(), b1 = V(); Mo.S.add(cu); T.forEach((c, i) => { c.g.position.set(i ? .42 : -.62, 0, -9.6); c.g.rotation.y = 0; c.puno = [.6, .6]; c.anim('trote', { ciclo: true, t: i * .3, mezcla: 0 }); }); const ch = new THREE.Mesh(new THREE.CylinderGeometry(.055, .15, 1, 14, 1, true), new THREE.MeshStandardMaterial({ color: '#d4e9ff', transparent: true, opacity: .5, roughness: .12, side: THREE.DoubleSide, depthWrite: false })); ch.visible = false; Mo.S.add(ch); let f = 0, t1 = 0, moja = 0; yo.anim('habla', { ciclo: true, mezcla: .2 });
    await toma(6.2, ses, (t, u, dt) => {
      if (!f) { let ya = true; for (const [i, c] of T.entries()) if (!ir(c, i ? .30 : -.42, -5.02, 3.6, dt || .001)) ya = false; T[0].mano('R', b0); T[1].mano('L', b1); cu.position.copy(b0).add(b1).multiplyScalar(.5).setY(1.02); if (ya) { f = 1; t1 = t; T.forEach((c, i) => { c.g.rotation.y = i ? -.18 : .18; Gesto.hace(c, 'echa_', { mezcla: .18 }); }); } }
      else { const w = t - t1, al = smooth(clamp((w - .05) / .42)), vu = smooth(clamp((w - .50) / .30)); cu.position.set(-.05, lerp(1.02, 2.12, al), lerp(-4.95, -4.52, al)); cu.rotation.set(vu * 2.25, 0, 0); { const a = clamp((w - .70) / .22), z = clamp((w - 1.18) / .26); ch.visible = a > .02 && z < .98; if (ch.visible) { const y1 = lerp(1.98, 1.30, z), y0 = Math.max(1.0, 1.98 - 1.0 * a); ch.scale.set(1 + .25 * Math.sin(w * 40), Math.max(.02, y1 - y0), 1 + .25 * Math.cos(w * 47)); ch.position.set(-.05, (y0 + y1) / 2, -4.27); } } if (w > .72 && w < 1.45) { for (let i = 0; i < 5; i++) Fx.chispas(V(-.05 + rnd(-.13, .13), 1.98 + rnd(-.05, .05), -4.28 + rnd(-.1, .1)), 6, ['#d6ecff', '#a9d2ff', '#ffffff'], 1.5, 1.0); if (reloj > moja) { moja = reloj + .06; Fx.polvo(V(-.05 + rnd(-.3, .3), .35, -4.1 + rnd(-.2, .2)), 5, .7, '#b9d6ef'); } }
        if (f === 1 && w > .74) { f = 2; hab = 0; Gesto.hace(yo, 'empapado', { mezcla: .08 }); yo.mira = null; yo.gestoFijo = [.6, .9]; Son.toca('mascota', .7, { vel: .6 }); Son.toca('uy', .3); Son.grito(1); Est.animo = 3; Son.cola('c_cubo', { dura: 3 }); p.anim('atras1', { ciclo: true, mezcla: .15 }); } if (f > 1 && w < 1.5) p.g.position.x = Math.min(1.7, p.g.position.x + 1.1 * (dt || 0)); if (f === 2 && w > 1.5) { f = 3; p.anim('mic_yo', { ciclo: true, mezcla: .3 }); p.mira = null; } if (f > 1 && w > 1.95) T.forEach(c => { if (c.act === 'echa_') c.anim('festeja', { ciclo: true, mezcla: .25 }); }); if (w > 1.55) { const c = w - 1.55, q = Math.min(1, c / .75); cu.position.set(lerp(-.05, -1.15, q), Math.max(.165, 2.12 + .5 * c - 4.9 * c * c), lerp(-4.52, -3.75, q)); cu.rotation.set(2.25 + c * 0, 0, lerp(0, 1.2, q)); if (q >= 1) cu.rotation.set(Math.PI / 2, 0, 1.2); } if (w > 3.6 && yo.act === 'empapado' && yo.t > Pel.dur('empapado') - .1) yo.anim('parado', { ciclo: true, mezcla: .3 }); }
      if (f < 2) cuadroE(dt || .001); else enMano(p.hueso('cabeza', b0)); pone(V(1.05, 1.50, .35), V(.75, 1.42, -.35), V(-.02, 1.22, -4.3), V(-.05, 1.12, -4.3), v ? 38 : 31, u); Est.foco(V(0, .9, -4.3), 3.4);
    });
    mi.removeFromParent(); cu.removeFromParent(); ch.removeFromParent(); yo.gestoFijo = null; yo.mira = null; quitar(amigos); Tele.nitido(); return r;
  };

  /* ---------- Cuando termina: qué escena toca ---------- */
  Momento.despues = async (m, gano, e, r) => { // e y r: tu equipo y el otro, como estaban en el partido
    if (Ajustes.tele === false || !gano) return; const ses = sesion, s = m.linea, fig = s.hr > 1 || s.h > 2 || s.ci > 2 || s.hr && m.yo - m.el < 3 || s.lo > 17 && (s.lc || 0) < 3 || (s.dg || 0) > 2; G.ent = (G.ent | 0) + 1; const toca = fig && (!G.uent || G.ent - G.uent > 2);
    if (cat() && !(e.bar)) await Momento.fila(ses, e, r, m.casa); if (ses !== sesion) return; if (toca && cat()) { G.uent = G.ent; guardar(); hacerYo(G.yo, e, m.casa); await Momento.entrevista(ses, m, e, m.casa); if (ses !== sesion) return; G.yo.pts += 1; guardar(); m.entrev = 1; }
  };
  Momento.antes = async (m, ses) => { // antes de la primera bola: a veces los niños, y en los juegos grandes la salida
    if (Ajustes.tele === false || !cat()) return; if (m.fase === 'ae') return Estrellas.presenta(ses, m); const g = ['final', 'semi', 'caribe', 'cm', 'ae', 'comodin'].includes(m.fase), n = G.carrera.jj | 0; if (g || m.casa && G.uq !== G.eq + '/' + cat() || m.casa && n % 5 === 2) { G.uq = G.eq + '/' + cat(); await Momento.salida(ses, m); } else if (m.casa && n % 4 === 1 && nivelY(G.yo) > 44) await Momento.firmas(ses);
  };

  /* ---------- Entrenando: cada atributo se trabaja distinto ---------- */
  let pe = null; const pesa = () => { const g = new THREE.Group(), n = new THREE.MeshStandardMaterial({ color: '#1a1c21', roughness: .45, metalness: .5 }), a = new THREE.Mesh(new THREE.CylinderGeometry(.013, .013, .17, 12), new THREE.MeshStandardMaterial({ color: '#b9bec8', roughness: .3, metalness: .9 })); g.add(a); for (const s of [-1, 1]) { const c = new THREE.Mesh(new THREE.CylinderGeometry(.058, .058, .062, 6), n); c.position.y = s * .092; g.add(c); } g.traverse(o => { o.castShadow = true; }); return g; };
  Momento.entrena = k => {
    if (modo !== 'menu' || !yo) return; const el = yo, t0 = reloj, s = lado(), W = Momento.pes ||= [pesa(), pesa()]; let f = 0, fin = 2.1; const quita = () => W.forEach(w => w.removeFromParent()); quita(); clearTimeout(pe); yo.mira = null; yo.puno = [.5, .5]; yo.g.position.copy(MENU); yo.g.rotation.y = .16 * s;
    if (k === 'pod') { yo.lleva = false; yo.puno = [1, 1]; fin = Gesto.hace(yo, 'pesas', { ciclo: true, mezcla: .2 }); W.forEach(w => Mo.S.add(w)); } else if (k === 'vel') { yo.lleva = false; fin = 1.9; yo.anim('corre', { ciclo: true, mezcla: .2, vel: 1.15 }); } else if (k === 'con' && yo.bate) { yo.lleva = true; yo.puno = [1, 1]; yo.g.rotation.y = -.42 * s; yo.anim(Pel.guardia(yo), { ciclo: true, mezcla: .2 }); fin = 1.7; } else if (k === 'ojo' && yo.bate) { yo.lleva = true; yo.puno = [.42, 1]; yo.g.rotation.y = -.10 * s; yo.anim('shuffle', { mezcla: .2 }); fin = 2.5; } else if (k === 'gua') { yo.lleva = false; Fildeo.arma(); yo.anim('rola', { mezcla: .2 }); fin = 1.3; } else if (['ctl', 'mov', 'rec', 'agu'].includes(k) && yo.o.guante) { yo.puno = [.5, .8]; yo.anim(Pel.lanza(yo), { t: .2, mezcla: .3 }); fin = Pel.dur(Pel.lanza(yo)) - .3; } else { yo.lleva = false; yo.anim('tira', { mezcla: .2 }); fin = 1.05; }
    const mio = paso = () => { const t = reloj - t0; if (yo !== el || modo !== 'menu' || t > fin) { quita(); if (paso === mio) paso = null; if (yo === el && modo === 'menu') ponMenu(); return; } if (k === 'pod') W.forEach((w, i) => { const S = i ? 'R' : 'L'; el.mano(S, w.position); el.huesoDe('mano' + S).getWorldQuaternion(w.quaternion); const x = Pel.info['m' + S][1]; w.quaternion.multiply(_qp.setFromUnitVectors(YB, _p.set(x[0], x[1], x[2]).normalize())); }); if (k === 'con' && !f && t > .55) { f = 1; yo.swing(.5, .5, SW0, 1, .07); Son.abanico(); } };
  };
  const _qp = new THREE.Quaternion();
}
