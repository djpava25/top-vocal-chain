// Puesta en escena: peloteros en el terreno, lanzamientos, jugadas y celebraciones.
let yo, pit, rec, amp, campo = [], corr = [], amigos = [], modo = 'menu', reloj = 0, paso = null, ritmo = 1, bateSuelto = null;
const espera = ms => new Promise(r => { const t = { r, f: reloj + ms / 1000 }; esperas.push(t); }), esperas = [];
let sesion = 0; // cambia al salir de un partido para cortar lo que quede pendiente

/* ---------- Uniformes ---------- */
function uniforme(e, local, i) { // i: en el Juego de las Estrellas, cuál de los escogidos
  if (e.ae) e = Estrellas.viste(e, i);
  const blanco = '#f2f1ec', gris = '#e9e8e3', os = e.osc, rd = e.id === 'rd';
  if (e.bar) return { camisa: e.c, pantalon: '#cbc6b8', ribete: e.c, franja: 0, letra: e.c2, borde: '#0000', gorra: e.c, visera: os ? '#131313' : e.c, casco: os ? '#131313' : e.c, ini: e.ini, gLetra: e.c2, gBorde: '#0000', pecho: e.co, blo: 1 }; // en el barrio no hay uniforme: camiseta del equipo y el pantalón de siempre
  if (rd) return { camisa: local ? blanco : e.c, pantalon: blanco, ribete: local ? e.c2 : e.c2, letra: local ? e.c : '#fff', borde: e.c2, gorra: e.c, visera: e.c2, casco: e.c, ini: e.ini, gLetra: '#fff', gBorde: e.c, pecho: e.co };
  const s = e.l2 ? e.c2 : '', ne = e.go || '#111', go = e.go || '#131313'; // l2: su segundo color va en las letras y en la visera; go: la gorra de los que son de color claro
  return { camisa: local ? blanco : e.c, pantalon: local ? blanco : gris, ribete: local ? e.c : (os ? ne : s || '#fff'), letra: local ? (os ? ne : e.c) : (os ? ne : s || '#fff'), borde: local ? (os ? e.c : s || '#fff') : (os ? '#fff' : '#0007'), gorra: os ? go : e.c, visera: e.vi || s || e.c, casco: os ? go : e.c, ini: e.ini, gLetra: os ? e.c : e.c2, gBorde: os ? go : '#0000', pecho: (local && e.pl) || e.pe || e.co, blo: e.blo, ...(e.ve ? { ...(local && e.ra ? { rayas: 1, rayaC: e.ra } : {}), ...(e.bo ? (local && e.pl || e.co).length > 8 ? { borde: local ? e.c : e.li || e.c2, trazo: .05 } : { borde: e.bo } : {}), ...(!local && e.li ? { letra: e.li, ribete: e.li, borde: '#0000' } : {}), ...(e.zeta ? { iniB: 1, blo: local ? e.blo : 1 } : {}) } : {}) }; // en Venezuela, algunos llevan rayas finas en casa y otro nombre en el pecho cuando salen
}
const conTexto = o => { o.texto = Pel.texto(o); return o; };
function heroe(y, e, local, x) { // x: lo que se pone encima para una ocasión
  const ape = (y.nombre || '').trim().split(/\s+/).pop().slice(0, 12), z = Ambi.lado(y), m = Pel.crear(conTexto({ ...uniforme(e, local, e?.ae && y !== G?.yo ? y.num | 0 : -1), tipo: 'heroe', piel: y.piel, barba: y.barba || 0, cara: Barba.rostro(y), medias: y.medias, lentes: y.lentes, cadena: y.cadena, trenzas: y.trenzas, madera: BATES[y.bate || 0], bate: 1, bt: y.bt || 0, guantillas: 1, ...Prot.de(y, e), num: String(y.num ?? 27), apellido: ape || 'Prospecto', zurdo: z, zapato: '#1b1c20', zap: Zap.de(y), ...Cr.viste(y), ...Cuerpo.de(y), ...x }));
  m.g.scale.x = z ? -1 : 1; m.zurdo = !!z; return m;
}
function hacerYo(y = G?.yo || lin().yo, e = G ? G.cm ? RD_CLASICO : miEq() : PAIS[0], local = true) { // sin equipo todavía, viste de Dominicana; el pitcher posa con su guante
  Zap.deja?.(); if (yo) yo.quitar(); yo = modo !== 'juego' && y && !batea(y) ? defensor(y, e, local) : heroe(y || { cara: 1, num: 27, bate: 0, medias: 1, cadena: 1, nombre: '' }, e, local); Mo.S.add(yo.g); yo.puno = [1, 1]; modo === 'menu' ? ponMenu() : ponBate(); return yo;
}
const lado = () => (yo?.zurdo ? -1 : 1);
function recogerBate() { if (bateSuelto) { Mo.S.remove(bateSuelto.m); bateSuelto = null; } if (yo) yo.lleva = true; }
function ponBate() { recogerBate(); yo.miton?.(false); yo.prote?.(true); yo.gesto?.(null); yo.eb = null; yo.g.visible = true; yo.g.position.set(-.98 * lado(), 0, .62); yo.g.rotation.y = Math.PI / 2 * lado(); yo.casco(true); yo.puno = [1, 1]; yo.mira = V(0, 1.7, -18); yo.anim(Pel.guardia(yo), { ciclo: true, mezcla: 0 }); if (amp && amp.act === 'ampaya') amp.g.position.x = -.25 * lado(); }
const MENU = V(0, 0, -4.2);
function ponMenu() { recogerBate(); yo.miton?.(false); yo.g.visible = true; yo.g.position.copy(MENU); yo.g.rotation.y = .16 * lado(); yo.casco(false); yo.puno = [.35, 1]; yo.mira = null; yo.anim(yo.o.guante ? 'parado' : 'menu', { ciclo: true, t: 1, mezcla: 0 }); }
// En el menú, tu pelotero enseña el estilo de bateo que escogiste: guardia, pierna y swing
function ensayaBate(y, e) {
  if (modo !== 'menu' || !yo) return; if (yo.o.guante) { yo.quitar(); yo = heroe(y, e, true); Mo.S.add(yo.g); ponMenu(); }
  const k = lado(), el = yo, ad = Adios.es(yo), g = Pel.guardia(yo), c = Pel.carga(yo), dc = Pel.dur(c); const pi = ad ? V(3.6 * k, 0, -.2) : V(5 * k, 0, -1.2), mira = h => { yo.mira = pi.clone().setY(h); }; let f = 0, t1 = reloj; yo.casco(true); yo.puno = [1, 1]; yo.g.rotation.y = (ad ? -.92 : -.42) * k; mira(1.7); yo.anim(g, { ciclo: true, mezcla: 0 });
  const cierra = ad ? Perreo.deja = () => { if (Perreo.deja === cierra) Perreo.deja = null; if (modo === 'menu' && UI.vista !== 'portada') camMenu(false); } : null; if (ad) Perreo.cuerpo(); // levanta el brazo: la cámara se aleja para que quepa entero
  const mio = paso = () => {
    if (yo !== el || modo !== 'menu' || !$('[data-c=bt]')) { if (paso === mio) paso = null; cierra?.(); if (yo === el && modo === 'menu') ponMenu(); return; } const t = reloj - t1;
    if (!f && t > 1.7) { f = 1; yo.anim(c, { mezcla: .16 }); } else if (f === 1 && t > 1.7 + dc) { f = 2; yo.swing(.5, .5, SW0, 1, .07); Son.abanico(); } else if (f === 2 && ad && t > 1.7 + dc + Pel.clips.tc - SW0 + Adios.DESDE) { f = 3; yo.anim('adios', { mezcla: .12 }); yo.puno = [1, .2]; mira(3.4); } else if (f === 2 && t > 1.7 + dc + Remate.DUR - .03 || f === 3 && yo.t > 2.9) { if (f === 3) { recogerBate(); yo.puno = [1, 1]; mira(1.7); } if (y?.amb) return Ambi.voltea(y, e); f = 0; t1 = reloj; yo.anim(g, { ciclo: true, mezcla: .45 }); }
  };
}
// Y el shuffle, visto de frente
function ensayaShuffle(y, e) {
  if (modo !== 'menu' || !yo) return; if (yo.o.guante) { yo.quitar(); yo = heroe(y, e, true); Mo.S.add(yo.g); ponMenu(); }
  const el = yo, k = lado(), g = Pel.guardia(yo); let f = 0, t1 = reloj; yo.casco(true); yo.puno = [1, 1]; yo.g.rotation.y = -.10 * k; yo.g.position.x = -.30 * k; yo.mira = V(5 * k, 1.7, -1.2); yo.anim(g, { ciclo: true, mezcla: 0 });
  const mio = paso = () => {
    if (yo !== el || modo !== 'menu' || !$('[data-c=sh]')) { if (paso === mio) paso = null; if (yo === el && modo === 'menu') ponMenu(); return; } const t = reloj - t1;
    if (!f && t > .7) { f = 1; yo.anim('shuffle', { mezcla: .2 }); yo.puno = [.42, 1]; } else if (f === 1) { yo.mira = yo.t < .42 ? V(-3 * k, .5, -2.6) : V(5 * k, 1.7, -1.2); if (yo.t > Pel.dur('shuffle') - .06) { f = 0; t1 = reloj + .9; yo.puno = [1, 1]; yo.anim(g, { ciclo: true, mezcla: .4 }); } }
  };
}
// Cómo se desliza: viene corriendo y se tira
function ensayaDesl(y, e) {
  if (modo !== 'menu' || !yo) return; if (yo.o.guante) { yo.quitar(); yo = heroe(y, e, true); Mo.S.add(yo.g); } const el = yo, cl = y.des === 1 ? 'desliza' : y.des === 2 || Math.random() < .5 ? 'zambulle' : 'desliza', t0 = reloj; let f = 0; yo.casco(true); yo.lleva = false; yo.mira = null; yo.miton?.(!!y.mit); yo.puno = [.3, .3]; yo.g.position.set(0, 0, MENU.z - 6.2); yo.g.rotation.y = .10; yo.anim('corre', { ciclo: true, mezcla: 0 }); Cam.p.y += .15; Cam.m.y -= .35;
  const mio = paso = (_, dt) => { const t = reloj - t0; if (yo !== el || modo !== 'menu' || !$('[data-c=des]') || t > 3.3) { if (paso === mio) paso = null; if (yo === el && modo === 'menu') { ponMenu(); if (UI.vista !== 'portada') camMenu(false); } return; } if (!f) { yo.g.position.z += 7 * dt; if (yo.g.position.z > MENU.z - 2.6) { f = 1; yo.anim(cl, { mezcla: .09 }); Son.toca('bate2', .12, { vel: .6 }); } } else if (f === 1 && yo.t > .18 && yo.t < .6) Fx.polvo(yo.hueso('cadera', _v2).setY(.1), 2, .8, '#76805a'); };
}
// Y el ritual, visto de frente
function ensayaRito(y, e) {
  const n = RITOS[y.rit | 0]?.[1] || (y.rit ? '' : RITOS[1 + (rnd(5) | 0)][1]); if (modo !== 'menu' || !yo || !n) return; if (yo.o.guante) { yo.quitar(); yo = heroe(y, e, true); Mo.S.add(yo.g); ponMenu(); }
  const el = yo; yo.casco(true); yo.lleva = true; yo.mira = null; yo.puno = n === 'rit_guantes' ? [.25, .35] : [.3, 1]; yo.g.rotation.y = -.10 * lado(); const D = Gesto.hace(yo, n, { mezcla: .25 });
  const mio = paso = () => { if (yo !== el || modo !== 'menu' || !$('[data-c=rit]') || yo.act === n && yo.t > D + .25) { if (paso === mio) paso = null; if (yo === el && modo === 'menu') ponMenu(); } };
}
// Los protectores, con el casco puesto y dándose la vuelta despacio; el mitón, en posición de salir a robar
function ensayaProt(y, e, k) {
  if (modo !== 'menu' || !yo) return; if (yo.o.guante) { yo.quitar(); yo = heroe(y, e, true); Mo.S.add(yo.g); ponMenu(); }
  const el = yo, m = k === 'mit' && y.mit, t0 = reloj, s = lado(); yo.casco(true); yo.mira = null; yo.lleva = !m; yo.puno = m ? [.04, .5] : [1, 1]; if (m) yo.miton(true); const baja = k === 'esq' || k === 'medias'; camMenu(false); if (baja) { Cam.p.y -= .34; Cam.m.y -= .40; } yo.g.rotation.y = -.42 * s; yo.anim(m ? 'ventaja' : Pel.guardia(yo), { ciclo: true, mezcla: 0 });
  const mio = paso = () => { const t = reloj - t0; if (yo !== el || modo !== 'menu' || !$('[data-t=cod]') || t > 9.4) { if (paso === mio) paso = null; if (baja && modo === 'menu' && UI.vista !== 'portada') camMenu(false); if (yo === el && modo === 'menu') ponMenu(); return; } yo.g.rotation.y = s * (-.42 + .95 * Math.sin(t * .67)); };
}
// Al escoger estatura o cuerpo, la cámara se aleja para verlo completo
function ensayaCuerpo(y, e) {
  if (modo !== 'menu' || !yo) return; if (yo.o.guante) { yo.quitar(); yo = heroe(y, e, true); Mo.S.add(yo.g); ponMenu(); }
  const el = yo, t0 = reloj, s = lado(), v0 = UI.vista, r = $('#panel').getBoundingClientRect(), al = Mo.w / Mo.h < 1 && r.width > Mo.w * .85; yo.casco(false); camMenu(false); if (al) Cam.vista = clamp(.5 - (r.top / 2 + 8) / Mo.h, 0, .36);
  const lejos = al ? clamp(r.top / Mo.h, .3, .7) : 1, m = V(0, .97, MENU.z), p = V(.12, 1.25, MENU.z + (al ? 3.0 / lejos : 6.2)); Cam.va_(p, m, al ? 25 : 24, 5);
  const mio = paso = () => { const t = reloj - t0; if (yo !== el || modo !== 'menu' || UI.vista !== v0 || !$('[data-c=talla]') || t > 6) { if (paso === mio) paso = null; if (modo === 'menu' && UI.vista !== 'portada') camMenu(false); if (yo === el && modo === 'menu') ponMenu(); return; } yo.g.rotation.y = s * (.16 + .7 * Math.sin(t * .9)); };
}
// Y si eres pitcher, enseña cómo lanza: la mirada, la pierna arriba, el latigazo, y lo que hace cuando poncha
function ensayaPicheo(y, e) {
  if (modo !== 'menu' || !yo) return; if (!yo.o.guante) { yo.quitar(); yo = defensor(y, e, true); Mo.S.add(yo.g); ponMenu(); }
  const el = yo, s = yo.g.scale.x, pt = yo.o.pt, cl = Pel.lanza(yo); let f = 0, t1 = reloj; yo.mira = null; yo.puno = [.5, .8];
  const arriba = ya => { yo.g.position.set(-.62 * s, 0, MENU.z - 1.8); yo.g.rotation.y = .10 * s; yo.mira = null; yo.anim(pt ? 'mira1' : 'set', { ciclo: true, mezcla: ya ? 0 : .5 }); }; arriba(true);
  const mio = paso = () => {
    if (yo !== el || modo !== 'menu' || !$('[data-c=pt]')) { if (paso === mio) paso = null; if (yo === el && modo === 'menu') ponMenu(); return; } const t = reloj - t1, T = 1.3 + Pel.dur(cl) - .2;
    if (!f && t > 1.3) { f = 1; yo.anim(cl, { t: .2, mezcla: .3 }); } else if (f === 1 && t > 1.3 + Pel.ev(cl + '.suelta') - .22) { f = 2; Son.abanico(); } else if (f === 2 && t > T + (pt ? -.35 : .5)) { f = 3; if (pt) { yo.asienta(); yo.anim('vuelta1', { mezcla: .16 }); } } else if (f === 3 && t > T + (pt ? 2.4 : .5)) { f = 0; t1 = reloj; arriba(); }
  };
}
const quitar = l => { l.forEach(m => m.quitar()); l.length = 0; };
function limpiarCampo() { Fiesta.quita(); if (banca) { for (const L of [banca.mio, banca.riv]) if (L.campo[0] !== campo[0]) for (const m of [...L.campo, L.rec, L.amp]) m?.quitar(); banca = null; } quitar(campo); quitar(corr); quitar(amigos); pit?.quitar(); rec?.quitar(); amp?.quitar(); pit = rec = amp = null; }
const BARRIO = ['#d8402f', '#f0c03a', '#2f7fb0', '#eeeae0', '#3a8a55', '#e07a2a', '#6a4a9a', '#1c1c1e'];
// Rival completo: lanzador, siete a la defensa, receptor y ampaya
function hacerRival(e, local, barrio, op = {}) { // op: tu propio equipo, contigo en tu puesto
  if (!op.banca) limpiarCampo(); const U = e && uniforme(e, local), num = [45, 25, 12, 1, 5, 23, 7, 34, 19];
  const de = e?.bar, bajo = barrio || de;
  const gi = op.banca ? 3 : 0, o = (i, x = {}) => { const r = o0(i, x); return r.alto === undefined ? Object.assign(r, Cuerpo.otro(r, i)) : r; }, o0 = (i, x = {}) => de ? { ...U, tipo: 'npc', cara: [0, 1, 7, 3, 8, 5, 2, 9, 6][i], barba: [1, 0, 2, 0, 0, 0, 3, 0, 1][i], ...(i % 4 === 3 ? { camisa: BARRIO[(i + 3) % 8], ribete: BARRIO[(i + 3) % 8], pecho: '', num: '' } : { num: String(num[i]) }), pantalon: ['#39465c', '#c9c4b6', '#55606e', '#2b2f38', '#b9b3a2'][i % 5], ...(i % 3 === 2 ? { gorra: BARRIO[(i + 5) % 8], visera: BARRIO[(i + 5) % 8], ini: '' } : {}), apellido: '', chico: i ? 1 : 0, ...x } : barrio ? { tipo: 'npc', cara: [0, 1, 7, 3, 8, 5, 2, 9, 6][i], camisa: BARRIO[i % 8], pantalon: ['#39465c', '#c9c4b6', '#55606e', '#2b2f38'][i % 4], ribete: BARRIO[(i + 3) % 8], franja: 0, letra: '#fff', borde: '#0008', gorra: BARRIO[(i + 5) % 8], visera: BARRIO[(i + 5) % 8], ini: '', gLetra: '#0000', gBorde: '#0000', num: '', apellido: '', pecho: '', chico: 1, ...x } : { ...(e.ae ? uniforme(e, local, i + gi) : U), tipo: 'npc', cara: [1, 5, 3, 0, 8, 2, 9, 7, 6][(i + gi) % 9], barba: [0, 0, 1, 2, 0, 0, 0, 3, 0][i], medias: [0, 0, 1, 0, 0, 1, 0, 0, 0][i], num: String(num[i]), apellido: apell(e)[(i * 3 + gi + (e.ab.charCodeAt(0) % 7)) % 20], chico: i ? 1 : 0, ...x };
  const mio = op.yo !== undefined || op.banca, pz = !mio && !barrio && !Du.on ? Ambi.zurdo(G?.partido) : 0;
  pit = op.yo === 0 ? defensor(G.yo, e, local) : Pel.crear(conTexto(o(0, op.banca ? { chico: 1 } : pz ? { zurdo: 1 } : {}))); if (pz) { pit.g.scale.x = -1; pit.zurdo = true; } pit.ajeno = !mio && !barrio && !Du.on && !!G?.partido; if (op.yo !== 0 && !op.banca && !barrio && !Du.on && G?.partido) pit.o.pt = (G.partido.riv * 7 + (G.carrera?.jj | 0) * 3) % 5 < 2 ? 1 : 0; pit.g.position.set(0, bajo ? .10 : .254, -18.4); Mo.S.add(pit.g); pit.base0 = pit.g.position.clone();
  F.puestos().forEach((p, i) => { if (!i) { campo.push(pit); return; } const m = i === op.yo ? defensor(G.yo, e, local) : Pel.crear(conTexto(o(i))); m.casa = V(p[0], 0, p[1]); m.g.position.copy(m.casa); Mo.S.add(m.g); campo.push(m); }); pit.casa = pit.base0.clone();
  if (!barrio) { rec = op.yo === 8 ? defensor(G.yo, e, local, true) : Pel.crear(conTexto(o(8, { tipo: 'rec', medias: 0 }))); Mo.S.add(rec.g); amp = Pel.crear(conTexto({ ...o(7), tipo: 'amp', camisa: de ? '#4a5a48' : '#1b1d22', pantalon: de ? '#39465c' : '#6b6e74', ribete: de ? '#4a5a48' : '#1b1d22', franja: 0, letra: '#0000', borde: '#0000', gorra: '#1b1d22', visera: '#1b1d22', gLetra: '#fff', ini: '', num: '', apellido: '', pecho: '', cara: 11, barba: 0, sinGuante: 1, alto: 1, forma: 0, gordo: .03, cuero: '#1b1d22' })); Mo.S.add(amp.g); }
  posDefensa(true);
}
function posDefensa(ya) { for (const m of campo) { if (m !== pit) { if (ya) m.g.position.copy(m.casa); m.g.visible = true; mirarA(m, 0, 0); m.anim(Fildeo.cual(campo.indexOf(m)), { ciclo: true, t: rnd(1.6), mezcla: ya ? 0 : .3 }); } else { m.g.position.copy(m.casa); m.g.rotation.y = 0; m.va = null; m.mira = null; m.anim('set', { ciclo: true, mezcla: ya ? 0 : .3 }); } } if (rec) { rec.g.position.set(0, 0, 1.55); rec.g.rotation.y = Math.PI; rec.anim('cuclillas', { ciclo: true, mezcla: 0 }); amp.g.position.set(-.25 * lado(), 0, 2.45); amp.g.rotation.y = Math.PI; amp.anim('ampaya', { ciclo: true, mezcla: 0 }); } verReceptor(true); }
const verReceptor = v => { if (rec) rec.g.visible = amp.g.visible = v; };
const mirarA = (m, x, z) => { m.g.rotation.y = Math.atan2(x - m.g.position.x, z - m.g.position.z); };
const girar = (m, a, dt, k = 9) => { let d = a - m.g.rotation.y; d = Math.atan2(Math.sin(d), Math.cos(d)); m.g.rotation.y += d * (1 - Math.exp(-k * dt)); };
const marcha = (m, v) => { const r = v > 4.4; // si estaba esperando y sale a correr, primero cruza la pierna
  if (r && /^(listo|espera|alerta|ventaja|lateral|parado)$/.test(m.act) && Fildeo.arma()) return void m.anim('arranca', { mezcla: .1 }); if (m.act === 'arranca' && m.t < Pel.dur('arranca') - .03) return; m.anim(r ? 'corre' : 'trote', { ciclo: true, t: r && m.act === 'arranca' ? Pel.dur('corre') * .5 : 0, vel: v / Pel.vel(r ? 'corre' : 'trote'), mezcla: m.act === 'arranca' ? .1 : .18 }); };
function ir(m, x, z, v, dt) { const dx = x - m.g.position.x, dz = z - m.g.position.z, d = Math.hypot(dx, dz); if (d < .12) return true; const s = Math.min(d, v * dt); m.g.position.x += dx / d * s; m.g.position.z += dz / d * s; girar(m, Math.atan2(dx, dz), dt); marcha(m, v); return false; }
let AL = null; // en un duelo en línea, o cuando lanzas tú en la carrera, quién batea: { e, local, mio, orden }
const colorG = () => G?.partido?.fase === 'ae' ? Estrellas.lado(0) : G?.partido?.fase === 'cm' ? RD_CLASICO : partidoCaribe() ? Ve.pais() : miEq(), colorMio = () => AL ? AL.e : colorG(), partidoCaribe = () => G?.partido?.fase === 'caribe', localMio = () => AL ? AL.local : G?.partido ? G.partido.casa : true;
function hacerCorredores(bases, e = colorMio(), local = localMio()) { quitar(corr); const U = uniforme(e, local); for (let b = 1; b < 4; b++) if (bases[b]) { const q = AL?.orden.find(o => o.nombre === bases[b]), m = Pel.crear(conTexto({ ...(e.ae ? uniforme(e, local, b * 2 + 1) : U), tipo: 'corr', piel: q ? q.piel : undefined, barba: q ? q.barba : b % 3, cara: q ? Barba.rostro(q) : [0, 2, 8, 3][b], num: String(q ? q.num : 4 + b * 7), apellido: String(bases[b]).split(' ').pop(), chico: 1, ...(q ? Cuerpo.de(q) : G?.yo && bases[b] === G.yo.nombre ? Cuerpo.de(G.yo) : {}) })); m.base = b; const d = BASES[b + 1].clone().sub(BASES[b]).normalize(); m.g.position.copy(BASES[b]).addScaledVector(d, 2.8); mirarA(m, 0, -18.4); m.anim('ventaja', { ciclo: true, t: rnd(1.6), mezcla: 0 }); Mo.S.add(m.g); corr.push(m); } }

/* ---------- Ruta de corrido: se abre antes de cada base como en la vida real ---------- */
const _d = V();
function ruta(s, hasta, out) { const i = Math.min(3, Math.floor(s)), u = clamp(s - i), a = BASES[i], b = BASES[i + 1]; _d.copy(b).sub(a).normalize(); let f = 0; if (i + 1 < hasta) f += 2.3 * smooth((u - .30) / .38) * (1 - smooth((u - .80) / .20)); if (i > 0 && s > 0) f += 1.5 * smooth(u / .10) * (1 - smooth((u - .10) / .38)); out.set(a.x + (b.x - a.x) * u - _d.z * f, 0, a.z + (b.z - a.z) * u + _d.x * f); return out; }
const _p = V(), _q = V();
function correr(m, s, hasta, dt, v, clip) { ruta(s, hasta, _p); const f = _q.copy(_p).sub(m.g.position); if (m.sale) { const k = m.sale.k = Math.min(1, m.sale.k + dt * 1.15); _p.addScaledVector(m.sale.o, 1 - smooth(k)); f.copy(_p).sub(m.g.position); } if (f.lengthSq() > 1e-7) girar(m, Math.atan2(f.x, f.z), dt, 11); m.g.position.copy(_p); clip ? m.anim(clip, { ciclo: true, vel: v / Pel.vel('trote') * .92, mezcla: .3 }) : marcha(m, v); }

/* ---------- Planos de cámara ---------- */
function camMenu(ya) { const alto = Mo.w / Mo.h < 1, tab = alto && Mo.w >= 760 && UI.vista !== 'portada'; Cam.vista = alto && !tab ? .20 : 0; const tapa = !alto && UI.vista === 'portada'; if (Cam.vx < 0 && !tapa) ya = true; Cam.vx = tab ? .29 : alto ? 0 : tapa ? -clamp(.21 + (660 - Mo.w) / 1400, .21, .29) : Math.min(.27, 227 / Mo.w); // en pantallas anchas el panel va a la derecha, y en la portada el pelotero
  if (tapa) { ya = true; Cam.corte(V(.42, 1.36, -1.3), V(0, 1.34, -4.2), 27); Est.foco(V(0, .9, -4.2), 3); return; }
  const p = V(.25, 1.42, -.35), m = V(0, 1.12, -5); ya ? Cam.corte(p, m, 25) : Cam.va_(p, m, 25, 3); Est.foco(V(0, 0, -5), 7); }
// Las otras cámaras para batear. p: dónde está, m: a dónde mira, f: el lente con la pantalla acostada, en un teléfono acostado y parada. La x va para el lado del bateador
const CAMB = {
  catcher: { p: [.04, 1.0, 4.2], m: [-.12, 1.10, -6], ma: [-.75, 1.0, -6], f: [27, 24.5, 22], foco: [-6, 12] },
  hombro: { p: [-1.12, 2.12, 4.7], m: [-.16, 1.16, -5], ma: [.62, 1.05, -5], f: [25, 22, 23], foco: [-6, 12] },
  alta: { p: [.25, 4.9, 12.4], m: [0, -.25, -9], mt: [0, .62, -9], ma: [-.1, -.9, -9], f: [16.5, 15.2, 13.5], foco: [-14, 30] },
  tv: { p: [-5.6, 5.6, -74], m: [.42, 1.05, 0], ma: [.35, 1.05, 0], f: [2.9, 2.6, 3.3], foco: [-8, 16], fijo: 1 },
}, camB = () => Ajustes.cam || (Ajustes.cerca === false ? 'lejos' : 'cerca');
function camBate(ya) { Pci.pinta(); Tele.nitido(); Cam.vx = 0; const Q = CAMB[camB()]; if (Q) { const k = Q.fijo ? 1 : lado(), al = Mo.w < Mo.h, tel = Giro.tel, p = V(Q.p[0] * k, Q.p[1], Q.p[2]), M_ = al ? Q.ma : tel && Q.mt || Q.m, m = V(M_[0] * k, M_[1], M_[2]), f = Q.f[al ? 2 : tel ? 1 : 0]; Cam.vista = 0; const G_ = [Cam.p.clone(), Cam.m.clone(), Cam.f, Mo.C.position.clone(), Cam.ma.clone(), Cam.fa]; Cam.corte(p, m, f); if (!Tecla.pc && !Control.usa) { const y = aPantalla(_p.set(0, ZONA.a, 0)).y; Cam.vista = clamp((y + 12 - (Mo.h - (al ? 208 : 26))) / Mo.h, 0, .25); if (ya) Cam.va = Cam.vista; } if (!ya && !Q.fijo && Math.abs(G_[3].z - p.z) < 14) { Mo.C.position.copy(G_[3]); Cam.ma.copy(G_[4]); Cam.fa = G_[5]; Cam.va_(p, m, f, 6); } else Cam.va = Cam.vista; Est.foco(V(0, 0, Q.foco[0]), Q.foco[1]); verReceptor(!!Q.fijo); return; }
  const c = Pci.modo() && camB() !== 'lejos', al = Mo.w < Mo.h; Cam.vista = al && !Tecla.pc && !Control.usa ? clamp((Mo.w * (c ? .512 : .443) + 208 - Mo.h / 2) / Mo.h, 0, .2) : 0; const // en los teléfonos cortos el cuadro sube, para que los botones no lo tapen
    ac = c && !al && Giro.tel, p = V(.34 * lado(), 2.02, 9.7), m = V((c ? al ? -.31 : ac ? -.08 : -.15 : -.13) * lado(), c ? al ? 1.66 : ac ? 1.12 : 1.36 : 1.73, -3), f = c ? al ? 14.3 : ac ? 10.9 : 14.6 : 17.2; if (ac) Cam.vx = lado() < 0 ? .11 : clamp((640 - Mo.w) / 1100, 0, .06); ya ? Cam.corte(p, m, f) : Cam.va_(p, m, f, 6); Est.foco(V(0, 0, -7), 14); verReceptor(false); }

const camTurno = ya => AL && !AL.mio ? camLanza(ya) : camBate(ya);

let toque = null; // función activa que recibe el toque sobre el plato
function puntoPlato(ev) { const r = Mo.C, v = V(Giro.x(ev) / Mo.w * 2 - 1, -(Giro.y(ev) / Mo.h * 2 - 1), .5).unproject(r).sub(r.position), t = -r.position.z / v.z; return r.position.clone().addScaledVector(v, t); }
const QUIEBRE = { Recta: [0, .05], Cambio: [.04, -.2], Curva: [-.18, -.62], Slider: [.44, -.16], Sinker: [-.24, -.34], Splitter: [-.03, -.60] };
const VELT = { Recta: 1, Cambio: 1.19, Curva: 1.17, Slider: 1.08, Sinker: 1.03, Splitter: 1.07 };
const IMPACTO = .11, SW0 = .045;
const idleBate = () => { const g = Pel.guardia(yo); if (yo.act !== g) yo.anim(g, { ciclo: true, mezcla: .35 }); };

/* ---------- El shuffle: la dejas pasar, te sientas, la miras hasta el mascotín, abres las piernas y te le quedas mirando al pitcher ---------- */
const Shuffle = {
  pedido: false, puede: false, k: null, x: 0, y: 0, tv: 0, vivo: null, polvo: 0,
  va: () => !!yo && yo.act === 'shuffle',
  nuevo(k) { this.deja(); this.pedido = this.puede = false; this.k = k || null; }, // al empezar cada lanzamiento
  pide() { if (this.va() || !yo?.bate || !this.k || UI.pausa || !(Pci.on || toque || this.puede)) return; this.pedido = true; const b = $('#pod [data-s="3"]'); b.classList.add('ya'); setTimeout(() => b.classList.remove('ya'), 420); if (this.puede) this.baila(); }, // con el botón: antes de que llegue la bola, o apenas pasa
  pasa(x, y, zona) { // llegó al mascotín y no le tiraste
    if (!this.k) return false; const [bol, str] = this.k, q = Du.on ? 2 : G?.yo?.sh | 0; this.x = x; this.y = y; if (zona && str > 1) return false; this.puede = true; return this.pedido || q === 1 && !(bol > 2 && !zona) || !q && !zona && bol < 3 && Math.random() < .4 ? this.baila() : false;
  },
  baila(tv = Ajustes.tele !== false) { this.pedido = this.puede = false; this.vivo = yo; this.tv = tv ? 1 : 0; this.polvo = 0; yo.anim('shuffle', { mezcla: .15 }); yo.puno = [.42, 1]; Est.animo = Math.max(Est.animo, 1); luego(950, sesion, () => { if (this.va()) Son.grito(.32); }); return true; },
  rival() { if (!yo?.bate || yo.act === 'esquiva') return false; const p = Juego.prox0 || [0, .8]; this.x = p[0]; this.y = p[1]; this.k = null; return this.baila(false); }, // el que batea contra ti
  deja() { if (!this.vivo) return; const y = this.vivo; this.vivo = null; if (y === yo) { yo.puno = [1, 1]; yo.mira = V(0, 1.7, -18); if (yo.act === 'shuffle') idleBate(); } if (this.tv === 2) { Tele.nitido(); $('#hud').classList.remove('baila'); if (modo === 'juego' && !(AL && !AL.mio)) { camBate(true); Fx.zona.visible = true; } } this.tv = 0; },
  async termina(ses, hasta = 2.52) { while (this.va() && yo.t < hasta && ses === sesion) await espera(Math.max(40, (hasta - yo.t) * 1000)); }, // el juego lo espera
  tick(dt) {
    if (!this.vivo) return; if (!this.va() || this.vivo !== yo) return this.deja(); const t = yo.t, k = lado(), ab = Pel.ev('shuffle.abre'), O = pit?.g.visible ? pit.g.position : null;
    yo.mira = t < .42 ? V(this.x, Math.max(.35, this.y - .15), 1.15) : V(O ? O.x : 0, 1.75 - 2.6 * Math.max(0, Math.sin((t - 1.55) * 8.5)) * (t > 1.55 && t < 2.3 ? 1 : 0), O ? O.z : -18); // la bola hasta el mascotín; después, al pitcher, y le dice que sí con la cabeza
    if (t > ab && t < ab + .55 && t > this.polvo) { this.polvo = t + .055; Fx.polvo(yo.hueso('puntaR', _p).setY(.05), 3, .55); } // el pie de atrás viene arrastrando
    if (this.tv === 1 && t > .10) { this.tv = 2; Fx.zona.visible = false; $('#hud').classList.add('baila'); verReceptor(true); Receptor.va(this.x, this.y, 60, 2.6); Est.foco(V(-.7 * k, 0, .4), 4); }
    if (this.tv === 2) { if (t > 2.42) { this.tv = 0; Tele.nitido(); $('#hud').classList.remove('baila'); if (modo === 'juego') { camBate(true); Fx.zona.visible = true; } } else { const u = smooth(t / 2.4), p = V(9.2 * k, 1.14, -.45 - u * .3), m = V(-.8 * k, .97, .14 - u * .14); Cam.vista = 0; Cam.vx = 0; Cam.corte(p, m, lerp(13.6, 12.2, u)); Tele.enfoca(p.distanceTo(m), 1.1, 1.5); } }
    void dt; if (t > Pel.dur('shuffle') - .06) this.deja();
  },
};

// Un lanzamiento completo. Devuelve qué pasó y, si hubo contacto, el batazo.
// En un duelo (op): dado = el lanzamiento que escogió el rival, remoto = lo que hizo el bateador del otro lado, según llegue
function lanzamiento(nv, facil, op = {}) {
  return new Promise(fin => {
    const L = NV[nv], DZ = op.dado ? DIF[1] : Dif.d(), plan = op.dado ? null : Dif.plan(L, facil, op.k), tipo = op.dado?.tipo || plan?.tipo || (Math.random() < (facil ? .82 : .5) ? 'Recta' : L.tipos[rnd(L.tipos.length) | 0]), T_ = op.dado?.T || L.T * VELT[tipo] * rnd(.96, 1.04) * (facil ? 1.05 : 1), q = op.dado?.br || QUIEBRE[tipo], br = V(!op.dado && pit.ajeno && pit.zurdo ? -q[0] : q[0], q[1], 0).multiplyScalar((facil ? .55 : 1) * DZ.br);
    if (/^rit_/.test(yo.act)) Momento.cuadra(); const raya = op.dado || facil || op.pega ? null : Abs.busca(op.k); let x, y; if (op.dado) ({ x, y } = op.dado); else if (raya) ({ x, y } = raya); else if (plan) ({ x, y } = plan); else if (Math.random() < (facil ? .92 : op.k ? .70 : .64)) { x = rnd(-.24, .24); y = rnd(ZONA.a + .06, ZONA.b - .06); if (!facil && L.estudia && Math.random() < L.estudia) { let v = Mapa.vale(Mapa.z(x, y)); for (let i = 0; i < 2; i++) { const a = rnd(-.25, .25), b = rnd(ZONA.a + .05, ZONA.b - .05), w = Mapa.vale(Mapa.z(a, b)); if (w < v) { v = w; x = a; y = b; } } } } else { const a = rnd(6.283); x = Math.cos(a) * rnd(.36, .52); y = .85 + Math.sin(a) * rnd(.45, .6); if (Math.abs(x) < ZONA.w + .05 && y > ZONA.a - .05 && y < ZONA.b + .05) x = (x < 0 ? -1 : 1) * .38; }
    if (op.pega && !op.dado) { x = -(op.pega > 1 ? rnd(.60, .74) : rnd(.44, .55)) * lado(); y = op.pega > 1 ? rnd(.82, 1.22) : rnd(1.20, 1.62); } if (!op.dado) y = Math.max(.28, y); const obj = V(x, y, 0), at = op.at || G.yo.at, bor = op.dado ? borde(x, y) : 1, ojo = clamp(1 - at.ojo / 130 + (L.tapa || 0), .2, 1), mph = op.dado?.mph || Math.round(L.mph / Math.sqrt(VELT[tipo]) / (tipo === 'Recta' ? 1 : 1.03) * rnd(.98, 1.03));
    const salto = op.salto || 0, cl = Pel.lanza(pit), t0 = reloj, tS = t0 + Pel.ev('lanza.suelta') - salto, tP = tS + T_, tId = tP - IMPACTO; let P0 = null, sw = null, hecho = false, sono = false, paso1 = false, cerrado = false, esq = false; Shuffle.nuevo(op.remoto ? null : op.k); if (yo.act === 'esquiva') idleBate(); const cg = Pel.carga(yo), dc = yo.o.bt ? Pel.dur(cg) - .04 : 0, al = dc ? Pel.ev(cg + '.alto') : 0, iC = dc ? Math.min(tS - .22, tP - .13 - dc) : tS - .22; // cada estilo sube la pierna y la aguanta para caer junto con la bola
    if (!op.remoto && Pci.modo()) Pci.entra(at, nv, bor, DZ); else Pci.sal(true); if (op.remoto || CAMB[camB()]?.fijo) Receptor.fin = tP + .95; camTurno(); Fx.zona.visible = true; pit.va = null; pit.mira = null; pit.g.position.copy(pit.casa); pit.g.rotation.y = 0; pit.anim(cl, { t: salto, mezcla: .25, igual: true });
    const b = Fx.bola, sale = r => { if (hecho) return; hecho = true; toque = null; Juego.prox = null; Pci.sal(r.res === 'contacto'); Fx.verAro(false); Fx.verMira(false); Fx.estela(false); fin({ tipo, mph, x, y, ...r }); };
    Juego.prox = { x, y, t: tId, zona: Math.abs(x) <= ZONA.w + .04 && y >= ZONA.a - .04 && y <= ZONA.b + .04 }; Juego.prox.canto = op.k && !op.dado ? Abs.canta(x, y) : Juego.prox.zona ? 'cantado' : 'bola'; // zona: por dónde pasa. canto: lo que va a decir el árbitro si nadie le tira
    const tira = (a, c, err) => { // el swing arranca para que el bate llegue junto con la bola
      const falta = c ? clamp(tP - reloj, .062, .5) : IMPACTO, ini = c ? reloj + Math.max(0, falta - IMPACTO) : reloj, dur = Math.min(falta, IMPACTO); sw = { a, c, err, ini, tC: ini + dur, vel: (Pel.clips.tc - SW0) / dur, ya: false };
      if (Pci.on) Pci.clava(cualSw(UI.poder), !!c); else Fx.verMira(true, a, F.radio(at, nv, op.remoto ? op.remoto()?.pod : UI.poder) * bor, c ? '#ffd21a' : '#ffffff'); Son.abanico();
    };
    toque = op.remoto ? null : ev => { if (sw || cerrado || reloj < tS + .1 || !ev) return; if (ev.tipo !== undefined) UI.poder = ev.tipo; const a = ev.punto || (Pci.on ? Pci.punto() : puntoPlato(ev)), err = reloj - tId, w = cualSw(UI.poder), c = F.contacto(a.x - x, a.y - y, err, at, nv, w, bor); if (c) { c.yaw *= lado(); if (!w) c.vel += 1.2 * c.q; else if (w > 1) Pci.hueco(c, x, y, at, nv, op.dado ? 0 : VIVO[cat()]); } tira(a, c, err); Pci.lectura({ a, x, y, err, w, ok: !!c, R: F.radio(at, nv, w) * bor, W: F.ventana(at, nv, w) * bor }); op.alSwing?.({ a, c, err }); };
    paso = (t, dt) => {
      const e = t - t0; if (Pci.on) { const u = (t - tS) / T_, f = Math.max(0, 1 - u * u) * ojo; Pci.tick(dt, { X: x, Y: y, vx: x - br.x * f, vy: y - br.y * f, u }); }
      if (op.remoto && !sw && !cerrado) { // lo que hizo el rival: si aún no llega, la bola lo espera en cámara lenta
        const R = op.remoto(); if (!R) ritmo = t > tP - .05 ? 0 : t > tP - .17 ? .08 : 1; else { if (ritmo < .2) ritmo = 1; if (!R.a) cerrado = true; else if (t >= tId + R.e) tira(V(R.a[0], R.a[1], 0), R.c, R.e); }
      }
      if (op.alPasar && !sw && !cerrado && t > tId + F.ventana(at, nv, Pci.on ? 2 : UI.poder) * bor + .012) { cerrado = true; toque = null; op.alPasar(); }
      if (!sw && t > iC && !paso1) { paso1 = true; yo.anim(cg, { mezcla: dc ? .18 : .14 }); } if (dc && paso1 && !sw?.ya && yo.act === cg && yo.t >= al && tP - .13 - t > dc - al) yo.t = al + Math.sin((t - iC) * 6) * .012;
      if (sw && !sw.ya && t >= sw.ini) { sw.ya = true; const pt = sw.c ? obj : sw.a, d = lado() * pt.x + .98; yo.swing((d - .66) / .64, (pt.y - .42) / .86, SW0 + (t - sw.ini) * sw.vel, sw.vel, dc && yo.t < dc - .12 ? .10 : .07); }
      if (sw?.ya && yo.vel !== 1 && yo.t > Pel.clips.tc + .02) yo.vel = 1;
      if (t < tS) { b.visible = e > .3 || !!pit.o.pt; b.scale.setScalar(1.1); pit.mano('R', b.position); return; }
      if (!P0) { Fildeo.alerta(campo, pit); op.alSoltar?.(tipo); P0 = pit.mano('R').clone(); Juego.tray = { P: P0, bx: br.x, by: br.y, T: T_ }; b.visible = true; if (pit.act === cl) pit.t = Pel.ev(cl + '.suelta') + (t - tS); }
      const u = (t - tS) / T_; if ((op.remoto || rec?.g.visible && Mo.C.position.z < 0) && u > .42 && !sono && !(sw?.c)) Receptor.va(x + (x - P0.x) * .05, y - .02, 15);
      if (op.pega) { // la bola pegada: la ve encima y brinca; si es golpe, no le da tiempo
        if (!esq && !sw && t > tP - (op.pega > 1 ? .10 : .25)) { esq = paso1 = true; op.pega > 1 ? (Gesto.hace(yo, 'pelotazo', { mezcla: .07 }), yo.puno = [.4, 1], yo.mira = null, yo.gestoFijo = [.35, 0]) : yo.anim('esquiva', { mezcla: .08 }); ritmo = .42; } if (esq && ritmo < 1 && t > tP + .10) { ritmo = 1; if (op.pega < 2) Son.uy(); }
        if (op.pega > 1 && u > 1 && !sono && !sw) { sono = true; b.visible = false; Fx.estela(false); Fx.chispas(b.position, 8, ['#fff', '#d8c9a8'], 2.4, 2); Son.toca('flojo', .9, { vel: .62 }); try { navigator.vibrate?.(60); } catch {} }
      }
      if (sw?.c && t >= sw.tC) { const q_ = sw.c.q; Son.batazo(q_); try { navigator.vibrate?.(q_ > .8 ? 40 : 18); } catch {} if (!op.remoto) Control.vibra(.25 + q_ * .75, .3 + q_ * .5, 90 + q_ * 190); Cr.prende(yo); Fx.chispas(b.position, 10 + q_ * 26 | 0, ['#fff', '#ffd23f', '#ff8a3a'], 5, 4); Cam.golpe = .05 + q_ * .09; if (q_ > .9) ritmo = .22, setTimeout(() => { ritmo = 1; }, 150); Receptor.suelta(); return sale({ res: 'contacto', c: sw.c, err: sw.err, obj: b.position.clone().setZ(0) }); }
      const s = Math.min(u, 1.12); b.position.set(lerp(P0.x, x - br.x, s) + br.x * s * s, lerp(P0.y, y - br.y, s) + br.y * s * s + 4 * s * (1 - s) * .30 * T_, lerp(P0.z, 0, s)); b.rotation.x -= dt * 26; b.scale.setScalar(lerp(1.75, 1.25, clamp(s))); Fx.estela(true, b.position, '#ffffff', .42, .026, .16);
      const va = t < tId + .05 && !sw && !op.remoto && (Ajustes.aro !== false || !Pci.on) ? Dif.aro(DZ, u) : 0; if (va > .02) { const f = Math.max(0, 1 - u * u) * ojo, r = .085 + clamp((tId - t) / (tId - tS)) * .5; Fx.verAro(true, x - br.x * f, y - br.y * f, r, (.45 + .55 * clamp(u * 1.4)) * va, Pci.on ? Pci.aro(t > tId - .10) : t > tId - .10 ? '#ffffff' : '#ffd21a'); } else Fx.verAro(false);
      if (u > 1.08 && !sono) { sono = true; Son.mascota(); op.alMascota?.(); b.visible = false; Fx.estela(false); Juego.prox0 = [x, y]; if (!sw && !esq && !(!op.remoto && Shuffle.pasa(x, y, Juego.prox?.canto === 'cantado'))) idleBate(); }
      if (t > tP + .55) { const canto = Juego.prox?.canto; if (op.remoto) sale({ res: op.remoto().res, err: sw?.err }); else if (sw) sale({ res: 'abanico', err: sw.err, lejos: Math.abs(sw.err) <= F.ventana(at, nv, UI.poder) }); else sale({ res: op.pega > 1 && !op.dado ? 'golpeado' : canto || 'bola' }); if (!op.remoto) Monte.vuelve(.85); }
    };
  });
}

/* ---------- El pitcher entre lanzamiento y lanzamiento: reta al bateador, camina para atrás sin quitarle la vista y se agacha a pedir la seña ---------- */
const altoLoma = (x, z) => { const r = Math.hypot(x, z + 18.44); return pit && pit.base0.y < .2 ? .10 * (1 - smooth((r - .5) / 1.9)) : .254 * (1 - smooth((r - .85) / 1.89)); };
const Monte = {
  de: () => pit?.o.pt && pit.g.visible ? pit : null, planta: p => p.asienta(altoLoma),
  corre(p, clip, f) { p.va = dt => { if (p.act !== clip) p.va = null; else f(dt); }; }, // si otra escena lo pone a hacer otra cosa, esto se apaga solo
  ojo: () => yo ? V(yo.g.position.x, 1.62, yo.g.position.z) : V(0, 1.6, 0),
  reta(clip = 'reta1') { const p = this.de(); if (!p) return; this.planta(p); p.anim(clip, { mezcla: .24 }); p.mira = this.ojo(); this.corre(p, clip, dt => { girar(p, Math.atan2(p.mira.x - p.g.position.x, p.mira.z - p.g.position.z), dt, 5); if (p.t > Pel.dur(clip) - .12) this.vuelve(1.15); }); },
  vuelve(seg = 1.15) { // de frente al bateador, derechito para atrás hasta la goma
    const p = this.de(); if (!p) return; this.planta(p); const c = p.casa, g = p.g.position, D0 = Math.hypot(g.x - c.x, g.z - c.z); if (D0 < .15) return this.goma(p); const a = Math.atan2(g.x - c.x, g.z - c.z), v = clamp(D0 / seg, .9, 2.6);
    p.anim('atras1', { ciclo: true, mezcla: .22, vel: v / Pel.vel('atras1') }); p.mira = this.ojo(); this.corre(p, 'atras1', dt => { const x = c.x - g.x, z = c.z - g.z, D = Math.hypot(x, z); girar(p, a, dt, 6); if (D < .04) return this.goma(p); const q = Math.min(1, v * dt / D); g.x += x * q; g.z += z * q; g.y = altoLoma(g.x, g.z); });
  },
  goma(p = this.de()) { if (!p) return; p.g.position.copy(p.casa); p.mira = null; p.anim('mira1', { ciclo: true, mezcla: p.act === 'set' && p.t < .06 ? 0 : .4 }); this.corre(p, 'mira1', dt => { girar(p, 0, dt, 7); if (AL && !AL.mio) { const b = Fx.bola; b.visible = true; b.scale.setScalar(1.1); p.mano('R', b.position); } }); }, // con la bola escondida en la espalda
  espera() { const p = this.de(); if (!p || p.va) return; /^lanza/.test(p.act) ? this.vuelve() : this.goma(p); },
  junta() { const p = this.de(); if (!p) return; if (p.act !== 'mira1' && p.act !== 'set') this.planta(p); p.mira = null; p.anim('set1', { ciclo: true, mezcla: .3 }); this.corre(p, 'set1', dt => { const k = 1 - Math.exp(-11 * dt); p.g.position.lerp(p.casa, k); girar(p, 0, dt, 12); if (AL && !AL.mio) { Fx.bola.visible = true; p.mano('R', Fx.bola.position); } }); }, // manos al pecho: ya escogió
  poncha() { const p = this.de(); if (!p) return false; this.planta(p); p.anim('vuelta1', { mezcla: .15 }); p.mira = null; let cae = false; this.corre(p, 'vuelta1', dt => { if (p.t > 1.2) girar(p, 0, dt, 4); if (!cae && p.t > Pel.ev('vuelta1.cae')) { cae = true; Fx.polvo(p.g.position, 8, .9); Est.animo = Math.max(Est.animo, 1.4); } }); return true; }, // patada, vuelta entera y se le queda mirando
  falta: (seg, min) => pit?.act === 'vuelta1' ? Math.max(min, seg - pit.t) : min, // cuánto esperar para no cortarle la vuelta
};

/* ---------- Jugada: fildeo, tiros, corredores y cámara ---------- */
const CUBRE = { 1: [1, 0], 2: [3, 2], 3: [4, 3], 4: [8, 0] };
// El bate suelto es una vara: vuela, cae por una punta, rebota y se acuesta. c: centro de peso; d: hacia el barril; w: giro
const YB = V(0, 1, 0), KNOB = .53, BARRIL = .33;
function sueltaBate(v, w) {
  if (!yo.bate || !yo.lleva) return null; yo.bb.updateWorldMatrix(true, false); const a = V().applyMatrix4(yo.bb.matrixWorld), d = V(0, 1, 0).applyMatrix4(yo.bb.matrixWorld).sub(a).normalize(), m = yo.lanzaBate(Mo.S); if (!m) return null;
  return bateSuelto = { m, c: a.addScaledVector(d, KNOB), d, v, w, ya: false, quieto: 0 };
}
const rB = V(), qB = new THREE.Quaternion();
function vuelaBate(dt) {
  const B = bateSuelto; if (!B || B.quieto > .4) return; const n = Math.max(1, Math.ceil(dt / .006)), h = dt / n;
  for (let i = 0; i < n; i++) {
    B.v.y -= 9.8 * h; B.c.addScaledVector(B.v, h); const g = B.w.length(); if (g > .01) B.d.applyQuaternion(qB.setFromAxisAngle(rB.copy(B.w).divideScalar(g), g * h)).normalize();
    for (const [l, al] of [[-KNOB, .018], [BARRIL, .034]]) { const y = B.c.y + B.d.y * l; if (y >= al) continue; B.c.y += al - y; const rx = B.d.x * l, rz = B.d.z * l, u = B.v.y + B.w.z * rx - B.w.x * rz; if (u < 0) { if (!B.ya && u < -1.5) { B.ya = true; Son.bote(1); Son.toca('flojo', .25, { vel: 1.5 }); Fx.polvo(rB.copy(B.c).setY(.05), 6, .7); } const im = -(u < -9 ? 1.2 : u < -.7 ? 1.38 : 1) * u / (1 + (rx * rx + rz * rz) / .062); B.v.y += im; B.w.x -= rz * im / .062; B.w.z += rx * im / .062; B.v.x *= .86; B.v.z *= .86; B.w.multiplyScalar(.93); } }
  }
  B.quieto = B.v.length() + B.w.length() < .5 && B.c.y < .06 ? B.quieto + dt : 0; B.m.position.copy(B.c).addScaledVector(B.d, -KNOB); B.m.quaternion.setFromUnitVectors(YB, B.d);
}
function soltarBate() { sueltaBate(V(-.8 * lado(), .35, .55), V(1.8, 0, 1.6)); }
function animarJugada(j, velC, derbi) {
  Tele.nitido(); Fildeo.arma(); for (const m of campo) m.alcance = null;
  return new Promise(fin => {
    const tr = j.tr, t0 = reloj, pts = tr.pts, b = Fx.bola; Fx.zona.visible = false; const cE = j.tipo === 'hr' ? '#ffcf3a' : '#ffffff'; b.visible = true; if (rec) { rec.anim('parado', { ciclo: true, mezcla: .5 }); amp.anim('parado', { ciclo: true, mezcla: .5 }); }
    if (/^lanza/.test(pit?.act)) Monte.planta(pit); const f = j.f === undefined ? null : campo[j.f], tiros = []; let dur = 0;
    if (f) { let t = j.t + j.pase - .1, de = j.p, quien = f; for (const q of j.tiros) { const a = BASES[q].clone().setY(1.15), d = de.distanceTo(a), op = CUBRE[q].map(n => n === 8 ? rec : campo[n]).filter(m => m && m !== f), rc = op[0]; tiros.push({ t, de: de.clone().setY(1.7), a, dur: d / TIRO, quien, rc, base: q }); t += d / TIRO + .62; de = a; quien = rc; } dur = tiros.length ? t : j.t + 1.1; }
    const nC = j.tipo === 'hit' ? j.n : 1, tC = j.tipo === 'hit' ? F.tBase(j.n, velC) : 0, tHR = tr.cruce * DT;
    if (j.tipo === 'hit') dur = Math.min(Math.max(dur, tC) + 1.5, 12.5); if (j.tipo === 'foul') dur = Math.min(2.0, pts.length * DT); if (j.tipo === 'hr') dur = Math.min(tHR + 1.55, 7.4); if (derbi && j.tipo !== 'hr') dur = Math.min((tr.bote > 0 ? tr.bote : 200) * DT + .7, 5.4); dur = dur || 3;
    // el que va por la bola se coloca un poco detrás de ella
    let meta = null, cl = null; if (f) { f.ini = f.g.position.clone(); cl = Fildeo.escoge(j.p.y, j.aire, Fildeo.lado(f, f.ini, j.p)); meta = Fildeo.sitio(f, cl, j.p); }
    yo.sale = null; const ad = Adios.es(yo), cP = ad ? 'adios' : (!AL || AL.mio) && !Du.on && G?.yo?.perreo === 5 ? 'admira' : 'perreo'; let ret = false, bi = false, agarro = false, golpeMuro = false, son1 = false, fuera = false; const corridos = corr.map(m => ({ m, mv: j.movs.find(v => v[0] === m.base), s: m.base + 2.8 / 27.4, ini: m.g.position.clone() }));
    let sYo = 0, tv = AL && !AL.mio ? 1 : 0; const cBola = V().copy(b.position); let camK = 0; toque = () => { if (reloj - t0 > .5) ritmo = 2.6; };
    paso = (_, dt) => {
      const t = reloj - t0, i = t / DT; let q = null; if (rec && !rec.g.visible && t > .8 && Mo.C.position.y > 3) verReceptor(true); for (const w of tiros) if (t >= w.t) q = w;
      // bola
      if (q) { const u = (t - q.t) / q.dur; if (u < 1) { b.position.lerpVectors(q.de, q.a, u); b.position.y += 4 * u * (1 - u) * Math.min(4, q.dur * q.dur * 1.3); b.visible = true; } else { if (!q.llego) { q.llego = 1; Son.mascota(); if (j.tipo === 'rodado') { Fx.polvo(BASES[q.base], 6, .8); if (q === tiros[tiros.length - 1]) j.alOut?.(); } } q.rc?.mano('L', b.position); } }
      else if (f && t >= j.t && !derbi) { if (!agarro) { agarro = true; Son.mascota(); if (j.tipo === 'elevado') j.alOut?.(); } const w = tiros[0]; Fildeo.lleva = [f, w && t > w.t - .55 ? 'R' : 'L']; }
      else { const a = Math.min(i | 0, pts.length - 1), e = Math.min(a + 1, pts.length - 1); b.position.lerpVectors(pts[a], pts[e], clamp(i - a)); b.rotation.x -= dt * 30; if (tr.bote > 0 && i > tr.bote && !bi) { bi = true; if (j.tipo !== 'hr') { Son.bote(); Fx.polvo(pts[tr.bote], 7, .8, Math.hypot(pts[tr.bote].x, pts[tr.bote].z) > 46 ? '#76805a' : '#a07a58'); } } if (tr.muro > 0 && i > tr.muro && !golpeMuro) { golpeMuro = true; Son.bote(1); } if (j.tipo === 'hr' && i > tr.cruce) { const r = Math.hypot(b.position.x, b.position.z) - Est.radio(Math.atan2(b.position.x, -b.position.z)); if (b.position.y < Math.max(1.2, 2.6 + (r - 2.2) * .5)) { b.visible = false; if (!fuera) { fuera = true; Est.animo = 1.6; } } } }
      const dc = Mo.C.position.distanceTo(b.position); b.scale.setScalar(Math.max(1.3, dc * (q || agarro ? .05 : .068))); if (!agarro && !q && b.visible && (j.tipo === 'hr' ? b.position.y > Fx.ALTA : Fx.sube(b.position))) Fx.estela(true, b.position, cE, j.tipo === 'hr' ? 1.35 : .8, j.tipo === 'hr' ? .085 : .055, j.tipo === 'hr' ? .7 : .42); else Fx.estela(false);
      // defensa
      if (derbi) for (const m of campo) if (m !== pit) girar(m, Math.atan2(b.position.x - m.g.position.x, b.position.z - m.g.position.z), dt, 4);
      if (!derbi) for (let n = 0; n < campo.length; n++) { const m = campo[n]; if (m === f) continue; const cub = tiros.find(w => w.rc === m); if (cub) { const B = BASES[cub.base], ox = clamp(cub.de.x - B.x, -1, 1) * .4, oz = clamp(cub.de.z - B.z, -1, 1) * .4; if (t > .3 && ir(m, B.x + ox, B.z + oz, 6.4, dt)) { const mia = tiros.find(w => w.quien === m); if (mia && t > mia.t - .40) { girar(m, Math.atan2(mia.a.x - m.g.position.x, mia.a.z - m.g.position.z), dt, 16); m.anim('tira', { mezcla: .1 }); } else { girar(m, Math.atan2(cub.de.x - m.g.position.x, cub.de.z - m.g.position.z), dt); m.anim('listo', { ciclo: true, mezcla: .25 }); } } continue; } if (t > .45 && n > 4 && j.tipo !== 'foul' && t < 3.4 && f) { const h = V(j.p.x - m.casa.x, 0, j.p.z - m.casa.z), d = h.length(); if (d > 14) { h.divideScalar(d); ir(m, m.casa.x + h.x * Math.min(16, d - 10), m.casa.z + h.z * Math.min(16, d - 10), 4.6, dt); continue; } } if (m === pit) { const la = /^lanza/.test(pit.act); if (la && pit.t > Pel.dur(pit.act) - .3) pit.anim('parado', { ciclo: true, mezcla: .5 }); if (!la) girar(m, Math.atan2(b.position.x - m.g.position.x, b.position.z - m.g.position.z), dt, 4); continue; } girar(m, Math.atan2(b.position.x - m.g.position.x, b.position.z - m.g.position.z), dt, 5); m.anim('listo', { ciclo: true }); }
      if (f && !derbi) { const rea = j.f ? .38 : .62, D = V(meta.x - f.ini.x, 0, meta.z - f.ini.z).length(), lleg = Math.max(rea + .15, j.t - (j.aire && j.p.y > 1.25 ? .25 : .12)); if (t >= rea && t < j.t + .5 || agarro) { const u = clamp((t - rea) / (lleg - rea)), v = D / (lleg - rea) * (u < .7 ? 1.18 : 1.18 * (1 - u) / .3); f.g.position.lerpVectors(f.ini, meta, u < .7 ? u * 1.176 : 1 - 1.96 * (1 - u) * (1 - u)); if (!derbi && t < j.t + .3) Fildeo.guante(f, j.p, t, j.t, t > j.t ? j.t : null); const w = tiros.find(w => w.quien === f); if (w && t > w.t - .40) { girar(f, Math.atan2(w.a.x - f.g.position.x, w.a.z - f.g.position.z), dt, 16); f.anim('tira', { mezcla: .12 }); } else if (t > j.t - Pel.ev(cl + '.toca')) { girar(f, Math.atan2(-f.g.position.x, -f.g.position.z), dt, 13); if (f.act !== cl && f.act !== 'armado' && f.act !== 'tira') f.anim(cl, { t: Math.max(0, Pel.ev(cl + '.toca') - (j.t - t)), mezcla: .18 }); else if (f.act === cl && f.t > Pel.dur(cl) - .2 && w) f.anim('armado', { ciclo: true, mezcla: .25 }); } else if (v > .8 && u < 1) { girar(f, Math.atan2(meta.x - f.ini.x, meta.z - f.ini.z), dt); marcha(f, Math.max(2.4, v)); } else { girar(f, Math.atan2(b.position.x - f.g.position.x, b.position.z - f.g.position.z), dt); f.anim('listo', { ciclo: true }); } } }
      // corredores
      for (const c of corridos) { const { m, mv } = c; if (j.tipo === 'foul' || !mv) continue; const ini = j.sac ? j.t + .1 : .2; if (t < ini) continue; if (!m.sale) m.sale = { o: m.g.position.clone().sub(ruta(c.s, mv[1], V())), k: 0 }; if (c.s < mv[1]) { c.s = Math.min(mv[1], c.s + 7.4 / 27.4 * dt); correr(m, Math.min(c.s, 3.9999), mv[1], dt, 7.4); } else if (mv[1] === 4) { if (c.fin === undefined) c.fin = t; ir(m, -8, 5, 3, dt); } else m.anim('parado', { ciclo: true, mezcla: .3 }); }
      // bateador
      if (j.tipo === 'hr') { if (t > (ad ? Adios.DESDE : Remate.SIGUE) && yo.act !== cP) { yo.anim(cP, { t: 0, mezcla: ad ? .12 : .3 }); yo.puno = [1, ad ? .2 : .35]; } if (yo.act === cP) { yo.mira = b.position; const ve = Pel.ev(cP + '.mira') + .3; if (yo.t > ve) { yo.vel = 0; yo.t = ve + Math.sin(t * 2.4) * .06; } } }
      else if (!derbi && j.tipo !== 'foul') { if (t > Remate.SIGUE && !ret) { ret = true; soltarBate(j); yo.mira = null; yo.puno = [.45, .45]; yo.sale = { o: yo.g.position.clone(), k: 0 }; }
        if (ret) { const vR = j.tipo === 'hr' ? 4.0 : j.tipo === 'hit' ? (j.n * 27.4) / Math.max(1, tC - .05 - Remate.SIGUE) : velC, para = j.tipo === 'elevado' && t > j.t + .2; if (sYo < nC && !para) { sYo = Math.min(nC, sYo + vR / 27.4 * dt); correr(yo, Math.min(sYo, 3.9999), nC + (j.tipo === 'hr' ? 1 : 0), dt, vR); } else if (j.tipo === 'hit') { if (!son1) { son1 = true; if (j.n > 1) Fx.polvo(yo.g.position, 10, 1); } girar(yo, Math.atan2(Mo.C.position.x - yo.g.position.x, Mo.C.position.z - yo.g.position.z), dt, 5); AL && !AL.mio ? yo.anim('parado', { ciclo: true, mezcla: .3 }) : Momento.base(yo, j.n, j); } else yo.anim('parado', { ciclo: true, mezcla: .4 }); } }
      // cámara
      const bp = b.position, lej = Math.hypot(bp.x, bp.z), fl = clamp(lej / 62); cBola.lerp(bp, 1 - Math.exp(-9 * dt));
      if (j.tipo === 'hit' && t > Math.max(tC + .1, dur - 1.6) && t > j.t + .3) { if (!camK) { camK = 1; const y = yo.g.position, h = V(y.x, 0, y.z + 19.4).normalize(); Cam.corte(V(y.x - h.x * 5.2 + 1.2, 1.35, y.z - h.z * 5.2 + 1.2), V(y.x, 1.12, y.z), 21); yo.mira = Mo.C.position; Tele.enfoca(5.2, 1.3, 1.3); Est.foco(y, 3.2); Est.animo = Math.max(Est.animo, 1); } }
      else if (tv && t < .2) { /* deja ver el contacto antes de cortar */ }
      else { Cam.vista = 0; if (tv) { tv = 0; Cam.vx = 0; Cam.corte(V(cBola.x * .4, 5, 11), V(cBola.x * .9, cBola.y * .8 + .3, cBola.z - 3), 24); verReceptor(false); } Cam.va_(V(cBola.x * .5, lerp(4.2, 17, fl) + Math.max(0, cBola.y - 12) * .35, lerp(Est.nombre === 'barrio' ? 8.3 : 10.6 /* en el play, por delante del poste de la malla */, cBola.z * .52 + 13, fl)), V(cBola.x * .93, cBola.y * .78 + .3, cBola.z * .97 - 3), lerp(24, 19.5, fl) * (f && j.tipo !== 'foul' ? lerp(1, j.f > 4 ? .56 : .74, smooth((t - j.t + 1.5) / 1.3) * (tiros.length ? 1 - smooth((t - tiros[0].t + .2) / .7) : 1)) : 1), t < .5 ? 5 : 3.6); Est.foco(V(cBola.x * .9, 0, cBola.z * .9), lerp(14, 24, fl)); }
      if (t > dur) { ritmo = 1; Tele.nitido(); toque = null; Fx.estela(false); b.visible = false; paso = null; yo.sale = null; corr.forEach(m => { m.sale = null; }); fin(); }
    };
  });
}
function limpiaBolas() { $('#lec').className = ''; Fx.estela(false); Fx.verAro(false); Fx.verMira(false); Pci.sal(true); Fx.bola.visible = false; Fx.zona.visible = false; }
function reponer(bases) { modo = 'juego'; ritmo = 1; Fx.corazones(false); Tele.limpia(); Momento.limpia(); $('#hud').classList.remove('baila'); limpiaBolas(); quitar(amigos); posDefensa(true); ponBate(); yo.sale = null; hacerCorredores(bases); Fx.zona.visible = true; camTurno(true); paso = () => {}; }

/* ---------- Presentación del estadio, estilo televisión ---------- */
function vuelo(h, seg = 7.5) {
  return new Promise(fin => {
    modo = 'juego'; limpiaBolas(); posDefensa(true); ponBate(); yo.mira = null; hacerCorredores([0, 0, 0, 0]); Cam.vista = 0; Cam.vx = 0; const barrio = Est.nombre === 'barrio', k = barrio ? .72 : 1, t0 = reloj; let listo = false;
    const P_ = [[56, 47, -166], [39, 34, -116], [27, 20, -77], [15, 9.2, -42], [6.4, 3.3, -16], [2.6, 1.75, -5.2]].map(p => V(p[0] * k * lado(), p[1] * (barrio ? .8 : 1), p[2] * k)), M_ = [[-14, 2, -30], [-12, 4, -20], [-8, 3, -10], [-4, 2, -4], [-1.6, 1.4, 0], [-1.1, 1.25, .5]].map(p => V(p[0] * lado(), p[1], p[2])), cp = new THREE.CatmullRomCurve3(P_), cm = new THREE.CatmullRomCurve3(M_), a = V(), b = V();
    const acaba = () => { if (listo) return; listo = true; toque = null; paso = null; Cam.k = 0; fin(); }; toque = () => { if (reloj - t0 > .5) acaba(); };
    Est.animo = .5;
    paso = () => { const u = (reloj - t0) / seg, e = u < 1 ? (1 - Math.pow(1 - u, 1.9)) : 1; cp.getPoint(e, a); cm.getPoint(e, b); if (u <= 0.02) Cam.corte(a, b, 30); Cam.va_(a, b, lerp(34, 24, e), 30); Est.foco(V(0, 0, -4), e > .75 ? 10 : 24); if (u > 1.06) acaba(); };
  });
}
function salirAlMenu() { sesion++; Detalles.limpia(); Derbi.limpia(); Son.gala = 0; Pci.sal(true); if (!Du.on) { AL = null; $('#lanza').hidden = true; $('#hud').className = ''; } Capa.limpia(); Juego.def = Juego.rob = null; $('#pod').hidden = false; $('#canto').className = ''; UI.pitch(''); UI.nota(''); UI.presenta(null); Son.timbre(false); Tele.limpia(); toque = null; paso = null; ritmo = 1; modo = 'menu'; Fx.limpia(); limpiarCampo(); esperas.length = 0; hacerYo(); camMenu(true); pizarraMenu(); Son.ambiente('menu'); }

/* ---------- Un cuadro del juego ---------- */
const _s = [];
const PIES = ['puntaL', 'puntaR'], _pie = V(); // la sombrita pegada a cada zapato
function cuadro(real) {
  const dt = Math.min(.05, real) * ritmo; reloj += dt; Mo.tiempo.value += dt; for (let i = esperas.length - 1; i >= 0; i--) if (reloj >= esperas[i].f) esperas.splice(i, 1)[0].r();
  paso?.(reloj, dt); Pci.apaga(dt); Detalles.tick(dt); Fildeo.envio(campo, pit); Shuffle.tick(dt); Abs.tick(dt); Receptor.tick(dt); pit?.va?.(dt); if (yo?.act === 'esquiva' && yo.t > Pel.dur('esquiva') - .1) idleBate(); if (yo?.act === 'pelotazo' && yo.t > Pel.dur('pelotazo') - .05) { yo.gestoFijo = null; if (AL && !AL.mio) idleBate(); } if (Momento.C.length) Momento.cae(dt); if (Derbi.D) Derbi.tick(dt); if (yo?.act === 'sw' && modo === 'juego' && yo.t > Remate.DUR - .03) yo.anim(Pel.guardia(yo), { ciclo: true, mezcla: .3 }); Adios.cuida(); const L = [yo, ...campo, rec, amp, ...corr, ...amigos]; _s.length = 0; for (const m of L) if (m && m.g.visible) { m.tick(dt); if (m.act === 'alerta' && m.t > 1.4) m.anim(Fx.zona.visible ? Fildeo.cual(campo.indexOf(m)) : 'listo', { ciclo: true, mezcla: .6 }); const p = m.g.position, a = m.g.rotation.y, q = m.pose.p, x = q[0] * m.g.scale.x, z = q[2]; _s.push([p.x + Math.cos(a) * x + Math.sin(a) * z, p.y, p.z - Math.sin(a) * x + Math.cos(a) * z, m === yo ? .55 : .62, .8]); if (m === yo || m === pit || m === rec || m === amp) for (const h of PIES) { m.hueso(h, _pie); const y0 = Math.max(0, p.y), al = _pie.y - y0 - .11; if (al < .16) _s.push([_pie.x, y0, _pie.z, .235 - Math.max(0, al) * .7, 1]); } } // la sombra sigue al cuerpo aunque el movimiento lo lleve lejos de su punto
  Fildeo.pega?.(); vuelaBate(dt);
  if (Fx.bola.visible) { const p = Fx.bola.position; _s.push([p.x, 0, p.z, Math.max(.10, Fx.bola.scale.x * .06), 1]); }
  Fx.sombras(_s); Fx.tick(dt); Est.tick(dt); Cam.tick(dt); Mo.pintar();
}
