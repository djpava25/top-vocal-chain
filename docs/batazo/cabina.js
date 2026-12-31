// La cabina: qué dicen el narrador y el comentarista en cada momento del juego.
const Cab = {};
{
  const az = p => Math.random() < p, ID = { ve: 'ven', pr: 'pr', mx: 'mex' }, eqv = e => ID[e.id] || e.id, apo = e => EQ.includes(e) || PAIS.includes(e) || e.pais ? eqv(e) : e.ap.toLowerCase().normalize('NFD').replace(/[^a-z]/g, ''); // en las otras ligas se dice solo el apodo
  Cab.apodo = apo; const hay = ev => !!Son.ix?.voz?.[ev]?.length, con = Cab.con = (ev, si) => hay(ev) ? ev : si, uno = L => L[Math.random() * L.length | 0]; // si esa frase todavía no está grabada, se dice la general
  const rival = () => typeof AL !== 'undefined' && !!AL && !AL.mio; // batea el otro
  let toco7 = null; const alante = c => c === 'alante' && az(.75) ? con('alante_' + apo(AL ? AL.e : colorMio()), c) : c; // quién se fue arriba, con nombre

  /* ---------- Antes del turno ---------- */
  Cab.abre = (m, v, c) => { // presentación: saludo, estadio, quiénes juegan y qué piensa el comentarista
    const f = m.fase; if (f === 'ae') return Son.habla(['ae_abre', 'c_ae'], { dura: 7 }); const Vz = Ve.parque(m.est), hola = m.tarde ? 'tarde' : Vz ? con('noche_ve', 'noche') : 'noche', pub = az(.30) ? ['pat_j'] : az(.18) ? ['pat_m'] : []; /* el que pone los cuartos y el que pone la música */ if (f === 'cm') return Son.habla([hola, 'vis_' + eqv(v), 'loc_' + eqv(c), G.cm?.fase === 'f' ? 'c_final' : 'c_previa'], { dura: 7 }); Son.habla([...(f === 'semi' && cat() > 5 ? ['abre_post'] : cat() === 5 ? [hola, 'en_' + m.est] : ['abre_' + CT().k]), ...pub, 'vis_' + eqv(v), 'loc_' + eqv(c), ...(f === 'final' ? cat() < 5 ? ['finalito'] : cat() > 5 ? ['finalgl', 'c_final'] : ['final', 'c_final'] : f === 'caribe' ? ['caribe'] : f === 'comodin' ? [con('comodin', 'c_previa'), 'c_comodin'] : f === 'semi' && cat() > 5 ? ['c_post'] : [cat() > 5 ? 'c_gl' : cat() > 0 && cat() < 5 && az(.65) ? 'c_menor' : cat() === 5 && Vz && (!m.tarde || !['caracas', 'maracaibo'].includes(Est.info?.fondo)) && az(.5) ? con('c_en_' + Est.info?.fondo, 'c_previa') : 'c_previa'].slice(pub.length))], { dura: 7 }); toco7 = null;
  };
  let ju = null, en = 0; // la última entrada que se dijo, para no repetirla
  Cab.entrada = m => { ju = m; en = m.ent; return m.ent > (m.inn || 9) ? 'ent_x' : 'ent_' + clamp(m.ent, 1, 9); };
  Cab.situa = (m, p = .7) => { if (!az(p) || Son.enReal()) return; const b = [1, 2, 3].filter(i => m.bases[i]).join(''); Son.cola(['o_' + Math.min(2, m.outs), ...(b && b !== '123' && az(.6) ? ['sit_' + b] : [])], { dura: .9, pausa: .18 }); };
  Cab.turno = m => { // mientras se ve la pizarra y tu pelotero se acomoda: por qué entrada van, cuántos outs, quién está en base y quién viene
    const IN = m.inn || 9, l = m.linea, d = m.yo - m.el, b = [1, 2, 3].filter(i => m.bases[i]).join(''), v = l.vb + l.bb, F = [], pa = cat() > 0 && (!v || az(.4)), nueva = ju !== m || en !== m.ent; if (pa) Son.parlante(+G.yo.num || 0);
    if (IN === 9 && m.ent === 7 && toco7 !== m && b !== '123') { toco7 = m; Cab.entrada(m); F.push('septimo'); } else if (nueva && m.ent === IN && Math.abs(d) < 3 && b !== '123') { Cab.entrada(m); F.push(IN === 9 ? 'noveno' : 'ultimo'); } else if (nueva) F.push(Cab.entrada(m));
    if (m.outs || F.length && az(.5)) F.push('o_' + Math.min(2, m.outs));
    if (b === '123') F.push('llenas', 'c_llenas'); else {
      if (b && az(.85)) F.push('sit_' + b); else if (m.ent > 2 && az(.6)) { const x = d ? d > 0 ? d === 1 ? 'dif_g1' : d > 2 ? 'dif_g3' : '' : d === -1 ? 'dif_a1' : d === -2 ? 'dif_a2' : 'dif_a3' : 'dif_0'; if (x) F.push(x); }
      if (!v) { const x = con('bate_' + apo(colorMio()), ''); if (x) F.push(x); if (!b || !x) F.push('primero'); } else if (m.ult === 'hr') F.push('l_hr'); else if (l.h > 1) F.push('l_2'); else if (m.ult === 'k' && az(.7)) F.push('l_k'); else if (m.ult === 'bb' && az(.6)) F.push('l_bb'); else if (l.h) F.push(az(.6) ? 'l_1' : 'turno'); else F.push(l.vb > 1 && az(.6) ? 'l_0' : 'turno');
      if (az(F.length > 3 ? .35 : .6)) F.push('c_turno');
    }
    Son.habla([...new Set(F)], { corta: false, dura: 5, espera: pa ? 2.3 : 0, pausa: .16 });
  };
  Cab.lanzador = () => Son.cola('c_lanz', { dura: 2.5 });
  Cab.lanza = () => { if (az(.24)) Son.cola('sena', { dura: .4 }); };

  /* ---------- Lanzamientos: res es 'bola', 'cantado', 'abanico' o 'foul'; p es la bola: dónde cruzó y con qué swing ---------- */
  const lejos = p => p && isFinite(p.x) && isFinite(p.y) ? [Math.abs(p.x) - ZONA.w, p.y - ZONA.b, ZONA.a - p.y] : null; // lo que se salió por el lado, por arriba y por abajo
  let ulB = ''; const bola = p => { // la que se fue lejos se dice por dónde; la que se fue por poquito es "buen ojo"
    const L = lejos(p), mx = L && Math.max(...L); if (!L || mx < .075) return 'bola'; const i = L.indexOf(mx), ad = p.x * lado() < 0, ev = i ? i < 2 ? 'bola_al' : 'bola_ba' : ad ? 'bola_ad' : 'bola_af'; // el bateador se para del lado contrario a su brazo
    if (ev === ulB && az(.75)) { ulB = ''; return 'bola'; } ulB = ev; return Son.toma(ev, i ? i < 2 ? +(mx > .2) : +(p.y < .14) : +(mx > (ad ? .26 : .2))) || 'bola';
  };
  const cantado = p => { const L = lejos(p), o = L ? -Math.max(...L) : 0; return Son.toma('strike', L && o < .045 && az(.62) ? uno([4, 4, 7]) : L && o > .15 && az(.55) ? 2 : uno([0, 0, 1, 3, 5, 6, 8].filter(i => i !== Son.ULT.strike))) || 'strike'; };
  const abanico = p => { const L = lejos(p); return Son.toma('fallo', L && Math.max(...L) > .05 && az(.6) ? uno([5, 5, 4]) : p?.pod === 1 && az(.5) ? uno([3, 6]) : uno([0, 1, 1, 2, 4, 7].filter(i => i !== Son.ULT.fallo))) || 'fallo'; };
  Cab.lance = (res, bol, str, previo = str, p) => { if (Son.enReal()) return;
    Son.habla(res === 'bola' ? bola(p) : res === 'foul' ? (previo > 1 && az(.6) ? 'foulvivo' : 'foul') : res === 'abanico' ? abanico(p) : cantado(p)); const q = res === 'foul' && previo > 1 ? '' : 'q_' + bol + str, op = { dura: 2 };
    if (bol === 3 && str === 2) { if (res !== 'foul' && az(.85)) Son.cola('cuenta_32', op); } else if (bol === 3 && !str) { if (az(.8)) Son.cola('cuenta_30', op); } else if (res === 'abanico' && az(.24)) Son.cola('c_fallo', op); else if (res === 'foul' && az(.24)) Son.cola('c_foul', op); else if (str === 2 && res !== 'foul' && res !== 'bola' && az(.45)) Son.cola('cuenta_2s', op); else if (q && hay(q) && az(.55)) Son.cola(q, op);
  };
  Cab.ponche = (ev = 'ponche') => { Son.habla(ev); if (ev === 'ponche') { if (!rival() && az(.3)) Son.encima('rx', 6, { en: .7 }); if (az(.65)) Son.cola('c_ponche', { dura: 4 }); } };
  Cab.boleto = entra => { Son.habla(entra ? 'boletoc' : 'boleto'); if (az(.5)) Son.cola('c_boleto', { dura: 3 }); };

  /* ---------- Batazos ---------- */
  // El batazo largo se va contando mientras la bola vuela: se arma una frase del tamaño del vuelo, y el final se dice justo cuando cruza o cae
  let ya = []; const GAP = .13;
  Cab.larga = (seg, ses) => luego(230, ses, () => {
    const V = Son.ix?.voz?.vp, L = (V && Son.ix.va || []).map((q, i) => [i, q, q.reduce((t, k) => t + V[k][3], GAP * (q.length - 1))]).filter(x => x[2] < seg - .26 && !ya.includes(x[0])), mx = Math.max(0, ...L.map(x => x[2])), E = L.filter(x => x[2] > mx - 1.15);
    if (!E.length) { if (seg > 1.2) Son.encima('rx', uno([0, 1]), { v: .8 }); return; } const x = uno(E); ya = [x[0], ...ya].slice(0, 7); Son.habla(x[1].map(k => Son.toma('vp', k)), { pausa: GAP, dura: 4 });
    if (seg > 2.8 && az(.6)) Son.encima('rx', az(.65) ? 3 : 0, { en: seg * .45 + Math.random() * .5, v: .5 }); // y al comentarista se le sale
  });
  let turnoR = false; Cab.seVa = (seg, ses, j) => j?.per === 6 && Son.duro(Math.abs(Math.atan2(j.tr.pts[j.tr.cruce]?.x || 0, -(j.tr.pts[j.tr.cruce]?.z || -1))) < .27, seg) || (!Son.realB || (turnoR = !turnoR)) && Son.seVa() || Cab.larga(seg, ses); // si está el de la transmisión, se turnan: uno de esa grabación y otro de la cabina
  Cab.trasReal = (car, cambio) => { const f = car > 3 ? 'hrlleno' : cambio || (car > 1 ? 'entra' + car : ''); if (f) Son.cola(f, { dura: 3 }); }; // lo que falta por decir cuando termina
  Cab.jonron = (car, cambio, j) => { if (j?.per === 6) Son.noLoCreo(); if (Son.enReal()) return Cab.trasReal(car, cambio && alante(cambio)); const F = [car > 3 ? 'hrlleno' : j?.tr ? Son.toma('hr', uno((j.tr.dist > 127 ? [3, 5, 6, 7, 8, 9, 10] : [0, 1, 2, 3, 4, 7, 10]).filter(i => i !== Son.ULT.hr))) || 'hr' : 'hr']; /* la que se fue lejísimo se canta distinto */ if (az(.5)) Son.encima('rx', uno([2, 2, 4]), { en: 1.5, v: .5 }); if (cambio) F.push(alante(cambio)); else if (car === 1) { if (az(.4)) F.push('hrsolo'); } else if (car < 4) F.push('entra' + car); Son.habla(F, { dura: 6 }); };
  Cab.perreo = g => { if (Son.enReal()) return; if (g === 6) return Son.cola(['cielo', 'c_cielo'], { dura: 5 }); const f = g === 2 || g === 5 ? ['c_perreo2'] : g === 3 ? ['c_perreo3'] : az(.6) ? ['perreo', 'c_perreo'] : [az(.5) ? 'perreo' : 'c_perreo']; Son.cola(g > 1 && az(.35) ? ['c_perreo'] : f, { dura: 4.5 }); };
  Cab.otravez = hr => Son.enReal() || Son.cola([az(.3) ? 'pat_r' : 'c_rep', ...(hr ? ['c_hr'] : [])], { dura: 4 });
  Cab.salen = () => { if (!Son.enReal() && Son.fila.length < 2) Son.cola('fi_sale', { dura: 2.5 }); };
  Cab.cadena = () => { if (Son.enReal()) return; Son.fila.length = Math.min(Son.fila.length, 0); Son.cola('fi_cadena', { dura: 3 }); if (az(.75)) Son.cola('c_cadena', { dura: 5 }); };
  Cab.fiesta = () => { if (!Son.enReal() && Son.fila.length < 1) Son.cola('c_hr', { dura: 2 }); };
  Cab.publico = () => { if (!Son.enReal() && az(.7)) Son.cola(colorMio().us ? 'c_publigl' : 'c_publico', { dura: 1.5 }); };
  Cab.hit = (j, cambio) => {
    const p = j.tr.pts[Math.min(j.tr.pts.length - 1, Math.max(8, j.tr.bote > 0 ? j.tr.bote : 40))], a = Math.atan2(p.x, -p.z); Son.habla([j.n === 1 ? (az(.62) ? a < -.24 ? 'hit_l' : a > .24 ? 'hit_r' : 'hit_c' : 'hit') : j.n === 2 ? 'doble' : 'triple', ...(j.carreras ? [alante(cambio) || 'entra' + Math.min(3, j.carreras)] : [])], { dura: 5 });
    if (!rival() && az(.3)) Son.encima('rx', 5, { en: .9 }); if (az(j.n > 1 ? .7 : .55)) Son.cola(j.n > 1 ? 'c_doble' : 'c_hit', { dura: 3 });
  };
  Cab.out = (j, tr) => {
    const hondo = j.tipo === 'elevado' && tr.dist > 88 && !j.linea; Son.habla(j.tipo === 'rodado' ? j.doble ? 'matanza' : 'rodado' : j.sac ? 'sac' : hondo ? rival() && Son.toma('hondofin', uno([0, 1, 2, 4, 5])) || 'hondofin' : j.linea ? 'lineaout' : 'out'); if (hondo && !rival() && az(.4)) Son.encima('rx', 6, { en: 1.1 }); else if (j.linea && az(.5)) Son.encima('rx', 1, { en: .1, v: .7 }); if (az(hondo ? .8 : .5)) Son.cola(j.doble ? 'c_matanza' : j.tipo === 'rodado' ? 'c_rodado' : hondo ? 'c_hondo' : 'c_out', { dura: 3 });
  };
  // Si la carrera empata o da la ventaja se dice eso, que es lo que importa. a y b: el marcador de antes
  Cab.cambio = (a, b, car) => !car || a > b || a + car < b ? '' : a + car === b ? 'empata' : 'alante';

  /* ---------- Final ---------- */
  Cab.final = (gano, camp, dejado, me, riv) => Son.habla(camp ? ['campeones', 'c_campeon'] : gano ? [dejado ? 'dejado' : az(.65) ? con('gana_' + apo(me), 'ganamos') : 'ganamos', 'c_gano'] : [az(.65) ? con('lleva_' + apo(riv), 'perdimos') : 'perdimos', 'c_perdio'], { dura: 6 });
}
