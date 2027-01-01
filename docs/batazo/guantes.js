// El guante y la mascota 3D de Juan. Van en el mismo hueso de la mano que las piezas de antes: se abren, se cierran al atrapar
// y la bola queda en la bolsa. Si no bajan, o si llevas un guante de premio, se ve el de antes.
const Guantes = {
  // ajuste sobre la muñeca del pelotero, en los ejes del diseño: x el lado, y hacia las puntas, z hacia afuera de la palma (metros)
  AJ: { guante: { s: 1, x: 0, y: -.006, z: -.012 }, mascota: { s: 1, x: 0, y: -.006, z: -.014 } },
  datos: {}, pide: {}, vivos: new Set(), tx: null,

  texturas() { return this.tx ||= Promise.all(['c', 'n', 'mr'].map(s => Carga.tex(`datos/guante_${s}.webp`, { srgb: s === 'c', an: 8, voltea: false }))); },
  carga(n) { // 'guante' o 'mascota': se baja una sola vez
    return this.pide[n] ||= Promise.all([Carga.json(`datos/${n}.geo.json`), this.texturas()]).then(async ([J, T]) => {
      const t = atob(J.datos), u = new Uint8Array(t.length); for (let i = 0; i < u.length; i++) u[i] = t.charCodeAt(i);
      const b = await abre(u.buffer), [map, normalMap, roughnessMap] = T;
      const mat = new THREE.MeshStandardMaterial({ map, normalMap, roughnessMap, roughness: 1, metalness: 0, vertexColors: true, side: THREE.DoubleSide, normalScale: new THREE.Vector2(.87, -.87) });
      return this.datos[n] = { n, J, b, mat, geos: {} };
    }).catch(e => { delete this.pide[n]; console.warn('Guante 3D', e.message); return null; });
  },

  // dónde va el diseño en la mano izquierda del pelotero (el zurdo es el mismo pelotero visto en espejo)
  ejes() { const m = Pel.info.mL; return new THREE.Matrix4().makeBasis(V(...m[1]), V(...m[2]), V(...m[3])); },
  punto(n, p) { const a = this.AJ[n]; return V(p[0] * a.s + a.x, p[1] * a.s + a.y, p[2] * a.s + a.z); },

  // la malla de cerca o de lejos, ya puesta en la mano; zurdo: las mismas piezas con las letras al derecho en el espejo
  geo(d, nivel, zurdo) {
    const k = nivel + (zurdo ? 'z' : ''); if (d.geos[k]) return d.geos[k];
    const { J, b, n } = d, m = J[nivel], c = m.nv, a = this.AJ[n], R = this.ejes(), mano = V(...Pel.J[Pel.BI.manoL]), v = new THREE.Vector3();
    const base = d.geos[nivel] || d.geos[nivel + 'z'], uv = new THREE.BufferAttribute(new Uint16Array(b, zurdo ? m.ud : m.u, c * 2), 2, true), g = new THREE.BufferGeometry();
    if (base) { for (const [q, at] of Object.entries(base.attributes)) g.setAttribute(q, at); g.morphAttributes = base.morphAttributes; g.setIndex(base.index); g.setAttribute('uv', uv); }
    else {
      const p = new Int16Array(b, m.p, c * 3), nn = new Int8Array(b, m.n, c * 4), col = new Uint8Array(b, m.c, c * 4), mp = new Int16Array(b, m.mp, c * 3), mn = new Int8Array(b, m.mn, c * 4);
      const P = new Float32Array(c * 3), N = new Float32Array(c * 3), C = new Uint8Array(c * 3), MP = new Float32Array(c * 3), MN = new Float32Array(c * 3);
      for (let i = 0; i < c; i++) {
        const q = i * 3;
        v.set(p[q] / 32767 * J.e * a.s + a.x, p[q + 1] / 32767 * J.e * a.s + a.y, p[q + 2] / 32767 * J.e * a.s + a.z).applyMatrix4(R).add(mano); v.toArray(P, q);
        v.set(nn[i * 4] / 127, nn[i * 4 + 1] / 127, nn[i * 4 + 2] / 127).applyMatrix4(R).toArray(N, q);
        v.set(mp[q], mp[q + 1], mp[q + 2]).multiplyScalar(J.em / 32767 * a.s).applyMatrix4(R).toArray(MP, q);
        v.set(mn[i * 4], mn[i * 4 + 1], mn[i * 4 + 2]).multiplyScalar(2 / 127).applyMatrix4(R).toArray(MN, q);
        C[q] = col[i * 4]; C[q + 1] = col[i * 4 + 1]; C[q + 2] = col[i * 4 + 2];
      }
      const F = (x, s, norm) => new THREE.BufferAttribute(x, s, norm), I = new Uint8Array(c * 4), W = new Uint8Array(c * 4);
      for (let i = 0; i < c; i++) { I[i * 4] = Pel.BI.manoL; W[i * 4] = 255; }
      g.setAttribute('position', F(P, 3)); g.setAttribute('normal', F(N, 3)); g.setAttribute('color', F(C, 3, true)); g.setAttribute('uv', uv);
      g.setAttribute('skinIndex', F(I, 4)); g.setAttribute('skinWeight', F(W, 4, true));
      g.morphAttributes = { position: [F(MP, 3)], normal: [F(MN, 3)] };
      g.setIndex(F(new Uint16Array(b, m.i, m.nt * 3), 1));
    }
    g.morphTargetsRelative = true; g.computeBoundingSphere(); return d.geos[k] = g;
  },

  /* ---------- Quién lo lleva ---------- */
  viste(P, pieza, n) {
    const m = P.piezas[pieza], q = P.gm = { m, n, g0: m.geometry, m0: m.material, d: this.datos[n] || null, usa: false, k: 0, tiene: 0, golpe: 0 };
    if (!q.d) this.carga(n).then(d => { q.d = d; if (d && !P.fuera) this.pon(P); });
    const mano0 = P.mano, tick0 = P.tick, quitar0 = P.quitar;
    // la bola que tiene en la mano del guante va metida en la bolsa
    P.mano = (S, out = V()) => { if (S !== 'L' || !q.usa || !m.visible) return mano0(S, out); const h = P.huesoDe('manoL'); h.updateWorldMatrix(true, false); return out.copy(q.bolsa).applyMatrix4(h.matrixWorld); };
    P.tick = dt => { tick0(dt); this.tick(P, dt); };
    P.quitar = () => { this.vivos.delete(P); quitar0(); };
    this.vivos.add(P); this.pon(P); return P;
  },
  pon(P) { // el diseño de Juan, o la pieza de antes si es un guante de premio (ese lo pinta el material del pelotero)
    const q = P.gm, u = P.mat.userData.u, premio = u.uRg?.value || u.uTp?.value.y, usa = !!q.d && !premio, m = q.m;
    if (!usa) { if (q.usa) { m.geometry = q.g0; m.material = q.m0; m.updateMorphTargets(); q.usa = false; P.bolsa = null; } return; }
    const nivel = Mo.nivel < 3 && (q.n === 'mascota' || P.o.tipo === 'heroe' || P.o.fino) ? 'cerca' : 'lejos', zurdo = P.g.scale.x < 0, g = this.geo(q.d, nivel, zurdo);
    if (m.geometry === g) return;
    // la pieza se queda con la esfera que traía, que cubre todo el cuerpo: con una ajustada a la mano en reposo dejaba de dibujarse al doblar el brazo
    m.geometry = g; m.material = q.d.mat; m.updateMorphTargets(); m.morphTargetInfluences[0] = q.k; q.usa = true;
    const b = this.punto(q.n, q.d.J.bolsa); P.bolsa = [b.x, b.y, b.z]; q.bolsa = b.applyMatrix4(this.ejes());
  },
  tick(P, dt) {
    const q = P.gm; this.pon(P); if (!q.usa) return;
    const bola = Fx.bola; q.golpe = Math.max(0, q.golpe - dt);
    if (bola?.visible && q.m.visible && P.g.visible) {
      const d = this.lejosDe(P, bola.position);
      if (d < .16) q.tiene = Math.max(q.tiene, .12); else if (d > .32 && q.golpe < .95) q.tiene = 0; // ya la soltó
    }
    const meta = q.tiene > 0 ? 1 : 0; q.tiene = Math.max(0, q.tiene - dt);
    q.k = meta > q.k ? Math.min(meta, q.k + dt / .11) : Math.max(meta, q.k - dt / .24);
    q.m.morphTargetInfluences[0] = q.k;
  },
  lejosDe(P, p) { // de la bolsa a un punto, en metros
    const a = P.g.position; if (Math.abs(p.x - a.x) > 4 || Math.abs(p.z - a.z) > 4) return 9;
    const h = P.huesoDe('manoL'); h.updateWorldMatrix(true, false); return this.v.copy(P.gm.bolsa).applyMatrix4(h.matrixWorld).distanceTo(p);
  },
  atrapa() { // sonó la mascota: se cierra el guante que está donde la bola
    let quien = null, menos = 1.7;
    for (const P of this.vivos) { const q = P.gm; if (!q.usa || !q.m.visible || !P.g.visible || !P.g.parent) continue; const d = this.lejosDe(P, Fx.bola.position); if (d < menos) { menos = d; quien = P; } }
    if (quien) { quien.gm.tiene = 1.1; quien.gm.golpe = 1.1; }
  },

  engancha() {
    this.v = new THREE.Vector3();
    const crear0 = Pel.crear; Pel.crear = o => { const P = crear0(o); if (P.piezas.guante) this.viste(P, 'guante', 'guante'); else if (P.piezas.mascotin) this.viste(P, 'mascotin', 'mascota'); return P; };
    // el guante de jugar baja con los peloteros; la mascota, la primera vez que haya un receptor
    const cargar0 = Pel.cargar; Pel.cargar = async (...x) => { const g = this.carga('guante'); await cargar0(...x); await g; };
    const suena0 = Son.mascota; Son.mascota = (...x) => { suena0.apply(Son, x); this.atrapa(); };
    const pega0 = Fildeo.pega; Fildeo.pega = () => { const l = Fildeo.lleva; if (l && l[1] === 'L' && l[0].gm) l[0].gm.tiene = Math.max(l[0].gm.tiene, .1); pega0(); };
  },
};
Guantes.engancha();
