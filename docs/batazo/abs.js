// El ABS. El árbitro es humano: en las que pasan pegadas a la raya a veces se equivoca, para un lado y para el otro. El bateador, el pitcher o el receptor se tocan el casco o la gorra, sale la repetición y se ve si era strike o bola.
// Cada equipo tiene dos revisiones: el que tiene razón no la gasta. Al que se queda sin ninguna le dan una en cada extrainning.
const Abs = {
  R: .04, CERCA: .088, SEG: 2.6, v: null, luz: null, // R: lo que mide la bola por dentro; con que un pedacito toque la zona, es strike. CERCA: hasta aquí de la raya se puede pedir. SEG: lo que dura el botón

  /* ---------- La zona de verdad, el ojo del árbitro y los pitchers que buscan la raya ---------- */
  mide(x, y) { const a = Math.abs(x) - ZONA.w, b = Math.max(ZONA.a - y, y - ZONA.b), f = Math.hypot(Math.max(0, a), Math.max(0, b)); return this.R - (f || Math.max(a, b)); }, // cuánto se metió la bola en la zona; en negativo, por cuánto se fue
  OJO: [.056, .052, .049, .046, .044, .042, .039], // mientras más arriba la liga, mejor es el árbitro
  canta(x, y, loma) { const d = this.mide(x, y), a = Math.abs(d); if (!Ajustes.nabs && !Du.on && a < .055 && d >= 0 === !!loma) return loma ? 'bola' : 'cantado'; /* la primera siempre te la canta mal a ti: así se aprende para qué sirve */ const s = Du.on ? .042 : this.OJO[cat()] * (d >= 0 !== !!loma ? 1 : loma ? 1.6 : 1.15), mal = Math.random() < (1 - smooth((a - .045) / .048)) / (1 + Math.exp(a / s)); return d >= 0 !== mal ? 'cantado' : 'bola'; }, // justo en la raya es una moneda al aire; a dos dedos falla una de cada cuatro, y a cuatro dedos ya no falla. Se equivoca un poco más en contra tuya, que son las que tú puedes pedir. loma: el que lanza eres tú
  RAYA: [.16, .27, .30, .32, .34], // de cada cien lanzamientos, los que el pitcher tira a la raya, según la dificultad
  raya([b, s]) { // apenas adentro o apenas afuera
    const d = rnd(-.058, .034) + (b > 2 ? .022 : 0) - (s > 1 ? .008 : 0), u = Math.random(), k = this.R - d;
    return u < .66 ? { x: (Math.random() < .5 ? -1 : 1) * (ZONA.w + k), y: rnd(ZONA.a + .08, ZONA.b - .10) } : { x: rnd(-.22, .22), y: u < .87 ? ZONA.a - k : ZONA.b + k };
  },
  busca(k) { return k && Math.random() < this.RAYA[Dif.i()] ? this.raya(k) : null; },

  /* ---------- Las que le quedan a cada equipo ---------- */
  de(m) { const A = m.abs ||= { y: 2, r: 2, e: 0 }; if (m.ent > (m.inn || 9) && A.e !== m.ent) { A.e = m.ent; A.y ||= 1; A.r ||= 1; } return A; },
  par: m => { const A = Abs.de(m); return m.casa ? [A.r, A.y] : [A.y, A.r]; }, // en el orden del marcador
  rayitas: n => `<em class="rv" aria-label="${n === 1 ? 'Queda 1 revisión' : `Quedan ${n} revisiones`}"><i${n > 0 ? ' class="on"' : ''}></i><i${n > 1 ? ' class="on"' : ''}></i></em>`,
  marca(L) { $('#marca .eqs')?.classList.add('cr'); $$('#marca .eqs div').forEach((e, i) => { if (L[i] !== undefined) e.insertAdjacentHTML('beforeend', this.rayitas(L[i])); }); },

  /* ---------- ¿Vale la pena pedirla? ---------- */
  nor: () => Math.sqrt(-2 * Math.log(1 - Math.random())) * Math.cos(6.283 * Math.random()),
  // Lo que tu pelotero alcanzó a ver, o lo que te dice el receptor: 2, clarito; 1, le pareció; 0, no sabe; -1, estuvo bien cantada. Mientras más ojo tengas, menos se equivoca
  pista(d, res, bateo) { const i = Dif.i(); if (!Du.on && i > 3) return null; const s = (bateo ? lerp(.040, .013, (Du.on ? DAT : G.yo.at).ojo / 99) : .022) * [.8, 1, 1.15, 1.4][i], e = (res === 'cantado' ? -d : d) + this.nor() * s; return e > .034 ? 2 : e > .011 ? 1 : e > -.012 ? 0 : -1; },
  dice: (p, bateo) => p === null ? 'Tú decides' : (bateo ? ['Te pareció strike', 'Pasó por la raya', 'Te pareció bola', 'La viste clarita: fue bola'] : ['El receptor la vio bola', 'El receptor no está seguro', 'El receptor la vio strike', 'El receptor te hace señas: fue strike'])[p + 1],
  // El otro equipo también las pide, y no siempre con razón. fin: con esa se acababa el turno
  rivalPide(d, res, fin, quedan, s = [.068, .064, .060, .057, .054, .052, .048][Du.on ? 5 : cat()]) { const e = (res === 'cantado' ? -d : d) + this.nor() * s; return quedan > 0 && e > .026 + (quedan < 2 ? .012 : 0) - (fin ? .014 : 0) && Math.random() < .9; },

  /* ---------- El botón ---------- */
  CASCO: '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3.200 15.600C3 8.700 7.300 4.200 12.600 4.200c4.700 0 7.800 3.400 7.800 8.100v1h-5.500v2.200c0 1.500-1 2.400-2.500 2.400H5.500a2.300 2.300 0 0 1-2.300-2.300z"/><path d="M20 13.300h2.600"/><circle cx="9.300" cy="13.200" r="1.500"/></svg>',
  GORRA: '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M2.600 15.800C2.200 10 5.400 5.800 9.900 5.800c4.100 0 6.900 2.800 7.300 7.100M2.600 15.800c0 .9.700 1.400 1.600 1.200 3-.8 6.200-1.200 9.300-1.200M9.900 5.800V4.500M9.900 5.800C8 7.700 7.200 10.600 7.300 14"/><path d="M17.200 12.900c-2.200-.1-3.700 1.200-3.700 2.900 3.300-.3 6.300.2 9.200 1.500-.4-2.700-2.600-4.300-5.500-4.400z"/></svg>',
  get puede() { return !!this.v; },
  pideYa(dedo) { const v = this.v; if (v && !v.ya && (!dedo || reloj - v.t0 > .28)) { // si el dedo ya venía bajando cuando salió el botón, no cuenta
    v.ya = 1; this.suena('pide'); Control.vibra(.4, .5, 110); try { navigator.vibrate?.(24); } catch {} v.fin(true); } },
  ventana(ses, op) { // sale un ratico. Devuelve si la pidió
    return new Promise(r => {
      const e = $('#abs'), L = $('#lanza'), t0 = reloj; document.documentElement.classList.toggle('pc', Tecla.pc); e.className = (op.pista > 0 ? 'cree' : '') + (op.bateo ? '' : ' loma'); e.innerHTML = `<span class="ar"><svg class="cu" viewBox="0 0 48 48" aria-hidden="true"><circle cx="24" cy="24" r="21"/><circle class="va" cx="24" cy="24" r="21" pathLength="100"/></svg>${op.bateo ? this.CASCO : this.GORRA}</span><span class="tx"><b>Pedir revisión</b><small>${this.dice(op.pista, op.bateo)}</small></span><kbd class="kt">C</kbd>${Control.k(6)}`; e.hidden = false; this.suena('sale');
      const fin = si => { if (this.v !== v) return; this.v = null; e.hidden = true; if (!op.bateo) L.onpointerdown = null; r(si); }, v = this.v = { ses, t0, seg: op.seg || this.SEG, va: e.querySelector('.va'), fin, bateo: op.bateo };
      if (!op.bateo) L.onpointerdown = ev => { if (reloj - t0 > .7 && !ev.target.closest?.('#abs')) fin(false); }; // lanzando, si tocas en otro lado es que quieres seguir
    });
  },
  tick() {
    const v = this.v, l = this.luz; if (v) { const u = (reloj - v.t0) / v.seg; if (v.ses !== sesion || u >= 1) v.fin(false); else v.va.style.strokeDashoffset = (u * 100).toFixed(1); }
    if (l && l.ses !== sesion) this.apaga(); // se salió del partido en plena revisión
  },

  /* ---------- El lanzamiento que nadie tocó: se canta, y el que salió mal parado la puede pedir ---------- */
  // Devuelve null si no hay nada que hablar. Si no: res, lo que quedó de verdad; rev, si se revisó; cambio, si se cambió. op.pone(b, s) pinta la cuenta y op.vuelve() deja todo listo para seguir
  async canto(m, ses, r, bol, str, op) {
    const d = this.mide(r.x, r.y), A = this.de(m), st = r.res === 'cantado', mia = st === op.bateo, q = mia ? 'y' : 'r', fin = st ? str > 1 : bol > 2; if (Math.abs(d) > this.CERCA || !A[q] || !mia && !this.rivalPide(d, r.res, fin, A[q]) || mia && !Ajustes.nabs && d >= 0 === st) return null;
    this.anuncia(st, fin, bol, str, { ...op, p: r }); let si = true;
    if (!mia) await espera(rnd(700, 1100)); else if (!Ajustes.nabs) { await espera(500); if (ses !== sesion) return null; si = await this.explica(op.bateo); } else si = await this.ventana(ses, { bateo: op.bateo, pista: this.pista(d, r.res, op.bateo), seg: fin ? this.SEG + .5 : this.SEG });
    if (ses !== sesion) return null; if (!si) return { res: r.res }; const antes = this.par(m), ok = d >= 0 !== st, quien = st ? 'bat' : mia || Math.random() < .35 ? 'pit' : 'rec', me = colorG(), ri = equipo(m.riv); if (!ok) A[q]--; if (mia) { A.n = (A.n | 0) + 1; if (ok) A.g = (A.g | 0) + 1; }
    await this.revisa(ses, { x: r.x, y: r.y, d, st, ok, fin, bol, str, quien, eq: mia ? me : ri, E: m.casa ? [ri, me] : [me, ri], antes, L: this.par(m), i: (mia ? m.casa : !m.casa) ? 1 : 0, gana: ok === mia, local: ok === (mia ? m.casa : !m.casa) }); if (ses !== sesion) return null; op.vuelve();
    return { res: d >= 0 ? 'cantado' : 'bola', rev: true, cambio: ok };
  },
  brazo(ses) { // lanzando tú, al árbitro se le ve cantar el strike: se para y saca el puño
    const q = () => amp?.g.visible && amp.act === 'ampaya'; if (!q()) return; luego(110, ses, () => { if (!q()) return; amp.anim('sacado', { mezcla: .2 }); amp.vel = 1.1; luego(1250, ses, () => { if (amp?.act === 'sacado') amp.anim('ampaya', { ciclo: true, mezcla: .35 }); }); });
  },
  anuncia(st, fin, bol, str, op) { UI.canto(st ? fin ? 'Strike tres' : 'Strike' : fin ? 'Bola cuatro' : 'Bola', st ? 'Sin tirarle' : ''); if (fin) Son.habla(Son.toma(st ? 'strike' : 'bola', st ? [0, 7][rnd(2) | 0] : [0, 3][rnd(2) | 0]) || (st ? 'strike' : 'bola')); else Cab.lance(st ? 'cantado' : 'bola', bol + !st, str + st, str, op.p); if (!fin) op.pone(bol + !st, str + st); },
  explica(bateo) { // la primera vez, sin apuro
    Ajustes.nabs = 1; pon('batazo-ajustes', Ajustes); return UI.charla(cat() ? 'El mánager' : 'El coach', bateo ? 'Esa pasó por la raya, y el árbitro también se equivoca. Si crees que era bola, tócate el casco.' : 'Esa pasó por la raya, y el árbitro también se equivoca. Si crees que era strike, tócate la gorra.', `Sale la repetición y se ve si la bola tocó la zona. Cada equipo tiene <b>dos revisiones</b>: si tienes razón, no la gastas. Las que quedan son las rayitas doradas del marcador.`, [[bateo ? 'Tocarme el casco' : 'Tocarme la gorra', true], ['Dejarlo así', false]]);
  },

  /* ---------- En línea: los dos teléfonos ven lo mismo ---------- */
  async linea(ses, R, z, mia) { // mia: soy el que batea. Cambia R si se cambió el canto
    if (R.res !== 'cantado' && R.res !== 'bola') return; const D0 = Du.D, d = this.mide(z.x, z.y), st = R.res === 'cantado', b = D0.alta ? 0 : 1, l = st ? b : 1 - b, yo_ = l === Du.soy, k = R.k, fin = st ? D0.str > 1 : D0.bol > 2; if (Math.abs(d) > this.CERCA || !D0.rv[l]) return;
    UI.pitch(`${z.tipo} a ${z.mph} mph`); this.anuncia(st, fin, D0.bol, D0.str, { pone: (b, s) => marcaDuelo({ ...D0, bol: b, str: s }) }); let si;
    if (yo_) { si = await this.ventana(ses, { bateo: mia, pista: this.pista(d, R.res, mia) }); if (ses !== sesion) return; Du.S?.manda('pide', { k, si: si ? 1 : 0 }); }
    else { const ti = setTimeout(() => ses === sesion && UI.nota(`${Du.rival} puede pedir la revisión`), 700); si = !!(await Du.oir('pide', k)).si; clearTimeout(ti); if (ses !== sesion) return; UI.nota(''); }
    R.dicho = true; if (!si) return; const ok = d >= 0 !== st, B = clon(D0), E = Du.P.map(p => EQ[p.eq]), q = Du.orden[b][D0.ord[b]]; if (!ok) B.rv[l]--; R.res = d >= 0 ? 'cantado' : 'bola'; R.rev = true; R.cambio = ok; R.D = Re.pasa(clon(B), R, q.nombre);
    await this.revisa(ses, { x: z.x, y: z.y, d, st, ok, fin, bol: D0.bol, str: D0.str, quien: st ? 'bat' : 'pit', eq: E[l], E, antes: D0.rv, L: B.rv, i: l, gana: ok === yo_, local: ok === (l === 1), nombre: yo_ ? undefined : Du.rival }); if (ses !== sesion) return;
    reponer(D0.bases); $('#hud').className = mia ? '' : 'lanza'; $('#lanza').hidden = mia; marcaDuelo();
  },
};
{
  const G3 = {}, a = V(), b = V(), c = V(), alto = () => Mo.w / Mo.h < 1;

  /* ---------- El gesto: la mano va a la cabeza y le da dos toquecitos ---------- */
  // c: dónde toca; n: para dónde mira la palma; f: para dónde van los dedos; codo: para dónde se abre
  const GESTO = { casco: { c: [-.050, 1.942, .035], n: [.20, -.97, -.06], f: [.86, .16, .30], codo: [-1, -.30, .30] }, gorra: { c: [-.046, 1.915, .040], n: [.24, -.96, -.08], f: [.84, .18, .34], codo: [-1, -.36, .34] } }, X = { i: new THREE.Matrix4(), a: new THREE.Matrix4(), b: new THREE.Matrix4(), v: Array.from({ length: 18 }, () => V()), q: Array.from({ length: 11 }, () => new THREE.Quaternion()) };
  const brazo = (m, e, alza, P) => { // el brazo derecho lleva la mano hasta la cabeza por delante del cuerpo, esté como esté parado. e: 0, donde la tenía; 1, arriba
    const hu = m.hu, B = Pel.BI, J = Pel.J, mk = Pel.info.mR, v = X.v, q = X.q, iC = B.clavR, iS = B.brazoR, iE = B.antR, iT = B.antTR, iH = B.manoR, iK = B.cabeza; hu[iC].quaternion.premultiply(q[0].setFromAxisAngle(v[0].set(0, 0, 1), -.20 * e)); m.g.updateMatrixWorld(true); X.i.copy(m.g.matrixWorld).invert();
    const M = i => X.a.multiplyMatrices(X.i, hu[i].matrixWorld), Qk = q[1].setFromRotationMatrix(M(iK)), Pk = v[1].setFromMatrixPosition(X.a), N = v[4].set(...P.n).normalize().applyQuaternion(Qk), F = v[5].set(...P.f).applyQuaternion(Qk); F.addScaledVector(N, -F.dot(N)).normalize();
    const S = v[7].setFromMatrixPosition(M(iS)), E0 = v[0].setFromMatrixPosition(M(iE)).sub(S), H0 = v[6].setFromMatrixPosition(M(iH)), Qp = q[2].setFromRotationMatrix(M(iC)), H = v[2].set(...P.c).sub(v[3].set(...J[iK])).applyQuaternion(Qk).add(Pk).addScaledVector(F, -.112).addScaledVector(N, -.026 - alza).lerp(H0, 1 - e); H.z += .17 * Math.sin(Math.PI * e); H.x += .05 * Math.sin(Math.PI * e); if (m.o.alto && m.o.alto !== 1) H.sub(S).divideScalar(m.o.alto).add(S); // el brazo de ese cuerpo
    const d1 = v[8].set(...J[iE]).sub(v[9].set(...J[iS])), L1 = d1.length(), d2 = v[10].set(...J[iH]).sub(v[9].set(...J[iE])), L2 = d2.length(); d1.divideScalar(L1); d2.divideScalar(L2); const W = v[11].copy(H).sub(S), D = clamp(W.length(), .14, L1 + L2 - .002); W.normalize(); E0.addScaledVector(W, -E0.dot(W)).normalize(); const pp = v[12].set(...P.codo); pp.addScaledVector(W, -pp.dot(W)).normalize().lerp(E0, 1 - e); pp.addScaledVector(W, -pp.dot(W)).normalize();
    const cA = clamp((L1 * L1 + D * D - L2 * L2) / (2 * L1 * D), -1, 1), sA = Math.sqrt(1 - cA * cA), u1 = v[13].copy(W).multiplyScalar(cA).addScaledVector(pp, sA), u2 = v[14].copy(W).multiplyScalar(D).addScaledVector(u1, -L1).normalize();
    const Qb = q[3].copy(Qp).multiply(hu[iS].quaternion); Qb.premultiply(q[4].setFromUnitVectors(v[15].copy(d1).applyQuaternion(Qb), u1)); const Qa = q[5].copy(Qb).multiply(hu[iE].quaternion); Qa.premultiply(q[4].setFromUnitVectors(v[15].copy(d2).applyQuaternion(Qa), u2));
    hu[iS].quaternion.copy(q[6].copy(Qp).invert().multiply(Qb)); hu[iE].quaternion.copy(q[6].copy(Qb).invert().multiply(Qa));
    const fr = v[15].set(...mk[2]).normalize(), nr = v[16].set(...mk[3]); nr.addScaledVector(fr, -nr.dot(fr)).normalize(); const cr = v[17].crossVectors(fr, nr), cc = v[9].crossVectors(F, N), Qh = q[7].setFromRotationMatrix(X.a.makeBasis(F, N, cc).multiply(X.b.makeBasis(fr, nr, cr).transpose())), hl = q[8].copy(Qa).invert().multiply(Qh), w = smooth(e);
    const k = hl.x * d2.x + hl.y * d2.y + hl.z * d2.z, tw = q[9].set(d2.x * k, d2.y * k, d2.z * k, hl.w).normalize(), me = q[10].identity().slerp(tw, .5); hu[iT].quaternion.slerp(me, w); hu[iH].quaternion.slerp(me.invert().multiply(hl), w);
  };
  const T1 = .40, T2 = .66, FIN = 1.42; // los dos toques, y cuando baja la mano
  Abs.toca = (m, que) => { // lo cuelga del pelotero mientras dura
    Abs.suelta(); const P = GESTO[que], t0 = reloj, ap = m.aplica, pu = m.puno; let n = 0; m.puno = [pu[0], .16]; Abs.gesto = { m, ap, pu };
    m.aplica = () => { const t = reloj - t0, w = smooth(t / T1) * (1 - smooth((t - 1.02) / (FIN - 1.02))); ap(); if (w > .004) brazo(m, w, t < T1 ? .10 * (1 - smooth(t / T1)) : t < T2 ? .055 * Math.sin((t - T1) / (T2 - T1) * Math.PI) : .10 * smooth((t - 1.02) / .3), P); if (n < 1 && t >= T1 || n === 1 && t >= T2) { n++; Son.toca('bote', que === 'casco' ? .55 : .22, { vel: que === 'casco' ? 1.75 : 1.2 }); } };
  };
  Abs.suelta = () => { const g = Abs.gesto; if (g) { g.m.aplica = g.ap; g.m.puno = g.pu; Abs.gesto = null; } };

  /* ---------- Los sonidos de la revisión ---------- */
  Abs.suena = (que, x) => {
    const C = Son.ctx; if (!C || !Son.b) return; const t = C.currentTime + .005, tono = (f, d, o = {}) => { const s = C.createOscillator(), g = C.createGain(), i = t + (o.en || 0); s.type = o.tipo || 'sine'; s.frequency.setValueAtTime(f, i); if (o.a) s.frequency.exponentialRampToValueAtTime(o.a, i + d); g.gain.setValueAtTime(0, i); g.gain.linearRampToValueAtTime(o.v || .12, i + (o.sube || .008)); g.gain.exponentialRampToValueAtTime(.0005, i + d); s.connect(g).connect(Son.b.fx); s.start(i); s.stop(i + d + .02); };
    if (que === 'sale') { tono(1180, .10, { v: .05 }); tono(1570, .14, { v: .05, en: .07 }); }
    else if (que === 'pide') { tono(780, .16, { v: .12, tipo: 'triangle' }); tono(1170, .30, { v: .12, en: .09, tipo: 'triangle' }); }
    else if (que === 'baja') { tono(210, .9, { v: .22, a: 46, sube: .02 }); } // se apagan las luces
    else if (que === 'vuela') { // el aire que va subiendo mientras viene la bola
      const n = C.createBufferSource(), B = C.createBuffer(1, C.sampleRate * (x + .1) | 0, C.sampleRate), q = B.getChannelData(0), f = C.createBiquadFilter(), g = C.createGain(); for (let i = 0; i < q.length; i++) q[i] = Math.random() * 2 - 1; n.buffer = B; f.type = 'bandpass'; f.Q.value = 1.6; f.frequency.setValueAtTime(240, t); f.frequency.exponentialRampToValueAtTime(2600, t + x); g.gain.setValueAtTime(.0005, t); g.gain.exponentialRampToValueAtTime(.20, t + x * .93); g.gain.exponentialRampToValueAtTime(.0005, t + x + .05); n.connect(f).connect(g).connect(Son.b.fx); n.start(t); tono(92, x, { v: .12, a: 190, sube: x * .8 });
    }
    else if (que === 'llega') { tono(120, .42, { v: .40, a: 38, sube: .004 }); tono(1900, .08, { v: .05 }); }
    else if (que === 'late') { tono(68, .20, { v: .34, a: 44 }); tono(60, .20, { v: .24, a: 40, en: .17 }); }
    else if (que === 'si') { for (const [i, f] of [[0, 784], [.09, 988], [.18, 1319]]) { tono(f, .55, { v: .13, en: i, tipo: 'triangle' }); tono(f * 2, .4, { v: .035, en: i }); } }
    else if (que === 'no') { tono(330, .34, { v: .15, tipo: 'triangle' }); tono(247, .60, { v: .16, en: .16, tipo: 'triangle' }); }
  };

  /* ---------- Lo que se ve en la repetición: el plato, la zona, la bola y el camino que trajo ---------- */
  const HW = ZONA.w, HH = (ZONA.b - ZONA.a) / 2, YC = (ZONA.a + ZONA.b) / 2, VS = 'varying vec2 u;void main(){u=uv*2.-1.;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}', LL = 'float L(float x,float w,float e){return 1.-smoothstep(w-e,w+e,abs(x));}', mat = (f, un, o = {}) => new THREE.ShaderMaterial({ transparent: true, depthWrite: false, side: THREE.DoubleSide, uniforms: { k: { value: 1 }, ...un }, vertexShader: VS, fragmentShader: SH('varying vec2 u;uniform float k;' + LL + f), ...o }), col = q => ({ value: new THREE.Color(q) });
  const basico = o => new THREE.MeshBasicMaterial({ fog: false, toneMapped: true, ...o });
  Abs.arma = () => {
    if (G3.g) return G3.g; const g = G3.g = new THREE.Group(), pon_ = (geo, m, o = 20) => { const q = new THREE.Mesh(geo, m); q.renderOrder = o; q.frustumCulled = false; g.add(q); return q; };
    // el piso: una cuadrícula que se pierde a lo lejos y el plato dibujado con luz
    G3.piso = pon_(new THREE.PlaneGeometry(9, 9).rotateX(-Math.PI / 2), mat(`uniform vec3 c;float H(vec2 p){p.x=abs(p.x);float d=max(p.x-.216,p.y-.216);d=max(d,(p.x-p.y-.216)*.7071);return d;}void main(){vec2 p=u*4.5;p.y=p.y;float e=fwidth(p.x)*1.1+.0008,r=length(p*vec2(1.,.55));vec2 q=abs(fract(p/.5+.5)-.5)*.5;float gr=max(L(q.x,.0022,e),L(q.y,.0022,e))*exp(-r*r*.55);float d=H(p),b=L(d,.0065,e),gl=exp(-abs(d)*26.)*.5,de=1.-smoothstep(-e,e,d);float a=gr*.34+b+gl*.55+de*.10;gl_FragColor=vec4(c*k*(gr*.30+b*1.1+gl*.6+de*.12)/max(a,.001),min(a,1.));}`, { c: col('#8fc4ff') }), 3); G3.piso.position.y = .02; G3.piso.material.depthTest = false;
    // la zona: un cristal con su marco, el barrido que la enciende y la marca de la bola
    G3.zona = pon_(new THREE.PlaneGeometry(HW * 2 + .5, HH * 2 + .5), mat(`uniform vec3 c;uniform float s,f;uniform vec4 b;void main(){vec2 p=u*vec2(${(HW + .25).toFixed(3)},${(HH + .25).toFixed(3)}),z=vec2(${HW.toFixed(3)},${HH.toFixed(3)}),q=abs(p),d2=q-z;float e=fwidth(p.y)*.9+.0004,d=length(max(d2,0.))+min(max(d2.x,d2.y),0.),i=1.-smoothstep(-e,e,d),bo=L(d,.0045,e),gl=exp(-abs(d)*34.),g=max(L(q.x-z.x/3.,.0012,e),L(q.y-z.y/3.,.0012,e))*i,ba=exp(-pow((p.y/z.y-(s*2.6-1.3))*5.,2.))*i*step(s,.999);float r=length(p-b.xy),an=L(r-b.z,.0035,e)*b.w,so=(1.-smoothstep(${Abs.R.toFixed(3)}-e,${Abs.R.toFixed(3)}+e,r))*b.w;float a=bo+gl*.30+g*.30+i*(.055+f*.30)+ba*.35+an;vec3 C=c*(bo*1.15+gl*.34+g*.42+i*(.07+f*.34)+ba*.6)+vec3(1.)*an*.9;gl_FragColor=vec4(C*k/max(a,.001),min(a,1.));}`, { c: col('#bfe0ff'), s: { value: 0 }, f: { value: 0 }, b: { value: new THREE.Vector4() } }), 22); G3.zona.position.y = YC;
    // el fondo del cristal: da cuerpo cuando se ve de lado
    const L = [], z1 = .216; for (const [x, y] of [[-HW, ZONA.a], [HW, ZONA.a], [HW, ZONA.b], [-HW, ZONA.b]]) L.push(x, y, -z1, x, y, z1); for (const z of [-z1, z1]) for (const [p, q] of [[[-HW, ZONA.a], [HW, ZONA.a]], [[HW, ZONA.a], [HW, ZONA.b]], [[HW, ZONA.b], [-HW, ZONA.b]], [[-HW, ZONA.b], [-HW, ZONA.a]]]) L.push(...p, z, ...q, z); G3.caja = new THREE.LineSegments(new THREE.BufferGeometry().setAttribute('position', new THREE.Float32BufferAttribute(L, 3)), new THREE.LineBasicMaterial({ transparent: true, depthWrite: false, fog: false, blending: THREE.AdditiveBlending })); G3.caja.frustumCulled = false; G3.caja.renderOrder = 21; g.add(G3.caja);
    G3.mt = mat('uniform vec3 c;uniform float h,q;varying float s;void main(){float v=1.-smoothstep(h-.004,h,u.x*.5+.5),x=u.x*.5+.5;float w=smoothstep(0.,.12,x)*(.30+.70*smoothstep(h-.55,h,x));gl_FragColor=vec4(c*k*w*v*q,1.);}', { c: col('#ffd35a'), h: { value: 0 }, q: { value: 1 } }, { blending: THREE.AdditiveBlending, vertexShader: 'varying vec2 u;varying float s;void main(){u=uv*2.-1.;s=0.;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}' }); G3.tubo = pon_(new THREE.BufferGeometry(), G3.mt, 23);
    G3.bola = pon_(new THREE.SphereGeometry(Abs.R, 32, 22), basico({ map: Fx.bola.material.map }), 24); G3.fan = new THREE.InstancedMesh(new THREE.SphereGeometry(Abs.R * .92, 14, 10), basico({ transparent: true, depthWrite: false, blending: THREE.AdditiveBlending }), 7); G3.fan.frustumCulled = false; G3.fan.renderOrder = 22; for (let i = 0; i < 7; i++) G3.fan.setColorAt(i, new THREE.Color(0, 0, 0)); g.add(G3.fan);
    // la medida: de la orilla de la bola a la raya, con sus dos topes
    G3.mm = basico({ transparent: true, depthTest: false, depthWrite: false }); G3.regla = [0, 1, 2].map(() => pon_(new THREE.PlaneGeometry(1, 1), G3.mm, 26)); G3.tapa = pon_(new THREE.SphereGeometry(40, 16, 10), basico({ color: '#04070f', side: THREE.BackSide }), 0); return g;
  };
  Abs.apaga = () => { const l = Abs.luz; Abs.suelta(); if (!l) return; Abs.luz = null; Mo.final.uniforms.ex.value = l.ex; if (l.g) { Mo.S.remove(l.g); G3.tubo.geometry.dispose(); G3.tubo.geometry = new THREE.BufferGeometry(); } $('#rev').hidden = true; $('#rev').className = ''; Tele.rotulo(); Tele.nitido(); };
  const toma = (seg, ses, desde, f, salta) => new Promise(fin => { let t0 = reloj, ya = false; const acaba = () => { if (ya) return; ya = true; if (paso === mio) paso = () => {}; toque = null; fin(); }, mio = (_, dt) => { if (ses !== sesion) return acaba(); const t = reloj - t0; f(t, dt); if (t >= seg) acaba(); }; paso = mio; toque = () => { const t = reloj - t0; if (t > desde) acaba(); else if (salta && t > .5 && t < salta.a) { salta.f(); t0 = reloj - salta.a; } }; f(0, 0); });

  /* ---------- 1. El que la pide, de cerca ---------- */
  async function pide(ses, R) {
    const k = lado(), al = alto(), q = R.quien, m = q === 'bat' ? yo : q === 'pit' ? pit : rec; Abs.luz = { ses, ex: Mo.final.uniforms.ex.value }; $('#hud').hidden = $('#lanza').hidden = true; UI.pitch(''); $('#canto').className = ''; Cam.vista = 0; Cam.vx = 0; ritmo = 1; quitar(amigos); Shuffle.deja(); limpiaBolas(); posDefensa(true); verReceptor(true); ponBate();
    if (q === 'bat') { yo.anim('esquiva', { t: 1.02, mezcla: 0, igual: true }); yo.vel = .45; yo.mira = V(-.2 * k, 1.72, -4); rec.anim('cuclillas', { ciclo: true, mezcla: 0 }); amp.anim('parado', { ciclo: true, mezcla: 0 }); amp.mira = V(-1 * k, 1.5, .6); }
    else if (q === 'pit') { pit.anim('parado', { ciclo: true, t: .8, mezcla: 0 }); pit.g.rotation.y = .16; pit.mira = V(.2, 1.7, -12); } else { rec.g.position.set(0, 0, 1.55); rec.mira = V(0, 1.0, -6); amp.anim('parado', { ciclo: true, mezcla: 0 }); }
    const N = q === 'bat' ? [yo.o.num, R.nombre || yo.o.apellido] : q === 'pit' ? [pit.o.num, R.nombre || pit.o.apellido] : [rec.o.num, rec.o.apellido]; Tele.rotulo(R.eq, N[0] || '', N[1] || { bat: 'El bateador', pit: 'El pitcher', rec: 'El receptor' }[q], 'Pide la revisión'); Son.habla({ bat: 'abs_casco', pit: 'abs_gorra', rec: 'abs_recep' }[q], { dura: 4 }); Son.toca('aplauso', .3, { bus: 'gente' }); Est.pizarra((x, w, h) => { x.fillStyle = '#04070f'; x.fillRect(0, 0, w, h); x.fillStyle = '#ffc933'; x.fillRect(0, 0, w, 170); x.textAlign = 'center'; x.textBaseline = 'middle'; x.fillStyle = '#1a1200'; x.font = 'italic 900 130px "Saira Condensed","Arial Narrow",sans-serif'; x.fillText('REVISIÓN', w / 2, 92, w - 60); x.fillStyle = '#fff'; x.font = 'italic 900 120px "Saira Condensed","Arial Narrow",sans-serif'; x.fillText(R.st ? '¿ERA STRIKE?' : '¿ERA BOLA?', w / 2, 340, w - 60); });
    Abs.toca(m, q === 'pit' ? 'gorra' : 'casco');
    await toma(1.72, ses, .35, t => { const u = smooth(t / 1.72); if (q === 'bat') { a.set(lerp(.42, .30, u) * k, 1.64, lerp(-2.75, -2.45, u)); b.set(-.93 * k, al ? 1.50 : 1.56, .6); Cam.corte(a, b, al ? 25 : 23); Est.foco(V(-.95 * k, .9, .6), 2.6); } else if (q === 'pit') { a.set(lerp(.95, .78, u), 1.82, lerp(-14.4, -14.9, u)); b.set(-.04, al ? 1.72 : 1.78, -18.4); Cam.corte(a, b, al ? 22 : 20); Est.foco(V(0, 1, -18.4), 2.6); } else { a.set(lerp(.78, .62, u) * k, 1.14, lerp(-2.6, -2.35, u)); b.set(.06 * k, 1.10, 1.5); Cam.corte(a, b, al ? 25 : 22); Est.foco(V(0, .8, 1.4), 2.6); } Tele.enfoca(a.distanceTo(b), .7, 1.4); });
    Abs.suelta(); rec.mira = amp.mira = null; Tele.rotulo();
  }

  /* ---------- 2. Se apagan las luces, viene la bola y se ve por dónde pasó ---------- */
  const VUELA = 1.55, LLEGA = .55 + VUELA, FALLO = LLEGA + .95, DURA = FALLO + 2.45, pulg = d => { const v = +Math.max(.1, Math.abs(d) / .0254).toFixed(1); return `${v} ${v === 1 ? 'pulgada' : 'pulgadas'}`; }, chip = (e, n, ant, i, R) => `<div style="${colEq(e)}"><b>${e.ab}</b>${[1, 2].map(j => `<i class="${j <= n ? 'on' : j <= ant ? 'va' : ''}"></i>`).join('')}</div>`;
  const VAR = { strike: '#ffc933', bola: '#4fd98b' };
  async function pantalla(ses, R) {
    const g = Abs.arma(), l = Abs.luz ||= { ses, ex: Mo.final.uniforms.ex.value }, al = alto(), oscuro = Mo.hdr && !Mo.directo && Mo.calidad > 0, bajo = .085, K = oscuro ? .95 / bajo : 1, e = $('#rev'), strike = R.d >= 0, cf = VAR[strike ? 'strike' : 'bola'], barrio = !Du.on && cat() === 0, T = Juego.tray || { P: V(-.5, 1.8, -17), bx: 0, by: 0, T: .45 };
    l.g = g; Mo.S.add(g); limpiaBolas(); yo.g.visible = false; verReceptor(false); Tele.nitido(); $('#hud').hidden = $('#lanza').hidden = true; G3.tapa.visible = !oscuro; Est.foco(V(0, 0, -6), 12);
    // el camino de la bola, el mismo que trajo
    const en = (s, o = V()) => o.set(lerp(T.P.x, R.x - T.bx, s) + T.bx * s * s, lerp(T.P.y, R.y - T.by, s) + T.by * s * s + 4 * s * (1 - s) * .30 * T.T, lerp(T.P.z, 0, s)), C = V(R.x, R.y, 0), cv = new THREE.CatmullRomCurve3(Array.from({ length: 26 }, (_, i) => en(i / 25))); G3.tubo.geometry.dispose(); G3.tubo.geometry = new THREE.TubeGeometry(cv, 72, Abs.R * .62, 8);
    // la raya que le queda más cerca, y de ahí a la orilla de la bola
    const E = V(clamp(R.x, -HW, HW), clamp(R.y, ZONA.a, ZONA.b), 0), fuera = E.distanceTo(C) > 1e-4, n = V(); if (fuera) n.copy(C).sub(E).normalize(); else { const o = [[HW - R.x, 1, 0], [HW + R.x, -1, 0], [ZONA.b - R.y, 0, 1], [R.y - ZONA.a, 0, -1]].sort((p, q) => p[0] - q[0])[0]; n.set(o[1], o[2], 0); E.copy(C).addScaledVector(n, o[0]); } // n: para afuera de la zona
    const orilla = C.clone().addScaledVector(n, -Abs.R), me = E.clone().add(orilla).multiplyScalar(.5), lar = Math.max(.0015, E.distanceTo(orilla)), t_ = V(-n.y, n.x, 0), M4 = new THREE.Matrix4(), cc = new THREE.Color(), pon_ = (q, p, w, h, ang) => { q.position.set(p.x, p.y, .003); q.scale.set(w, h, 1); q.rotation.z = ang; }, an = Math.atan2(n.y, n.x), zu = G3.zona.material.uniforms, sep = .056, cx_ = me.x * .4; if (t_.x * (cx_ + (T.P.x - cx_) * .27 - R.x) + t_.y * (.93 + (T.P.y - .93) * .27 - R.y) > 0) t_.negate(); // la medida va al lado de la bola, del lado contrario al que trae
    pon_(G3.regla[0], me.clone().addScaledVector(t_, sep), lar + .003, .0032, an); pon_(G3.regla[1], E.clone().addScaledVector(t_, sep), .0032, .024, an); pon_(G3.regla[2], orilla.clone().addScaledVector(t_, sep), .0032, .024, an); G3.regla.forEach(q => { q.visible = false; }); G3.mm.color.set(cf).multiplyScalar(K * 1.1);
    G3.piso.material.uniforms.k.value = K * .55; zu.k.value = K; zu.c.value.set('#bfe0ff'); zu.s.value = 0; zu.f.value = 0; zu.b.value.set(R.x, R.y - YC, .05, 0); G3.caja.material.color.set('#7fb4ff').multiplyScalar(K * .30); G3.mt.uniforms.k.value = K * .8; G3.mt.uniforms.c.value.set('#ffd35a'); G3.mt.uniforms.q.value = 1; G3.bola.material.color.setScalar(K * .85);
    e.style.cssText = colEq(R.eq) + ';--c:' + cf; e.className = ''; e.innerHTML = `<div class="cab"><b>${barrio ? 'Revisión' : 'Revisión ABS'}</b><span>${barrio ? 'Un vecino la grabó con el celular' : `La pide ${R.quien === 'bat' ? 'el bateador' : R.quien === 'pit' ? 'el pitcher' : 'el receptor'}`}</span></div><div class="med">${pulg(R.d)}</div><div class="fallo"><small>El árbitro cantó ${R.st ? 'strike' : 'bola'}</small><b>${R.ok ? 'Era' : 'Fue'} ${strike ? 'strike' : 'bola'}</b><em>${R.ok ? 'Se cambia' : 'Se queda'}</em><p>${strike ? 'Tocó la zona' : 'Se fue'} por ${pulg(R.d)}</p></div><div class="que"><span>Revisiones</span>${R.E.map((q, i) => chip(q, R.L[i], R.antes[i])).join('')}</div>`; e.hidden = false; const med = e.querySelector('.med');
    let f = 0; const pA = V(R.x > 0 ? -2.5 : 2.5, 2.5, 6.8), mA = V(0, 1.15, -5.2), pB = V(0, YC + .10, 6.2), mB = V(0, YC, 0), foc = me.clone().lerp(C, .35), izq = !al && R.x < -.16, va = al ? 0 : izq ? -.13 : .13, vy = al ? .13 : 0; Abs.suena('baja');
    const pone = (t, dt) => {
      const lu = smooth(t / .38); Mo.final.uniforms.ex.value = l.ex * (oscuro ? lerp(1, bajo, lu) : 1); zu.s.value = clamp((t - .12) / .7);
      // viene ligera y se va frenando, para que se vea
      const q = clamp((t - .55) / VUELA), s = q < 1 ? 1 - Math.pow(1 - q, 2.3) * (1 - .10 * q) : 1; en(s, G3.bola.position); G3.bola.visible = t > .5; G3.bola.rotation.x -= dt * (q < 1 ? 16 * (1 - q) + 1.2 : .25); G3.bola.rotation.y += dt * .3; G3.mt.uniforms.h.value = s; for (let i = 0; i < 7; i++) { const si = .40 + i * .085, w = smooth((s - si) / .02) * (t < FALLO ? 1 : 1 - .75 * smooth((t - FALLO) / .4)); en(si, a); M4.makeTranslation(a.x, a.y, a.z); G3.fan.setMatrixAt(i, M4); G3.fan.setColorAt(i, cc.set('#ffd35a').multiplyScalar(K * .16 * w * (.4 + i * .1))); } G3.fan.instanceMatrix.needsUpdate = G3.fan.instanceColor.needsUpdate = true;
      if (!f && t > .55) { f = 1; Abs.suena('vuela', VUELA * .92); } if (f === 1 && t >= LLEGA - .06) { f = 2; Abs.suena('llega'); Son.toca('mascota', .4, { vel: .7 }); Cam.golpe = .03; } if (f === 2 && t > LLEGA + .34) { f = 3; Abs.suena('late'); }
      // el aro que se abre donde pasó
      const h = t - LLEGA; zu.b.value.z = Abs.R + (h > 0 ? .006 + .05 * Math.max(0, 1 - Math.exp(-h * 5)) * (t < FALLO ? 1 : 1 - smooth((t - FALLO) / .25)) : 0); zu.b.value.w = h > 0 ? t < FALLO ? .9 * Math.exp(-h * 1.1) : smooth((t - FALLO) / .2) : 0;
      if (f === 3 && t >= FALLO) { f = 4; e.className = izq ? 'ya izq' : 'ya'; zu.c.value.set(cf); G3.mt.uniforms.c.value.set(cf); G3.regla.forEach(q_ => { q_.visible = true; }); G3.caja.material.color.set(cf).multiplyScalar(K * .22); anuncia_(R, strike); }
      if (f > 3) zu.f.value = strike ? .55 * Math.exp(-(t - FALLO) * 2.2) + .12 : .10 * Math.exp(-(t - FALLO) * 2.2);
      // la cámara: de lado mientras viene, se pone detrás del plato y al final se pega a la raya
      const u = smooth((t - .35) / (LLEGA - .30)), z = smooth((t - LLEGA + .05) / .95), y = smooth((t - FALLO - .2) / 2.4); a.lerpVectors(pA, pB, u); b.lerpVectors(mA, mB, u); b.lerp(foc, z * .86); a.x = lerp(a.x, foc.x * .5, z); a.y = lerp(a.y, foc.y, z * .5); a.z += y * .25; Cam.vx = va * u; Cam.vista = vy * u; const an_ = al ? 11.5 : 13.6; Cam.corte(a, b, lerp(lerp(al ? 25 : 27, an_, u), al ? 5.0 : 5.6, z) + y * .35);
      if (f > 3) { const p = aPantalla(c.copy(me).addScaledVector(t_, sep + .036).setZ(0)); med.style.transform = `translate(${p.x.toFixed(1)}px,${p.y.toFixed(1)}px) translate(${(-50 + Math.sign(Math.round(t_.x * 10)) * 50).toFixed(0)}%,-50%)`; }
    };
    await toma(DURA, ses, FALLO + .45, pone, { a: FALLO, f: () => { f = 3; } }); if (ses !== sesion) return; Abs.apaga();
  }
  function anuncia_(R, strike) {
    const K = strike && R.str > 1, BB = !strike && R.bol > 2, F = R.ok ? [K ? 'abs_k' : BB ? 'abs_bb' : strike ? 'abs_cs' : 'abs_cb', ...(R.fin && !strike && !BB ? ['abs_vive'] : [])] : [strike ? 'abs_qs' : 'abs_qb']; Abs.suena(R.gana ? 'si' : 'no'); Control.vibra(R.gana ? .7 : .3, .5, R.gana ? 220 : 90); Son.habla(F, { dura: 5 }); if (Math.abs(R.d) < .012) Son.cola('c_abs_pelo', { dura: 3.5 }); else if (!R.ok && !R.L[R.i]) Son.cola('abs_sin', { dura: 3 }); else if (Math.random() < .62) Son.cola(R.ok ? R.quien !== 'rec' && Math.random() < .5 ? 'c_abs_si' : 'c_abs_arb' : 'c_abs_no', { dura: 3.5 });
    if (R.local) Son.grito(R.fin ? .75 : .62); else Son.uy(); Est.animo = Math.max(Est.animo, R.local ? 1.3 : .7);
  }
  Abs.revisa = async (ses, R) => { if (Ajustes.tele !== false) { await pide(ses, R); if (ses !== sesion) return; } else Son.habla({ bat: 'abs_casco', pit: 'abs_gorra', rec: 'abs_recep' }[R.quien], { dura: 4 }); await pantalla(ses, R); };
}
addEventListener('keydown', e => { if (e.code === 'KeyC' && Abs.v && !UI.pausa && !e.repeat && !e.ctrlKey && !e.metaKey && !e.altKey) { e.preventDefault(); Abs.pideYa(); } }, true);
