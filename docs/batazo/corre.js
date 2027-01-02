// Los corredores los mandas tú. Cuando hay batazo sale el diamante: tocas una base y el corredor arranca para allá; la tocas otra vez y se devuelve.
// La jugada entera se calcula con un reloj: con el mismo batazo y las mismas órdenes sale siempre lo mismo. Por eso, en línea, los dos teléfonos ven igual.
const Corre = {
  H: 1 / 60, TAG: .16, PASA: .50, ABRE: [0, 3.6, 4.8, 4.0], RITMO: .25, // TAG: lo que se tarda en tocar al corredor. PASA: lo que se tarda en soltarla otra vez. ABRE: la ventaja en cada base
  pie: n => { let h = 7; for (const c of String(n)) h = (h * 31 + c.charCodeAt(0)) % 997; return 7.90 + h / 997 * .95; }, // cada compañero corre a lo suyo, siempre igual
  modo: () => Ajustes.corre === 'yo' ? 'yo' : 'coach', // yo: solo corren lo obligado y lo que tú mandes. coach: además los manda el coach, y tú lo corriges
  azar: () => Array.from({ length: 8 }, () => +Math.random().toFixed(4)),
  dist: (p, a) => Math.hypot(p.x - BASES[a].x, p.z - BASES[a].z), tarda: (d, k = 1) => (d / TIRO + Math.max(0, d - 38) * .0075) * k, // los tiros largos pican o pasan por el corte

  /* ---------- Cuándo vale la pena preguntarte ---------- */
  toca(j, bases, outs, vb, mio = true) { // hay a quién mandar, o doble play que buscar
    if (j.f === undefined || j.regla || !j.p) return false; if (j.tipo === 'hit') { j.az ||= this.azar(); if (mio && this.modo() === 'yo') return true; const L = this.linea(j, { bases, outs, vb }), o = this.opciones(L, j, { bases, outs, vb }, Math.max(0, j.t - .2)); return o.some(q => q.m > -1.1) || j.movs.some(([d, a]) => d && a < 4 && d < 3); }
    if (outs > 1) return false; if (j.tipo === 'elevado') { const r = Math.hypot(j.p.x, j.p.z); j.az ||= this.azar(); return !j.linea && j.f > 4 && r > 46 && !!(bases[3] || bases[2] && r > 60); }
    if (j.tipo === 'rodado') { j.az ||= this.azar(); return !!(bases[1] || bases[3] || bases[2]); } return false;
  },

  /* ---------- El reloj de la jugada ----------
     op: bases, outs, vb (lo que corre el bateador), solo, ord: [[segundo, base, 1 o -1]], def: lo que ganó o perdió la defensa en el doble play */
  arr(r, X, t) { let s = r.s, p = 0; for (let k = Math.floor(s + .1) + 1; k < X; k++) p++; return t + Math.max(0, X - s) * 27.4 / r.v + p * .245 + (t < r.sal ? r.sal - t + this.RITMO : this.RITMO * Math.exp(-(t - r.sal) / this.RITMO)); },
  linea(j, op, hasta = 99) {
    const { H, TAG } = this, hit = j.tipo === 'hit', aire = j.tipo === 'elevado', rod = j.tipo === 'rodado', az = j.az, tI = j.t, D = op.def || [], B = op.bases, solo = op.solo, ord = op.ord || [];
    const g1 = D[0] ?? (az[3] - .5) * .20, g2 = D[1] ?? (az[4] - .42) * .34, piv = .58 + g2, bz = rod ? 1 : 1 + (az[5] - .5) * .20, R = [], tiros = [], ev = [], P = { x: j.p.x, z: j.p.z };
    for (let b = 3; b > 0; b--) if (B[b]) R.push({ de: b, q: B[b], v: this.pie(B[b]), s: aire ? b : b + this.ABRE[b] / 27.4, sal: aire ? 99 : op.outs > 1 ? .02 : .12 }); if (!aire) R.push({ de: 0, v: op.vb, s: 0, sal: .30 });
    let tR = tI + (rod ? .75 + g1 : j.pase - .1), vuela = null, tiene = -1, tT = 0, outs = op.outs + (aire ? 1 : 0), car = 0, muerto = null, quieto = 0, fin = null, io = 0, ult = -1;
    const vivo = r => r.fin !== 'out' && r.fin !== 'home', detras = r => R.find(x => x.de === r.de - 1), forz = r => !aire && r.meta === r.de + 1 && (r.de === 0 || (() => { const d = detras(r); return !!d && d.fin !== 'out' && (d.de === 0 || forz({ ...d, meta: d.de + 1 })); })());
    const oblig = r => r.de === 0 ? 1 : (() => { for (let k = r.de - 1; k > 0; k--) if (!B[k]) return false; return true; })() && !aire ? r.de + 1 : hit ? r.de + 1 : r.de; // hasta dónde tiene que ir
    for (const r of R) { r.min = r.meta = oblig(r); r.dir = 1; r.est = r.meta > r.s ? 'corre' : 'base'; r.h = []; }
    /* lo que manda el coach desde que sale el batazo */
    const libre = (r, X) => X > 3 || !R.some(x => x !== r && vivo(x) && x.meta === X), llegaB = X => tR + this.tarda(this.dist(P, X)) + TAG, da = (r, X, m) => { if (X <= r.meta || !libre(r, X)) return false; const t0 = aire ? tI + .08 : 0, rr = aire ? { ...r, s: r.de, sal: t0 } : r; if (llegaB(X) - this.arr(rr, X, t0) < m) return false; r.meta = X; r.est = 'corre'; if (aire) r.sal = t0; r.auto = 1; return true; };
    if (!solo) { const o2 = op.outs > 1; if (hit) { const b0 = R[R.length - 1]; for (const r of R) { if (r.de === 3) continue; if (r.de === 2) da(r, 4, o2 ? -.18 : .06); if (r.de === 1) { if (j.n > 1) { da(r, 4, o2 ? .25 : .75) || da(r, 3, -9); } else da(r, 3, .22); } if (r === b0) for (let X = 2; X <= j.n; X++) da(r, X, -9) || (r.meta = Math.max(r.meta, libre(r, X) ? X : r.meta)); } } else if (aire) { for (const r of R) da(r, r.de + 1, r.de === 3 ? .12 : r.de === 2 ? .34 : .9); } else for (const r of R) if (r.meta === r.de) da(r, r.de + 1, r.de === 3 ? .06 : .08); }
    /* órdenes tuyas. Mandar a uno empuja al que va delante; aguantarlo aguanta al que viene detrás */
    const manda = (X, t) => { const r = R.find(x => vivo(x) && x.meta === X - 1 && x.dir > 0 && !(aire && !x.de)); if (!r || X > 4) return false; const d = X < 4 && R.find(x => x !== r && vivo(x) && x.meta === X); if (d && !manda(X + 1, t)) return false; r.meta = X; r.auto = 0; if (r.est === 'base') { r.est = 'corre'; r.sal = Math.max(t + .12, aire ? tI + .06 : 0); } r.dir = 1; return true; };
    const aguanta = (X, t) => { const r = R.find(x => vivo(x) && x.meta === X && x.est === 'corre' && x.dir > 0); if (!r || X - 1 < r.min || r.s > X - 1 + .45) return false; const d = R.find(x => x !== r && vivo(x) && x.meta === X - 1); if (d && !aguanta(X - 1, t)) return false; r.meta = X - 1; r.auto = 0; if (r.s > X - 1 + .002) { r.dir = -1; r.sal = t + .28; } else if (r.s >= X - 1 - .002) r.est = 'base'; return true; };
    /* a dónde tira la defensa: mira quién va tarde y qué vale más */
    const escoge = t => { let k = 0, w = .13; for (const r of R) { if (!vivo(r) || r.est !== 'corre' || r.dir < 0) continue; const X = r.meta; if (X === tiene) continue; const f = forz(r), tb = t + this.tarda(this.dist(P, X), bz), m = this.arr(r, X, t) - tb - (f ? 0 : TAG), n = m + (az[(X + tiros.length) % 8] - .5) * .26; let v = [0, .5, .56, .78, 1][X] / (1 + Math.exp(-n / .09)); if (rod && f && X === 2 && outs < 2) { const b = R.find(x => !x.de); if (b && vivo(b) && this.arr(b, 1, t) - (tb + piv + .83) > -.10) v *= 1.9; } if (v > w) { w = v; k = X; } } return k; };
    const saca = (r, t, X) => { r.fin = 'out'; r.tf = t; r.X = X; outs++; const f = forz(r) || !r.de && X === 1; ev.push({ t, k: 'out', de: r.de, a: X, f, m: this.arr(r, X, t) - t }); if (outs > 2) { muerto = t; if (f) car = -1; } };
    for (let i = 0; ; i++) {
      const t = i * H; while (io < ord.length && ord[io][0] <= t) { const [, X, c] = ord[io++]; if (muerto === null && fin === null) c > 0 ? manda(X, t) : aguanta(X, t); }
      if (aire && op.outs > 1 && t >= tI && muerto === null) muerto = t; // con dos outs, se acabó
      /* la bola */
      if (vuela && t >= vuela.t1) { tiene = vuela.a; tT = vuela.t1; P.x = BASES[tiene].x; P.z = BASES[tiene].z; tR = tT + (rod && tiene === 2 && tiros.length === 1 ? piv : this.PASA); vuela = null; }
      if (tiene > 0 && !vuela && muerto === null) for (const r of R) if (vivo(r) && r.est === 'corre' && r.dir > 0 && r.meta === tiene && r.s < tiene && t >= tT + (forz(r) ? 0 : TAG)) saca(r, t, tiene);
      if (!vuela && t >= tR && muerto === null && fin === null) { let a = escoge(t); if (!a && !tiros.length && !aire) { const b = R.find(x => !x.de); a = hit ? Math.min(3, (b?.meta || 1) + 1) : 1; } if (a && a !== tiene) { vuela = { a, t, t1: t + this.tarda(this.dist(P, a), tiros.length ? 1 : bz) }; tiros.push({ a, t, t1: vuela.t1 }); tiene = 0; } else tR = t + .08; }
      /* los corredores */
      let corren = 0; for (const r of R) {
        if (r.est === 'corre' && vivo(r) && t >= r.sal && muerto === null) { const k = Math.round(r.s), cerca = k > 0 && k < r.meta && k > r.de && r.s > k - .16 && r.s < k + .10; r.s += r.dir * r.v * (r.dir < 0 ? .9 : 1) * (1 - Math.exp(-(t - r.sal) / this.RITMO)) * (cerca && r.dir > 0 ? .78 : 1) * H / 27.4; }
        if (r.est === 'corre' && vivo(r) && (r.dir > 0 ? r.s >= r.meta : r.s <= r.meta)) { r.s = r.meta; r.est = 'base'; r.dir = 1; if (r.meta > r.de || !r.de) { const w = tiros[tiros.length - 1], hay = w && w.a === r.meta; ev.push({ t, k: 'llega', de: r.de, a: r.meta, f: forz(r), m: hay ? w.t1 + (forz(r) ? 0 : TAG) - t : 9 }); } if (r.meta > 3) { r.fin = 'home'; r.tf = t; if (car >= 0 && muerto === null) { car++; ev.push({ t, k: 'carrera', de: r.de, n: car }); } } }
        if (vivo(r) && r.est === 'corre') corren++; r.h.push(r.s);
      }
      if (fin === null) { if (muerto !== null) fin = muerto + 1.5; else if (!corren && !vuela && t > tI + .3 && (tiros.length || aire && t > tI + .9)) { quieto += H; if (quieto > (tiene > 0 ? .25 : .7)) fin = t + 1.15; } else quieto = 0; if (t > 26) fin = t; }
      ult = t; if (fin !== null && t >= fin || t >= hasta) break;
    }
    const movs = [], fuera = []; for (const r of R) { if (r.fin === 'out') { fuera.push(r.de); continue; } const a = r.fin === 'home' ? 4 : r.dir < 0 || r.est === 'corre' && muerto !== null ? Math.max(r.de, Math.min(r.meta, Math.floor(r.s + .001))) : r.meta; if (a > r.de) movs.push([r.de, a]); }
    const b0 = R.find(r => !r.de), n = hit ? b0.fin === 'out' ? Math.max(1, b0.X - 1) : Math.max(1, b0.fin === 'home' ? 4 : b0.meta) : 0;
    return { R, tiros, ev, fin: fin ?? ult, muerto, movs, fuera, carreras: Math.max(0, car), outs: outs - op.outs, n, doble: rod && fuera.length > 1, aire, tR, P, tiene, vuela, t: ult };
  },

  /* ---------- Qué puedes mandar en este momento, y qué tan apretado va ---------- */
  opciones(L0, j, op, t) { // con la jugada como está en el segundo t
    const L = this.linea(j, op, t), O = []; if (L.muerto !== null || L0.muerto !== null && t > L0.muerto) return O; const aire = L.aire, vivo = r => !r.fin;
    const bola = X => L.vuela ? L.vuela.a === X ? L.vuela.t1 : L.vuela.t1 + this.PASA + this.tarda(BASES[L.vuela.a].distanceTo(BASES[X])) : Math.max(t, L.tR) + this.tarda(this.dist(L.P, X));
    for (let X = 2; X < 5; X++) {
      const va = L.R.find(r => vivo(r) && r.meta === X && r.est === 'corre' && r.dir > 0); if (va) { O.push({ X, va: 1, r: va, puede: X - 1 >= va.min && va.s < X - 1 + .45, m: bola(X) + this.TAG - this.arr(va, X, t) }); continue; }
      const r = L.R.find(r => vivo(r) && r.meta === X - 1 && r.dir > 0); if (!r) continue; const q = r.est === 'base' ? { ...r, sal: Math.max(t + .12, aire ? j.t + .06 : 0) } : r; let m = bola(X) + this.TAG - this.arr(q, X, t); const d = X < 4 && L.R.find(x => x !== r && vivo(x) && x.meta === X); if (d) { if (X + 1 > 4) continue; const dq = d.est === 'base' ? { ...d, sal: Math.max(t + .12, aire ? j.t + .06 : 0) } : d; m = Math.min(m, bola(X + 1) + this.TAG - this.arr(dq, X + 1, t)); }
      if (m > -1.15) O.push({ X, va: 0, r, puede: true, m }); // la que es out seguro ni se ofrece
    } return O;
  },
};

/* ---------- El diamante: dónde va cada corredor y a cuál base lo puedes mandar ---------- */
const Diam = {
  C: { x: 132, y: 116 }, D: [[0, 84], [96, 0], [0, -84], [-96, 0]], u: .56, on: false, L: null, // C: el centro; D: home, primera, segunda y tercera; u: el camino de los corredores va por dentro
  sitio(s) { const i = Math.min(3, Math.floor(s)), k = s - i, a = this.D[i], b = this.D[(i + 1) % 4]; return [this.C.x + (a[0] + (b[0] - a[0]) * k) * this.u, this.C.y + (a[1] + (b[1] - a[1]) * k) * this.u]; },
  abre(op) {
    const e = $('#cor'), p = this.D.map(([x, y]) => `${this.C.x + x * this.u},${this.C.y + y * this.u}`).join(' '), K = { 2: ['W', 3], 3: ['A', 2], 4: ['S', 0] }; this.on = true; this.f = {};
    e.innerHTML = `<svg viewBox="0 0 264 232" aria-hidden="true"><polygon points="${p}"/>${this.D.map(([x, y]) => `<rect x="${this.C.x + x * this.u - 7}" y="${this.C.y + y * this.u - 7}" width="14" height="14" transform="rotate(45 ${this.C.x + x * this.u} ${this.C.y + y * this.u})"/>`).join('')}</svg>${[2, 3, 4].map(b => `<button class="b${b}" data-b="${b}" ${op.mio ? '' : 'hidden'} aria-label="Mandar a ${NB[b]}"><b>${b === 4 ? 'Home' : b + 'ª'}</b><small></small><kbd class="kt">${K[b][0]}</kbd>${Control.k(K[b][1])}</button>`).join('')}<div class="cs"></div>`;
    e.style.cssText = colEq(op.eq); e.classList.toggle('solo', !op.mio); e.hidden = false; document.documentElement.classList.toggle('pc', Tecla.pc); e.querySelectorAll('button').forEach(b => { b.onpointerdown = ev => { ev.preventDefault(); ev.stopPropagation(); Juego.corre?.orden(+b.dataset.b); }; });
  },
  pinta(R, bola) { // R: [{ de, s, fin }]
    const c = $('#cor .cs'); if (!c) return; if (c.childElementCount !== R.length + 1) c.innerHTML = R.map(r => `<i class="${r.de ? '' : 'yo'}"></i>`).join('') + '<u></u>';
    R.forEach((r, i) => { const q = c.children[i], [x, y] = this.sitio(Math.min(r.s, 4)); q.style.transform = `translate(${x.toFixed(1)}px,${y.toFixed(1)}px)`; const k = (r.de ? '' : 'yo') + (r.fin === 'out' ? ' out' : r.fin === 'home' ? ' home' : ''); if (q.className !== k) q.className = k; });
    const u = c.lastChild; if (bola) { const [x, y] = bola; u.hidden = false; u.style.transform = `translate(${x.toFixed(1)}px,${y.toFixed(1)}px)`; } else u.hidden = true; // la bola, para que veas de dónde viene el tiro
  },
  bases(O, nv) { // O: lo que se puede mandar
    for (const b of [2, 3, 4]) { const e = $(`#cor .b${b}`), o = O?.find(q => q.X === b); if (!e) continue; const m = o ? o.m : 0, c = !o ? '' : o.va ? 'va' + (o.puede ? ' ag' : '') : 'si' + (nv > 3 ? '' : m > .34 ? ' ve' : m > -.16 ? ' am' : ' ro'), t = !o ? '' : o.va ? o.puede ? 'aguanta' : 'va' : 'manda'; if (this.f[b] === c + t) continue; this.f[b] = c + t; e.className = `b${b} ${c}`; e.disabled = !o || o.va && !o.puede; e.querySelector('small').textContent = t; }
  },
  cierra() { this.on = false; const e = $('#cor'); e.hidden = true; e.innerHTML = ''; },
};

/* ---------- La jugada viva ----------
   op: { ses, bases, outs, vb, solo, mio, eq, ord, def, qte, alCarrera, alOut, alBase, alOrden, alDef, espera } */
Corre.juega = (j, op) => new Promise(fin => {
  Tele.nitido(); Fildeo.arma(); for (const m of campo) m.alcance = null; op.ord ||= []; op.def ||= [];
  const tr = j.tr, pts = tr.pts, t0 = reloj, b = Fx.bola, f = campo[j.f], hit = j.tipo === 'hit', aire = j.tipo === 'elevado', rod = j.tipo === 'rodado', nv = Du.on ? 1 : Dif.i(), av = (Ajustes.tcor | 0) < 4, ses = op.ses ?? sesion;
  b.visible = true; Fx.zona.visible = false; $('#pod').hidden = true; if (rec) { rec.anim('parado', { ciclo: true, mezcla: .5 }); amp.anim('parado', { ciclo: true, mezcla: .5 }); } if (/^lanza/.test(pit?.act)) Monte.planta(pit);
  let L = Corre.linea(j, op), tiros = [], tv = AL && !AL.mio ? 1 : 0, ret = false, bi = false, agarro = false, muro = false, corte = null, oPin = 0, vistos = new Set(), ampB = 0, camK = 0, cerrado = false; const cBola = V().copy(b.position);
  const CR = [1, 2, 3].map(k => corr.find(m => m.base === k)).filter(Boolean).map(m => ({ m, de: m.base })), CB = { m: yo, de: 0 }, todos = [...CR, ...(aire ? [] : [CB])], RL = c => L.R.find(r => r.de === c.de);
  const cubreB = a => CUBRE[a].map(n => n === 8 ? rec : campo[n]).filter(m => m && m !== f);
  const arma = () => { const N = []; L.tiros.forEach((w, i) => { const v = tiros[i]; if (v && v.base === w.a && Math.abs(v.t - w.t) < .03) { v.dur = w.t1 - w.t; N.push(v); return; } const a = BASES[w.a].clone().setY(1.15), quien = i ? N[i - 1].rc : f, de = (i ? BASES[L.tiros[i - 1].a].clone() : V(j.p.x, 0, j.p.z)).setY(1.7), rc = cubreB(w.a).find(m => m !== quien) || pit; N.push({ t: w.t, de, a, dur: w.t1 - w.t, quien, rc, base: w.a }); }); tiros = N; };
  const recalcula = () => { L = Corre.linea(j, op); arma(); oPin = -1; }; arma();
  const S = (r, t) => { const i = t / Corre.H, a = Math.min(i | 0, r.h.length - 1), z = Math.min(a + 1, r.h.length - 1); return lerp(r.h[a], r.h[z], clamp(i - a)); };
  /* tus órdenes, o las del otro teléfono */
  const orden = (X, remoto) => { const t = +(remoto ?? reloj - t0).toFixed(3); if (remoto === undefined) { if (!op.mio || cerrado || UI.pausa) return; const o = Corre.opciones(L, j, op, t).find(q => q.X === X); if (!o || !o.puede) return; const c = o.va ? -1 : 1; op.ord.push([t, X, c]); op.alOrden?.([t, X, c]); Son.toca('clic', .7); try { navigator.vibrate?.(16); } catch {} Control.vibra(.2, .3, 60); if ((Ajustes.tcor | 0) < 9) { Ajustes.tcor = (Ajustes.tcor | 0) + 1; pon('batazo-ajustes', Ajustes); } UI.nota(''); recalcula(); if (c > 0 && Math.random() < .5) Son.cola(X === 4 ? 'k_manda4' : 'k_manda', { dura: 1.4 }); } };
  Juego.corre = { orden, get L() { return L; }, get t() { return reloj - t0; }, op, j, get cerrado() { return cerrado; }, llega(q) { const c = [num_(q[0], 0, 20), ent_(q[1], 2, 4), q[2] > 0 ? 1 : -1]; op.ord.push(c); op.ord.sort((a, z) => a[0] - z[0]); recalcula(); }, defensa(i, g) { op.def[i] = g; recalcula(); }, recalcula };
  Diam.abre(op); if (op.mio && av) UI.nota(Control.usa ? `${Control.l(3)} segunda, ${Control.l(2)} tercera, ${Control.l(0)} home` : Tecla.pc ? 'Manda al corredor con W, A o S, o haz clic en la base' : 'Toca una base para mandar al corredor');
  /* el doble play cuando lanzas tú: un toque al coger la bola y otro en el pivote */
  const Q = op.qte && rod && op.bases[1] && op.outs < 2 ? { n: 0, tap: [null, null] } : null, idQ = i => i ? (tiros[0]?.base === 2 ? tiros[0].t + tiros[0].dur : null) : j.t; toque = null;
  if (Q) { toque = () => { const t = reloj - t0, i = Q.n; if (i > 1 || Q.tap[i] !== null) return; const id = idQ(i); if (id === null || t < id - .55) return; const e = Math.abs(t - id), g = e < .075 ? -.17 : e < .16 ? -.07 : .06; Q.tap[i] = g; UI.pitch(e < .075 ? '¡Perfecto!' : e < .16 ? 'Bien' : t < id ? 'Temprano' : 'Tarde'); Son.toca('clic', .6); op.def[i] = g; op.alDef?.(i, g); recalcula(); Capa.aro(null); if (++Q.n > 1) UI.nota(''); }; if ((Ajustes.tdob | 0) < 5) UI.nota('¡Doble play! Toca cuando el aro se cierre'); }
  const camBase = X => { const B = BASES[X], o = X === 4 ? BASES[3] : BASES[X - 1], d = V(B.x - o.x, 0, B.z - o.z).normalize(), s = X === 1 ? 1 : -1; Cam.vista = 0; Cam.vx = 0; const p = V(B.x + d.x * 5.8 - d.z * 2.4 * s, 1.45, B.z + d.z * 5.8 + d.x * 2.4 * s), q = V(B.x - d.x * 1.3, .95, B.z - d.z * 1.3); Cam.corte(p, q, 33); corte = { X, p: p.clone().addScaledVector(d, -.8), q, t: reloj - t0 }; Est.foco(B, 6); };
  const ponAmp = X => { if (!amp || ampB === X) return; ampB = X; const B = BASES[X], o = X === 4 ? BASES[3] : BASES[X - 1], d = V(B.x - o.x, 0, B.z - o.z).normalize(), p = V(-d.z, 0, d.x), s = X === 1 ? 1 : -1; amp.g.position.set(B.x - p.x * 3.0 * s - d.x * 1.6, 0, B.z - p.z * 3.0 * s - d.z * 1.6); mirarA(amp, B.x, B.z); amp.anim('listo', { ciclo: true, mezcla: 0 }); };
  const acaba = () => { ritmo = 1; Tele.nitido(); toque = null; Fx.estela(false); b.visible = false; paso = null; yo.sale = null; corr.forEach(m => { m.sale = null; }); Diam.cierra(); Capa.aro(null); UI.nota(''); Juego.corre = null; $('#pod').hidden = !!(AL && !AL.mio); Object.assign(j, { viva: 1, movs: L.movs, fuera: L.fuera, carreras: L.carreras, outs: L.outs, doble: L.doble }); if (hit) j.n = L.n; if (aire) j.sac = L.R.some(r => r.de === 3 && r.fin === 'home'); fin(j); };
  let esp = false;
  paso = (_, dt) => {
    if (ses !== sesion) { Diam.cierra(); Juego.corre = null; return; } const t = reloj - t0, i = t / DT, fI = j.t; let q = null; if (rec && !rec.g.visible && t > .8 && Mo.C.position.y > 3) verReceptor(true); for (const w of tiros) if (t >= w.t) q = w;
    /* en línea, lo que decide el otro llega con un chin de atraso: la jugada lo espera en cámara lenta */
    const falta = op.espera?.(t, L); if (falta) { ritmo = falta > 1 ? .02 : .18; esp = true; } else if (esp) { esp = false; ritmo = 1; }
    /* bola */
    if (q) { const u = (t - q.t) / q.dur; if (u < 1) { b.position.lerpVectors(q.de, q.a, u); b.position.y += 4 * u * (1 - u) * Math.min(4, q.dur * q.dur * 1.3); b.visible = true; } else { if (!q.llego) { q.llego = 1; Son.mascota(); Fx.polvo(BASES[q.base], 6, .8); } q.rc?.mano('L', b.position); } }
    else if (t >= fI) { if (!agarro) { agarro = true; Son.mascota(); if (aire) op.alAire?.(); } const w = tiros[0]; Fildeo.lleva = [f, w && t > w.t - .55 ? 'R' : 'L']; }
    else { const a = Math.min(i | 0, pts.length - 1), e = Math.min(a + 1, pts.length - 1); b.position.lerpVectors(pts[a], pts[e], clamp(i - a)); b.rotation.x -= dt * 30; if (tr.bote > 0 && i > tr.bote && !bi) { bi = true; Son.bote(); Fx.polvo(pts[tr.bote], 7, .8, Math.hypot(pts[tr.bote].x, pts[tr.bote].z) > 46 ? '#76805a' : '#a07a58'); } if (tr.muro > 0 && i > tr.muro && !muro) { muro = true; Son.bote(1); } }
    const dc = Mo.C.position.distanceTo(b.position); b.scale.setScalar(corte ? 1.15 : Math.max(1.3, dc * (q || agarro ? .05 : .068))); if (!agarro && !q && b.visible && Fx.sube(b.position)) Fx.estela(true, b.position, '#ffffff', .9, .06, .45); else Fx.estela(false);
    /* defensa: el de la bola la busca y tira; los demás cubren las bases */
    const rea = j.f ? .38 : .62, D_ = V(meta.x - fi.x, 0, meta.z - fi.z).length(), lleg = Math.max(rea + .15, fI - (j.aire && j.p.y > 1.25 ? .25 : .12));
    if (t >= rea && t < fI + .5 || agarro) { const u = clamp((t - rea) / (lleg - rea)), v = D_ / (lleg - rea) * (u < .7 ? 1.18 : 1.18 * (1 - u) / .3); f.g.position.lerpVectors(fi, meta, u < .7 ? u * 1.176 : 1 - 1.96 * (1 - u) * (1 - u)); if (t < fI + .3) Fildeo.guante(f, j.p, t, fI, t > fI ? fI : null); const w = tiros.find(w => w.quien === f); if (w && t > w.t - .40) { girar(f, Math.atan2(w.a.x - f.g.position.x, w.a.z - f.g.position.z), dt, 16); if (t < w.t + .5) f.anim('tira', { mezcla: .12 }); else f.anim('listo', { ciclo: true, mezcla: .4 }); } else if (t > fI - Pel.ev(cl + '.toca')) { girar(f, Math.atan2(-f.g.position.x, -f.g.position.z), dt, 13); if (f.act !== cl && f.act !== 'armado' && f.act !== 'tira') f.anim(cl, { t: Math.max(0, Pel.ev(cl + '.toca') - (fI - t)), mezcla: .18 }); else if (f.act === cl && f.t > Pel.dur(cl) - .2) f.anim(w ? 'armado' : 'parado', { ciclo: true, mezcla: .25 }); } else if (v > .8 && u < 1) { girar(f, Math.atan2(meta.x - fi.x, meta.z - fi.z), dt); marcha(f, Math.max(2.4, v)); } else { girar(f, Math.atan2(b.position.x - f.g.position.x, b.position.z - f.g.position.z), dt); f.anim('listo', { ciclo: true }); } }
    for (let n = 0; n < campo.length; n++) { const m = campo[n]; if (m === f) continue; const bs = [1, 2, 3].find(a => cubreB(a)[0] === m || tiros.some(w => w.base === a && w.rc === m)), w = tiros.filter(w => w.rc === m).pop(), mia = tiros.find(w => w.quien === m); if (bs && t > .3 && !(m === pit && bs === 1 && !w)) { const B = BASES[bs], ox = clamp(b.position.x - B.x, -1, 1) * .4, oz = clamp(b.position.z - B.z, -1, 1) * .4; if (ir(m, B.x + ox, B.z + oz, 6.4, dt)) { const fa = w ? w.t + w.dur - t : 9; if (mia && t > mia.t - .40 && t < mia.t + .5) { girar(m, Math.atan2(mia.a.x - m.g.position.x, mia.a.z - m.g.position.z), dt, 16); m.anim('tira', { mezcla: .1 }); } else { girar(m, Math.atan2(b.position.x - m.g.position.x, b.position.z - m.g.position.z), dt, 12); const e = L.ev.find(e => e.a === bs && e.k !== 'carrera' && Math.abs(e.t - (w ? w.t + w.dur : 0)) < .8), tag = e && !e.f; if (w && fa < .34 && fa > -.7) { if (tag ? fa < .10 : true) m.anim(tag ? 'toque' : 'estira', { t: tag ? 0 : clamp(.36 - fa, 0, .36), mezcla: .1 }); } else if (!['estira', 'toque'].includes(m.act) || fa < -1) m.anim('listo', { ciclo: true, mezcla: .25 }); } } continue; }
      if (t > .45 && n > 4 && t < 3.4) { const h = V(j.p.x - m.casa.x, 0, j.p.z - m.casa.z), d = h.length(); if (d > 14) { h.divideScalar(d); ir(m, m.casa.x + h.x * Math.min(16, d - 10), m.casa.z + h.z * Math.min(16, d - 10), 4.6, dt); continue; } } if (m === pit) { const la = /^lanza/.test(pit.act); if (la && pit.t > Pel.dur(pit.act) - .3) pit.anim('parado', { ciclo: true, mezcla: .5 }); if (!la) girar(m, Math.atan2(b.position.x - m.g.position.x, b.position.z - m.g.position.z), dt, 4); continue; } girar(m, Math.atan2(b.position.x - m.g.position.x, b.position.z - m.g.position.z), dt, 5); m.anim('listo', { ciclo: true }); }
    const wh = tiros.find(w => w.base === 4); if (rec && wh && t > wh.t - .3) { rec.g.position.lerp(_v.set(.25, 0, .3), 1 - Math.exp(-8 * dt)); girar(rec, Math.atan2(wh.de.x - rec.g.position.x, wh.de.z - rec.g.position.z), dt, 12); const fa = wh.t + wh.dur - t; if (fa < .10 && fa > -.8) rec.anim('toque', { mezcla: .08 }); else rec.anim('listo', { ciclo: true, mezcla: .2 }); }
    /* corredores y bateador, cada uno donde dice el reloj */
    if (aire && t < Remate.SIGUE + .1) void 0; if (t > Remate.SIGUE && !ret) { ret = true; soltarBate(j); yo.mira = null; yo.puno = [.45, .45]; yo.sale = { o: yo.g.position.clone(), k: 0 }; }
    for (const c of todos) { const r = RL(c), m = c.m; if (!r || c === CB && !ret) continue; const s = S(r, t), s0 = c.s ?? s, v = Math.abs(s - s0) * 27.4 / Math.max(.001, dt); c.s = s;
      if (r.fin === 'out' && t > r.tf + (c.des ? 1.5 : .5) && r.X < 4) { if (c.des) { if (!c.des.hecho) { asienta(m); c.des.hecho = 1; } } ir(m, m.g.position.x < 6 ? -13 : 13, -6, 2.3, dt); continue; } if (r.fin === 'out' && t > r.tf && !c.des) { m.anim('parado', { ciclo: true, mezcla: .4 }); continue; } if (c.des) { if (seDesliza(c, m, dt)) continue; if (!esDesl(m)) { if (r.fin === 'home' && t > r.tf + .8) ir(m, -7, 5, 3, dt); else m.anim('parado', { ciclo: true, mezcla: .3 }); } else if (m.t > Pel.dur(m.act) - .1) { asienta(m); c.des = { hecho: 1, t0: -99, P0: m.g.position.clone(), d: V(), extra: 0, polvo: 1e9 }; m.anim('parado', { ciclo: true, mezcla: .3 }); } continue; }
      const X = r.meta, tA = r.fin ? r.tf : t + (X - s) * 27.4 / r.v, w = tiros.find(w => w.base === X), fz = X > 1 && s < X && w && Math.abs(w.t + w.dur - tA) < .9 && tA - t < .64 && (X - s) * 27.4 > 1.1 && r.dir > 0 && m !== yo || X > 1 && s < X && w && m === yo && Math.abs(w.t + w.dur - tA) < .9 && tA - t < .64 && (X - s) * 27.4 > 1.1;
      if (fz) { ruta(X - .0001, X, _v); c.des = desliza(m, _v.copy(BASES[X])); continue; }
      if (s >= 4) { ir(m, -8, 5, 3, dt); continue; }
      if (v > .3) { if (!m.sale) m.sale = { o: m.g.position.clone().sub(ruta(s, X, V())), k: 0 }; correr(m, Math.min(s, 3.9999), Math.max(X, Math.ceil(s)), dt, Math.max(2.4, v)); }
      else if (aire && t < fI + .1 && c !== CB) { if (ir(m, BASES[r.de].x, BASES[r.de].z, 3.2, dt)) { girar(m, Math.atan2(b.position.x - m.g.position.x, b.position.z - m.g.position.z), dt, 6); m.anim('listo', { ciclo: true, mezcla: .3 }); } m.sale = null; }
      else if (c === CB && hit && t > r.sal + 1) { if (!c.llego) { c.llego = 1; if (X > 1) Fx.polvo(m.g.position, 10, 1); } girar(m, Math.atan2(Mo.C.position.x - m.g.position.x, Mo.C.position.z - m.g.position.z), dt, 5); op.mio ? Momento.base(m, r.fin === 'out' ? 0 : X, j) : m.anim('parado', { ciclo: true, mezcla: .3 }); }
      else if (s > r.de + .3 || t > 1) { girar(m, Math.atan2(b.position.x - m.g.position.x, b.position.z - m.g.position.z), dt, 4); m.anim('parado', { ciclo: true, mezcla: .3 }); } }
    if (aire && ret) { if (t < fI + .2 && c0 < .9) { c0 += 6 / 27.4 * dt; correr(yo, c0, 1, dt, 6); } else yo.anim('parado', { ciclo: true, mezcla: .4 }); }
    /* lo que va pasando */
    for (const e of L.ev) { const k = `${e.k}${e.de}${e.a ?? e.n}`; if (t < e.t || vistos.has(k)) continue; vistos.add(k); const cerca = e.a > 1 && Math.abs(e.m) < 1 || e.a === 4 && e.k === 'out';
      if (e.k === 'carrera') op.alCarrera?.(e.n, e.de); else if (e.k === 'out') { if (ampB === e.a) amp.anim('sacado', { mezcla: .1 }); op.alOut?.(e, L); } else { if (ampB === e.a && cerca) amp.anim('quieto', { mezcla: .1 }); op.alBase?.(e, cerca, L); } }
    /* la jugada apretada se ve de cerca y despacio */
    const pr = L.ev.find(e => e.k !== 'carrera' && e.a > 1 && !(e.f && e.a === 2 && rod && L.doble) && Math.abs(e.m) < .75 && t > e.t - .85 && t < e.t + 1.1); if (pr && !corte) { ponAmp(pr.a); camBase(pr.a); } else if (corte && !pr && t > corte.t + 2 && L.fin - t > 1.2) { corte = null; Cam.k = 0; }
    if (!esp) { const ap = L.ev.find(e => e.k !== 'carrera' && e.a > 1 && Math.abs(e.m) < .34 && t > e.t - .30 - Math.max(0, e.m > 0 ? 0 : 0) && t < e.t + .16); ritmo = ap ? .40 : 1; }
    /* el doble play lo haces tú */
    if (Q && Q.n < 2) { const id = idQ(Q.n); if (id !== null && Q.tap[Q.n] === null) { const g = Q.n ? BASES[2].clone().setY(1.2) : V(j.p.x, Math.max(.3, j.p.y), j.p.z); if (t > id - .62 && t < id + .2) Capa.aro(g, 1 + Math.max(0, id - t) / .62 * 1.9, '', ''); if (t > id + .2) { Q.tap[Q.n] = .10; op.def[Q.n] = .10; op.alDef?.(Q.n, .10); recalcula(); Capa.aro(null); Q.n++; } } else if (id === null && t > fI + 1.2) Q.n = 2; if (Q.n > 1) { UI.nota(''); if ((Ajustes.tdob | 0) < 9) { Ajustes.tdob = (Ajustes.tdob | 0) + 1; pon('batazo-ajustes', Ajustes); } } }
    /* el diamante */
    const bp = b.position, bd = Math.hypot(bp.x, bp.z) < 47 ? [Diam.C.x + bp.x / 19.4 * 96 * Diam.u, Diam.C.y + (bp.z + 19.4) / 19.4 * 84 * Diam.u] : null; Diam.pinta(L.R.map(r => ({ de: r.de, s: S(r, t), fin: r.fin && t >= r.tf ? r.fin : null })), bd);
    if (op.mio && (oPin < 0 || t > oPin)) { oPin = t + .10; const O = Corre.opciones(L, j, op, t); cerrado = L.fin - t < .95 && !O.some(o => o.va); Diam.bases(cerrado ? [] : O, nv); if (cerrado) UI.nota(''); }
    /* cámara */
    const lej = Math.hypot(bp.x, bp.z), fl = clamp(lej / 62); cBola.lerp(bp, 1 - Math.exp(-9 * dt)); const w0 = tiros[0];
    if (corte) Cam.va_(corte.p, corte.q, 30, 2.4);
    else if (hit && t > L.fin - 1.35 && RL(CB).est === 'base' && RL(CB).fin !== 'out') { if (!camK) { camK = 1; const y = yo.g.position, h = V(y.x, 0, y.z + 19.4).normalize(); Cam.vista = 0; Cam.vx = 0; Cam.corte(V(y.x - h.x * 5.2 + 1.2, 1.35, y.z - h.z * 5.2 + 1.2), V(y.x, 1.12, y.z), 21); yo.mira = Mo.C.position; Tele.enfoca(5.2, 1.3, 1.3); Est.foco(y, 3.2); Est.animo = Math.max(Est.animo, 1); } }
    else if (tv && t < .2) { /* deja ver el contacto antes de cortar */ }
    else { Cam.vista = 0; if (tv) { tv = 0; Cam.vx = 0; Cam.corte(V(cBola.x * .4, 5, 11), V(cBola.x * .9, cBola.y * .8 + .3, cBola.z - 3), 24); verReceptor(false); } Cam.va_(V(cBola.x * .5, lerp(4.2, 17, fl) + Math.max(0, cBola.y - 12) * .35, lerp(10.6, cBola.z * .52 + 13, fl)), V(cBola.x * .93, cBola.y * .78 + .3, cBola.z * .97 - 3), lerp(24, 19.5, fl) * lerp(1, j.f > 4 ? .56 : .74, smooth((t - fI + 1.5) / 1.3) * (w0 ? 1 - smooth((t - w0.t + .2) / .7) : 1)), t < .5 ? 5 : 3.6); Est.foco(V(cBola.x * .9, 0, cBola.z * .9), lerp(14, 24, fl)); }
    if (t > L.fin && !esp) acaba();
  };
  /* el que va por la bola se coloca un poco detrás de ella */
  const fi = f.g.position.clone(), cl = Fildeo.escoge(j.p.y, j.aire, Fildeo.lado(f, fi, j.p)), meta = Fildeo.sitio(f, cl, j.p); let c0 = .05; f.ini = fi;
});
addEventListener('keydown', e => { const c = Juego.corre; if (!c || UI.pausa || e.repeat || e.ctrlKey || e.metaKey || e.altKey) return; const k = Tecla.C[e.code], X = { w: 2, a: 3, s: 4, 2: 2, 3: 3, 4: 4 }[k]; if (X) { e.preventDefault(); e.stopPropagation(); c.orden(X); } }, true);

/* ---------- Lo que se dice y se lee mientras corren ---------- */
Corre.dice = (j, antes, mio, ses, marca) => { // mio: el que batea eres tú
  const car = n => Cab.cambio(...antes, n), hit = j.tipo === 'hit', bien = v => v === mio ? Son.grito(.7) : Son.uy(); let vino = false;
  if (hit) luego(Math.min(1500, (j.t || 1.5) * 800), ses, () => { bien(true); Est.animo = 1.3; Cab.hit({ ...j, n: Corre.modo() === 'yo' && mio ? 1 : j.n, carreras: 0 }, ''); UI.canto(mio ? '¡Palo de hit!' : 'Sencillo', ''); });
  return {
    alAire: () => { UI.canto('¡Out!', 'La atraparon'); Cab.out({ ...j, sac: false, doble: false }, j.tr); if (!mio) Son.grito(.5); },
    alCarrera: n => { const q = car(n); marca?.(n); bien(true); UI.canto(n > 1 ? `¡Entran ${n}!` : '¡Entra una!', mio ? `Remolcas ${n}` : '', mio ? 'oro' : ''); Son.cola(q === 'alante' ? 'alante' : q || 'entra1', { dura: 3 }); },
    alOut: (e, L) => { const dos = L.ev.filter(x => x.k === 'out' && x.t <= e.t + .001).length > 1; bien(false);
      if (j.tipo === 'rodado' && dos) { UI.canto('¡Doble matanza!', mio ? '' : 'Dos outs con un batazo', mio ? '' : 'oro'); Son.habla(['matanza', ...(Math.random() < .6 ? ['c_matanza'] : [])], { dura: 4 }); if (!mio) Est.animo = 1.6; return; }
      if (e.a === 1) { UI.canto('¡Out en primera!', ''); if (!L.doble) { Son.habla('rodado', { dura: 3 }); if (Math.random() < .4) Son.cola('c_rodado', { dura: 3 }); } return; }
      UI.canto('¡Out!', e.a === 4 ? 'Lo sacaron en el plato' : e.f ? `Forzado en ${NB[e.a]}` : `Lo cogieron en ${NB[e.a]}`); if (e.f) { if (!L.doble) Son.habla('d_out2', { dura: 2 }); } else { Son.habla(e.a === 4 ? 'k_out4' : 'k_out', { dura: 4 }); if (Math.random() < .6) Son.cola(mio ? 'c_k_out' : 'c_brazo', { dura: 4 }); } },
    alBase: (e, cerca) => { if (!e.de && hit && e.a > 1 && (e.a > 2 || !vino)) { vino = true; if (!cerca || e.a !== 4) UI.canto(['', '', '¡Doblete!', '¡Triple!'][e.a] || '', ''); if (Corre.modo() === 'yo' && mio) Son.cola(e.a === 2 ? 'doble' : 'triple', { dura: 3 }); } if (cerca) { if (e.a < 4) UI.canto('¡Quieto!', `En ${NB[e.a]}, por ${Math.max(.02, Math.abs(e.m)).toFixed(2)} s`); Son.habla(e.a === 4 ? 'k_quieto4' : 'r_llega', { dura: 3 }); bien(true); if (Math.random() < .5) Son.cola('c_k_ok', { dura: 4 }); } },
  };
};

/* ---------- Robarse un jonrón: correr a la pared, brincar a tiempo y sacar el guante por encima ---------- */
const Pared = {
  BR: .42, q: null, // BR: del brinco a lo más alto
  de(tr, vf = 8.3) { // si a esa bola le llega alguien: quién, dónde, a qué altura y cuándo
    if (!tr.hr || tr.cruce < 40) return null; const p = tr.pts[tr.cruce], M = Est.muro(), T = tr.cruce * DT, ps = F.puestos(); if (p.y > Math.min(M + 1.0, 4.05)) return null; let k = 0, d = 1e9; for (let i = 5; i < 8; i++) { const q = Math.hypot(p.x - ps[i][0], p.z - ps[i][1]); if (q < d) { d = q; k = i; } }
    return d > (T - .92) * vf + 1.1 ? null : // tiene que llegar antes del brinco
      { f: k, T, p: p.clone(), dif: clamp((p.y - M - .1) / .9) };
  },
  saca(j, bases, outs) { Object.assign(j, { tipo: 'elevado', robo: 1, viva: 1, n: 0, outs: 1, aire: true, linea: false, doble: false, fuera: [], movs: [], carreras: 0, sac: false, tiros: [] }); if (bases[3] && outs < 2) { j.movs = [[3, 4]]; j.carreras = 1; j.sac = true; } return j; }, // la cogió: es out, y el de tercera anota en pisicorre
  busca(i) { // un batazo que se vaya por poquito, cerca de tu puesto
    const ps = F.puestos()[i], a0 = Math.atan2(ps[0], -ps[1]) / RAD, M = Est.muro(); for (let k = 0; k < 40; k++) { const la = rnd(25, 38), yaw = a0 + rnd(-13, 13), y = Math.min(M + rnd(.16, .92), 3.95); let lo = 26, hi = 52, tr = null; for (let q = 0; q < 15; q++) { const v = (lo + hi) / 2, t = F.trayecto(v, la, yaw, V(0, .9, 0)); if (t.hr && t.pts[t.cruce].y > y) hi = v; else lo = v; if (t.hr) tr = t; } const rb = tr && this.de(tr, 7.6); if (rb && rb.f === i && rb.dif < .92 && Math.hypot(rb.p.x - ps[0], rb.p.z - ps[1]) > 7) return this.q = { tr, rb }; } return null;
  },
  // o: { tr, rb, f, qte (brincas tú), ok (lo decide la jugada), mio (el del guante eres tú), espera, alDef, ses, scene }
  juega(o) { return new Promise(fin => {
    Fildeo.arma(); Tele.nitido(); const { tr, rb, f, ses } = o, T = rb.T, P = rb.p, pts = tr.pts, b = Fx.bola, t0 = reloj, ang = Math.atan2(P.x, -P.z), dir = V(Math.sin(ang), 0, -Math.cos(ang)), a = Math.atan2(dir.x, dir.z), lat = V(Math.cos(a), 0, -Math.sin(a)), E = V(P.x, 0, P.z).addScaledVector(lat, -.12 * f.g.scale.x).addScaledVector(dir, -.50), ini = f.g.position.clone(), id = T - Pared.BR, alza = P.y - 3.18;
    let tap = null, ok = o.qte ? null : o.ok, cam = 0, salto = null, cae = false, sono = {}, sal = o.qte && o.scene ? 1.0 : .42, ya = 0, tFin = 99, esp = false, vista = 0; const una = (k, g) => { if (!sono[k]) { sono[k] = 1; g(); } }, al = Mo.w < Mo.h, cB = V().copy(b.position); f.alcance = null; Fx.zona.visible = false; $('#pod').hidden = true; b.visible = true; // sal: cuándo arranca a correr
    const D0 = Math.hypot(E.x - ini.x, E.z - ini.z), vN = Math.max(o.vf || 8.7, (D0 - 1.0) / Math.max(.6, T - .92)); if (o.qte) { toque = () => { const t = reloj - t0; if (t < .12) return; if (o.scene && t < id - .60) { if (!ya) { ya = 1; sal = Math.min(sal, Math.max(t + .08, .30)); Son.toca('clic', .5); UI.nota(''); Fx.marca(true, V(E.x, 0, E.z), 1.1, '#ffffff'); } return; } if (tap !== null || t < id - .60) return; tap = t; brinca(t); }; if ((Ajustes.tpared | 0) < 4) UI.nota(o.scene ? Control.usa ? `¡Esa se va! Corre con ${Control.l(0)}` : Tecla.pc ? '¡Esa se va! Corre con espacio' : '¡Esa se va! Toca para correr a la pared' : ''); }
    Juego.pared = { get id() { return id; }, get t() { return reloj - t0; }, tira: () => toque?.({}) };
    const llego = t => { const v = t < sal ? 0 : Math.min(D0, (t - sal) * vN * (1 - .22 * Math.exp(-(t - sal) / .3))); return v; };
    const brinca = t => { salto = t; const e = Math.abs(t - id), falta = D0 - llego(t + .1), kg = o.kg || Dif.d().g || 1; UI.nota(''); Capa.aro(null); Son.abanico(); ok = falta < 1.4 && (e < .085 * kg || e < .17 * kg && Math.random() < .85 - rb.dif * .5); UI.pitch(falta >= 1.4 ? 'No llegaste a la pared' : e < .085 * kg ? '¡A tiempo!' : t < id ? 'Brincaste temprano' : 'Brincaste tarde'); if ((Ajustes.tpared | 0) < 9) { Ajustes.tpared = (Ajustes.tpared | 0) + 1; pon('batazo-ajustes', Ajustes); } o.alDef?.(ok); };
    const cierra = () => { ritmo = 1; Tele.nitido(); toque = null; f.alcance = null; f.g.position.y = 0; Fx.estela(false); b.visible = false; Fildeo.lleva = null; Fx.marca(false); Capa.aro(null); UI.nota(''); Juego.pared = null; paso = o.scene ? () => {} : null; if (!o.scene) $('#pod').hidden = !!(AL && !AL.mio); fin(!!ok); };
    paso = (_, dt) => {
      if (ses !== sesion) { Juego.pared = null; Capa.limpia(); fin(null); paso = null; return; } const t = reloj - t0, i = t / DT;
      const fl_ = o.espera?.(t); if (fl_) { ritmo = fl_ > 1 ? .02 : .15; esp = true; } else if (esp) { esp = false; ritmo = 1; } if (!o.qte && o.ok !== undefined) ok = o.ok;
      if (salto === null && !o.qte && t >= id) { salto = t; Son.abanico(); } if (o.qte && tap === null && t > T + .02) { tap = 99; ok = false; o.alDef?.(false); }
      /* la bola */
      const cog = ok && t >= T; if (cog) { una('coge', () => { Son.mascota(); Est.animo = 1.8; o.mio ? Son.grito(1) : Son.uy(); Fx.chispas(b.position, 10, ['#fff', '#ffd23f'], 3, 3); Control.vibra(.6, .9, 260); try { navigator.vibrate?.([30, 40, 60]); } catch {} luego(620, ses, () => UI.canto(o.mio ? '¡Te la robaste!' : '¡Se la robó!', o.mio ? 'Le quitaste el jonrón' : 'Te quitaron el jonrón', o.mio ? 'oro bajo' : 'bajo')); Son.habla(['robo_hr', 'c_robo_hr'], { dura: 6 }); tFin = T + 3.1; }); Fildeo.lleva = [f, 'L']; }
      else { const a = Math.min(i | 0, pts.length - 1), e = Math.min(a + 1, pts.length - 1); b.position.lerpVectors(pts[a], pts[e], clamp(i - a)); b.rotation.x -= dt * 26; if (t > T + .02) una('fue', () => { if (ok === false || ok === undefined || ok === null) { tFin = T + 1.6; o.alFuera?.(); Est.animo = 1.6; } }); if (t > T + .5) b.visible = false; }
      const dc = Mo.C.position.distanceTo(b.position); b.scale.setScalar(cog ? 1.15 : clamp(dc * (vista ? .045 : .066), 1.2, 9)); if (!cog && b.visible && b.position.y > Fx.ALTA) Fx.estela(true, b.position, '#ffcf3a', vista ? 1.1 : 2.0, vista ? .06 : .09, .8); else Fx.estela(false);
      /* el jardinero */
      if (salto === null || t < salto) { const s = llego(t), v = t < sal || s >= D0 - .02 ? 0 : vN; f.g.position.lerpVectors(ini, E, D0 ? s / D0 : 1); f.g.position.y = 0; if (v) { girar(f, Math.atan2(E.x - ini.x, E.z - ini.z), dt, 12); marcha(f, v); f.mira = b.position; } else if (t < sal) { girar(f, Math.atan2(b.position.x - ini.x, b.position.z - ini.z), dt); if (!(f.act === 'alerta' && f.t < .62)) f.anim('listo', { ciclo: true }); } else { girar(f, a, dt, 8); f.mira = b.position; f.anim('debajo', { ciclo: true, mezcla: .25 }); } }
      else { const q = t - salto + .10; una('sube', () => { ini.copy(f.g.position); }); const k = smooth(clamp((t - salto) / .26)); f.g.position.set(lerp(ini.x, E.x, k), 0, lerp(ini.z, E.z, k)); if (q < 1.2) girar(f, a, dt, 16); if (f.act !== 'trepa' && f.act !== 'ensena' && f.act !== 'parado') f.anim('trepa', { t: .10, mezcla: .08 }); const h = q < .13 ? 0 : q < .52 ? Math.sin((q - .13) / .39 * Math.PI / 2) : q < .95 ? Math.cos((q - .52) / .43 * Math.PI / 2) : 0; f.g.position.y = Math.max(-.3, alza + (ok ? 0 : -.16)) * h; f.mira = null; if (q > .95) una('cae', () => { Son.toca('flojo', .5, { vel: .6 }); Fx.polvo(f.g.position, 7, .8, '#76805a'); });
        if (ok && t < T + .3) Fildeo.guante(f, P, t, T, t > T ? T : null); else f.alcance = null; if (q > 1.40) { girar(f, a + Math.PI, dt, 7); if (ok) { if (f.act !== 'ensena' && f.act !== 'parado') f.anim('ensena', { mezcla: .3 }); else if (f.act === 'ensena' && f.t > Pel.dur('ensena') - .1) f.anim('parado', { ciclo: true, mezcla: .4 }); } else f.anim('parado', { ciclo: true, mezcla: .4 }); } }
      for (const m of campo) if (m !== f && m.g.visible && m !== pit) girar(m, Math.atan2(b.position.x - m.g.position.x, b.position.z - m.g.position.z), dt, 4);
      if (yo?.g.visible && !o.scene) { const ad = Adios.es(yo), cP = ad ? 'adios' : 'perreo'; if (t > (ad ? Adios.DESDE : Remate.SIGUE) && yo.act !== 'admira' && yo.act !== cP) { yo.anim(cP, { t: 0, mezcla: ad ? .12 : .3 }); yo.puno = [1, ad ? .2 : .35]; } if (yo.act === cP) { yo.mira = b.position; const ve = Pel.ev(cP + '.mira') + .3; if (yo.t > ve) { yo.vel = 0; yo.t = ve + Math.sin(t * 2.4) * .06; } } }
      /* el aro del brinco */
      if (o.qte && salto === null && t > id - .70 && t < T) { Capa.aro(P, 1 + Math.max(0, id - t) / .70 * 1.9, 'lance', '¡Brinca!'); if (av()) UI.nota(Control.usa ? `${Control.l(0)} cuando el aro se cierre` : Tecla.pc ? 'Espacio cuando el aro se cierre' : 'Toca cuando el aro se cierre'); } else if (salto !== null) Capa.aro(null); if (o.scene && ya && t > 1.4) Fx.marca(false);
      /* despacio cuando va llegando */
      if (!esp) ritmo = salto !== null && t < T + .10 ? .42 : o.qte && t > id - .5 && salto === null ? .72 : 1;
      /* cámara: con la bola hasta que se ve que va para la pared; de ahí, pegada al jardinero */
      const desde = o.scene ? Math.max(1.0, T - 3.0) : T - 1.9; if (t > desde) { const u = smooth(clamp((t - desde) / (T - desde))), s = P.x > 0 ? -1 : 1, d = al ? 7.4 : 5.6, p = V(E.x - dir.x * lerp(d + 2.4, d, u) + lat.x * 2.3 * s, lerp(1.9, 1.25, u), E.z - dir.z * lerp(d + 2.4, d, u) + lat.z * 2.3 * s), g = V(lerp(f.g.position.x, E.x, u), lerp(1.7, t > T + .5 ? 1.35 : 2.5, u), lerp(f.g.position.z, E.z, u)); if (!vista) { vista = 1; Cam.vista = 0; Cam.vx = 0; Cam.corte(p, g, al ? 34 : 38); verReceptor(true); } else Cam.va_(p, g, t > T + 1.3 && ok ? 25 : al ? 34 : 38, t > T + .5 ? 3 : 7); Est.foco(V(E.x, 0, E.z), 7); }
      else if (o.scene) { Cam.va_(Cam.p, V(Cam.m.x, lerp(.8, 6, smooth(t / 1.0)), Cam.m.z), Cam.f, 3); }
      else { cB.lerp(b.position, 1 - Math.exp(-9 * dt)); const fl = clamp(Math.hypot(cB.x, cB.z) / 62); Cam.vista = 0; if (AL && !AL.mio && !cam) { cam = 1; Cam.vx = 0; Cam.corte(V(cB.x * .4, 5, 11), V(cB.x * .9, cB.y * .8 + .3, cB.z - 3), 24); verReceptor(false); } Cam.va_(V(cB.x * .5, lerp(4.2, 17, fl) + Math.max(0, cB.y - 12) * .35, lerp(10.6, cB.z * .52 + 13, fl)), V(cB.x * .93, cB.y * .78 + .3, cB.z * .97 - 3), lerp(24, 19.5, fl), t < .5 ? 5 : 3.6); Est.foco(V(cB.x * .9, 0, cB.z * .9), lerp(14, 24, fl)); }
      if (t > tFin) cierra();
    };
    const av = () => (Ajustes.tpared | 0) < 5; if (o.scene) Fx.marca(true, V(E.x, 0, E.z), 1.1, '#ffd21a'); void cae; void llego;
  }); },
};
addEventListener('keydown', e => { if ((Juego.pared || Juego.corre?.op.qte) && e.code === 'Space' && !UI.pausa && !e.repeat) { e.preventDefault(); e.stopPropagation(); toque?.({}); } }, true); // el brinco y el doble play también con el espacio
