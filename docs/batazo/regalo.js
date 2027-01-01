// El regalo de fin de año: un guante que brilla, solo para quien lo reclame el 31 de diciembre de 2026 (hora de RD).
// Se engancha al juego desde aquí. Va cargado de último. No hay servidor: la hora para reclamarlo se le pregunta a la página, no al teléfono.
const Regalo = {
  A: 2026, ABRE: Date.parse('2026-12-31T04:00:00Z'), CIERRA: Date.parse('2027-01-01T04:00:00Z'), // el 31 entero, hora de RD
  NOMBRE: 'Guante Fin de Año 2026',
  ahora: () => Date.now() + ((typeof Cuenta !== 'undefined' && Cuenta.df) || 0) * 1000,
  abierto(t = this.ahora()) { return !!window.SITIO && t >= this.ABRE && t < this.CIERRA; },
  tengo: () => lin().rg?.a === Regalo.A,
  falta(t = this.ahora()) { const m = Math.max(1, Math.ceil((this.CIERRA - t) / 6e4)); return m > 59 ? `${Math.floor(m / 60)} h ${m % 60} min` : `${m} min`; },

  async hora() { // la hora de la página: cambiar la del teléfono no sirve para reclamarlo tarde
    const c = new AbortController(), t = setTimeout(() => c.abort(), 9e3);
    try { const r = await fetch(`${location.pathname}?h=${Date.now()}`, { method: 'HEAD', cache: 'no-store', signal: c.signal }), d = Date.parse(r.headers.get('date')); if (!r.ok || !d) throw Error('sin hora'); return d + (+r.headers.get('age') || 0) * 1000; } finally { clearTimeout(t); }
  },
  async reclama() { // 'ya', 'tarde' o 'sinred'
    if (this.tengo()) return 'ya'; let t; try { t = await this.hora(); } catch { return 'sinred'; }
    if (t < this.ABRE || t >= this.CIERRA) return 'tarde'; lin().rg = { a: this.A, t, on: 1 }; guardaLin(); return 'ya';
  },

  /* ---------- Quién lo lleva puesto ---------- */
  puesto(y) { // rgx: es un ensayo, o el rival avisó que lo trae
    if (!y) return false; if (y.rgx) return true; if (y.tpx || y.aj || !(y.mio || y === G?.yo || y === lin().yo || y === UI.borr)) return false; return this.tengo() && !!lin().rg.on;
  },
  viste(m, y) { if (this.puesto(y) && m?.mat?.userData.u?.uRg) this.prende(m, y); return m; },
  prende(m, y) { const u = m.mat.userData.u; if (u.uRg.value) return; u.uRg.value = 1; u.uRgT.value = this.letrero(y); this.brillo(m); },

  /* ---------- Las letras cosidas: el año y tu nombre ---------- */
  letreros: {},
  letrero(y) {
    const q = y?.nombre ? y : miPerfil(), n = q?.nombre ? aspecto(q).nombre.toUpperCase() : 'BATAZO';
    return this.letreros[n] ||= lienzo(256, 256, x => {
      x.clearRect(0, 0, 256, 256); x.textAlign = 'center'; x.textBaseline = 'middle'; x.lineJoin = 'round'; x.strokeStyle = '#02030a';
      const di = (s, px, Y, col, max = 236) => { x.font = `italic 900 ${px}px "Saira Condensed","Arial Narrow",sans-serif`; x.lineWidth = px * .2; x.strokeText(s, 128, Y, max); x.fillStyle = col; x.fillText(s, 128, Y, max); };
      di('FIN DE AÑO', 40, 62, '#ffffff'); di('2026', 96, 132, '#ffd45a'); di(n, 34, 202, '#ffffff', 200);
    });
  },

  /* ---------- El brillo alrededor: un halo, destellos y un rastro de chispas ---------- */
  vivos: new Set(),
  tex: {},
  dibujos() {
    if (this.tex.halo) return this.tex;
    this.tex.halo = lienzo(128, 128, x => { const g = x.createRadialGradient(64, 64, 4, 64, 64, 64); g.addColorStop(0, 'rgba(255,255,255,.85)'); g.addColorStop(.35, 'rgba(255,220,140,.35)'); g.addColorStop(1, 'rgba(255,180,60,0)'); x.fillStyle = g; x.fillRect(0, 0, 128, 128); });
    this.tex.estrella = lienzo(128, 128, x => { const g = x.createRadialGradient(64, 64, 0, 64, 64, 22); g.addColorStop(0, '#fff'); g.addColorStop(1, 'rgba(255,255,255,0)'); x.fillStyle = g; x.fillRect(0, 0, 128, 128);
      for (const [a, l, w] of [[0, 62, 5], [Math.PI / 2, 62, 5], [Math.PI / 4, 30, 3], [-Math.PI / 4, 30, 3]]) { x.save(); x.translate(64, 64); x.rotate(a); const q = x.createLinearGradient(-l, 0, l, 0); q.addColorStop(0, 'rgba(255,255,255,0)'); q.addColorStop(.5, '#fff'); q.addColorStop(1, 'rgba(255,255,255,0)'); x.fillStyle = q; x.beginPath(); x.moveTo(-l, 0); x.lineTo(0, -w); x.lineTo(l, 0); x.lineTo(0, w); x.closePath(); x.fill(); x.restore(); } });
    return this.tex;
  },
  brillo(m) {
    const hu = m.hu?.[Pel.BI.manoL]; if (!hu) return; const T = this.dibujos(), j = Pel.J[Pel.BI.manoL], g = new THREE.Group(); g.position.set(.667 - j[0], .992 - j[1], .159 - j[2]); hu.add(g);
    const chispa = (map, col, k) => { const s = new THREE.Sprite(new THREE.SpriteMaterial({ map, color: new THREE.Color(col).multiplyScalar(k), transparent: true, depthWrite: false, blending: THREE.AdditiveBlending })); g.add(s); return s; };
    const halo = chispa(T.halo, '#ffb52e', 1.35); halo.scale.setScalar(.62); halo.renderOrder = 6;
    const P = [[.13, .05, .10], [-.12, .10, .06], [.04, -.14, .12], [-.07, -.08, -.11], [.10, .13, -.08], [-.14, -.02, .08], [.02, .17, .02]], C = ['#ffffff', '#ffd45a', '#8fd0ff', '#ff8aa0', '#ffffff', '#ffd45a', '#b8ffe9'];
    const est = P.map((p, i) => { const s = chispa(T.estrella, C[i], 2.6); s.position.set(...p); s.renderOrder = 9; return s; });
    const G_ = { m, g, halo, est, t: Math.random() * 9, e: 0, ult: null }; this.vivos.add(G_);
    const tick0 = m.tick, quitar0 = m.quitar; m.tick = dt => { tick0(dt); this.anima(G_, dt); }; if (quitar0) m.quitar = () => { this.vivos.delete(G_); quitar0.call(m); };
  },
  anima(G_, dt) {
    const { m, g, halo, est } = G_, pz = m.piezas.guante; g.visible = !!pz?.visible; if (!g.visible || !(dt > 0)) return; const t = G_.t += dt;
    const jug = modo === 'juego'; halo.material.depthTest = !jug; halo.scale.setScalar(jug ? .80 : .62); // en el partido, el resplandor se ve aunque el cuerpo tape el guante
    halo.material.opacity = (jug ? .55 : .42) + .14 * Math.sin(t * 3.1);
    est.forEach((s, i) => { const k = Math.max(0, Math.sin(t * (2.3 + i * .37) + i * 1.9)), q = k * k * k; s.scale.setScalar(.015 + (jug ? .22 : .13) * q); s.material.depthTest = !jug; s.material.opacity = q; s.material.rotation = t * .6 + i; });
    if (!m.g.parent || !m.g.visible) return; const p = g.getWorldPosition(G_.p ||= new THREE.Vector3());
    const v = G_.ult ? p.distanceTo(G_.ult) / dt : 0; (G_.ult ||= new THREE.Vector3()).copy(p); // moviéndose deja más chispas
    G_.e += dt * (16 + Math.min(70, v * 30));
    for (; G_.e >= 1; G_.e--) this.echa(p.x + rnd(-.11, .11), p.y + rnd(-.13, .13), p.z + rnd(-.11, .11), rnd(-.05, .05), rnd(-.02, .12), rnd(-.05, .05), this.ORO[rnd(this.ORO.length) | 0], rnd(.35, .8), rnd(.008, .022) * (jug ? 1.7 : 1), -.35, .6);
  },

  /* ---------- Las chispas sueltas (también los fuegos al atrapar) ---------- */
  ORO: [[3, 1.9, .5], [3, 2.6, 1.4], [2.6, 2.6, 2.8], [3, 1.3, .2]],
  N: 700, ch: null, L: null, i: 0,
  monta() {
    if (this.ch) { if (this.ch.parent !== Mo.S) Mo.S.add(this.ch); return this.ch; }
    const n = this.N, q = new THREE.BufferGeometry(); q.setAttribute('position', new THREE.BufferAttribute(new Float32Array(n * 3), 3)); q.setAttribute('c', new THREE.BufferAttribute(new Float32Array(n * 4), 4)); q.setAttribute('s', new THREE.BufferAttribute(new Float32Array(n), 1));
    const mat = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, uniforms: { h: { value: 400 } },
      vertexShader: 'attribute vec4 c;attribute float s;uniform float h;varying vec4 k;void main(){k=c;vec4 v=modelViewMatrix*vec4(position,1.);gl_Position=projectionMatrix*v;gl_PointSize=c.a>0.?clamp(s*h*projectionMatrix[1][1]/-v.z,2.5,90.):0.;}',
      fragmentShader: 'varying vec4 k;void main(){float d=length(gl_PointCoord-.5)*2.;float a=smoothstep(1.,.1,d);if(a*k.a<.01)discard;gl_FragColor=vec4(k.rgb*(1.+smoothstep(.45,0.,d)),a*k.a);}' });
    this.ch = new THREE.Points(q, mat); this.ch.frustumCulled = false; this.ch.renderOrder = 10; this.L = Array(n).fill(null); Mo.S.add(this.ch); return this.ch;
  },
  echa(x, y, z, vx, vy, vz, c, vida, s, g = -3, roce = 1.4) { this.monta(); const i = this.i = (this.i + 1) % this.N; this.L[i] = { x, y, z, vx, vy, vz, c, vida, d: vida, s, g, roce }; },
  corre(dt) {
    if (!this.ch) return; const G = this.ch.geometry, P = G.attributes.position.array, C = G.attributes.c.array, S = G.attributes.s.array; let hay = 0;
    for (let i = 0; i < this.N; i++) { const q = this.L[i]; if (!q) continue; q.vida -= dt; hay = 1; if (q.vida <= 0) { this.L[i] = null; C[i * 4 + 3] = 0; continue; }
      const f = Math.exp(-q.roce * dt); q.vx *= f; q.vz *= f; q.vy = q.vy * f + q.g * dt; q.x += q.vx * dt; q.y += q.vy * dt; q.z += q.vz * dt; const u = q.vida / q.d; P[i * 3] = q.x; P[i * 3 + 1] = q.y; P[i * 3 + 2] = q.z; C[i * 4] = q.c[0]; C[i * 4 + 1] = q.c[1]; C[i * 4 + 2] = q.c[2]; C[i * 4 + 3] = Math.min(1, u * 2.2) * (u > .5 || Math.sin(q.vida * 40 + i) > -.3 ? 1 : .25); S[i] = q.s; }
    if (!hay && !this.habia) return; this.habia = hay; this.ch.material.uniforms.h.value = Mo.h * (Mo.pr || 1) / 2; for (const a of ['position', 'c', 's']) G.attributes[a].needsUpdate = true;
  },
  fuego(p, k = 1, col = null) { // un fuego artificial: k es el tamaño
    const C = col || [[3, 1.8, .35], [3.2, .25, .3], [.35, .9, 3.4], [3, 3, 3]][rnd(4) | 0];
    for (let i = 0; i < 90; i++) { const a = rnd(6.283), z = rnd(-1, 1), r = Math.sqrt(1 - z * z), v = (i < 64 ? 1.9 : rnd(.4, 1.4)) * k * rnd(.85, 1.1); this.echa(p.x, p.y, p.z, Math.cos(a) * r * v, z * v + .25 * k, Math.sin(a) * r * v, i % 7 ? C : [3, 3, 3], rnd(.7, 1.35), rnd(.018, .042) * Math.max(.6, k), -1.7 * k, 2.1); }
  },
  alAtrapar() { // cuando tú la coges con este guante, sale la fiesta del guante
    for (const { m, g } of this.vivos) { if (!m.yo || !m.g.parent || !m.g.visible || !g.visible) continue; const p = g.getWorldPosition(new THREE.Vector3()); this.fuego(p, .7, [3, 1.8, .35]); this.fuego(V(p.x, p.y + 1.7, p.z), 1.25); this.fuego(V(p.x + .9, p.y + 2.1, p.z - .5), .8); Son.toca('cohete', .28); return; }
  },

  /* ---------- El dibujo plano del guante, para los botones ---------- */
  icono(w = 52) {
    const i = `rg${this.ni = (this.ni || 0) + 1}`;
    return `<svg class="rgi" viewBox="0 0 120 120" width="${w}" height="${w}" aria-hidden="true"><defs><linearGradient id="${i}" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#3b2a7a"/><stop offset=".55" stop-color="#0a0b26"/><stop offset="1" stop-color="#2a0f52"/></linearGradient></defs><path d="M34 104C18 92 12 70 16 52c2-7 11-6 12 1l4 16V26c0-9 13-9 13 0v28l2-34c1-9 13-8 13 1l-1 33 6-30c2-9 14-6 12 3l-6 31 12-22c5-8 15-2 11 6L81 72c-2 18-9 27-18 32z" fill="url(#${i})" stroke="#ffc933" stroke-width="4" stroke-linejoin="round"/><path d="M31 71C45 58 66 58 81 68M38 100h24" fill="none" stroke="#ffc933" stroke-width="3" stroke-linecap="round"/><path d="M54 66l4 12 12 4-12 4-4 12-4-12-12-4 12-4z" fill="#fff"/><path d="M98 14l2.500 8 8 2.500-8 2.500-2.500 8-2.500-8-8-2.500 8-2.500zM16 20l2 6 6 2-6 2-2 6-2-6-6-2 6-2z" fill="#ffe28a"/></svg>`;
  },

  /* ---------- Enseñarlo en grande: tu pelotero con el guante y la cámara encima ---------- */
  muestra(giro = true) {
    if (modo !== 'menu' || !yo) return; Zap.deja?.(); const base = miPerfil() || { cara: 1, num: 27, bate: 0, medias: 1, cadena: 1, nombre: '' }, y = { ...base, rgx: 1 }, e = G ? miEq() : PAIS[0]; yo.quitar(); yo = null; yo = defensor(y, e, true); Mo.S.add(yo.g); ponMenu();
    const el = yo, t0 = reloj, s = lado(), v0 = UI.vista, r = $('#panel').getBoundingClientRect(), vert = Mo.w / Mo.h < 1, abajo = vert && r.width > Mo.w * .85; let fin = false, mio, prox = .5;
    const acaba = Zap.deja = () => { if (fin) return; fin = true; if (Zap.deja === acaba) Zap.deja = null; if (paso === mio) paso = null; if (modo !== 'menu') return; if (yo === el) hacerYo(miPerfil() || undefined); camMenu(false); };
    this.pose(el); camMenu(false); if (abajo) Cam.vista = clamp(.5 - (r.top / 2 + 8) / Mo.h, 0, .36); if (!vert) Cam.vx = Math.min(.24, (r.width + 24) / Mo.w / 2);
    mio = paso = () => {
      const q = reloj - t0; if (yo !== el || modo !== 'menu' || UI.vista !== v0) return acaba(); if (giro) yo.g.rotation.y = s * (-.42 + .22 * Math.sin(q * .7));
      yo.g.updateMatrixWorld(true); const m = this.centro(yo);
      Cam.va_(V(m.x * .8, m.y + .06, m.z + (vert ? 1.05 : 1.2)), V(m.x, m.y - .02, m.z), vert ? 30 : 27, 6); Est.foco(m, 1.7);
      if (q > prox) { prox = q + 1.15; this.fuego(V(m.x + rnd(-.55, .55), m.y + rnd(.15, .55), m.z - .45), rnd(.45, .75)); }
    };
  },
  // el brazo sube el guante delante del pecho y la muñeca le pone la cara a la cámara, con los dedos para arriba
  pose(m) {
    m.puno = [.10, .45]; m.lleva = false; m.anim('parado', { ciclo: true, mezcla: 0 }); const tick0 = m.tick, T = new THREE.Vector3();
    m.tick = dt => { m.g.updateMatrixWorld(true); T.set(.33, 1.36, .34).multiplyScalar(m.o.alto || 1).applyMatrix4(m.g.matrixWorld); m.alcance = { p: T, w: 1 }; tick0(dt); this.muneca(m); };
    m.tick(.016);
  },
  muneca(m) {
    if (m.zurdo) return; const h = m.huesoDe('manoL'); h.parent.updateWorldMatrix(true, false);
    const c = Mo.C.position.clone().sub(h.getWorldPosition(new THREE.Vector3())); c.y = 0; c.normalize(); const arriba = V(-.18, 1, 0).addScaledVector(c, .10).normalize(); c.addScaledVector(arriba, -c.dot(arriba)).normalize();
    const a = V(.347, -.778, .524), n = V(.844, .502, .187).multiplyScalar(this.CARA), A = new THREE.Matrix4().makeBasis(arriba, c, new THREE.Vector3().crossVectors(arriba, c)), B = new THREE.Matrix4().makeBasis(a, n, new THREE.Vector3().crossVectors(a, n)).transpose();
    h.quaternion.copy(h.parent.getWorldQuaternion(new THREE.Quaternion()).invert().multiply(new THREE.Quaternion().setFromRotationMatrix(A.multiply(B))));
  },
  CARA: -1,
  centro(m, out = new THREE.Vector3()) { const h = m.huesoDe('manoL'), j = Pel.J[Pel.BI.manoL]; h.updateWorldMatrix(true, false); return out.set(.667 - j[0], .992 - j[1], .159 - j[2]).applyMatrix4(h.matrixWorld); },

  /* ---------- Las pantallas ---------- */
  cuentaAtras(e) { clearInterval(this.tk); this.tk = setInterval(() => { const q = [...$$('.rgq')]; if (!q.length) return clearInterval(this.tk); if (!this.abierto()) { clearInterval(this.tk); if (UI.vista === 'regalo') this.ver(); else q.forEach(x => x.closest('.rgb')?.remove()); return; } q.forEach(x => { x.textContent = this.falta(); }); }, 2e4); },
  ver() {
    if (modo !== 'menu') return; this.visto = true; if (UI.vista !== 'regalo') this.de = UI.vista; UI.vista = 'regalo'; UI.tema?.(); const volver = () => { Zap.deja?.(); this.de === 'casa' && G ? UI.casa() : UI.portada(); };
    const n = miPerfil()?.nombre, tengo = this.tengo(), abierto = this.abierto();
    const guardalo = tengo && typeof Cuenta !== 'undefined' && Cuenta.va() && !Cuenta.N && !!Dentro; // dentro de TikTok el juego se borra al cerrar
    if (tengo) {
      UI.panel(`<h2>¡Ya es tuyo!</h2><p class="info"><b>${this.NOMBRE}</b>${n ? `, con el nombre de ${esc(n)}` : ''}. Gracias por jugar. Después del 31 de diciembre nadie más lo puede reclamar.</p>${guardalo ? `<div class="aviso oro"><p><b>${Dentro.n === 'esta aplicación' ? 'Esta aplicación' : Dentro.n} borra el juego cuando lo cierras.</b> Ponle usuario y clave para no perder tu guante.</p></div><button class="gran" id="rggua">Guardar mi guante</button><button class="lin" id="rgok">Después</button>` : `<button class="gran" id="rgok">A jugar<small>Sale en tu mano cuando estás en el terreno</small></button>${miPerfil() ? '' : '<button class="seg" id="rgnom">Ponle tu nombre<small>Crea tu pelotero y sale cosido en el guante</small></button>'}`}`, 'abajo tarjeta rgt');
    } else if (abierto) {
      UI.panel(`<p class="rgc">Solo por hoy, 31 de diciembre</p><h2>Tu regalo de fin de año</h2><p class="info">Gracias por jugar. Reclama este guante: brilla, tira fuegos artificiales cuando atrapas y después de hoy nadie más lo puede conseguir.</p><button class="gran" id="rgsi">¡Reclámalo!<small>Se va en <b class="rgq">${this.falta()}</b></small></button><p class="mal" id="rgmal" role="alert" hidden></p><button class="lin" id="rgno">Después</button>`, 'abajo tarjeta rgt');
    } else UI.panel(`<h2>Se acabó el regalo</h2><p class="info">El guante de fin de año solo se podía reclamar el 31 de diciembre.</p><button class="gran" id="rgno">Volver</button>`, 'abajo tarjeta');
    if ($('#rgno')) $('#rgno').onclick = () => { Son.clic(); volver(); };
    if ($('#rgok')) $('#rgok').onclick = () => { Son.clic(); volver(); };
    if ($('#rgnom')) $('#rgnom').onclick = () => { Son.abrir(); Son.clic(); Zap.deja?.(); verPerfil(() => this.ver()); };
    if ($('#rggua')) $('#rggua').onclick = () => { Son.abrir(); Son.clic(); Zap.deja?.(); const f = async () => { await Cuenta.ofrece('Para que no pierdas tu guante de fin de año.'); if (modo === 'menu') this.ver(); }; miPerfil() ? f() : verPerfil(f); };
    if ($('#rgsi')) $('#rgsi').onclick = async () => {
      Son.abrir(); Son.clic(); const b = $('#rgsi'); b.disabled = true; b.textContent = 'Reclamando…'; const r = await this.reclama(); if (UI.vista !== 'regalo') return;
      if (r === 'sinred') { b.disabled = false; b.textContent = 'Probar otra vez'; const m = $('#rgmal'); if (m) { m.textContent = 'No hay conexión. Revisa tu internet y toca otra vez.'; m.hidden = false; } return; }
      this.ver(); if (r === 'ya') this.fiesta();
    };
    if (tengo || abierto) this.muestra(); this.cuentaAtras();
  },
  fiesta() { // lo reclamaste
    Son.toca('cohete', .5); Son.toca('aplauso', .85, { bus: 'gente' }); setTimeout(() => Son.toca('cohete', .35), 450); Fx.papelitos?.(true, V(0, 0, -5), '#ffd23f', '#ffffff'); setTimeout(() => { if (modo === 'menu') Fx.limpia?.(); }, 8000);
    const m = yo?.huesoDe && this.centro(yo); if (m) for (let i = 0; i < 6; i++) setTimeout(() => { if (UI.vista === 'regalo') this.fuego(V(m.x + rnd(-.7, .7), m.y + rnd(0, .7), m.z - rnd(.2, .7)), rnd(.55, .9)); }, i * 170);
  },
  boton() { // el que queda puesto en la portada y en tu casa
    if (this.tengo()) return this.abierto() ? `<button class="rgb ya">${this.icono(40)}<span><b>Tu guante de fin de año</b><small>Ya es tuyo. Toca para verlo</small></span></button>` : '';
    return this.abierto() ? `<button class="rgb">${this.icono(52)}<span><b>Reclama tu guante</b><small>Regalo de fin de año · solo hoy · <i class="rgq">${this.falta()}</i></small></span></button>` : '';
  },
  pon(antes) { // mete el botón antes de lo que se diga y, la primera vez del día, abre el regalo solo
    const h = this.boton(), a = antes(); if (!h || !a) return; a.insertAdjacentHTML('beforebegin', h); $('#panel .rgb').onclick = () => { Son.abrir(); Son.clic(); this.ver(); }; this.cuentaAtras();
  },
  ofrece(n = 0) { // al abrir el juego, una sola vez
    if (this.visto || this.tengo() || !this.abierto()) return; const libre = modo === 'menu' && ['portada', 'casa'].includes(UI.vista) && !Du.mesa && !Zap.deja && !UI.tocado && !(typeof Cuenta !== 'undefined' && Cuenta.busca) && typeof Juego !== 'undefined' && Juego.listo;
    if (libre) return this.ver(); if (n < 40) setTimeout(() => this.ofrece(n + 1), 700);
  },

  /* ---------- En Pelotero ---------- */
  editor() { return this.tengo() ? `<div class="campo alto"><span><b>Regalo de fin de año</b></span><div class="chips"><button type="button" class="chip" data-rg aria-pressed="${!!lin().rg.on}">${this.NOMBRE}</button></div></div>` : ''; },
  ataEditor(b) {
    const x = $('[data-rg]'); if (!x) return; x.onclick = () => { const L = lin(), si = !L.rg.on; L.rg = { ...L.rg, on: si ? 1 : 0 }; guardaLin(); Son.clic(); x.setAttribute('aria-pressed', si); UI.tocado = 1; if (modo === 'menu') { hacerYo(b, G ? miEq() : PAIS[0]); if (si) this.muestraCorta(b); } };
    $$('[data-tor]').forEach(t => t.addEventListener('click', () => { if (Tor.premio(+t.dataset.tor).t === 'g' && lin().rg.on) { lin().rg = { ...lin().rg, on: 0 }; guardaLin(); x.setAttribute('aria-pressed', false); } })); // un guante a la vez
  },
  muestraCorta(b) { // en el editor, se ve puesto unos segundos
    if (modo !== 'menu' || !yo) return; Zap.deja?.(); yo.quitar(); yo = null; yo = defensor({ ...b, rgx: 1 }, G ? miEq() : PAIS[0], true); Mo.S.add(yo.g); ponMenu(); this.pose(yo);
    const el = yo, t0 = reloj; let fin = false, mio; const acaba = Zap.deja = () => { if (fin) return; fin = true; if (Zap.deja === acaba) Zap.deja = null; if (paso === mio) paso = null; if (modo !== 'menu') return; if (yo === el) hacerYo(b, G ? miEq() : PAIS[0]); camMenu(false); };
    camMenu(false); const r = $('#panel').getBoundingClientRect(), al = Mo.w / Mo.h < 1 && r.width > Mo.w * .85; if (al) Cam.vista = clamp(.5 - (r.top / 2 + 8) / Mo.h, 0, .36);
    mio = paso = () => { const q = reloj - t0; if (yo !== el || modo !== 'menu' || !$('[data-rg]') || q > 9) return acaba(); yo.g.rotation.y = lado() * (-.42 + .22 * Math.sin(q * .8)); yo.g.updateMatrixWorld(true); const m = this.centro(yo); Cam.va_(V(m.x * .8, m.y + .06, m.z + 1.3), m, al ? 30 : 25, 6); Est.foco(m, 1.7); };
  },
};

{
  document.head.insertAdjacentHTML('beforeend', `<style>
.rgb{display:grid;grid-template-columns:auto 1fr;gap:10px;align-items:center;text-align:left;width:100%;padding:8px 14px 9px 10px;background:linear-gradient(105deg,#fff0 42%,#ffffff55 50%,#fff0 58%) 100% 0/300% 100%,linear-gradient(105deg,#5a2bb8,#1a1350 55%,#7a4a00);border:2px solid #ffc933;box-shadow:0 0 18px #ffc93366;animation:rgla 2.2s ease-in-out infinite,rgbr 2.6s linear infinite}
.rgb span{display:grid;line-height:1.1}.rgb b{font-size:23px;font-weight:900;font-style:italic;color:#ffe28a}.rgb small{font-size:15px;font-weight:700;color:#fff}.rgb i{font-style:normal}.portada .rgb{max-width:400px}.rgb.ya{animation:none;box-shadow:none;background:linear-gradient(105deg,#2a1a5c,#0b101c)}
.rgt .gran::before{background:linear-gradient(105deg,#fff0 42%,#ffffffb0 50%,#fff0 58%) 100% 0/300% 100%,var(--oro);animation:rgbr 2.6s linear infinite}
.tel #panel.rgt .gran:not(:disabled){position:relative;bottom:auto}.tel #panel.rgt .gran:not(:disabled)::after{display:none}.rgt .gran small{opacity:1}.rgc{font-weight:900;font-style:italic;color:var(--oro);letter-spacing:.04em;text-transform:uppercase}.rgt h2{color:#ffe28a;text-shadow:0 0 14px #ffc93388}
@media(max-height:500px){.rgb{padding:5px 12px 6px 10px}.rgb b{font-size:20px}.rgb small{font-size:14px}.rgb .rgi{width:38px;height:38px}}
@keyframes rgla{50%{box-shadow:0 0 30px #ffc933cc}}@keyframes rgbr{0%{background-position:100% 0,0 0}60%,100%{background-position:-10% 0,0 0}}
</style>`);

  /* ---------- El guante en 3D: se le añade al material de los peloteros ---------- */
  Regalo.shader = f => f.replace('uniform vec2 uBv;', 'uniform vec2 uBv;uniform float uRg;uniform sampler2D uRgT;')
    .replace('else if(z==10', `else if(z==10&&uRg>.5){
 vec3 A1=vec3(-.347,.778,-.524),A2=vec3(-.409,.378,.831),A3=vec3(.844,.502,.187),d=vB-vec3(.667,.992,.159);float u=dot(d,A2),v=dot(d,A1),w=dot(d,A3);
 float n=nz(vB*24.)*.65+nz(vB*67.)*.35;c=mix(vec3(.003,.005,.030),vec3(.070,.010,.120),smoothstep(.34,.78,n));c*=.82+.36*nz(vB*330.);gRug=.22;gMet=.45;
 totalEmissiveRadiance+=vec3(.05,.02,.16)*smoothstep(.45,.85,n);
 float borde=smoothstep(.60,.82,1.-abs(dot(normalize(vBn),A3)));
 float dedo=(1.-smoothstep(.0017,.0032,abs(fract(u/.046+.5)-.5)*.046))*(1.-smoothstep(-.050,-.032,v));
 float arco=1.-smoothstep(.0020,.0038,abs(length(vec2(u+.015,v-.040))-.078));
 float g=max(borde,max(dedo,arco));c=mix(c,vec3(1.,.56,.06),g);gMet=mix(gMet,1.,g);gRug=mix(gRug,.18,g);
 totalEmissiveRadiance+=vec3(1.,.48,.04)*g*(.55+2.0*pow(max(0.,sin(v*34.+u*12.-uTi*4.2)),10.));
 vec3 fu=vec3(0.);
 for(int i=0;i<5;i++){float fi=float(i),T=uTi*.60+fi*.41,k=floor(T),t=fract(T);
  float s1=fract(sin((k+fi*7.)*12.9898)*4375.853),s2=fract(sin((k+fi*13.)*78.233)*2463.634);
  vec2 p=vec2(u,v)-vec2(-.080+.14*s1,-.075+.19*s2);float r=length(p),a=atan(p.y,p.x),R=.010+.050*(1.-(1.-t)*(1.-t)),rayos=pow(max(0.,cos(a*11.+s1*6.)),5.);
  float anillo=exp(-pow((r-R)/.0055,2.))*(.20+rayos*1.5)+exp(-pow((r-R*.60)/.0040,2.))*rayos*.9,centro=exp(-r*r/.00010)*max(0.,1.-t*4.);
  vec3 col=i==0?vec3(1.,.62,.08):i==1?vec3(1.,.05,.07):i==2?vec3(.07,.33,1.):i==3?vec3(.08,1.,.72):vec3(1.,.08,.72);
  fu+=col*(anillo*(1.-t)+centro*2.);}
 totalEmissiveRadiance+=fu*3.0*(1.-g*.6);
 vec3 cel=vB*170.;float h=hs(cel);if(h>.962)totalEmissiveRadiance+=vec3(.85,.92,1.)*(.12+2.6*pow(max(0.,sin(uTi*4.+h*190.)),8.))*(1.-g)*smoothstep(.45,.1,length(fract(cel)-.5));
 float bar=exp(-pow((v+u*.6-(fract(uTi*.45)*.95-.40))/.011,2.));totalEmissiveRadiance+=vec3(1.,.90,.66)*bar*1.5;
 vec2 q=vec2((w>0.?-1.:1.)*u,.030-v)/.105+.5;if(abs(w)>.004&&q.x>0.&&q.x<1.&&q.y>0.&&q.y<1.){vec4 x=texture2D(uRgT,q);float k=x.a*smoothstep(.05,.30,abs(dot(normalize(vBn),A3)));c=mix(c,x.rgb*.25,k);gMet=mix(gMet,0.,k);gRug=mix(gRug,.5,k);totalEmissiveRadiance=mix(totalEmissiveRadiance,x.rgb*1.15,k);}
}
else if(z==10`);
  const mat0 = Pel.material, nada = new THREE.Texture();
  Pel.material = o => {
    const m = mat0(o), u = m.userData.u; u.uRg = { value: 0 }; u.uRgT = { value: nada };
    const antes = m.onBeforeCompile, clave = m.customProgramCacheKey; m.onBeforeCompile = (s, r) => { antes(s, r); Object.assign(s.uniforms, { uRg: u.uRg, uRgT: u.uRgT }); s.fragmentShader = Regalo.shader(s.fragmentShader); }; m.customProgramCacheKey = () => clave.call(m) + 'rg'; return m;
  };

  /* ---------- Los enganches con el juego ---------- */
  const defensor0 = defensor; defensor = function (y, e, local, ...x) { return Regalo.viste(defensor0(y, e, local, ...x), y); };
  const fx0 = Fx.tick; Fx.tick = function (dt) { fx0.apply(this, arguments); Regalo.corre(dt); };
  const coge0 = Voz.coge; Voz.coge = function () { coge0.apply(this, arguments); Regalo.alAtrapar(); };

  // en línea: el que lanza es un muñeco del equipo; si el que lanza en esa entrada trae el guante, se le pone
  const llego0 = Du.llego, saluda0 = Du.saluda, salio0 = Du.salio, rival0 = hacerRival;
  Du.saluda = function () { saluda0.apply(this, arguments); if (this.real && this.S && Regalo.tengo() && lin().rg.on) this.S.manda('rg', { a: Regalo.A }); };
  Du.llego = function (t, d) { const M = this.mesa; if (!M) return llego0.call(this, t, d); if (t === 'rg') { M.rg = d?.a === Regalo.A; if (M.otro?.yo && M.rg) M.otro.yo.rgx = 1; return; } const r = llego0.call(this, t, d); if (t === 'hola' && M.rg && M.otro?.yo) M.otro.yo.rgx = 1; return r; };
  Du.salio = function () { if (this.mesa && !this.on) this.mesa.rg = 0; return salio0.apply(this, arguments); };
  hacerRival = function (e, local, barrio, op) { const r = rival0(e, local, barrio, op); if (Du.on && Du.D && Du.P?.[0]) { const p = Du.P[Du.D.alta ? 1 : 0]?.yo; if (Regalo.puesto(p) && pit?.mat?.userData.u?.uRg) Regalo.prende(pit, p); } return r; };

  const portada0 = UI.portada; UI.portada = function () { portada0.apply(this, arguments); Regalo.pon(() => $('#empezar')); setTimeout(() => Regalo.ofrece(), 900); };
  const casa0 = UI.casa; UI.casa = function () { casa0.apply(this, arguments); if (UI.vista === 'casa') { Regalo.pon(() => $('#panel header')?.nextElementSibling); setTimeout(() => Regalo.ofrece(), 900); } };
  const editor0 = UI.editor; UI.editor = function (b, pie) { const h = editor0.call(this, b, pie), i = h.indexOf('<div class="campo alto"><span>Protectores</span>'), x = Regalo.editor(); return !x ? h : i < 0 ? h + x : h.slice(0, i) + x + h.slice(i); };
  const atar0 = UI.atarEditor; UI.atarEditor = function (b, e) { atar0.apply(this, arguments); Regalo.ataEditor(b); };
  if (window.SITIO && typeof Cuenta !== 'undefined') Cuenta.hora().catch(() => {});
}
