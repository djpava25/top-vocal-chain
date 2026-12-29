// El modo de mirar: los dos equipos juegan solos y uno los ve. Cámaras, velocidad, juegos seguidos y torneos que corren solos.
const Ver = { velo: 1 };
{
  const A = UI.acc, L = Pa.lado, hy = Math.hypot, va = V(), vb = V(), vc = V(), vert = () => Mo.w < Mo.h * 1.08, N_ = id => elEq(id);
  Ver.on = () => !!Pa.c?.mira;
  const fila = c => c.d.nom ? c.d.nom[0] + '. ' + c.d.ape : c.d.ape;

  /* ---------- Cámaras ---------- */
  const CAMS = [['auto', 'Automática'], ['tv', 'Televisión'], ['fila', 'Primera fila'], ['aro', 'Detrás del aro'], ['atras', 'Desde atrás'], ['arriba', 'Desde arriba'], ['libre', 'Libre']];
  const camN = k => (CAMS.find(c => c[0] === k) || CAMS[0])[1]; if (!CAMS.some(c => c[0] === Ajustes.camV)) Ajustes.camV = 'auto';
  // lente para que a lo ancho quepan m metros a d metros de distancia (la cámara mide por el lado corto de la pantalla)
  const abre = (m, d, lo, hi) => clamp(2 * Math.atan(m / 2 / d * Math.min(1, Mo.h / Mo.w)) / RAD, lo, hi);
  const Li = { az: .55, el: .40, d: 13 }; Ver.li = Li; // la cámara libre: vuelta, altura y distancia
  const techo = si => { const c = Arena.cubo?.(); if (c && c.visible !== si) c.visible = si; }; Ver.techo = techo;
  let pintada = '', lado = 1, tL = 0; Ver.tras = () => ['aro', 'atras', 'libre', 'arriba', 'raya1'].includes(pintada);
  const pone = (n, dt, corte) => { // deja en va, vb y f dónde va la cámara n
    const x = TV.bx, z = TV.bz, V_ = vert(); let f = 30, k = 7, cubo = n !== 'arriba';
    if (n === 'atras') { const q = L(Pa.pos ?? 0); if (q !== lado && (corte || (tL += dt) > .45 && Bola.est !== 'aire' && (q * Bola.p.x > -3 || tL > 9))) { lado = q; tL = 0; corte = true; } else if (q === lado) tL = 0; const l = lado, s = l * x, D = (V_ ? 8.8 : 8.2) - 2.0 * smooth((s - 2) / 9), cx = l * Math.max(s - D, -19.4), y = lerp(V_ ? 8.3 : 7.2, V_ ? 5.6 : 4.5, smooth((s + 13) / 17)); va.set(cx, y, z * .56); vb.set(l * Math.min(s + (V_ ? 2.3 : 3.4), 13.2), V_ ? .7 : 1.0, z * .60); f = V_ ? 39 : 38; }
    else if (n === 'fila') { va.set(clamp(x * .80, -11, 11), 1.5, 9.7); vb.set(x, V_ ? 1.25 : 1.45, clamp(z * .35, -3, 1.5)); f = V_ ? 29 : abre(9.4, 9.2, 34, 50); k = 5; }
    else if (n === 'aro') { const b = Bola.p.x; if (b * lado < -2.2) { lado = -lado; corte = true; } va.set(lado * 15.1, V_ ? 4.7 : 4.1, 1.5); vb.set(lado * lerp(5.5, 8.4, clamp((lado * x - 2) / 9)), V_ ? .4 : 1.1, z * .45 - .1); f = V_ ? 40 : 52; k = 4; }
    else if (n === 'arriba') { if (V_) { const c = clamp(x, -9.5, 9.5); va.set(c - 4.6, 12.2, z * .45); vb.set(c + .5, 0, z * .45); f = 37; } else { va.set(x * .80, 11.5, 7.4); vb.set(x * .80, 0, z * .12 - .3); f = 50; } k = 4; }
    else if (n === 'libre') { const c = Math.cos(Li.el); vb.set(clamp(x, -11, 11), 1.1, clamp(z, -5, 5)); va.set(vb.x + Math.sin(Li.az) * c * Li.d, vb.y + Math.sin(Li.el) * Li.d, vb.z + Math.cos(Li.az) * c * Li.d); const cu = Math.max(Math.abs(va.x), Math.abs(va.z)) < 6 && va.y > 7.4; if (cu) cubo = false; const fu = Math.max(Math.abs(va.x) - 18.5, Math.abs(va.z) - 12.2, 0); va.y = Math.max(va.y, .5, fu > 0 ? 2.5 + fu * .52 : 0); f = V_ ? 30 : 40; k = 9; }
    else { const at = L(Pa.pos ?? 0), an = Mo.w / Mo.h, ce = smooth((Math.abs(x) - 5) / 7), tx = clamp(x * .90 + at * 1.1, -9.8, 9.8); if (V_) { const t = clamp(x * .96 + at * .9, -10.6, 10.6); va.set(t * .88, 9.4, 17.4); vb.set(t, .55, -1.0 + z * .16); f = abre(8.0 - ce * .8, 19.2, 18, 30); } else { va.set(tx * .84, 6.3 - ce * .5, 17.9); const ce_ = smooth((z - 2.4) / 4.6); vb.set(tx, 1.25 - .36 * ce_ * (Bola.p.y > 3.2 ? .3 : 1), -.7 + z * .13 + 1.9 * ce_); f = (an > 1.6 ? 23.4 : 26.5) - ce * 1.7; } }
    techo(cubo); Cam.va = Cam.vx = 0; if (n !== pintada) { pintada = n; corte = true; } if (corte) Cam.corte(va, vb, f); else Cam.va_(va, vb, f, k); TV.lente(va.distanceTo(vb), 8.8, 1.45); TV.rumbo = Math.PI; };

  /* ---------- El director: tomas cortas cuando la bola está muerta ---------- */
  const D = { base: null, toma: null, prox: null, tl: 0 };
  // el ángulo que menos gente tiene por el medio
  const limpio = (j, dis, al, an = j.ang, L_ = [-.95, -.45, .45, .95, 0]) => { let m = 1e9, q = null; for (const g of L_) { const a = an + g, x = j.x + Math.sin(a) * dis, z = j.z + Math.cos(a) * dis; let p = Math.abs(g) * .25 + (Math.abs(z) > 11 || Math.abs(x) > 17.5 ? 3 : 0); for (const o of [...Pa.J, ...Pa.arb]) { if (o === j) continue; const dx = x - j.x, dz = z - j.z, u = ((o.x - j.x) * dx + (o.z - j.z) * dz) / (dis * dis); if (u < .05 || u > 1.25) continue; const d = hy(j.x + dx * u - o.x, j.z + dz * u - o.z); if (d < .7) p += (.7 - d) * 5 * (.4 + u); } if (p < m) { m = p; q = V(x, al, z); } } return [q, m]; };
  const pide = (o, en, s) => { if (Ajustes.camV !== 'auto' || Ver.velo > 1 || D.toma || D.prox) return; D.prox = { ...o, en, s }; };
  const abreToma = o => { if (o.tipo === 'cara') { const j = o.j; if (!Pa.J.includes(j)) return null; const l = L(j.eq), [p, m] = o.vuelve ? limpio(j, 8.2, 1.45 * j.P.esc, angDe(-l, clamp(-j.z * .12, -.5, .5)), [-.16, .16, -.34, .34, .02]) : limpio(j, vert() ? 3.5 : 3.9, 1.5 * j.P.esc); if (m > 1.6) return null; return { ...o, p, t: 0, f: 0 }; } if (o.tipo === 'coach') { const x = (o.k ? 1 : -1) * 3.3; return { ...o, p: V(x * 1.35, 1.55, -5.6), m: V(x, 1.35, -9), t: 0 }; } return null; };
  const tomaTick = dt => {
    const t = D.toma; t.t += dt; if (t.tipo === 'cara') { const j = t.j; vb.set(j.x + j.vx * .09, ((vert() ? 1.45 : 1.38) + Math.max(0, j.P.alza)) * j.P.esc, j.z + j.vz * .09); const d = t.p.distanceTo(vb); if (d < 1.9 || !Pa.J.includes(j)) return false; const f = clamp(2 * Math.atan((vert() ? .50 : .60) / d) / RAD, 7, 34); if (t.t <= dt * 1.01) Cam.corte(t.p, vb, f); else Cam.va_(t.p, vb, f, 9); Mo.lente.set(d, .9, .8, 0); Arena.foco(vc.set(j.x, 0, j.z), 7); }
    else { if (t.t <= dt * 1.01) Cam.corte(t.p, t.m, vert() ? 22 : 27); Mo.lente.set(t.p.distanceTo(t.m), 1.0, 1.0, 0); Arena.foco(vc.copy(t.m).setY(0), 7); } Cam.va = Cam.vx = 0; return t.t < t.s; };
  // los tiros libres: de frente al que tira y, en el último, por la espalda
  const raya = corte => { const l = Pa.lib, a = l.a, k = L(a.eq), V_ = vert(), at = l.n > 1 && l.q <= (l.est === 'va' ? 0 : 1); if (at) { va.set(a.x - k * (V_ ? 4.6 : 4.9), V_ ? 2.6 : 2.35, a.z + (V_ ? .9 : 2.1)); vb.set(k * (V_ ? 11.6 : 10.6), V_ ? 1.9 : 1.62, V_ ? -.15 : -.1); } else { va.set(k * 14.4, 2.5, 2.7); vb.set(k * 8.2, 1.62, .05); } const f = at ? (V_ ? 33 : 35) : V_ ? 19 : 21, n = at ? 'raya2' : 'raya1'; Cam.va = Cam.vx = 0; if (pintada !== n) { pintada = n; Cam.corte(va, vb, f); } else Cam.va_(va, vb, f, 5); TV.lente(6.6, 4.4, .95); Arena.foco(vc.set(k * 8, 0, 0), 9); };
  TV.mira = (dt, corte) => {
    const b = Bola.p, u = corte ? 1 : 1 - Math.exp(-dt * (Ajustes.camV === 'fila' ? 3.6 : 2.7)); TV.bx += (clamp(b.x, -13.6, 13.6) - TV.bx) * u; TV.bz += (clamp(b.z, -7, 7) - TV.bz) * u; const c = Ajustes.camV; if (corte) pintada = '';
    if (c === 'auto') {
      if (D.prox && (D.prox.en -= dt) <= 0) { const o = D.prox; D.prox = null; D.toma = abreToma(o); if (D.toma) pintada = ''; }
      if (D.toma) { const viva = Pa.fase === 'juego' && Pa.cruzo || Pa.fase === 'libres'; if (!viva && tomaTick(dt)) return; D.toma = null; pintada = ''; }
      if (Pa.fase === 'libres' && Pa.lib) return raya();
    } else D.toma = D.prox = null;
    pone(c === 'auto' ? D.base || (vert() ? 'atras' : 'tv') : c, dt, false); Arena.foco(vb.set(clamp(TV.bx, -9, 9), 0, 0), 11.5); };
  const ponCam = (k, avisa = true) => { Ajustes.camV = k; guardaAj(); D.toma = D.prox = D.base = null; pinta(); if (avisa && Ver.on() && UI.modo === 'juego') UI.dice('Cámara: ' + camN(k)); };
  A.verCam = () => { const i = CAMS.findIndex(c => c[0] === Ajustes.camV); ponCam(CAMS[(i + 1) % CAMS.length][0], false); despierta(); };
  A.verCamDe = b => { ponCam(b.dataset.v, false); b.parentElement.querySelectorAll('button').forEach(x => x.setAttribute('aria-pressed', x === b)); };

  /* ---------- Botones de quien mira ---------- */
  const VEL = [1, 2, 4]; const ponVel = v => { Ver.velo = v; TV.repes = Ajustes.repes && v < 4; D.toma = D.prox = null; pinta(); };
  A.verVel = () => { ponVel(VEL[(VEL.indexOf(Ver.velo) + 1) % 3]); despierta(); };
  const pinta = () => { const m = $('#mira'); if (!m) return; const s = m.querySelectorAll('span'), k = m.querySelectorAll('kbd'); s[0].textContent = camN(Ajustes.camV); s[1].textContent = Ver.velo + 'x'; k[0].textContent = Control.pinta('y'); k[1].textContent = Control.pinta('x'); };
  // los botones se apagan solos para que se vea el juego limpio
  let tQ = 0; const despierta = Ver.despierta = () => { const h = $('#hud'); h.classList.remove('quieto'); clearTimeout(tQ); tQ = setTimeout(() => h.classList.add('quieto'), 4500); };
  Ver.hud = () => { const s = Ver.on(), h = $('#hud'); h.classList.toggle('mira', s); $('#mira').hidden = !s; if (s) { pinta(); despierta(); } };
  // que el teléfono no apague la pantalla mientras uno mira
  let luz = null; const vela = async si => { try { if (!si) { const l = luz; luz = null; await l?.release?.(); } else if (!luz) { luz = await navigator.wakeLock?.request('screen') || null; luz?.addEventListener?.('release', () => { luz = null; }); } } catch { luz = null; } }; Ver.vela = vela;

  /* ---------- Empezar, terminar y coger el control ---------- */
  let ultD = -99, dichos = {}; const limpia = () => { D.toma = D.prox = D.base = null; pintada = ''; };
  Ver.empieza = c => { limpia(); ultD = -99; dichos = {}; lado = L(0); clearInterval(rel); Ver.hud(); vela(!!c.mira); if (c.mira) TV.repes = Ajustes.repes && Ver.velo < 4; };
  Ver.config = (a, b, o = {}) => ({ eq: [a, b], mira: true, mio: 0, cuarto: (Ajustes.minV || 3) * 60, dif: 1, modo: 'equipo', titulo: LIGAS[N_(a).liga].largo, sub: 'Juegan solos', ...o });
  // uno coge el control de un equipo, o lo suelta para que sigan solos
  Ver.toma = k => { const c = Jue.c; if (!c || !Pa.on) return; c.mira = Pa.c.mira = Pa.c.auto = false; c.mio = Pa.mio = k; c.cuenta = false; Pa.modo = 'equipo'; Pa.dif = c.dif = Pa.dm = Dif.i(); Pa.cu = Bola.due?.eq === k ? Bola.due : Pa.eq[k].J.find(j => j.h === Bola.due) || Pa.eq[k].J[0]; limpia(); Mando.limpia(); TV.modo = Ajustes.cam; TV.repes = Ajustes.repes; Ver.hud(); UI.hud(); vela(false); TV.sigue(0, true); };
  Ver.suelta = () => { const c = Jue.c; if (!c || !Pa.on) return; c.mira = Pa.c.mira = Pa.c.auto = Pa.c.repes = true; Pa.modo = 'mira'; Pa.mio = -1; Pa.cu = null; Pa.dif = 1; Pa.pideB = null; Mando.limpia(); limpia(); lado = Math.sign(Bola.p.x) || 1; Ver.hud(); UI.hud(); vela(true); TV.repes = Ajustes.repes && Ver.velo < 4; TV.marcas(); TV.sigue(0, true); };
  A.verToma = b => { const k = +b.dataset.v, e = Pa.eq[k].e; Ver.toma(k); A.seguir(); UI.dice('Ahora tú llevas a ' + e.n + '.'); };
  A.verSuelta = () => { Ver.suelta(); A.seguir(); UI.dice('Ahora juegan solos.'); };
  A.verAdelanta = () => { $('#pausa').hidden = true; UI.modo = 'rapido'; Pa.pausa = false; if (window.Son) Son.entre?.(false); $('#hud').classList.add('solo'); TV.borra(); limpia(); UI.dice(`Adelantando hasta el final del ${Pa.per > 4 ? 'tiempo extra' : 'cuarto'}.`); };
  Ver.chips = () => `<div class="op"><p>Cámara</p><div class="chips">${CAMS.map(([k, n]) => `<button data-a="verCamDe" data-v="${k}" aria-pressed="${k === Ajustes.camV}">${n}</button>`).join('')}</div></div>`;
  Ver.pausa = () => `<div class="op"><p>Jugar tú desde aquí</p><div class="eqs">${[0, 1].map(k => `<button data-a="verToma" data-v="${k}" style="${est_(Pa.eq[k].e)}"><b>${esc(Pa.eq[k].e.n)}</b></button>`).join('')}</div></div>${Ver.chips()}<button class="seg centro" data-a="verAdelanta">Adelantar ${Pa.per > 4 ? 'el tiempo extra' : 'este cuarto'}</button>`;

  /* ---------- Lo que se va diciendo en pantalla ---------- */
  const dato = t => { if (Pa.reloj - ultD < 16) return; ultD = Pa.reloj; UI.dice(t); };
  Ver.ev = (n, d) => {
    const c = Jue.c; if (n === 'cambio') { D.base = null; return; }
    if (n === 'canasta' && d.tipo !== 'libre') { const j = d.j, s = j.est, dif = Math.abs(Pa.pts[0] - Pa.pts[1]), ap = Pa.per >= 4 && Pa.t < 50 && dif <= 6; if (!TV.hayCola() && !ap && Pa.t > 5 && (d.vale === 3 || d.tipo === 'donqueo' || rnd() < .5)) pide({ tipo: 'cara', j, vuelve: 1 }, d.tipo === 'donqueo' ? 1.15 : .6, 2.0);
      if (d.vale === 3 && s.t3m >= 3) dato(`${j.d.ape} ya lleva ${s.t3m} triples.`); else if (s.pts >= 8) { const m = Math.floor(s.pts / 4), k = j.d.ape + j.eq; if ((dichos[k] || 1) < m) { dichos[k] = m; dato(`${j.d.ape} lleva ${s.pts} puntos.`); } } }
    if (n === 'falta') pide(rnd() < .65 ? { tipo: 'cara', j: d.a } : { tipo: 'cara', j: d.j }, .5, 1.6); if (n === 'violacion') pide(rnd() < .5 ? { tipo: 'coach', k: d.eq } : { tipo: 'cara', j: Pa.eq[d.eq].J[Math.floor(rnd(5))] }, .35, 1.5);
    if (n === 'saque' && !d.d.fondo) { if (Ajustes.camV === 'auto' && Ver.velo === 1) { const r = rnd(); D.base = r < .20 ? 'fila' : r < .38 ? 'aro' : null; if (D.base === 'aro') lado = L(d.d.eq); } if (Pa.per >= 3 && Pa.reloj - ultD > 30) { const T = [...Pa.J].sort((a, b) => b.est.pts - a.est.pts)[0], R_ = [...Pa.J].sort((a, b) => b.est.ro + b.est.rd - a.est.ro - a.est.rd)[0], re = R_.est.ro + R_.est.rd; if (rnd() < .5 && re >= 5) dato(`${R_.d.ape} es el líder en rebotes, con ${re}.`); else if (T.est.pts >= 6) dato(`${T.d.ape} es el mejor anotador, con ${T.est.pts}.`); } } };

  /* ---------- Presentación, descansos y final ---------- */
  let rel = 0; // cuenta regresiva en un botón: si nadie toca nada, sigue sola
  const cuenta = (n, f) => { clearInterval(rel); const e0 = $('#cta'); if (!e0) return; e0.textContent = n; rel = setInterval(() => { const e = $('#cta'); if (!e) { clearInterval(rel); return; } if (document.hidden) return; if (--n <= 0) { clearInterval(rel); f(); } else e.textContent = n; }, 1000); }; Ver.para = () => clearInterval(rel);
  Ver.presenta = async (hasta, vivo, salto) => { for (const s of [0, 1]) { await TV.quinteto(s, hasta, vivo, .56); if (!vivo() || salto()) return; } }; // los cinco de cada equipo, con sus nombres
  const todos = k => [...new Set([...(Pa.eq[k].todos || []), ...Pa.eq[k].J])], mejor = J => J.slice().sort((a, b) => UI.valor(b.est) - UI.valor(a.est))[0]; let vD = 0;
  const pes = (E, v, a) => `<div class="tabs">${E.map((e, i) => `<button data-a="${a}" data-v="${i}" aria-pressed="${i === v}">${esc(e.n)}</button>`).join('')}</div>`;
  const pDesc = () => { const m = Pa.per === 2, te = Pa.per >= 4, B = [0, 1].map(k => mejor(todos(k))); UI.panel(`${UI.cab(te ? 'Tiempo extra' : m ? 'Media cancha' : 'Fin del ' + ['', 'primero', 'segundo', 'tercero'][Pa.per])}${UI.tanteo([Pa.eq[0].e, Pa.eq[1].e], Pa.pts)}${UI.linea([Pa.eq[0].e, Pa.eq[1].e], Pa.lin, Pa.pts)}${B.map((j, k) => UI.destaca(j.d, j.est, Pa.eq[k].e, 'El mejor de ' + esc(Pa.eq[k].e.n))).join('')}<button class="gran" data-a="sigueCuarto">${te ? 'Al tiempo extra' : m ? 'A la segunda mitad' : 'Al ' + ['', 'segundo', 'tercero', 'cuarto'][Pa.per] + ' cuarto'}<small id="cta"></small></button>${pes([Pa.eq[0].e, Pa.eq[1].e], vD, 'verCajaD')}${UI.caja(todos(vD))}`, { e: Pa.eq[Pa.pts[1] > Pa.pts[0] ? 1 : 0].e }); };
  Ver.cuarto = () => { limpia(); vD = 0; pDesc(); cuenta(9, () => A.sigueCuarto()); };
  A.verCajaD = b => { vD = +b.dataset.v; pDesc(); cuenta(14, () => A.sigueCuarto()); };

  /* ---------- Escoger qué mirar ---------- */
  const R = Ver.R = Object.assign({ que: 'juego', liga: 'tbs', a: 'bameso', b: 'mauricio', paso: 0, sig: 'otro', tl: 'tbs', solo: 1 }, lee('ver')); if (!LIGAS[R.liga]) R.liga = 'tbs'; Ajustes.minV ??= 3;
  const SIG = [['otro', 'Viene otro juego'], ['gana', 'El que gana se queda'], ['para', 'Se para ahí']], op = (t, k, l, v) => `<div class="op"><p>${t}</p><div class="chips">${l.map(([a, b]) => `<button data-a="verOp" data-k="${k}" data-v="${a}" aria-pressed="${String(a) === String(v)}">${b}</button>`).join('')}</div></div>`;
  const cabeza = () => `${UI.cab('Ver jugar', 'portada')}<div class="tabs"><button data-a="verQue" data-v="juego" aria-pressed="${R.que === 'juego'}">Un juego</button><button data-a="verQue" data-v="torneo" aria-pressed="${R.que === 'torneo'}">Un torneo entero</button></div>`;
  const pJuego = () => { const l = LIGAS[R.liga].eq; if (!l.includes(R.a)) R.a = l[0]; if (!l.includes(R.b) || R.b === R.a) R.b = l.find(x => x !== R.a); const a = N_(R.a), b = N_(R.b); UI.panel(`${cabeza()}${UI.vs(a, b, `<span>Casa</span><b>${esc(a.n)}</b>`, `<span>Visita</span><b>${esc(b.n)}</b>`)}<button class="gran" data-a="verYa">Ver el juego<small>Ellos juegan solos</small></button><div class="tabs">${Object.entries(LIGAS).filter(([k]) => k !== 'barrio').map(([k, q]) => `<button data-a="verLiga" data-v="${k}" aria-pressed="${k === R.liga}">${q.n}</button>`).join('')}</div><div class="op"><div class="chips"><button data-a="verPaso" data-v="0" aria-pressed="${!R.paso}">El de la casa</button><button data-a="verPaso" data-v="1" aria-pressed="${!!R.paso}">El visitante</button><button data-a="verAzar">Al azar</button></div></div><div class="eqs">${l.map(id => Menu.teja(id, id === (R.paso ? R.b : R.a), 'verEq')).join('')}</div>${op('Minutos por cuarto', 'minV', [1, 2, 3, 5, 10].map(m => [m, m]), Ajustes.minV)}${op('Cuando se acabe', 'sig', SIG, R.sig)}`, { e: a }); pon('ver', R); };
  const pinta_ = () => { UI.modo = 'menu'; Menu.fondo(R.a); R.que === 'torneo' ? pTorneo() : pJuego(); }, quieto = f => { const y = $('#panel').scrollTop; f(); $('#panel').scrollTop = y; };
  A.ver = () => pinta_(); A.verQue = b => { R.que = b.dataset.v; pinta_(); pon('ver', R); }; A.verLiga = b => { R.liga = b.dataset.v; quieto(pJuego); }; A.verPaso = b => { R.paso = +b.dataset.v; quieto(pJuego); };
  A.verEq = b => { const v = b.dataset.v; if (R.paso) { if (v === R.a) R.a = R.b; R.b = v; } else { if (v === R.b) R.b = R.a; R.a = v; R.paso = 1; } quieto(pJuego); };
  A.verOp = b => { const k = b.dataset.k, v = b.dataset.v; if (k === 'minV') { Ajustes.minV = +v; guardaAj(); } else R[k] = k === 'solo' ? +v : v; pon('ver', R); b.parentElement.querySelectorAll('button').forEach(x => x.setAttribute('aria-pressed', x === b)); };
  const azar = (l, no = []) => { let q = l.filter(x => !no.includes(x)); if (!q.length) q = l; return q[Math.floor(rnd(q.length))]; };
  A.verAzar = () => { const l = LIGAS[R.liga].eq; R.a = azar(l); R.b = azar(l, [R.a]); quieto(pJuego); };
  A.verYa = () => { Ver.sigue = null; Jue.jugar(Ver.config(R.a, R.b, { sub: `Cuatro cuartos de ${Ajustes.minV} ${Ajustes.minV > 1 ? 'minutos' : 'minuto'}` })); };

  /* ---------- Se acabó: qué viene ahora ---------- */
  const pFin = (r, c, v = 0) => { const g = r.mio, E = [N_(r.eq[g]), N_(r.eq[1 - g])], s = r.sig; let pie = '';
    if (c.alFin) pie = `<button class="gran" data-a="finListo">${c.alFinTxt || 'Seguir'}<small id="cta"></small></button>`;
    else if (s) pie = `<button class="gran" data-a="verSig">Ahora: ${esc(N_(s[0]).n)} vs. ${esc(N_(s[1]).n)}<small id="cta"></small></button><button class="seg" data-a="verParar">Parar aquí</button>`; else pie = `<button class="gran" data-a="ver">Ver otro juego</button><button class="seg" data-a="revancha">Que se repita este</button>`;
    UI.panel(`${UI.cab('Ganó ' + esc(E[0].n), c.alFin ? '' : 'portada')}${r.racha > 1 ? `<p class="aviso">${esc(E[0].n)} lleva ${r.racha} juegos ganados al hilo.</p>` : ''}${UI.tanteo([N_(r.eq[0]), N_(r.eq[1])], r.pts)}${UI.linea([N_(r.eq[0]), N_(r.eq[1])], r.lin, r.pts)}${UI.destaca(r.mvp, r.J.flat().find(q => q.d === r.mvp)?.est, E[0], 'El mejor del juego')}${pie}${pes(E, v, 'verCajaF')}${UI.caja(r.J[v ? 1 - g : g])}`, { e: E[0] }); };
  Ver.fin = (r, c) => { vela(!!(c.alFin || R.sig !== 'para')); if (!c.alFin && R.sig !== 'para') { const g = r.eq[r.mio], p = r.eq[1 - r.mio], l = LIGAS[N_(g).liga]?.eq || LIGAS.tbs.eq, h = Ver.racha; Ver.racha = h && h.id === g ? { id: g, n: h.n + 1 } : { id: g, n: 1 }; if (R.sig === 'gana') { r.racha = Ver.racha.n; r.sig = [g, azar(l, [g, p])]; } else { const a = azar(l, [g, p]); r.sig = [a, azar(l, [g, p, a])]; } } pFin(r, c); if ($('#cta')) cuenta(12, () => c.alFin ? A.finListo() : A.verSig()); };
  A.verCajaF = b => { pFin(Jue.res, Jue.c, +b.dataset.v); if ($('#cta')) cuenta(16, () => Jue.c.alFin ? A.finListo() : A.verSig()); };
  A.verSig = () => { clearInterval(rel); const s = Jue.res?.sig; if (!s) return A.ver(); Jue.jugar(Ver.config(s[0], s[1], { sub: R.sig === 'gana' ? `${N_(s[0]).n} se quedó en la cancha` : 'Juegan solos' })); };
  A.verParar = () => { clearInterval(rel); techo(true); vela(false); UI.cortina(() => { Jue.quita(); $('#hud').hidden = true; if (window.Son) Son.menu?.(); A.ver(); }); };

  /* ---------- Un torneo entero, sin equipo de uno ---------- */
  const guarda = () => pon('torneo-ver', Ver.T); Ver.T = lee('torneo-ver'); let tab = 'hoy';
  // el juego más bueno del día: los dos mejores que se enfrentan
  const bueno = T => { const l = Tor.dia(T); let m = -1e9, q = 0; l.forEach((h, i) => { const f = h.eq.reduce((s, id) => s + Tor.fuerza(id, T) + (T.fase === 'regular' ? (T.tab[id].g - T.tab[id].p) * 1.5 : 0), 0) - Math.abs(Tor.fuerza(h.eq[0], T) - Tor.fuerza(h.eq[1], T)); if (f > m) { m = f; q = i; } }); return q; };
  const pTorneo = () => { const T = Ver.T; if (!T) { UI.panel(`${cabeza()}<p class="cuento">Todos los equipos juegan solos hasta que haya campeón. Tú escoges cuál juego ver cada día y los demás se simulan.</p><div class="op"><p>Cuál torneo</p><div class="chips">${['tbs', 'lnb', 'uni', 'may'].map(k => `<button data-a="verTl" data-v="${k}" aria-pressed="${k === R.tl}">${LIGAS[k].n}</button>`).join('')}</div></div>${op('Minutos por cuarto', 'minV', [1, 2, 3, 5, 10].map(m => [m, m]), Ajustes.minV)}${op('Al terminar un juego', 'solo', [[1, 'Sigue con el próximo'], [0, 'Me espera']], R.solo)}<button class="gran" data-a="verTnuevo">Empezar el torneo</button>`); return; }
    const l = Tor.dia(T); let c = ''; if (T.fase === 'fin') { Menu.heroe(T.camp, 0, 1); const k = N_(T.camp); c = `<p class="cuento">${esc(k.n)} es el campeón. Le ganó la final a ${esc(N_(T.sub).n)}.</p>${Tor.llave(T)}<button class="gran" data-a="verTborra" data-ok="1">Empezar otro torneo</button>`; }
    else if (tab === 'hoy') { const q = bueno(T), rec = id => { const x = T.tab[id]; return `${x.g} y ${x.p}`; }; c = `<p class="eti">${l[0].txt}. Escoge el juego que quieres ver.</p><div class="of">${l.map((h, i) => { const [a, b] = h.eq.map(N_), s = h.serie; return `<button data-a="verTj" data-v="${i}" style="${est_(a)}"><b>${esc(a.n)} vs. ${esc(b.n)}</b><strong>${i === q ? 'El mejor' : 'Ver'}</strong><span>${s ? `La serie va ${s.m[s.eq.indexOf(h.eq[0])]} a ${s.m[s.eq.indexOf(h.eq[1])]}` : `${rec(h.eq[0])} contra ${rec(h.eq[1])}`}</span></button>`; }).join('')}</div><button class="seg" data-a="verTpasa">Pasar este día sin ver</button>${Tor.ayer(T)}`; }
    else c = T.fase === 'regular' ? Tor.tabla(T) : Tor.llave(T) + Tor.tabla(T);
    UI.panel(`${cabeza()}${T.fase !== 'fin' ? `<div class="op"><div class="chips"><button data-a="verTab" data-v="hoy" aria-pressed="${tab === 'hoy'}">Los juegos de hoy</button><button data-a="verTab" data-v="tabla" aria-pressed="${tab !== 'hoy'}">${T.fase === 'regular' ? 'La tabla' : 'Las series'}</button></div></div>` : ''}${c}${T.fase !== 'fin' ? op('Al terminar un juego', 'solo', [[1, 'Sigue con el próximo'], [0, 'Me espera']], R.solo) + '<button class="lin" data-a="verTborra">Dejar este torneo</button>' : ''}`, { e: T.camp ? N_(T.camp) : null }); };
  A.verTl = b => { R.tl = b.dataset.v; pon('ver', R); quieto(pTorneo); }; A.verTab = b => { tab = b.dataset.v; pTorneo(); }; A.verTnuevo = () => { Ver.T = Tor.nuevo(R.tl, null); tab = 'hoy'; guarda(); pTorneo(); };
  A.verTborra = b => { if (!b.dataset.ok) { b.dataset.ok = 1; b.textContent = 'Toca otra vez para borrarlo'; return; } Ver.T = null; pon('torneo-ver', null); pTorneo(); }; A.verTpasa = () => { Ver.T.ojo = -1; Tor.juega(Ver.T); guarda(); pTorneo(); };
  const verDia = i => { const T = Ver.T; T.ojo = i; const h = Tor.dia(T)[i], s = h.serie, rec = h.eq.map(id => s ? `Serie: ${s.m[s.eq.indexOf(id)]}` : `${T.tab[id].g} y ${T.tab[id].p}`); const cierra = r => { Tor.juega(T, r); guarda(); const sigue = R.solo && T.fase !== 'fin'; if (sigue) return verDia(bueno(T)); UI.cortina(() => { Jue.quita(); $('#hud').hidden = true; if (window.Son) Son.menu?.(); R.que = 'torneo'; tab = 'hoy'; pinta_(); }); };
    Jue.jugar(Ver.config(h.eq[0], h.eq[1], { titulo: LIGAS[T.liga].largo, sub: h.txt, rec, fase: T.fase, alFinTxt: 'Seguir el torneo', alFin: r => cierra(r.pts), alSalir: () => { R.que = 'torneo'; if (window.Son) Son.menu?.(); pinta_(); } })); };
  A.verTj = b => verDia(+b.dataset.v);

  /* ---------- Dedos, ratón y teclas para quien mira ---------- */
  // pasa a la cámara libre desde donde esté la cámara en ese momento
  const libre = () => { if (Ajustes.camV === 'libre') return; const p = Mo.C.position, x = p.x - TV.bx, z = p.z - TV.bz, y = p.y - 1.1, d = Math.hypot(x, y, z); Li.d = clamp(d, 5, 24); Li.az = Math.atan2(x, z); Li.el = clamp(Math.asin(clamp(y / (d || 1), -1, 1)), .06, 1.35); ponCam('libre'); };
  Ver.mueve = (a, b, z) => { libre(); despierta(); Li.az -= a; Li.el = clamp(Li.el - b, .05, 1.38); Li.d = clamp(Li.d + z, 4, 24); };
  Ver.iniciar = () => {
    const M = $('#mundo'), P = new Map(); let d0 = 0, mov = 0; const activo = () => Ver.on() && UI.modo === 'juego' && !Pa.repe;
    M.addEventListener('pointerdown', e => { if (!activo()) return; despierta(); P.set(e.pointerId, [Giro.x(e), Giro.y(e)]); mov = 0; d0 = 0; });
    addEventListener('pointermove', e => { const p = P.get(e.pointerId); if (!p) return; if (!activo()) { P.clear(); return; } const X = Giro.x(e), Y = Giro.y(e), dx = X - p[0], dy = Y - p[1]; mov += Math.abs(dx) + Math.abs(dy); p[0] = X; p[1] = Y; if (P.size > 1) { const [a, b] = [...P.values()], q = Math.hypot(a[0] - b[0], a[1] - b[1]); if (d0) { libre(); Li.d = clamp(Li.d * d0 / Math.max(q, 1), 4, 24); } d0 = q; return; } if (mov < 12) return; libre(); Li.az -= dx * .0062; Li.el = clamp(Li.el + dy * .0048, .05, 1.38); });
    for (const t of ['pointerup', 'pointercancel']) addEventListener(t, e => { P.delete(e.pointerId); d0 = 0; });
    M.addEventListener('wheel', e => { if (!activo()) return; e.preventDefault(); libre(); Li.d = clamp(Li.d * Math.exp(e.deltaY * .0012), 4, 24); }, { passive: false });
    addEventListener('keydown', e => { if (!Ver.on() || UI.modo !== 'juego' || e.ctrlKey || e.metaKey || e.altKey) return; const k = e.key.toLowerCase(); if (Pa.repe && (k === ' ' || k === 'enter')) return; if (k === 'c') A.verCam(); else if (k === 'v') A.verVel(); else if (k === ' ') UI.pausa(); else return; e.preventDefault(); e.stopImmediatePropagation(); }, true);
    // si el teléfono cambia de app, el juego se para y al volver sigue solo
    document.addEventListener('visibilitychange', () => { if (document.hidden) { if (Ver.on() && UI.modo === 'juego') { UI.pausa(); Ver.dormido = UI.modo === 'pausa'; } } else { if (Ver.dormido && UI.modo === 'pausa') A.seguir(); Ver.dormido = false; if (Ver.on()) vela(true); } }); };
}
