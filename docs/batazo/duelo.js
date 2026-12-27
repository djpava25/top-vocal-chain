// Duelo en línea: tres entradas entre dos personas. Uno lanza y el otro batea.
// El teléfono del que batea calcula la jugada; el del que lanza la repite igual y al mismo tiempo.
const DAT = { pod: 72, con: 80, vel: 62, ojo: 66 }, DNV = 1, DVEL = 7 + 62 * .021, ENTR = 3, CUENTA = 15; // todos batean igual: gana el que lo haga mejor
const LANZA = { Recta: 94, Sinker: 92, Slider: 87, Cambio: 84, Curva: 79 }, FRASES = ['¡Dímelo!', '¡Buena esa!', '¡Tablazo!', 'Eso fue suerte', '¡Te tengo!', 'Quiero revancha'];
const clon = o => JSON.parse(JSON.stringify(o)), ent_ = (v, a, b) => Math.min(b, Math.max(a, Math.floor(Number(v) || 0))), num_ = (v, a, b) => clamp(Number(v) || 0, a, b);

/* ---------- Tu pelotero para jugar en línea, tu récord y nombres limpios ---------- */
let LIN = null; const lin = () => { if (!LIN) { LIN = Object.assign({ yo: null, eq: null, g: 0, p: 0, tb: 0, tl: 0 }, lee('batazo-linea')); LIN.yo = caraNueva(LIN.yo); } return LIN; }, guardaLin = () => pon('batazo-linea', lin()), miPerfil = () => G?.yo || lin().yo;
const FEAS = new Set('puta puto putas putos mierda coño mamaguevo mamahuevo mamaguebo mamawebo mamañema mamanema mmg singa singao singar singando maricon marica maricones pendejo pendeja culo culos culero verga pinga nazi hitler fuck fucker shit bitch nigger nigga pene tetas sexo violador'.split(' '));
const decente = n => { const l = n.toLowerCase(), p = l.normalize('NFD').replace(/[\u0300-\u036f]/g, ''), j = p.replace(/[^a-z0-9]/g, ''); return [l, p].some(t => t.split(/[^a-zñáéíóú]+/).some(w => FEAS.has(w))) || /mama[gh]uev|hijo?u?e?de?put|jueput/.test(j) || /\d{5,}/.test(j) ? 'El Rival' : n; };
const aspecto = y_ => { const y = caraNueva(y_); return { nombre: decente(String(y?.nombre || 'El Prospecto').replace(/[<>]/g, '').trim().slice(0, 18) || 'El Prospecto'), num: ent_(y?.num, 0, 99), ...(y?.piel === undefined || y.piel === null ? {} : { piel: ent_(y.piel, 0, 4) }), cara: ent_(y?.cara, 0, 11), barba: ent_(y?.barba, 0, 3), bate: ent_(y?.bate, 0, 4), ...(y?.bt ? { bt: ent_(y.bt, 0, 9) } : {}), cv: 2, ...Object.fromEntries(['zurdo', 'medias', 'trenzas', 'lentes', 'cadena'].map(k => [k, y?.[k] ? 1 : 0])) }; };
const corto = n => n.split(/\s+/)[0].length > 2 ? n.split(/\s+/)[0].slice(0, 12) : n.slice(0, 12);
// Los nueve bates de un equipo: tu pelotero abre y los demás salen siempre iguales para ese equipo
const NUMS = [0, 12, 34, 8, 21, 55, 3, 16, 41];
const alineacion = p => Array.from({ length: 9 }, (_, i) => { if (!i) return { ...p.yo }; const e = p.eq, h = (i * 7 + e * 5) % 11; return { nombre: APELL[(i * 2 + e * 3) % 20], num: NUMS[i] + e, cara: (i * 5 + e * 3) % 11, bate: h % 3 ? 0 : 1, bt: [0, 3, 0, 5, 1, 0, 7, 2, 6, 0, 8][h], barba: [0, 1, 2, 3, 0, 1, 0, 2, 3, 0, 1][h], medias: h % 2, zurdo: i === 2 || i === 6 ? 1 : 0, trenzas: h === 4 ? 1 : 0, lentes: h === 7 ? 1 : 0, cadena: h % 3 === 1 ? 1 : 0 }; });

/* ---------- Reglas del duelo ---------- */
const enZona = z => Math.abs(z.x) <= ZONA.w + .04 && z.y >= ZONA.a - .04 && z.y <= ZONA.b + .04;
const Re = {
  nuevo: () => ({ k: 0, ent: 1, alta: true, outs: 0, bol: 0, str: 0, bases: [0, 0, 0, 0], ord: [0, 0], c: [0, 0], h: [0, 0], lin: [[0], []], st: [vacio(), vacio()], fin: null }),
  anota(D, b, n) { if (n) { D.c[b] += n; D.lin[b][D.ent - 1] = (D.lin[b][D.ent - 1] || 0) + n; } },
  pasa(D, r, quien) { // aplica un lanzamiento al partido
    const b = D.alta ? 0 : 1, s = D.st[b], B = D.bases; D.k++; let t = false;
    if (r.res === 'bola') { if (++D.bol > 3) { t = true; s.bb++; if (B[1]) { if (B[2]) { if (B[3]) { this.anota(D, b, 1); s.ci++; } B[3] = B[2]; } B[2] = B[1]; } B[1] = quien; } }
    else if (r.res !== 'contacto') { if (++D.str > 2) { t = true; s.k++; s.vb++; D.outs++; } }
    else if (r.j.tipo === 'foul') D.str = Math.min(2, D.str + 1);
    else {
      const j = r.j, nb = B.slice(), mv = [...j.movs].sort((a, c) => c[0] - a[0]); t = true; for (const [d] of mv) if (d) nb[d] = 0; if (j.doble) nb[1] = 0; for (const [d, a] of mv) if (a < 4) nb[a] = d ? B[d] : quien;
      if (!j.sac) s.vb++; if (j.tipo === 'hit' || j.tipo === 'hr') { s.h++; D.h[b]++; if (j.n === 2) s.d2++; if (j.n === 3) s.d3++; if (j.n === 4) s.hr++; }
      const vale = D.outs + j.outs < 3 || j.tipo !== 'rodado'; D.bases = nb; D.outs += j.outs; if (vale) { this.anota(D, b, j.carreras); if (!j.doble) s.ci += j.carreras; }
    }
    if (t) { D.bol = D.str = 0; D.ord[b] = (D.ord[b] + 1) % 9; }
    if (!D.alta && D.ent >= ENTR && D.c[1] > D.c[0]) D.fin = { g: 1, nocaut: false }; else if (D.outs > 2) this.mitad(D); return D;
  },
  mitad(D) { // cambio de lado, extrainning con corredor en segunda y nocaut por diez
    const [v, c] = D.c, lejos = D.ent > 1 && Math.abs(v - c) > 9; D.outs = 0; D.bases = [0, 0, 0, 0];
    if (D.alta) { if (D.ent >= ENTR && c > v || lejos && c > v) { D.fin = { g: 1, nocaut: D.ent < ENTR }; return; } D.alta = false; D.lin[1][D.ent - 1] = 0; }
    else { if (D.ent >= ENTR && v !== c || lejos) { D.fin = { g: v > c ? 0 : 1, nocaut: D.ent < ENTR }; return; } D.alta = true; D.ent++; D.lin[0][D.ent - 1] = 0; }
    if (D.ent > ENTR) { const b = D.alta ? 0 : 1; D.bases[2] = Du.orden[b][(D.ord[b] + 8) % 9].nombre; }
  },
  limpia(D) { // estado que llega del otro teléfono: solo números y nombres dentro de lo posible
    const L = (v, n, a, b) => Array.from({ length: n }, (_, i) => ent_(v?.[i], a, b)), e = ent_(D?.ent, 1, 60); return { k: ent_(D?.k, 0, 9999), ent: e, alta: !!D?.alta, outs: ent_(D?.outs, 0, 2), bol: ent_(D?.bol, 0, 3), str: ent_(D?.str, 0, 2), bases: [0, 1, 2, 3].map(i => i && D?.bases?.[i] ? String(D.bases[i]).slice(0, 18) : 0), ord: L(D?.ord, 2, 0, 8), c: L(D?.c, 2, 0, 999), h: L(D?.h, 2, 0, 999), lin: [0, 1].map(b => L(D?.lin?.[b], Math.min(e, ent_(D?.lin?.[b]?.length, 0, 60)), 0, 99)), st: [0, 1].map(b => Object.fromEntries(Object.keys(vacio()).map(k => [k, ent_(D?.st?.[b]?.[k], 0, 999)]))), fin: D?.fin ? { g: D.fin.g ? 1 : 0, nocaut: !!D.fin.nocaut } : null };
  },
};
// Lo que pasa con el lanzamiento z si el bateador hace el swing w, o nada
function resuelve(D, z, w) {
  const b = D.alta ? 0 : 1, r = { k: D.k + 1, res: 'cantado', pod: cualSw(UI.poder) };
  if (!w) r.res = enZona(z) ? 'cantado' : 'bola'; else { r.a = [w.a.x, w.a.y]; r.e = w.err; r.res = w.c ? 'contacto' : 'abanico'; if (w.c) { r.c = w.c; const tr = F.trayecto(w.c.vel, w.c.la, w.c.yaw, V(z.x, z.y, 0)); r.j = F.jugada(tr, DNV, DVEL, D.bases, D.outs); } }
  r.D = Re.pasa(clon(D), r, Du.orden[b][D.ord[b]].nombre); return r;
}
const TR = ['bote', 'cruce', 'muro'], RJ = ['foul', 'hr', 'hit', 'elevado', 'rodado'];
function envuelve(r) { const o = { ...r }; if (r.j) { const { tr, p, ...j } = r.j; o.j = { ...j, p: p && [p.x, p.y, p.z], tr: { bote: tr.bote, cruce: tr.cruce, muro: tr.muro, hr: tr.hr, foul: tr.foul, regla: tr.regla, dist: tr.dist } }; delete o.j.alOut; } return o; }
function desenvuelve(o, z) { // revisa lo que llegó y vuelve a dibujar el mismo batazo
  const r = { k: ent_(o.k, 0, 9999), res: ['contacto', 'abanico', 'cantado', 'bola'].includes(o.res) ? o.res : 'cantado', pod: cualSw(ent_(o.pod, 0, 2)), D: Re.limpia(o.D) }; if (Array.isArray(o.a) && (r.res === 'contacto' || r.res === 'abanico')) { r.a = [num_(o.a[0], -9, 9), num_(o.a[1], -9, 9)]; r.e = num_(o.e, -2, 1); } else if (r.res === 'contacto' || r.res === 'abanico') r.res = 'cantado';
  if (r.res === 'contacto') {
    const c = r.c = { q: num_(o.c?.q, 0, 1), vel: num_(o.c?.vel, 5, 65), la: num_(o.c?.la, -40, 85), yaw: num_(o.c?.yaw, -95, 95) }, tr = F.trayecto(c.vel, c.la, c.yaw, V(z.x, z.y, 0)), q = o.j || {}, n = tr.pts.length - 1; for (const k of TR) tr[k] = q.tr?.[k] > 0 ? Math.min(n, ent_(q.tr[k], 1, 900)) : -1; for (const k of ['hr', 'foul', 'regla']) tr[k] = !!q.tr?.[k]; tr.dist = num_(q.tr?.dist, 0, 220);
    const L = (v, a, b) => (Array.isArray(v) ? v : []).slice(0, 5).map(x => ent_(x, a, b)); r.j = { tipo: RJ.includes(q.tipo) ? q.tipo : 'foul', n: ent_(q.n, 0, 4), movs: (Array.isArray(q.movs) ? q.movs : []).slice(0, 4).map(m => [ent_(m?.[0], 0, 3), ent_(m?.[1], 1, 4)]), carreras: ent_(q.carreras, 0, 4), outs: ent_(q.outs, 0, 2), tiros: L(q.tiros, 1, 4), aire: !!q.aire, linea: !!q.linea, sac: !!q.sac, doble: !!q.doble, regla: !!q.regla, tr };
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
    if (!this.D || !d || !(d.k > this.D.k)) return; if (t === 'va') { if (this.tirando !== d.k) return; this.vaK = d.k; } if (t === 'res' && this.vaK !== d.k) return this.salta(d.D);
    const i = this.oye.findIndex(o => o.t === t && o.k === d.k); if (i >= 0) return this.oye.splice(i, 1)[0].r(d); this.bz.push([t, d]); if (this.bz.length > 12) this.bz.shift();
  },
  oir(t, k) { if (t !== 'res') { this.esp = performance.now(); return this.oir_(t, k).then(d => { this.esp = 0; return d; }); } return this.oir_(t, k); },
  oir_(t, k) { const i = this.bz.findIndex(([a, d]) => a === t && d.k === k); return i >= 0 ? Promise.resolve(this.bz.splice(i, 1)[0][1]) : new Promise(r => this.oye.push({ t, k, r })); },
  salta(D) { this.D = Re.limpia(D); this.bz.length = 0; cicloDuelo(); }, // el otro va más adelante: se retoma desde ahí
  guarda() { if (this.real && this.D) pon('batazo-duelo', { t: Date.now(), sec: this.mesa.sec, cod: this.mesa.cod, dueno: this.mesa.dueno, pid: this.pid(), soy: this.soy, P: this.P, D: this.D }); }, olvida() { try { localStorage.removeItem('batazo-duelo'); } catch {} },

  async conecta(M) { // se sienta en la sala y presenta a tu pelotero
    this.cierra(); this.mesa = M; this.real = M.tipo !== 'maquina'; this.nj = 0; const al = { entra: v => this.entro(v), sale: () => this.salio(), llena: () => { this.S = null; this.mesa = null; aviso('Esa sala ya está llena', 'Entraron dos personas antes que tú. Puedes retar a alguien más o buscar rival.'); }, msg: (t, d) => this.mesa === M && this.llego(t, d) };
    if (!this.real) { this.S = maquina(al); al.entra(); return true; }
    try { await Red.abrir(); if (this.mesa !== M) return false; const S = await Red.sala(M.sec, { yo: this.pid(), dueno: M.dueno, al }); if (this.mesa !== M) { S.cierra(); return false; } this.S = S; S.jugando = this.on; if (S.dentro) this.saluda(); return true; }
    catch (e) { console.warn('red', e); if (this.mesa !== M) return false; this.mesa = null; aviso('No hay conexión', 'No pudimos llegar a los servidores del juego en línea. Revisa tu internet y prueba otra vez.'); return false; }
  },
  cierra() { const S = this.S; this.S = null; this.mesa = null; S?.cierra(); }, vivo() { return !!this.S?.dentro; },
  saluda() { const M = this.mesa; if (!this.S || !M) return; this.S.manda('hola', { v: 1, yo: aspecto(miPerfil()), rec: [lin().g, lin().p] }); if (this.on || M.vuelve) this.S.manda('estado', { D: this.D, on: this.on }); else this.S.manda('mesa', { eq: M.eq, listo: M.listo }); },
  entro(era) { const M = this.mesa; if (!M) return; M.entro = performance.now(); this.saluda(); if (this.on && era && !this.miTurno()) cicloDuelo(); }, // si recargó, el que lanza escoge de nuevo
  salio() { const M = this.mesa; if (!M) return; if (this.on) { if (!this.D.fin) this.acaba(this.soy, 'salio'); else { M.otro = null; pintaFin(); } return; } M.otro = null; M.listo = false; if (M.tipo === 'azar') { aviso(`${this.rival} se fue`, 'Tu rival salió de la sala antes de empezar.', 'Buscar otro', () => buscaRival()); this.cierra(); } else verMesa(); },
  miTurno() { return (this.D.alta ? 0 : 1) === this.soy; },
  llego(t, d) {
    const M = this.mesa;
    if (t === 'hola') { if (d?.v !== 1) { this.cierra(); return aviso('Versiones distintas', 'Tu rival tiene otra versión del juego. Recarguen los dos la página y vuelvan a entrar.'); } const yo_ = aspecto(d.yo), o = M.otro; M.otro = { eq: null, listo: false, ...o, yo: yo_, rec: [ent_(d.rec?.[0], 0, 9999), ent_(d.rec?.[1], 0, 9999)] }; this.rival = corto(yo_.nombre); if (!this.on && !M.vuelve) { if (!o) { Son.toca('aplauso', .7, { bus: 'gente' }); if (this.real) Son.di('rival'); } verMesa(); } }
    else if (t === 'mesa' && M.otro && !this.on) { M.otro.eq = Number.isInteger(d?.eq) ? ent_(d.eq, 0, 5) : null; M.otro.listo = !!d?.listo && M.otro.eq !== null; if (M.eq !== null && M.eq === M.otro.eq && !M.dueno) { M.eq = null; M.listo = false; M.choque = true; this.S.manda('mesa', { eq: null, listo: false }); } verMesa(); this.arranca(); }
    else if (t === 'empieza' && !M.dueno && M.otro && d?.eqs) { const eqs = [ent_(d.eqs[0], 0, 5), ent_(d.eqs[1], 0, 5)], casa = d.casa ? 1 : 0; this.empieza(eqs, casa); }
    else if (t === 'estado') { const D = d?.D && Re.limpia(d.D); if (M.vuelve) { if (!d?.on) { this.cierra(); this.olvida(); return aviso('El partido terminó', `${this.rival} ya no está jugando este partido.`); } M.vuelve = false; if (D && D.k > this.D.k) this.D = D; this.monta(true); } else if (this.on && D && D.k > this.D.k) this.salta(D); }
    else if (t === 'rinde' && this.on && !this.D.fin) this.acaba(this.soy, 'rinde');
    else if (t === 'frase' && FRASES[d]) dice(`${this.rival}: ${FRASES[d]}`);
    else if (t === 'otra') { M.otra = true; if (M.quiero) this.revancha(); else pintaFin(); }
    else if (t === 'lanza' || t === 'va' || t === 'res') this.buzon(t, d);
  },
  arranca() { const M = this.mesa, o = M?.otro; if (!M?.dueno || this.on || !M.listo || !o?.listo || M.eq === o.eq) return; const casa = this.nj % 2 ? 0 : 1, eqs = casa ? [o.eq, M.eq] : [M.eq, o.eq]; this.S.manda('empieza', { eqs, casa }); this.empieza(eqs, casa); }, // casa: 1 si el dueño de la sala juega en casa
  empieza(eqs, casa) { const M = this.mesa; this.soy = M.dueno ? casa : 1 - casa; const p = [null, null]; p[this.soy] = { yo: aspecto(miPerfil()), eq: eqs[this.soy] }; p[1 - this.soy] = { yo: M.otro.yo, eq: eqs[1 - this.soy] }; this.P = p; this.D = Re.nuevo(); this.nj++; M.quiero = M.otra = false; lin().eq = p[this.soy].eq; guardaLin(); olvidaSala(); this.monta(false); },
  async monta(sigue) {
    const [v, c] = this.P.map(p => EQ[p.eq]), D = this.D; this.orden = this.P.map(alineacion); this.on = true; this.S.jugando = true; this.visto = sigue; this.bz.length = this.oye.length = 0; this.tirando = this.vaK = 0; this.vi = performance.now(); this.fin_ = null; this.guarda(); caras = ''; clearInterval(this.tk); this.tk = setInterval(() => this.vigila(), 500);
    const ses = ++sesion; quitar(amigos); UI.vista = 'juego'; UI.panel(''); $('#sal').textContent = 'Menú'; $('#fra').hidden = !this.real; await irEstadio(c.est, false, c.c, colorVs(c.c, v.c), .34, [`Rumbo a ${PARQUES[c.est].c}`, PARQUES[c.est].n], '#f1f0ea', v.c); if (ses !== sesion || this.D !== D) return; Son.ambiente('juego', c); cicloDuelo();
  },
  vigila() { // conexión: aviso a los 9 segundos sin señal y partido ganado al minuto si el otro no vuelve
    if (!this.on || !this.S || this.D.fin) return UI.corte(''); if (document.hidden) { this.vi = performance.now(); return; } const aus = performance.now() - Math.max(this.S.ultimo || 0, this.vi), red = !this.real || Red.conexiones() > 0, len = this.real && this.esp ? performance.now() - Math.max(this.esp, this.vi) : 0;
    if (aus < 9000) { const li = this.D.k ? 45000 : 90000; if (len < li) return UI.corte(''); const f = Math.ceil((li + 35000 - len) / 1000); return f > 0 ? UI.corte(`${this.rival} no responde`, `Si no vuelve en ${f} segundos, ganas.`) : this.acaba(this.soy, 'salio'); }
    const f = Math.max(0, Math.ceil((69000 - aus) / 1000)); if (f) return UI.corte(red ? `Se cortó la conexión con ${this.rival}` : 'Se te cayó el internet', red ? `Esperando que vuelva. Si no, ganas en ${f} segundos.` : 'Estamos tratando de reconectar.'); if (red) this.acaba(this.soy, 'salio'); else { this.sal(); aviso('Se perdió la conexión', 'No pudimos volver al partido. Revisa tu internet y prueba otra vez.'); }
  },
  acaba(g, por) { this.D = { ...clon(this.D), fin: { g, por } }; cicloDuelo(); },
  revancha() { const M = this.mesa; if (!M?.otro) return; this.on = false; this.S.jugando = false; clearInterval(this.tk); AL = null; M.listo = false; M.otro.listo = false; M.quiero = M.otra = false; M.eq = this.P[this.soy].eq; M.otro.eq = this.P[1 - this.soy].eq; caras = ''; salirAlMenu(); verMesa(); this.S.manda('mesa', { eq: M.eq, listo: false }); },
  sal(rinde) { // deja el partido o la sala
    if (rinde && this.on && !this.D.fin) this.S?.manda('rinde', 1); clearInterval(this.tk); this.on = false; this.olvida(); AL = null; caras = ''; const S = this.S; this.S = null; this.mesa = null; setTimeout(() => S?.cierra(), rinde ? 900 : 0); UI.corte(''); UI.nota(''); $('#lanza').hidden = true; $('#sal').textContent = 'Pausa'; $('#fra').hidden = $('#frases').hidden = true; $('#pod').hidden = false; if (modo !== 'menu') salirAlMenu(); else { quitar(amigos); hacerYo(); }
  },
};
if (typeof document !== 'undefined') document.addEventListener('visibilitychange', () => { Du.vi = performance.now(); });

/* ---------- Un rival de la computadora que habla el mismo idioma que la sala ---------- */
function maquina(al) {
  let vivo = true; const di = (t, d, ms = 30) => setTimeout(() => vivo && al.msg(t, d), ms), g = () => Math.sqrt(-2 * Math.log(1 - Math.random())) * Math.cos(6.283 * Math.random());
  const lanza = (D, ms) => { const tipos = Object.keys(LANZA), tipo = Math.random() < .42 ? 'Recta' : tipos[rnd(5) | 0], dentro = Math.random() < (D.bol > 2 ? .78 : .6), a = rnd(6.283); const x = dentro ? rnd(-.27, .27) : Math.cos(a) * rnd(.36, .5), y = dentro ? rnd(.52, 1.18) : .85 + Math.sin(a) * rnd(.46, .6); di('lanza', { ...sueltaDe(tipo, x, y, g() * .055), k: D.k + 1 }, ms); };
  const S = { rtt: 60, dentro: true, jugando: false, get ultimo() { return performance.now(); }, cierra() { vivo = false; }, manda(t, d) {
    if (t === 'hola') di('hola', { v: 1, yo: { nombre: 'La Máquina', num: 99, cara: 7, barba: 3, bate: 1, cadena: 1, medias: 1, cv: 2 }, rec: [0, 0] });
    if (t === 'mesa' && d.eq !== null) { const M = Du.mesa; if (!M.maq || M.maq === d.eq + 1) { const L = [0, 1, 2, 3, 4, 5].filter(i => i !== d.eq); M.maq = L[rnd(5) | 0] + 1; } di('mesa', { eq: M.maq - 1, listo: true }); }
    if (t === 'otra' || t === 'fin') return; const D = Du.D;
    if (t === 'empieza') setTimeout(() => { if (vivo && Du.on && Du.miTurno()) lanza(Du.D, 0); }, 2500);
    if (t === 'res' && !d.D.fin && (d.D.alta ? 0 : 1) === Du.soy) lanza(d.D, 1500);
    if (t === 'lanza') { // batea: a veces se va de boca y a veces la deja pasar
      di('va', { k: d.k }); const z = d, dentro = enZona(z), lej = Math.hypot(z.x, z.y - .85), tira = Math.random() < (dentro ? .86 : clamp(.42 - (lej - .35) * 1.3, .04, .4)) + (D.str > 1 && dentro ? .1 : 0); let w = null; if (tira) { const err = g() * .06 + (LANZA[z.tipo] < 85 && Math.random() < .3 ? -.05 : 0), a = V(z.x + g() * .1, z.y + g() * .1 - .03, 0), c = F.contacto(a.x - z.x, a.y - z.y, err, DAT, DNV, false, borde(z.x, z.y)); if (c && Du.orden[D.alta ? 0 : 1][D.ord[D.alta ? 0 : 1]].zurdo) c.yaw *= -1; w = { a, c, err }; }
      const p = UI.poder; UI.poder = false; const r = resuelve(D, z, w); UI.poder = p; di('res', envuelve(r), 60); if (!r.D.fin && (r.D.alta ? 0 : 1) === Du.soy) lanza(r.D, 2600);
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
const ES = 300, BW = 228, BH = 330, BY = .26, aX = x => BW / 2 - x * ES, aY = y => BH - (y - BY) * ES; // el panel se ve desde el montículo: la derecha del dibujo es la tercera base
let ultTipo = 'Recta', ultSitio = { x: 0, y: .85 }; // el último lanzamiento, y con el control también el último sitio
function pintaBlanco(tipos = LANZA, { calor, guante, pega } = {}) { // calor: las nueve partes del cuadro, 1 donde le da duro y -1 donde no llega; guante: dónde lo pide el receptor; pega: de qué lado está el bateador, para la franja de la bola pegada
  const x0 = aX(ZONA.w), x1 = aX(-ZONA.w), y0 = aY(ZONA.b), y1 = aY(ZONA.a), l = (a, b, c, d) => `<path d="M${a} ${b}L${c} ${d}"/>`, w = (x1 - x0) / 3, h = (y1 - y0) / 3;
  $('#blanco').innerHTML = `<g class="cua">${(calor || []).map((v, i) => v ? `<rect class="${v > 0 ? 'cal' : 'fri'}" x="${x0 + i % 3 * w}" y="${y0 + (i / 3 | 0) * h}" width="${w}" height="${h}"/>` : '').join('')}<rect x="${x0}" y="${y0}" width="${x1 - x0}" height="${y1 - y0}"/>${[1, 2].map(i => l(x0 + w * i, y0, x0 + w * i, y1) + l(x0, y0 + h * i, x1, y0 + h * i)).join('')}</g>${pega ? `<g class="pega"><rect x="${pega < 0 ? x1 + 6 : 2}" y="${aY(1.31)}" width="${BW - x1 - 8}" height="${aY(.62) - aY(1.31)}" rx="5"/><text transform="translate(${pega < 0 ? (x1 + BW + 4) / 2 - 5 : x0 / 2 - 6} ${(aY(1.31) + aY(.62)) / 2}) rotate(90)">PEGADA</text></g>` : ''}<path class="home" d="M49 312h130l5 7-70 10-70-10z"/><rect id="bcas"/><path id="bcruz" d=""/>${guante ? `<circle class="mitt" r="27" cx="${aX(guante[0])}" cy="${aY(guante[1])}"/><circle class="mitt b" r="10" cx="${aX(guante[0])}" cy="${aY(guante[1])}"/>` : ''}<g id="tiros"></g><path id="cola" d=""/><circle id="punto" r="13" cx="-60" cy="0"/><circle id="aroL" r="0" cx="-60" cy="0"/>`;
  if (Object.keys(tipos).length < 2) ultTipo = Object.keys(tipos)[0]; $('#tipos').innerHTML = Object.entries(tipos).map(([t, m], i) => `<button data-l="${t}" aria-pressed="${t === ultTipo}">${Control.k([0, 1, 2, 3, 5, 4][i])}<span>${t}</span><small>${m}</small></button>`).join('');
}
// op, cuando lanzas en la carrera: libre (sin reloj), tol (el margen que te da el control), suelta y quiebre propios, y lo que dice la guía
function elegir(ses, op = {}) {
  return new Promise(fin => {
    const L = $('#lanza'), sv = $('#blanco'), pu = $('#punto'), ar = $('#aroL'), co = $('#cola'), ah = Du.real ? () => performance.now() : () => reloj * 1000, t0 = ah(), TA = .9, fino = op.tol ? clamp(op.tol * 1.1, .034, .06) : .04, sue = op.suelta || sueltaDe, qu = op.quiebre || (t => QUIEBRE[t]); // practicando, la pausa también para el reloj
     let est = 'apunta', p = null, tA = 0, dedo = false, listo = false, tAnt = ''; pu.setAttribute('cx', -60); ar.setAttribute('r', 0); co.setAttribute('d', ''); $('#bcas')?.setAttribute('width', 0); $('#bcruz')?.setAttribute('d', ''); L.classList.remove('quieto'); L.dataset.est = 'apunta';
    const guia = t => { $('#guia').textContent = t; }, pinta = () => { $$('#tipos button').forEach(b => b.setAttribute('aria-pressed', b.dataset.l === ultTipo)); $('#blanco .pega')?.classList.toggle('on', !!p?.peg); if (!p) return; const q = qu(ultTipo), a = [aX(p.x - q[0] * .9), aY(p.y - q[1] * .9)], c = [aX(p.x - q[0] * .25), aY(p.y - q[1] * .55)]; pu.setAttribute('cx', aX(p.x)); pu.setAttribute('cy', aY(p.y)); ar.setAttribute('cx', aX(p.x)); ar.setAttribute('cy', aY(p.y)); co.setAttribute('d', `M${a}Q${c} ${aX(p.x)} ${aY(p.y)}`); const X = aX(p.x), Y = aY(p.y), x0 = aX(ZONA.w), y0 = aY(ZONA.b), w = ZONA.w * 2 * ES / 3, h = (ZONA.b - ZONA.a) * ES / 3, i = Math.floor((X - x0) / w), j = Math.floor((Y - y0) / h), d = i >= 0 && i < 3 && j >= 0 && j < 3, cs = $('#bcas'); cs.setAttribute('width', d ? w : 0); cs.setAttribute('height', d ? h : 0); if (d) { cs.setAttribute('x', x0 + i * w); cs.setAttribute('y', y0 + j * h); } $('#bcruz').setAttribute('d', dedo || Control.usa && est === 'apunta' ? `M0 ${Y}H${BW}M${X} 0V${BH}` : ''); };
    const pon_ = e => { const b = sv.getBoundingClientRect(), X = (e.clientX - b.left) / b.width * BW, s = op.pega?.s; if (s && (s < 0 ? X > aX(-ZONA.w) + 5 : X < aX(ZONA.w) - 5)) { p = { x: s * .327, y: clamp((BH - (e.clientY - b.top) / b.height * BH) / ES + BY, .68, 1.26), peg: 1 }; return pinta(); } p = { x: clamp((BW / 2 - (e.clientX - b.left) / b.width * BW) / ES, -.37, .37), y: clamp((BH - (e.clientY - b.top) / b.height * BH) / ES + BY, .28, 1.34) }; pinta(); };
    const acaba = (err, solo) => { if (listo) return; listo = true; Juego.lz = null; ar.setAttribute('r', 0); sv.onpointerdown = sv.onpointermove = sv.onpointerup = sv.onpointercancel = L.onpointerdown = null; L.classList.add('quieto'); L.dataset.est = ''; $('#reloj i').style.transform = 'scaleX(0)'; toque = null; if (ses !== sesion) return; const z = p?.peg && !solo ? op.pega.suelta(ultTipo, p.y, err) : p && !solo ? sue(ultTipo, p.x, p.y, err) : sue('Recta', p?.x || rnd(-.08, .08), p?.y || rnd(.75, .95), .13); guia(solo ? 'Se acabó el tiempo y salió como pudo' : p?.peg ? Math.abs(err) < fino ? '¡Perfecto! Pegadita' : Math.abs(err) < .1 ? 'Pegada' : err < 0 ? 'Muy temprano: se te fue encima' : 'Muy tarde: se quedó en el medio' : Math.abs(err) < fino ? '¡Perfecto!' : Math.abs(err) < .1 ? 'Bien soltada' : err < 0 ? 'Muy temprano: se quedó alta' : 'Muy tarde: se fue baja'); if (tAnt) ultTipo = tAnt; if (Math.abs(err) < fino && !solo) Son.toca('clic', .8); fin(z); };
    const suelta = () => { const e = (ah() - tA) / 1000 - TA; if (e > -TA + .16) acaba(e); };
    $$('#tipos button').forEach(b => b.onclick = () => { if (est !== 'apunta') return; ultTipo = b.dataset.l; Son.clic(); pinta(); });
    sv.onpointerdown = e => { e.preventDefault(); if (est === 'aro') return suelta(); dedo = true; try { sv.setPointerCapture(e.pointerId); } catch {} pon_(e); guia('Suelta para empezar'); }; sv.onpointermove = e => { if (dedo && est === 'apunta') pon_(e); }; sv.onpointercancel = () => { dedo = false; };
    const arranca = () => { dedo = false; est = 'aro'; L.dataset.est = 'aro'; tA = ah(); if (p.peg && !/Recta|Sinker/.test(ultTipo)) { tAnt = ultTipo; ultTipo = 'Recta'; } op.alJuntar?.(); pinta(); guia(p.peg ? 'Suéltala a tiempo o le das' : Control.usa ? 'Dale otra vez cuando el aro se cierre' : 'Toca otra vez cuando el aro se cierre'); };
    sv.onpointerup = () => { if (dedo && est === 'apunta') arranca(); };
    Juego.lz = { get est() { return est; }, get p() { return p; }, suelta, empieza() { if (est !== 'apunta') return; if (!p) this.mueve(0, 0); arranca(); }, // con el control, el punto se mueve con la palanca y se queda donde lo dejas
      mueve(dx, dy) { if (est !== 'apunta') return; const s = op.pega?.s || 0, u = ultSitio; u.x = clamp(u.x + dx, s < 0 ? -.44 : -.37, s > 0 ? .44 : .37); u.y = clamp(u.y + dy, .28, 1.34); p = s && u.x * s > .35 ? { x: s * .327, y: clamp(u.y, .68, 1.26), peg: 1 } : { x: s ? s * Math.min(.285, u.x * s) : u.x, y: u.y }; pinta(); } };
    toque = () => { if (est === 'aro') suelta(); }; L.onpointerdown = e => { if (est === 'aro' && !sv.contains(e.target)) { e.preventDefault(); suelta(); } }; // el segundo toque vale en cualquier parte del panel
    guia(Control.usa ? op.guiaP || `Escoge con su botón y apunta con la palanca. El mismo botón otra vez, y lanzas` : op.guia || 'Escoge y toca dónde la quieres'); pinta(); op.alPedir?.();
    paso = () => {
      const a = ah(); if (listo) return; if (ses !== sesion) return acaba(0, 1);
      if (est === 'apunta') { if (op.libre) return; const r = CUENTA - (a - t0) / 1000; $('#reloj i').style.transform = `scaleX(${clamp(r / CUENTA)})`; if (r < 0) acaba(0, 1); }
      else { const u = (a - tA) / 1000; ar.setAttribute('r', Math.max(4, 13 + (1 - u / TA) * 86)); ar.style.stroke = Math.abs(u - TA) < fino + .005 ? '#fff' : ''; if (u > TA + .24) acaba(.24); }
    };
  });
}

/* ---------- Un lanzamiento visto desde cada lado ---------- */
const marcaDuelo = (D = Du.D) => { const E = Du.P.map(p => EQ[p.eq]), b = D.alta ? 0 : 1, q = Du.orden[b][D.ord[b]], s = D.st[b]; UI.marcador([[E[0], D.c[0]], [E[1], D.c[1]]], D, D.bol, D.str); pizarraJuego({ E, R: D.c, lin: D.lin, hits: D.h, outs: D.outs, c: E[b].c, quien: `#${q.num} ${q.nombre}`, txt: `${E[b].ap.toUpperCase()}: ${s.h} DE ${s.vb}${s.hr ? ` · ${s.hr} HR` : ''}` }, D.bol, D.str); };
async function bateoEnLinea(ses) {
  const D = Du.D, k = D.k + 1; const ti = setTimeout(() => ses === sesion && UI.nota(`${Du.rival} escoge su lanzamiento`), 1500), z = limpiaZ(await Du.oir('lanza', k)); clearTimeout(ti); if (ses !== sesion) return; UI.nota('');
  Du.S.manda('va', { k }); let R = null; const manda = w => { if (!R) { R = resuelve(D, z, w); Du.S.manda('res', envuelve(R)); } };
  await lanzamiento(DNV, false, { dado: z, at: DAT, alSwing: manda, alPasar: () => manda(null) }); if (ses !== sesion) return; await cuenta(ses, R, z, true);
}
async function lanzoEnLinea(ses) {
  const D = Du.D, k = D.k + 1; camLanza(false); const z = await elegir(ses); if (ses !== sesion) return; z.k = k; Du.tirando = k; Du.S.manda('lanza', z);
  const ti = setTimeout(() => ses === sesion && UI.nota(`Esperando a ${Du.rival}`), 1600); await Du.oir('va', k); clearTimeout(ti); if (ses !== sesion) return; UI.nota(''); let R = null; Du.oir('res', k).then(d => { R = desenvuelve(d, z); });
  await espera(130); if (ses !== sesion) return; await lanzamiento(DNV, false, { dado: z, at: DAT, remoto: () => R }); if (ses !== sesion) return; await cuenta(ses, R, z, false);
}
// Canta el resultado en los dos teléfonos. mia: soy el que batea
async function cuenta(ses, R, z, mia) {
  const D = R.D, D0 = Du.D, turno = D.ord[D0.alta ? 0 : 1] !== D0.ord[D0.alta ? 0 : 1], ya = () => { Du.D = D; Du.guarda(); }, W = F.ventana(DAT, DNV, R.pod) * borde(z.x, z.y), lee_ = R.e === undefined ? '' : Math.abs(R.e) < W * .28 ? 'Tiempo perfecto' : R.e < 0 ? 'Temprano' : 'Tarde', bien = v => v ? Son.grito(.7) : Son.uy(); UI.pitch(`${z.tipo} a ${z.mph} mph`);
  if (R.res === 'contacto') {
    const c = R.c, j = R.j, tr = j.tr, pies = Math.round(tr.dist * 3.28); $('#lanza').hidden = true; UI.pitch(`${mia ? lee_ + ' · ' : ''}${Math.round(c.vel * 2.237)} mph · ${Math.round(c.la)}°`); if (c.q > .6) Son.grito(.4);
    const antes = D0.alta ? D0.c : [D0.c[1], D0.c[0]]; if (j.tipo === 'foul') { UI.canto('Foul', ''); Cab.lance('foul', D0.bol, D.str, D0.str); }
    if (j.tipo === 'hr') { j.per = Tele.elige(AL?.mio ? miPerfil().perreo : 0); Cab.larga(tr.cruce * DT, ses); luego(tr.cruce * DT * 1000 + 60, ses, () => { Cab.jonron(j.carreras, Cab.cambio(...antes, j.carreras)); UI.canto(j.carreras === 4 ? '¡Grand slam!' : '¡Se fue!', `Jonrón de ${pies} pies`, 'oro'); Son.grito(1); Fx.fuegos(AL.local ? 7 : 3, [[AL.e.c, '#fff'], ['#ffd23f', '#fff6e0']]); }); }
    if (j.tipo === 'elevado' && tr.dist > 88 && !j.linea) Cab.larga(j.t, ses);
    if (j.tipo === 'hit') luego(Math.min(1500, (j.t || 1.5) * 800), ses, () => { bien(mia); Est.animo = 1.3; Cab.hit(j, Cab.cambio(...antes, j.carreras)); UI.canto(j.regla ? '¡Doble por regla!' : ['', '¡Palo de hit!', '¡Doblete!', '¡Triple!'][j.n], j.carreras ? mia ? `Remolcas ${j.carreras}` : j.carreras > 1 ? `Entran ${j.carreras}` : 'Entra una' : ''); });
    j.alOut = () => { if (j.tipo === 'elevado') { UI.canto(j.linea ? '¡Out de línea!' : '¡Out!', j.sac ? 'Elevado de sacrificio: entra una' : 'La atraparon'); } else UI.canto(j.doble ? '¡Doble matanza!' : '¡Out en primera!', ''); Cab.out(j, tr); if (!mia) Son.grito(.5); };
    await animarJugada(j, DVEL); if (ses !== sesion) return; ya(); Du.repone = true; if (D.ent === D0.ent && D.alta === D0.alta || D.fin) marcaDuelo({ ...D, ord: D0.ord }); if (j.tipo === 'hr') { UI.pitch(''); await Tele.perreo(j, ses, j.per); if (ses !== sesion) return; await celebrarHR(j); if (ses !== sesion) return; } return;
  }
  const bola = R.res === 'bola', K = !bola && turno, BB = bola && turno;
  if (BB) { UI.canto('Base por bolas', mia ? '¡Buen ojo!' : ''); Cab.boleto(D.c[0] + D.c[1] > D0.c[0] + D0.c[1]); } else if (bola) { UI.canto('Bola', ''); Cab.lance('bola', D.bol, D.str); } else { UI.canto(K ? '¡Ponchado!' : 'Strike', R.res === 'abanico' ? Math.abs(R.e) <= W ? mia ? Pci.lejos() : 'Abanicó' : lee_ : 'Sin tirarle'); if (K) Cab.ponche(mia ? 'ponche' : R.res === 'cantado' ? 'mirando' : 'ponchaste'); else Cab.lance(R.res, D.bol, D.str); }
  if (K) { yo.anim('parado', { ciclo: true, mezcla: .5 }); bien(!mia); } const D1 = turno ? { ...D0, bol: Math.min(3, D0.bol), str: K ? 2 : D0.str, outs: Math.min(3, D0.outs + (K ? 1 : 0)) } : D; marcaDuelo(D1); ya(); if (turno) Du.repone = true; await espera(turno ? 1700 : 900);
}
/* ---------- El partido entero ---------- */
async function cicloDuelo() {
  const ses = ++sesion; let clave = ''; Du.oye.length = 0; toque = null; paso = null; ritmo = 1; esperas.length = 0; UI.nota(''); $('#canto').className = ''; $('#cintillo').hidden = true;
  for (;;) {
    const D = Du.D; if (D.fin) return terminarDuelo(); Du.guarda(); const b = D.alta ? 0 : 1, mia = b === Du.soy, c = D.ent + '/' + b;
    if (c !== clave) { clave = c; await montaMitad(ses, b, mia); if (ses !== sesion) return; Du.repone = true; }
    if (Du.repone) { Du.repone = false; const q = Du.orden[b][D.ord[b]]; hacerYo(q, AL.e, AL.local); $('#lanza').hidden = mia; reponer(D.bases); marcaDuelo(); if (!D.bol && !D.str) { UI.pitch(`Batea #${q.num} ${q.nombre}`); if (rnd() < .55) Son.parlante(+q.num || 0); } }
    await (mia ? bateoEnLinea : lanzoEnLinea)(ses); if (ses !== sesion) return;
  }
}
async function montaMitad(ses, b, mia) {
  const D = Du.D, e = EQ[Du.P[b].eq], r = EQ[Du.P[1 - b].eq], lado_ = `${D.ent > ENTR ? 'Extra: ' : ''}${D.alta ? 'alta' : 'baja'} del ${D.ent}`; AL = { e, local: b === 1, mio: mia, orden: Du.orden[b] }; modo = 'juego'; UI.vista = 'juego'; $('#lanza').hidden = true; $('#pod').hidden = !mia; $('#hud').className = mia ? '' : 'lanza'; quitar(amigos); hacerRival(r, b === 0); hacerYo(Du.orden[b][D.ord[b]], e, b === 1); UI.tema(EQ[Du.P[Du.soy].eq]);
  if (!Du.visto) { Du.visto = true; const [v, c] = Du.P; pizarraJuego({ E: Du.P.map(p => EQ[p.eq]), R: D.c, lin: D.lin, hits: D.h, outs: 0, c: e.c, quien: 'Duelo en línea', txt: 'TRES ENTRADAS' }, 0, 0); UI.presentaDuelo(v, c, PARQUES[EQ[c.eq].est]); Son.habla([Du.real ? 'duelo' : 'noche', 'en_' + EQ[c.eq].est, 'vis_' + EQ[v.eq].id, 'loc_' + EQ[c.eq].id], { dura: 7 }); await vuelo({}); UI.presenta(null); if (ses !== sesion) return; marcaDuelo(); }
  else if (D.k) { reponer(D.bases); marcaDuelo(); Son.entre(true); const [v, c] = D.c, mi = D.c[Du.soy], su = D.c[1 - Du.soy]; UI.panel(`<h2>${mia ? 'Te toca batear' : 'Te toca lanzar'}</h2><p class="info">${mi === su ? `Empate a ${mi}` : `${mi > su ? 'Vas ganando' : 'Vas perdiendo'} ${Math.max(v, c)}-${Math.min(v, c)}`} · ${lado_}</p>${UI.tabla(Du.P.map(p => EQ[p.eq]), D.c, D.lin, D.h, ENTR)}<button class="seg" id="ok">Seguir</button>`, 'abajo tarjeta'); await new Promise(s => { $('#ok').onclick = () => { Son.clic(); s(); }; espera(3600).then(s); }); UI.panel(''); $('#hud').hidden = false; Son.entre(false); if (ses !== sesion) return; }
  if (mia ? !lin().tb && !G?.tuto || Pci.falta() : !lin().tl) { if (mia) await UI.tutorial(); else await UI.boton(`<h2>Cómo se lanza</h2><ol class="pasos"><li><b>Escoge el lanzamiento${Control.usa ? ' con su botón' : ''}.</b> Cada uno tiene su velocidad y su quiebre.</li><li><b>${Control.usa ? 'Apunta con la palanca izquierda' : 'Toca el cuadro'}</b> donde lo quieres. Las esquinas son más difíciles de batear.</li><li><b>${Control.usa ? 'Dale otra vez al mismo botón</b> y suéltala con otro toque' : 'Toca otra vez</b>'} justo cuando el aro se cierre. Mientras más exacto, mejor sale.</li></ol>`, 'Entendido'); if (ses !== sesion) return; lin()[mia ? 'tb' : 'tl'] = 1; guardaLin(); }
  UI.canto(mia ? '¡A batear!' : '¡A lanzar!', lado_[0].toUpperCase() + lado_.slice(1)); Son.habla(D.ent > ENTR && D.alta ? 'extra' : mia ? 'turno' : 'lanzas'); if (!mia) { pintaBlanco(); $('#bateador').hidden = $('#brazo').hidden = true; $('#reloj').hidden = false; $('#lanza').hidden = false; }
}
function terminarDuelo() {
  sesion++; const D = Du.D, gano = D.fin.g === Du.soy, e = EQ[Du.P[Du.soy].eq], por = D.fin.por; Du.olvida(); clearInterval(Du.tk); UI.corte(''); UI.nota(''); $('#frases').hidden = $('#lanza').hidden = true; $('#hud').hidden = true;
  if (!Du.fin_) { Du.fin_ = { pts: 0 }; if (Du.real && (D.k > 5 || !por)) { lin()[gano ? 'g' : 'p']++; guardaLin(); if (G) { Du.fin_.pts = gano ? 6 : 3; G.yo.pts += Du.fin_.pts; guardar(); } } }
  Fx.limpia(); limpiarCampo(); AL = null; modo = 'final'; UI.vista = 'fin'; hacerYo(miPerfil(), e, Du.soy === 1); ponMenu(); yo.lleva = false; yo.puno = [.4, .4]; yo.anim(gano ? 'celebra' : 'parado', { ciclo: true, mezcla: 0 }); camMenu(true); paso = null; if (gano) { Son.grito(.9); Est.animo = 4; Fx.fuegos(6, [[e.c, '#fff'], ['#ffd23f', '#fff6e0']]); } Cab.final(gano, false, false, e, EQ[Du.P[1 - Du.soy].eq]); if (!Du.real || !Du.vivo()) { if (Du.mesa) Du.mesa.otra = !Du.real; } pintaFin();
}
function pintaFin() {
  if (UI.vista !== 'fin' || !Du.D?.fin) return; const D = Du.D, M = Du.mesa, f = D.fin, gano = f.g === Du.soy, s = D.st[Du.soy], o = D.st[1 - Du.soy], esta = Du.vivo() && M?.otro, [a, b] = [Math.max(...D.c), Math.min(...D.c)];
  UI.panel(`<h2>${f.por ? gano ? '¡Ganaste!' : 'Te rendiste' : gano ? `¡Ganaste ${a}-${b}!` : `Perdiste ${a}-${b}`}</h2>${f.por && gano ? `<p>${esc(Du.rival)} ${f.por === 'rinde' ? 'se rindió' : 'salió del partido'}.</p>` : f.nocaut ? '<p>Terminó por nocaut: diez carreras de diferencia.</p>' : ''}${UI.tabla(Du.P.map(p => EQ[p.eq]), D.c, D.lin, D.h, ENTR)}<p class="info">Bateando: ${s.h} de ${s.vb}, ${s.hr} HR, ${s.ci} CI. Lanzando: ${o.k} ${o.k === 1 ? 'ponche' : 'ponches'}.</p>${Du.fin_?.pts ? `<p class="pts"><b>+${Du.fin_.pts}</b> puntos para entrenar en tu carrera</p>` : ''}${esta ? `<button class="gran" id="otra" ${M.quiero ? 'disabled' : ''}>${M.quiero ? `Esperando a ${esc(Du.rival)}` : M.otra && Du.real ? `${esc(Du.rival)} quiere la revancha: dale` : 'Revancha'}</button>` : `<button class="gran" id="nuevo">Buscar otro rival</button>`}<button class="seg" id="sale">Salir</button>`, 'abajo tarjeta');
  if ($('#otra')) $('#otra').onclick = () => { Son.clic(); M.quiero = true; Du.S.manda('otra', 1); if (M.otra) Du.revancha(); else pintaFin(); }; if ($('#nuevo')) $('#nuevo').onclick = () => { Son.clic(); Du.sal(); buscaRival(); }; $('#sale').onclick = () => { Son.clic(); Du.sal(); verLinea(); };
}

/* ---------- Pantallas: en línea, sala y búsqueda ---------- */
let caras = '', busca = null;
const paraBuscar = () => { busca?.cierra(); busca = null; };
function aviso(t, p, b = 'Volver', f = verLinea) { if (modo !== 'menu') salirAlMenu(); UI.vista = 'aviso'; UI.panel(`<h2>${esc(t)}</h2><p>${esc(p)}</p><button class="gran" id="ok">${esc(b)}</button>`, 'abajo tarjeta'); $('#ok').onclick = () => { Son.clic(); f(); }; }
function verLinea() {
  olvidaSala(); paraBuscar(); if (Du.mesa || Du.S) Du.cierra(); if (modo !== 'menu') salirAlMenu(); else { quitar(amigos); caras = ''; hacerYo(miPerfil() || undefined); } camMenu(false); UI.vista = 'linea'; UI.tema(); Son.frasesDuelo(); const L = lin(), web = typeof Red !== 'undefined';
  UI.panel(`<h2>Jugar en línea</h2><p>Tres entradas contra otra persona. Uno lanza, el otro batea, y cambian de lado. Cada uno escoge su equipo.</p>${web ? `<button class="gran" id="reta">Retar a un amigo</button><button class="seg" id="azar">Buscar rival</button>` : `<a class="gran" id="web" href="https://analoghm.store/batazo/#linea${miPerfil() ? '=' + btoa(String.fromCharCode(...new TextEncoder().encode(JSON.stringify(aspecto(miPerfil()))))).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '') : ''}" target="_blank" rel="noopener">Jugar en analoghm.store</a>`}<button class="seg" id="maq">Practicar contra la máquina</button>${web ? `<div class="fila"><input id="cod" class="cre" maxlength="5" autocomplete="off" autocapitalize="characters" spellcheck="false" placeholder="Código de sala" aria-label="Código de sala"><button class="chip" id="entra">Entrar</button></div>` : ''}${L.g + L.p ? `<p class="nota">Tu récord en línea: ${L.g} ${L.g === 1 ? 'ganado' : 'ganados'} y ${L.p} ${L.p === 1 ? 'perdido' : 'perdidos'}.</p>` : ''}<button class="lin" id="vuelve">Volver</button>`, 'abajo');
  const con = f => () => { Son.abrir(); Son.clic(); miPerfil() ? f() : verPerfil(f); }; if (web) { $('#reta').onclick = con(() => abreSala()); $('#azar').onclick = con(buscaRival); const e = () => { const c = $('#cod').value.toLowerCase().replace(/[^a-z0-9]/g, ''); if (c.length === 5) con(() => entraSala(c))(); else $('#cod').focus(); }; $('#entra').onclick = e; $('#cod').onkeydown = x => { if (x.key === 'Enter') e(); }; } $('#maq').onclick = con(() => entraMesa({ tipo: 'maquina', dueno: true, sec: '' })); $('#vuelve').onclick = () => { Son.clic(); G ? UI.casa() : UI.portada(); };
}
function verPerfil(f) { // quien entra por un enlace y no tiene carrera arma su pelotero aquí
  UI.vista = 'perfil'; const b = UI.borr; UI.panel(`<h2>Tu pelotero</h2>${UI.editor(b, '<button class="gran" id="firmar">Continuar</button>')}`, 'abajo'); UI.atarEditor(b, PAIS[0]); hacerYo(b, PAIS[0]); camMenu(false); $('#firmar').onclick = () => { Son.abrir(); Son.clic(); b.nombre = b.nombre.trim() || 'El Prospecto'; lin().yo = aspecto(b); guardaLin(); f(); };
}
const olvidaSala = () => { try { localStorage.removeItem('batazo-sala'); } catch {} };
const entraMesa = M => { Son.frasesDuelo(); if (M.tipo === 'amigo') pon('batazo-sala', { cod: M.cod, dueno: M.dueno, t: Date.now() }); // si el teléfono recarga la página al ir a mandar el enlace, se vuelve a la misma sala
  Object.assign(M, { eq: lin().eq ?? (G ? eqLid() : null), listo: false, otro: null }); const v = Du.conecta(M); caras = ''; verMesa(); return v; };
function abreSala() { const c = Red.codigo().toLowerCase(); entraMesa({ tipo: 'amigo', dueno: true, cod: c, sec: 'amigo/' + c }); }
function entraSala(c) { entraMesa({ tipo: 'amigo', dueno: false, cod: c, sec: 'amigo/' + c }); }
async function buscaRival() {
  paraBuscar(); if (Du.mesa) Du.cierra(); if (modo !== 'menu') salirAlMenu(); quitar(amigos); caras = ''; hacerYo(miPerfil(), PAIS[0]); camMenu(false); UI.vista = 'busca'; const t0 = performance.now(); let n = 0, vivo = true;
  UI.panel('<h2>Buscando rival</h2><p id="est">Conectando…</p><div class="busca"><i></i></div><p class="nota">Si a esta hora no aparece nadie, reta a un amigo con un enlace o practica contra la máquina.</p><button class="seg" id="para">Cancelar</button>', 'abajo tarjeta'); const est = t => { if ($('#est')) $('#est').textContent = t; }; $('#para').onclick = () => { vivo = false; clearInterval(r); Son.clic(); verLinea(); };
  const r = setInterval(() => { if (UI.vista !== 'busca') return clearInterval(r); const s = Math.round((performance.now() - t0) / 1000); if (busca) est(n ? `${n === 1 ? 'Hay otra persona buscando' : `Hay ${n} personas más buscando`}. Emparejando…` : `Esperando que entre alguien · ${s} s`); }, 500);
  try { await Red.abrir(); if (!vivo || UI.vista !== 'busca') return; const b = await Red.buscar({ cuenta: x => { n = x; }, al: (sec, dueno) => { clearInterval(r); busca = null; if (!vivo || UI.vista !== 'busca') return; Son.toca('aplauso', .8, { bus: 'gente' }); const M = { tipo: 'azar', dueno, sec }; entraMesa(M); setTimeout(() => { if (Du.mesa === M && !M.otro && !Du.on) { Du.cierra(); buscaRival(); } }, 9000); } }); if (!vivo || UI.vista !== 'busca') b.cierra(); else busca = b; }
  catch (e) { console.warn('busca', e); clearInterval(r); if (vivo && UI.vista === 'busca') aviso('No hay conexión', 'No pudimos llegar a los servidores del juego en línea. Revisa tu internet y prueba otra vez.'); }
}
function ponCaras() { // los dos peloteros de frente, cada uno con el uniforme que va escogiendo
  const M = Du.mesa, o = M.otro, k = JSON.stringify([M.eq, o?.eq, o?.yo]); if (k === caras) return; caras = k; if (modo !== 'menu') return; hacerYo(miPerfil(), M.eq === null ? PAIS[0] : EQ[M.eq]); quitar(amigos);
  if (o) { yo.g.position.set(-.52, 0, -4.35); yo.g.rotation.y = .3; const m = heroe(o.yo, o.eq === null ? PAIS[0] : EQ[o.eq], false); m.g.position.set(.6, 0, -4.55); m.g.rotation.y = -.34; m.casco(false); m.puno = [.35, 1]; m.anim('menu', { ciclo: true, t: 2.4, mezcla: 0 }); Mo.S.add(m.g); amigos.push(m); } camMenu(false); if (o) { const alto = Mo.w / Mo.h < 1; Cam.va_(V(.04, 1.5, .1), V(.04, 1.14, -5), alto ? 28 : 25, 3); }
}
function verMesa() {
  const M = Du.mesa; if (!M || Du.on) return; UI.vista = 'mesa'; const o = M.otro, r = o ? esc(Du.rival) : '', amigo = M.tipo === 'amigo', yo_ = M.eq !== null ? EQ[M.eq] : null; UI.tema(yo_ || EQ[eqLid()]);
  const cab = o ? `<h2>${esc(corto(aspecto(miPerfil()).nombre))} contra ${r}</h2><p class="info">${M.choque ? `${r} ya tiene ese equipo. Escoge otro.` : M.listo ? o.listo ? 'Empezando…' : `Esperando a que ${r} escoja su equipo.` : o.listo ? `${r} ya escogió. Ahora te toca a ti.` : Du.real ? 'Escoge tu equipo. No pueden ser los dos del mismo.' : 'Escoge tu equipo para practicar.'}</p>`
    : amigo && M.dueno ? `<h2>Reta a un amigo</h2><p class="info">Mándale el enlace. Cuando entre, empiezan. No cierres esta pantalla.</p><div class="sala"><span>Código</span><b>${M.cod.toUpperCase()}</b></div><button class="gran" id="comparte">Compartir enlace</button>`
    : `<h2>Entrando a la sala</h2><p class="info">${M.tipo === 'azar' ? 'Conectando con tu rival.' : 'Esperando a quien te invitó. Si tarda, dile que abra el juego en la sala.'}</p>`;
  UI.panel(`${cab}<div class="equipos tres">${EQ.map((e, i) => { const suyo = o?.eq === i; return `<button data-e="${i}" style="${colEq(e)}" aria-pressed="${i === M.eq}" ${suyo ? 'disabled' : ''}><b>${e.ap}</b><span>${suyo ? r : e.de}</span></button>`; }).join('')}</div>${o ? `<button class="gran" id="listo" ${M.eq === null || M.listo ? 'disabled' : ''}>${M.eq === null ? 'Toca un equipo' : M.listo ? 'Listo' : `Jugar con ${yo_.art} ${yo_.ap}`}</button>` : ''}<button class="lin" id="vuelve">Salir de la sala</button>`, 'abajo'); ponCaras();
  const dime = () => Du.S?.manda('mesa', { eq: M.eq, listo: M.listo }); $$('[data-e]').forEach(x => x.onclick = () => { M.eq = +x.dataset.e; M.listo = false; M.choque = false; Son.clic(); dime(); verMesa(); yo.anim('celebra', { mezcla: .2 }); }); if ($('#listo')) $('#listo').onclick = () => { Son.abrir(); Son.clic(); M.listo = true; dime(); verMesa(); Du.arranca(); };
  if ($('#comparte')) $('#comparte').onclick = async () => { Son.abrir(); const u = `${location.origin}${location.pathname}#sala=${M.cod.toUpperCase()}`, b = $('#comparte'); if (navigator.share && matchMedia('(pointer:coarse)').matches) { try { await navigator.share({ title: 'Batazo', text: 'Te reto en Batazo: tres entradas y cada uno escoge su equipo.', url: u }); return; } catch (e) { if (e.name === 'AbortError') return; } } try { await navigator.clipboard.writeText(u); b.textContent = 'Enlace copiado'; } catch { b.textContent = u.replace(/^https?:\/\//, ''); } };
  $('#vuelve').onclick = () => { Son.clic(); verLinea(); };
}
function dice(t) { const e = $('#dice'); e.textContent = t; e.className = ''; void e.offsetWidth; e.className = 've'; }
// Enlaces: #sala=CODIGO entra a la sala de un amigo; #linea abre el juego en línea. Si había un partido a medias, se ofrece volver
Du.enlace = () => {
  const h = location.hash, m = h.match(/^#sala=([a-z0-9]{5})$/i), l = h.match(/^#linea(?:=([\w-]{10,900}))?$/), g = lee('batazo-duelo'); if (l?.[1] && !G && !lin().yo) try { lin().yo = aspecto(JSON.parse(new TextDecoder().decode(Uint8Array.from(atob(l[1].replace(/-/g, '+').replace(/_/g, '/')), c => c.charCodeAt(0))))); guardaLin(); } catch {} // el pelotero llega con el enlace
  if (m || l) try { history.replaceState(null, '', location.pathname); } catch {}
  if (typeof Red === 'undefined') return false;
  if (g?.D && !g.D.fin && Date.now() - g.t < 90000 && g.sec) { const riv = aspecto(g.P?.[1 - g.soy]?.yo); UI.vista = 'aviso'; UI.panel(`<h2>Tienes un partido a medias</h2><p>Estabas jugando en línea contra ${esc(riv.nombre)}.</p><button class="gran" id="ok">Volver al partido</button><button class="lin" id="no">Dejarlo</button>`, 'abajo tarjeta'); camMenu(false); $('#no').onclick = () => { Du.olvida(); Du.enlace_ = null; m ? verInvita(m[1]) : UI.portada(); }; $('#ok').onclick = () => { Son.abrir(); try { sessionStorage.batazoPid = g.pid; } catch {} Du.pid_ = g.pid; Du.soy = g.soy ? 1 : 0; Du.P = [0, 1].map(i => ({ yo: aspecto(g.P[i].yo), eq: ent_(g.P[i].eq, 0, 5) })); Du.D = Re.limpia(g.D); Du.rival = corto(riv.nombre); const M = { tipo: 'amigo', dueno: !!g.dueno, cod: g.cod, sec: g.sec, vuelve: true, eq: Du.P[Du.soy].eq, listo: true, otro: null }; UI.panel(`<h2>Volviendo al partido</h2><p>Buscando a ${esc(Du.rival)}…</p>`, 'abajo tarjeta'); Du.conecta(M); setTimeout(() => { if (Du.mesa === M && M.vuelve) { Du.cierra(); Du.olvida(); aviso('El partido terminó', `${Du.rival} ya no está en la sala.`); } }, 15000); }; return true; }
  if (m) { verInvita(m[1]); return true; } if (l) { verLinea(); return true; }
  const s = lee('batazo-sala'); if (s && /^[a-z0-9]{5}$/.test(s.cod) && Date.now() - s.t < 20 * 60000 && miPerfil()) { entraMesa({ tipo: 'amigo', dueno: !!s.dueno, cod: s.cod, sec: 'amigo/' + s.cod }); return true; } return false;
};
function verInvita(c) { c = c.toLowerCase(); UI.vista = 'invita'; UI.tema(); UI.panel(`${logo}<p class="lema">Te retaron a un duelo: tres entradas y cada uno escoge su equipo.</p><button class="gran" id="empezar">Aceptar el reto</button>`, 'portada'); $('#empezar').onclick = () => { Son.abrir(); Son.clic(); const f = () => entraSala(c); miPerfil() ? f() : verPerfil(f); }; }
