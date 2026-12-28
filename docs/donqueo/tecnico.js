// El técnico: pide tiempo muerto según cómo va el juego, cambia la estrategia y mete gente de la banca.
// Dos tiempos en la primera mitad, tres en la segunda y uno en cada tiempo extra.
const Tec = {};
{
  const A = UI.acc, NADA = { atq: 'normal', def: 'normal' };
  const ATQ = [['normal', 'Equilibrado', 'jugar equilibrado'], ['pintura', 'A la pintura', 'atacar la pintura'], ['triple', 'De tres', 'tirar de tres'], ['correr', 'A correr', 'correr la cancha'], ['calma', 'Con calma', 'jugar con calma']];
  const DEF = [['normal', 'Hombre a hombre', 'defender hombre a hombre'], ['presion', 'Presionar', 'presionar toda la cancha'], ['zona', 'Cerrar la pintura', 'cerrar la pintura'], ['tiradores', 'Pegados al tirador', 'pegarse a los tiradores']];
  const dicho = (L, k) => L.find(o => o[0] === k)[2];
  const tac = Tec.tac = k => Pa.eq?.[k]?.tac || NADA;
  Tec.hay = () => !!Pa.on && !!Pa.c && !Pa.c.demo && Pa.c.sede !== 'barrio';
  // en juego por equipo mandas tú; en la carrera manda el técnico, y mirando mandan los dos
  Tec.dirige = k => k === Pa.mio && !Pa.c.mira && Pa.modo === 'equipo';
  const piernas = Tec.piernas = (E, d) => { const p = E.todos?.find(q => q.d === d); return p ? Math.min(1, p.en + (Pa.reloj - (p.tSal || 0)) * .006) : 1; };
  const media = d => nota(d.at, d.pos);

  /* ---------- ¿Toca pedirlo? ---------- */
  const PESO_R = { jugada: 5, cierre: 4, racha: 3, lejos: 2, cansados: 1 };
  const razon = (k, q) => {
    const o = 1 - k, E = Pa.eq[k]; if (E.tm <= 0 || Pa.t < 1) return null;
    const dif = Pa.pts[k] - Pa.pts[o], tanda = Pa.racha.eq === o ? Pa.racha.n : 0, T = Pa.c.cuarto, fin = Pa.per >= 4;
    if (Pa.reloj - (Pa.tmUlt ?? -99) < 6) return null;
    // quedan segundos y la bola es suya: hay que dibujar la jugada
    if (fin && q.d.eq === k && Pa.t <= Math.min(24, T * .2) && dif <= 0 && dif >= -3 && E.jugada !== Pa.per) return 'jugada';
    if (Pa.reloj - (E.tmT ?? -99) < 30 || Pa.t < Math.min(10, T * .1)) return null;
    let r = null;
    if (fin && dif < 0 && dif >= -12 && tanda >= 4 && dif + tanda >= 0) r = 'cierre'; // estaban parejos o arriba y les pasaron
    else if (tanda >= (T >= 180 ? 8 : 6) && dif <= 4) r = 'racha';
    else if (tanda >= 5 && dif <= -14) r = 'lejos';
    else if (Pa.per >= 2 && dif <= 6 && E.J.reduce((s, j) => s + j.en, 0) / 5 < .55) r = 'cansados';
    // el último se guarda para el final
    if (r && r !== 'cierre' && E.tm === 1 && fin && Pa.t > T * .35) return null;
    return r;
  };
  Tec.decide = q => {
    if (!Tec.hay() || q.que !== 'fondo' && q.que !== 'saque') return null;
    const pueden = q.que === 'fondo' ? [q.d.eq] : [0, 1]; // después de una canasta solo lo pide al que se la metieron
    if (Pa.tmPide && pueden.includes(Pa.mio) && Tec.dirige(Pa.mio) && Pa.eq[Pa.mio].tm > 0) return { k: Pa.mio, por: 'tuyo' };
    let m = null;
    for (const k of pueden) { if (Tec.dirige(k) && !Ajustes.tmAuto) continue; const r = razon(k, q); if (r && (!m || PESO_R[r] > PESO_R[m.por])) m = { k, por: r, tanda: Pa.racha.n }; }
    return m;
  };

  /* ---------- Lo que haría el técnico ---------- */
  // con qué le están haciendo daño: puntos del otro, de tres y de dos
  const puntos = o => { const E = Pa.eq[o]; let t2 = 0, t3 = 0; for (const j of new Set([...(E.todos || []), ...E.J])) { t2 += j.est.t2m * 2; t3 += j.est.t3m * 3; } return { t2, t3 }; };
  Tec.idea = (k, por) => {
    const E = Pa.eq[k], ya = tac(k), dif = Pa.pts[k] - Pa.pts[1 - k], fin = Pa.per >= 4;
    const tri = E.J.map(j => j.at.tri).sort((a, b) => b - a).slice(0, 3).reduce((a, b) => a + b, 0) / 3, den = Math.max(0, ...E.J.filter(j => j.pos >= 4).map(j => (j.at.ban + j.at.don) / 2));
    const de = puntos(1 - k), v = E.visto || { t2: 0, t3: 0 };
    let atq = tri >= den ? 'triple' : 'pintura', def = de.t3 - v.t3 > (de.t2 - v.t2) * .6 ? 'tiradores' : 'zona';
    if (por === 'jugada') { atq = dif <= -3 ? 'triple' : 'pintura'; def = 'presion'; }
    else if (por === 'cansados') { atq = 'calma'; def = 'zona'; }
    else if (dif <= -10) { atq = fin ? 'triple' : 'correr'; def = 'presion'; }
    else if (por === 'tuyo' && dif > 5) atq = 'calma';
    // se pide para cambiar algo: si es lo mismo que ya hacían, se prueba otra cosa
    if (atq === ya.atq && def === ya.def && por !== 'jugada') atq = atq === 'pintura' ? 'triple' : 'pintura';
    return { atq, def };
  };
  // a quién saca y a quién mete: primero los fundidos y los cargados de faltas
  Tec.cambios = (k, por) => {
    const E = Pa.eq[k], fin = Pa.per >= 4, libres = E.ban.filter(d => !d.fuera && !d.yo), usa = new Set(), L = [];
    const mejor = (j, f, vale = () => true) => libres.filter(d => !usa.has(d) && Math.abs(d.pos - j.pos) <= 1 && piernas(E, d) >= .8 && vale(d)).sort((a, b) => f(b) - f(a))[0];
    const pon = (i, d) => { if (d) { usa.add(d); L.push([i, d]); } };
    E.J.forEach((j, i) => { if (j.d.yo || j.fu) return; const faltas = j.faltas >= 4 && !(fin && Pa.t < Pa.c.cuarto * .4); if (j.sale || faltas || j.en < .6) pon(i, mejor(j, d => media(d) - Math.abs(d.pos - j.pos) * 4)); });
    if (por === 'jugada' && Pa.pts[k] < Pa.pts[1 - k] - 2) { // hace falta un triple
      let i = -1; E.J.forEach((j, q) => { if (!j.d.yo && !j.fu && !L.some(c => c[0] === q) && (i < 0 || j.at.tri < E.J[i].at.tri)) i = q; }); if (i >= 0) pon(i, mejor(E.J[i], d => d.at.tri, d => d.at.tri >= E.J[i].at.tri + 8));
    } else if (!L.length && (por === 'racha' || por === 'lejos' || por === 'cierre')) { // sale el que peor está jugando
      let i = -1, m = 1e9; E.J.forEach((j, q) => { if (j.d.yo || j.fu || j.d.fig) return; const v = UI.valor(j.est) + j.est.mm * .5; if (v < m) { m = v; i = q; } }); if (i >= 0) pon(i, mejor(E.J[i], media, d => media(d) >= media(E.J[i].d) - 6));
    }
    return L.slice(0, 3);
  };
  // el cambio de verdad: el que sale se sienta con sus números
  const cambia = Tec.cambia = (k, i, d) => { const E = Pa.eq[k], j = E.J[i], n = E.ban.indexOf(d); if (n < 0 || d.fuera) return null; if (j.sale) j.d.fuera = true; E.ban[n] = j.d; return Pa.entra(j, d); };
  const gasta = t => { if (!Pa.tiempo(t.k)) return false; const E = Pa.eq[t.k]; E.tmT = Pa.tmUlt = Pa.reloj; if (t.por === 'jugada') E.jugada = Pa.per; if (t.k === Pa.mio) Pa.tmPide = false; Pa.corre = false; if (Pa.racha.eq === 1 - t.k) Pa.racha = { eq: Pa.racha.eq, n: 0 }; return true; };
  // respiran los diez, y el técnico que no eres tú hace lo suyo. Los cambios se piensan antes del descansito
  const aplica = t => {
    const k = t.k, E = Pa.eq[k], hechos = [], sug = Tec.cambios(k, t.por).map(([i, d]) => [i, d, E.J[i].d]); Pa.J.forEach(j => { j.en = Math.min(1, j.en + .25); });
    E.tac = Tec.idea(k, t.por); E.visto = puntos(1 - k);
    if (Tec.dirige(k)) t.sug = sug; else for (const [i, d, sale] of sug) if (cambia(k, i, d)) hechos.push([d, sale]);
    return hechos;
  };
  // lo que el técnico te sugiere y todavía se puede hacer
  const sugeridos = () => { const E = Pa.eq[es.k]; return es.descanso ? Tec.cambios(es.k, 'descanso') : (es.t.sug || []).filter(([i, d, sale]) => E.J[i].d === sale && E.ban.includes(d)); };

  /* ---------- La rueda en la banca ---------- */
  let es = null;
  const vivo = e => es === e && Pa.on && Pa.eq === e.P;
  const rueda = k => { const s = k ? 1 : -1, c = { x: s * 6.5, z: Arena.zBanca + 1.5 }, cara = Math.atan2(-s * 3.2, 3.4);
    Pa.eq[k].J.forEach((j, i) => { const a = cara + [-1.05, 1.05, -1.95, 1.95, Math.PI][i], x = c.x + Math.sin(a) * .98, z = c.z + Math.cos(a) * .98; Pa.pone(j, x, z, Math.atan2(c.x - x, c.z - z)); j.P.reposo = 'parado'; j.P.ver(true); });
    return { x: c.x, z: c.z, a: cara };
  };
  const toma = k => { const s = k ? 1 : -1, z = Arena.zBanca + 1.5;
    TV.pon(Mo.w < Mo.h ? { a: V(s * 2.0, 3.4, -1.8), b: V(s * 2.8, 3.1, -2.4), m: V(s * 6.5, 1.1, z), f: 46, s: 14, r: 6 } : { a: V(s * 3.0, 2.75, -4.2), b: V(s * 4.2, 2.35, -4.9), m: V(s * 6.5, 1.15, z), f: 34, s: 14, r: 6 });
  };
  const monta = e => { const r = [rueda(0), rueda(1)]; TV.junta(r); Fx.bola.visible = false; for (let i = 0; i < 4; i++) Fx.marca(i, false); Fx.estela(false); toma(e.k); };

  /* ---------- El panel ---------- */
  const marcador = () => `<p class="tmm"><b>${esc(Pa.eq[0].e.ab)} ${Pa.pts[0]} · ${Pa.pts[1]} ${esc(Pa.eq[1].e.ab)}</b><span>${Pa.per > 4 ? 'Tiempo extra' : Pa.per + 'C'} · ${Pa.rel(Math.max(0, Pa.t))}</span></p>`;
  const porque = (t, mio) => ({ jugada: 'Para armar la última jugada.', cierre: mio ? 'Estaban parejos y te pasaron por arriba.' : 'Estaban parejos y les pasaron por arriba.', racha: mio ? `Te metieron ${t.tanda} seguidos.` : `Le metieron ${t.tanda} seguidos.`, lejos: 'El juego se está yendo lejos.', cansados: 'Para que las piernas descansen.', tuyo: 'Lo pediste tú.' })[t.por];
  const fila = (d, datos, en, act, v, cls = '', no = false) => `<button data-a="${act}" data-v="${v}" class="${cls}"${no ? ' disabled' : ''}><strong>${esc(d.num)}</strong><span><b>${esc(d.ape)}${UI.fig(d)}</b><small>${datos}</small></span><i${en < .6 ? ' class="poca"' : ''}><i style="width:${Math.round(en * 100)}%"></i></i></button>`;
  const chips = (k, q, L, t) => `<div class="op"><p>${t}</p><div class="chips">${L.map(([v, n]) => `<button data-a="tmTac" data-k="${q}" data-v="${v}" aria-pressed="${tac(k)[q] === v}">${n}</button>`).join('')}</div></div>`;
  const pinta = () => {
    const e = es, k = e.k, E = Pa.eq[k], y = $('#panel').scrollTop, desc = !!e.descanso, datos = (d, s, f) => `${PUESTOS[d.pos].n}${s ? ` · ${s.pts} pts` : ''}${f ? ` · ${f} falta${f === 1 ? '' : 's'}` : ''}`;
    const sel = e.sel === null ? null : E.J[e.sel], banca = E.ban.filter(d => !d.fuera);
    const sug = sugeridos();
    UI.panel(`${UI.cab(desc ? 'Tu equipo' : 'Tiempo muerto', '', desc ? '' : `<span class="sub">Te queda${E.tm === 1 ? '' : 'n'} ${E.tm}</span>`)}${desc ? '' : `${marcador()}<p class="sub">${porque(e.t, true)} Tu técnico propone este plan.</p>`}
      ${chips(k, 'atq', ATQ, 'Ataque')}${chips(k, 'def', DEF, 'Defensa')}
      <div class="op"><p>En la cancha · toca al que sale</p><div class="tmj">${E.J.map((j, i) => fila(j.d, datos(j.d, j.est, j.faltas), j.en, 'tmSale', i, e.sel === i ? 'sel' : '')).join('')}</div></div>
      <div class="op"><p>${sel ? `Toca quién entra por ${esc(sel.d.ape)}` : 'En la banca'}</p><div class="tmj">${banca.map(d => { const p = E.todos?.find(q => q.d === d); return fila(d, datos(d, p?.est, p?.faltas), piernas(E, d), 'tmEntra', E.ban.indexOf(d), '', !sel); }).join('')}</div></div>
      ${sug.length ? `<button class="seg centro" data-a="tmSug">Que entre${sug.length > 1 ? 'n' : ''} ${sug.map(([, d]) => esc(d.ape)).join(' y ')}</button>` : ''}
      ${desc ? '' : `<div class="op"><p>Tu técnico pide tiempo solo</p><div class="chips"><button data-a="tmAuto" data-v="1" aria-pressed="${!!Ajustes.tmAuto}">Sí</button><button data-a="tmAuto" data-v="0" aria-pressed="${!Ajustes.tmAuto}">No</button></div></div>`}
      <button class="gran centro tmfin" data-a="tmListo">${desc ? 'Listo' : 'Volver a la cancha'}</button>`, { cls: 'tm', e: E.e, v: 'tiempo' });
    $('#panel').scrollTop = y;
  };
  // cuando el técnico no eres tú: qué cambió, y sigue solo
  const informa = (hechos) => {
    const e = es, k = e.k, E = Pa.eq[k], mio = k === Pa.mio && !Pa.c.mira, t = tac(k);
    UI.panel(`${UI.cab(mio ? 'Tu técnico pide tiempo' : 'Tiempo muerto')}${marcador()}<p><b>${esc(E.e.n)}</b><br><span class="sub">${porque(e.t, mio)}</span></p>
      <p>Van a <b>${dicho(ATQ, t.atq)}</b> y a <b>${dicho(DEF, t.def)}</b>.</p>
      ${hechos.length ? `<p class="sub">${hechos.map(([d, s]) => `Entra ${esc(d.ape)} por ${esc(s.ape)}.`).join('<br>')}</p>` : ''}
      <button class="gran centro tmfin" data-a="tmListo">Seguir<small></small></button>`, { cls: 'tm', e: E.e, v: 'tiempo' });
    let n = 7; const c = $('#panel .tmfin small'); if (c) c.textContent = n;
    e.cuenta = setInterval(() => { if (!vivo(e)) { clearInterval(e.cuenta); return; } if (document.hidden) return; if (--n <= 0) Tec.listo(); else { const q = $('#panel .tmfin small'); if (q) q.textContent = n; } }, 1000);
  };

  Tec.abre = t => {
    const e = es = { t, k: t.k, P: Pa.eq, sel: null };
    Pa.pausa = true; UI.modo = 'tiempo'; Mando.limpia(); TV.borra(); $('#dice').classList.remove('ve');
    Arena.aviso('TIEMPO MUERTO', Pa.eq[t.k].e.c1, Pa.eq[t.k].e.c2, '#ffffff', 6);
    if (window.Son) { Son.pito?.(1, .5); Son.entre?.(true); }
    UI.cortina(() => { if (!vivo(e)) return; $('#hud').hidden = true;
      e.P0 = Pa.eq.map(E => E.J.map(j => [j.x, j.z, j.ang])); const hechos = aplica(t); if (hechos.length) TV.bancas(true); monta(e);
      if (Tec.dirige(e.k)) pinta(); else informa(hechos);
    });
  };
  Tec.listo = () => {
    const e = es; if (!e || e.sale || !e.P0 && !e.descanso) return; e.sale = true; clearInterval(e.cuenta);
    if (e.descanso) { es = null; e.descanso(); return; }
    UI.cortina(() => { if (!vivo(e)) return; es = null; UI.cierra(); TV.junta(null); TV.toma = null; Mo.lente.z = 0;
      Pa.eq.forEach((E, k) => E.J.forEach((j, i) => { const [x, z, a] = e.P0[k][i]; Pa.pone(j, x, z, a); j.P.reposo = 'alerta'; }));
      Fx.bola.visible = true; UI.modo = 'juego'; Pa.pausa = false; Pa.tf = .4; UI.hud(); $('#hud').hidden = false; TV.sigue(0, true);
      if (window.Son) { Son.entre?.(false); Son.pito?.(1); } });
  };
  // en el descanso de cuarto también se puede mover el equipo
  Tec.descanso = () => {
    const p = $('#panel'), guarda = { html: p.innerHTML, css: p.style.cssText, y: p.scrollTop, v: UI.vista };
    es = { k: Pa.mio, P: Pa.eq, sel: null, descanso: () => { UI.panel(guarda.html, { v: guarda.v }); p.style.cssText = guarda.css; p.scrollTop = guarda.y; } };
    pinta(); p.scrollTop = 0;
  };

  A.tmListo = () => Tec.listo();
  A.tmDescanso = () => Tec.descanso();
  A.tmTac = b => { if (!es) return; const E = Pa.eq[es.k]; E.tac = { ...tac(es.k), [b.dataset.k]: b.dataset.v }; b.parentElement.querySelectorAll('button').forEach(x => x.setAttribute('aria-pressed', x === b)); };
  A.tmAuto = b => { Ajustes.tmAuto = b.dataset.v === '1'; guardaAj(); b.parentElement.querySelectorAll('button').forEach(x => x.setAttribute('aria-pressed', x === b)); };
  const despuesDeCambiar = () => { es.sel = null; if (es.descanso) Pa.eq[es.k].mano = true; /* lo que armaste en el descanso no lo deshace el cambio automático */ TV.bancas(true); if (es.P0) TV.junta([rueda(0), rueda(1)]); else Pa.J.forEach(j => j.P.reposo = 'parado'); pinta(); };
  A.tmSale = b => { if (!es) return; const i = +b.dataset.v; es.sel = es.sel === i ? null : i; pinta(); };
  A.tmEntra = b => { if (!es || es.sel === null) return; const d = Pa.eq[es.k].ban[+b.dataset.v]; if (d && cambia(es.k, es.sel, d)) despuesDeCambiar(); };
  A.tmSug = () => { if (!es) return; for (const [i, d] of sugeridos()) cambia(es.k, i, d); despuesDeCambiar(); };

  /* ---------- Pedirlo uno mismo ---------- */
  Tec.pide = () => {
    if (!Tec.hay() || !Tec.dirige(Pa.mio)) return; const E = Pa.eq[Pa.mio];
    if (E.tm <= 0) { UI.dice('No te quedan tiempos muertos.'); return; }
    Pa.tmPide = !Pa.tmPide; UI.dice(Pa.tmPide ? 'Tiempo pedido. Entra en la próxima parada.' : 'Quitaste el pedido de tiempo.');
  };
  Tec.enPausa = () => Tec.hay() && Tec.dirige(Pa.mio) ? `<button class="seg centro" data-a="tmPedir"${Pa.eq[Pa.mio].tm ? '' : ' disabled'}>${Pa.tmPide ? 'Quitar el tiempo pedido' : 'Pedir tiempo muerto'} <small>quedan ${Pa.eq[Pa.mio].tm}</small></button>` : '';
  A.tmPedir = () => { A.seguir(); Tec.pide(); };
  const bt = document.createElement('button'); bt.id = 'btm'; bt.hidden = true; bt.setAttribute('aria-label', 'Pedir tiempo muerto'); bt.innerHTML = '<b>TM</b><span></span>'; $('#bpausa').after(bt); bt.onclick = () => Tec.pide();
  let bq = '';
  const boton = () => { const si = Tec.hay() && Tec.dirige(Pa.mio), q = si ? `${Pa.eq[Pa.mio].tm}|${Pa.tmPide ? 1 : 0}` : ''; if (q === bq) return; bq = q; bt.hidden = !si; if (si) { bt.lastChild.textContent = Pa.eq[Pa.mio].tm; bt.classList.toggle('pide', !!Pa.tmPide); bt.disabled = !Pa.eq[Pa.mio].tm; } };
  addEventListener('keydown', e => { if (e.key.toLowerCase() !== 't' || e.ctrlKey || e.metaKey || e.altKey || UI.modo !== 'juego' || /^(INPUT|SELECT|TEXTAREA)$/.test(document.activeElement?.tagName || '')) return; Tec.pide(); });

  /* ---------- Enganches con el partido ---------- */
  // se llama en cada cuadro con la bola muerta. true: aguanta el saque, que viene un tiempo
  Pa.tecnico = q => {
    if (q.tm === undefined || !q.tm && Pa.tmPide) q.tm = Tec.decide(q);
    const t = q.tm; if (!t) return false;
    if (UI.modo === 'rapido') { q.tm = null; if (gasta(t)) { if (aplica(t).length) TV.bancas(true); UI.dice(`Tiempo muerto de ${Pa.eq[t.k].e.n}.`); } return false; }
    if (UI.modo !== 'juego') return false;
    Pa.corre = false; // primero que pase la repetición
    if (Pa.tf < 1.1 || Pa.tf < 4 && (Pa.repe || TV.enRepe() || TV.hayCola())) return true;
    q.tm = null; if (!gasta(t)) return false; Tec.abre(t); return true;
  };
  const inicial = () => { Pa.eq.forEach(E => { E.tm = 2; E.tac = { ...NADA }; }); Pa.tmPide = false; Pa.tmUlt = -99; };
  const crear = Pa.crear; Pa.crear = c => { es = null; crear(c); inicial(); };
  const sigue = Pa.sigue; Pa.sigue = () => { sigue(); Pa.eq.forEach((E, k) => { E.mano = false; if (Pa.per === 3) E.tm = 3; else if (Pa.per > 4) E.tm = 1; if (!Tec.dirige(k)) E.tac = { ...NADA }; }); };
  const tick = UI.tick; UI.tick = dt => { tick(dt); boton(); };
}
