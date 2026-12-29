// El derbi contra el reloj: un lanzamiento detrás de otro y a botarla hasta que suene la bocina. Lo usan el Juego de las Estrellas y el derbi en línea.
const Derbi = {
  D: null, SEG: 60, LARGO: 430, // pies que cuentan como tabla: dos de esas dan diez segundos más
  POZO: [], // las bolas que van volando
  bola() { let b = this.POZO.find(q => !q.viva); if (!b) { const m = new THREE.Mesh(Fx.bola.geometry, Fx.bola.material); m.castShadow = true; this.POZO.push(b = { m }); } b.viva = true; if (!b.m.parent) Mo.S.add(b.m); b.m.visible = true; return b; },
  fan: c => (Derbi.FAN ||= {})[c] ||= new THREE.MeshBasicMaterial({ color: new THREE.Color(c).lerp(new THREE.Color('#fff'), .35), transparent: true, opacity: .95 }), // la del otro, con el color de su equipo
  vuela(tr, o = {}) { const b = this.bola(); Object.assign(b, { tr, t: 0, hr: tr.hr, cruzo: false, bote: false, alCruzar: null, ...o }); b.m.material = o.fan ? this.fan(o.fan) : Fx.bola.material; b.m.castShadow = !o.fan; b.m.position.copy(tr.pts[0]); return b; },
  limpia() { for (const b of this.POZO) { b.viva = false; b.m.removeFromParent(); } this.D = null; $('#marca').className = ''; $('#hud').classList.remove('reloj'); },
  hud(ya) { // tu cuenta, el reloj y la del otro
    const D = this.D; if (!D) return; const s = Math.max(0, D.t), k = [D.a.hr, D.b?.hr, Math.ceil(s), D.b?.meta, D.extra].join(); if (!ya && k === D.k) return; const suma = D.vb !== D.b?.hr && D.b?.pies; D.k = k; D.vb = D.b?.hr; const l = (x, c) => `<div class="d2 ${c}" style="${colEq(x.e)}"><b>${esc(x.n)}</b><strong>${x.hr}</strong>${x === D.b && suma ? `<em>${x.pies} pies</em>` : ''}</div>`, lid = D.b && !D.b.meta && D.a.hr !== D.b.hr ? D.a.hr > D.b.hr ? 1 : 2 : 0; $('#hud').hidden = false; $('#marca').className = 'derbi2'; $('#marca').innerHTML = `${l(D.a, lid === 1 ? 'yo va' : 'yo')}<div class="rl ${s < 10.05 ? 'poco' : ''}"><strong>${s > 0 ? `${Math.ceil(s) / 60 | 0}:${String(Math.ceil(s) % 60).padStart(2, '0')}` : 'Última'}</strong><i style="transform:scaleX(${clamp(s / D.seg)})"></i></div>${D.b ? l(D.b, D.b.meta ? 'meta' : lid === 2 ? 'va' : '') : ''}`;
  },
  tick(dt) { // el reloj, las bolas en el aire y la cámara que las persigue un chin
    const D = this.D; for (const b of this.POZO) {
      if (!b.viva) continue; b.t += dt; const i = b.t / DT, P = b.tr.pts, a = Math.min(i | 0, P.length - 1), e = Math.min(a + 1, P.length - 1); b.m.position.lerpVectors(P[a], P[e], clamp(i - a)); b.m.rotation.x -= dt * 26; b.m.scale.setScalar(Math.max(1.3, Mo.C.position.distanceTo(b.m.position) * .062));
      if (b.hr && !b.cruzo && i > b.tr.cruce) { b.cruzo = true; b.alCruzar?.(); } if (!b.hr && !b.bote && b.tr.bote > 0 && i > b.tr.bote) { b.bote = true; Fx.polvo(P[b.tr.bote], 5, .7, '#76805a'); } if (a >= P.length - 1 || b.cruzo && b.m.position.y < .3 || b.t > 7) { b.viva = false; b.m.visible = false; }
    }
    if (!D || UI.pausa) return; if (D.corre) { const s0 = D.t; D.t -= dt / Math.max(.2, ritmo); if (D.tope && performance.now() > D.tope) D.t = Math.min(D.t, 0); D.cada?.(D.t); if (s0 > 10 && D.t <= 10) { Son.cola('dl_diez', { dura: 1.5 }); } if (D.t <= 0 && s0 > 0) { Son.toca('jonron', .35, { vel: .7 }); D.alCero?.(); } this.hud(); }
    if (D.sigue?.viva && D.sigue.t < D.ve) { const b = D.sigue.m.position, Q = V(.34 * lado(), 2.3, 10.4); Cam.va_(Q, V(b.x * .72, Math.min(b.y * .74 + .4, 26), -14), 24, 5); }
  },
  // un turno entero. op: { ses, seg, nv, at, a, b, alHr, auto }. auto: cuántos bota el que no eres tú
  async turno(op) {
    const D = this.D = { t: op.seg, seg: op.seg, a: { hr: 0, ...op.a }, b: op.b || null, corre: false, largos: 0, racha: 0, mejor: 0, tiros: 0, extra: false, ve: 0, tope: op.tope || 0, cada: op.cada }, ses = op.ses, auto = op.auto; this.hud(true); Fx.zona.visible = !auto; let n = 0; const falta = () => auto === undefined ? D.t > 0 : D.a.hr < auto && !D.salta;
    while (falta() || !n) {
      const z = auto === undefined ? null : { tipo: 'Recta', x: rnd(-.12, .12), y: rnd(.78, .98), T: 1.12, mph: 74 + rnd(8) | 0, q: 1, k: 0 }; let R = null; if (z) { const va = Math.random() < (n < 1 || D.a.hr + (6 - n) <= auto ? .86 : .62); R = { res: 'contacto', a: [z.x, z.y - .02], e: 0, pod: 0, c: this.golpe(z, va) }; ritmo = 1.35; }
      D.corre = true; const p = lanzamiento(op.nv, true, { at: op.at, salto: n ? .85 : .25, ...(z ? { dado: z, remoto: () => R } : {}) }); if (auto !== undefined) toque = () => { D.salta = true; }; const r = await p; if (ses !== sesion) return null; n++; D.tiros++; paso = () => {}; Fx.bola.visible = false;
      if (r.res === 'contacto') {
        const c = r.c; if (!z) this.sube(c); const tr = F.trayecto(c.vel, c.la, c.yaw, r.obj), pies = Math.round(tr.dist * 3.28); if (!z) UI.pitch(tr.hr ? `${lectura(r, op.at, op.nv)} · ${Math.round(c.vel * 2.237)} mph · ${Math.round(c.la)}°` : tr.foul ? 'Foul' : `${pies} pies, se quedó corta`); op.alGolpe?.(c, r.obj, tr);
        const b = this.vuela(tr, { alCruzar: () => { if (ses !== sesion) return; Son.grito(pies > this.LARGO ? .9 : .55); Est.animo = Math.max(Est.animo, 1.3); if (pies > this.LARGO) Fx.fuegos(2, [['#ffd23f', '#fff6e0'], [D.a.e.c, '#fff']]); } }); D.sigue = tr.hr || pies > 340 && !tr.foul ? b : null; D.ve = tr.hr ? .95 : .6;
        if (tr.hr) { D.a.hr++; D.racha++; D.mejor = Math.max(D.mejor, pies); UI.canto(pies > this.LARGO ? '¡Tabla!' : ['¡Se fue!', '¡Adiós!', '¡Otra más!'][D.a.hr % 3], `${pies} pies`, 'oro'); Control.vibra(1, .8, 260); Son.toca('jonron', .5); if (pies > this.LARGO && ++D.largos === 2 && !D.extra && op.seg > 30 && auto === undefined) { D.extra = true; D.t += 10; luego(700, ses, () => UI.canto('+10 segundos', 'Dos tablas de más de 430 pies', 'oro')); } if (D.racha === 3) Son.cola('dl_racha', { dura: 1.5 }); else if (D.a.hr % 4 === 1 && pies > 415) Son.cola('c_dl', { dura: 1.2 }); this.hud(true); op.alHr?.(D.a.hr, pies, c, r.obj); if (z && D.a.hr >= auto) { await espera(1100); break; } if (op.hasta && D.a.hr >= op.hasta) { D.corre = false; Son.grito(1); await espera(900); if (ses !== sesion) return null; UI.canto('¡Lo pasaste!', `${D.a.hr} a ${D.b.hr}`, 'oro'); Son.cola('dl_gana', { dura: 2 }); await espera(1700); toque = null; return ses === sesion ? { hr: D.a.hr, mejor: D.mejor, tiros: D.tiros } : null; } }
        else D.racha = 0;
        await espera(tr.hr ? 860 : 480); if (ses !== sesion) return null; if (z && n > 5) D.salta = true;
      } else { D.racha = 0; if (r.res === 'abanico') UI.pitch(r.lejos ? Pci.lejos() : lectura(r, op.at, op.nv)); await espera(60); if (ses !== sesion) return null; }
    }
    D.corre = false; ritmo = 1; toque = null; if (auto !== undefined) { while (D.a.hr < auto) { D.a.hr++; Son.toca('clic', .3); this.hud(true); await espera(110); if (ses !== sesion) return null; } } else { D.t = 0; this.hud(true); UI.canto('¡Tiempo!', `${D.a.hr} ${D.a.hr === 1 ? 'jonrón' : 'jonrones'}`); Son.di('dl_tiempo'); Son.grito(.6); await espera(1500); if (ses !== sesion) return null; }
    return { hr: D.a.hr, mejor: D.mejor, tiros: D.tiros };
  },
  sube(c) { c.vel += 2.2; if (c.la > -5 && c.la < 30) c.la += 6; }, // en el derbi todo el mundo le tira para arriba
  golpe(z, va) { for (let i = 0; i < 60; i++) { const c = { q: va ? .95 : .5, vel: va ? rnd(44.5, 50) : rnd(33, 42), la: va ? rnd(23, 36) : rnd(6, 42), yaw: rnd(-34, 34) }, tr = F.trayecto(c.vel, c.la, c.yaw, V(z.x, z.y, 0)); if (!!tr.hr === va && !tr.foul) return c; } return { q: .5, vel: 38, la: 20, yaw: 5 }; },
};
