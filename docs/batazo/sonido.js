// Sonido: narrador y comentarista, público, cantos de cada equipo, música y golpes. Todo se baja después del primer toque.
const Son = {
  ctx: null, ix: null, buf: {}, lazos: {}, hablando: 0, modo: 'menu', eq: 'licey', proxCanto: 0, vozNodo: null,
  abrir() {
    if (this.ctx) { if (this.ctx.state !== 'running') this.ctx.resume().catch(() => {}); return; } const A = window.AudioContext || window.webkitAudioContext; if (!A) return; const c = this.ctx = new A();
    const lim = c.createDynamicsCompressor(); lim.threshold.value = -9; lim.knee.value = 8; lim.ratio.value = 8; lim.attack.value = .003; lim.release.value = .16; this.m = c.createGain(); lim.connect(this.m).connect(c.destination); const bus = v => { const g = c.createGain(); g.gain.value = v; g.connect(lim); return g; }; this.b = { voz: bus(1), fx: bus(1), gente: bus(1), mus: bus(1) };
    const s = c.createBufferSource(); s.buffer = c.createBuffer(1, 1, 22050); s.connect(c.destination); s.start(); this.ajusta(); c.resume?.().catch(() => {}); this.cargar(); setInterval(() => this.latido(), 500);
  },
  async traer(n) { return this.buf[n] || (this.buf[n] = (async () => { const r = await fetch(conVer(`audio/${n}.mp3`)); if (!r.ok) throw new Error(n); const a = await r.arrayBuffer(); return await new Promise((ok, no) => { const p = this.ctx.decodeAudioData(a, ok, no); p?.then?.(ok, no); }); })().catch(e => { delete this.buf[n]; throw e; })); },
  async cargar() { try { this.ix = await (await fetch(conVer('audio/sonidos.json'))).json(); this.golpes = await this.traer('golpes'); this.ambiente(this.modo, this.quien); if (this.espera) { const e = this.espera; this.espera = null; if (performance.now() - e[1] < 4000) this.habla(...e[0]); } await this.bulto('voz'); await this.bulto('voz2'); } catch (e) { console.warn('sonido', e); } },
  ajusta() { if (!this.ctx) return; const t = this.ctx.currentTime, A = Ajustes; this.m.gain.setTargetAtTime(A.son ? .95 : 0, t, .05); this.b.voz.gain.setTargetAtTime(A.voz ? 1 : 0, t, .05); this.b.mus.gain.setTargetAtTime(A.mus ? 1 : 0, t, .1); },
  fondo(oculto) { if (!this.ctx) return; oculto ? this.ctx.suspend?.().catch(() => {}) : this.ctx.resume?.().catch(() => {}); },
  toca(n, vol = 1, { vel = 1, t = 0, bus = 'fx' } = {}) { const c = this.ctx, d = this.ix?.golpes[n]; if (!c || !d || !this.golpes) return null; const s = c.createBufferSource(), g = c.createGain(); s.buffer = this.golpes; s.playbackRate.value = vel; g.gain.value = vol; s.connect(g).connect(this.b[bus]); s.start(c.currentTime + t, d[0], d[1]); return { s, g }; },
  async lazo(n, vol, { bus = 'gente', seda = 1.2, filtro = 0, de = n } = {}) { // enciende, ajusta o apaga un sonido continuo
    const c = this.ctx; if (!c) return; let L = this.lazos[n]; if (!L) { if (!vol) return; L = this.lazos[n] = { vol }; try { const b = await this.traer(de); if (!L.vol) { delete this.lazos[n]; return; } const s = c.createBufferSource(), [a, z] = this.ix.lazos[de]; s.buffer = b; s.loop = true; s.loopStart = a; s.loopEnd = z; L.s = s; L.g = c.createGain(); L.g.gain.value = 0; let u = s; if (filtro) { const f = c.createBiquadFilter(); f.type = 'lowpass'; f.frequency.value = filtro; s.connect(f); u = f; } u.connect(L.g).connect(this.b[bus]); s.start(0, a + (bus === 'gente' && n.length < 7 ? Math.random() * (z - a) : 0)); vol = L.vol; } catch { delete this.lazos[n]; return; } }
    L.vol = vol; if (!L.g) return; L.g.gain.cancelScheduledValues(c.currentTime); L.g.gain.setTargetAtTime(vol, c.currentTime, seda / 3); if (!vol) { delete this.lazos[n]; try { L.s.stop(c.currentTime + seda * 1.6); } catch {} }
  },
  ambiente(modo, eq) { // menu, juego o barrio
    this.modo = modo; this.quien = eq; if (!this.ctx || !this.ix) return; const j = modo === 'juego', b = modo === 'barrio', me = modo === 'menu'; this.lazo('amb', j ? .62 : me ? .10 : 0); this.lazo('barrio', b ? .8 : 0); this.lazo('menu', me ? .42 : 0, { bus: 'mus' }); this.lazo('colmado', b ? .17 : 0, { bus: 'mus', filtro: 640, de: 'menu' }); // la bocina del colmado, de lejos
    if (!j) { this.lazo('merengue', 0); this.callaCanto(); } this.proxCanto = this.ctx.currentTime + 9;
  },
  entre(v) { if (this.modo === 'juego') { this.lazo('merengue', v ? .30 : 0, { bus: 'mus', seda: v ? .8 : 1.4 }); if (v) this.callaCanto(); else if (this.ctx) this.proxCanto = Math.min(this.proxCanto, this.ctx.currentTime + 5 + Math.random() * 6); } },
  callaCanto() { if (this.canto_) { this.lazo(this.canto_, 0, { seda: .8 }); const n = this.canto_; this.canto_ = null; setTimeout(() => { if (!this.lazos[n] && this.canto_ !== n) delete this.buf[n]; }, 60000); } },
  latido() { const c = this.ctx; if (!c || !this.ix || this.modo !== 'juego' || !this.quien || this.lazos.merengue) return; const t = c.currentTime; if (this.canto_) { if (t > this.finCanto) { this.callaCanto(); this.proxCanto = t + 14 + Math.random() * 16; } } else if (t > this.proxCanto && t > this.hablando) { const n = 'c_' + (this.quien.id === 'rd' ? 'dominicana' : this.quien.id); if (!this.ix.lazos[n]) return; this.canto_ = n; this.finCanto = t + 9 + Math.random() * 8; this.lazo(n, .62, { seda: 1.5 }); } },
  // ---------- La cabina: una fila de frases, una detrás de otra ----------
  ULT: {}, fila: [], bultos: {}, hechas: new Map(), voz_: 0, reloj_: 0,
  bulto(n) { return this.bultos[n] || (this.bultos[n] = fetch(conVer(`audio/${n}.mp3`)).then(r => { if (!r.ok) throw Error(n); return r.arrayBuffer(); }).catch(e => { delete this.bultos[n]; throw e; })); }, // las frases viajan juntas en pocos archivos y cada una se abre cuando toca
  frase(c) { const k = c.k; let p = this.hechas.get(k); if (p) { this.hechas.delete(k); this.hechas.set(k, p); return p; } p = this.bulto(c.a).then(b => new Promise((ok, no) => { const q = this.ctx.decodeAudioData(c.n ? b.slice(c.i, c.i + c.n) : b.slice(0), ok, no); q?.catch?.(no); })); p.catch(() => this.hechas.delete(k)); this.hechas.set(k, p); if (this.hechas.size > 34) this.hechas.delete(this.hechas.keys().next().value); return p; },
  elige(ev) { // una de las formas de decirlo, sin repetir la última
    if (typeof ev !== 'string') return ev; const L = this.ix?.voz?.[ev]; if (!L) return null; let i = Math.floor(Math.random() * L.length); if (L.length > 1 && i === this.ULT[ev]) i = (i + 1) % L.length; this.ULT[ev] = i; const [a, ini, n, d] = L[i]; return { a: this.ix.archivos[a], i: ini, n, d, k: ev + i, v: ev[1] === '_' ? 1 : 1.08 };
  },
  // corta: calla lo que se esté diciendo. dura: segundos que la frase aguanta en la fila antes de perder la gracia
  habla(lista, { corta = true, dura = 5, pausa = .12, espera = 0 } = {}) {
    const c = this.ctx; if (!c || !Ajustes.voz) return; if (!this.ix) { this.espera = [[lista, { corta, dura, pausa, espera }], performance.now()]; return; } const t = c.currentTime;
    if (corta) { this.fila.length = 0; if (this.abriendo || this.hablando - t > .4) { this.voz_++; this.calla(); } }
    if (espera) this.hablando = Math.max(this.hablando, t + espera);
    for (const e of [lista].flat()) { const f = this.elige(e); if (f) { this.fila.push({ ...f, hasta: t + dura + this.fila.reduce((s, x) => s + x.d, 0) + Math.max(0, this.hablando - t), pausa }); this.frase(f).catch(() => {}); } }
    this.avanza();
  },
  async parlante(n) { // el locutor del estadio, por las bocinas, debajo de la transmisión
    const c = this.ctx; if (!c || !Ajustes.voz || !this.ix) return; try { const b = await this.frase({ a: 'n/' + n, k: 'n' + n }), s = c.createBufferSource(), g = c.createGain(); s.buffer = b; g.gain.value = .85; s.connect(g).connect(this.b.gente); s.start(); } catch {}
  },
  calla() { const c = this.ctx, v = this.vozNodo; if (v) try { v.g.gain.setTargetAtTime(0, c.currentTime, .035); v.s.stop(c.currentTime + .2); } catch {} this.vozNodo = null; this.hablando = 0; },
  silencio() { this.voz_++; this.fila.length = 0; if (this.ctx) this.calla(); },
  async avanza() {
    const c = this.ctx; if (this.abriendo) return; clearTimeout(this.reloj_); const falta = this.hablando - c.currentTime; if (!this.fila.length) return; if (falta > .03) { this.reloj_ = setTimeout(() => this.avanza(), falta * 1000 + 8); return; }
    const f = this.fila.shift(), n = this.voz_; if (c.currentTime > f.hasta) return this.avanza(); let b; this.abriendo = true; try { b = await this.frase(f); } catch { b = null; } this.abriendo = false; if (!b || n !== this.voz_ || c.currentTime > f.hasta + 1.5) return this.avanza();
    const t = c.currentTime + .015, d = b.duration, s = c.createBufferSource(), g = c.createGain(); s.buffer = b; g.gain.value = f.v; s.connect(g).connect(this.b.voz); s.start(t); this.vozNodo = { s, g }; this.hablando = t + d + f.pausa;
    for (const [k, v] of [['gente', .56], ['mus', .42]]) { if (k === 'mus' && !Ajustes.mus) continue; const G_ = this.b[k].gain; G_.cancelScheduledValues(t); G_.setTargetAtTime(v, t, .07); G_.setTargetAtTime(1, t + d + .1, .4); } this.avanza();
  },
  di(ev) { this.habla([ev]); }, cola(ev, o) { this.habla([ev].flat(), { corta: false, dura: 3, ...o }); }, // cola: cuando termine lo que se está diciendo
  frasesDuelo() { if (this.ctx && this.ix) this.bulto('voz3').catch(() => {}); }, // las del juego en línea se bajan solo si hacen falta
  grito(v) { if (v > .85) { this.toca('jonron', 1, { bus: 'gente' }); setTimeout(() => this.toca('hit', .6, { bus: 'gente', vel: .94 }), 1500); setTimeout(() => this.toca('jonron', .55, { bus: 'gente', vel: .97 }), 2700); } else if (v > .6) this.toca('hit', .9, { bus: 'gente', vel: .95 + Math.random() * .1 }); else this.toca('aplauso', .3 + v * .5, { bus: 'gente' }); }, uy() { this.toca('uy', .75, { bus: 'gente', vel: .95 + Math.random() * .1 }); },
  batazo(q) { if (!this.golpes) return this.seco(); this.toca(q > .8 ? 'bate' : q > .45 ? 'bate2' : 'flojo', .75 + q * .35, { vel: .94 + Math.random() * .1 }); }, mascota() { this.toca('mascota', .8, { vel: .92 + Math.random() * .16 }); }, abanico() { this.toca('abanico', .5, { vel: 1.05 }); }, bote(v = .5) { this.toca('bote', v, { vel: .9 + Math.random() * .3 }); }, clic() { this.toca('clic', .5); },
  seco() { const c = this.ctx; if (!c) return; const o = c.createOscillator(), g = c.createGain(), t = c.currentTime; o.type = 'triangle'; o.frequency.setValueAtTime(1100, t); o.frequency.exponentialRampToValueAtTime(200, t + .1); g.gain.setValueAtTime(.6, t); g.gain.exponentialRampToValueAtTime(.001, t + .12); o.connect(g).connect(this.b.fx); o.start(t); o.stop(t + .13); },
};
