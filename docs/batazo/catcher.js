// El catcher: te pones detrás del plato. Te llegan las jugadas que de verdad se deciden ahí: el corredor que se va al robo, la bola en la tierra,
// el globo de foul, el corredor que viene a anotar y el toque de bola.
const Catcher = {
  ses: -1, // la sesión de la jugada que está en curso
  activo: () => Catcher.ses === sesion,
  es: () => Defensa.i() === 8,
  g: () => G.yo.at.gua ?? 40, br: () => G.yo.at.bra ?? 40,

  /* ---------- Cuándo te toca ---------- */
  // los que se pueden robar la base que tienen delante, el de más adelante primero
  robables(m) { const B = m.bases; if (B[1] && B[2] && !B[3]) return [2, 1]; if (B[2] && !B[3]) return [2]; if (B[1] && !B[2]) return [1]; return []; },
  toca(m) {
    m.dv = (m.dv || 0) + 1; if (m.dv < 2 || (m.dn || 0) >= 7) return false;
    const p = this.robables(m).length ? (m.robos ? .32 : .75) : m.bases[1] || m.bases[2] || m.bases[3] ? .16 : .07;
    return Math.random() < p * ((m.dn || 0) > 4 ? .5 : 1);
  },
  plan(m) {
    const B = m.bases, R = this.robables(m), W = [];
    if (R.length) W.push(['robo', m.robos ? 5 : 30]);
    if (B[1] || B[2] || B[3]) W.push(['tierra', 2.4]);
    if (B[2] && !B[3]) W.push(['plato', 1.8]);
    if (m.outs < 2 && (B[1] || B[2]) && !B[3]) W.push(['toque', 1.2]);
    W.push(['globo', 2]);
    let x = Math.random() * W.reduce((s, w) => s + w[1], 0); for (const [tipo, p] of W) if ((x -= p) <= 0) return { tipo, R };
    return { tipo: 'globo', R };
  },
  // lo que pasa cuando el partido corre solo
  simula(m) {
    const l = m.linea, g = (Math.min(99, this.g()) - 60) / 40, R = this.robables(m); m.dn = (m.dn || 0) + 1; m.dv = 0;
    if (R.length && Math.random() < .5) { const b = R[0], ok = Math.random() < clamp(.30 + (Math.min(99, this.br()) - 50) / 160, .15, .62); l.ri = (l.ri || 0) + 1; l.dj++; if (ok) { l.cs = (l.cs || 0) + 1; l.dh++; l.dg++; } this.robo_(m, R, ok ? b : 0); return; }
    l.dj++; if (Math.random() < clamp(.90 + g * .08, .75, .98)) { l.dh++; if (Math.random() < .15 + g * .08) l.dg++; if (!(m.bases[1] || m.bases[2] || m.bases[3]) && m.outs < 2) m.outs++; } else l.de++;
  },
  // mueve a los que corrían; fuera: la base de donde salió el que pusiste out; extra: con tiro malo todos avanzan una más
  robo_(m, R, fuera, extra = 0) {
    const B = m.bases; if (extra && B[3] && !R.includes(2)) { P.anota(m, 1); B[3] = 0; }
    for (const b of R) { const n = B[b]; B[b] = 0; if (b === fuera) { m.outs++; continue; } const a = b + 1 + extra; if (a > 3) P.anota(m, 1); else B[a] = n; }
  },

  /* ---------- Tu pelotero con los arreos ---------- */
  camara(ya) { const al = Mo.w < Mo.h, p = al ? V(1.4, 2.75, 5.4) : V(1.5, 2.5, 4.6), q = al ? V(-.35, .45, -3.2) : V(-.35, .4, -3.5), f = al ? 33 : 32; Cam.vista = 0; Cam.vx = 0; ya ? Cam.corte(p, q, f) : Cam.va_(p, q, f, 5); Est.foco(V(0, 0, -1), 8); }, // por encima del hombro derecho: se ven el mascotín y el plato
  // todos a su sitio, con los corredores y el bateador del otro equipo
  monta(m) {
    this.arma(); const r = equipo(m.riv), local = localMio(), ap = apell(r); limpiaBolas(); this.limpia(); posDefensa(true); posReceptor(); yo.g.visible = false; quitar(corr);
    hacerCorredores(m.bases.map((v, i) => v === 'x' ? ap[(m.idx * 3 + i * 7 + (m.ent || 1)) % ap.length] : v), r, !local); const bat = bateadorNpc(r, !local, (m.ent || 0) * 3 + (m.dn || 0) + m.outs); corr.push(bat);
    for (const q of corr) for (const pz of Object.values(q.piezas)) pz.frustumCulled = false; // al barrerse, el cuerpo queda lejos de su punto y en vertical desaparecía
    rec.puno = [1, .7]; rec.mira = null; amp.g.visible = false; this.camara(true);
    return { r, bat, de: b => corr.find(c => c !== bat && c.base === b) };
  },
  suelta: null, // la careta que botaste
  limpia() { if (this.suelta) { Mo.S.remove(this.suelta); this.suelta = null; } if (rec?.piezas.careta) rec.piezas.careta.visible = true; if (rec) { rec.alcance = null; rec.mira = null; } },
  botaCareta(lado_) {
    const c = rec.piezas.careta; if (!c) return null; const g = new THREE.Group(), mk = new THREE.Mesh(c.geometry, rec.mat); mk.position.set(0, -1.73, -.06); mk.castShadow = true; g.add(mk); rec.hueso('cabeza', g.position); g.position.y += .1; g.rotation.y = rec.g.rotation.y; Mo.S.add(g); c.visible = false; this.suelta = g;
    const v = V(lado_ * 2.6, 2.6, rnd(-.4, .6)); let piso = false;
    return dt => { if (piso) return; v.y -= 9.8 * dt; g.position.addScaledVector(v, dt); g.rotation.x += 7 * dt; g.rotation.z += lado_ * 4 * dt; if (g.position.y < .12) { g.position.y = .12; g.rotation.set(-1.45, g.rotation.y, 0); piso = true; Son.toca('bate2', .12, { vel: .5 }); Fx.polvo(g.position, 5, .5); } };
  },

  /* ---------- Piezas comunes de las jugadas ---------- */
  calidad(e) { const a = Dif.d().g, g = this.g(); return e < (.075 + g * .0005) * a ? 3 : e < (.16 + g * .0009) * a ? 2 : e < .30 * a ? 1 : 0; },
  aro(p, t, tc, txt = '') { if (t > tc - .7 && t < tc + .05) Capa.aro(p, 1 + Math.max(-.2, tc - t) / .66 * 1.9, '', txt); else Capa.aro(null); },
  // un corredor que llega a su base justo a los tR segundos; el último tramo, barriéndose
  corredor(x, s0, a, t0, tR, { barre = true, curva = false } = {}) {
    const D = (a - s0) * 27.4, Tm = Math.max(.7, tR - t0 - (barre ? .62 : 0)), Dm = barre ? Math.max(1, D - 4.4) : D, f = u => u - .3 * (1 - Math.exp(-u / .3)), q = V(); let des = null, sale = null, ant = 0;
    return { x, a, tR, t0, llego: false, fin: 0,
      paso(t, dt) {
        if (t < t0) return; if (des) { if (seDesliza(des, x, dt)) this.llego = true; return; }
        if (this.llego) return; if (barre && t >= tR - .62) { des = { des: desliza(x, V().copy(BASES[a])) }; return; }
        const d = Math.min(D, Dm * f(t - t0) / f(Tm)), v = (d - ant) / Math.max(.001, dt), s = s0 + d / 27.4; ant = d; x.lleva = false;
        if (curva) ruta(Math.min(s, 3.9999), a, q); else { const i = Math.min(3, Math.floor(s)); q.copy(BASES[i]).lerp(BASES[i + 1], clamp(s - i, 0, 1)); }
        if (!sale) sale = { o: x.g.position.clone().sub(q), k: 0 }; if (sale.k < 1) { sale.k = Math.min(1, sale.k + dt * 1.3); q.addScaledVector(sale.o, 1 - smooth(sale.k)); }
        const dx = q.x - x.g.position.x, dz = q.z - x.g.position.z; if (dx * dx + dz * dz > 1e-7) girar(x, Math.atan2(dx, dz), dt, 12); x.g.position.copy(q); if (!this.salio) { this.salio = 1; Fildeo.arma() && x.anim('arranca', { mezcla: .08 }); } marcha(x, clamp(v, 3, 8.6));
        if (d >= D) { this.llego = true; x.anim('parado', { ciclo: true, mezcla: .35 }); }
      },
    };
  },
  // el tiro del catcher a una base
  tira(a, t, tPerf, { malo0 = false } = {}) {
    const ciclo = .56, e = t < tPerf ? tPerf - t : Math.abs(((t - tPerf + ciclo / 2) % ciclo) - ciclo / 2), k = Dif.d().g, q = e < .075 * k ? 3 : e < .16 * k ? 2 : 1, B = BASES[a], d = Math.hypot(B.x - rec.g.position.x, B.z - rec.g.position.z), bra = this.br();
    const sal = t + .22, vb = Defensa.tiro() * [0, .91, 1, 1.06][q], malo = malo0 || Math.random() < (q > 2 ? 0 : q > 1 ? .015 : clamp(.22 - bra * .002, .03, .18));
    rec.g.rotation.y = Math.atan2(B.x - rec.g.position.x, B.z - rec.g.position.z); rec.mira = null; rec.anim('tira', { t: .39 - .22, mezcla: .12 });
    UI.pitch(q > 2 ? 'Tiro perfecto' : q > 1 ? 'Buen tiro' : malo ? 'Se te fue el tiro' : 'Tiro forzado'); Voz.tira(a); Control.vibra(.3, .6, 110);
    const fin = B.clone().setY(.55); if (malo) fin.add(V(rnd(1.6, 2.8) * (Math.random() < .5 ? -1 : 1), rnd(.9, 1.9), rnd(-1.5, .5)));
    return { a, q, malo, t: sal, dur: d / vb, lleg: sal + d / vb, de: null, B: fin };
  },
  bolaTiro(T, t) {
    const b = Fx.bola; if (t < T.t) { rec.mano('R', b.position); return; } T.de ||= b.position.clone(); const u = (t - T.t) / T.dur;
    if (u < 1 || T.malo) { const w = Math.min(u, T.malo ? 2.2 : 1); b.position.lerpVectors(T.de, T.B, w); b.position.y = Math.max(.05, b.position.y + 4 * Math.min(w, 1) * (1 - Math.min(w, 1)) * Math.min(2.6, T.dur * T.dur * 1.1) - (w > 1 ? (w - 1) * 2.4 : 0)); }
    b.visible = true; Fx.estela(u > .05 && u < 1, b.position, '#ffffff', .6, .03, .18);
  },
  // botones de las bases y el aro que late
  pide(ops, mejor, f) { Capa.bases(ops, mejor, f); if ((G.yo.catn || 0) < 6) UI.nota(Control.usa ? `Cuando el aro se cierre: ${ops.map(a => `${Control.l([0, 1, 3, 2, 0][a])} ${a === 4 ? 'home' : NB[a]}`).join(', ')}` : Tecla.pc ? 'Tira con W A S D o con espacio cuando el aro se cierre' : 'Toca la base cuando el aro se cierre'); },
  ritmo(t, S, tPerf) { Capa.ritmo(t < S ? 2 : t < tPerf ? 1 + (tPerf - t) / .56 * 1.1 : 1 + ((.56 - (t - tPerf) % .56) % .56) / .56 * 1.1); },
  ump(B, dir) { const per = V(-dir.z, 0, dir.x); amp.g.visible = true; amp.g.position.copy(B).addScaledVector(per, -3.1).addScaledVector(dir, -1.6); mirarA(amp, B.x, B.z); amp.anim('listo', { ciclo: true, mezcla: 0 }); },
  // la jugada: monta, corre el cuadro que le toca y deja todo limpio al terminar
  juega(pl, m, ses) {
    this.ses = ses; $('#pod').hidden = true; // en la práctica también se quitan los botones de batear
    return new Promise(fin => {
      const E = this.monta(m), t0 = reloj; let hecho = false;
      const acaba = r => { if (hecho) return; hecho = true; this.ses = -1; ritmo = 1; Tele.nitido(); toque = null; paso = () => {}; Juego.def = null; Fx.estela(false); Fx.marca(false); Fx.bola.visible = false; Capa.limpia(); UI.nota(''); Fildeo.lleva = null; $('#pod').hidden = false; fin(r); };
      const S = { est: 'mira', ops: null, mejor: 0, tecla: k => { if (S.est === 'tira') { const a = k === 'e' ? S.mejor : Tecla.BASE[k]; if (a) S.lanza(a); } else if (k === 'e') toque?.(null); }, lanza: () => {} };
      Juego.def = { get fase() { return S.est; }, get ops() { return S.ops; }, get mejor() { return S.mejor; }, tecla: k => S.tecla(k), cat: S };
      const cuadro_ = this['_' + pl.tipo](pl, m, E, S, acaba);
      paso = (_, dt) => { if (ses !== sesion) { Capa.limpia(); Juego.def = null; this.limpia(); return fin(null); } const t = reloj - t0; if (UI.vista !== 'juego') return; cuadro_(t, dt); if (!hecho) for (const q of campo) if (q !== pit && !q.ocupado && Fx.bola.visible && t > 1.6) girar(q, Math.atan2(Fx.bola.position.x - q.g.position.x, Fx.bola.position.z - q.g.position.z), dt, 4); };
      for (const q of campo) q.ocupado = false; paso(reloj, 0);
    });
  },
  // el lanzador sube la pierna en tP y suelta en tP + .9; devuelve dónde está la bola mientras la tiene
  pitcheo(t, tP, E) { if (t >= tP && pit.act !== 'lanza' && !E.lanzo) { E.lanzo = 1; pit.anim('lanza', { t: .62 + (t - tP), mezcla: .2 }); Fildeo.alerta(campo, pit); } if (t < tP + .9) { Fx.bola.visible = t > tP - .3; pit.mano('R', Fx.bola.position); Fx.bola.scale.setScalar(1.3); return true; } E.P0 ||= pit.mano('R').clone(); if (pit.act === 'lanza' && pit.t > Pel.dur('lanza') - .25) pit.anim('parado', { ciclo: true, mezcla: .5 }); return false; },

  /* ---------- Se van al robo ---------- */
  _robo(pl, m, E, S, acaba) {
    const R = pl.R, TP = 1.75, tc = TP + .9 + .50, lead = 3.7, b0 = R[0];
    const runners = R.map(b => { const x = E.de(b), base = [3.66, 3.60, 3.55, 3.50, 3.45, 3.41, 3.37][cat()] - (b === 2 ? .30 : 0) - Dif.d().robo, tR = TP + base + gauss() * .13 + (Math.random() < .14 ? .22 : 0), A = BASES[b], Bx = BASES[b + 1], dir = Bx.clone().sub(A).normalize(); return { b, x, tR, A, dir, base, c: null }; });
    const corre = runners[0], rapido = corre.tR - TP - corre.base;
    // quién cubre: en segunda, el campo corto o el de segunda; en tercera, el de tercera
    const cubre = b => b === 1 ? (E.bat.zurdo ? campo[2] : campo[3]) : campo[4];
    const fildes = R.map(b => cubre(b)); fildes.forEach(q => { q.ocupado = true; });
    const x0 = rnd(-.22, .22), y0 = rnd(.55, 1.0), M = V(x0, y0, 1.02), BB = V(x0, y0, 1.02), T = { c: 0, tap: null, S: 0, tPerf: 0, tiro: null, fin: null, res: null }, ayuda = (G.yo.catn || 0) < 4;
    S.ops = R.map(b => b + 1).sort();
    UI.canto(R.length > 1 ? 'Corredores en 1ª y 2ª' : `Corredor en ${NB[b0]}`, rapido < -.07 ? 'Ese corre duro' : rapido > .12 ? 'No es muy rápido' : 'Ojo si se va');
    for (const r of runners) { r.x.anim('lateral', { ciclo: true, mezcla: .2 }); mirarA(r.x, 0, -18.4); }
    Son.entre(false);
    const recibe = (t, auto) => {
      const g = this.g(); T.c = auto ? 1 : Math.max(1, this.calidad(Math.abs(T.tap - tc))); const cae = auto && Math.random() < clamp(.22 - g * .002, .04, .18);
      Son.mascota(); Control.vibra(.3, .5, 90); try { navigator.vibrate?.(T.c > 2 ? 30 : 14); } catch {} Capa.aro(null);
      T.S = tc + [0, .46, .34, .28][T.c] + (cae ? .55 : 0); T.tPerf = T.S + .18; S.est = 'tira'; S.mejor = b0 + 1; T.cae = cae;
      if (cae) { UI.pitch('Se te cayó'); Son.toca('bate2', .2, { vel: .6 }); } else if (T.c > 2) UI.pitch('Justo a tiempo'); else if (auto) UI.pitch('La recibiste, pero lento');
      rec.anim('popc', { t: 0, mezcla: .1 }); rec.g.rotation.y = Math.atan2(BASES[b0 + 1].x - rec.g.position.x, BASES[b0 + 1].z - rec.g.position.z); rec.mira = BASES[b0 + 1].clone().setY(1.2);
      this.pide(S.ops, S.mejor, S.lanza);
    };
    S.lanza = a => { if (S.est !== 'tira' || E.t < T.S - .04 || !S.ops.includes(a)) return; Capa.bases(null); UI.nota(''); S.est = 'vuela'; T.tiro = this.tira(a, E.t, T.tPerf); };
    toque = () => { if (S.est === 'tira') return S.lanza(S.mejor); if (S.est === 'mira' && E.t > tc - .55 && T.tap === null) { T.tap = E.t; Capa.aro(M, 1, Math.abs(T.tap - tc) < .09 ? 'bien' : 'ya'); } };
    const cierra = () => { const r = T.res; acaba(r); };
    return (t, dt) => {
      E.t = t; const b = Fx.bola;
      // los corredores abren ventaja y salen cuando el lanzador levanta la pierna
      for (const r of runners) {
        if (t < TP + .14) { const u = smooth((t - .2) / 1.3), d = lerp(2.8, lead, u); r.x.g.position.copy(r.A).addScaledVector(r.dir, d); girar(r.x, Math.atan2(-r.x.g.position.x, -18.4 - r.x.g.position.z), dt, 8); r.x.anim(u > 0 && u < 1 ? 'lateral' : 'ventaja', { ciclo: true, mezcla: .2 }); }
        else { r.c ||= this.corredor(r.x, r.b + lead / 27.4, r.b + 1, TP + .14, r.tR); r.c.paso(t, dt); }
      }
      if (t >= TP + .14 && !E.grito) { E.grito = 1; UI.canto('¡Se va!', 'Recíbela y tira'); Son.habla('r_arranca', { dura: 2 }); Son.abanico(); Est.animo = 1.2; }
      // el lanzamiento
      if (S.est === 'mira') {
        const enMano = this.pitcheo(t, TP, E);
        if (!enMano) { const u = clamp((t - TP - .9) / .5); b.visible = true; b.position.lerpVectors(E.P0, BB, u); b.position.y += u * (1 - u) * .35; b.scale.setScalar(lerp(1.7, 1.25, u)); Fx.estela(u < .97, b.position, '#ffffff', .4, .024, .14); }
        rec.mira = b.visible ? b.position : null; (rec.alcance ||= { p: V() }).p.copy(M); rec.alcance.w = smooth((t - tc + .45) / .3);
        if (t > tc - .62 && T.tap === null) this.aro(M, t, tc, 'Recíbela'); if (ayuda) UI.nota(Control.usa ? `${Control.l(0)} cuando el aro se cierre` : Tecla.pc ? 'Espacio cuando el aro se cierre' : 'Toca cuando el aro se cierre');
        if (t >= tc) { if (T.tap !== null) recibe(t, false); else if (t >= tc + .1) recibe(t, true); }
      } else if (S.est === 'tira') {
        if (rec.act === 'popc' && t < tc + .2) rec.mano('L', b.position); else rec.mano('R', b.position); b.visible = !T.cae || t > tc + .55; if (T.cae && t < tc + .55) { b.visible = true; b.position.set(x0 + .15, Math.max(.05, y0 - (t - tc) * 2.6), .95 - (t - tc) * .4); }
        Fx.estela(false); this.ritmo(t, T.S, T.tPerf);
        if (t > T.S + 1.5) { Capa.bases(null); UI.nota(''); S.est = 'cierra'; T.sinTiro = 1; }
      } else if (T.tiro) this.bolaTiro(T.tiro, t);
      // quien cubre llega a la almohadilla y pone el guante abajo
      R.forEach((bb, i) => {
        const q = fildes[i], B = BASES[bb + 1], dir = runners[i].dir; if (t < TP + .2) return; const X = B.x + (bb === 1 ? .1 : .5), Z = B.z + (bb === 1 ? .62 : .35);
        const aqui = T.tiro && T.tiro.a === bb + 1; if (ir(q, X, Z, 6.6, dt)) { const fa = aqui ? T.tiro.lleg - t : 9; girar(q, Math.atan2(-dir.x, -dir.z), dt, 12); if (aqui && !T.tiro.malo && fa < .24) q.anim('toque', { t: Math.max(0, .22 - fa), mezcla: .1 }); else q.anim('listo', { ciclo: true, mezcla: .2 }); }
        if (aqui && !T.tiro.malo && t >= T.tiro.lleg) { q.mano('L', b.position); Fx.estela(false); }
      });
      // ¿quieto u out?
      if (T.tiro) {
        const x = T.tiro, r = runners.find(r => r.b + 1 === x.a), tg = x.lleg + (x.q < 2 ? .06 : 0) + .12, apr = Math.abs(tg - r.tR) < .45 && !x.malo;
        if (apr && t > Math.min(tg, r.tR) - .4 && t < Math.max(tg, r.tR) + .1) ritmo = .42; else if (ritmo < 1) ritmo = 1;
        if (!T.res && t >= (x.malo ? x.lleg + .35 : Math.max(tg, r.tR) + .05)) {
          const out = !x.malo && tg < r.tR, margen = Math.abs(tg - r.tR); ritmo = 1; S.est = 'cierra'; T.fin = t + 2.3;
          T.res = { tipo: 'robo', R, out: out ? r.b : 0, malo: x.malo, bien: out };
          if (x.malo) { UI.canto('Tiro malo', 'Avanzan los corredores'); Son.uy(); Voz.error(); }
          else { amp.anim(out ? 'sacado' : 'quieto', { mezcla: .12 }); if (out) { UI.canto('¡Out!', `Lo sacaste robando ${NB[x.a]}${margen < .07 ? ', por un pelito' : ''}`, 'oro'); Son.grito(1); Est.animo = 1.8; Son.habla('r_out', { dura: 3 }); Son.cola(Math.random() < .5 ? 'c_brazo' : 'c_cogido', { dura: 5 }); } else { UI.canto('¡Quieto!', margen < .12 ? `Por ${Math.max(.01, margen).toFixed(2)} s` : `Se robó la ${NB[x.a]}`); Son.uy(); Son.habla(x.a === 3 ? 'r_robada3' : 'r_robada', { dura: 3 }); } }
        }
      }
      if (T.sinTiro && !T.res && t >= Math.max(...runners.map(r => r.tR)) + .1) { T.res = { tipo: 'robo', R, out: 0, malo: false, bien: false, sin: true }; T.fin = t + 1.6; UI.canto('Se la robó', 'No tiraste'); Son.uy(); Son.habla('r_llega', { dura: 3 }); }
      // cámara: detrás de ti hasta que la bola va en camino, y después a la base
      const x = T.tiro;
      if (x && t > x.t + x.dur * .45) { const B = BASES[x.a], r = runners.find(r => r.b + 1 === x.a) || corre, dir = r.dir, per = V(-dir.z, 0, dir.x), al = Mo.w < Mo.h, k = al ? 1.18 : 1; if (!E.base) { E.base = 1; this.ump(B, dir); Cam.vista = 0; Cam.corte(V(B.x + per.x * 4.9 * k + dir.x * .9, 1.15, B.z + per.z * 4.9 * k + dir.z * .9), V(B.x - dir.x * 1.0, .80, B.z - dir.z * 1.0), 38); Est.foco(B, 5); if (T.res) amp.anim(T.res.out ? 'sacado' : 'quieto', { mezcla: .12 }); } }
      else if (x && t > x.t) { const B = BASES[x.a], o = rec.g.position, d = V(B.x - o.x, 0, B.z - o.z).normalize(), al = Mo.w < Mo.h, p = V(o.x - d.x * 4.4 - d.z * 1.1, 2.25, o.z - d.z * 4.4 + d.x * 1.1), q = V(o.x + d.x * 20, 1.0, o.z + d.z * 20); Cam.va_(p, q, al ? 27 : 21, 6); Est.foco(B, 9); }
      if (T.fin !== null && t >= T.fin) cierra();
    };
  },

  /* ---------- La bola en la tierra ---------- */
  _tierra(pl, m, E, S, acaba) {
    const TP = 1.5, tc = TP + .9 + .60, bx = (Math.random() < .5 ? -1 : 1) * rnd(.12, .62), BOTE = V(bx * .85, .04, .42), CUERPO = V(bx, .30, 1.18), T = { tap: null, res: null, fin: null, baja: 0 }, ayuda = (G.yo.catn || 0) < 4;
    UI.canto(m.bases[3] ? 'Corredor en tercera' : 'Corredores en base', 'Que no se te vaya');
    const abajo = () => { if (T.baja) return; T.baja = E.t; rec.alcance = null; rec.anim('bloqueo', { mezcla: .08 }); };
    toque = () => { if (S.est === 'mira' && E.t > tc - .55 && T.tap === null) { T.tap = E.t; Capa.aro(CUERPO, 1, Math.abs(T.tap - tc) < .09 ? 'bien' : 'ya'); abajo(); } };
    let corre = [], ball0 = null;
    return (t, dt) => {
      E.t = t; const b = Fx.bola;
      for (const q of corr) if (q !== E.bat && !T.res) { mirarA(q, 0, -18.4); q.anim('ventaja', { ciclo: true, mezcla: .3 }); }
      if (S.est === 'mira') {
        const enMano = this.pitcheo(t, TP, E);
        if (!enMano) { const q = t - TP - .9; b.visible = true; if (q < .42) { const u = q / .42; b.position.lerpVectors(E.P0, BOTE, u); b.position.y += u * (1 - u) * .7; } else { if (!E.bote) { E.bote = 1; Son.bote(); Fx.polvo(BOTE, 14, .9); } const u = clamp((q - .42) / .18); b.position.lerpVectors(BOTE, CUERPO, u); b.position.y += u * (1 - u) * .35; } b.scale.setScalar(1.4); Fx.estela(q < .4, b.position, '#ffffff', .4, .024, .14); }
        rec.mira = b.visible ? b.position : null; if (!T.baja) { (rec.alcance ||= { p: V() }).p.set(bx * .8, .35, 1.0); rec.alcance.w = smooth((t - TP - 1.0) / .3); }
        rec.g.position.x = lerp(rec.g.position.x, T.baja ? bx * .86 : bx * .25, 1 - Math.exp(-(T.baja ? 16 : 3) * dt));
        if (t > tc - .62 && T.tap === null) this.aro(CUERPO, t, tc, '¡Tápala!'); if (ayuda) UI.nota(Control.usa ? `${Control.l(0)} cuando el aro se cierre para taparla` : Tecla.pc ? 'Espacio cuando el aro se cierre para taparla' : 'Toca cuando el aro se cierre para taparla');
        if (t > tc - .2) abajo();
        if (t >= tc) {
          const g = this.g(), c = T.tap === null ? 0 : this.calidad(Math.abs(T.tap - tc)), ok = Math.random() < [clamp(.28 + g * .004, .25, .7), clamp(.74 + g * .002, .7, .94), .95, .995][c];
          S.est = 'cierra'; UI.nota(''); Capa.aro(null); rec.alcance = null; T.res = { tipo: 'tierra', ok, c, bien: ok };
          ball0 = b.position.clone(); T.t0 = t;
          if (ok) { Son.toca('flojo', .9, { vel: .55 }); Control.vibra(.7, .5, 160); try { navigator.vibrate?.(30); } catch {} UI.canto(c > 2 ? '¡Qué tapada!' : '¡La tapaste!', m.bases[3] ? 'El de tercera se queda' : 'Nadie avanza', c > 2 ? 'oro' : ''); Son.grito(.6); Voz.coge({ aire: false }, false); T.fin = t + 2.2; }
          else { UI.canto(c ? 'Se le fue' : 'Se te pasó', 'La bola va hasta la malla'); Son.uy(); Voz.error(); T.fin = t + 3.5; corre = [3, 2, 1].filter(k => m.bases[k]).map(k => this.corredor(E.de(k), k + 2.8 / 27.4, k + 1, t + .25, t + 3.4, { barre: k === 3, curva: false })); this.ump(BASES[0], V(0, 0, 1)); amp.g.position.set(-1.9, 0, 1.6); }
        }
      } else {
        const q = t - T.t0;
        if (T.res.ok) {
          // rebota en el peto y queda delante de ti; la recoges y miras a los corredores
          const u = clamp(q / .38); if (q < .8) { b.position.set(lerp(ball0.x, bx * .55, u), Math.max(.05, lerp(ball0.y, .05, u) + Math.sin(u * Math.PI) * .22), lerp(ball0.z, .45, u)); b.visible = true; }
          if (q > .65 && rec.act === 'bloqueo') { rec.anim('recoge', { t: .35, mezcla: .18, vel: 1.5 }); }
          if (q > .8 && rec.act === 'recoge') rec.mano('R', b.position);
          if (q > 1.25) { if (rec.act !== 'armado') { rec.anim('armado', { ciclo: true, mezcla: .3 }); const k = m.bases[3] ? 3 : m.bases[2] ? 2 : 1; T.mira = BASES[k]; } rec.mano('R', b.position); girar(rec, Math.atan2(T.mira.x - rec.g.position.x, T.mira.z - rec.g.position.z), dt, 7); }
        } else {
          // se va hasta la malla: te levantas y sales detrás de ella mientras ellos avanzan
          const u = clamp(q / 1.3), e = 1 - (1 - u) * (1 - u); b.position.set(lerp(ball0.x, bx * 3.6, e), Math.max(.05, ball0.y * (1 - u * 3) + Math.abs(Math.sin(q * 9)) * .18 * (1 - u)), lerp(ball0.z, 8.2, e)); b.visible = true;
          if (q > .35) { ir(rec, bx * 3.4, 7.4, 4.4, dt); } rec.mira = b.position;
          if (q > .5 && !E.cam2) { E.cam2 = 1; Cam.vista = 0; Cam.corte(V(-bx * 2 - .8, 2.3, -5.2), V(bx * 1.2, .7, 3), Mo.w < Mo.h ? 34 : 30); }
          for (const c of corre) c.paso(t, dt);
        }
      }
      if (T.fin !== null && t >= T.fin) acaba(T.res);
    };
  },

  /* ---------- El globo de foul detrás del plato ---------- */
  _globo(pl, m, E, S, acaba) {
    const TP = 1.4, TB = TP + .9 + .46, lx = (Math.random() < .5 ? -1 : 1) * rnd(2.2, 5.2), L = V(lx, 0, rnd(3.0, 6.0)), D = rnd(3.2, 3.7), P0 = V(0, .95, .05), vy = (.1 - P0.y + 4.9 * D * D) / D, pos = (u, o) => o.set(lerp(P0.x, L.x, u / D), Math.max(.05, P0.y + vy * u - 4.9 * u * u), lerp(P0.z, L.z, u / D));
    const tI = (vy + Math.sqrt(vy * vy - 19.6 * (1.95 - P0.y))) / 9.8, punto = pos(tI, V()), sitio = V(), T = { tap: null, va: false, res: null, fin: null, ya: false, v: 0 }, ayuda = (G.yo.catn || 0) < 4; let careta = null, caida = null;
    Fildeo.sitio(rec, 'elevado', punto, sitio); UI.canto(`${m.outs === 1 ? '1 out' : m.outs + ' outs'}`, 'Atento al foul');
    toque = () => { if (S.est !== 'corre') return; const id = TB + tI; if (E.t < id - .5) { T.va = true; Son.toca('clic', .5); return; } if (T.tap === null) { T.tap = E.t; Capa.aro(punto, 1, Math.abs(T.tap - id) < .09 ? 'bien' : 'ya'); } };
    return (t, dt) => {
      E.t = t; const b = Fx.bola; careta?.(dt);
      for (const q of corr) if (q !== E.bat) { mirarA(q, 0, -18.4); q.anim('ventaja', { ciclo: true, mezcla: .3 }); }
      if (S.est === 'mira') {
        const enMano = this.pitcheo(t, TP, E);
        if (!enMano) { const u = clamp((t - TP - .9) / .46); b.visible = true; b.position.lerpVectors(E.P0, P0, u); Fx.estela(true, b.position, '#ffffff', .4, .024, .14); }
        (rec.alcance ||= { p: V() }).p.set(0, .8, 1.0); rec.alcance.w = smooth((t - TB + .5) / .3);
        if (t > TB - .25 && !E.swing) { E.swing = 1; E.bat.swing(.5, .2, SW0, (Pel.clips.tc - SW0) / .25, .06); }
        if (t >= TB) { S.est = 'corre'; rec.alcance = null; Son.batazo(.25); Fx.chispas(P0, 8, ['#fff', '#d8c9a8'], 2.4, 2); Fx.estela(false); Son.habla('d_ele_inf', { dura: 2 }); UI.canto('¡Globo de foul!', 'Búscala detrás del plato'); amp.g.visible = true; amp.g.position.set(-lx * .45, 0, 1.7); amp.anim('parado', { ciclo: true, mezcla: .4 }); Cam.vista = 0; E.cam = V(lx * .45, 1.4, L.z * .5); Cam.corte(V(-lx * .25, 2.7, -7), E.cam, Mo.w < Mo.h ? 40 : 42); }
      } else if (S.est === 'corre') {
        const u = t - TB; pos(u, b.position); b.visible = true; b.rotation.x -= dt * 20; b.scale.setScalar(clamp(Mo.C.position.distanceTo(b.position) * .075, 1.3, 4)); Fx.estela(u < tI * .55, b.position, '#ffffff', .6, .04, .3);
        rec.mira = b.position; if (u > .28 && !careta && rec.piezas.careta?.visible) { rec.anim('careta', { mezcla: .08 }); if (u > .42) careta = this.botaCareta(lx > 0 ? -1 : 1); }
        if (u > .62) { const dx = sitio.x - rec.g.position.x, dz = sitio.z - rec.g.position.z, d = Math.hypot(dx, dz), vm = (T.va ? 5.4 : 4.2) + this.g() * .012; T.v += (vm - T.v) * (1 - Math.exp(-7 * dt)); if (d > .12) { const paso_ = Math.min(d, T.v * dt); rec.g.position.x += dx / d * paso_; rec.g.position.z += dz / d * paso_; girar(rec, Math.atan2(dx, dz), dt, 12); if (u < tI - .5 || d > .8) marcha(rec, Math.max(2.5, T.v)); } else { girar(rec, Math.atan2(-rec.g.position.x, -rec.g.position.z), dt, 9); if (u < tI - .42) rec.anim('debajo', { ciclo: true, mezcla: .25 }); } if (u > tI - Pel.ev('elevado.toca') - .02 && d < 1.2 && !T.ya) { T.ya = true; rec.anim('elevado', { t: Math.max(0, Pel.ev('elevado.toca') - (tI - u)), mezcla: .16 }); } if (T.ya) { girar(rec, Math.atan2(-rec.g.position.x, -rec.g.position.z), dt, 12); rec.g.position.lerp(sitio, 1 - Math.exp(-10 * dt)); } }
        Fildeo.guante(rec, b.position, u, tI, null); Fx.marca(true, L, .9, T.tap !== null || T.va ? '#ffffff' : '#ffd21a', .6 + .3 * Math.sin(reloj * 11));
        const id = TB + tI; if (T.tap === null) this.aro(punto, t, id); if (ayuda) UI.nota(T.tap !== null ? '' : t < id - .9 && !T.va ? (Control.usa ? `${Control.l(0)} para salir corriendo` : Tecla.pc ? 'Espacio para salir corriendo' : 'Toca para salir corriendo') : Control.usa ? `${Control.l(0)} cuando el aro se cierre` : Tecla.pc ? 'Espacio cuando el aro se cierre' : 'Toca cuando el aro se cierre');
        E.cam.set(rec.g.position.x * .65 + L.x * .35, clamp(b.position.y * .3, 1.2, 3.1), rec.g.position.z * .65 + L.z * .35); Cam.va_(V(-lx * .25, 2.7, -7), E.cam, Mo.w < Mo.h ? 40 : 42, 4); // sin perderte de vista, ni a ti ni la marca donde va a caer Est.foco(rec.g.position, 7);
        if (u >= tI) {
          const c = T.tap === null ? 0 : this.calidad(Math.abs(T.tap - id)), llega = Math.hypot(sitio.x - rec.g.position.x, sitio.z - rec.g.position.z) < .9, ok = llega && Math.random() < [clamp(.18 + this.g() * .004, .2, .55), .84, .97, 1][c];
          S.est = 'cierra'; UI.nota(''); Capa.aro(null); Fx.marca(false); Fx.estela(false); T.res = { tipo: 'globo', ok, c, bien: ok };
          if (ok) { Son.mascota(); Control.vibra(.25, .5, 120); UI.canto('¡Out!', 'La cogiste de foul', 'oro'); Son.grito(.8); Est.animo = 1.4; Son.habla('d_out', { dura: 2 }); Son.cola('c_guante', { dura: 5 }); T.fin = t + 2.4; }
          else { UI.canto('Se te cayó', 'Queda en foul'); Son.uy(); Voz.error(); T.fin = t + 2.0; caida = { p: b.position.clone(), t: t }; rec.alcance = null; }
        }
      } else {
        if (T.res.ok) { Fildeo.lleva = [rec, 'L']; b.visible = true; if (t > T.fin - 1.5 && !E.bot) { E.bot = 1; rec.anim('ensena', { mezcla: .25 }); } Fildeo.guante(rec, punto, t - TB, tI, tI); }
        else { const q = t - caida.t; b.position.set(caida.p.x + q * .9, Math.max(.05, caida.p.y - 4.9 * q * q), caida.p.z + q * .4); rec.anim('parado', { ciclo: true, mezcla: .4 }); }
        const p = rec.g.position; Cam.va_(V(p.x - lx * .25 - p.x * .15, 1.7, p.z - 4.2), V(p.x, 1.25, p.z), Mo.w < Mo.h ? 32 : 30, 3);
      }
      if (T.fin !== null && t >= T.fin) acaba(T.res);
    };
  },

  /* ---------- Viene para el plato ---------- */
  _plato(pl, m, E, S, acaba) {
    const i = [5, 6, 7][rnd(3) | 0], f = campo[i], O = f.casa.clone().multiplyScalar(i === 6 ? .66 : .74), TT = 1.0, tSale = TT + .39, BOTE = O.clone().multiplyScalar(.17), M = V(-.46, .72, -.55), SITIO = V(-.34, 0, -.02);
    const d1 = O.distanceTo(BOTE), d2 = BOTE.distanceTo(M), D1 = d1 / 31, D2 = d2 / 24, tA = tSale + D1 + D2, tR = tA + rnd(-.16, .52) - Dif.d().robo, T = { tap: null, tag: null, caught: 0, res: null, fin: null }, ayuda = (G.yo.catn || 0) < 4;
    f.ocupado = true; f.g.position.copy(O); mirarA(f, 0, 0); f.anim('armado', { ciclo: true, mezcla: 0 });
    const x = E.de(2), c = this.corredor(x, 2.86, 4, .25, tR, { curva: true }); x.g.position.copy(ruta(2.86, 4, V()));
    const otro = m.bases[1] ? this.corredor(E.de(1), 1.55, 2, .25, tA + .4, { barre: false }) : null, bat = E.bat; bat.g.position.set(8, 0, -8); const bc = this.corredor(bat, .55, 1, .25, tA + .3, { barre: false });
    rec.anim('parado', { ciclo: true, mezcla: 0 }); rec.g.position.set(0, 0, .7); mirarA(rec, O.x, O.z); amp.g.visible = true; amp.g.position.set(-1.35, 0, 1.85); mirarA(amp, -.3, -.1); amp.anim('listo', { ciclo: true, mezcla: 0 });
    pit.g.position.set(5, 0, -3); mirarA(pit, 0, 0); pit.anim('listo', { ciclo: true, mezcla: 0 }); pit.ocupado = true;
    UI.canto('¡Viene para el plato!', `Sencillo al ${['jardín izquierdo', 'jardín central', 'jardín derecho'][i - 5]}`); Son.habla('d_tira4', { dura: 2 }); Est.animo = 1.3;
    const al = Mo.w < Mo.h; Cam.vista = 0; Cam.vx = 0; Cam.corte(V(al ? 4.4 : 3.3, al ? 2.2 : 1.6, al ? 3.6 : 2.7), V(-3.5, .9, -5.5), al ? 36 : 33); Est.foco(V(-3, 0, -3), 14);
    toque = () => { if (S.est === 'mira' && E.t > tA - .55 && T.tap === null) { T.tap = E.t; Capa.aro(M, 1, Math.abs(T.tap - tA) < .09 ? 'bien' : 'ya'); } else if (S.est === 'toca' && T.tag === null && E.t > T.desde) { T.tag = E.t; rec.anim('toque', { t: .1, mezcla: .1 }); Son.toca('clic', .6); Capa.aro(null); } };
    return (t, dt) => {
      E.t = t; const b = Fx.bola; c.paso(t, dt); otro?.paso(t, dt); bc.paso(t, dt);
      if (t < TT) { f.mano('R', b.position); b.visible = true; } else if (f.act !== 'tira' && !E.tiro) { E.tiro = 1; f.anim('tira', { t: 0, mezcla: .14 }); }
      if (t >= TT && t < tSale) f.mano('R', b.position);
      if (t >= tSale && t < tA) { E.p0 ||= f.mano('R').clone(); const q = t - tSale; if (q < D1) { const u = q / D1; b.position.lerpVectors(E.p0, BOTE, u); b.position.y += 4 * u * (1 - u) * 3.2; } else { if (!E.bote) { E.bote = 1; Son.bote(); Fx.polvo(BOTE, 10, .8); } const u = (q - D1) / D2; b.position.lerpVectors(BOTE, M, u); b.position.y += 4 * u * (1 - u) * .55; } b.visible = true; b.scale.setScalar(clamp(Mo.C.position.distanceTo(b.position) * .06, 1.3, 5)); Fx.estela(true, b.position, '#ffffff', .6, .04, .25); }
      if (f.act === 'tira' && f.t > Pel.dur('tira') - .05) f.anim('listo', { ciclo: true, mezcla: .4 });
      if (S.est === 'mira') {
        const d = Math.hypot(SITIO.x - rec.g.position.x, SITIO.z - rec.g.position.z); if (t > .5 && d > .1) { ir(rec, SITIO.x, SITIO.z, 2.2, dt); mirarA(rec, O.x, O.z); } else if (t > .5) { girar(rec, Math.atan2(O.x - rec.g.position.x, O.z - rec.g.position.z), dt, 9); rec.anim('listo', { ciclo: true, mezcla: .25 }); }
        rec.mira = b.position; (rec.alcance ||= { p: V() }).p.copy(t > tA - .12 ? b.position : M); rec.alcance.w = smooth((t - tA + .5) / .3);
        if (t > tA - .62 && T.tap === null) this.aro(M, t, tA, 'Recíbela'); if (ayuda) UI.nota(Control.usa ? `${Control.l(0)} para recibirla, y otra vez para tocarlo` : Tecla.pc ? 'Espacio para recibirla, y otra vez para tocarlo' : 'Toca para recibirla, y otra vez para tocarlo');
        if (t >= tA && (T.tap !== null || t >= tA + .08)) {
          const q = T.tap === null ? 0 : this.calidad(Math.abs(T.tap - tA)), cae = q === 0 && Math.random() < clamp(.30 - this.g() * .002, .08, .26); Capa.aro(null); rec.alcance = null;
          if (cae) { S.est = 'cierra'; T.res = { tipo: 'plato', out: false, cae: true, bien: false }; T.cae = t; UI.canto('Se te soltó', 'Anota la carrera'); Son.uy(); Voz.error(); T.fin = Math.max(t, tR) + 1.8; }
          else { T.caught = q || 1; Son.mascota(); Control.vibra(.3, .5, 90); S.est = 'toca'; T.desde = t + .08; T.ideal = Math.max(t + .15, tR - .24); }
        }
      } else if (S.est === 'toca' || S.est === 'cierra' && !T.cae) {
        rec.mano('L', b.position); b.visible = true; Fx.estela(false); const p = x.g.position; if (S.est === 'toca') { girar(rec, Math.atan2(p.x - rec.g.position.x, p.z - rec.g.position.z), dt, 10); if (T.tag === null) { if (rec.act !== 'toque') rec.anim('listo', { ciclo: true, mezcla: .2 }); this.aro(V(0, .25, -.3), t, T.ideal, '¡Tócalo!'); if (t > tR - .34 && rec.act !== 'toque') rec.anim('toque', { t: 0, mezcla: .12 }); } }
        if (S.est === 'toca' && (t >= tR - .02 && T.tag !== null || t >= tR + .05 || T.tag !== null && t >= T.tag + .34 && t >= tR - .02)) {
          // el toque: con buen tiempo llega antes que él; sin tocar, solo si la bola llegó muy antes
          const q = T.tag === null ? 0 : this.calidad(Math.abs(T.tag - T.ideal)), tarde = T.tag === null ? tA + .5 : Math.max(T.tag, tA + .05) + [.30, .22, .10, .04][q], out = tarde < tR;
          S.est = 'cierra'; Capa.aro(null); UI.nota(''); T.res = { tipo: 'plato', out, bien: out }; amp.anim(out ? 'sacado' : 'quieto', { mezcla: .1 }); T.fin = t + 2.4; Fx.polvo(V(-.2, .1, -.2), 18, 1.1);
          if (out) { UI.canto('¡Out en el plato!', Math.abs(tarde - tR) < .08 ? 'Por un pelito' : 'Lo sacaste', 'oro'); Son.grito(1); Est.animo = 2; Son.habla('d_asiste', { dura: 3 }); Son.cola('c_guante', { dura: 5 }); } else { UI.canto('¡Quieto!', 'Anota la carrera'); Son.uy(); Son.habla('r_llega', { dura: 3 }); }
        }
      } else { const q = t - T.cae; b.position.set(M.x + q * .9, Math.max(.05, M.y - 4 * q * q), M.z + q * 1.6); b.visible = true; rec.anim('parado', { ciclo: true, mezcla: .4 }); if (!E.q && t >= tR) { E.q = 1; amp.anim('quieto', { mezcla: .1 }); } }
      if (T.res && c.llego) { E.fuera ||= t + .35; if (t > E.fuera) ir(x, 2.7, 3.1, 1.7, dt); } // ya se decidió: se levanta y sale del plato
      if (T.res?.out && t > T.fin - 1.4 && !E.ens) { E.ens = 1; rec.anim('ensena', { mezcla: .25 }); }
      if (Math.abs(tA - tR) < .6 && t > tR - .42 && t < tR + .08 && !E.lento_) ritmo = .42; else if (t >= tR + .08) { ritmo = 1; E.lento_ = 1; }
      // cuando viene llegando, la cámara se mete al plato
      if (t > tR - 1.0) Cam.va_(V(al ? 3.9 : 2.9, al ? 1.7 : 1.15, al ? -3.4 : -2.5), V(-.55, .55, -.15), al ? 32 : 30, 4);
      if (T.fin !== null && t >= T.fin) { ritmo = 1; acaba(T.res); }
    };
  },

  /* ---------- El toque de bola ---------- */
  _toque(pl, m, E, S, acaba) {
    const TP = 1.4, TB = TP + .9 + .48, C = V(-.04, .82, .06), R = V(rnd(-2.0, 2.0), .04, rnd(-4.2, -2.2)), rueda = 1.0, D = Math.hypot(R.x, R.z - 1.55), llega = .2 + D / 5.0, tI = TB + Math.max(1.05, llega + .1), T = { tap: null, c: 0, S: 0, tPerf: 0, tiro: null, res: null, fin: null, va: false }, ayuda = (G.yo.catn || 0) < 4, b = Fx.bola;
    const nv = Dif.d().robo, tB1 = TB + 3.95 + gauss() * .14 - nv, ops = [1], corriendo = [];
    if (m.bases[1]) ops.push(2); if (m.bases[2]) ops.push(3); ops.sort();
    const fz = { 1: true, 2: !!m.bases[1], 3: !!(m.bases[1] && m.bases[2]) };
    const lleg = { 1: tB1, 2: m.bases[1] ? TB + 3.12 + gauss() * .16 - nv : 0, 3: m.bases[2] ? TB + 3.05 + gauss() * .16 - nv : 0 };
    // detrás de la bola, de cara al terreno
    const sitio = (() => { const a = Math.atan2(R.x, R.z - 1.2); return V(R.x - Math.sin(a) * .58 - Math.cos(a) * .06, 0, R.z - Math.cos(a) * .58 + Math.sin(a) * .06); })();
    UI.canto('Puede venir el toque', m.bases[2] ? 'Corredor en segunda' : 'Corredor en primera');
    E.bat.anim('bunt', { ciclo: true, mezcla: .6 });
    const bola = u => { const k = clamp(u / rueda), e = 1 - (1 - k) * (1 - k), h = u < .34 ? C.y * (1 - u / .34) * (1 - u / .34) + u * .3 : Math.abs(Math.sin((u - .34) * 9)) * .14 * Math.max(0, 1 - (u - .34) * 1.6); b.position.set(lerp(C.x, R.x, e), Math.max(.04, h), lerp(C.z, R.z, e)); };
    const recoge = (t, auto) => {
      T.c = auto ? 1 : Math.max(1, this.calidad(Math.abs(T.tap - tI))); Son.mascota(); Capa.aro(null); Fx.marca(false); UI.nota('');
      T.S = t + [0, .50, .34, .26][T.c]; T.tPerf = T.S + .18; S.est = 'tira'; S.ops = ops; if (T.c > 2) UI.pitch('A mano limpia'); else if (auto) UI.pitch('La recogiste, pero lento');
      const vT = Defensa.tiro(), tira = a => T.tPerf + .22 + Math.hypot(BASES[a].x - R.x, BASES[a].z - R.z) / vT + (fz[a] ? 0 : .16);
      // la que brilla: el de más adelante si da tiempo de sobra; si no, a primera
      S.mejor = [3, 2].find(a => ops.includes(a) && tira(a) < lleg[a] - .12) || 1; this.pide(ops, S.mejor, S.lanza);
    };
    S.lanza = a => { if (S.est !== 'tira' || E.t < T.S - .04 || !ops.includes(a)) return; Capa.bases(null); UI.nota(''); S.est = 'vuela'; T.tiro = this.tira(a, E.t, T.tPerf); };
    toque = () => { if (S.est === 'tira') return S.lanza(S.mejor); if (S.est !== 'corre') return; if (E.t < tI - .5) { T.va = true; Son.toca('clic', .5); return; } if (T.tap === null) { T.tap = E.t; Capa.aro(R, 1, Math.abs(T.tap - tI) < .09 ? 'bien' : 'ya'); } };
    const cubre = a => a === 1 ? campo[2] : a === 2 ? campo[3] : campo[4];
    ops.forEach(a => { cubre(a).ocupado = true; });
    return (t, dt) => {
      E.t = t;
      if (t < TB) { mirarA(E.bat, pit.g.position.x * .3 + 6, E.bat.g.position.z); E.bat.g.rotation.y = Math.PI / 2; }
      for (const q of corr) if (q !== E.bat && t < TB) { mirarA(q, 0, -18.4); q.anim('ventaja', { ciclo: true, mezcla: .3 }); }
      if (S.est === 'mira') {
        const enMano = this.pitcheo(t, TP, E);
        if (!enMano) { const u = clamp((t - TP - .9) / .48); b.visible = true; b.position.lerpVectors(E.P0, C, u); Fx.estela(true, b.position, '#ffffff', .4, .024, .14); }
        (rec.alcance ||= { p: V() }).p.set(C.x, .7, 1.0); rec.alcance.w = smooth((t - TB + .5) / .3);
        if (t >= TB) {
          S.est = 'corre'; rec.alcance = null; Son.batazo(.12); Fx.estela(false); UI.canto('¡Toque!', 'Sal a buscarla'); amp.g.visible = false; E.bat.lleva = false;
          corriendo.push(this.corredor(E.bat, .05, 1, TB + .28, tB1, { barre: false }));
          if (m.bases[1]) corriendo.push(this.corredor(E.de(1), 1 + 2.8 / 27.4, 2, TB + .1, lleg[2])); if (m.bases[2]) corriendo.push(this.corredor(E.de(2), 2 + 2.8 / 27.4, 3, TB + .1, lleg[3]));
          const al = Mo.w < Mo.h; Cam.vista = 0; Cam.corte(V(al ? 1.2 : 1.6, al ? 3.6 : 2.7, al ? 7.6 : 5.6), V(R.x * .4, .3, -5), al ? 36 : 33); Est.foco(V(R.x * .5, 0, -2), 8);
        }
      } else {
        for (const c of corriendo) c.paso(t, dt);
      }
      if (S.est === 'corre') {
        bola(t - TB); b.visible = true; rec.mira = b.position;
        if (t > TB + .2) { const dx = sitio.x - rec.g.position.x, dz = sitio.z - rec.g.position.z, d = Math.hypot(dx, dz), v = (T.va ? 5.6 : 4.8) + this.g() * .01; if (d > .1 && t < tI - .46) { const k = Math.min(d, v * dt); rec.g.position.x += dx / d * k; rec.g.position.z += dz / d * k; girar(rec, Math.atan2(dx, dz), dt, 14); marcha(rec, v); } else if (t >= tI - .46) { if (rec.act !== 'rola') rec.anim('rola', { t: Math.max(0, Pel.ev('rola.toca') - (tI - t)), mezcla: .14 }); rec.g.position.lerp(sitio, 1 - Math.exp(-12 * dt)); girar(rec, Math.atan2(R.x - rec.g.position.x, R.z - rec.g.position.z), dt, 14); } else rec.anim('listo', { ciclo: true, mezcla: .2 }); }
        Fx.marca(true, R, .7, T.tap !== null || T.va ? '#ffffff' : '#ffd21a', .7); if (T.tap === null) this.aro(R, t, tI, 'Recógela'); if (ayuda) UI.nota(T.tap !== null ? '' : Control.usa ? `${Control.l(0)} cuando el aro se cierre` : Tecla.pc ? 'Espacio cuando el aro se cierre' : 'Toca cuando el aro se cierre');
        if (t >= tI && (T.tap !== null || t >= tI + .1)) recoge(t, T.tap === null);
      } else if (S.est === 'tira') {
        rec.mano('R', b.position); this.ritmo(t, T.S, T.tPerf); const a = S.mejor; if (rec.act === 'rola' && rec.t > Pel.ev('rola.toca') + .12) rec.anim('armado', { ciclo: true, mezcla: .2 }); if (rec.act === 'armado') girar(rec, Math.atan2(BASES[a].x - rec.g.position.x, BASES[a].z - rec.g.position.z), dt, 10);
        if (t > T.S + 1.6) { Capa.bases(null); UI.nota(''); S.est = 'cierra'; T.res = { tipo: 'toque', a: 0, out: false, malo: false, bien: false }; T.fin = t + 1.4; UI.canto('Todos quietos', 'Te quedaste con la bola'); Son.uy(); }
      } else if (T.tiro) this.bolaTiro(T.tiro, t);
      // las bases se cubren
      for (const a of ops) { const q = cubre(a), B = BASES[a]; if (t < TB + .15) continue; const aqui = T.tiro && T.tiro.a === a, X = B.x + (a === 1 ? -.45 : a === 2 ? .1 : .45), Z = B.z + (a === 2 ? .6 : .2);
        if (ir(q, X, Z, 6.4, dt)) { const fa = aqui ? T.tiro.lleg - t : 9; girar(q, Math.atan2(R.x - B.x, R.z - B.z), dt, 12); if (aqui && !T.tiro.malo && fa < .34) q.anim(fz[a] ? 'estira' : 'toque', { t: fz[a] ? clamp(.36 - fa, 0, .36) : 0, mezcla: .1 }); else q.anim('listo', { ciclo: true, mezcla: .25 }); }
        if (aqui && !T.tiro.malo && t >= T.tiro.lleg) { q.mano('L', b.position); Fx.estela(false); } }
      if (T.tiro) {
        const x = T.tiro, tg = x.lleg + (fz[x.a] ? 0 : .14) + (x.q < 2 ? .05 : 0), r = lleg[x.a];
        if (!x.malo && Math.abs(tg - r) < .4 && t > Math.min(tg, r) - .36 && t < Math.max(tg, r) + .06) ritmo = .42; else if (ritmo < 1) ritmo = 1;
        if (t > x.t + x.dur * .4 && !E.base) { E.base = 1; const B = BASES[x.a], o = x.a === 1 ? BASES[0] : BASES[x.a - 1], d = V(B.x - o.x, 0, B.z - o.z).normalize(), per = V(-d.z, 0, d.x), al = Mo.w < Mo.h, s = x.a === 1 ? 1 : -1, k = al ? 1.18 : 1; this.ump(B, d); if (x.a === 1) { amp.g.position.copy(B).addScaledVector(d, 1.8).addScaledVector(per, .5); mirarA(amp, B.x, B.z); } Cam.vista = 0; Cam.corte(V(B.x + per.x * 4.6 * k * s + d.x * 2.0, 1.3, B.z + per.z * 4.6 * k * s + d.z * 2.0), V(B.x - d.x * 1.2, .95, B.z - d.z * 1.2), 36); Est.foco(B, 6); }
        if (!T.res && t >= (x.malo ? x.lleg + .35 : Math.max(tg, r) + .05)) {
          const out = !x.malo && tg < r; ritmo = 1; S.est = 'cierra'; T.fin = t + 2.2; T.res = { tipo: 'toque', a: x.a, out, malo: x.malo, bien: out };
          if (x.malo) { UI.canto('Tiro malo', 'Avanzan los corredores'); Son.uy(); Voz.error(); }
          else { amp.anim(out ? 'sacado' : 'quieto', { mezcla: .12 }); if (out) { UI.canto('¡Out!', x.a === 1 ? 'En primera' : `Sacaste al corredor en ${NB[x.a]}`, x.a > 1 ? 'oro' : ''); Son.grito(x.a > 1 ? 1 : .6); Voz.out(x.a, { fuera: [] }); } else { UI.canto('¡Quieto!', 'Llegó primero'); Son.uy(); Voz.quieto(); } }
        }
      }
      if (S.est === 'corre') { const al = Mo.w < Mo.h; Cam.va_(V(al ? 1.2 : 1.6, al ? 3.6 : 2.7, al ? 7.6 : 5.6), V((R.x + rec.g.position.x) * .3, .3, -4.6), al ? 36 : 33, 3); }
      if (T.fin !== null && t >= T.fin) { ritmo = 1; acaba(T.res); }
    };
  },

  /* ---------- Lo que queda: outs, bases, carreras y tus números ---------- */
  aplica(m, r) {
    const l = m.linea, B = m.bases; l.dj++; if (r.bien) l.dh++;
    if (r.tipo === 'robo') {
      l.ri = (l.ri || 0) + 1; if (r.out) { l.cs = (l.cs || 0) + 1; l.dg++; } if (r.malo) l.de++;
      this.robo_(m, r.R, r.out, r.malo ? 1 : 0);
      return r.out ? `sacaste robando en ${NB[r.out + 1]}` : r.malo ? 'tiro malo en el robo' : `se robaron la ${NB[r.R[0] + 1]}`;
    }
    if (r.tipo === 'tierra') {
      if (r.ok) { if (r.c > 2) l.dg++; return 'tapaste la bola'; } if (!r.c) l.de++; const n = B[3] ? 1 : 0; for (let k = 3; k > 0; k--) if (B[k]) { if (k < 3) B[k + 1] = B[k]; B[k] = 0; } P.anota(m, n); return n ? 'se fue la bola y anotó uno' : 'se fue la bola';
    }
    if (r.tipo === 'globo') { if (r.ok) { m.outs++; if (r.c > 2) l.dg++; return 'cogiste el foul'; } return 'se te cayó el foul'; }
    if (r.tipo === 'plato') {
      const n2 = B[2], n1 = B[1]; B[1] = B[2] = 0; m.hits[m.alta ? 0 : 1]++; B[1] = 'x'; if (n1) B[2] = n1; void n2;
      if (r.out) { m.outs++; l.dg++; return 'lo sacaste en el plato'; } if (r.cae) l.de++; P.anota(m, 1); return r.cae ? 'se te soltó en el plato' : 'anotó desde segunda';
    }
    // el toque: el bateador corre y los demás avanzan; el out sale de la base adonde tiraste
    const n1 = B[1], n2 = B[2]; if (r.malo) { l.de++; B[1] = 'x'; B[2] = n1; B[3] = n2; if (n1 && n2) { B[3] = n1; B[2] = 'x'; B[1] = 0; P.anota(m, 1); } return 'tiro malo en el toque'; }
    B[1] = B[2] = 0;
    if (r.out && r.a === 1) { m.outs++; if (n1) B[2] = n1; if (n2) B[3] = n2; return 'out en el toque'; }
    B[1] = 'x'; if (r.out && r.a === 2) { m.outs++; l.dg++; if (n2) B[3] = n2; return 'sacaste en segunda en el toque'; }
    if (r.out && r.a === 3) { m.outs++; l.dg++; if (n1) B[2] = n1; return 'sacaste en tercera en el toque'; }
    if (n1) B[2] = n1; if (n2) B[3] = n2; m.hits[m.alta ? 0 : 1]++; return 'se les dio el toque';
  },

  /* ---------- Dentro del partido ---------- */
  tutorial() {
    const l = Control.l, boton = Control.usa ? `Dale a ${l(0)}` : Tecla.pc ? 'Dale a la barra de espacio' : 'Toca';
    return UI.boton(`<h2>Te pones detrás del plato</h2><ol class="pasos"><li><b>${boton} cuando el aro se cierre</b> para recibir el lanzamiento o tapar la bola.</li><li><b>Si se van al robo,</b> recíbela y después escoge la base cuando el aro se cierre: el tiro sale duro y derecho.</li><li><b>En los globos y los toques,</b> sales a buscar la bola y la coges igual, con el aro.</li></ol><p class="nota">El guante te ayuda a recibir y tapar. El brazo, a que el tiro llegue antes.</p>`, 'Al plato');
  },
  async medio(m, ses) {
    if (!banca) hacerMiEquipo(colorMio(), localMio(), 8); const pl = this.plan(m); m.dv = 0; UI.vista = 'juego'; $('#pod').hidden = true;
    await Tele.cortina(); if (ses !== sesion) return false; cambiaLado(true); yo.g.visible = false; quitar(corr); UI.hud(m, 0, 0); UI.pitch(''); Son.entre(false); pintaPizarra(m);
    if (!G.yo.catn) { paso = () => {}; this.monta(m); await this.tutorial(); if (ses !== sesion) return false; }
    m.dn = (m.dn || 0) + 1; m.dent = m.ent; if (pl.tipo === 'robo') m.robos = (m.robos || 0) + 1;
    Tele.rotulo(colorMio(), G.yo.num, G.yo.nombre, `${m.alta ? 'Alta' : 'Baja'} del ${m.ent}, ${m.outs === 1 ? '1 out' : m.outs + ' outs'} · de catcher`); luego(1700, ses, () => Tele.rotulo());
    const r = await this.juega(pl, m, ses); if (ses !== sesion || !r) return false;
    const o0 = m.outs, c0 = m.el + m.yo, txt = this.aplica(m, r), c = m.el + m.yo - c0; m.outs = Math.min(3, m.outs); G.yo.catn = (G.yo.catn || 0) + 1; G.yo.defn = (G.yo.defn || 0) + 1; void o0;
    m.log.push(`Tú, de catcher: ${txt}${c && !txt.includes('anot') ? `, ${c === 1 ? 'una carrera' : `${c} carreras`}` : ''}`); if (m.log.length > 4) m.log.shift();
    this.limpia(); UI.hud(m, 0, 0); Tele.rotulo(); guardar(); cambiaLado(false); return true;
  },

  /* ---------- Práctica: diez jugadas detrás del plato ---------- */
  async practica() {
    const c = await campoPractica(); if (!c) return; const { ses, m } = c, L = ['robo', 'tierra', 'robo', 'globo', 'robo', 'toque', 'robo', 'plato', 'robo', 'robo'], N = L.length; hacerMiEquipo(miEq(), true, 8); let n = 0, bien = 0, cs = 0, ri = 0; UI.hudPractica('Jugadas', 0, N); cambiaLado(true);
    if (!G.yo.catn) { paso = () => {}; m.bases = [0, 'x', 0, 0]; this.monta(m); await this.tutorial(); if (ses !== sesion) return; }
    for (const tipo of L) {
      m.outs = rnd(2) | 0; m.ent = 1; m.dn = n; m.idx = (n * 2) % 9; m.alta = true; m.yo = 0; m.el = 0; m.bases = tipo === 'robo' ? [[0, 'x', 0, 0], [0, 0, 'x', 0], [0, 'x', 'x', 0]][n % 4 === 2 ? 1 : n % 9 === 8 ? 2 : 0].slice() : tipo === 'plato' ? [0, 0, 'x', 0] : tipo === 'globo' ? [0, 0, 0, 0] : [0, 'x', 0, 0];
      if (n) { await Tele.cortina(); if (ses !== sesion) return; } cambiaLado(true); UI.hudPractica('Jugadas', bien, N - n);
      const r = await this.juega({ tipo, R: this.robables(m) }, m, ses); if (ses !== sesion || !r) return; this.limpia(); n++; G.yo.catn = (G.yo.catn || 0) + 1; if (r.bien) bien++; if (tipo === 'robo') { ri++; if (r.out) cs++; } UI.hudPractica('Jugadas', bien, N - n);
    }
    sesion++; const rec_ = bien > (G.rcat || 0); if (rec_) G.rcat = bien; const pts = bien > 8 ? 5 : bien > 6 ? 3 : bien > 4 ? 2 : 1; G.yo.pts += pts; guardar(); UI.finPractica(`${bien} de ${N}`, `Sacaste ${cs} de ${ri} robando${rec_ ? ' · ¡Nuevo récord!' : ''}`, pts, () => this.practica());
  },

  /* ---------- Movimientos propios ---------- */
  listo: false,
  arma() {
    if (this.listo || !Fildeo.arma()) return this.listo; this.listo = true; const { graba, claves } = Fildeo;
    const CUC = { pel: [0, -.40, -.04], yaw: 0, cab_: 10, rol: 0, esp: 18, tor: 0, lado: 0, mX: 6, mY: 0, mL: [.10, .86, .46], fL: [-.2, .7, .7], nL: [-.2, -.1, 1], cL: [.8, -.6, -.2], mR: [-.18, .70, .18], fR: [.3, -.4, .9], nR: [1, 0, 0], cR: [-.8, -.5, -.3], pL: [.34, .106, .12], pR: [-.34, .106, 0], gL: 30, gR: -30, rL: .5, rR: .5, tL: 0, tR: 0 };
    const ARMADO = { pel: [0, -.13, 0], yaw: -62, cab_: 12, esp: 8, tor: -6, mX: 4, mL: [-.04, 1.22, .28], fL: [-.6, .4, .7], nL: [-.5, .1, -.85], cL: [.5, -.8, .3], mR: [-.14, 1.24, .20], fR: [.6, .4, .65], nR: [.6, -.1, .8], cR: [-.6, -.7, -.3], pL: [.03, .106, .30], pR: [-.07, .106, -.28], gL: -30, gR: -80, rL: .2, rR: .2, tR: 8 };
    // de las cuclillas a tirar: sube de un brinco, junta las manos y cambia los pies
    graba('popc', claves([0, CUC], [.13, { pel: [0, -.22, .02], yaw: -30, cab_: 12, esp: 12, pL: [.20, .106, .26], pR: [-.08, .17, -.08], mL: [.02, 1.10, .30], fL: [-.6, .4, .7], nL: [-.5, .1, -.85], mR: [-.08, 1.08, .24], fR: [.6, .4, .65], nR: [.6, -.1, .8], gL: -10, gR: -55, rL: .3, rR: .3, tR: 14 }], [.28, ARMADO], [.40, { tR: 6 }]), .28);
    // taparla: cae de rodillas, el mascotín entre las piernas y la barbilla abajo
    graba('bloqueo', claves([0, CUC], [.11, { pel: [0, -.50, .02], cab_: 26, esp: 16, mX: 30, pL: [.30, .14, -.16], pR: [-.30, .14, -.16], tL: 35, tR: 35, mL: [.06, .40, .44], fL: [0, -.9, .35], nL: [0, .1, 1], mR: [-.12, .44, .30], gL: 24, gR: -24, rL: .3, rR: .3 }], [.21, { pel: [0, -.55, .04], cab_: 34, esp: 20, mX: 38, pL: [.24, .12, -.34], pR: [-.24, .12, -.34], tL: 58, tR: 58, mL: [.03, .15, .40], fL: [0, -1, .1], nL: [0, 0, 1], cL: [.9, -.3, -.2], mR: [-.09, .22, .30], fR: [0, -1, .15], nR: [0, 0, 1], cR: [-.9, -.3, -.2] }], [.50, { pel: [0, -.56, .05], cab_: 36 }]), .21);
    // botar la careta antes de salir a buscar el globo
    graba('careta', claves([0, CUC], [.12, { pel: [0, -.20, 0], cab_: 4, esp: 8, mL: [.26, .98, .28], mR: [-.10, 1.36, .24], fR: [.6, .8, 0], nR: [.5, -.3, -.8], pL: [.26, .106, .10], pR: [-.26, .106, -.04] }], [.25, { pel: [0, -.10, 0], yaw: -16, mR: [-.54, 1.55, -.02], fR: [-.5, .8, -.3], cR: [-.9, -.2, -.3] }], [.45, { pel: [0, -.08, 0], yaw: 0, mR: [-.30, 1.02, .18], fR: [.1, -.3, 1], nR: [1, .2, 0] }]), .12);
    // el bateador que se cuadra: de frente al lanzador, rodillas dobladas y el bate atravesado sobre el plato
    const TOQUE = { pel: [0, -.16, .02], yaw: 68, cab_: 12, rol: 0, esp: 14, tor: 0, lado: 0, mX: 10, mY: 72, mL: [.34, 1.06, .10], fL: [.4, -.1, -.9], nL: [-.2, 1, 0], cL: [.3, -.9, -.3], mR: [.33, 1.09, .48], fR: [.9, .1, .2], nR: [0, -1, 0], cR: [-.5, -.8, -.3], pL: [.24, .106, .08], pR: [-.02, .106, -.26], gL: 58, gR: 42, rL: .3, rR: .3, tL: 0, tR: 0, bh: [.33, 1.07, .03], bd: [0, .08, 1] };
    graba('bunt', claves([0, TOQUE], [.35, { pel: [0, -.19, .02] }], [.70, { pel: [0, -.16, .02] }]), 0, true);
    return true;
  },
};
// si sales a mitad de jugada, la careta que botaste no se queda tirada en el terreno
{ const limpiarCampo0 = limpiarCampo; limpiarCampo = function () { Catcher.limpia(); return limpiarCampo0.apply(this, arguments); }; }
