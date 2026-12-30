// Spikes hechos en 3D (suela, lengua, cordones y clavos). El 8 es el de todo el mundo, con el color de su equipo, y el 0 son los negros lisos de antes.
// Del 1 al 7 son los premios de la temporada 1 del ranked: uno para cada uno de los siete primeros, y no se vuelven a dar.
const Zap = {
  L: { 1: ['Rayo', 'Bajitos y rápidos'], 2: ['Malecón', 'Suela de espuma con olas'], 3: ['Quisqueya', 'La bandera hecha piel'], 4: ['Costura', 'Pelota y guante'], 5: ['Galaxia', 'Sin cordones, con zíper'], 6: ['Candela', 'De bota, con correa'], 7: ['Oro', 'Cadena y suela dorada'], 8: ['De mi equipo', 'Con el color de tu equipo'], 9: ['Viral', 'Con luces, para creadores verificados'], 0: ['Negros', 'Lisos, los de siempre'] },
  LUZ: [.0084, .5004, .8657], P: [5, 7, 6, 3, 1, 2, 4], TP: 1, // lo que se gana cada puesto, del primero al séptimo, y en cuál temporada
  due: {}, fe: 0, todos: 0, listo: false, // de quién es cada uno (sale de datos/premios.json, que solo lo escribe la página cuando cierra la temporada) y hasta cuál temporada se entregó
  premio: n => n >= 1 && n <= 7, puesto: n => Zap.P.indexOf(n) + 1, nombre: n => (Zap.L[n] || Zap.L[8])[0],
  llave() { const r = lin().rk; if (!r?.s) return '-'; if (this.ll?.s !== r.s) { let k = r.k; try { if (typeof Red !== 'undefined' && Red.firmante) k = Red.firmante(r.s).k; } catch {} this.ll = { s: r.s, k }; } return this.ll.k; }, // la del ranked: es la que dice si el premio es tuyo
  mio: n => n === 9 ? !!Cr.yo() : !Zap.premio(n) || !!Zap.todos || !!Zap.due[n] && Zap.due[n].k === Zap.llave(),
  num: y => (y?.zap === undefined || y.zap === null ? 8 : clamp(Math.floor(Number(y.zap) || 0), 0, 9)),
  de(y) { if (y?.zx) return y.zx; const n = this.num(y); return (n === 9 ? Cr.de(y) : this.mio(n)) ? n : 8; }, // zx: ya se comprobó que son suyos
  copia: y => (y?.zap === undefined || y.zap === null ? {} : { zap: Zap.num(y) }), // lo que se guarda
  foto: n => `--x:${(n ? n - 1 : 8) / 8 * 100}%`,

  /* ---------- De quién son: la lista de ganadores ---------- */
  mete(d) { if (!d || !Array.isArray(d.L)) return false; const q = {}; for (const x of d.L) { const z = x?.z | 0; if (this.premio(z) && /^[0-9a-f]{64}$/.test(x.k || '')) q[z] = { k: x.k, T: ent_(x.T, 1, 999), p: ent_(x.p, 1, 7), n: decente(String(x.n || '').replace(/[<>&"`]/g, '').trim().slice(0, 18) || 'El Prospecto') }; } this.due = q; this.fe = d.T | 0; return true; },
  async trae() { // al abrir el juego y al entrar al ranked
    if (!Object.keys(this.due).length) this.mete(lee('batazo-premios')); if (this.tt && performance.now() - this.tt < 6e4) return; this.tt = performance.now(); const F = async u => { const r = await fetch(u, { cache: 'no-store' }); if (!r.ok) throw Error(r.status); return r.json(); }, t = Math.floor(Date.now() / 3e5); let d = null;
    try { d = await F('datos/premios.json' + (window.SITIO ? '?t=' + t : '')); } catch {} if (window.SITIO && Rk.temp() > this.TP && !(d?.T >= this.TP)) try { const q = await F('https://raw.githubusercontent.com/djpava25/top-vocal-chain/main/docs/batazo/datos/premios.json?t=' + t); if (q?.T > (d?.T | 0)) d = q; } catch {} // si la página todavía no se ha puesto al día
    if (d && this.mete(d)) pon('batazo-premios', d);
  },
  gane() { const k = this.llave(), v = lin().zg || []; return this.P.find(z => this.due[z]?.k === k && !v.includes(z)) || 0; }, // el premio que todavía no te han entregado
  editor(b) { // en Pelotero: los tuyos arriba, y los premios con su puesto y su candado
    const v = this.de(b), c = (n, x = '') => { const m = this.mio(n), p = this.puesto(n); return `<button class="zap${m ? '' : ' no'}" ${m ? `data-c="zap" data-i="${n}" aria-pressed="${v === n}"` : `data-z="${n}"`} aria-label="Spikes ${this.nombre(n)}${m ? '' : `, premio del puesto ${p}`}" style="${this.foto(n)}">${p ? `<b>#${p}</b>` : ''}${x || this.nombre(n)}</button>`; };
    return `<div class="campo alto"><span>Tus spikes: <b id="zn">${this.nombre(v)}</b></span><div class="zaps">${c(8, 'De equipo')}${c(0)}</div></div><div class="campo alto"><span>${Rk.temp() > this.TP ? `Los premios de la temporada ${this.TP}` : 'Premios para los 7 primeros del ranked'}</span><div class="zaps">${this.P.map(n => c(n)).join('')}</div><p class="nota" id="zi">${this.premio(v) ? this.dice(v) : 'Uno para cada puesto. Tócalos para verlos puestos.'}</p></div>`;
  },
  dice(n) { const p = this.puesto(n), d = this.due[n], N = `<b>${this.nombre(n)}</b>`; return !p ? '' : this.todos ? `${N}: el premio del #${p} de la temporada ${this.TP}. En tu copia los tienes todos para enseñarlos.` : d ? d.k === this.llave() ? `${N}: tuyos para siempre, por quedar #${d.p} de la temporada ${d.T}.` : `${N}: de ${esc(d.n)}, que quedó #${d.p} de la temporada ${d.T}. No se vuelven a dar.` : Rk.temp() > this.TP ? `${N}: para el #${p} de la temporada ${this.TP}. Se están entregando.` : `${N}: solo para el que quede #${p} en la temporada ${this.TP} del ranked, que ${Rk.cierre()}.`; },

  /* ---------- En línea: el que trae un premio lo firma con su llave, y el otro teléfono lo comprueba en la lista ---------- */
  texto: (sec, z) => `batazo/zap/${sec}/${z}`,
  async ensena(D) { const M = D.mesa, z = this.num(miPerfil()), s = lin().rk?.s; if (!D.real || !D.S || !M?.sec || !this.premio(z) || this.due[z]?.k !== this.llave() || !s) return; try { const f = await Red.firma(s, this.texto(M.sec, z)); if (D.mesa === M) D.S?.manda('zap', { z, f }); } catch (e) { console.warn('zap', e); } },
  async mira(D, d) { const M = D.mesa, z = d?.z | 0; if (!M?.otro || !this.premio(z) || !/^[0-9a-f]{128}$/.test(d.f || '')) return; if (!this.due[z]) await this.trae(); if (!this.due[z] || !await Red.cuadra(this.due[z].k, this.texto(M.sec, z), d.f) || D.mesa !== M || !M.otro) return; M.otro.yo.zx = z; const q = D.P?.[1 - D.soy]?.yo; if (q) q.zx = z; if (!D.on) verMesa(); },
};
{
  const lee_ = k => { try { return JSON.parse(localStorage.getItem(k)); } catch { return null; } }, d = 'datos/', K = {}, HD = {}, uso = [], F = new THREE.Vector3(.036, 0, .140).normalize(), S = new THREE.Vector3(F.z, 0, -F.x), U0 = -.0635768, W0 = .127, LOGO = 1976 / 2048; // F: para dónde mira el pie; S: hacia afuera
  let P = null, T = null;
  const lee = async u => { const q = await Carga.json(u), t = atob(q.datos), b = new Uint8Array(t.length); for (let i = 0; i < b.length; i++) b[i] = t.charCodeAt(i); return { m: q.m, b: await abre(b.buffer) }; };
  Zap.cargar = async () => { Zap.mete(lee_('batazo-premios')); try { const [p, c, e] = await Promise.all([lee(d + 'spikes.json'), Carga.tex(d + 'spikes_c.webp', { srgb: true, an: 8 }), Carga.tex(d + 'spikes_d.webp', { an: 8 })]); P = p; T = { c, d: e }; Zap.listo = true; } catch (e) { console.warn('spikes', e); } }; // si no llegan, se juega con los negros
  // en grande, solo los que se ven de cerca; en un teléfono justo de memoria, a la mitad
  const chico = t => { if (!(Mo.nivel > 1 && matchMedia('(pointer:coarse)').matches)) return t; const c = document.createElement('canvas'), i = t.image; c.width = i.width / 2; c.height = i.height / 2; c.getContext('2d').drawImage(i, 0, 0, c.width, c.height); const n = new THREE.CanvasTexture(c); n.colorSpace = t.colorSpace; n.anisotropy = t.anisotropy; t.dispose(); return n; };
  Zap.alta = n => HD[n] ||= Promise.all([lee(`${d}spike${n}.json`), Carga.tex(`${d}spike${n}c.webp`, { srgb: true, an: 8 }), Carga.tex(`${d}spike${n}d.webp`, { an: 8 })]).then(([g, c, e]) => HD[n].ok = { ...g, c: chico(c), d: chico(e) }).catch(e => { delete HD[n]; throw e; });
  Zap.usa = n => { const i = uso.indexOf(n); if (i >= 0) uso.splice(i, 1); uso.push(n); while (uso.length > 3) { const q = HD[uso.shift()]?.ok; q?.c.dispose(); q?.d.dispose(); } }; // la memoria de video, solo para los últimos tres
  Zap.lejos = n => ({ c: T.c, d: T.d, r: [(n - 1) % 2 / 2, 1 - (Math.floor((n - 1) / 2) + 1) / 4, 1 / 2, 1 / 4] });
  // los dos pies, puestos donde van en el esqueleto; el derecho es el espejo del izquierdo, menos las letras
  const pies = (m, b, op) => {
    const nv = m.nv, p = new Int16Array(b, m.p, nv * 3), n = new Int8Array(b, m.n, nv * 3), uv = new Uint16Array(b, m.uv, nv * 2), z = new Uint8Array(b, m.z, nv * 2), w = new Uint8Array(b, m.w, nv * 2), todo = new Uint16Array(b, m.i, m.nt * 3), k = m.e / 32767 / 1000, O = { p: new Float32Array(nv * 6), n: new Int8Array(nv * 6), u: new Float32Array(nv * 4), j: new Uint8Array(nv * 8), w: new Uint8Array(nv * 8), z: new Uint8Array(nv * 4), i: null };
    // con medias altas se ve el lazo amarrado y sobra el tobillo; con el pantalón largo, al revés
    const ix = []; for (let i = 0; i < m.nt * 3; i += 3) if (op.medias ? z[todo[i] * 2] !== 33 : i < (m.nt - m.lz) * 3) ix.push(todo[i], todo[i + 1], todo[i + 2]); const nt = ix.length / 3; O.i = new Uint16Array(nt * 6);
    for (let l = 0; l < 2; l++) {
      const s = l ? -1 : 1, H = ['pie', 'punta', 'pierna'].map(h => Pel.BI[h + (l ? 'R' : 'L')]), espejo = !!l !== !!op.zurdo;
      for (let i = 0; i < nv; i++) {
        const o = l * nv + i, a = U0 + p[i * 3] * k, e = W0 + p[i * 3 + 1] * k; O.p[o * 3] = (F.x * a + S.x * e) * s; O.p[o * 3 + 1] = p[i * 3 + 2] * k; O.p[o * 3 + 2] = F.z * a + S.z * e;
        const x = n[i * 3], y = n[i * 3 + 1]; O.n[o * 3] = Math.round((F.x * x + S.x * y) * s); O.n[o * 3 + 1] = n[i * 3 + 2]; O.n[o * 3 + 2] = Math.round(F.z * x + S.z * y);
        const lo = z[i * 2] === 34; O.u[o * 2] = lo && espejo ? 2 * LOGO - uv[i * 2] / 32768 : uv[i * 2] / 32768; O.u[o * 2 + 1] = uv[i * 2 + 1] / 32768; O.z[o * 2] = lo ? 32 : z[i * 2]; O.z[o * 2 + 1] = z[i * 2 + 1];
        const wp = w[i * 2], wt = w[i * 2 + 1]; O.j.set([H[0], H[1], H[2], 0], o * 4); O.w.set([Math.max(0, 255 - wp - wt), wp, wt, 0], o * 4);
      }
      for (let i = 0; i < nt * 3; i += 3) { const o = l * nt * 3 + i, q = l * nv; O.i[o] = ix[i] + q; O.i[o + 1] = ix[i + (l ? 2 : 1)] + q; O.i[o + 2] = ix[i + (l ? 1 : 2)] + q; }
    }
    return O;
  };
  // el cuerpo de siempre sin sus zapatos, y con estos cosidos: una sola malla, así no cuesta más pintarlo. Nombre: cuerpo#3mzh (diseño, m con medias altas, z zurdo, h de cerca)
  Zap.une = nom => {
    const [base, r] = nom.split('#'), n = +r[0], h = r.includes('h') && HD[n]?.ok, G = Pel.geo(base), Z = G.attributes.aZ.array, I = G.index.array, q = [], v0 = G.attributes.position.count; const O = K[r] ||= h ? pies(h.m, h.b, { medias: r.includes('m'), zurdo: r.includes('z') }) : pies(P.m[(n === 9 ? 8 : n) - 1], P.b, { medias: r.includes('m'), zurdo: r.includes('z') });
    const za = i => Z[i * 2] === 4 || Z[i * 2] === 5; for (let i = 0; i < I.length; i += 3) if (!(za(I[i]) && za(I[i + 1]) && za(I[i + 2]))) q.push(I[i], I[i + 1], I[i + 2]);
    const g = new THREE.BufferGeometry(), une = (a, b, T_) => { const x = new T_(a.length + b.length); x.set(a); x.set(b, a.length); return x; }, A = G.attributes, ix = new Uint16Array(q.length + O.i.length); ix.set(q); for (let i = 0; i < O.i.length; i++) ix[q.length + i] = O.i[i] + v0;
    g.setAttribute('position', new THREE.BufferAttribute(une(A.position.array, O.p, Float32Array), 3)); g.setAttribute('normal', new THREE.BufferAttribute(une(A.normal.array, O.n, Int8Array), 3, true)); g.setAttribute('uv', new THREE.BufferAttribute(une(A.uv.array, O.u, Float32Array), 2)); g.setAttribute('skinIndex', new THREE.BufferAttribute(une(A.skinIndex.array, O.j, Uint8Array), 4)); g.setAttribute('skinWeight', new THREE.BufferAttribute(une(A.skinWeight.array, O.w, Uint8Array), 4, true)); g.setAttribute('aZ', new THREE.BufferAttribute(une(A.aZ.array, O.z, Uint8Array), 2)); g.setIndex(new THREE.BufferAttribute(ix, 1)); g.boundingSphere = G.boundingSphere.clone(); return g;
  };
  // los que no son personas llevan los de su equipo o los negros; los premios, nunca
  Zap.azar = o => { if (o.tipo === 'amp' || !o.num && !o.apellido && !o.pecho) return 0; let h = 7; for (const c of `${o.apellido}|${o.num}|${o.cara}|${o.pecho}`) h = (h * 31 + c.charCodeAt(0)) >>> 0; return (h ^ h >>> 13) % 100 < 80 ? 8 : 0; };
  // el azul del dibujo se cambia por el color del equipo
  const kk = new THREE.Color('#1f4fd0'), luz = q => q.r * .3 + q.g * .59 + q.b * .11, mk = Math.hypot(kk.r, kk.g, kk.b); Zap.tinte = (n, o) => { if (n !== 8) return null; const c = o.ribete === '#fff' || o.ribete === '#111' ? o.gorra : o.ribete; return c ? { k: new THREE.Vector4(kk.r / mk, kk.g / mk, kk.b / mk, luz(kk)), t: new THREE.Color(c) } : null; };
  // En el menú: la cámara baja a los pies y se le ven por los cuatro lados
  Zap.ensaya = (y, e, n) => { // n: uno que no es tuyo, para verlo puesto
    if (modo !== 'menu' || !yo) return; const pre = n && Zap.de(y) !== n; if (yo.o.guante || pre) { yo.quitar(); yo = heroe(pre ? { ...y, zx: n } : y, e, true); Mo.S.add(yo.g); } ponMenu();
    const el = yo, t0 = reloj, s = lado(), r = $('#panel').getBoundingClientRect(), al = Mo.w / Mo.h < 1 && r.width > Mo.w * .85, an = al ? Mo.w : Math.max(200, Math.max(r.left, Mo.w - r.right)), h = al ? Math.max(120, r.top) : Mo.h, v0 = UI.vista; let fin = false, mio;
    const acaba = Zap.deja = () => { if (fin) return; fin = true; if (Zap.deja === acaba) Zap.deja = null; if (paso === mio) paso = null; if (modo !== 'menu') return; if (yo === el) pre ? hacerYo(y, e) : ponMenu(); if (UI.vista !== 'portada') camMenu(false); };
    yo.mira = null; yo.puno = [.35, 1]; yo.anim('parado', { ciclo: true, mezcla: 0 }); camMenu(false); if (al) Cam.vista = clamp(.5 - (r.top / 2 + 8) / Mo.h, 0, .36);
    const f = 20, pa = Mo.w < Mo.h, d = Math.max(1.25, Math.max(.72 / an, .42 / h) * (pa ? Mo.w : Mo.h) / (2 * Math.tan((pa ? f : f * 1.12) * Math.PI / 360))), c = V(.10, .36, 1).normalize(); Cam.va_(V(c.x * d, .085 + c.y * d, MENU.z + c.z * d), V(0, .085, MENU.z), f, 5); Est.foco(V(0, 0, MENU.z), 2.4);
    mio = paso = () => { const t = reloj - t0; if (yo !== el || modo !== 'menu' || UI.vista !== v0 || v0 === 'casa' && !$('[data-c=zap]') || t > 13) return acaba(); yo.g.rotation.y = s * (-1.05 + t * .62); };
  };
}
