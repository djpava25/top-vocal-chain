// Más perreo: con qué suelta el bate, cómo le da la vuelta a las bases y qué baila en home el que la bota.
// Los movimientos viajan en su propio archivo y van a 117 golpes por minuto, igual que el dembow del juego: por eso todo cae a tiempo.
const Perreo = {
  B: 60 / 117, listo: false, ULT: {}, vivo: null,
  BATE: [[0, 'Sorpresa'], [1, 'El latigazo'], [2, 'Dejarlo caer'], [3, 'Caminarla'], [5, 'Quedarme mirándola'], [6, 'Bate al cielo'], [7, 'Señalarla con el bate'], [8, 'Bachata con el bate'], [9, 'Solo de guitarra'], [10, 'Tirarlo sin mirar'], [4, 'Correr callado']],
  VUELTA: [[0, 'Sorpresa'], [1, 'Mano arriba'], [2, 'El avioncito'], [3, 'Bla, bla, bla'], [4, 'No los oigo'], [5, 'El corazón'], [6, 'Los puños']],
  BAILE: [[0, 'Sorpresa'], [1, 'Dembow'], [2, 'Hasta abajo'], [3, 'El sancocho'], [4, 'El pollito'], [5, 'Las patadas'], [6, 'Caminata lunar'], [7, 'El motoconcho'], [8, 'El mortal'], [9, 'Sin baile']],
  CLIP: { 8: 'p_bachata', 9: 'p_guitarra', 10: 'p_sinmirar' }, VU: ['festeja', 'festeja', 'v_avion', 'v_habla', 'v_oido', 'v_corazon', 'v_punos'],
  // cuántos golpes de la música dura cada pedazo de baile
  GOLPES: { b_dembow: 8, b_abajo: 8, b_luna: 8, b_moto: 4, b_monta: 4, b_cola: 4, b_sancocho: 2, b_patadas: 2, b_pollito: 12, b_paso: 4 },
  // Cada rutina: [movimiento, golpe en que empieza, {de: por dónde arranca}]. La del equipo es la misma si no se dice otra cosa
  RUTINA: {
    1: { yo: [['b_dembow', 0]] }, 2: { yo: [['b_abajo', 0]] },
    3: { yo: [['b_sancocho', 0], ['b_dembow', 12, { de: 4 }]] },
    4: { yo: [['b_pollito', 0], ['b_dembow', 12, { de: 4 }]] },
    5: { yo: [['b_patadas', 0], ['b_dembow', 12, { de: 4 }]] },
    6: { yo: [['b_luna', 0]], coro: [['b_paso', 0], ['b_dembow', 12, { de: 4 }]] },
    7: { yo: [['b_moto', 0]], coro: [['b_monta', 0]], cola: [['b_cola', 0]] },
    8: { yo: [['b_paso', 0], ['b_mortal', 4, { una: 1, vel: .62, mez: .1 }], ['b_dembow', 8]], coro: [['b_paso', 0], ['fuerza', 4, { libre: 1 }], ['brinca', 6, { libre: 1 }], ['b_dembow', 8]] },
  },
  FOTO: ['b_dembow', 15.25, { de: 4.5, fijo: 1, mez: .14 }], DURA: 16.8, // la pose del final, para la foto
  FILA: [[-1.2, .85], [1.2, .85], [-2.35, 1.5], [2.35, 1.5], [0, 1.8], [-1.25, 2.35], [1.25, 2.35], [-3.45, 2.3], [3.45, 2.3]],

  carga() { // una sola vez, y sin apuro: cuando empieza un partido o cuando alguien va a escoger
    return this.p ||= (async () => { const [ix, bu] = await Promise.all([Carga.json('datos/bailes.json'), Carga.bin('datos/bailes.geo.json')]), K = Pel.clips.b.length; for (const [n, c] of Object.entries(ix.c)) { const N = c[0]; Pel.clips.c[n] = { q: new Int16Array(bu, c[2], N * K * 4), p: new Int16Array(bu, c[3], N * 3), b: c.length > 4 ? new Int16Array(bu, c[4], N * 6) : null, n: N, f: c[1], d: N / c[1] }; } Object.assign(Pel.clips.ev, ix.ev); this.listo = true; })().catch(e => { this.p = null; console.warn('bailes', e); });
  },
  copia: y => { const o = {}; for (const [k, m] of [['perreo', 10], ['vue', 6], ['bai', 9]]) { const v = clamp(Math.floor(Number(y?.[k]) || 0), 0, m); if (v) o[k] = v; } return o; }, // lo que se guarda con la carrera y lo que viaja al otro teléfono
  elige(k, v = 0) { const n = v | 0, L = k === 'vue' ? 6 : 8; if (n > 0 && n <= L + (k === 'bai')) return n; let x; do x = 1 + (rnd(L) | 0); while (x === this.ULT[k]); return this.ULT[k] = x; }, // de sorpresa: nunca el mismo dos veces seguidas
  prepara(j, y) { // se escoge desde el batazo, y la música se va bajando mientras la bola vuela
    this.carga(); j.vue = this.elige('vue', y?.vue); j.bai = this.elige('bai', y?.bai); j.pista = [6, 0, 2, 8, 9, 3][rnd(6) | 0]; if (j.bai < 9 && Son.ctx && Ajustes.son && Ajustes.vol) Son.traer(`menu/${j.pista}`).catch(() => {});
  },

  /* ---------- Poner a alguien en el golpe b de una rutina ---------- */
  haz(m, S, b, foto) {
    let q = S[0]; for (const x of S) if (b >= x[1]) q = x; if (foto && b >= this.FOTO[1]) q = this.FOTO; const [cl, b0, o = {}] = q, d = Pel.dur(cl), G_ = this.GOLPES[cl];
    if (o.libre) { if (m.paso_ !== q) { m.paso_ = q; m.anim(cl, { ciclo: true, t: rnd(.3), mezcla: .16, igual: true }); m.vel = 1; } return; }
    let u = o.fijo ? o.de / G_ * d : G_ ? (b - b0 + (o.de || 0)) / G_ * d : (b - b0) * this.B * (o.vel || 1); if (o.una) u = clamp(u, 0, d - .04); if (m.paso_ !== q) { m.paso_ = q; m.anim(cl, { ciclo: !o.una, t: u, mezcla: o.mez ?? .2, igual: true }); } m.vel = 0; m.t = u;
  },

  /* ---------- La música: un pedazo de cuatro compases ---------- */
  // El baile sigue el reloj del juego. Si el teléfono se traba o lo ponen en pausa, el sonido se vuelve a empatar donde va el baile
  musica(id) {
    const M = { s: null, g: null, b: null, a: 0, fin: false }, c = Son.ctx, T = Son.ix?.temas?.menu; M.para = (q = .3) => { if (!M.s) return; const { s, g } = M, t = c.currentTime; M.s = null; try { g.gain.cancelScheduledValues(t); g.gain.setTargetAtTime(0, t, q / 3); s.stop(t + q * 1.4); } catch {} }; M.corre = () => 0; if (!c || !T || !Ajustes.son || !Ajustes.vol) return M;
    Son.traer(`menu/${id}`).then(b => { M.b = b; }).catch(() => {});
    M.corre = t => { // cuánto va el sonido por delante del baile
      if (M.fin || !M.b || t < -.02 || t > T.d - .15) return 0; const L = Math.min(.25, c.outputLatency || c.baseLatency || 0); if (M.s) { const d = c.currentTime - L - M.a - t; if (d > -.2 && d < .45) return d; M.para(.03); }
      const w = c.currentTime + .03, off = Math.max(0, t + .03 + L), s = c.createBufferSource(), g = c.createGain(); if (off > T.d - .1) return 0; s.buffer = M.b; g.gain.setValueAtTime(0, w); g.gain.linearRampToValueAtTime(.56, w + (off < .1 ? .004 : .05)); s.connect(g).connect(Son.b.mus); s.start(w, T.i + off, T.d - off); M.s = s; M.g = g; M.a = w - off; return 0;
    };
    M.acaba = () => { M.fin = true; M.para(.4); delete Son.buf[`menu/${id}`]; }; return M;
  },

  /* ---------- Las luces del estadio al ritmo, solo de noche ---------- */
  luces(b, c) {
    const u = Mo.final?.uniforms; if (!u || Est.tarde) return; if (!this.l0) { const q = new THREE.Color(c), m = Math.max(q.r, q.g, q.b, .01); this.l0 = { ex: u.ex.value, luz: u.luz.value.clone(), a: V(1.12, 1.0, .72), b: V(.55 + .6 * q.r / m, .55 + .6 * q.g / m, .55 + .6 * q.b / m) }; }
    const p = 1 - ((b % 1) + 1) % 1, k = p * p, l = this.l0; u.ex.value = l.ex * (.85 + .23 * k); u.luz.value.copy(l.luz).lerp(Math.floor(b) & 1 ? l.a : l.b, .34 * k);
  },
  destello(k) { const u = Mo.final?.uniforms; if (u && this.l0) u.ex.value = this.l0.ex * (1 + 1.5 * k); else if (u) { this.l0 = { ex: u.ex.value, luz: u.luz.value.clone(), a: V(1, 1, 1), b: V(1, 1, 1) }; } },
  apaga() { const u = Mo.final?.uniforms; if (u && this.l0) { u.ex.value = this.l0.ex; u.luz.value.copy(this.l0.luz); } this.l0 = null; },

  /* ---------- La olla del sancocho: tres blocks, la candela y el bate de cucharón ---------- */
  olla() {
    if (!this.O) {
      const g = new THREE.Group(), M_ = (c, r = .6, m = 0) => new THREE.MeshStandardMaterial({ color: c, roughness: r, metalness: m }), va = (geo, mat, x, y, z) => { const o = new THREE.Mesh(geo, mat); o.position.set(x, y, z); g.add(o); return o; }, hierro = M_('#26282d', .46, .5), P = new THREE.SplineCurve([[.001, 0], [.14, .006], [.25, .042], [.322, .12], [.352, .22], [.343, .32], [.326, .375], [.336, .407], [.362, .430], [.372, .441], [.361, .446], [.336, .422], [.316, .382], [.314, .30]].map(p => new THREE.Vector2(...p))).getPoints(44); hierro.side = THREE.DoubleSide;
      va(new THREE.LatheGeometry(P, 36), hierro, 0, .39, 0); for (const s of [-1, 1]) { const o = va(new THREE.TorusGeometry(.052, .0115, 7, 14, Math.PI), hierro, s * .345, .775, 0); o.rotation.order = 'YXZ'; o.rotation.set(-Math.PI / 2 + .25, -s * Math.PI / 2, 0); }
      const cal = va(new THREE.CircleGeometry(.324, 30), M_('#b9742c', .2), 0, .77, 0), viv = new THREE.Group(); cal.rotation.x = -Math.PI / 2; viv.position.y = .772; g.add(viv); [['#f1e6bd', .058], ['#e9d27c', .05], ['#d9782c', .045], ['#8a4a28', .055], ['#f1e6bd', .05], ['#7fa244', .034], ['#e9d27c', .055], ['#8a4a28', .045], ['#d9782c', .04], ['#f1e6bd', .046], ['#7fa244', .026]].forEach(([c, r], i) => { const a = i * 2.4, q = .07 + (i % 4) * .062, o = new THREE.Mesh(new THREE.SphereGeometry(r, 10, 7), M_(c, .5)); o.scale.set(1.25, .55, .85); o.position.set(Math.cos(a) * q, 0, Math.sin(a) * q); o.rotation.y = a; viv.add(o); });
      const te = lienzo(48, 96, (x, w, h) => { x.fillStyle = '#98948b'; x.fillRect(0, 0, w, h); for (let i = 0; i < 420; i++) { x.fillStyle = `rgba(${i % 2 ? '40,38,34' : '235,232,224'},${.05 + (i * 37 % 10) / 90})`; x.fillRect(i * 71 % w, i * 131 % h, 2, 2); } x.fillStyle = '#35322d'; for (const y of [10, 53]) x.fillRect(9, y, w - 18, 33); }), blo = new THREE.MeshStandardMaterial({ map: te, roughness: .95 }), liso = M_('#98948b', .95), palo = M_('#4a2f1c', .95);
      for (let i = 0; i < 3; i++) { const a = i * 2.094 + 1.57, o = va(new THREE.BoxGeometry(.15, .39, .19), [blo, blo, liso, liso, liso, liso], Math.cos(a) * .27, .195, Math.sin(a) * .27); o.rotation.y = -a + Math.PI / 2; const l = va(new THREE.CylinderGeometry(.026, .032, .56, 7), palo, Math.cos(a + 1.05) * .16, .05, Math.sin(a + 1.05) * .16); l.rotation.set(0, -a - 1.05, Math.PI / 2 - .14); }
      const br = va(new THREE.CircleGeometry(.21, 20), new THREE.MeshBasicMaterial({ color: new THREE.Color('#ff7a1e').multiplyScalar(2.2) }), 0, .03, 0); br.rotation.x = -Math.PI / 2; g.traverse(o => { if (o.isMesh && o !== br && o !== cal) o.castShadow = true; });
      const ll = []; for (let i = 0; i < 9; i++) { const a = i * 2.4, q = i ? .05 + (i % 3) * .055 : 0, o = va(new THREE.ConeGeometry(.045, .30, 7, 1, true).translate(0, .15, 0), new THREE.MeshBasicMaterial({ color: new THREE.Color(i % 3 ? '#ff7a1e' : '#ffc34a').multiplyScalar(1.7), transparent: true, opacity: .62, blending: THREE.AdditiveBlending, depthWrite: false, side: THREE.DoubleSide }), Math.cos(a) * q, .04, Math.sin(a) * q); ll.push(o); } this.O = { g, viv, br, ll, cu: null, hu: 0 };
    } return this.O;
  },
  cocina(y, b, dt, P, gi = 0) { // P: dónde va la olla; gi: para dónde queda la boca de la candela. El bate va de las manos al fondo y da vueltas con ellas
    const O = this.olla(); if (!O.g.parent) Mo.S.add(O.g); O.g.position.copy(P); O.g.rotation.y = gi; if (!O.cu && y.bate) { O.cu = y.suelto(); Mo.S.add(O.cu); } O.viv.rotation.y -= dt * 2.6; O.br.material.color.set('#ff7a1e').multiplyScalar(1.9 + Math.sin(reloj * 17) * .3 + Math.sin(reloj * 29) * .25); O.ll.forEach((l, i) => { const k = .72 + .28 * Math.sin(reloj * (11 + i * 1.7) + i * 2) + .16 * Math.sin(reloj * (23 + i) + i); l.scale.set(1, k, 1); l.rotation.set(Math.sin(reloj * 7 + i) * .13, 0, Math.cos(reloj * 6 + i * 2) * .13); });
    if (O.cu) { const h = y.mano('R', _p).add(y.mano('L', _q)).multiplyScalar(.5), q = _v2.set((h.x - P.x) * .30, 0, (h.z - P.z) * .30).clampLength(0, .19).add(P).setY(.52).sub(h).normalize(); O.cu.quaternion.setFromUnitVectors(YB, q); O.cu.position.copy(h).addScaledVector(q, -.11); O.cu.visible = true; }
    O.hu -= dt; if (O.hu < 0) { O.hu = .07; const a = rnd(6.28), q = rnd(.05, .24); Fx.vapor(_v2.set(P.x + Math.cos(a) * q, .84, P.z + Math.sin(a) * q)); if (rnd() < .25) Fx.chispas(_v2.set(P.x, .10, P.z), 1, ['#ffb03a', '#ff6a1e'], 1.1, 3); }
  },
  recoge() { const O = this.O; if (O) { O.g.removeFromParent(); O.cu?.removeFromParent(); O.cu = null; } },

  /* ---------- El baile en home. Lo llama la celebración cuando ya le pusieron la cadena ---------- */
  baile(j, L, e, al) {
    const n = this.listo ? j.bai : 0; if (!n || n > 8 || !L.length) return null; const B = this.B, R = this.RUTINA[n], M = this.musica(j.pista ?? 6), ses = sesion, a_ = V(), b_ = V(), t_ = V(), OL = V(0, 0, -1.12); let aj = 0, b = -9, va = -1, ant = 0, foto = false, mudo = true, cayo = false; const W = al ? .74 : 1;
    // el motoconcho: una fila que va doblando por delante de home
    for (const m of [yo, ...L]) m.paso_ = null; const X0 = al ? 1.5 : 2.7, via = (u, o) => { const x = X0 - u; return o.set(x, 0, -1.5 + .5 * Math.sin(x * .85)); }, rumbo = u => { const x = X0 - u; return Math.atan2(-1, -.425 * Math.cos(x * .85)); }, V_ = 1.17, SEP = .67;
    const Z = { n, dur: this.DURA * B,
      fin: () => { if (Z.ya) return; Z.ya = true; clearInterval(Z.ojo); M.acaba?.(); Son.motor?.(0); this.apaga(); this.recoge(); if (this.vivo === Z) this.vivo = null; Fx.papelitos(false); if (yo) { yo.gestoFijo = null; yo.vel = 1; if (n === 8) yo.g.position.y = 0; } for (const m of [yo, ...L]) if (m) m.paso_ = null; Tele.rotulo(); },
      antes: t => { if (t > -1.25 && !Z.bo) { Z.bo = 1; if (n !== 7) Son.bocina?.(); } }, // la bocina del DJ avisa
      pulso: (t, dt) => { if (t !== va) { va = t; const q = t + aj, d = M.corre(q); aj += d > .06 ? d * .6 : clamp(d * .15, -.012, .012); b = Math.min((t + aj) / B, 99); } return b; }, // en un teléfono lento el baile sigue a la música, no al revés
      acabo: t => b >= this.DURA || t > Z.dur + 1.5,
      tu: (t, dt) => {
        Z.pulso(t, dt); const y = yo.g.position; if (mudo) { mudo = false; Est.animo = 1.95; Son.grito(1); Fx.papelitos(true, V(0, 0, 0), e.c, '#ffd23f'); yo.mira = null; yo.gestoFijo = [.3, 1]; yo.lleva = false; if (n === 7) Son.motor?.(1); if (Son.ctx) { Son.callaCanto(); Son.proxCanto = Son.ctx.currentTime + 14; } const Q = j.q || G?.yo; if (Q) { Tele.rotulo(e, Q.num, Q.nombre, `Baila: ${this.BAILE[n][1]}`); if (!al) Object.assign($('#rotulo').style, { maxWidth: '290px' }, n === 7 ? { left: 'auto' } : {}); } if (rec) { rec.g.position.set(5.0, 0, 1.0); mirarA(rec, 0, 0); amp.g.position.set(5.8, 0, 2.6); mirarA(amp, 0, 0); } }
        if (b > 3.4 && ant <= 3.4) Tele.rotulo(); if (Math.floor(b / 4) !== Math.floor(ant / 4) && b > 1 && b < 15) { Son.grito(.55); if (b > 7.9 && b < 12) Fx.fuegos(3, [[e.c, '#fff'], ['#ffd23f', '#fff6e0'], [e.c2 || '#fff', '#fff']]); }
        if (n === 7) { const u = Math.max(0, Math.min(b, 14.9) * B) * V_; if (b < 14.7) { via(u, y); yo.g.rotation.y = rumbo(u); } else { via(u, y); girar(yo, Math.PI, dt, 11); } this.haz(yo, R.yo, b, 1); yo.puno = b < 14.7 ? [.95, .95] : [.7, .7]; }
        else if (n === 6) { // de lado: seis golpes resbalando, la vuelta, la mano en la visera, y para el otro lado
          const v = b < 8 ? 0 : 1, q = b - v * 8, s = v ? -1 : 1, X = 1.2 * W, gi = smooth(clamp((q - 6.05) / .8)); y.set(s * (X - Math.min(6, Math.max(0, q)) * .4 * W), 0, -.75); const a = s * Math.PI / 2 + s * Math.PI / 2 * gi; yo.g.rotation.y = a; this.haz(yo, R.yo, b, 1); yo.puno = [.25, q > 6.6 ? .05 : .25];
        } else if (n === 8) {
          if (b < 4) { y.z = lerp(y.z, -1.75, 1 - Math.exp(-4 * dt)); y.x = lerp(y.x, 0, 1 - Math.exp(-4 * dt)); } if (b >= 7.55 && !cayo) { cayo = true; yo.asienta(); yo.mezcla = 0; } girar(yo, Math.PI, dt, 9);
          if (b > 4.1 && ant <= 4.1) Son.abanico(); if (b > 5.95 && ant <= 5.95) { Son.toca('flojo', .8, { vel: .7 }); Son.grito(1); Fx.polvo(yo.hueso('puntaL', _v2).setY(.05), 10, 1); Cam.golpe = .10; Fx.fuegos(5, [[e.c, '#fff'], ['#ffd23f', '#fff6e0']]); try { navigator.vibrate?.(60); } catch {} } this.haz(yo, R.yo, b, 1); yo.puno = [.5, .5]; y.y = yo.act === 'b_mortal' && yo.t > .7 ? -.055 * smooth(clamp((yo.t - .7) / .12)) : lerp(y.y, 0, Math.min(1, 10 * dt)); // al caer del mortal, los pies en el suelo
        } else { y.x = lerp(y.x, 0, 1 - Math.exp(-5 * dt)); y.z = lerp(y.z, n === 3 ? -.36 : -.45, 1 - Math.exp(-5 * dt)); girar(yo, Math.PI, dt, 9); this.haz(yo, R.yo, b, 1); const ab = Math.abs(Math.sin(b * Math.PI)); yo.puno = n === 4 && b < 4 ? [.15 + .75 * ab, .15 + .75 * ab] : n === 3 && b < 12 ? [1, 1] : n === 5 ? [.3, .3] : [.8, .8]; if (n === 3) this.cocina(yo, b, dt, OL); if (n === 3 && b > 11.9 && this.O?.cu) this.O.cu.visible = false; }
        if (b < 15.25) this.luces(b, e.c); else { if (!foto) { foto = true; Son.foto?.(); try { navigator.vibrate?.(30); } catch {} } const f = Math.max(0, 1 - (b - 15.25) / .55); this.destello(f * f); Est.animo = 1.95; } if (n === 7 && b > 15.1) Son.motor?.(0); ant = b;
      },
      coro: (m, i, t, dt) => { // el equipo: primero cada uno busca su puesto, y después todos a la vez
        Z.pulso(t, dt); const g = m.g.position; m.mira = null;
        if (n === 7 && t >= 0) { const u = Math.max(0, Math.min(b, 14.9) * B) * V_ - (i + 1) * SEP; via(u, g); if (b < 14.7 + i * .03) m.g.rotation.y = rumbo(u); else girar(m, Math.PI, dt, 11); m.puno = [.55, .55]; this.haz(m, i === L.length - 1 ? R.cola : R.coro, b - .02 * (i % 3), 1); return; }
        const [x, z] = this.FILA[i % 9], q = _v2.set(x * W, 0, z), d = q.distanceTo(g); if (d > .02) g.lerp(q, Math.min(1, 2.9 * dt / d)); girar(m, t < -.25 && d > .5 ? Math.atan2(q.x - g.x, q.z - g.z) : Math.PI, dt, 9);
        if (t < -.05) { if (m.act !== 'brinca' && m.act !== 'brinca2') { m.vel = 1; m.anim(i % 2 ? 'brinca' : 'brinca2', { ciclo: true, t: rnd(.4), mezcla: .2 }); } return; } m.puno = [.7, .7]; this.haz(m, R.coro || R.yo, b - .03 * (i * 7 % 4), 1); // ninguno cae exactamente en el mismo instante: se ve gente, no una copia
      },
      camara: t => {
        const c = (px, py, pz, mx, my, mz, f, m = 2.6, k = .5) => { a_.set(px, py, pz); b_.set(mx, my, mz); Cam.corte(a_, b_, f); Tele.enfoca(a_.distanceTo(b_), m, k); Est.foco(t_.set(mx, 0, mz + .4), 7); };
        if (n === 7) { const u = Math.max(0, b * B) * V_; if (b < 5) { const w = b / 5, q = al ? via(u, t_).x + .42 : 0; return c(.3 - w * .5 + q, 1.15, -7.3 + w * .3, q, .98, -1.4, al ? 24 : 27); } if (b < 10.5) { const p = via(u, t_), a = rumbo(u), dx = Math.sin(a), dz = Math.cos(a), w = (b - 5) / 5.5; return c(p.x + dx * (4.1 - w * .5) - dz * (.9 + w * .9) * -1, 1.16, p.z + dz * 3.7 - Math.abs(.9 + w * .9), p.x - dx * .7, 1.10, p.z - dz * .7, al ? 25 : 27, 3, .4); } const p = via(Math.min(u, 14.9 * B * V_) - (al ? .95 : 2.1), t_).clone(), w = (b - 10.5) / 6.3; return c(p.x - .8 + w * .9, .72, p.z - (al ? 5.9 : 4.4), p.x - .1, al ? 1.10 : 1.05, p.z, al ? 25 : 31); }
        if (n === 6) { const s = b < 8 ? 1 : -1, w = (b % 8) / 8, sx = yo.g.position.x * (al ? .82 : .12); return c(-.25 * s + sx, .95, -(al ? 6.4 : 5.7) + w * .5, sx, .98, -.4, al ? 21 : 25, 1.5, .7); } // parada, la pantalla es angosta: la cámara camina con él
        if (n === 8) { if (b < 3.9) return c(.5 - b * .1, .95, -(al ? 8.4 : 7.2) + b * .12, 0, 1.05, -.6, al ? 21 : 25); if (b < 7.9) { const w = (b - 3.9) / 4; return c(-(al ? 4.4 : 3.6) + w * .5, .62, -(al ? 5.2 : 4.3), -.05, 1.12 + .22 * Math.sin(Math.min(1, w * 1.8) * Math.PI), -1.05, al ? 27 : 34, 2, .4); } }
        const u = n === 8 ? b - 2 : b; if (u < 6) { const w = u / 6; return c(.55 - w * .95, 1.0, -(al ? 8.3 : 6.9) + w * 1.1, 0, 1.0, .2, al ? 21.5 : 26); } if (u < 10) { const w = (u - 6) / 4; return c(-(al ? 3.0 : 2.7), .55 + w * .12, -(al ? 4.6 : 3.5) + w * .35, .12, 1.12, .25, al ? 26 : 33, 2.2, .5); }
        if (u < 13) { const w = (u - 10) / 3; return c(2.5 - w * 1.3, 3.3 - w * .25, -(al ? 7.8 : 6.4) + w * .4, 0, .85, .55, al ? 22 : 27, 4, .3); } const w = clamp((u - 13) / 2.25); c(.2 - w * .25, 1.2, -(al ? 6.6 : 4.9) - .5 * smooth(clamp((b - 14.9) / .5)), 0, 1.18, 0, al ? 20 : 25, 2, .5);
      },
    };
    this.vivo?.fin(); this.vivo = Z; Z.ojo = setInterval(() => { if (ses !== sesion || yo?.fuera) Z.fin(); else if (UI.pausa) { M.para(.08); Son.motor?.(0); } }, 120); return Z;
  },

  /* ---------- La vuelta a las bases ---------- */
  vuelta(j) { const n = this.VU[j.vue] || 'festeja'; return Pel.clips.c[n] ? n : 'festeja'; },
  brazos(cl, t) { // las manos de cada vuelta; el avioncito, además, se ladea entero
    yo.puno = cl === 'v_avion' ? [.05, .05] : cl === 'v_habla' ? [.4, .12 + .8 * Math.abs(Math.sin(t * 8.5))] : cl === 'v_oido' ? [.4, .05] : cl === 'v_corazon' ? [.35, .35] : cl === 'v_punos' ? [1, 1] : [.4, .3]; yo.g.rotation.z = cl === 'v_avion' ? Math.sin(t * 2.3) * .17 : 0;
  },

  /* ---------- Los perreos nuevos con el bate ---------- */
  parados() { limpiaBolas(); quitar(corr); UI.pitch(''); $('#hud').hidden = true; Fx.zona.visible = false; Cam.vista = 0; Cam.vx = 0; campo.forEach(m => { m.g.position.copy(m.casa); if (m !== pit) m.anim('parado', { ciclo: true, mezcla: 0 }); }); pit.g.rotation.y = .5; pit.anim('parado', { ciclo: true, mezcla: 0 }); if (rec) { const k = lado(), al = Mo.w / Mo.h < 1; verReceptor(true); rec.g.position.set((al ? .20 : .62) * k, 0, al ? 1.95 : 1.75); amp.g.position.set((al ? .85 : 1.35) * k, 0, al ? 3.1 : 2.7); for (const [m, t] of [[rec, 0], [amp, 2]]) { mirarA(m, -.62 * k, -.05); m.anim('parado', { ciclo: true, t, mezcla: 0 }); } } }, // el receptor y el árbitro se quitan un poco y se quedan mirándolo
  tira(g, k) { return g === 8 ? sueltaBate(V(.9 * k, .7, -.5), V(.4, 0, -1.2 * k)) : g === 9 ? sueltaBate(V(.5 * k, 7.6, .9), V(10.5, 0, 1.5 * k)) : sueltaBate(V(-.5 * k, 6.1, 1.5), V(-10, 0, -1.2 * k)); },
  async bate(g, j, ses) {
    const k = lado(), al = Mo.w / Mo.h < 1, cl = this.CLIP[g], S = Pel.ev(cl + '.suelta'), D = Pel.dur(cl), B = this.B, P0 = V(-.62 * k, 0, -.05), va = V(.62, 0, -.78).normalize(), F = V(-.16 * k, 0, -1).normalize(), I = V(F.z, 0, -F.x), at = (f, l = 0, y = 0) => V(P0.x + F.x * f + I.x * l, y, P0.z + F.z * f + I.z * l), ry = Math.atan2(F.x, F.z); this.parados();
    recogerBate(); yo.g.visible = true; yo.casco(true); yo.g.position.copy(P0); yo.g.rotation.y = ry; yo.puno = g === 9 ? [.9, .55] : g === 8 ? [.6, .7] : [.4, 1]; yo.mira = null; yo.vel = 1; yo.anim(cl, { t: 0, mezcla: 0, igual: true }); yo.gestoFijo = g === 9 ? [.35, .8] : [.05, .9]; Est.animo = Math.max(Est.animo, 1.6); if (Son.ctx && g < 10) { Son.callaCanto(); Son.proxCanto = Son.ctx.currentTime + 12; } if (g === 8) Son.bachata?.(); if (g === 9) Son.guitarra?.();
    await new Promise(fin => {
      let ya = false, su = null, fase = 0, tw = 0, bes = false, mol = false; const t0 = reloj, acaba = () => { if (ya) return; ya = true; ritmo = 1; if (paso === mio) paso = () => {}; toque = null; yo.vel = 1; yo.gestoFijo = null; Tele.nitido(); Son.callaCuerdas?.(); fin(); }; toque = () => { if (reloj - t0 > .25) acaba(); };
      const c = (p, m, f, r = 3) => { Cam.corte(p, m, f); Tele.enfoca(p.distanceTo(m), .7, 1.4); Est.foco(m, r); };
      const mio = paso = (_, dt) => {
        if (ses !== sesion) return acaba(); const t = yo.act === cl ? yo.t : 99, b = t / B;
        if (t < D - .06) {
          if (!su && t >= S) { su = this.tira(g, k); yo.puno = g === 8 ? [.2, .3] : [.12, .12]; Son.abanico(); Son.grito(g === 10 ? .7 : 1); Cab.perreo?.(g); } const w = t - S; ritmo = g === 9 ? w > -.05 && w < .34 ? .5 : 1 : g === 10 ? w > -.22 && w < .5 ? .42 : 1 : 1;
          if (g === 8 && !bes && t > Pel.ev(cl + '.beso')) { bes = true; Son.beso?.(); Son.uy(); } if (g === 9 && !mol && b > 5.95) { mol = true; Cam.golpe = .05; Fx.fuegos(3, [['#ffd23f', '#fff6e0'], ['#ff3b4e', '#fff']]); }
          if (g === 8) { if (b > 4.75 && b < 6.15) { const u = (b - 4.75) / 1.4; c(at(4.6, .9, 1.40), at(.1, .30 + u * .04, 1.22), al ? 15 : 14.5); } else { const u = clamp(t / D); c(at(7.4 - u * .7, -.6 + u * .5, 1.15), at(0, .24, .98), al ? 17 : 17); } }
          else if (g === 9) { if (b < 2) c(at(6.2 - b * .2, -.5, .72), at(0, 0, 1.02), al ? 19 : 21); else if (b < 4) c(at(2.7, 2.5 - (b - 2) * .25, .95), at(0, .02, 1.18), al ? 22 : 27); else if (w < -.02) c(at(4.6 + (b - 4) * .3, -.25, .62), at(0, .02, 1.08), al ? 23 : 26); else { const u = smooth(clamp(w / .5)), q = smooth(clamp((w - .75) / .6)); c(at(5.4, -.25, .60), at(0, .05, lerp(lerp(1.08, 1.75, u), 1.12, q)), lerp(lerp(al ? 24 : 27, al ? 30 : 36, u), al ? 20 : 23, q), 4); } }
          else { const u = clamp(t / D), q = w > -.25 ? smooth(clamp((w + .25) / .4)) * (1 - smooth(clamp((w - 1.0) / .6))) : 0; c(at(6.6 - u * .5, 1.7 - u * .5, 1.10), at(0, -.05, 1.02 + q * .46), (al ? 18 : 18) + q * 10, 4); }
          return;
        }
        // y arranca, con el pecho afuera
        ritmo = 1; if (!fase) { fase = 1; tw = 0; yo.gestoFijo = null; yo.g.position.set(-.52 * k, 0, .12); yo.puno = [.45, .45]; yo.anim('camina', { ciclo: true, mezcla: .28 }); } tw += dt; yo.vel = .95 / Pel.vel('camina'); const p = yo.g.position; p.addScaledVector(va, .95 * dt); girar(yo, Math.atan2(va.x, va.z), dt, 4); const d = al ? 4.4 : 3.9; c(V(p.x + va.x * d + .5, 1.12, p.z + va.z * d), V(p.x, 1.28, p.z), al ? 25 : 27); if (tw > 1.5) acaba();
      };
    });
  },
  async otraVez(ses, g) { // en la repetición, lo mejor de cada uno en cámara lenta y desde el lado de primera
    const cl = this.CLIP[g], k = lado(), al = Mo.w / Mo.h < 1, S = Pel.ev(cl + '.suelta'), T0 = g === 8 ? Pel.ev(cl + '.beso') - .42 : g === 9 ? Pel.ev(cl + '.molino') - .40 : S - .42; let su = false; Tele.rotulo(); recogerBate(); yo.g.position.set(-.62 * k, 0, -.05); yo.g.rotation.y = Math.atan2(-.16 * k, -1); yo.puno = g === 9 ? [.9, .55] : [.5, .9]; yo.mira = null; yo.vel = 1; yo.anim(cl, { t: T0, mezcla: 0, igual: true }); verReceptor(true); ritmo = .5;
    await Tele.toma(1.25, ses, (t, u) => { if (!su && yo.t >= S) { su = true; this.tira(g, k); yo.puno = [.12, .12]; Son.abanico(); } const q = su && bateSuelto ? clamp((bateSuelto.c.y - 1.6) / 2.2) : 0; Tele.pone(V(3.4 * k, .85, -3.6), V(3.0 * k, .80, -3.4), V(-.5 * k, 1.08 + q * .7, -.05), V(-.5 * k, 1.14 + q * .8, -.05), (al ? 23 : 25) + q * 8, u); Est.foco(V(-.6 * k, .9, 0), 3.4); }); ritmo = 1;
  },

  /* ---------- En el menú: tu pelotero te enseña lo que escogiste, a tiempo con la música que está sonando ---------- */
  cuerpo() { // la cámara se aleja para que se le vean los pies. Parada, tiene que caber entero en lo que el panel deja libre arriba
    const q = Mo.w / Mo.h, r = $('#panel').getBoundingClientRect(); camMenu(false); if (q < 1 && r.width > Mo.w * .85) { const v = clamp(r.top / Mo.h, .2, .5), H = 2.31 / v; Cam.va_(V(.25, 1.3, MENU.z + H * q / .46), V(0, (.97 * v - .30) * H, MENU.z), 25, 4); } else Cam.va_(V(.25, 1.2, q < 1 ? 5.4 : 2.4), V(0, 1.08, MENU.z), 25, 4); Est.foco(V(0, 0, MENU.z), 5);
  },
  async ensaya(y, e, k) {
    const q = this.pide = {}; if (k !== 'perreo' || y.perreo > 7 || !y.perreo) await this.carga(); if (q !== this.pide || modo !== 'menu' || !yo) return; if (yo.o.guante) { yo.quitar(); yo = heroe(y, e, true); Mo.S.add(yo.g); } ponMenu();
    const el = yo, t0 = reloj, sel = `[data-c=${k}]`, sg = lado(), sigue = () => yo === el && modo === 'menu' && q === this.pide && $(sel); let fin = false; const acaba = this.deja = () => { if (fin) return; fin = true; if (this.deja === acaba) this.deja = null; if (paso === mio) paso = null; this.recoge(); Son.callaCuerdas?.(); Son.motor?.(0); if (Son.ctx && k === 'perreo') Son.b.mus.gain.setTargetAtTime(1, Son.ctx.currentTime + .15, .25); el.gestoFijo = null; el.paso_ = null; el.g.rotation.z = 0; el.vel = 1; if (modo !== 'menu') return; if (yo === el) ponMenu(); if (UI.vista !== 'portada') camMenu(false); }; let mio; this.cuerpo();
    yo.casco(true); yo.mira = null; yo.paso_ = null; const ry = -.06 * sg; yo.g.rotation.y = ry;
    if (k === 'bai') { const n = this.listo ? y.bai || this.elige('bai') : 0; if (!n || n > 8) return acaba(); const R = this.RUTINA[n].yo; yo.lleva = false; yo.gestoFijo = [.3, 1]; let cayo = false; const P = MENU.clone(), s0 = Son.golpe?.() ?? null, b0 = s0 === null ? 0 : Math.floor(s0 / 4) * 4; // entra en el compás que va sonando
      mio = paso = (_, dt) => { const s = s0 === null ? null : Son.golpe(); let b = s === null ? (reloj - t0) / this.B : s - b0; if (!sigue() || b > 16.4 || b < -2) return acaba(); this.haz(yo, R, Math.max(0, b)); const g = yo.g.position;
        if (n === 6) { const v = b < 8 ? 0 : 1, u = b - v * 8, s_ = v ? -1 : 1; g.set(P.x + s_ * (.5 - clamp(u, 0, 6) * .17), 0, P.z); yo.g.rotation.y = -s_ * Math.PI / 2 * (1 - smooth(clamp((u - 6.05) / .8))) + ry; } else if (n === 8 && b >= 7.55 && !cayo) { cayo = true; yo.asienta(); yo.mezcla = 0; } else if (cayo) g.lerp(P, 1 - Math.exp(-2 * dt)); if (n === 8 && !cayo && b < 4) g.z = P.z + .5;
        const ab = Math.abs(Math.sin(b * Math.PI)); yo.puno = n === 4 && b < 4 ? [.15 + .75 * ab, .15 + .75 * ab] : n === 3 && b < 12 || n === 7 ? [1, 1] : n === 6 ? [.25, .1] : [.8, .8]; if (n === 3) { this.cocina(yo, b, dt, _p2.set(P.x, 0, P.z + .76), Math.PI); if (b > 11.9 && this.O.cu) this.O.cu.visible = false; } }; return;
    }
    if (k === 'vue') { const cl = this.vuelta({ vue: y.vue || this.elige('vue') }); yo.lleva = false; yo.gestoFijo = [.4, .9]; yo.anim(cl, { ciclo: true, mezcla: .25 }); mio = paso = () => { const t = reloj - t0; if (!sigue() || t > 5) return acaba(); this.brazos(cl, t); yo.g.rotation.y = ry + .5 * Math.sin(t * .9) * sg; }; return; }
    const g = y.perreo || (this.listo ? 8 + (rnd(3) | 0) : 1), cl = this.CLIP[g] || { 1: 'perreo', 2: 'suelta', 3: 'caminab', 4: 'trote', 5: Adios.es(yo) ? 'adios' : 'admira', 6: 'alcielo', 7: 'senala' }[g]; if (!Pel.clips.c[cl]) return acaba(); const cic = g === 3 || g === 4, S = cic ? 99 : Pel.ev(cl + '.suelta'), D = cic ? 3.4 : Pel.dur(cl); let su = false; yo.lleva = g !== 4; yo.puno = g === 9 ? [.9, .55] : g === 8 ? [.6, .7] : g === 4 ? [.4, .4] : [1, .4]; yo.g.rotation.y = g > 7 ? ry : g === 7 ? -.6 * sg : -.3 * sg; if (g === 7) yo.mira = V(-8 * sg, 9, 4); yo.anim(cl, { ciclo: cic, t: g === 1 ? .92 : cl !== 'adios' && (g === 5 || g === 7) ? .36 : 0, mezcla: .2, igual: true }); if (g === 8 || g === 9) { Son.ctx && Son.b?.mus.gain.setTargetAtTime(.02, Son.ctx.currentTime, .08); g === 8 ? Son.bachata?.() : Son.guitarra?.(); } // la música del menú se baja un momentico
    mio = paso = () => { if (!sigue() || (cic ? reloj - t0 : yo.t) > D - .05) return acaba(); if (!su && yo.t >= S) { su = true; g > 7 ? this.tira(g, sg) : cl === 'adios' ? Adios.cuida() : sueltaBate(g === 6 ? V(0, 9, 0) : g === 2 ? V(0, -.1, 0) : g === 5 ? V(.7 * sg, .35, .3) : g === 7 ? V(1.1 * sg, 2.3, 1.2) : V(1.0 * sg, 6.2, .6), g === 2 ? V(.5, 0, .5 * sg) : V(9, 0, 0)); yo.puno = [.15, .15]; if (g === 8) Son.beso?.(); } };
  },
};

/* ---------- Los sonidos: la bocina del DJ, la guitarra, la bachata, el motor y la foto. Todo se hace aquí mismo, sin bajar nada ---------- */
{
  const S = Son, ahora = () => S.ctx.currentTime + .015, hay = () => S.ctx && S.b; let vivas = [];
  S.golpe = () => { const P = S.pulsos; if (!hay() || !S.lazos.menu || !P?.length) return null; const t = S.ctx.currentTime - Math.min(.25, S.ctx.outputLatency || S.ctx.baseLatency || 0); let p = P[0]; for (const q of P) if (q.a <= t) p = q; return p.b + (t - p.a) / p.s; }; // en qué golpe va la música del menú
  const tono = (f, t, d, v, { tipo = 'sawtooth', a = .006, hasta = 0, a1 = null, sal = S.b.fx } = {}) => { const c = S.ctx, o = c.createOscillator(), g = c.createGain(); o.type = tipo; o.frequency.setValueAtTime(f, t); if (a1) o.frequency.exponentialRampToValueAtTime(a1, t + d); g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(v, t + a); if (hasta) g.gain.setValueAtTime(v, t + hasta); g.gain.exponentialRampToValueAtTime(.0004, t + d); o.connect(g).connect(sal); o.start(t); o.stop(t + d + .02); return o; };
  const ruido = () => S.ru_ ||= (() => { const c = S.ctx, b = c.createBuffer(1, c.sampleRate, c.sampleRate), d = b.getChannelData(0); for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1; return b; })();
  const soplo = (t, d, v, f, q = 1, tipo = 'bandpass', sal = S.b.fx) => { const c = S.ctx, s = c.createBufferSource(), k = c.createBiquadFilter(), g = c.createGain(); s.buffer = ruido(); s.loop = true; k.type = tipo; k.frequency.value = f; k.Q.value = q; g.gain.setValueAtTime(v, t); g.gain.exponentialRampToValueAtTime(.0004, t + d); s.connect(k).connect(g).connect(sal); s.start(t, Math.random() * .8); s.stop(t + d + .02); };
  S.bocina = () => { if (!hay()) return; const c = S.ctx, t = ahora(), f = c.createBiquadFilter(), g = c.createGain(); f.type = 'bandpass'; f.frequency.value = 1350; f.Q.value = .7; g.gain.value = .70; f.connect(g).connect(S.b.fx); for (const [d, l] of [[0, .10], [.16, .10], [.32, .62]]) for (const [n, x] of [[587, 1], [592, .9], [698, .7], [702, .6]]) tono(n * 1.03, t + d, l + .08, .16 * x, { hasta: l, a1: n * .985, sal: f }); };
  // una cuerda pulsada: el ruido que da vueltas y se va apagando. nota: frecuencia; d: segundos; br: cuánto brilla
  const cuerda = (nota, d, br) => { const c = S.ctx, sr = c.sampleRate, N = Math.max(8, Math.round(sr / nota + .5)), n = d * sr | 0, b = c.createBuffer(1, n, sr), x = b.getChannelData(0); let l = 0; for (let i = 0; i < N; i++) { l += (Math.random() * 2 - 1 - l) * br; x[i] = l; } let me = 0; for (let i = 0; i < N; i++) me += x[i] / N; for (let i = 0; i < N; i++) x[i] -= me; b.ra = nota * (N - .5) / sr; /* afinada de verdad */ const k = Math.pow(.001, 1 / (nota * d * 1.1)); for (let i = N; i < n; i++) x[i] = (x[i - N] * .5 + x[i - N + 1] * .5) * k; const e = Math.min(n, 900); for (let i = 0; i < e; i++) x[n - 1 - i] *= i / e; return b; };
  const suena = (b, t, v, sal) => { const c = S.ctx, s = c.createBufferSource(), g = c.createGain(); s.buffer = b; s.playbackRate.value = b.ra || 1; g.gain.value = v; s.connect(g).connect(sal); s.start(t); vivas.push(s); };
  S.callaCuerdas = () => { const L = vivas, g = S.gc_; vivas = []; if (!L.length || !g) return; const t = S.ctx.currentTime; try { g.gain.setTargetAtTime(0, t, .09); } catch {} for (const s of L) try { s.stop(t + .4); } catch {} S.gc_ = null; };
  S.guitarra = () => { // con distorsión, en re menor, que es el tono del dembow: abajo en el golpe, arriba en el medio, y el molino de cierre
    if (!hay()) return; S.callaCuerdas(); const c = S.ctx, t0 = ahora(), B = Perreo.B, w = c.createWaveShaper(), hp = c.createBiquadFilter(), lp = c.createBiquadFilter(), e = c.createGain(), g = S.gc_ = c.createGain(), dl = c.createDelay(.5), dg = c.createGain(); w.curve = Float32Array.from({ length: 513 }, (_, i) => Math.tanh((i / 256 - 1) * 9)); hp.type = 'highpass'; hp.frequency.value = 95; lp.type = 'lowpass'; lp.frequency.value = 3400; lp.Q.value = .9; e.gain.value = 1.5; g.gain.value = .21; dl.delayTime.value = B * .75; dg.gain.value = .24; e.connect(w).connect(hp).connect(lp).connect(g).connect(S.b.fx); lp.connect(dl).connect(dg).connect(g); dg.connect(dl);
    const re = [146.8, 220, 293.7, 349.2], fa = [174.6, 261.6, 349.2, 440], so = [196, 293.7, 392, 466.2], la = [110, 220, 277.2, 329.6], MA = new Map(), nota = (f, d) => { const k = f + '/' + d; if (!MA.has(k)) MA.set(k, cuerda(f, d, .75)); return MA.get(k); };
    [[0, re], [.5, re, 1], [1, fa], [1.5, fa, 1], [2, so], [2.5, so, 1], [3, fa], [3.5, re, 1], [4, la], [4.5, la, 1], [5, la]].forEach(([b, A, up]) => (up ? [...A].reverse().slice(0, 3) : A).forEach((f, i) => suena(nota(f, .62), t0 + b * B + i * .011, up ? .20 : .30, e))); [73.4, ...re, 587.3].forEach((f, i) => suena(nota(f, 2.4), t0 + 6 * B + i * .02, .34, e)); soplo(t0 + 5.7 * B, .2, .05, 2600, .6);
  };
  S.bachata = () => { // el requinto, el bajo y el bongó
    if (!hay()) return; S.callaCuerdas(); const c = S.ctx, t0 = ahora(), B = Perreo.B, g = S.gc_ = c.createGain(), f = c.createBiquadFilter(); f.type = 'highshelf'; f.frequency.value = 2600; f.gain.value = 5; g.gain.value = 1.35; f.connect(g).connect(S.b.fx); const N_ = [587.3, 440, 698.5, 440, 587.3, 440, 349.2, 392, 440, 698.5, 587.3, 440, 554.4, 440, 392, 329.6, 293.7, 440, 587.3, 698.5, 880]; N_.forEach((n, i) => { suena(cuerda(n, .55, .62), t0 + i * B / 2, i % 2 ? .20 : .30, f); if (i % 2 === 0) suena(cuerda(n * 1.005, .5, .5), t0 + i * B / 2 + .014, .12, f); });
    [[0, 73.4], [2, 110], [3, 87.3], [4, 73.4], [6, 110], [7, 82.4], [8, 73.4]].forEach(([b, n]) => tono(n, t0 + b * B, .42, .22, { tipo: 'triangle', sal: g })); for (let i = 0; i < 17; i++) { const t = t0 + i * B / 2, a = i % 8 === 6; tono(a ? 210 : i % 2 ? 520 : 430, t, a ? .16 : .07, a ? .16 : .07, { tipo: 'sine', a: .002, sal: g }); soplo(t, .035, i % 2 ? .035 : .05, 6500, .7, 'highpass', g); }
  };
  S.beso = () => { if (!hay()) return; const t = ahora(); tono(620, t, .10, .26, { tipo: 'sine', a1: 1750 }); soplo(t + .085, .05, .55, 2900, 1.4); };
  S.foto = () => { if (!hay()) return; const t = ahora(); soplo(t, .03, .62, 3800, .8); soplo(t + .065, .045, .46, 2400, .8); tono(5200, t + .02, .5, .03, { tipo: 'sine', a1: 7800 }); };
  S.motor = v => { // el motor chiquito: ronca, lo aceleran y toca la bocinita
    if (!hay()) return; const c = S.ctx; if (!v) { const M = S.mo_; S.mo_ = null; if (M) { const t = c.currentTime; M.g.gain.cancelScheduledValues(t); M.g.gain.setTargetAtTime(0, t, .1); M.o.forEach(o => { try { o.stop(t + .5); } catch {} }); } return; } if (S.mo_) return;
    const t = ahora(), B = Perreo.B, g = c.createGain(), f = c.createBiquadFilter(), p1 = c.createBiquadFilter(), p2 = c.createBiquadFilter(), w = c.createWaveShaper(), o = c.createOscillator(), o2 = c.createOscillator(), r = c.createBufferSource(), rg = c.createGain(), rf = c.createBiquadFilter(); w.curve = Float32Array.from({ length: 257 }, (_, i) => Math.tanh((i / 128 - 1) * 3)); f.type = 'highpass'; f.frequency.value = 130; [[p1, 430, 9, 1.6], [p2, 1150, 11, 1.3]].forEach(([q, a, b, k]) => { q.type = 'peaking'; q.frequency.value = a; q.gain.value = b; q.Q.value = k; }); const lp = c.createBiquadFilter(); lp.type = 'lowpass'; lp.frequency.value = 2100;
    g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(.046, t + .15); o.type = 'sawtooth'; o2.type = 'square'; o.connect(w); o2.connect(w); r.buffer = ruido(); r.loop = true; rf.type = 'bandpass'; rf.frequency.value = 900; rf.Q.value = .6; rg.gain.value = 0; o2.connect(rg.gain); r.connect(rf).connect(rg).connect(w); r.start(t); r.stop(t + 17 * B); w.connect(f).connect(p1).connect(p2).connect(lp).connect(g).connect(S.b.fx); // el escape: una pulsación por vuelta y el soplido que la acompaña
    for (const [q, m] of [[o, 1], [o2, .5]]) { const p = q.frequency; p.setValueAtTime(66 * m, t); for (let i = 0; i < 4; i++) { const x = t + i * 4 * B; p.setValueAtTime(66 * m, x); p.linearRampToValueAtTime((138 + i * 9) * m, x + B * .8); p.linearRampToValueAtTime(92 * m, x + B * 1.7); p.linearRampToValueAtTime(68 * m, x + B * 3.6); } q.start(t); q.stop(t + 17 * B); } S.mo_ = { g, o: [o, o2, r] };
    for (const b of [1, 1.5, 9, 9.5, 10]) for (const n of [622, 784]) tono(n, t + b * B, .13, .032, { tipo: 'square', hasta: .10 });
  };
}

/* ---------- Se engancha en lo que ya estaba ---------- */
{
  const hy = hacerYo; hacerYo = function (...a) { Perreo.deja?.(); return hy.apply(this, a); }; // si cambian al pelotero en medio del ensayo, se recoge todo
  const am = Son.ambiente; Son.ambiente = function (m, ...a) { if (m !== 'menu' && Pel.listo) setTimeout(() => Perreo.carga(), 1500); return am.call(this, m, ...a); };
}
const _p2 = V();
