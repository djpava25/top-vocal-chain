// Duelo en línea: tres entradas entre dos personas. Uno lanza y el otro batea. El derbi en línea está en derbilinea.js y el ranked en ranked.js.
// El teléfono del que batea calcula la jugada; el del que lanza la repite igual y al mismo tiempo.
const DAT = { pod: 72, con: 80, vel: 62, ojo: 66 }, DNV = 1, DVEL = 7 + 62 * .021, ENTR = 3, CUENTA = 15; // todos batean igual: gana el que lo haga mejor
const LANZA = { Recta: 94, Sinker: 92, Slider: 87, Cambio: 84, Curva: 79 }, FRASES = ['¡Dímelo!', '¡Buena esa!', '¡Tablazo!', 'Eso fue suerte', '¡Te tengo!', 'Quiero revancha'];
const MODOS = { partido: ['Partido', 'Tres entradas. Uno lanza, el otro batea, y cambian de lado.'], derbi: ['Derbi de jonrones', 'Los dos batean a la misma vez, un minuto cada uno. Gana el que más la bote.'], ranked: ['Ranked', 'Un partido de tres entradas, por puntos.'] }, modoDe = m => MODOS[m] ? m : 'partido';
const clon = o => JSON.parse(JSON.stringify(o)), ent_ = (v, a, b) => Math.min(b, Math.max(a, Math.floor(Number(v) || 0))), num_ = (v, a, b) => clamp(Number(v) || 0, a, b);

/* ---------- Tu pelotero para jugar en línea, tu récord y nombres limpios ---------- */
let LIN = null; const lin = () => { if (!LIN) { LIN = Object.assign({ yo: null, eq: null, g: 0, p: 0, tb: 0, tl: 0 }, lee('batazo-linea')); LIN.yo = caraNueva(LIN.yo); } return LIN; }, guardaLin = () => { pon('batazo-linea', lin()); Cuenta.toca(); }, miPerfil = () => G?.yo || lin().yo;
const FEAS = new Set('puta puto putas putos mierda coño mamaguevo mamahuevo mamaguebo mamawebo mamañema mamanema mmg singa singao singar singando maricon marica maricones pendejo pendeja culo culos culero verga pinga nazi hitler fuck fucker shit bitch nigger nigga pene tetas sexo violador'.split(' '));
const decente = n => { const l = n.toLowerCase(), p = l.normalize('NFD').replace(/[\u0300-\u036f]/g, ''), j = p.replace(/[^a-z0-9]/g, ''); return [l, p].some(t => t.split(/[^a-zñáéíóú]+/).some(w => FEAS.has(w))) || /mama[gh]uev|hijo?u?e?de?put|jueput/.test(j) || /\d{5,}/.test(j) ? 'El Rival' : n; };
const aspecto = y_ => { const y = caraNueva(y_); return { nombre: decente(String(y?.nombre || 'El Prospecto').replace(/[<>]/g, '').trim().slice(0, 18) || 'El Prospecto'), num: ent_(y?.num, 0, 99), ...(y?.piel === undefined || y.piel === null ? {} : { piel: ent_(y.piel, 0, 4) }), cara: ent_(y?.cara, 0, 11), barba: ent_(y?.barba, 0, 3), bate: ent_(y?.bate, 0, 5), ...(y?.bt ? { bt: ent_(y.bt, 0, 10) } : {}), ...Prot.copia(y), ...Perreo.copia(y), ...Zap.copia(y), ...Cr.copia(y), ...(y?.rit ? { rit: ent_(y.rit, 0, 6) } : {}), ...(y?.des ? { des: ent_(y.des, 0, 2) } : {}), cv: 2, ...Object.fromEntries(['zurdo', 'medias', 'trenzas', 'lentes', 'cadena'].map(k => [k, y?.[k] ? 1 : 0])) }; };
const corto = n => n.split(/\s+/)[0].length > 2 ? n.split(/\s+/)[0].slice(0, 12) : n.slice(0, 12);
// Los nueve bates de un equipo: tu pelotero abre y los demás salen siempre iguales para ese equipo
const NUMS = [0, 12, 34, 8, 21, 55, 3, 16, 41];
const alineacion = p => Array.from({ length: 9 }, (_, i) => { if (!i) return { ...p.yo }; const e = p.eq, h = (i * 7 + e * 5) % 11; return { nombre: APELL[(i * 2 + e * 3) % 20], num: NUMS[i] + e, cara: (i * 5 + e * 3) % 11, bate: h % 3 ? 0 : 1, bt: [0, 3, 0, 5, 1, 10, 7, 2, 6, 0, 8][h], barba: [0, 1, 2, 3, 0, 1, 0, 2, 3, 0, 1][h], medias: h % 2, ...Prot.azar(h + i * 3 + e), zurdo: i === 2 || i === 6 ? 1 : 0, trenzas: h === 4 ? 1 : 0, lentes: h === 7 ? 1 : 0, cadena: h % 3 === 1 ? 1 : 0 }; });

/* ---------- Reglas del duelo ---------- */
const enZona = z => Math.abs(z.x) <= ZONA.w + .04 && z.y >= ZONA.a - .04 && z.y <= ZONA.b + .04;
const Re = {
  nuevo: () => ({ k: 0, ent: 1, alta: true, outs: 0, bol: 0, str: 0, bases: [0, 0, 0, 0], ord: [0, 0], c: [0, 0], h: [0, 0], rv: [2, 2], lin: [[0], []], st: [vacio(), vacio()], fin: null }), // rv: las revisiones que le quedan a cada uno
  anota(D, b, n) { if (n) { D.c[b] += n; D.lin[b][D.ent - 1] = (D.lin[b][D.ent - 1] || 0) + n; } },
  pasa(D, r, quien) { // aplica un lanzamiento al partido
    const b = D.alta ? 0 : 1, s = D.st[b], B = D.bases; D.k++; let t = false;
    if (r.res === 'bola') { if (++D.bol > 3) { t = true; s.bb++; if (B[1]) { if (B[2]) { if (B[3]) { this.anota(D, b, 1); s.ci++; } B[3] = B[2]; } B[2] = B[1]; } B[1] = quien; } }
    else if (r.res !== 'contacto') { if (++D.str > 2) { t = true; s.k++; s.vb++; D.outs++; } }
    else if (r.j.tipo === 'foul') D.str = Math.min(2, D.str + 1);
    else {
      const j = r.j, nb = B.slice(), mv = [...j.movs].sort((a, c) => c[0] - a[0]); t = true; for (const [d] of mv) if (d) nb[d] = 0; if (j.viva) { for (const d of j.fuera) if (d) nb[d] = 0; } else if (j.doble) nb[1] = 0; for (const [d, a] of mv) if (a < 4) nb[a] = d ? B[d] : quien;
      if (!j.sac) s.vb++; if (j.tipo === 'hit' || j.tipo === 'hr') { s.h++; D.h[b]++; if (j.n === 2) s.d2++; if (j.n === 3) s.d3++; if (j.n === 4) s.hr++; }
      const vale = j.viva || D.outs + j.outs < 3 || j.tipo !== 'rodado'; D.bases = nb; D.outs += j.outs; if (vale) { this.anota(D, b, j.carreras); if (!j.doble) s.ci += j.carreras; }
    }
    if (t) { D.bol = D.str = 0; D.ord[b] = (D.ord[b] + 1) % 9; }
    if (!D.alta && D.ent >= ENTR && D.c[1] > D.c[0]) D.fin = { g: 1, nocaut: false }; else if (D.outs > 2) this.mitad(D); return D;
  },
  mitad(D) { // cambio de lado, extrainning con corredor en segunda y nocaut por diez
    const [v, c] = D.c, lejos = D.ent > 1 && Math.abs(v - c) > 9; D.outs = 0; D.bases = [0, 0, 0, 0];
    if (D.alta) { if (D.ent >= ENTR && c > v || lejos && c > v) { D.fin = { g: 1, nocaut: D.ent < ENTR }; return; } D.alta = false; D.lin[1][D.ent - 1] = 0; }
    else { if (D.ent >= ENTR && v !== c || lejos) { D.fin = { g: v > c ? 0 : 1, nocaut: D.ent < ENTR }; return; } D.alta = true; D.ent++; D.lin[0][D.ent - 1] = 0; if (D.ent > ENTR) D.rv = D.rv.map(v => v || 1); }
    if (D.ent > ENTR) { const b = D.alta ? 0 : 1; D.bases[2] = Du.orden[b][(D.ord[b] + 8) % 9].nombre; }
  },
  limpia(D) { // estado que llega del otro teléfono: solo números y nombres dentro de lo posible
    const L = (v, n, a, b) => Array.from({ length: n }, (_, i) => ent_(v?.[i], a, b)), e = ent_(D?.ent, 1, 60); return { k: ent_(D?.k, 0, 9999), ent: e, alta: !!D?.alta, outs: ent_(D?.outs, 0, 2), bol: ent_(D?.bol, 0, 3), str: ent_(D?.str, 0, 2), bases: [0, 1, 2, 3].map(i => i && D?.bases?.[i] ? String(D.bases[i]).slice(0, 18) : 0), ord: L(D?.ord, 2, 0, 8), c: L(D?.c, 2, 0, 999), h: L(D?.h, 2, 0, 999), rv: L(D?.rv || [2, 2], 2, 0, 2), lin: [0, 1].map(b => L(D?.lin?.[b], Math.min(e, ent_(D?.lin?.[b]?.length, 0, 60)), 0, 99)), st: [0, 1].map(b => Object.fromEntries(Object.keys(vacio()).map(k => [k, ent_(D?.st?.[b]?.[k], 0, 999)]))), fin: D?.fin ? { g: D.fin.g ? 1 : 0, nocaut: !!D.fin.nocaut } : null };
  },
};
// Lo que pasa con el lanzamiento z si el bateador hace el swing w, o nada
function resuelve(D, z, w, maq) {
  const b = D.alta ? 0 : 1, r = { k: D.k + 1, res: 'cantado', pod: cualSw(UI.poder) };
  if (!w) r.res = Abs.canta(z.x, z.y); else { r.a = [w.a.x, w.a.y]; r.e = w.err; r.res = w.c ? 'contacto' : 'abanico'; if (w.c) { r.c = w.c; const tr = F.trayecto(w.c.vel, w.c.la, w.c.yaw, V(z.x, z.y, 0)); r.j = F.jugada(tr, DNV, DVEL, D.bases, D.outs); const q = r.j.tipo; if (q === 'hr') r.j.rb = Pared.de(tr, 8.7) || undefined; else if (q !== 'foul' && Corre.toca(r.j, D.bases, D.outs, DVEL, !maq)) { r.j.vi = 1; r.j.so = !maq && Corre.modo() === 'yo' ? 1 : 0; } } } // vi: hay corredores que mandar o doble play que buscar. rb: se va por un chin, y se la pueden robar
  r.D = Re.pasa(clon(D), r, Du.orden[b][D.ord[b]].nombre); return r;
}
const TR = ['bote', 'cruce', 'muro'], RJ = ['foul', 'hr', 'hit', 'elevado', 'rodado'];
function envuelve(r) { const o = { ...r }; if (r.j) { const { tr, p, rb, ...j } = r.j; o.j = { ...j, p: p && [p.x, p.y, p.z], ...(rb ? { rb: { ...rb, p: [rb.p.x, rb.p.y, rb.p.z] } } : {}), tr: { bote: tr.bote, cruce: tr.cruce, muro: tr.muro, hr: tr.hr, foul: tr.foul, regla: tr.regla, dist: tr.dist } }; delete o.j.alOut; } return o; }
function desenvuelve(o, z) { // revisa lo que llegó y vuelve a dibujar el mismo batazo
  const r = { k: ent_(o.k, 0, 9999), res: ['contacto', 'abanico', 'cantado', 'bola'].includes(o.res) ? o.res : 'cantado', pod: cualSw(ent_(o.pod, 0, 2)), D: Re.limpia(o.D) }; if (Array.isArray(o.a) && (r.res === 'contacto' || r.res === 'abanico')) { r.a = [num_(o.a[0], -9, 9), num_(o.a[1], -9, 9)]; r.e = num_(o.e, -2, 1); } else if (r.res === 'contacto' || r.res === 'abanico') r.res = 'cantado';
  if (r.res === 'contacto') {
    const c = r.c = { q: num_(o.c?.q, 0, 1), vel: num_(o.c?.vel, 5, 65), la: num_(o.c?.la, -40, 85), yaw: num_(o.c?.yaw, -95, 95) }, tr = F.trayecto(c.vel, c.la, c.yaw, V(z.x, z.y, 0)), q = o.j || {}, n = tr.pts.length - 1; for (const k of TR) tr[k] = q.tr?.[k] > 0 ? Math.min(n, ent_(q.tr[k], 1, 900)) : -1; for (const k of ['hr', 'foul', 'regla']) tr[k] = !!q.tr?.[k]; tr.dist = num_(q.tr?.dist, 0, 220);
    const L = (v, a, b) => (Array.isArray(v) ? v : []).slice(0, 5).map(x => ent_(x, a, b)); r.j = { tipo: RJ.includes(q.tipo) ? q.tipo : 'foul', n: ent_(q.n, 0, 4), movs: (Array.isArray(q.movs) ? q.movs : []).slice(0, 4).map(m => [ent_(m?.[0], 0, 3), ent_(m?.[1], 1, 4)]), carreras: ent_(q.carreras, 0, 4), outs: ent_(q.outs, 0, 2), tiros: L(q.tiros, 1, 4), aire: !!q.aire, linea: !!q.linea, sac: !!q.sac, doble: !!q.doble, regla: !!q.regla, tr }; if (Array.isArray(q.az)) r.j.az = Array.from({ length: 8 }, (_, i) => num_(q.az[i], 0, 1)); if (q.vi && r.j.az && Array.isArray(q.p)) { r.j.vi = 1; r.j.so = q.so ? 1 : 0; } if (q.rb && Array.isArray(q.rb.p) && r.j.tipo === 'hr') r.j.rb = { f: ent_(q.rb.f, 5, 7), T: num_(q.rb.T, .8, 9), dif: num_(q.rb.dif, 0, 1), p: V(num_(q.rb.p[0], -160, 160), num_(q.rb.p[1], 1, 5), num_(q.rb.p[2], -160, 160)) };
    if (q.f !== undefined && Array.isArray(q.p)) Object.assign(r.j, { f: ent_(q.f, 0, 7), t: num_(q.t, .05, 16), pase: num_(q.pase, 0, 5), p: V(num_(q.p[0], -160, 160), num_(q.p[1], 0, 60), num_(q.p[2], -160, 160)) }); else r.j.tiros = []; if (r.j.tipo === 'hr' && tr.cruce < 1) tr.cruce = n;
  }
  return r;
}

/* ---------- El duelo: quién es quién, mensajes y conexión ---------- */
const Du = {
  on: false, S: null, D: null, P: [null, null], orden: [null, null], soy: 0, mesa: null, real: false, rival: 'tu rival', bz: [], oye: [], tirando: 0, vaK: 0, esp: 0, vi: 0, visto: false, nj: 0,
  pid() { try { return sessionStorage.batazoPid ||= Math.random().toString(36).slice(2, 12); } catch { return this.pid_ ||= Math.random().toString(36).slice(2, 12); } },
  // mensajes de la jugada: se guardan hasta que hagan falta
  buzon(t, d) {
    if (!this.D || !d || !(d.k > this.D.k)) return; if (t === 'va') { if (this.tirando !== d.k) return; this.vaK = d.k; } if (t === 'res' && this.vaK !== d.k) return d.j?.vi || d.j?.rb ? undefined : this.salta(d.D); if (t === 'cierre' && !this.oye.some(o => o.t === 'cierre' && o.k === d.k) && !this.viva_) return this.salta(d.D);
    if (t === 'lanza' && this.oye.some(o => o.t === 'pide')) { this.bz.push([t, d]); return cicloDuelo(); } // el otro recargó en plena revisión: ese lanzamiento se repite
    const i = this.oye.findIndex(o => o.t === t && o.k === d.k); if (i >= 0) return this.oye.splice(i, 1)[0].r(d); this.bz.push([t, d]); if (this.bz.length > 12) this.bz.shift();
  },
  jg(k) { return this.jg_?.k === k ? this.jg_ : this.jg_ = { k, ord: [], def: [], pared: undefined }; }, // lo que se decide en plena jugada, por si llega antes de que empiece
  decide(t, d) {
    if (!this.D || d?.k !== this.D.k + 1) return; const J = this.jg(d.k), c = this.viva_ ? Juego.corre : null; if (t === 'pared') { J.pared = !!d.ok; return; }
    if (t === 'corre' && Array.isArray(d.o)) { if (c) c.llega(d.o); else J.ord.push([num_(d.o[0], 0, 20), ent_(d.o[1], 2, 4), d.o[2] > 0 ? 1 : -1]); } if (t === 'def') { const i = d.i ? 1 : 0, g = num_(d.g, -.2, .2); if (c) c.defensa(i, g); else J.def[i] = g; }
  },
  oir(t, k) { if (t !== 'res') { this.esp = performance.now(); return this.oir_(t, k).then(d => { this.esp = 0; return d; }); } return this.oir_(t, k); },
  oir_(t, k) { const i = this.bz.findIndex(([a, d]) => a === t && d.k === k); return i >= 0 ? Promise.resolve(this.bz.splice(i, 1)[0][1]) : new Promise(r => this.oye.push({ t, k, r })); },
  salta(D) { this.D = Re.limpia(D); this.bz.length = 0; cicloDuelo(); }, // el otro va más adelante: se retoma desde ahí
  guarda() { if (this.real && this.D) pon('batazo-duelo', { t: Date.now(), sec: this.mesa.sec, cod: this.mesa.cod, dueno: this.mesa.dueno, modo: this.mesa.modo, pid: this.pid(), soy: this.soy, P: this.P, D: this.D }); }, olvida() { bota('batazo-duelo'); },

  async conecta(M) { // se sienta en la sala y presenta a tu pelotero
    this.cierra(); this.mesa = M; M.modo = modoDe(M.modo); this.real = M.tipo !== 'maquina'; this.nj = 0; const al = { entra: v => this.entro(v), sale: () => this.salio(), llena: () => { this.S = null; this.mesa = null; aviso('Esa sala ya está llena', 'Entraron dos personas antes que tú. Puedes retar a alguien más o buscar rival.'); }, msg: (t, d) => this.mesa === M && this.llego(t, d) };
    if (!this.real) { this.S = maquina(al); al.entra(); return true; }
    try { await Red.abrir(); if (this.mesa !== M) return false; const S = await Red.sala(M.sec, { yo: this.pid(), dueno: M.dueno, al }); if (this.mesa !== M) { S.cierra(); return false; } this.S = S; S.jugando = this.on; if (S.dentro) this.saluda(); return true; }
    catch (e) { console.warn('red', e); if (this.mesa !== M) return false; this.mesa = null; aviso('No hay conexión', 'No pudimos llegar a los servidores del juego en línea. Revisa tu internet y prueba otra vez.'); return false; }
  },
  cierra() { const S = this.S; this.S = null; this.mesa = null; S?.cierra(); }, vivo() { return !!this.S?.dentro; },
  saluda() { const M = this.mesa; if (!this.S || !M) return; this.S.manda('hola', { v: 4, yo: aspecto(miPerfil()), rec: [lin().g, lin().p] }); Zap.ensena(this); Cr.ensena(this); if (DL.on) DL.saluda(); else if (this.on || M.vuelve) this.S.manda('estado', { D: this.D, on: this.on }); else this.dime(); },
  dime() { const M = this.mesa; this.S?.manda('mesa', { eq: M.eq, listo: M.listo, mo: M.modo, ...(M.modo === 'ranked' ? { rk: Rk.tarjeta() } : {}) }); }, // cómo vas en la sala
  entro(era) { const M = this.mesa; if (!M) return; M.entro = performance.now(); this.saluda(); if (this.on && !DL.on && era && !this.miTurno()) cicloDuelo(); }, // si recargó, el que lanza escoge de nuevo
  salio() { const M = this.mesa; if (!M) return; if (DL.on) return DL.salio(); if (this.on) { if (!this.D.fin) this.acaba(this.soy, 'salio'); else { M.otro = null; pintaFin(); } return; } M.otro = null; M.listo = false; if (M.tipo === 'azar') { const mo = M.modo; aviso(`${this.rival} se fue`, 'Tu rival salió de la sala antes de empezar.', 'Buscar otro', () => buscaRival(mo)); this.cierra(); } else verMesa(); },
  miTurno() { return (this.D.alta ? 0 : 1) === this.soy; },
  llego(t, d) {
    const M = this.mesa;
    if (DL.on && 'dya dhr dfin'.includes(t)) DL.llego(t, d);
    else if (t === 'hola') { if (d?.v !== 4) { this.cierra(); return aviso('Versiones distintas', 'Tu rival tiene otra versión del juego. Recarguen los dos la página y vuelvan a entrar.'); } const yo_ = aspecto(d.yo), o = M.otro; if (Zap.premio(yo_.zap)) delete yo_.zap; if (o?.yo?.zx) yo_.zx = o.yo.zx; yo_.aj = 1; if (o?.yo?.ve) yo_.ve = o.yo.ve; // un premio o la V solo se le ven cuando se comprueban
      M.otro = { eq: null, listo: false, ...o, yo: yo_, rec: [ent_(d.rec?.[0], 0, 9999), ent_(d.rec?.[1], 0, 9999)] }; this.rival = corto(yo_.nombre); if (!this.on && !M.vuelve) { if (!o) { Son.toca('aplauso', .7, { bus: 'gente' }); if (this.real) Son.di('rival'); } verMesa(); } }
    else if (t === 'zap') Zap.mira(this, d); else if (t === 'cre') Cr.mirale(this, d);
    else if (t === 'mesa' && M.otro && !this.on) { M.otro.eq = Number.isInteger(d?.eq) ? ent_(d.eq, 0, 5) : null; M.otro.listo = !!d?.listo && M.otro.eq !== null; if (d?.rk) M.otro.rk = Rk.lee_(d.rk); if (!M.dueno && M.tipo === 'amigo' && modoDe(d?.mo) !== M.modo) { M.modo = modoDe(d?.mo); if (M.listo) { M.listo = false; this.dime(); } } if (M.eq !== null && M.eq === M.otro.eq && !M.dueno) { M.eq = null; M.listo = false; M.choque = true; this.dime(); } verMesa(); this.arranca(); }
    else if (t === 'empieza' && !M.dueno && M.otro && d?.eqs) { const eqs = [ent_(d.eqs[0], 0, 5), ent_(d.eqs[1], 0, 5)], casa = d.casa ? 1 : 0; if (d.mo === 'derbi') { M.modo = 'derbi'; DL.empieza(eqs, casa); } else this.empieza(eqs, casa, d.rk); }
    else if (t === 'pacto') Rk.firmo(d);
    else if (t === 'estado' && !DL.on) { const D = d?.D && Re.limpia(d.D); if (M.vuelve) { if (!d?.on) { this.cierra(); this.olvida(); Rk.pendiente(); return aviso('El partido terminó', `${this.rival} ya no está jugando este partido.`); } M.vuelve = false; if (D && D.k > this.D.k) this.D = D; this.monta(true); } else if (this.on && D && D.k > this.D.k) this.salta(D); }
    else if (t === 'rinde' && DL.on) DL.acaba(this.soy, 'rinde');
    else if (t === 'rinde' && this.on && !this.D.fin) this.acaba(this.soy, 'rinde');
    else if (t === 'frase' && FRASES[d]) dice(`${this.rival}: ${FRASES[d]}`);
    else if (t === 'otra') { M.otra = true; if (M.quiero) this.revancha(); else if (DL.on) DL.pinta(); else pintaFin(); }
    else if (t === 'lanza' || t === 'va' || t === 'res' || t === 'pide' || t === 'cierre') this.buzon(t, d);
    else if (t === 'corre' || t === 'def' || t === 'pared') this.decide(t, d);
  },
  arranca() { const M = this.mesa, o = M?.otro; if (!M?.dueno || this.on || !M.listo || !o?.listo || M.eq === o.eq) return; const casa = this.nj % 2 ? 0 : 1, eqs = casa ? [o.eq, M.eq] : [M.eq, o.eq]; if (M.modo === 'derbi') { this.S.manda('empieza', { eqs, casa, mo: 'derbi' }); return DL.empieza(eqs, casa); } const id = M.modo === 'ranked' && this.real ? (Red.codigo() + Red.codigo()).toLowerCase() : ''; this.S.manda('empieza', { eqs, casa, rk: id }); this.empieza(eqs, casa, id); }, // casa: 1 si el dueño de la sala juega en casa
  empieza(eqs, casa, id) { const M = this.mesa; this.soy = M.dueno ? casa : 1 - casa; const p = [null, null]; p[this.soy] = { yo: { ...aspecto(miPerfil()), mio: 1 }, eq: eqs[this.soy] }; p[1 - this.soy] = { yo: M.otro.yo, eq: eqs[1 - this.soy] }; this.P = p; this.D = Re.nuevo(); this.nj++; M.quiero = M.otra = false; lin().eq = p[this.soy].eq; guardaLin(); olvidaSala(); if (M.modo === 'ranked') Rk.empieza(M, id); this.monta(false); },
  async monta(sigue) {
    const [v, c] = this.P.map(p => EQ[p.eq]), D = this.D; this.orden = this.P.map(alineacion); this.on = true; this.S.jugando = true; this.visto = sigue; this.bz.length = this.oye.length = 0; this.tirando = this.vaK = 0; this.vi = performance.now(); this.fin_ = null; this.guarda(); caras = ''; clearInterval(this.tk); this.tk = setInterval(() => this.vigila(), 500);
    const ses = ++sesion; quitar(amigos); UI.vista = 'juego'; UI.panel(''); $('#sal').textContent = 'Menú'; $('#fra').hidden = !this.real; Son.gala = this.mesa.modo === 'ranked' ? 1 : 0; await irEstadio(c.est, false, c.c, colorVs(c.c, v.c), .34, [`Rumbo a ${PARQUES[c.est].c}`, PARQUES[c.est].n], '#f1f0ea', v.c); if (ses !== sesion || this.D !== D) return; Son.ambiente('juego', c); cicloDuelo();
  },
  vigila() { // conexión: aviso a los 9 segundos sin señal y partido ganado al minuto si el otro no vuelve
    if (!this.on || !this.S || this.D.fin) return UI.corte(''); if (document.hidden) { this.vi = performance.now(); return; } const aus = performance.now() - Math.max(this.S.ultimo || 0, this.vi), red = !this.real || Red.conexiones() > 0, len = this.real && this.esp ? performance.now() - Math.max(this.esp, this.vi) : 0;
    if (Rk.pac && !Rk.pac.maq && (Rk.pac.aus | 0) !== (aus > 9000 && red ? 1 : 0)) { Rk.pac.aus = aus > 9000 && red ? 1 : 0; pon('batazo-rk', Rk.pac); } if (aus < 9000) { const li = this.D.k ? 45000 : 90000; if (len < li) return UI.corte(''); const f = Math.ceil((li + 35000 - len) / 1000); return f > 0 ? UI.corte(`${this.rival} no responde`, `Si no vuelve en ${f} segundos, ganas.`) : this.acaba(this.soy, 'salio'); }
    const f = Math.max(0, Math.ceil((69000 - aus) / 1000)); if (f) return UI.corte(red ? `Se cortó la conexión con ${this.rival}` : 'Se te cayó el internet', red ? `Esperando que vuelva. Si no, ganas en ${f} segundos.` : 'Estamos tratando de reconectar.'); if (red) this.acaba(this.soy, 'salio'); else { const rk = Rk.pac && Rk.cierra(false); this.sal(); aviso('Se perdió la conexión', `No pudimos volver al partido. ${rk && !rk.no ? 'Cuenta como perdido en el ranked. ' : ''}Revisa tu internet y prueba otra vez.`); }
  },
  acaba(g, por) { this.D = { ...clon(this.D), fin: { g, por } }; cicloDuelo(); },
  revancha() { const M = this.mesa; if (!M?.otro) return; this.on = false; DL.cierra(); this.S.jugando = false; clearInterval(this.tk); AL = null; M.listo = false; M.otro.listo = false; M.quiero = M.otra = false; M.eq = this.P[this.soy].eq; M.otro.eq = this.P[1 - this.soy].eq; caras = ''; salirAlMenu(); verMesa(); this.dime(); },
  sal(rinde) { // deja el partido o la sala
    if (rinde && this.on && !(DL.on ? DL.fin : this.D.fin)) { this.S?.manda('rinde', 1); if (Rk.pac) { const x = Rk.cierra(false); if (x && !x.no) Rk.dejo = { ...x, n: this.rival, por: 'rinde' }; } } DL.cierra(); Son.gala = 0; clearInterval(this.tk); this.on = false; this.olvida(); AL = null; caras = ''; const S = this.S; this.S = null; this.mesa = null; setTimeout(() => S?.cierra(), rinde ? 900 : 0); UI.corte(''); UI.nota(''); $('#lanza').hidden = true; $('#sal').textContent = 'Pausa'; $('#fra').hidden = $('#frases').hidden = true; $('#pod').hidden = false; if (modo !== 'menu') salirAlMenu(); else { quitar(amigos); hacerYo(); }
  },
};
if (typeof document !== 'undefined') document.addEventListener('visibilitychange', () => { Du.vi = performance.now(); });

/* ---------- Un rival de la computadora que habla el mismo idioma que la sala ---------- */
function maquina(al) {
  let vivo = true, z_ = null; const di = (t, d, ms = 30) => setTimeout(() => vivo && al.msg(t, d), ms), g = () => Math.sqrt(-2 * Math.log(1 - Math.random())) * Math.cos(6.283 * Math.random());
  const lanza = (D, ms) => { const tipos = Object.keys(LANZA), tipo = Math.random() < .42 ? 'Recta' : tipos[rnd(5) | 0], dentro = Math.random() < (D.bol > 2 ? .78 : .6), a = rnd(6.283); const x = dentro ? rnd(-.27, .27) : Math.cos(a) * rnd(.36, .5), y = dentro ? rnd(.52, 1.18) : .85 + Math.sin(a) * rnd(.46, .6); z_ = { ...sueltaDe(tipo, x, y, g() * .055), k: D.k + 1 }; di('lanza', z_, ms); };
  const S = { rtt: 60, dentro: true, jugando: false, get ultimo() { return performance.now(); }, cierra() { vivo = false; }, tira: D => lanza(D, 900), manda(t, d) {
    if (t === 'hola') di('hola', { v: 4, yo: { nombre: 'La Máquina', num: 99, cara: 7, barba: 3, bate: 1, cadena: 1, medias: 1, cv: 2 }, rec: [0, 0] });
    if (t === 'mesa' && d.eq !== null) { const M = Du.mesa; if (!M.maq || M.maq === d.eq + 1) { const L = [0, 1, 2, 3, 4, 5].filter(i => i !== d.eq); M.maq = L[rnd(5) | 0] + 1; } di('mesa', { eq: M.maq - 1, listo: true }); }
    if (t === 'dya') { DL.maquina(d.r); di('dya', d, 260); } if (t === 'dfin') di('dfin', DL.maqFin(d.r), 60); if (t === 'otra' || t === 'fin' || DL.on) return; const D = Du.D;
    const pide = (z, r, st) => { const v = Abs.mide(z.x, z.y), l = st ? D.alta ? 0 : 1 : D.alta ? 1 : 0; if (r.res === (st ? 'cantado' : 'bola') && Math.abs(v) <= Abs.CERCA && D.rv[l]) di('pide', { k: r.k, si: Abs.rivalPide(v, r.res, st ? D.str > 1 : D.bol > 2, D.rv[l]) ? 1 : 0 }, 1500 + rnd(700)); };
    if (t === 'res' && z_) pide(z_, d, false);
    if (t === 'res' && d.j?.vi && d.j.tipo === 'rodado') { const g = () => [-.17, -.07, -.07, .06, .10][rnd(5) | 0]; di('def', { k: d.k, i: 0, g: g() }, d.j.t * 1000 + 300); di('def', { k: d.k, i: 1, g: g() }, d.j.t * 1000 + 1500); }
    if (t === 'res' && d.j?.rb) di('pared', { k: d.k, ok: Math.random() < .42 - d.j.rb.dif * .2 }, d.j.rb.T * 1000 - 300);
    if (t === 'lanza') { // batea: a veces se va de boca y a veces la deja pasar
      di('va', { k: d.k }); const z = d, dentro = enZona(z), lej = Math.hypot(z.x, z.y - .85), tira = Math.random() < (dentro ? .86 : clamp(.42 - (lej - .35) * 1.3, .04, .4)) + (D.str > 1 && dentro ? .1 : 0); let w = null; if (tira) { const err = g() * .06 + (LANZA[z.tipo] < 85 && Math.random() < .3 ? -.05 : 0), a = V(z.x + g() * .1, z.y + g() * .1 - .03, 0), c = F.contacto(a.x - z.x, a.y - z.y, err, DAT, DNV, false, borde(z.x, z.y)); if (c && Du.orden[D.alta ? 0 : 1][D.ord[D.alta ? 0 : 1]].zurdo) c.yaw *= -1; w = { a, c, err }; }
      const p = UI.poder; UI.poder = false; const r = resuelve(D, z, w, 1); UI.poder = p; di('res', envuelve(r), 60); pide(z, r, true);
    }
  } }; return S;
}

/* ---------- Lanzar: escoges, apuntas y sueltas cuando se cierra el aro ---------- */
// err: segundos tarde (+) o temprano (-). Mientras más exacto, más rápida y más cerca de donde apuntaste
function sueltaDe(tipo, x, y, err) {
  const q = clamp(1 - Math.abs(err) / .24), d = Math.max(0, Math.abs(err) - .035) * 2.1, a = err < 0 ? rnd(.3, 1.5) : rnd(3.5, 4.9); // temprano se queda alta y afuera; tarde se va baja
  return { tipo, x: +clamp(x - Math.cos(a) * d, -.95, .95).toFixed(3), y: +clamp(y + Math.sin(a) * d, .12, 1.95).toFixed(3), T: +(1.07 * VELT[tipo] * (1.045 - .085 * q)).toFixed(3), mph: Math.round(LANZA[tipo] - 5 + 6 * q), q: +q.toFixed(2) };
}
const limpiaZ = z => ({ k: ent_(z.k, 0, 9999), tipo: LANZA[z.tipo] ? z.tipo : 'Recta', x: num_(z.x, -.95, .95), y: num_(z.y, .1, 1.95), T: num_(z.T, .9, 1.5), mph: ent_(z.mph, 60, 110), q: num_(z.q, 0, 1) });
/* ---------- Un lanzamiento visto desde cada lado ---------- */
const marcaDuelo = (D = Du.D) => { const E = Du.P.map(p => EQ[p.eq]), b = D.alta ? 0 : 1, q = Du.orden[b][D.ord[b]], s = D.st[b]; UI.marcador([[E[0], D.c[0], Cr.de(Du.P[0].yo)], [E[1], D.c[1], Cr.de(Du.P[1].yo)]], D, D.bol, D.str); Abs.marca(D.rv); pizarraJuego({ E, R: D.c, lin: D.lin, hits: D.h, outs: D.outs, c: E[b].c, quien: `#${q.num} ${q.nombre}`, ve: Cr.de(q), txt: `${E[b].ap.toUpperCase()}: ${s.h} DE ${s.vb}${s.hr ? ` · ${s.hr} HR` : ''}` }, D.bol, D.str); };
async function bateoEnLinea(ses) {
  const D = Du.D, k = D.k + 1; if (Du.nuevo) { Du.nuevo = false; Momento.rapido(Du.orden[D.alta ? 0 : 1][D.ord[D.alta ? 0 : 1]]); } const ti = setTimeout(() => ses === sesion && UI.nota(`${Du.rival} escoge su lanzamiento`), 1500); Du.S?.tira?.(D); const z = limpiaZ(await Du.oir('lanza', k)); clearTimeout(ti); if (ses !== sesion) return; UI.nota('');
  Du.S.manda('va', { k }); let R = null; const manda = w => { if (!R) { R = resuelve(D, z, w); Du.S.manda('res', envuelve(R)); } };
  await lanzamiento(DNV, false, { dado: z, at: DAT, k: [D.bol, D.str], alSwing: manda, alPasar: () => { manda(null); if (Juego.prox) Juego.prox.canto = R.res; } }); if (ses !== sesion) return; await cuenta(ses, R, z, true);
}
async function lanzoEnLinea(ses) {
  const D = Du.D, k = D.k + 1; camLanza(false); const z = await elegir(ses); if (ses !== sesion) return; z.k = k; Du.tirando = k; Du.S.manda('lanza', z);
  const ti = setTimeout(() => ses === sesion && UI.nota(`Esperando a ${Du.rival}`), 1600); await Du.oir('va', k); clearTimeout(ti); if (ses !== sesion) return; UI.nota(''); let R = null; Du.oir('res', k).then(d => { R = desenvuelve(d, z); });
  await espera(130); if (ses !== sesion) return; await lanzamiento(DNV, false, { dado: z, at: DAT, remoto: () => R }); if (ses !== sesion) return; await cuenta(ses, R, z, false);
}
// Canta el resultado en los dos teléfonos. mia: soy el que batea
async function cuenta(ses, R, z, mia) {
  await Abs.linea(ses, R, z, mia); if (ses !== sesion) return; let D = R.D; const D0 = Du.D, turno = D.ord[D0.alta ? 0 : 1] !== D0.ord[D0.alta ? 0 : 1], ya = () => { Du.D = D; Du.guarda(); }, W = F.ventana(DAT, DNV, R.pod) * borde(z.x, z.y), lee_ = R.e === undefined ? '' : Math.abs(R.e) < W * .28 ? 'Tiempo perfecto' : R.e < 0 ? 'Temprano' : 'Tarde', bien = v => v ? Son.grito(.7) : Son.uy(); UI.pitch(`${z.tipo} a ${z.mph} mph`);
  if (R.res === 'contacto') {
    const c = R.c, j = R.j, tr = j.tr, pies = Math.round(tr.dist * 3.28); $('#lanza').hidden = true; UI.pitch(`${mia ? lee_ + ' · ' : ''}${Math.round(c.vel * 2.237)} mph · ${Math.round(c.la)}°`); if (c.q > .6) Son.grito(.4);
    const antes = D0.alta ? D0.c : [D0.c[1], D0.c[0]]; if (j.tipo === 'foul') { UI.canto('Foul', ''); Cab.lance('foul', D0.bol, D.str, D0.str); }
    const viva = !!j.vi && j.tipo !== 'foul', rb = j.tipo === 'hr' && j.rb, k = R.k, J = Du.jg(k), cruza = () => { Cab.jonron(j.carreras, Cab.cambio(...antes, j.carreras)); UI.canto(j.carreras === 4 ? '¡Grand slam!' : '¡Se fue!', `Jonrón de ${pies} pies`, 'oro'); Son.grito(1); Fx.fuegos(AL.local ? 7 : 3, [[AL.e.c, '#fff'], ['#ffd23f', '#fff6e0']]); }; if (j.tipo === 'hr') { const q = AL?.mio ? miPerfil() : Du.P?.[1 - Du.soy]?.yo; j.per = Tele.elige(q?.perreo); j.q = Du.orden[D0.alta ? 0 : 1][D0.ord[D0.alta ? 0 : 1]]; Perreo.prepara(j, q); Cab.larga(tr.cruce * DT, ses); if (!rb) luego(tr.cruce * DT * 1000 + 60, ses, cruza); }
    if (j.tipo === 'elevado' && tr.dist > 88 && !j.linea) Cab.larga(j.t, ses);
    if (j.tipo === 'hit' && !viva) luego(Math.min(1500, (j.t || 1.5) * 800), ses, () => { bien(mia); Est.animo = 1.3; Cab.hit(j, Cab.cambio(...antes, j.carreras)); UI.canto(j.regla ? '¡Doble por regla!' : ['', '¡Palo de hit!', '¡Doblete!', '¡Triple!'][j.n], j.carreras ? mia ? `Remolcas ${j.carreras}` : j.carreras > 1 ? `Entran ${j.carreras}` : 'Entra una' : ''); });
    j.alOut = () => { if (j.tipo === 'elevado') { UI.canto(j.linea ? '¡Out de línea!' : '¡Out!', j.sac ? 'Elevado de sacrificio: entra una' : 'La atraparon'); } else UI.canto(j.doble ? '¡Doble matanza!' : '¡Out en primera!', ''); Cab.out(j, tr); if (!mia) Son.grito(.5); };
    if (viva || rb) { // los dos teléfonos juegan la misma jugada: el que batea manda a los corredores, el que lanza hace el doble play o brinca en la pared
      const nom = Du.orden[D0.alta ? 0 : 1][D0.ord[D0.alta ? 0 : 1]].nombre, ini = performance.now(), tarde = s => performance.now() - ini > s * 1000 + 6500; Du.viva_ = true;
      if (viva) { const dp = j.tipo === 'rodado' && D0.bases[1] && D0.outs < 2, falta = (t, L) => { if (!dp || tarde(L.fin)) return 0; if (J.def[0] === undefined) return t > j.t + .60 ? 2 : t > j.t + .46 ? 1 : 0; const w = L.tiros[0]; return J.def[1] === undefined && w?.a === 2 ? t > w.t1 + .38 ? 2 : t > w.t1 + .26 ? 1 : 0 : 0; };
        await Corre.juega(j, { ...Corre.dice(j, antes, mia, ses, n => { const c = D0.c.slice(); c[D0.alta ? 0 : 1] += n; marcaDuelo({ ...D0, c }); }), ses, bases: D0.bases, outs: D0.outs, vb: DVEL, solo: !!j.so, mio: mia, qte: !mia, ord: J.ord, def: J.def, eq: AL.e, alOrden: o => Du.S?.manda('corre', { k, o }), alDef: (i, g) => Du.S?.manda('def', { k, i, g }), espera: mia ? falta : null }); }
      else { const o = { tr, rb, f: campo[rb.f], ses, mio: !mia, alFuera: cruza, kg: 1.1 }; if (mia) o.espera = t => { o.ok = J.pared; return J.pared !== undefined || tarde(rb.T) ? 0 : t > rb.T - .06 ? 2 : t > rb.T - .34 ? 1 : 0; }; else { o.qte = true; o.alDef = ok => Du.S?.manda('pared', { k, ok }); } const ok = await Pared.juega(o); if (ses !== sesion) return; if (ok) Pared.saca(j, D0.bases, D0.outs); }
      if (ses !== sesion) return; const Q = ['tipo', 'n', 'movs', 'fuera', 'carreras', 'outs', 'doble', 'sac', 'robo', 'viva'];
      if (mia || !Du.real) { D = Re.pasa(clon(D0), R, nom); if (mia) Du.S?.manda('cierre', { k, D, j: Object.fromEntries(Q.map(q => [q, j[q]])) }); } else { const f = await Du.oir('cierre', k); if (ses !== sesion) return; D = Re.limpia(f.D); if (f.j) { j.tipo = RJ.includes(f.j.tipo) ? f.j.tipo : j.tipo; j.n = ent_(f.j.n, 0, 4); j.carreras = ent_(f.j.carreras, 0, 4); } } Du.viva_ = false;
    } else await animarJugada(j, DVEL); if (ses !== sesion) return; ya(); Du.repone = true; if (D.ent === D0.ent && D.alta === D0.alta || D.fin) marcaDuelo({ ...D, ord: D0.ord }); if (j.tipo === 'hr') { UI.pitch(''); await Tele.perreo(j, ses, j.per); if (ses !== sesion) return; await celebrarHR(j); if (ses !== sesion) return; } return;
  }
  const bola = R.res === 'bola', K = !bola && turno, BB = bola && turno;
  if (BB) { UI.canto('Base por bolas', mia ? '¡Buen ojo!' : ''); R.cambio || Cab.boleto(D.c[0] + D.c[1] > D0.c[0] + D0.c[1]); } else if (bola) { if (!R.dicho) { UI.canto('Bola', ''); Cab.lance('bola', D.bol, D.str); } } else if (K || !R.dicho) { UI.canto(K ? '¡Ponchado!' : 'Strike', R.res === 'abanico' ? Math.abs(R.e) <= W ? mia ? Pci.lejos() : 'Abanicó' : lee_ : 'Sin tirarle'); if (K && R.cambio) void 0; else if (K) Cab.ponche(mia ? 'ponche' : R.res === 'cantado' ? 'mirando' : 'ponchaste'); else Cab.lance(R.res, D.bol, D.str); }
  if (K) { yo.anim('parado', { ciclo: true, mezcla: .5 }); bien(!mia); } const D1 = turno ? { ...D0, bol: Math.min(3, D0.bol), str: K ? 2 : D0.str, outs: Math.min(3, D0.outs + (K ? 1 : 0)) } : D; marcaDuelo(D1); ya(); if (turno) Du.repone = true; await espera(turno ? 1700 : 900);
}
/* ---------- El partido entero ---------- */
async function cicloDuelo() {
  const ses = ++sesion; let clave = ''; Du.oye.length = 0; toque = null; paso = null; ritmo = 1; esperas.length = 0; UI.nota(''); $('#canto').className = ''; $('#cintillo').hidden = true;
  for (;;) {
    const D = Du.D; if (D.fin) return terminarDuelo(); Du.guarda(); const b = D.alta ? 0 : 1, mia = b === Du.soy, c = D.ent + '/' + b;
    if (c !== clave) { clave = c; await montaMitad(ses, b, mia); if (ses !== sesion) return; Du.repone = true; }
    if (Du.repone) { Du.repone = false; const q = Du.orden[b][D.ord[b]]; hacerYo(q, AL.e, AL.local); $('#lanza').hidden = mia; reponer(D.bases); marcaDuelo(); if (Cr.de(q) && !D.bol && !D.str && Du.vr !== D.ent + '/' + b) { Du.vr = D.ent + '/' + b; Cr.rotulo(q, AL.e, ses); } Du.nuevo = !D.bol && !D.str; if (!D.bol && !D.str) { UI.pitch(`Batea #${q.num} ${q.nombre}`); if (rnd() < .55) Son.parlante(+q.num || 0); } }
    await (mia ? bateoEnLinea : lanzoEnLinea)(ses); if (ses !== sesion) return;
  }
}
async function montaMitad(ses, b, mia) {
  const D = Du.D, e = EQ[Du.P[b].eq], r = EQ[Du.P[1 - b].eq], lado_ = `${D.ent > ENTR ? 'Extra: ' : ''}${D.alta ? 'alta' : 'baja'} del ${D.ent}`; AL = { e, local: b === 1, mio: mia, orden: Du.orden[b] }; modo = 'juego'; UI.vista = 'juego'; $('#lanza').hidden = true; $('#pod').hidden = !mia; $('#hud').className = mia ? '' : 'lanza'; quitar(amigos); hacerRival(r, b === 0); hacerYo(Du.orden[b][D.ord[b]], e, b === 1); prepara(); UI.tema(EQ[Du.P[Du.soy].eq]);
  if (!Du.visto) { Du.visto = true; const [v, c] = Du.P; pizarraJuego({ E: Du.P.map(p => EQ[p.eq]), R: D.c, lin: D.lin, hits: D.h, outs: 0, c: e.c, quien: 'Duelo en línea', txt: 'TRES ENTRADAS' }, 0, 0); const rk_ = Du.mesa?.modo === 'ranked'; UI.presentaDuelo(v, c, PARQUES[EQ[c.eq].est], rk_ && [Rk.yo()?.p ?? 0, Du.mesa.otro?.rk?.p]); Son.habla([...(rk_ ? ['rk_abre'] : [Du.real ? 'duelo' : 'noche', 'en_' + EQ[c.eq].est]), 'vis_' + EQ[v.eq].id, 'loc_' + EQ[c.eq].id], { dura: 7 }); await vuelo({}); UI.presenta(null); if (ses !== sesion) return; marcaDuelo(); }
  else if (D.k) { reponer(D.bases); marcaDuelo(); Son.entre(true); const [v, c] = D.c, mi = D.c[Du.soy], su = D.c[1 - Du.soy]; UI.panel(`<h2>${mia ? 'Te toca batear' : 'Te toca lanzar'}</h2><p class="info">${mi === su ? `Empate a ${mi}` : `${mi > su ? 'Vas ganando' : 'Vas perdiendo'} ${Math.max(v, c)}-${Math.min(v, c)}`} · ${lado_}</p>${UI.tabla(Du.P.map(p => EQ[p.eq]), D.c, D.lin, D.h, ENTR)}<button class="seg" id="ok">Seguir</button>`, 'abajo tarjeta'); await new Promise(s => { $('#ok').onclick = () => { Son.clic(); s(); }; espera(3600).then(s); }); UI.panel(''); $('#hud').hidden = false; Son.entre(false); if (ses !== sesion) return; }
  if (mia ? !lin().tb && !G?.tuto || Pci.falta() : !lin().tl) { if (mia) await UI.tutorial(); else await UI.boton(`<h2>Cómo se lanza</h2><ol class="pasos"><li><b>Escoge el lanzamiento${Control.usa ? ' con su botón' : ''}.</b> Cada uno tiene su velocidad y su quiebre.</li><li><b>${Control.usa ? 'Apunta con la palanca izquierda' : Tecla.pc ? 'Apunta con el ratón' : 'Desliza el dedo para apuntar'}.</b> Las esquinas son más difíciles de batear.</li><li><b>${Control.usa ? 'Dale otra vez al mismo botón' : Tecla.pc ? 'Dale un clic' : 'Suelta el dedo'}</b> y el medidor empieza a subir. ${Control.usa || Tecla.pc ? 'Dale' : 'Toca'} otra vez cuando llegue a la marca dorada. Mientras más exacto, mejor sale.</li></ol>`, 'Entendido'); if (ses !== sesion) return; lin()[mia ? 'tb' : 'tl'] = 1; guardaLin(); }
  UI.canto(mia ? '¡A batear!' : '¡A lanzar!', lado_[0].toUpperCase() + lado_.slice(1)); Son.habla(D.ent > ENTR && D.alta ? 'extra' : mia ? 'turno' : 'lanzas'); if (!mia) { pintaBlanco(); $('#bateador').hidden = $('#brazo').hidden = true; $('#reloj').hidden = false; $('#lanza').hidden = false; }
}
function terminarDuelo() {
  sesion++; const D = Du.D, gano = D.fin.g === Du.soy, e = EQ[Du.P[Du.soy].eq], por = D.fin.por; Du.olvida(); clearInterval(Du.tk); UI.corte(''); UI.nota(''); $('#frases').hidden = $('#lanza').hidden = true; $('#hud').hidden = true;
  if (!Du.fin_) { Du.fin_ = { pts: 0 }; if (Du.real && (D.k > 5 || !por)) { lin()[gano ? 'g' : 'p']++; guardaLin(); if (G) { Du.fin_.pts = gano ? 6 : 3; G.yo.pts += Du.fin_.pts; guardar(); } } if (Du.mesa?.modo === 'ranked') { const x = Du.fin_.rk = Rk.cierra(gano); if (x && !x.no) { const a = Rk.rango(x.a), b = Rk.rango(x.b); if (a.n !== b.n) luego(2600, sesion, () => Son.cola(x.b > x.a ? 'rk_sube' : 'rk_baja', { dura: 4 })); } } }
  Fx.limpia(); limpiarCampo(); AL = null; modo = 'final'; UI.vista = 'fin'; hacerYo(miPerfil(), e, Du.soy === 1); ponMenu(); yo.lleva = false; yo.puno = [.4, .4]; yo.anim(gano ? 'celebra' : 'parado', { ciclo: true, mezcla: 0 }); camMenu(true); paso = null; if (gano) { Son.grito(.9); Est.animo = 4; Fx.fuegos(6, [[e.c, '#fff'], ['#ffd23f', '#fff6e0']]); } Cab.final(gano, false, false, e, EQ[Du.P[1 - Du.soy].eq]); if (!Du.real || !Du.vivo()) { if (Du.mesa) Du.mesa.otra = !Du.real; } pintaFin();
}
function pintaFin() {
  if (UI.vista !== 'fin' || !Du.D?.fin) return; const D = Du.D, M = Du.mesa, f = D.fin, gano = f.g === Du.soy, s = D.st[Du.soy], o = D.st[1 - Du.soy], esta = f.por !== 'salio' && Du.vivo() && M?.otro, [a, b] = [Math.max(...D.c), Math.min(...D.c)];
  UI.panel(`<h2>${f.por ? gano ? '¡Ganaste!' : 'Te rendiste' : gano ? `¡Ganaste ${a}-${b}!` : `Perdiste ${a}-${b}`}</h2>${f.por && gano ? `<p>${esc(Du.rival)} ${f.por === 'rinde' ? 'se rindió' : 'salió del partido'}.</p>` : f.nocaut ? '<p>Terminó por nocaut: diez carreras de diferencia.</p>' : ''}${Du.fin_?.rk ? UI.cambioRk(Du.fin_.rk) : ''}${UI.tabla(Du.P.map(p => EQ[p.eq]), D.c, D.lin, D.h, ENTR)}<p class="info">Bateando: ${s.h} de ${s.vb}, ${s.hr} HR, ${s.ci} CI. Lanzando: ${o.k} ${o.k === 1 ? 'ponche' : 'ponches'}.</p>${Du.fin_?.pts ? `<p class="pts"><b>+${Du.fin_.pts}</b> puntos para entrenar en tu carrera</p>` : ''}${esta ? `<button class="gran" id="otra" ${M.quiero ? 'disabled' : ''}>${M.quiero ? `Esperando a ${esc(Du.rival)}` : M.otra && Du.real ? `${esc(Du.rival)} quiere la revancha: dale` : 'Revancha'}</button>` : `<button class="gran" id="nuevo">Buscar otro rival</button>`}<button class="seg" id="sale">Salir</button>`, 'abajo tarjeta');
  if ($('#otra')) $('#otra').onclick = () => { Son.clic(); M.quiero = true; Du.S.manda('otra', 1); if (M.otra) Du.revancha(); else pintaFin(); }; if ($('#nuevo')) $('#nuevo').onclick = () => { Son.clic(); const mo = M?.modo; Du.sal(); buscaRival(mo); }; $('#sale').onclick = () => { Son.clic(); const mo = M?.modo; Du.sal(); mo === 'ranked' ? verRanked() : verLinea(); }; UI.subeRk(Du.fin_);
}

/* ---------- Pantallas: en línea, sala y búsqueda ---------- */
let caras = '', busca = null;
const paraBuscar = () => { busca?.cierra(); busca = null; };
function aviso(t, p, b = 'Volver', f = verLinea) { if (modo !== 'menu') salirAlMenu(); UI.vista = 'aviso'; UI.panel(`<h2>${esc(t)}</h2><p>${esc(p)}</p><button class="gran" id="ok">${esc(b)}</button>`, 'abajo tarjeta'); $('#ok').onclick = () => { Son.clic(); f(); }; }
function verLinea() {
  olvidaSala(); paraBuscar(); if (Du.mesa || Du.S) Du.cierra(); DL.cierra(); if (modo !== 'menu') salirAlMenu(); else { quitar(amigos); caras = ''; hacerYo(miPerfil() || undefined); } camMenu(false); UI.vista = 'linea'; UI.tema(); Son.gala = 0; Son.frasesDuelo(); const L = lin(), web = typeof Red !== 'undefined', mo = Du.modo = Du.modo === 'derbi' ? 'derbi' : 'partido', r = Rk.yo(), q = Rk.rango(r?.p || 0), de = mo === 'derbi';
  UI.panel(`<h2>Jugar en línea</h2>${UI.dejoRk()}<button class="rkc" id="rk">${Rk.escudo(r?.p || 0, 46)}<span><b>Ranked</b><small>${r ? `${q.n} · ${r.p} puntos` : 'Juega por puntos y sube de rango'}</small></span></button><div class="modos" role="group" aria-label="Qué van a jugar">${['partido', 'derbi'].map(m => `<button data-m="${m}" aria-pressed="${m === mo}">${MODOS[m][0]}</button>`).join('')}</div><p class="info">${MODOS[mo][1]}</p>${web ? `<button class="gran" id="reta">Retar a un amigo</button><button class="seg" id="azar">Buscar rival</button>` : `<a class="gran" id="web" href="https://analoghm.store/batazo/#linea${miPerfil() ? '=' + btoa(String.fromCharCode(...new TextEncoder().encode(JSON.stringify(aspecto(miPerfil()))))).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '') : ''}" target="_blank" rel="noopener">Jugar en analoghm.store</a>`}<button class="seg" id="maq">Practicar contra la máquina</button>${web ? `<div class="fila"><input id="cod" class="cre" maxlength="5" autocomplete="off" autocapitalize="characters" spellcheck="false" placeholder="Código de sala" aria-label="Código de sala"><button class="chip" id="entra">Entrar</button></div>` : ''}${de ? L.dg + L.dp ? `<p class="nota">Tus derbis en línea: ${L.dg || 0} ${L.dg === 1 ? 'ganado' : 'ganados'} y ${L.dp || 0} ${L.dp === 1 ? 'perdido' : 'perdidos'}. Lo más que has botado: ${L.dm || 0}.</p>` : '' : L.g + L.p ? `<p class="nota">Tu récord en línea: ${L.g} ${L.g === 1 ? 'ganado' : 'ganados'} y ${L.p} ${L.p === 1 ? 'perdido' : 'perdidos'}.</p>` : ''}<button class="lin" id="vuelve">Volver</button>`, 'abajo');
  const con = f => () => { Son.abrir(); Son.clic(); miPerfil() ? f() : verPerfil(f); }; $('#rk').onclick = con(() => verRanked()); $$('[data-m]').forEach(b => b.onclick = () => { if (Du.modo === b.dataset.m) return; Son.clic(); Du.modo = b.dataset.m; const y = $('#panel').scrollTop; verLinea(); $('#panel').scrollTop = y; });
  if (web) { $('#reta').onclick = con(() => abreSala(mo)); $('#azar').onclick = con(() => buscaRival(mo)); const e = () => { const c = $('#cod').value.toLowerCase().replace(/[^a-z0-9]/g, ''); if (c.length === 5) con(() => entraSala(c))(); else $('#cod').focus(); }; $('#entra').onclick = e; $('#cod').onkeydown = x => { if (x.key === 'Enter') e(); }; } $('#maq').onclick = con(() => entraMesa({ tipo: 'maquina', dueno: true, sec: '', modo: mo })); $('#vuelve').onclick = () => { Son.clic(); G ? UI.casa() : UI.portada(); };
}
function verPerfil(f) { // quien entra por un enlace y no tiene carrera arma su pelotero aquí
  UI.vista = 'perfil'; const b = UI.borr; UI.panel(`<h2>Tu pelotero</h2>${UI.editor(b, '<button class="gran" id="firmar">Continuar</button>')}`, 'abajo'); UI.atarEditor(b, PAIS[0]); hacerYo(b, PAIS[0]); camMenu(false); $('#firmar').onclick = () => { Son.abrir(); Son.clic(); b.nombre = b.nombre.trim() || 'El Prospecto'; lin().yo = aspecto(b); guardaLin(); f(); };
}
const olvidaSala = () => bota('batazo-sala');
const entraMesa = M => { Son.frasesDuelo(); if (M.tipo === 'amigo') pon('batazo-sala', { cod: M.cod, dueno: M.dueno, modo: M.modo, t: Date.now() }); // si el teléfono recarga la página al ir a mandar el enlace, se vuelve a la misma sala
  Object.assign(M, { eq: lin().eq ?? (G ? eqLid() : null), listo: false, otro: null }); const v = Du.conecta(M); caras = ''; verMesa(); return v; };
function abreSala(mo) { const c = Red.codigo().toLowerCase(); entraMesa({ tipo: 'amigo', dueno: true, cod: c, sec: 'amigo/' + c, modo: mo }); }
function entraSala(c) { entraMesa({ tipo: 'amigo', dueno: false, cod: c, sec: 'amigo/' + c }); }
async function buscaRival(mo = 'partido') {
  paraBuscar(); if (Du.mesa) Du.cierra(); DL.cierra(); if (modo !== 'menu') salirAlMenu(); quitar(amigos); caras = ''; hacerYo(miPerfil(), PAIS[0]); camMenu(false); UI.vista = 'busca'; const t0 = performance.now(), rk = mo === 'ranked'; let n = 0, otros = {}, vivo = true, ofre = '';
  UI.panel(`<h2>${rk ? 'Buscando rival de ranked' : mo === 'derbi' ? 'Buscando rival para el derbi' : 'Buscando rival'}</h2><p id="est">Conectando…</p><div class="busca"><i></i></div><div id="ofre"></div><p class="nota">Si a esta hora no aparece nadie, ${rk ? 'dile a los tuyos que entren a la misma vez que tú.' : 'reta a un amigo con un enlace o practica contra la máquina.'}</p><button class="seg" id="para">Cancelar</button>`, 'abajo tarjeta'); const est = t => { if ($('#est')) $('#est').textContent = t; }, deja = () => { vivo = false; clearInterval(r); paraBuscar(); Son.clic(); }; $('#para').onclick = () => { deja(); rk ? verRanked() : verLinea(); };
  const mira = () => { // si hay gente esperando otra cosa, se ofrece; y en el ranked, la máquina mientras tanto
    const s = (performance.now() - t0) / 1000, m = !n && s > 8 ? Object.keys(MODOS).find(k => k !== mo && otros[k] > 0) : '', q = !n && s > 20 && rk && (Rk.yo()?.p || 0) < Rk.TOPE ? 1 : 0, k = `${m}${m && otros[m]}/${q}`; if (k === ofre || !$('#ofre')) return; ofre = k; $('#ofre').innerHTML = `${m ? `<button class="seg" id="otro">${otros[m] === 1 ? 'Hay alguien' : `Hay ${otros[m]}`} esperando ${m === 'derbi' ? 'un derbi' : m === 'ranked' ? 'un ranked' : 'un partido normal'}: jugar eso</button>` : ''}${q ? '<button class="seg" id="mq">Jugar por puntos contra la máquina</button>' : ''}`; if ($('#otro')) $('#otro').onclick = () => { deja(); buscaRival(m); }; if ($('#mq')) $('#mq').onclick = () => { deja(); entraMesa({ tipo: 'maquina', dueno: true, sec: '', modo: 'ranked' }); };
  };
  const r = setInterval(() => { if (UI.vista !== 'busca') return clearInterval(r); const s = Math.round((performance.now() - t0) / 1000); if (busca) est(n ? `${n === 1 ? 'Hay otra persona buscando' : `Hay ${n} personas más buscando`}. Emparejando…` : `Esperando que entre alguien · ${s} s`); mira(); }, 500);
  try { await Red.abrir(); if (!vivo || UI.vista !== 'busca') return; const b = await Red.buscar({ modo: mo, cuenta: (x, o) => { n = x; otros = o || {}; }, al: (sec, dueno) => { clearInterval(r); busca = null; if (!vivo || UI.vista !== 'busca') return; Son.toca('aplauso', .8, { bus: 'gente' }); const M = { tipo: 'azar', dueno, sec, modo: mo }; entraMesa(M); setTimeout(() => { if (Du.mesa === M && !M.otro && !Du.on) { Du.cierra(); buscaRival(mo); } }, 9000); } }); if (!vivo || UI.vista !== 'busca') b.cierra(); else busca = b; }
  catch (e) { console.warn('busca', e); clearInterval(r); if (vivo && UI.vista === 'busca') aviso('No hay conexión', 'No pudimos llegar a los servidores del juego en línea. Revisa tu internet y prueba otra vez.'); }
}
function ponCaras() { // los dos peloteros de frente, cada uno con el uniforme que va escogiendo
  const M = Du.mesa, o = M.otro, k = JSON.stringify([M.eq, o?.eq, o?.yo]); if (k === caras) return; caras = k; if (modo !== 'menu') return; hacerYo(miPerfil(), M.eq === null ? PAIS[0] : EQ[M.eq]); quitar(amigos);
  if (o) { yo.g.position.set(-.52, 0, -4.35); yo.g.rotation.y = .3; const m = heroe(o.yo, o.eq === null ? PAIS[0] : EQ[o.eq], false); m.g.position.set(.6, 0, -4.55); m.g.rotation.y = -.34; m.casco(false); m.puno = [.35, 1]; m.anim('menu', { ciclo: true, t: 2.4, mezcla: 0 }); Mo.S.add(m.g); amigos.push(m); } camMenu(false); if (o) { const alto = Mo.w / Mo.h < 1; Cam.va_(V(.04, 1.5, .1), V(.04, 1.14, -5), alto ? 28 : 25, 3); }
}
function verMesa() {
  const M = Du.mesa; if (!M || Du.on) return; UI.vista = 'mesa'; const o = M.otro, r = o ? esc(Du.rival) : '', amigo = M.tipo === 'amigo', de = M.modo === 'derbi', rk = M.modo === 'ranked', pts = rk && o ? Rk.yo()?.p ?? 0 : 0, yo_ = M.eq !== null ? EQ[M.eq] : null; UI.tema(yo_ || EQ[eqLid()]);
  const cab = o ? `<h2 class="ctr">${Cr.con(corto(aspecto(miPerfil()).nombre), miPerfil(), 27)} contra ${Cr.con(Du.rival, o.yo, 27)}</h2>${rk ? `<div class="rkv">${UI.fichaRk(pts, Cr.con('Tú', miPerfil(), 20))}${Du.real ? o.rk ? UI.fichaRk(o.rk.p, Cr.con(Du.rival, o.yo, 20)) : '' : UI.fichaRk(-1, r)}</div>` : ''}${o.yo.ve ? `<div class="vband">${Cr.sello(34, 1)}<span>Creador verificado${Cr.link(o.yo.ve)}</span></div>` : ''}<p class="info">${M.choque ? `${r} ya tiene ese equipo. Escoge otro.` : M.listo ? o.listo ? 'Empezando…' : `Esperando a que ${r} escoja su equipo.` : o.listo ? `${r} ya escogió. Ahora te toca a ti.` : rk && Du.real ? 'Escoge tu equipo. Desde que arranque, el que se vaya pierde.' : Du.real ? 'Escoge tu equipo. No pueden ser los dos del mismo.' : rk ? 'Escoge tu equipo. Contra la máquina se sube hasta Plata.' : 'Escoge tu equipo para practicar.'}</p>`
    : amigo && M.dueno ? `<h2>Reta a un amigo</h2><p class="info">Mándale el enlace. Cuando entre, empiezan. No cierres esta pantalla.</p><div class="sala"><span>Código</span><b>${M.cod.toUpperCase()}</b></div><button class="gran" id="comparte">Compartir enlace</button>`
    : `<h2>Entrando a la sala</h2><p class="info">${M.tipo === 'azar' ? 'Conectando con tu rival.' : 'Esperando a quien te invitó. Si tarda, dile que abra el juego en la sala.'}</p>`;
  const que = rk ? '' : M.dueno && M.tipo !== 'azar' ? `<div class="modos" role="group" aria-label="Qué van a jugar">${['partido', 'derbi'].map(m => `<button data-m="${m}" aria-pressed="${m === M.modo}">${MODOS[m][0]}</button>`).join('')}</div>` : o ? `<p class="nota"><b>${MODOS[M.modo][0]}.</b> ${MODOS[M.modo][1]}</p>` : '';
  UI.panel(`${cab}${que}<div class="equipos tres">${EQ.map((e, i) => { const suyo = o?.eq === i; return `<button data-e="${i}" style="${colEq(e)}" aria-pressed="${i === M.eq}" ${suyo ? 'disabled' : ''}><b>${e.ap}</b><span>${suyo ? r : e.de}</span></button>`; }).join('')}</div>${o ? `<button class="gran" id="listo" ${M.eq === null || M.listo ? 'disabled' : ''}>${M.eq === null ? 'Toca un equipo' : M.listo ? 'Listo' : `Jugar con ${yo_.art} ${yo_.ap}`}</button>` : ''}<button class="lin" id="vuelve">Salir de la sala</button>`, 'abajo'); ponCaras();
  const dime = () => Du.dime(); $$('[data-m]').forEach(x => x.onclick = () => { if (M.modo === x.dataset.m) return; Son.clic(); M.modo = Du.modo = x.dataset.m; M.listo = false; if (o && Du.real) o.listo = false; dime(); verMesa(); }); $$('[data-e]').forEach(x => x.onclick = () => { M.eq = +x.dataset.e; M.listo = false; M.choque = false; Son.clic(); dime(); verMesa(); yo.anim('celebra', { mezcla: .2 }); }); if ($('#listo')) $('#listo').onclick = () => { Son.abrir(); Son.clic(); M.listo = true; dime(); verMesa(); Du.arranca(); };
  if ($('#comparte')) $('#comparte').onclick = async () => { Son.abrir(); const u = `${location.origin}${location.pathname}#sala=${M.cod.toUpperCase()}`, b = $('#comparte'); if (navigator.share && matchMedia('(pointer:coarse)').matches) { try { await navigator.share({ title: 'Batazo', text: M.modo === 'derbi' ? 'Te reto a un derbi de jonrones en Batazo: un minuto a botarla.' : 'Te reto en Batazo: tres entradas y cada uno escoge su equipo.', url: u }); return; } catch (e) { if (e.name === 'AbortError') return; } } try { await navigator.clipboard.writeText(u); b.textContent = 'Enlace copiado'; } catch { b.textContent = u.replace(/^https?:\/\//, ''); } };
  $('#vuelve').onclick = () => { Son.clic(); rk ? verRanked() : verLinea(); };
}
function dice(t) { const e = $('#dice'); e.textContent = t; e.className = ''; void e.offsetWidth; e.className = 've'; }
// Enlaces: #sala=CODIGO entra a la sala de un amigo; #linea abre el juego en línea. Si había un partido a medias, se ofrece volver
Du.enlace = () => {
  const h = location.hash, m = h.match(/^#sala=([a-z0-9]{5})$/i), l = h.match(/^#linea(?:=([\w-]{10,900}))?$/), k = h.match(/^#creador(?:=([\w-]{60,220}))?$/), g = lee('batazo-duelo'); if (l?.[1] && !G && !lin().yo) try { lin().yo = aspecto(JSON.parse(new TextDecoder().decode(Uint8Array.from(atob(l[1].replace(/-/g, '+').replace(/_/g, '/')), c => c.charCodeAt(0))))); guardaLin(); } catch {} // el pelotero llega con el enlace
  if (m || l || k) try { history.replaceState(null, '', location.pathname); } catch {} if (k) { crDe = 'portada'; k[1] ? llegaCreador(k[1]) : verCreador('portada'); return true; } // #creador: la verificación
  if (typeof Red === 'undefined') return false;
  if (g?.D && !g.D.fin && Date.now() - g.t < 90000 && g.sec) { const riv = aspecto(g.P?.[1 - g.soy]?.yo); UI.vista = 'aviso'; UI.panel(`<h2>Tienes un partido a medias</h2><p>Estabas jugando en línea contra ${esc(riv.nombre)}.</p><button class="gran" id="ok">Volver al partido</button><button class="lin" id="no">Dejarlo</button>`, 'abajo tarjeta'); camMenu(false); $('#no').onclick = () => { Du.olvida(); Rk.pendiente(); Du.enlace_ = null; m ? verInvita(m[1]) : UI.portada(); }; $('#ok').onclick = () => { Son.abrir(); try { sessionStorage.batazoPid = g.pid; } catch {} Du.pid_ = g.pid; Du.soy = g.soy ? 1 : 0; Du.P = [0, 1].map(i => ({ yo: { ...aspecto(g.P[i].yo), [i === Du.soy ? 'mio' : 'aj']: 1 }, eq: ent_(g.P[i].eq, 0, 5) })); Du.D = Re.limpia(g.D); Du.rival = corto(riv.nombre); Rk.sigue(); const M = { tipo: 'amigo', dueno: !!g.dueno, cod: g.cod, sec: g.sec, modo: g.modo, vuelve: true, eq: Du.P[Du.soy].eq, listo: true, otro: null }; UI.panel(`<h2>Volviendo al partido</h2><p>Buscando a ${esc(Du.rival)}…</p>`, 'abajo tarjeta'); Du.conecta(M); setTimeout(() => { if (Du.mesa === M && M.vuelve) { Du.cierra(); Du.olvida(); Rk.pendiente(); aviso('El partido terminó', `${Du.rival} ya no está en la sala.`); } }, 15000); }; return true; }
  if (m) { verInvita(m[1]); return true; } if (l) { verLinea(); return true; }
  const s = lee('batazo-sala'); if (s && /^[a-z0-9]{5}$/.test(s.cod) && Date.now() - s.t < 20 * 60000 && miPerfil()) { entraMesa({ tipo: 'amigo', dueno: !!s.dueno, cod: s.cod, sec: 'amigo/' + s.cod, modo: s.modo }); return true; } return false;
};
function verInvita(c) { c = c.toLowerCase(); UI.vista = 'invita'; UI.tema(); UI.panel(`${logo}<p class="lema">Te retaron en Batazo. Acepta, escoge tu equipo y a jugar.</p><button class="gran" id="empezar">Aceptar el reto</button>`, 'portada'); $('#empezar').onclick = () => { Son.abrir(); Son.clic(); const f = () => entraSala(c); miPerfil() ? f() : verPerfil(f); }; }
