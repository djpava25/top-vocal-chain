// Dirección de televisión: acercamientos con lente, cortinillas, rótulos y repeticiones.
const Tele = {};
{
  const enfoca = (d, margen = .6, fuerza = 1.5) => Mo.lente.set(d, margen, fuerza, 0), a = V(), b = V();
  Tele.nitido = () => { Mo.lente.z = 0; };
  Tele.enfoca = enfoca;
  // Una toma: f(t, u) pone la cámara en cada cuadro. Termina sola o cuando la persona toca
  const toma = (seg, ses, f) => new Promise(fin => {
    const t0 = reloj; let ya = false; const acaba = v => { if (ya) return; ya = true; if (paso === mio) paso = () => {}; toque = null; Tele.nitido(); fin(v); };
    const mio = (_, dt) => { if (ses !== sesion) return acaba(false); const t = reloj - t0; f(t, clamp(t / seg), dt); if (t >= seg) acaba(true); };
    paso = mio; toque = () => { if (reloj - t0 > .3) acaba(true); }; f(0, 0, 0);
  });
  const pone = (p0, p1, m0, m1, f, u, ya) => { a.lerpVectors(p0, p1, u); b.lerpVectors(m0, m1, u); Cam.corte(a, b, f); enfoca(a.distanceTo(b)); void ya; };

  Tele.toma = toma; Tele.pone = pone;
  /* ---------- Rótulo, cortinilla y sello ---------- */
  Tele.rotulo = (e, num, nombre, sub, datos = []) => { const r = $('#rotulo'); if (!e) { r.hidden = true; return; } r.style.cssText = colEq(e); r.innerHTML = `<b class="n">${esc(String(num))}</b><div class="t"><strong>${G && nombre === G.yo.nombre ? Cr.con(nombre, G.yo, 27) : esc(nombre)}</strong><span>${esc(sub)}</span></div>${datos.length ? `<div class="d">${datos.map(([v, t]) => `<div><b>${esc(String(v))}</b>${t}</div>`).join('')}</div>` : ''}`; r.hidden = true; void r.offsetWidth; r.hidden = false; };
  Tele.cortina = (e = colorMio()) => { const c = $('#cortina'); c.style.cssText = colEq(e); c.innerHTML = '<i></i><i></i><i></i>'; c.className = ''; void c.offsetWidth; c.className = 've'; Son.toca?.('abanico', .35); return espera(290); };
  Tele.limpia = () => { Tele.nitido(); Tele.rotulo(); $('#sello').hidden = true; $('#cortina').className = ''; };

  /* ---------- Tomas ---------- */
  const alto = () => Mo.w / Mo.h < 1;
  Tele.previa = ses => { // mientras lees la situación, la cámara está con tu pelotero
    if (!Ajustes.tele) return; const k = lado(), t0 = reloj, v = alto(); Fx.zona.visible = false; $('#hud').hidden = true; yo.mira = V(-.1 * k, 1.66, -6); Cam.vista = v ? .235 : 0; Cam.vx = v ? 0 : Math.min(.27, 227 / Mo.w);
    paso = () => { if (ses !== sesion) return; const u = Math.sin((reloj - t0) * .22) * .5 + .5; pone(V(-.05 * k, 1.60, -2.75), V(-.62 * k, 1.66, -2.55), V(-.90 * k, 1.47, .55), V(-.90 * k, 1.47, .55), v ? 27 : 30, u); Est.foco(V(-.9 * k, .9, .5), 2.4); };
  };
  Tele.lanzador = async (m, ses, seg = 1.9) => {
    if (!Ajustes.tele) return; const r = equipo(m.riv); Fx.zona.visible = false; $('#hud').hidden = true; Cam.vista = 0; Cam.vx = 0; pit.anim('set', { ciclo: true, mezcla: 0 });
    Tele.rotulo(r, pit.o.num, pit.o.apellido, `${pit.zurdo ? 'Zurdo, lanza' : 'Lanza'} por ${r.art} ${r.ap}`, [[NV[nivel()].mph, 'mph'], [m.lanz?.k ?? 0, 'K hoy']]);
    await toma(seg, ses, (t, u) => { pone(V(.98, 1.72, -14.1), V(.80, 1.74, -14.7), V(-.03, 1.56, -18.4), V(-.03, 1.57, -18.4), 18, u); Est.foco(V(0, 1, -18.4), 2.4); }); Tele.rotulo();
  };
  Tele.ponche = async ses => {
    if (!Ajustes.tele) return espera(1700); await espera(650); if (ses !== sesion) return; $('#hud').hidden = true; Fx.zona.visible = false; Cam.vista = 0; Cam.vx = 0; const k = lado(); pit.g.position.copy(pit.casa); pit.mira = null;
    if (pit.o.pt) { // el de la candela te lo celebra en la cara: patada, vuelta entera y se te queda mirando
      const al = alto(); pit.g.rotation.y = 0; pit.anim('vuelta1', { t: .10, mezcla: 0 }); let cae = false; await toma(2.5, ses, (t, u) => { if (!cae && pit.t > Pel.ev('vuelta1.cae')) { cae = true; Fx.polvo(pit.g.position, 8, .9); } pone(V(1.7, 1.30, -11.9), V(1.1, 1.42, -12.7), V(.05, 1.14, -18.1), V(-.05, 1.22, -18.1), al ? 27 : 24, u); Est.foco(V(0, 1, -18.2), 3); }); if (ses !== sesion) return;
    } else { pit.g.rotation.y = .35; pit.anim('celebra', { ciclo: true, t: .3, mezcla: 0 });
    await toma(1.5, ses, (t, u) => { pone(V(.7, 1.60, -14.9), V(.6, 1.62, -15.3), V(0, 1.42, -18.2), V(0, 1.44, -18.2), 25, u); Est.foco(V(0, 1, -18.3), 2.6); }); if (ses !== sesion) return; }
    yo.gestoFijo = [0, 0]; await Momento.ponchado(ses); yo.gestoFijo = null;
  };
  // Tu pitcher: de frente mientras lees cómo va la entrada, al abrir el juego, cuando poncha, cuando sale el mánager y cuando se va
  const cara = V(0, 1.86, -18.4), pecho = V(0, 1.55, -18.4);
  Tele.loma = ses => {
    paso = () => {}; if (!Ajustes.tele) return; const t0 = reloj, v = alto(); Fx.zona.visible = false; $('#hud').hidden = true; pit.g.position.copy(pit.casa); pit.g.rotation.y = 0; pit.anim('set', { ciclo: true, mezcla: 0 }); Cam.vista = v ? .235 : 0; Cam.vx = v ? 0 : Math.min(.27, 227 / Mo.w);
    paso = () => { if (ses !== sesion) return; const u = Math.sin((reloj - t0) * .22) * .5 + .5; pone(V(.62, 1.70, -15.2), V(-.42, 1.74, -15.0), cara, cara, v ? 25 : 28, u); Est.foco(V(0, 1, -18.4), 2.4); };
  };
  Tele.abridor = async (ses, e, sub, datos, seg = 2.6) => {
    if (!Ajustes.tele) return; Fx.zona.visible = false; $('#hud').hidden = true; $('#lanza').hidden = true; Cam.vista = 0; Cam.vx = 0; pit.g.rotation.y = 0; pit.anim('set', { ciclo: true, mezcla: 0 }); Tele.rotulo(e, G.yo.num, G.yo.nombre, sub, datos);
    await toma(seg, ses, (t, u) => { pone(V(1.0, 1.60, -14.3), V(.62, 1.66, -14.9), pecho, V(0, 1.66, -18.4), 24, u); Est.foco(V(0, 1, -18.4), 2.4); }); Tele.rotulo();
  };
  Tele.poncho = async (ses, n, largo) => { // largo: también se ve al que se va para la banca
    if (!Ajustes.tele) return espera(1500); await espera(Monte.falta(2.5, .56) * 1000); if (ses !== sesion) return; $('#hud').hidden = true; Fx.zona.visible = false; Cam.vista = 0; Cam.vx = 0; pit.g.position.copy(pit.casa); pit.mira = null; pit.g.rotation.y = .35; pit.anim('celebra', { ciclo: true, t: .3, mezcla: 0 });
    await toma(1.5, ses, (t, u) => { pone(V(.8, 1.66, -14.7), V(.62, 1.70, -15.2), V(0, 1.58, -18.3), V(0, 1.62, -18.3), 26, u); Est.foco(V(0, 1, -18.3), 2.6); }); if (ses !== sesion || !largo) return; await alBanco(ses); void n;
  };
  // El perreo del pitcher, visto desde atrás del árbitro: él se lo grita bajando de la loma, el bateador se le va encima y el receptor se mete en el medio
  const EMP = [[0, 0], [.55, .04], [.82, .24], [1.22, .80], [1.6, 1.34], [1.8, 1.44], [2.02, 1.54], [2.24, 1.48], [2.46, 1.56], [2.68, 1.50], [2.95, 1.44], [3.2, 1.46], [3.48, 1.54], [3.8, 1.34], [4.1, 1.14], [4.4, 1.04], [4.75, 1.0]], avance = t => { let i = 0; while (i < EMP.length - 2 && t > EMP[i + 1][0]) i++; const [a0, b0] = EMP[i], [a1, b1] = EMP[i + 1]; return lerp(b0, b1, clamp((t - a0) / (a1 - a0))); };
  Tele.batea = async (ses, n, narra) => { // con n en cero no grita: es que le dio con la bola
    const G0 = Pel.ev('batea.grito'), C = Pel.ev('batea.cada'), fin = n > 2 ? 4.7 : 3.6; let v = 0, dijo = false, bulla = false; const suena = () => { if (!dijo && n) { dijo = true; Son.batea(n); } }, narrar = () => { if (narra) { const f = narra; narra = null; f(); } };
    if (!Ajustes.tele || !rec) { await espera(420); if (ses !== sesion) return; suena(); for (let i = 0; i < n; i++) { UI.canto('¡Batea!', '', 'oro grito'); await espera(C * 1000); if (ses !== sesion) return; } narrar(); return espera(900); }
    await espera(Monte.falta(1.75, n ? .43 : .8) * 1000); if (ses !== sesion) return; $('#hud').hidden = true; limpiaBolas(); Cam.vista = 0; Cam.vx = 0; const al = alto(), k = lado(), ZP = -9.8, cla = al ? 'oro grito' : 'oro grito bajo';
    pit.g.position.set(0, 0, ZP); pit.g.rotation.y = 0; pit.anim('batea', { mezcla: 0 });
    const P0 = V(-.98 * k, 0, .35), d = V(-P0.x, 0, ZP - P0.z).normalize(), lat = V(.21 * k, 0, 0), en = t => P0.clone().addScaledVector(d, avance(t)); yo.g.position.copy(P0); yo.g.rotation.y = Math.atan2(d.x, d.z); yo.casco(true); sueltaBate(V(-1.5 * k, .9, .8), V(5, 0, 3 * k)); yo.anim('encara', { mezcla: 0 }); yo.puno = [.12, .2]; yo.mira = V(0, 1.75, ZP);
    verReceptor(true); const R0 = V(.24 * k, 0, 1.5), R1 = en(1.8).addScaledVector(d, .66).add(lat), A0 = V(.03 * k, 0, 3.05), A1 = V(.86 * k, 0, .9), cR = V(), cA = V(); rec.g.position.copy(R0); rec.g.rotation.y = Math.PI; rec.anim('cuclillas', { ciclo: true, mezcla: 0 }); amp.g.position.copy(A0); amp.g.rotation.y = Math.PI; amp.anim('sacado', { mezcla: 0 });
    const gira = (m, a, u) => { let q = a - m.g.rotation.y; q = Math.atan2(Math.sin(q), Math.cos(q)); m.g.rotation.y += q * u; };
    await toma(fin, ses, (t, u, dt) => {
      if (t >= G0 - .07) suena(); if (v < n && t >= G0 + C * v + .14) { v++; UI.canto('¡Batea!', '', cla); Est.animo = Math.max(Est.animo, 1.3); }
      // el receptor se para, corre y lo aguanta por el pecho
      const g = Math.min(1, dt * 9); if (t < .5) { if (t > .04) rec.anim('parado', { ciclo: true, mezcla: .38 }); } else if (t < 1.78) { rec.anim('trote', { ciclo: true, mezcla: .16 }); const w = (t - .5) / 1.28; cR.lerpVectors(R0, R1, w); rec.vel = R0.distanceTo(R1) / 1.28 / Pel.vel('trote'); rec.g.position.copy(cR); gira(rec, t < 1.5 ? Math.atan2(R1.x - R0.x, R1.z - R0.z) : Math.atan2(-d.x, -d.z), g); } else { rec.anim('aguanta', { ciclo: true, mezcla: .2 }); const p = en(t); cR.copy(p).addScaledVector(d, .66).add(lat); rec.g.position.lerp(cR, Math.min(1, dt * 14)); gira(rec, Math.atan2(p.x - cR.x, p.z - cR.z), g); if (!bulla) { bulla = true; Son.grito(.7); } }
      // el árbitro canta el ponche, camina y abre los brazos
      if (t > 1.2 && t < 2.25) { amp.anim('trote', { ciclo: true, mezcla: .22 }); amp.vel = A0.distanceTo(A1) / 1.05 / Pel.vel('trote'); amp.g.position.lerpVectors(A0, A1, (t - 1.2) / 1.05); gira(amp, Math.atan2(A1.x - A0.x, A1.z - A0.z), g); } else if (t >= 2.25) { amp.anim('quieto', { mezcla: .2 }); gira(amp, Math.atan2(-.85 * k - A1.x, -1.9 - A1.z), g * .7); }
      if (t > G0 + C * n + .12) narrar(); a.lerpVectors(V(.52 * k, 3.05, 15), V(.34 * k, 2.9, 14), u); b.lerpVectors(V(-.05 * k, al ? 1.16 : 1.02, -1), V(-.13 * k, al ? 1.12 : 1.0, -1.4), u); Cam.corte(a, b, al ? 10.4 : 11.2); Tele.nitido(); Est.foco(V(0, 0, -4.6), 10.5);
    });
    if (ses !== sesion) return; narrar(); yo.mira = null; pit.g.position.copy(pit.casa);
  };
  // La pegada: el bateador se para derecho y se le queda mirando, y el pitcher no le baja la vista
  Tele.pegada = async ses => {
    await espera(320); if (ses !== sesion) return; $('#hud').hidden = $('#lanza').hidden = true; $('#canto').className = ''; UI.pitch(''); limpiaBolas(); Cam.vista = 0; Cam.vx = 0; const k = lado(), al = alto(); yo.anim('esquiva', { t: .74, mezcla: 0, igual: true }); yo.mira = V(0, 1.85, -18.4); yo.gestoFijo = [.12, 0];
    await toma(1.75, ses, (t, u) => { pone(V(.10 * k, 1.42, -3.3), V(-.30 * k, 1.52, -2.7), V(-1.46 * k, 1.24, .5), V(-1.44 * k, 1.36, .5), al ? 24 : 21, u); Est.foco(V(-1.4 * k, .9, .5), 2.6); }); yo.gestoFijo = null; if (ses !== sesion) return;
    pit.va = null; pit.g.position.copy(pit.casa); pit.g.rotation.y = 0; pit.mira = V(-1.4 * k, 1.6, .5); pit.anim(pit.o.pt ? 'reta1' : 'parado', { t: .36, ciclo: !pit.o.pt, mezcla: 0 });
    await toma(1.7, ses, (t, u) => { pone(V(1.25, 1.40, -13.4), V(.85, 1.50, -14.0), V(.04, 1.30, -18.1), V(0, 1.40, -18.1), al ? 26 : 21, u); Est.foco(V(0, 1, -18.1), 2.6); }); pit.mira = null;
  };
  const alBanco = async ses => { // el que se ponchó, para la banca
    const k = lado(); yo.mira = null; yo.anim('parado', { ciclo: true, mezcla: 0 }); yo.g.rotation.y = 2.5 * k; yo.gestoFijo = [0, 0]; await toma(1.3, ses, (t, u) => { pone(V(.55 * k, 1.58, -2.5), V(.35 * k, 1.60, -2.2), V(-.95 * k, 1.50, .6), V(-.95 * k, 1.52, .6), 24, u); Est.foco(V(-.95 * k, .9, .6), 2.4); }); yo.gestoFijo = null;
  };
  Tele.lamento = async ses => { // le dieron el jonrón: tu pitcher se queda mirando para atrás
    if (!Ajustes.tele) return; limpiaBolas(); $('#hud').hidden = true; Cam.vista = 0; Cam.vx = 0; pit.g.position.copy(pit.casa); pit.g.rotation.y = 2.5; pit.anim('parado', { ciclo: true, t: .6, mezcla: 0 });
    await toma(1.9, ses, (t, u) => { pit.g.rotation.y = lerp(2.5, .7, smooth((t - .75) / .8)); pone(V(1.9, 1.62, -15.2), V(1.6, 1.66, -15.5), V(0, 1.62, -18.35), V(0, 1.62, -18.35), 25, u); Est.foco(V(0, 1, -18.4), 2.6); }); pit.g.rotation.y = 0;
  };
  Tele.visita = ses => { // el mánager en la lomita, de espaldas a la cámara a medias
    paso = () => {}; const de = colorG(), U = uniforme(de, G.partido?.casa), m = Pel.crear(conTexto({ ...U, tipo: 'npc', cara: 6, barba: 2, num: '44', apellido: '', gordo: .035, sinGuante: 1, chico: 1 })), t0 = reloj, v = alto(); limpiaBolas(); $('#hud').hidden = true; m.g.position.set(.52, .22, -17.55); m.g.rotation.y = Math.atan2(-.52, -.85); m.anim('parado', { ciclo: true, mezcla: 0 }); Mo.S.add(m.g); amigos.push(m); pit.g.rotation.y = .5; pit.anim('parado', { ciclo: true, mezcla: 0 }); Cam.vista = v ? .20 : 0; Cam.vx = v ? 0 : Math.min(.27, 227 / Mo.w);
    paso = () => { if (ses !== sesion) return; const u = Math.sin((reloj - t0) * .2) * .5 + .5; pone(V(-1.9, 1.72, -14.9), V(-1.5, 1.76, -14.7), V(.22, 1.70, -18.0), V(.22, 1.70, -18.0), v ? 30 : 32, u); Est.foco(V(.2, 1, -18), 2.8); };
  };
  Tele.salida = async (ses, e, datos, bien, seg = 3) => {
    if (!Ajustes.tele) { UI.canto(bien ? 'Gran salida' : 'Sales del juego', ''); return espera(1500); } quitar(amigos); Fx.zona.visible = false; $('#hud').hidden = true; Cam.vista = 0; Cam.vx = 0; const P0 = V(-1.2, 0, -16.6), d = V(-.86, 0, .5); pit.g.position.copy(P0); pit.g.rotation.y = Math.atan2(d.x, d.z); pit.anim('camina', { ciclo: true, mezcla: 0 }); pit.vel = 1.05 / Pel.vel('camina'); Tele.rotulo(e, G.yo.num, G.yo.nombre, bien ? 'Lo despiden de pie' : 'Sale del juego', datos); if (bien) Est.animo = Math.max(Est.animo, 1.5);
    await toma(seg, ses, (t, u, dt) => { const p = pit.g.position; p.addScaledVector(d, 1.05 * dt); pone(V(p.x - 3.1, 1.5, p.z + 2.9), V(p.x - 3.0, 1.55, p.z + 2.7), V(p.x, 1.38, p.z), V(p.x, 1.42, p.z), 27, u); Est.foco(V(p.x, .9, p.z), 3); }); pit.vel = 1; pit.g.position.copy(pit.casa); Tele.rotulo();
  };
  Tele.publico = async (ses, seg = 1.7) => {
    if (!Ajustes.tele || Est.nombre === 'barrio' || Est.nombre === 'academia') return; const s = rnd() < .5 ? -1 : 1; Cam.vista = 0; Cam.vx = 0; $('#hud').hidden = true; Est.animo = Math.max(Est.animo, 1.4);
    await toma(seg, ses, (t, u) => { a.lerpVectors(V(-1.5 * s, 2.0, 1), V(-2.4 * s, 2.2, 3), u); b.lerpVectors(V(-13 * s, 4.9, 19), V(-14.5 * s, 5.2, 18), u); Cam.corte(a, b, 25); Tele.nitido(); Est.foco(V(0, 0, 0), 12); });
  };
  // El batazo otra vez, en cámara lenta y desde el lado de primera
  Tele.repeticion = async (j, r, ses) => {
    if (!Ajustes.tele || Est.nombre === 'barrio' || Est.nombre === 'academia') return; await Tele.cortina(); if (ses !== sesion) return; const k = lado(), o = r.obj, d = k * o.x + .98, pts = j.tr.pts, bo = Fx.bola, TC = .30, ad = j.tipo === 'hr' && Adios.es(yo), FIN = ad ? 1.75 : 1.3;
    UI.canto('', ''); $('#canto').className = ''; UI.pitch(''); $('#hud').hidden = true; $('#sello').hidden = false; Cam.vista = 0; Cam.vx = 0; limpiaBolas(); Tele.rotulo(colorMio(), G.yo.num, G.yo.nombre, j.tipo === 'hr' ? 'Jonrón' : ['', 'Sencillo', 'Doblete', 'Triple'][j.n], [[Math.round(r.c.vel * 2.237), 'mph de salida'], [Math.round(r.c.la) + '°', 'de ángulo'], [Math.round(j.tr.dist * 3.28), 'pies']]); quitar(corr); campo.forEach(m => { if (m !== pit) { m.g.position.copy(m.casa); mirarA(m, 0, 0); m.anim('listo', { ciclo: true, mezcla: 0 }); } }); ponBate(); yo.mira = null; yo.anim(Pel.carga(yo), { mezcla: 0, t: yo.o.bt ? Pel.dur(Pel.carga(yo)) - .16 : .42 }); pit.g.position.copy(pit.casa); pit.g.rotation.y = 0; pit.anim('lanza', { t: Pel.ev('lanza.suelta') + .12, mezcla: 0 }); verReceptor(false);
    await espera(1); const t0 = reloj; let sw = false, son = false, ya = false, tocado = false, va = 0; ritmo = .24;
    await new Promise(fin => { const acaba = () => { if (ya) return; ya = true; ritmo = 1; paso = () => {}; toque = null; Tele.nitido(); fin(); }; toque = () => { if (reloj - t0 > .06) { tocado = true; acaba(); } };
      paso = (_, dt) => { if (ses !== sesion) return acaba(); const t = reloj - t0 - TC; if (!sw && t >= -(Pel.clips.tc - SW0)) { sw = true; yo.swing((d - .66) / .64, (o.y - .42) / .86, SW0, 1, .06); }
        bo.visible = true; bo.scale.setScalar(1.05); if (t < 0) bo.position.set(o.x, o.y - t * 1.6, t * 37); else { if (!son) { son = true; Son.batazo(.8); Fx.chispas(o, 14, ['#fff', '#ffd23f', '#ff8a3a'], 4, 3.4); } const i = t / DT, q = Math.min(i | 0, pts.length - 2); bo.position.lerpVectors(pts[q], pts[q + 1], clamp(i - q)); } bo.rotation.x -= dt * 22; Fx.estela(true, bo.position, '#ffffff', .5, .03, .18);
        if (t > .34) ritmo = .5; if (ad) { if (t > Adios.DESDE && !va) { va = 1; yo.anim('adios', { mezcla: .12 }); yo.puno = [1, .2]; yo.mira = bo.position; } } else if (t > Remate.SIGUE) { if (!va) { va = 1; soltarBate(); yo.mira = null; yo.puno = [.45, .45]; yo.anim(j.tipo === 'hr' ? 'trote' : 'corre', { ciclo: true, mezcla: .34, vel: j.tipo === 'hr' ? 1 : .8 }); } const p = yo.g.position, h = V(19.4 - p.x, 0, -19.4 - p.z).normalize(), r = (j.tipo === 'hr' ? 2.6 : 5) * smooth(clamp((t - Remate.SIGUE) / .5)); girar(yo, Math.atan2(h.x, h.z), dt, 7); p.addScaledVector(h, r * dt); }
        const u = clamp((t + TC) / (TC + FIN)), sg = smooth(clamp((t - Remate.SIGUE) / .7)), mx = (yo.g.position.x + .98 * k) * sg * .8, mz = (yo.g.position.z - .62) * sg * .8; pone(V(2.75 * k, 1.02, -1.75), V(2.35 * k, 1.12, -2.05), V(-.52 * k + mx, 1.06, .30 + mz), V(-.55 * k + mx, ad ? 1.24 : 1.16, .20 + mz), (alto() ? 31 : 34) + 5 * sg, u); Est.foco(V(-.6 * k + mx, .8, .3 + mz), 3.2); if (t > FIN) acaba(); }; });
    Fx.estela(false); bo.visible = false; if (ses !== sesion) return;
    if (j.tipo === 'hr' && ultP === 6 && !tocado) { await Fiesta.otraVez(ses); if (ses !== sesion) return; }
    else if (j.tipo === 'hr' && ultP > 7 && !tocado) { await Perreo.otraVez(ses, ultP); if (ses !== sesion) return; }
    else if (j.tipo === 'hr' && ultP && ultP !== 4 && !(ad && ultP === 5) && !tocado) { // y el perreo otra vez, desde el lado de primera
      const g = ultP === 2 || ultP === 5 || ultP === 7 ? ultP : 1, cl = CLP[g] || 'perreo', S = Pel.ev(cl + '.suelta'); let su = false; Tele.rotulo(); recogerBate(); yo.g.position.set(-.98 * k, 0, .62); yo.g.rotation.y = Math.PI / 2 * k; yo.puno = [1, .35]; yo.mira = null; yo.anim(cl, { t: S - .60, mezcla: 0, igual: true }); yo.vel = 1; verReceptor(true); rec?.anim('parado', { ciclo: true, mezcla: 0 }); amp?.anim('parado', { ciclo: true, mezcla: 0 }); ritmo = .5; const v = alto();
      await toma(1.18, ses, (t, u) => { if (!su && yo.t >= S) { su = true; tirabate(g, k); yo.puno = [.35, .35]; } const b = su && bateSuelto && g < 2 ? clamp((bateSuelto.c.y - 1.5) / 2.2) : 0; pone(V(5.4 * k, 1.25, -.7), V(5.2 * k, 1.2, -.9), V(-.98 * k, 1.12 + b * .75, -.12 - b * .35), V(-.98 * k, 1.12 + b * .75, -.12 - b * .35), (v ? 23 : 21) + b * 9, u); Est.foco(V(-1 * k, .9, .2), 3.4); }); ritmo = 1; if (ses !== sesion) return;
    }
    await Tele.cortina(); $('#sello').hidden = true; Tele.rotulo();
  };
  // Los buscones detrás del home, con libreta y cronómetro, antes de la prueba
  Tele.buscones = async ses => {
    limpiarCampo(); const R = ['#efece2', '#2c4a7a', '#7a2f28', '#3d5a45', '#c9b48a'], G_ = ['#22314f', '#b9b29d', '#1c1c1e', '#8a2f26', '#2f4d3a'], L = [[-2.1, 5.9, .35], [-.75, 6.3, .1], [.55, 6.0, -.12], [1.9, 6.4, -.3], [3.0, 5.7, -.5]]; L.forEach(([x, z, r], i) => { const m = Pel.crear(conTexto({ tipo: 'npc', cara: [6, 11, 4, 9, 2][i], barba: [2, 0, 3, 1, 0][i], camisa: R[i], pantalon: ['#b9ad92', '#3a3f4a', '#8d8672', '#2b2f38', '#a39a82'][i], ribete: R[i], franja: 0, letra: '#0000', borde: '#0000', gorra: G_[i], visera: G_[i], gLetra: '#0000', gBorde: '#0000', ini: '', num: '', apellido: '', pecho: '', gordo: [.03, 0, .035, .01, .02][i], sinGuante: 1, chico: 1 })); m.g.position.set(x, 0, z); m.g.rotation.y = Math.PI + r; m.anim('parado', { ciclo: true, t: rnd(2), mezcla: 0 }); Mo.S.add(m.g); amigos.push(m); });
    yo.g.visible = true; yo.g.position.set(-14, 0, -16); Fx.zona.visible = false; $('#hud').hidden = true; Cam.vista = 0; Cam.vx = 0; Son.habla(['p_intro', 'c_prueba'], { dura: 7 }); const e = $('#cintillo'); e.innerHTML = `<div class="lugar"><b>Día de prueba</b><span>Seis organizaciones · un solo chance</span></div><p>${segun('60 yardas y diez lanzamientos', 'El radar y diez tiros al guante')}</p>`; e.hidden = false;
    await toma(5.4, ses, (t, u) => { pone(V(-1.9 + u * 3.4, 1.55, 1.9), V(-1.9 + u * 3.4, 1.55, 1.9), V(-1.1 + u * 2.6, 1.34, 6.1), V(-1.1 + u * 2.6, 1.34, 6.1), alto() ? 34 : 30, u); Est.foco(V(0, 1, 6), 4); }); e.hidden = true; Tele.nitido();
  };
  // El perreo: se queda mirándola, suelta el bate a su manera y arranca caminando. 1 latigazo, 2 dejarlo caer, 3 caminarla, 5 quedarse mirándola, 7 señalarla con el bate
  const CLP = { 2: 'suelta', 5: 'admira', 7: 'senala' }, tirabate = (g, k) => g === 7 ? sueltaBate(V(-1.1 * k, 2.3, -1.5), V(4.5, 0, 3.5 * k)) : g === 5 ? sueltaBate(V(-.62 * k, .35, -.30), V(.7, 0, 1.5 * k)) : g === 2 ? sueltaBate(V(0, -.1, 0), V(.5, 0, .5 * k)) : sueltaBate(V(1.0 * k, 6.7, -1.5), V(11.5, 0, 0)); let ultP = 0; // el último que hizo, para la repetición
  let ultS = 0; Tele.elige = cual => { if (cual) return cual; if (Adios.es(yo) && ultS !== 5) return ultS = 5; /* ese estilo trae su propia despedida: sale una sí y otra no */ let n; do n = [1, 2, 3, 5, 6, 7, 8, 9, 10, 8, 9, 10][rnd(12) | 0]; while (n === ultS); return ultS = n; }; // si es sorpresa se escoge desde el batazo, para que el narrador vaya con lo que viene
  Tele.perreo = async (j, ses, cual = 0) => {
    Cr.corazones(j.q || (Du.on ? null : G?.yo));
    let g = Tele.elige(cual); if (g > 7 && !Perreo.listo) g = 1; ultP = g; if (g === 4) return; if (g === 6) return Fiesta.cielo(ses); if (g > 7) return Perreo.bate(g, j, ses); if (g === 5 && Adios.es(yo)) return Adios.escena(j, ses); const k = lado(), al = alto(), clip = CLP[g] || 'perreo', S = Pel.ev(clip + '.suelta'), LA = CLP[g] ? S - .55 : Pel.ev('perreo.latigo'), sal_ = j.tr.pts[Math.min(j.tr.pts.length - 1, Math.max(1, j.tr.cruce))], P0 = V(-.98 * k, 0, .62), va = V(.62, 0, -.78).normalize();
    limpiaBolas(); quitar(corr); UI.pitch(''); $('#hud').hidden = true; Fx.zona.visible = false; Cam.vista = 0; Cam.vx = 0; campo.forEach(m => { m.g.position.copy(m.casa); if (m !== pit) m.anim('parado', { ciclo: true, mezcla: 0 }); }); pit.g.rotation.y = .5; pit.anim('parado', { ciclo: true, mezcla: 0 }); if (rec) { verReceptor(true); rec.anim('parado', { ciclo: true, mezcla: 0 }); amp.anim('parado', { ciclo: true, mezcla: 0 }); }
    recogerBate(); yo.g.visible = true; yo.casco(true); yo.g.position.copy(P0); yo.g.rotation.y = Math.PI / 2 * k; yo.puno = [1, .35]; yo.mira = V(sal_.x, 15, sal_.z); yo.anim(clip, { t: g === 3 ? 1.1 : g === 5 || g === 7 ? .36 : .92, mezcla: 0, igual: g === 5 || g === 7 }); yo.vel = 1; Est.animo = Math.max(Est.animo, 1.6);
    await new Promise(fin => {
      let ya = false, suelto = null, fase = 0, tw = 0, dicho = false; const t0 = reloj, acaba = () => { if (ya) return; ya = true; ritmo = 1; paso = () => {}; toque = null; yo.vel = 1; Tele.nitido(); fin(); }; toque = () => { if (reloj - t0 > .25) acaba(); };
      const camina = (dt, v, cl) => { yo.anim(cl, { ciclo: true, mezcla: .32 }); yo.vel = v / Pel.vel(cl); yo.g.position.addScaledVector(va, v * dt); const a = Math.atan2(va.x, va.z); girar(yo, a, dt, 4); };
      const siga = (d, h, f, u) => { const p = yo.g.position; pone(V(p.x + va.x * d + .5, h, p.z + va.z * d), V(p.x + va.x * d + .5, h, p.z + va.z * d), V(p.x, 1.28, p.z), V(p.x, 1.28, p.z), f, u); Est.foco(V(p.x, .9, p.z), 3); };
      if (g === 3) { yo.g.rotation.y = Math.PI / 2 * k; }
      paso = (_, dt) => {
        if (ses !== sesion) return acaba(); const e = reloj - t0;
        // caminarla: antes de soltar el bate da unos pasos con él en la mano
        if (g === 3 && !fase) { if (e < .55) { yo.vel = 0; pone(V(-3.2 * k, 1.5, -7.8), V(-3.0 * k, 1.5, -7.6), V(-.75 * k, 1.22, .1), V(-.75 * k, 1.22, .1), al ? 17 : 15, e / .55); Est.foco(V(-.8 * k, .9, 0), 3); return; } if (e < 3.0) { if (!tw) { tw = 1; yo.mira = null; yo.g.position.set(-.5 * k, 0, .1); } camina(dt, .82, 'caminab'); siga(al ? 4.5 : 4.0, 1.2, al ? 25 : 27, 0); return; } fase = 1; yo.anim('perreo', { t: LA - .32, mezcla: .28 }); yo.vel = 1; yo.puno = [1, .35]; }
        const t = yo.act === clip ? yo.t : 9;
        if (t < 9 && !suelto) { // de frente, con lente largo, como lo ve la cámara del jardín central
          ritmo = t > LA - .02 ? .40 : 1; if (g === 3) { const p = yo.g.position, a = yo.g.rotation.y; pone(V(p.x + 5.4, 1.15, p.z + 1.6), V(p.x + 5.2, 1.1, p.z + 1.5), V(p.x + .1, 1.35, p.z - .1), V(p.x + .1, 1.35, p.z - .1), al ? 26 : 25, 0); void a; Est.foco(V(p.x, .9, p.z), 3); }
          else if (g === 7) { const u = clamp((t - .36) / (S - .36)); pone(V(6.3 * k, 1.22, -3.9), V(5.7 * k, 1.30, -3.3), V(-.42 * k, 1.20, -.30), V(-.42 * k, 1.36, -.42), al ? 17.5 : 19, smooth(u)); Est.foco(V(-.6 * k, .9, 0), 3); } // de lado, para que se vea para dónde apunta
          else { const u = clamp((t - .9) / (S - .9)), w = g === 5 ? 1 : smooth((t - LA + .12) / .34), f = al ? lerp(12.4, 16, w) : lerp(8.6, 12.5, w); pone(V(-3.5 * k, 1.52, -8.4), V(-3.2 * k, 1.50, -7.9), V(-.76 * k, 1.36, .02), V(-.78 * k, 1.40, .0), f, u); Est.foco(V(-.8 * k, .9, 0), 3); }
          if (!dicho && t > LA) { dicho = true; Son.abanico(); Son.grito(.7); }
          if (t >= S) { suelto = g === 3 ? sueltaBate(V(va.x * 1.2, 6.5, va.z * 1.2), V(-va.z * 11.5, 0, va.x * 11.5)) : tirabate(g, k); yo.puno = [.35, .35]; tw = 0; }
          return;
        }
        // el bate en el aire, visto desde abajo por el lado de primera
        tw += dt; const T1 = CLP[g] ? .62 : .78;
        if (tw < T1) { ritmo = CLP[g] ? .5 : .42; const p = yo.g.position, u = tw / T1; if (CLP[g]) pone(V(-4.3 * k, .55, -4.6), V(-4.1 * k, .5, -4.4), V(-1.05 * k, .80, .3), V(-1.05 * k, .66, .3), al ? 25 : 24, u); else { const b = suelto ? suelto.c : V(p.x, 2, p.z); pone(V(p.x + 5.0, .62, p.z - 2.3), V(p.x + 4.8, .58, p.z - 2.4), V(p.x + .3, 1.5 + u * .4, p.z - .7), V(lerp(p.x + .3, b.x, .35), 1.9 + (b.y - 1.9) * .42, lerp(p.z - .7, b.z, .35)), al ? 40 : 38, smooth(u)); } Est.foco(V(p.x, .9, p.z), 4); return; }
        // y arranca, con el pecho afuera
        ritmo = 1; if (fase < 2) { fase = 2; yo.mira = null; if (g !== 3) yo.g.position.set(-.52 * k, 0, .12); yo.puno = [.45, .45]; yo.anim('camina', { ciclo: true, mezcla: .28 }); Cab.perreo?.(g); }
        camina(dt, .95, 'camina'); siga(al ? 4.4 : 3.9, 1.12, al ? 25 : 27, 0); if (tw > T1 + 1.9) acaba();
      };
    });
  };
  // La firma: tu pelotero estrena uniforme ante el público, con las cifras del contrato en pantalla
  Tele.firma = async (e, f, quedo = false) => {
    const ses = ++sesion, k = lado(), v = alto(), me = G.yo; UI.vista = 'firma'; UI.panel(''); modo = 'menu'; Son.abrir(); Son.ambiente('menu'); Est.animo = 2.4; Cam.vista = 0; Cam.vx = 0; Son.grito(.8); const vuelve = /^De vuelta/.test(f.sube || ''); if (!f.cambio && (!vuelve || f.castigo)) Son.habla(vuelve ? 'c_baja' : f.sube ? cat() > 5 ? ['debut_gl', 'c_debut'] : ['uniforme'] : [f.nuevo ? 'firma' : quedo ? 'renueva' : e.ve ? 'firma_ve' : 'contrato', f.nuevo ? 'c_casa' : 'c_contrato'], { dura: 7 }); ponMenu(); yo.casco(false); yo.lleva = false; yo.puno = [.35, .35]; yo.gestoFijo = [0, 1]; void me;
    Tele.rotulo(e, G.yo.num, G.yo.nombre, f.cambio ? `Llega por cambio, desde ${f.cambio.ciu}` : `${quedo ? 'Se queda con' : vuelve ? 'De vuelta con' : 'Nuevo pelotero de'} ${e.art} ${e.n}`); const X = MENU.x, Z = MENU.z;
    Cam.vx = v ? 0 : -.13; await toma(2.4, ses, (t, u) => { v ? pone(V(X + .62 * k, 1.34, Z + 1.5), V(X + .30 * k, 1.50, Z + 1.42), V(X, 1.40, Z), V(X + .02 * k, 1.52, Z), 24, u) : pone(V(X + .75 * k, 1.40, Z + 1.9), V(X + .40 * k, 1.56, Z + 1.8), V(X, 1.50, Z), V(X + .02 * k, 1.55, Z), 27, u); Est.foco(V(X, .9, Z), 2.4); }); if (ses !== sesion) return; yo.gestoFijo = null;
    f.cast ? yo.anim('parado', { ciclo: true, mezcla: .4 }) : (yo.anim('celebra', { ciclo: true, mezcla: .25 }), Fx.papelitos(true, V(X, 0, Z), e.c, '#ffd23f'), Fx.fuegos(5, [[e.c, '#fff'], ['#ffd23f', '#fff6e0']])); f.cambio ? Tele.rotulo(e, G.yo.num, e.n, f.cast ? 'El peor equipo de la liga. Ahora, a levantarlo' : `${LIGAN[e.li]}, división ${DIVI[e.li][e.dv]}`, [[enM(f.sal), 'por año'], [f.a, f.a === 1 ? 'temporada' : 'temporadas']]) : f.sube ? Tele.rotulo(e, G.yo.num, f.sube, `Con ${e.art} ${e.n}`, f.sal ? [[enM(f.sal), 'por año'], [G.yo.edad, 'años']] : []) : f.pr ? Tele.rotulo(e, G.yo.num, `Firmó por ${enM(f.bono)}`, `Con ${e.art} ${e.n}`, [[enM(f.bono), 'de bono'], [G.yo.edad, 'años']]) : Tele.rotulo(e, G.yo.num, `Firmó por ${temps(f.a)}`, `Con ${e.art} ${e.n}`, [[enM(f.sal), 'por año'], [enM(f.bono), 'de bono']]);
    await toma(5.2, ses, (t, u) => { const g = -.42 + u * .8; const r = v ? 3.6 : 3.3; pone(V(X + Math.sin(g) * r, 1.02, Z + Math.cos(g) * r), V(X + Math.sin(g) * r, 1.12, Z + Math.cos(g) * r), V(X, v ? .98 : 1.18, Z), V(X, v ? 1.0 : 1.2, Z), v ? 33 : 30, u); Mo.lente.z = .6; Est.foco(V(X, .9, Z), 4); }); if (ses !== sesion) return;
    Tele.limpia(); Fx.papelitos(false); ponMenu(); camMenu(true);
  };
}
