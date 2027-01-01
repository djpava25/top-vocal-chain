// La fiesta del jonrón: el equipo sale del dugout, te espera en home, te ponen la cadena y la celebran contigo.
const Fiesta = {
  /* ---------- La cadena: eslabones gruesos y un medallón con la letra del equipo. Se arma una sola vez ---------- */
  EJE: V(0, 1.615, .03), // de ahí cuelga: el cuello del que la lleva, o las manos del que la trae
  arma() {
    if (this.g) return this.g; const M = (x, y, z) => [[x, y, z], [-x, y, z]], [a, b, c, d, e] = [M(.078, 1.648, -.036), M(.114, 1.612, .034), M(.121, 1.535, .122), M(.108, 1.43, .186), M(.070, 1.325, .208)], L = [[0, 1.658, -.06], a[0], b[0], c[0], d[0], e[0], [.026, 1.262, .214], [-.026, 1.262, .214], e[1], d[1], c[1], b[1], a[1]].map(p => V(...p)), cu = new THREE.CatmullRomCurve3(L, true, 'centripetal'), n = 38, t = new THREE.TorusGeometry(.0158, .0058, 6, 12), P = [], N_ = [], I_ = [], m = new THREE.Matrix4(), q = new THREE.Quaternion(), s = V(1, 1.55, 1), v = V(), Y = V(0, 1, 0), na = new THREE.Matrix3();
    for (let i = 0; i < n; i++) { const u = i / n, p = cu.getPointAt(u), h = cu.getTangentAt(u); q.setFromUnitVectors(Y, h).multiply(new THREE.Quaternion().setFromAxisAngle(Y, i % 2 ? .35 : .35 + Math.PI / 2)); m.compose(p.sub(this.EJE), q, s); na.getNormalMatrix(m); const o = P.length / 3, a_ = t.attributes; for (let k = 0; k < a_.position.count; k++) { v.fromBufferAttribute(a_.position, k).applyMatrix4(m); P.push(v.x, v.y, v.z); v.fromBufferAttribute(a_.normal, k).applyMatrix3(na).normalize(); N_.push(v.x, v.y, v.z); } for (const k of t.index.array) I_.push(k + o); }
    const ge = new THREE.BufferGeometry(); ge.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); ge.setAttribute('normal', new THREE.Float32BufferAttribute(N_, 3)); ge.setIndex(I_); t.dispose();
    const oro = new THREE.MeshStandardMaterial({ color: '#ffc648', metalness: 1, roughness: .27 }), g = new THREE.Group(), cad = new THREE.Mesh(ge, oro), med = new THREE.Group(); cad.castShadow = true; med.position.set(0, 1.245, .222).sub(this.EJE);
    const aro = new THREE.Mesh(new THREE.TorusGeometry(.088, .0115, 8, 40), oro), arg = new THREE.Mesh(new THREE.TorusGeometry(.015, .0052, 6, 14), oro), dis = new THREE.Mesh(new THREE.CylinderGeometry(.087, .087, .014, 40), [oro, new THREE.MeshStandardMaterial({ roughness: .34, metalness: .15 }), oro]); aro.position.y = dis.position.y = -.108; arg.position.y = -.008; dis.rotation.x = Math.PI / 2; aro.castShadow = true; med.add(aro, arg, dis); g.add(cad, med); g.visible = false; this.med = med; this.cara = dis.material[1]; return this.g = g;
  },
  // La cara del medallón: la letra de la gorra con piedritas alrededor
  letra(e, zurdo, ve) { // ve: el de un creador verificado lleva su V
    const k = [e.id, e.ini, e.c, ve ? 1 : 0].join(); if (this.k !== k) { this.k = k; const c = document.createElement('canvas'); c.width = c.height = 192; const x = c.getContext('2d'), os = e.osc; x.fillStyle = os ? '#131313' : e.c; x.fillRect(0, 0, 192, 192); const r = x.createRadialGradient(70, 60, 10, 96, 96, 110); r.addColorStop(0, '#ffffff40'); r.addColorStop(1, '#00000038'); x.fillStyle = r; x.fillRect(0, 0, 192, 192);
      for (let i = 0; i < 26; i++) { const a = i / 26 * Math.PI * 2, X = 96 + Math.cos(a) * 80, Y = 96 + Math.sin(a) * 80; x.fillStyle = '#ffffff'; x.beginPath(); x.arc(X, Y, 5.6, 0, 7); x.fill(); x.fillStyle = '#9fc4ff'; x.beginPath(); x.arc(X + 1.4, Y + 1.6, 2.6, 0, 7); x.fill(); }
      const t = ve ? '' : String(e.ini || e.ap || 'B').slice(0, 3), cur = t.length < 3; if (ve) Cr.pinta(x, 96, 96, 71); x.textAlign = 'center'; x.textBaseline = 'middle'; x.font = cur ? `${t.length > 1 ? 92 : 118}px Molle,"Saira Condensed",cursive` : '900 74px "Saira Condensed",sans-serif'; x.lineJoin = 'round'; x.lineWidth = 9; x.strokeStyle = '#00000088'; x.strokeText(t, 94, 100, 128); x.fillStyle = os ? e.c : e.c2 && e.c2 !== e.c ? e.c2 : '#fff'; x.fillText(t, 94, 100, 128);
      const tx = new THREE.CanvasTexture(c); tx.colorSpace = THREE.SRGBColorSpace; tx.anisotropy = 4; tx.center.set(.5, .5); tx.rotation = Math.PI / 2; this.cara.map?.dispose(); this.cara.map = tx; this.cara.needsUpdate = true; } this.med.scale.x = zurdo ? -1 : 1;
  },
  quita() { if (this.g) { this.g.removeFromParent(); this.g.visible = false; } this.modo = ''; this.cs?.removeFromParent(); this.cs = null; },
  // Cada cuadro: en la mano del que corre, abierta entre sus dos manos, o colgada del cuello con su peso
  lleva(modo, m, dt, w = 0) {
    const g = this.arma(), de = this.modo !== modo; this.modo = modo; g.visible = true;
    if (modo === 'puesta') { const h = m.huesoDe('col2'); if (g.parent !== h) { h.add(g); g.position.copy(this.EJE).sub(h.userData.o || (h.userData.o = m.origen('col2'))); g.position.z += [0, 0, .022, .032][m.o.forma || 0]; /* que no se le hunda en el pecho */ g.rotation.set(0, 0, 0); g.scale.set(1, 1, 1); this.a = 0; this.v = 0; this.y = null; } h.getWorldQuaternion(this.q ||= new THREE.Quaternion()).invert(); const d = (this.d ||= V()).set(0, -1, 0).applyQuaternion(this.q), y = m.hueso('col2').y, vy = this.y === null || !dt ? 0 : (y - this.y) / dt, ac = dt ? clamp((vy - (this.vy || 0)) / dt, -60, 60) : 0; this.y = y; this.vy = vy; const me = Math.max(0, Math.atan2(d.z, -d.y)); this.v += ((me - this.a) * 70 - this.v * 6.5 - Math.min(0, ac + 6) * .16) * dt; this.a += this.v * dt; if (this.a < 0) { this.a = 0; this.v = Math.abs(this.v) * .3; } g.rotation.x = -Math.min(1.1, this.a); g.rotation.z = clamp(Math.atan2(d.x, -d.y), -.5, .5) * .5; return; }
    if (g.parent !== Mo.S) { Mo.S.add(g); g.rotation.set(0, 0, 0); } const p = m.mano('R', _p); if (modo === 'mano') { const t = reloj * 9; g.scale.set(.34, 1, .55); g.rotation.set(Math.sin(t) * .28, m.g.rotation.y, Math.cos(t * .7) * .16, 'YXZ'); g.position.copy(p).add(V(0, -.045, 0)); return; }
    const l = m.mano('L', _q); g.scale.set(lerp(1.42, 1.06, w), 1, lerp(1.1, 1, w)); g.rotation.set(0, m.g.rotation.y + Math.PI, 0); g.position.copy(p).add(l).multiplyScalar(.5); g.position.y += lerp(.0, .02, w); void de;
  },
  /* ---------- Los compañeros: los del terreno sin guante, y dos con casco. Si no hay equipo armado, se crean ---------- */
  gente(e, local) {
    const U = uniforme(e, local), L = []; if (banca && Defensa.i() >= 0) for (const m of banca.mio.campo) if (!m.yo && L.length < 7) { m.prest = true; if (m.piezas.guante) m.piezas.guante.visible = false; L.push(m); }
    const n0 = L.length, faltan = [n0 < 5 ? 7 - n0 : 0, 2]; for (let t = 0; t < 2; t++) for (let i = 0; i < faltan[t]; i++) { const c = t === 1, k = i + t * 7, m = Pel.crear(conTexto({ ...(e.ae ? uniforme(e, local, k) : U), tipo: c ? 'corr' : 'npc', sinGuante: 1, cara: [1, 7, 5, 3, 9, 2, 10, 8, 4][k], barba: [0, 1, 2, 0, 3, 0, 1, 2, 0][k], medias: k % 3 === 1 ? 1 : 0, num: String([10, 23, 44, 28, 5, 17, 31, 13, 2][k]), apellido: apell()[(k * 5 + 2) % 20], chico: 1 })); Mo.S.add(m.g); L.push(m); }
    for (const m of L) { m.g.visible = true; m.mira = null; m.vel = 1; m.puno = [.25, .25]; amigos.push(m); } return L;
  },
  recoge() { this.quita(); this.L = null; for (const m of amigos) if (m.prest) { m.prest = false; m.mira = null; m.vel = 1; m.puno = [.35, .35]; if (m.piezas.guante) m.piezas.guante.visible = true; m.g.visible = false; if (m.casa) m.g.position.copy(m.casa); } const L = amigos.filter(m => !m.casa || !banca?.mio.campo.includes(m)); amigos.length = 0; quitar(L); },
};

/* ---------- Las tres tomas: la vuelta, el dugout que se vacía y la cadena en home ---------- */
function celebrarHR(j) {
  return new Promise(fin => {
    const ses = sesion, e = colorMio(), t0 = reloj, k = lado(), al = Mo.w / Mo.h < 1, VU = Perreo.vuelta(j), alta = VU === 'v_corazon' || VU === 'v_punos' ? .16 : 0, fv = VU === 'festeja' ? 23 : 25, lat = VU === 'v_oido' ? -1.7 * k : 1; let fase = 0, tF = reloj, listo = false; Est.animo = 1.6; limpiaBolas(); quitar(corr); const ya = !!Fiesta.L && Fiesta.para === ses && Fiesta.L.every(m => !m.fuera && amigos.includes(m)); if (!ya) Fiesta.recoge(); const L = ya ? Fiesta.L : Fiesta.gente(e, localMio()), trae = L[0], BA = Perreo.baile(j, L, e, al); Fiesta.arma(); Fiesta.letra(e, yo.zurdo, yo.o.dije);
    campo.forEach(m => { if (m !== pit) m.g.position.copy(m.casa); m.anim('parado', { ciclo: true, mezcla: 0 }); }); verReceptor(false); recogerBate(); yo.lleva = false; yo.g.visible = true; yo.casco(true); yo.sale = null; yo.mira = null; yo.puno = [.4, .3]; yo.vel = 1; Cam.vista = 0; Cam.vx = 0;
    const acaba = () => { if (listo) return; listo = true; toque = null; paso = null; BA?.fin(); yo.g.rotation.z = 0; Tele.nitido(); Fiesta.recoge(); yo.mira = null; yo.vel = 1; fin(); }; toque = () => { if (reloj - t0 < .6 || reloj - tF < .35) return; if (Du.on && AL && !AL.mio) return acaba(); fase < 2 ? home() : BA && reloj - tF < TB - .3 ? (tF = reloj - TB) : acaba(); }; // un toque lleva al home, otro al baile, y otro sigue el juego. En línea, el que no la botó sale con uno solo
    /* 1. la vuelta: doblando por tercera, con la mano arriba */
    let s = 1.12; const v = 3.1, sig = () => { ruta(s, 4, _p); const h = yo.g.rotation.y, d = V(Math.sin(h), 0, Math.cos(h)), l = V(d.z, 0, -d.x); return [_p.clone().addScaledVector(d, 4.3).addScaledVector(l, lat).setY(1.28), _p.clone().addScaledVector(d, .3).setY(1.22 + alta)]; };
    L.forEach(m => { m.g.visible = false; }); ruta(s, 4, yo.g.position); correr(yo, s, 4, .5, v, VU); { const [p, m] = sig(); Cam.corte(p, m, fv); }
    /* 2. se vacía el dugout: saltan la baranda y arrancan para home */
    let sal = null; const dugout = () => {
      fase = 1; tF = reloj; yo.g.visible = false; yo.g.rotation.z = 0; const D = (Est.info?.dug || []).filter(q => q[3] < 0), n = D[0] ? V(Math.sin(D[0][4]), 0, Math.cos(D[0][4])) : V(.94, 0, -.34), A = D[0] ? V(D[0][0], 0, D[0][2]).addScaledVector(n, 1.1) : V(-12.4, 0, 2.2), B = D[1] ? V(D[1][0], 0, D[1][2]).addScaledVector(V(Math.sin(D[1][4]), 0, Math.cos(D[1][4])), 1.1) : V(-12.9, 0, -2.6), C = A.clone().lerp(B, .45), hay = !!D[0];
      sal = L.map((m, i) => { const u = [.42, .12, .74, .28, .95, .56, .02, .85, .36][i % 9], p = A.clone().lerp(B, u), h = V(-p.x, 0, -p.z).normalize(), r = [.30, .12, .20, -.10, .02, -.34, -.22, -.42, -.55][i % 9]; m.g.visible = true; m.g.rotation.y = Math.atan2(h.x, h.z); m.anim('corre', { ciclo: true, t: i * .23, mezcla: 0 }); m.vel = 1; m.puno = [.4, .4]; return { m, p, h, n, r, v: 5.3 + (i % 3) * .35, salto: hay && i % 2 === 0 }; });
      hC.set(-C.x, 0, -C.z).normalize(); a_.copy(C).addScaledVector(n, hay ? 4.6 : 3.4).addScaledVector(hC, hay ? 8.6 : 7.6).setY(1.28); b_.copy(C).addScaledVector(hC, .7).setY(1.05); Cam.corte(a_, b_, al ? 26 : 21); Est.foco(C.clone().addScaledVector(hC, 3.5), 9); Est.animo = 1.7; Son.grito(.8); Cab.salen?.();
    };
    const a_ = V(), b_ = V(), hC = V();
    /* 2b. si ya salieron a buscarlo a la raya de primera, lo que se ve es el abrazo con el coach de tercera */
    const T3 = BASES[3], CO = L[3], hT = V(-.62, 0, .78); let abr = false;
    const tercera = () => { fase = 1; tF = reloj; abr = false; yo.g.rotation.z = 0; CO.g.visible = true; CO.casco?.(true); CO.g.position.set(T3.x - .55, 0, T3.z + 1.15); CO.anim('llama', { ciclo: true, mezcla: 0 }); CO.vel = 1; hT.set(-.70, 0, .71); yo.g.position.copy(CO.g.position).addScaledVector(hT, -3.0).add(_v2.set(-hT.z, 0, hT.x).multiplyScalar(.12 * k)); yo.g.rotation.y = Math.atan2(hT.x, hT.z); CO.g.rotation.y = yo.g.rotation.y + Math.PI; yo.vel = 1; yo.mira = null; yo.anim('trote', { ciclo: true, mezcla: 0 }); };
    const coach = (t, dt) => {
      const c = CO.g.position, q = _v2.copy(c).addScaledVector(hT, -.46).add(_q.set(-hT.z, 0, hT.x).multiplyScalar(.12 * k)), d = q.distanceTo(yo.g.position); if (!abr) { if (d > .22) { yo.g.position.addScaledVector(hT, Math.min(d - .1, 3.0 * dt)); marcha(yo, 3.0); } else { abr = true; yo.vel = CO.vel = 1; yo.puno = [.2, .2]; CO.puno = [.2, .2]; yo.anim('abraza', { ciclo: true, mezcla: .2 }); CO.anim(yo.zurdo ? 'abrazaz' : 'abraza', { ciclo: true, t: .3, mezcla: .2 }); Son.grito(.7); } }
      else yo.g.position.lerp(q, 1 - Math.exp(-14 * dt));
      const m = _q.copy(c).addScaledVector(hT, -.25).setY(al ? 1.46 : 1.22), u = clamp(t / 2.1); Cam.corte(a_.copy(m).add(b_.set(lerp(3.5, 3.0, u), .30, lerp(2.0, 3.0, u)).multiplyScalar(al ? 1.25 : 1)), m, al ? 30 : 26); Tele.enfoca(3.9, 1.3, 1.1); Est.foco(m, 3); if (t > 2.1) home();
    };
    /* 3. en home: pisa, le da gracias al cielo, baja la cabeza y le ponen la cadena */
    const F0 = V(-.93, 0, -.37).normalize(), ANG = Math.atan2(F0.x, F0.z), T1 = .42, TC = 1.62, PON = TC + Pel.ev('corona.pone'), LEV = TC + Pel.ev('cadenon.sube'), GRI = TC + Pel.ev('cadenon.grita'), TB = TC + Pel.dur('cadenon') - .45, FIN = BA ? TB + BA.dur : TC + Pel.dur('cadenon') + 3.0;
    const SIT = [[-.62, -.245], [.12, .98], [.98, .30], [-.92, .92], [.80, 1.12], [-1.62, .30], [1.60, .72], [1.18, -.42], [-1.72, 1.12]], LLE = [1.42, .95, .2, 1.25, 1.45, 1.6, 1.85, .2, 2.0], QUE = ['corona', 'palmea', 'aplaude', 'brinca', 'brinca2', 'aplaude', 'brinca', 'aplaude', 'brinca2']; let puesta = false, gri = false, baila = false, dijo = false;
    const home = () => {
      fase = 2; tF = reloj; yo.g.visible = true; yo.g.rotation.z = 0; yo.puno = [.3, .3]; if (rec) { verReceptor(true); rec.g.position.set(2.1, 0, 2.3); mirarA(rec, 0, 0); rec.anim('parado', { ciclo: true, mezcla: 0 }); amp.g.position.set(3.0, 0, 1.0); mirarA(amp, 0, 0); amp.anim('parado', { ciclo: true, t: 2, mezcla: 0 }); }
      yo.g.position.set(-1.15, 0, -1.15); yo.g.rotation.y = Math.PI / 4; yo.anim('trote', { ciclo: true, mezcla: 0 }); yo.vel = 1;
      L.forEach((m, i) => { const [x, z] = SIT[i] || [1.9, 1.6], t = LLE[i] ?? 2; m.vaA = { x, z, t, que: QUE[i] || 'brinca', ya: false }; const q = Math.max(0, t) * 4.9, d = V(-.97, 0, .24).applyAxisAngle(YB, (i % 3 - 1) * .13); m.vel = 1; m.g.visible = true; if (t < .3) { m.g.position.set(x, 0, z); mirarA(m, 0, 0); m.vaA.ya = true; m.anim(m.vaA.que, { ciclo: true, t: i * .17, mezcla: 0 }); } else { m.g.position.set(x + d.x * q, 0, z + d.z * q); m.anim('corre', { ciclo: true, t: i * .21, mezcla: 0 }); m.g.rotation.y = Math.atan2(-d.x, -d.z); } });
      Cam.corte(V(-.95, 1.42, al ? -4.5 : -4.9), V(-.28, 1.12, 0), al ? 31 : 27); Est.foco(V(0, 0, 0), 6); Est.animo = 1.8; Son.toca('cohete', .4); Cab.fiesta();
    };
    paso = (_, dt) => {
      if (ses !== sesion) { listo = true; BA?.fin(); return; } const t = reloj - tF; if (BA && fase === 2) BA.antes(t - TB);
      if (!fase) { s += v / 27.4 * dt; correr(yo, s, 4, dt, v, VU); Perreo.brazos(VU, t); const [p, m] = sig(); Cam.va_(p, m, fv, 7); Tele.enfoca(4.3, 1.1, 1.3); Est.foco(yo.g.position, 3); if (t > 2.3) ya ? tercera() : dugout(); return; }
      if (fase === 1 && ya) { coach(t, dt); return; }
      if (fase === 1) {
        for (const q of sal) { const w = t + q.r + .30, g = q.m.g.position; if (q.salto && w < .55) { const u = clamp(w / .55); g.copy(q.p).addScaledVector(q.n, lerp(-.95, .85, u)); g.y = lerp(-.42, 0, u) + 4 * .98 * u * (1 - u); q.m.vel = .35; } else { const z = Math.max(0, w - (q.salto ? .55 : 0)); if (w < 0) { g.copy(q.p).addScaledVector(q.n, -1.3).setY(-.9); } else { g.copy(q.p).addScaledVector(q.n, q.salto ? .85 : -.2).addScaledVector(q.h, q.v * z); g.y = 0; q.m.vel = q.v / Pel.vel('corre'); } } }
        Fiesta.lleva('mano', trae, dt); const z = smooth(t / 1.7); Cam.va_(_v2.copy(a_).addScaledVector(hC, t * 1.1), _q.copy(b_).addScaledVector(hC, t * 2.9), al ? lerp(26, 40, z) : lerp(21, 32, z), 7); Tele.nitido(); if (t > 1.75) home(); return;
      }
      /* tú */
      const y = yo.g.position; if (t < T1) { const u = t / T1; y.set(lerp(-1.15, 0, u), 0, lerp(-1.15, 0, u)); marcha(yo, 3.6); } else if (t < TC) { if (yo.act !== 'cielo') { yo.vel = 1; yo.puno = [.15, .15]; yo.anim('cielo', { mezcla: .14 }); Fx.polvo(y, 8, .9); } y.set(0, 0, 0); girar(yo, ANG + .35, dt, t > TC - .5 ? 7 : 2); }
      else if (BA && t >= TB) BA.tu(t - TB, dt);
      else if (t < TC + Pel.dur('cadenon') - .1) { if (yo.act !== 'cadenon') yo.anim('cadenon', { mezcla: .22 }); yo.puno = t > LEV + .2 && t < GRI - .2 ? [.2, .85] : [.2, .2]; girar(yo, t < LEV - .05 ? ANG : Math.PI + .25, dt, t < LEV ? 9 : 5); yo.mira = t > LEV + .3 && t < GRI ? Mo.C.position : null; }
      else { if (!baila) { baila = true; yo.mira = null; yo.puno = [.4, .3]; yo.anim(rnd() < .5 ? 'baila' : 'baila2', { mezcla: .35 }); } girar(yo, Math.atan2(Mo.C.position.x, Mo.C.position.z), dt, 5); }
      /* los demás */
      L.forEach((m, i) => { const a = m.vaA; if (!a) return; if (BA && t > GRI + .3) { a.ya = true; BA.coro(m, i, t - TB, dt); return; } if (!a.ya) { const g = m.g.position, D = Math.hypot(a.x - g.x, a.z - g.z), f = a.t - t; if (D < .10 || f < .02) { a.ya = true; g.set(a.x, 0, a.z); m.vel = 1; m.puno = i ? [.2, .2] : [.6, .6]; if (i) m.anim(a.que, { ciclo: true, t: i * .17, mezcla: .22 }); } else { const vv = clamp(D / Math.max(.05, f), 2.2, 6.4); g.x += (a.x - g.x) / D * vv * dt; g.z += (a.z - g.z) / D * vv * dt; girar(m, Math.atan2(a.x - g.x, a.z - g.z), dt, 9); marcha(m, vv); } return; }
        if (!i) { if (t > TC && m.act !== 'corona' && !a.fin) { a.fin = 1; m.anim('corona', { mezcla: .2 }); } if (a.fin && m.t > Pel.dur('corona') - .1 && m.act === 'corona') { m.puno = [.2, .2]; m.anim('brinca', { ciclo: true, mezcla: .25 }); a.x = -1.12; a.z = .10; } if (a.fin && m.act === 'brinca') { const g = m.g.position; g.x = lerp(g.x, a.x, 1 - Math.exp(-3 * dt)); g.z = lerp(g.z, a.z, 1 - Math.exp(-3 * dt)); } }
        else if (t > GRI - .05 && !a.br) { a.br = 1; m.anim(i % 3 === 2 ? 'brinca2' : 'brinca', { ciclo: true, t: i % 2 * .1, mezcla: .2 }); } else if (t > GRI + 2.6 + i * .12 && !a.ap) { a.ap = 1; m.anim(['aplaude', 'celebra', 'brinca2'][i % 3], { ciclo: true, t: i * .3, mezcla: .3 }); }
        girar(m, Math.atan2(y.x - m.g.position.x, y.z - m.g.position.z), dt, 10); });
      /* la cadena */
      if (t < PON) Fiesta.lleva(trae.vaA.ya && t > TC - .15 ? 'dos' : 'mano', trae, dt, clamp((t - PON + .3) / .3)); else { if (!puesta) { puesta = true; Son.tilin?.(); try { navigator.vibrate?.(35); } catch {} } Fiesta.lleva('puesta', yo, dt); }
      if (!dijo && t > PON - .35) { dijo = true; Cab.cadena?.(); } if (!gri && t > GRI) { gri = true; Son.grito(1); Est.animo = 1.9; Fx.fuegos(5, [[e.c, '#fff'], ['#ffd23f', '#fff6e0'], [e.c2 || '#fff', '#fff']]); }
      /* la cámara camina alrededor, como la del terreno */
      if (BA && t >= TB) { BA.camara(t - TB); if (BA.acabo(t - TB)) setTimeout(acaba); return; }
      const u = clamp(t / FIN), c = smooth((t - LEV) / 1.1), g_ = smooth((t - GRI - .1) / 1.2), x = lerp(lerp(-.95, .10, u), .25, g_), z = lerp(al ? -4.5 : -4.9, al ? -3.7 : -4.1, c * (1 - g_ * .55)); Cam.va_(V(x + Math.sin(t * .5) * .10, lerp(1.42, 1.28, c), z), V(lerp(-.28, -.04, c), lerp(1.12, 1.18, c), 0), al ? lerp(31, 36, g_) : lerp(27, 28, g_), 5); Tele.enfoca(-z, 2.4, .26); Est.foco(V(0, 0, .2), 6); if (t > FIN) setTimeout(acaba);
    };
  });
}

/* ---------- El bate para el cielo: sale caminando con él, el equipo se le viene encima, lo manda para arriba con las dos manos, se les planta delante gritando y ahí lo abrazan ---------- */
{
  const VUELO = 18.4, _c = V(), _m = V(); // con cuánto sube el bate: casi cuatro segundos en el aire
  // Los puntos de la escena, medidos desde donde lo tira: f hacia el dugout de primera, l a su izquierda
  const sitio = () => { const D = (Est.info?.dug || []).filter(q => q[3] > 0).sort((a, b) => a[0] - b[0])[0], P = V(3.9, 0, -2.6), F = (D ? V(D[0], 0, D[2]) : V(13.5, 0, .5)).sub(P).setY(0).normalize(), I = V(F.z, 0, -F.x); return { P, F, I, ry: Math.atan2(F.x, F.z), at: (f, l = 0, y = 0) => V(P.x + F.x * f + I.x * l, y, P.z + F.z * f + I.z * l) }; };
  const lanza = (at, fl) => { const B = sueltaBate(V(0, VUELO, 0), V()); if (!B) return null; const T = (VUELO + Math.sqrt(VUELO * VUELO + 19.6 * Math.max(.1, B.c.y - .05))) / 9.8, q = at(...fl); B.v.x = (q.x - B.c.x) / T; B.v.z = (q.z - B.c.z) / T; return B; };
  const parados = () => { limpiaBolas(); quitar(corr); UI.pitch(''); $('#hud').hidden = true; Fx.zona.visible = false; Cam.vista = 0; Cam.vx = 0; campo.forEach(m => { m.g.position.copy(m.casa); if (m !== pit) m.anim('parado', { ciclo: true, mezcla: 0 }); }); pit.g.rotation.y = -.35; pit.anim('parado', { ciclo: true, mezcla: 0 }); if (rec) { verReceptor(true); rec.g.position.set(-.2, 0, 1.3); mirarA(rec, 4, -2.5); rec.anim('parado', { ciclo: true, mezcla: 0 }); amp.anim('parado', { ciclo: true, t: 2, mezcla: 0 }); } };
  // Ángulo desde el frente y distancia de cada uno cuando lo esperan en abanico; y después, pegados a él, en sus ejes
  const ABA = [[-15, 2.5], [30, 2.7], [-38, 2.8], [52, 3.0], [-60, 3.3], [21, 3.7], [-26, 3.9], [42, 4.1], [-4, 4.2]], LLE = [.05, .30, .0, .55, .40, .75, .9, .7, 1.05], ESP = ['llama', 'brinca', 'fuerza', 'llama', 'aplaude', 'brinca2', 'brinca', 'llama', 'brinca2'];
  const RED = [[.46, 0], [-.06, -.84], [.50, -1.04], [-.72, .50], [-.80, -.40], [.04, .90], [.66, 1.10], [-1.34, .06], [-.30, -1.50]], ENC = ['abraza', 'palmea', 'brinca2', 'brinca', 'brinca2', 'palmea', 'brinca', 'brinca', 'aplaude'];
  Fiesta.cielo = async ses => {
    const k = lado(), al = Mo.w / Mo.h < 1, e = colorMio(), S = Pel.ev('alcielo.suelta'), { P, F, I, ry, at } = sitio(), VC = .82, cerca = !Est.info?.dug?.length; Fiesta.recoge(); const L = Fiesta.gente(e, localMio()); Fiesta.L = L; Fiesta.para = ses; parados();
    recogerBate(); yo.g.visible = true; yo.casco(true); yo.g.rotation.y = ry; yo.g.position.copy(at(-.9)); yo.puno = [1, .3]; yo.mira = at(9, 0, 1.7); yo.anim('caminab', { ciclo: true, t: .2, mezcla: 0 }); yo.vel = VC / Pel.vel('caminab'); Est.animo = Math.max(Est.animo, 1.7);
    const el = Son.vaCielo(); let tL = el >= 0 ? clamp(Son.CIELO - el, S + .10, 3.2) : 2.05; const C = L.map((m, i) => { const [g, r] = ABA[i % 9], a = g * Math.PI / 180, q = at(Math.cos(a) * r, Math.sin(a) * r), d = at(17, (i % 4 - 1.5) * 1.5).sub(q).setY(0).normalize(); m.vel = 1; m.puno = [.3, .3]; m.g.visible = true; m.anim('corre', { ciclo: true, t: i * .21, mezcla: 0 }); m.g.rotation.y = Math.atan2(-d.x, -d.z); return { m, q, d, t: tL + LLE[i % 9], ya: false }; });
    await new Promise(fin => {
      const t0 = reloj; let ya = false, B = null, cl = 0, fase = 0, hizo = 0, tE = 0; const acaba = () => { if (ya) return; ya = true; ritmo = 1; if (paso === mio) paso = () => {}; toque = null; yo.vel = 1; yo.mira = null; yo.gestoFijo = null; Tele.nitido(); if (ses === sesion) { L.forEach(m => { m.g.visible = false; m.vel = 1; m.mira = null; }); Fiesta.cs?.removeFromParent(); Fiesta.cs = null; recogerBate(); yo.casco(true); } fin(); }; toque = () => { if (reloj - t0 > .3) acaba(); };
      const pon = (c, m, f, d, r = 3.4) => { Cam.corte(c, m, f); if (d) Tele.enfoca(c.distanceTo(m) + d, 1.1, 1.0); else Tele.nitido(); Est.foco(m, r); };
      const mio = (_, dt) => {
        if (ses !== sesion) return acaba(); const t = reloj - t0;
        if (!B) { const q = Son.vaCielo(); if (q >= 0) { const real = Son.CIELO - q, clip = cl ? S - yo.t : S; if (cl) yo.vel = clamp(clip / Math.max(.05, real), .85, 1.4); tL = t + (cl ? clip / yo.vel : Math.max(clip, real)); } } // el bate sale con la frase aunque el teléfono se haya trabado un momento
        const w = t - tL;
        /* él: camina, lo lanza, les grita */
        if (!cl) { const q = t - (tL - S); if (q < 0) yo.g.position.copy(at(q * VC)); else { cl = 1; yo.g.position.copy(at(0)); yo.vel = 1; yo.anim('alcielo', { t: q, mezcla: .26 }); } }
        else if (cl === 1) { if (yo.t > .74) yo.mira = null; yo.puno = w > 0 ? [.12, .12] : yo.t > .72 ? [1, 1] : [1, .2]; if (!B && yo.t >= S) { B = lanza(at, al ? [-1.5, .55] : [-1.2, 1.05]); if (B) B.w.copy(I).multiplyScalar(-8.5); Son.abanico(); Son.grito(1); Cab.perreo?.(6); Fx.polvo(yo.g.position, 5, .5); try { navigator.vibrate?.(45); } catch {} } }
        /* los compañeros: corren desde el dugout y lo esperan en abanico */
        if (fase < 3) for (let i = 0; i < C.length; i++) { const c = C[i], f = c.t - t, p = c.m.g.position; if (f > 0) { p.copy(c.q).addScaledVector(c.d, f * 6.3); c.m.vel = 6.3 / Pel.vel('corre'); } else if (!c.ya) { c.ya = true; p.copy(c.q); c.m.vel = .9 + (i % 3) * .08; c.m.puno = [.2, .2]; c.m.anim(ESP[i % 9], { ciclo: true, t: i * .19, mezcla: .22 }); } else girar(c.m, Math.atan2(yo.g.position.x - p.x, yo.g.position.z - p.z), dt, 8); }
        /* 1. la salida y el lanzamiento, todo en el mismo cuadro */
        if (w < .30) { const s = w > 0 ? smooth(w / .30) : 0, u = clamp(t / (tL + .3)); if (al) pon(at(-5.5, lerp(2.4, 1.8, u), 1.10), at(1.2, .1, 1.62 + s * 2.6), 32, 0, 5); else pon(at(lerp(.4, .9, u), lerp(8.6, 7.9, u), 1.24), at(lerp(1.4, 1.0, u), 0, 1.10 + s * 1.7), 25.5, 0, 5); return; }
        /* 2. desde las gradas de atrás de home: el bate subiendo por encima de las luces */
        if (w < 2.92) {
          if (!fase) { fase = 1; Fx.fuegos(4, [[e.c, '#fff'], ['#ffd23f', '#fff6e0']]); } const b = B ? B.c : at(0, 0, 9), h = (cerca ? .55 : 1), c = _c.set(-2.8, 5.3 * h + .4, 18.6 * h), s = smooth((w - .30) / .85), z = smooth((w - .55) / 1.2);
          if (al) pon(c, _m.set(lerp(P.x + .5, b.x, z * .7), lerp(lerp(4.6, 7.4, s), b.y - 2.6, z), P.z), lerp(38, 25, z), 0, 14); else pon(c, _m.set(lerp(P.x + 1.4, b.x, s * .8), lerp(cerca ? 1.7 : 2.7, b.y - lerp(1.5, .9, z), s), P.z), lerp(lerp(25, 28, s), 20, z), 0, 14); if (B) B.m.scale.setScalar(lerp(1, 1.75, z)); return; // tan lejos se pierde: en el cielo va un poco más grande
        }
        /* 3. se les planta delante, sin casco, y les grita */
        if (w < 6.15) {
          if (fase < 2) { fase = 2; B?.m.scale.setScalar(1); yo.casco(null); yo.mira = null; yo.puno = [.9, .9]; yo.g.position.copy(at(0)); yo.g.rotation.y = ry; yo.vel = 1; yo.anim('desafora', { mezcla: 0 }); const g = Fiesta.cs = yo.cascoSuelto(Mo.S); g.position.copy(at(.15, 1.75, .115)); g.rotation.set(2.95, .8, .2); Est.animo = 1.9; Son.grito(.8); }
          const t3 = w - 2.92; if (t3 > .72 && hizo < 1) { hizo = 1; Fx.polvo(at(.1, -.2), 8, .9); } if (t3 > 1.2 && hizo < 2) { hizo = 2; for (const i of [0, 3, 7]) if (C[i]) C[i].m.anim('brinca', { ciclo: true, t: i * .05, mezcla: .2 }); Son.grito(.7); } if (t3 > 2.4 && hizo < 3) { hizo = 3; for (const i of [2, 4]) if (C[i]) C[i].m.anim('brinca2', { ciclo: true, t: i * .07, mezcla: .25 }); }
          if (t3 > 2.95) yo.puno = [.15, .15];
          if (w < 4.95) { const u = t3 / 2.03; al ? pon(at(lerp(-6.4, -5.8, u), -.55, 1.72), at(1.3, .12, 1.58), 35, 0, 5) : pon(at(lerp(-6.2, -5.7, u), lerp(-1.6, -1.1, u), 1.78), at(1.3, .15, 1.16), 27, 0, 5); }
          else { const u = (w - 4.95) / 1.2; pon(at(lerp(3.5, 3.25, u), lerp(.62, .34, u), 1.60), at(.35, .02, lerp(1.34, 1.46, u) + (al ? .10 : 0)), al ? 33 : 24, 0, 3); }
          return;
        }
        /* 4. y ahí se le tiran todos encima */
        if (fase < 3) { fase = 3; tE = w; yo.puno = [.2, .2]; yo.g.position.copy(at(.15)); yo.g.rotation.y = ry; yo.anim('abraza', { ciclo: true, mezcla: 0 }); C.forEach((c, i) => { const [f, l] = RED[i % 9]; c.a = at(.15 + f, l * k + (i ? 0 : .12 * k)); c.m.vel = i ? .92 + (i % 4) * .07 : 1; c.m.puno = [.2, .2]; c.m.anim(i ? ENC[i % 9] : k < 0 ? 'abrazaz' : 'abraza', { ciclo: true, t: i ? i * .16 : .30, mezcla: 0 }); c.ini = c.m.g.position.copy(c.a).addScaledVector(_c.copy(c.a).sub(yo.g.position).setY(0), i ? .75 : 0).clone(); }); Son.grito(1); Est.animo = 1.9; }
        const v = w - tE, u = clamp(v / 3.2); for (let i = 0; i < C.length; i++) { const c = C[i], p = c.m.g.position; if (i) p.lerpVectors(c.ini, c.a, smooth(v / (.32 + (i % 3) * .14))); c.m.g.rotation.y = i ? Math.atan2(yo.g.position.x - p.x, yo.g.position.z - p.z) : ry + Math.PI; }
        { const g = lerp(-.52, -.12, smooth(u)) * k, r = lerp(al ? 4.0 : 3.7, al ? 3.6 : 3.2, u); pon(at(.2 + Math.cos(g) * r, Math.sin(g) * r, 1.66), at(.2, 0, al ? 1.52 : lerp(1.24, 1.34, u)), al ? 34 : 27, 0, 4); } if (v > 3.2) acaba();
      };
      paso = mio;
    });
  };
  // En la repetición: de frente y desde el piso, el bate saliendo en cámara lenta
  Fiesta.otraVez = async ses => {
    const al = Mo.w / Mo.h < 1, S = Pel.ev('alcielo.suelta'), { I, ry, at } = sitio(); let B = null; Tele.rotulo(); recogerBate(); yo.casco(true); yo.g.position.copy(at(0)); yo.g.rotation.y = ry; yo.mira = null; yo.puno = [1, 1]; yo.vel = 1; yo.anim('alcielo', { t: S - .40, mezcla: 0, igual: true }); ritmo = .42; const t0 = reloj;
    await new Promise(fin => { let ya = false; const acaba = () => { if (ya) return; ya = true; ritmo = 1; paso = () => {}; toque = null; fin(); }; toque = () => { if (reloj - t0 > .05) acaba(); };
      paso = () => { if (ses !== sesion) return acaba(); const t = reloj - t0; if (!B && yo.t >= S) { B = lanza(at, [-1.5, .6]); if (B) B.w.copy(I).multiplyScalar(-8.5); yo.puno = [.12, .12]; Son.abanico(); } const w = Math.max(0, t - .40), s = smooth(w / .5); Cam.corte(at(4.1, -.7, .40), at(0, 0, lerp(al ? 1.6 : 1.15, al ? 2.9 : 2.25, s)), al ? 46 : lerp(34, 47, s)); Tele.nitido(); Est.foco(at(0), 3.4); if (t > 1.05) acaba(); }; });
  };
}
