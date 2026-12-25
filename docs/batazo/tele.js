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

  /* ---------- Rótulo, cortinilla y sello ---------- */
  Tele.rotulo = (e, num, nombre, sub, datos = []) => { const r = $('#rotulo'); if (!e) { r.hidden = true; return; } r.style.cssText = colEq(e); r.innerHTML = `<b class="n">${esc(String(num))}</b><div class="t"><strong>${esc(nombre)}</strong><span>${esc(sub)}</span></div>${datos.length ? `<div class="d">${datos.map(([v, t]) => `<div><b>${esc(String(v))}</b>${t}</div>`).join('')}</div>` : ''}`; r.hidden = true; void r.offsetWidth; r.hidden = false; };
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
    Tele.rotulo(r, pit.o.num, pit.o.apellido, `Lanza por ${r.art} ${r.ap}`, [[NV[G.nv].mph, 'mph'], [m.lanz?.k ?? 0, 'K hoy']]);
    await toma(seg, ses, (t, u) => { pone(V(.98, 1.72, -14.1), V(.80, 1.74, -14.7), V(-.03, 1.56, -18.4), V(-.03, 1.57, -18.4), 18, u); Est.foco(V(0, 1, -18.4), 2.4); }); Tele.rotulo();
  };
  Tele.ponche = async ses => {
    if (!Ajustes.tele) return espera(1700); await espera(650); if (ses !== sesion) return; $('#hud').hidden = true; Fx.zona.visible = false; Cam.vista = 0; Cam.vx = 0; const k = lado(); pit.g.rotation.y = .35; pit.anim('celebra', { ciclo: true, t: .3, mezcla: 0 });
    await toma(1.5, ses, (t, u) => { pone(V(.7, 1.60, -14.9), V(.6, 1.62, -15.3), V(0, 1.42, -18.2), V(0, 1.44, -18.2), 25, u); Est.foco(V(0, 1, -18.3), 2.6); }); if (ses !== sesion) return;
    yo.mira = null; yo.anim('parado', { ciclo: true, mezcla: 0 }); yo.g.rotation.y = 2.5 * k; yo.gestoFijo = [0, 0]; await toma(1.5, ses, (t, u) => { pone(V(.55 * k, 1.58, -2.5), V(.35 * k, 1.60, -2.2), V(-.95 * k, 1.50, .6), V(-.95 * k, 1.52, .6), 24, u); Est.foco(V(-.95 * k, .9, .6), 2.4); }); yo.gestoFijo = null;
  };
  Tele.publico = async (ses, seg = 1.7) => {
    if (!Ajustes.tele) return; const s = rnd() < .5 ? -1 : 1; Cam.vista = 0; Cam.vx = 0; $('#hud').hidden = true; Est.animo = Math.max(Est.animo, 1.4);
    await toma(seg, ses, (t, u) => { a.lerpVectors(V(-1.5 * s, 2.0, 1), V(-2.4 * s, 2.2, 3), u); b.lerpVectors(V(-13 * s, 4.9, 19), V(-14.5 * s, 5.2, 18), u); Cam.corte(a, b, 25); Tele.nitido(); Est.foco(V(0, 0, 0), 12); });
  };
  // El batazo otra vez, en cámara lenta y desde el lado de primera
  Tele.repeticion = async (j, r, ses) => {
    if (!Ajustes.tele || Est.nombre === 'barrio') return; await Tele.cortina(); if (ses !== sesion) return; const k = lado(), o = r.obj, d = k * o.x + .98, pts = j.tr.pts, bo = Fx.bola, TC = .30, FIN = .60;
    UI.canto('', ''); $('#canto').className = ''; UI.pitch(''); $('#hud').hidden = true; $('#sello').hidden = false; Cam.vista = 0; Cam.vx = 0; limpiaBolas(); Tele.rotulo(colorMio(), G.yo.num, G.yo.nombre, j.tipo === 'hr' ? 'Jonrón' : ['', 'Sencillo', 'Doblete', 'Triple'][j.n], [[Math.round(r.c.vel * 2.237), 'mph de salida'], [Math.round(r.c.la) + '°', 'de ángulo'], [Math.round(j.tr.dist * 3.28), 'pies']]); quitar(corr); campo.forEach(m => { if (m !== pit) { m.g.position.copy(m.casa); mirarA(m, 0, 0); m.anim('listo', { ciclo: true, mezcla: 0 }); } }); ponBate(); yo.mira = null; yo.anim('carga', { mezcla: 0, t: .42 }); pit.g.position.copy(pit.casa); pit.g.rotation.y = 0; pit.anim('lanza', { t: Pel.ev('lanza.suelta') + .12, mezcla: 0 }); verReceptor(false);
    await espera(1); const t0 = reloj; let sw = false, son = false, ya = false; ritmo = .24;
    await new Promise(fin => { const acaba = () => { if (ya) return; ya = true; ritmo = 1; paso = () => {}; toque = null; Tele.nitido(); fin(); }; toque = () => { if (reloj - t0 > .06) acaba(); };
      paso = (_, dt) => { if (ses !== sesion) return acaba(); const t = reloj - t0 - TC; if (!sw && t >= -(Pel.clips.tc - SW0)) { sw = true; yo.swing((d - .66) / .64, (o.y - .42) / .86, SW0, 1, .06); }
        bo.visible = true; bo.scale.setScalar(1.05); if (t < 0) bo.position.set(o.x, o.y - t * 1.6, t * 37); else { if (!son) { son = true; Son.batazo(.8); Fx.chispas(o, 14, ['#fff', '#ffd23f', '#ff8a3a'], 4, 3.4); } const i = t / DT, q = Math.min(i | 0, pts.length - 2); bo.position.lerpVectors(pts[q], pts[q + 1], clamp(i - q)); } bo.rotation.x -= dt * 22; Fx.estela(true, bo.position, '#ffffff', .5, .03, .18);
        const u = clamp((t + TC) / (TC + FIN)); pone(V(2.75 * k, 1.02, -1.75), V(2.35 * k, 1.12, -2.05), V(-.52 * k, 1.06, .30), V(-.55 * k, 1.16, .20), alto() ? 31 : 34, u); Est.foco(V(-.6 * k, .8, .3), 3.2); if (t > FIN) acaba(); }; });
    Fx.estela(false); bo.visible = false; if (ses !== sesion) return; await Tele.cortina(); $('#sello').hidden = true; Tele.rotulo();
  };
  // La firma: tu pelotero estrena uniforme ante el público, con las cifras del contrato en pantalla
  Tele.firma = async (e, f, quedo = false) => {
    const ses = ++sesion, k = lado(), v = alto(), me = G.yo; UI.vista = 'firma'; UI.panel(''); modo = 'menu'; Son.abrir(); Son.ambiente('menu'); Est.animo = 2.4; Cam.vista = 0; Cam.vx = 0; Son.grito(.8); Son.habla([f.nuevo ? 'firma' : quedo ? 'renueva' : 'contrato', f.nuevo ? 'c_casa' : 'c_contrato'], { dura: 7 }); ponMenu(); yo.casco(false); yo.lleva = false; yo.puno = [.35, .35]; yo.gestoFijo = [0, 1]; void me;
    Tele.rotulo(e, G.yo.num, G.yo.nombre, `${quedo ? 'Se queda con' : 'Nuevo pelotero de'} ${quedo ? e.art : e.art === 'los' ? 'los' : 'las'} ${e.n}`); const X = MENU.x, Z = MENU.z;
    Cam.vx = v ? 0 : -.13; await toma(2.4, ses, (t, u) => { v ? pone(V(X + .62 * k, 1.34, Z + 1.5), V(X + .30 * k, 1.50, Z + 1.42), V(X, 1.40, Z), V(X + .02 * k, 1.52, Z), 24, u) : pone(V(X + .75 * k, 1.40, Z + 1.9), V(X + .40 * k, 1.56, Z + 1.8), V(X, 1.50, Z), V(X + .02 * k, 1.55, Z), 27, u); Est.foco(V(X, .9, Z), 2.4); }); if (ses !== sesion) return; yo.gestoFijo = null;
    yo.anim('celebra', { ciclo: true, mezcla: .25 }); Fx.papelitos(true, V(X, 0, Z), e.c, '#ffd23f'); Fx.fuegos(5, [[e.c, '#fff'], ['#ffd23f', '#fff6e0']]); Tele.rotulo(e, G.yo.num, `Firmó por ${temps(f.a)}`, `Con ${e.art} ${e.n}`, [[enM(f.sal), 'por año'], [enM(f.bono), 'de bono']]);
    await toma(5.2, ses, (t, u) => { const g = -.42 + u * .8; const r = v ? 3.6 : 3.3; pone(V(X + Math.sin(g) * r, 1.02, Z + Math.cos(g) * r), V(X + Math.sin(g) * r, 1.12, Z + Math.cos(g) * r), V(X, v ? .98 : 1.18, Z), V(X, v ? 1.0 : 1.2, Z), v ? 33 : 30, u); Mo.lente.z = .35; Est.foco(V(X, .9, Z), 4); }); if (ses !== sesion) return;
    Tele.limpia(); Fx.papelitos(false); ponMenu(); camMenu(true);
  };
}
