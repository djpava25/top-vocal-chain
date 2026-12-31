// La cabina: qué dicen el narrador y el comentarista en cada momento del juego.
const Cab = {};
{
  const az = p => Math.random() < p, ID = { ve: 'ven', pr: 'pr', mx: 'mex' }, eqv = e => ID[e.id] || e.id, apo = e => EQ.includes(e) || PAIS.includes(e) || e.pais ? eqv(e) : e.ap.toLowerCase().normalize('NFD').replace(/[^a-z]/g, ''); // en las otras ligas se dice solo el apodo
  Cab.apodo = apo;
  let toco7 = null; const alante = c => c === 'alante' && az(.75) ? 'alante_' + apo(AL ? AL.e : colorMio()) : c; // quién se fue arriba, con nombre

  /* ---------- Antes del turno ---------- */
  Cab.abre = (m, v, c) => { // presentación: saludo, estadio, quiénes juegan y qué piensa el comentarista
    const f = m.fase; if (f === 'ae') return Son.habla(['ae_abre', 'c_ae'], { dura: 7 }); if (f === 'cm') return Son.habla([m.tarde ? 'tarde' : 'noche', 'vis_' + eqv(v), 'loc_' + eqv(c), G.cm?.fase === 'f' ? 'c_final' : 'c_previa'], { dura: 7 }); Son.habla([...(f === 'semi' && cat() > 5 ? ['abre_post'] : cat() === 5 ? [m.tarde ? 'tarde' : 'noche', 'en_' + m.est] : ['abre_' + CT().k]), 'vis_' + eqv(v), 'loc_' + eqv(c), ...(f === 'final' ? cat() < 5 ? ['finalito'] : cat() > 5 ? ['finalgl', 'c_final'] : ['final', 'c_final'] : f === 'caribe' ? ['caribe'] : f === 'comodin' ? ['comodin', 'c_comodin'] : f === 'semi' && cat() > 5 ? ['c_post'] : [cat() > 5 ? 'c_gl' : cat() > 0 && cat() < 5 && az(.65) ? 'c_menor' : cat() === 5 && Ve.parque(m.est) && (!m.tarde || !['caracas', 'maracaibo'].includes(Est.info?.fondo)) && az(.5) ? 'c_en_' + Est.info?.fondo : 'c_previa'])], { dura: 7 }); toco7 = null;
  };
  Cab.turno = m => { // mientras se ve la pizarra y tu pelotero se acomoda
    const IN = m.inn || 9, l = m.linea, d = m.yo - m.el, b = [1, 2, 3].filter(i => m.bases[i]).join(''), v = l.vb + l.bb, F = [], pa = cat() > 0 && (!v || az(.4)); if (pa) Son.parlante(+G.yo.num || 0);
    if (b === '123') F.push('llenas', 'c_llenas'); else {
      if (IN === 9 && m.ent === 7 && toco7 !== m) { toco7 = m; F.push('septimo'); } else if (m.ent >= IN && Math.abs(d) < 3) F.push(IN === 9 ? 'noveno' : 'ultimo'); else if (!v) F.push('bate_' + apo(colorMio()), ...(b ? [] : ['primero'])); else if (m.ult === 'hr') F.push('l_hr'); else if (l.h > 1) F.push('l_2'); else if (m.ult === 'k' && az(.7)) F.push('l_k'); else if (m.ult === 'bb' && az(.6)) F.push('l_bb'); else if (l.h) F.push(az(.6) ? 'l_1' : 'turno'); else F.push(l.vb > 1 && az(.6) ? 'l_0' : 'turno');
      if (b && az(.85)) F.push('sit_' + b); else if (m.ent > 2 && az(.7)) F.push(d ? d > 0 ? d === 1 ? 'dif_g1' : d > 2 ? 'dif_g3' : 'turno' : d === -1 ? 'dif_a1' : d === -2 ? 'dif_a2' : 'dif_a3' : 'dif_0'); if (az(.55)) F.push('c_turno');
    }
    Son.habla([...new Set(F)], { corta: false, dura: 5, espera: pa ? 2.3 : 0 });
  };
  Cab.lanzador = () => Son.cola('c_lanz', { dura: 2.5 });
  Cab.lanza = () => { if (az(.16)) Son.cola('sena', { dura: .4 }); };

  /* ---------- Lanzamientos: res es 'bola', 'cantado', 'abanico' o 'foul' ---------- */
  Cab.lance = (res, bol, str, previo = str) => { if (Son.enReal()) return;
    Son.habla(res === 'bola' ? 'bola' : res === 'foul' ? (previo > 1 && az(.6) ? 'foulvivo' : 'foul') : res === 'abanico' ? 'fallo' : 'strike');
    if (bol === 3 && str === 2) { if (res !== 'foul' && az(.85)) Son.cola('cuenta_32', { dura: 2 }); } else if (bol === 3 && !str) { if (az(.8)) Son.cola('cuenta_30', { dura: 2 }); } else if (str === 2 && res !== 'foul' && res !== 'bola' && az(.5)) Son.cola('cuenta_2s', { dura: 2 }); else if (res === 'abanico' && az(.3)) Son.cola('c_fallo', { dura: 2 }); else if (res === 'foul' && az(.22)) Son.cola('c_foul', { dura: 2 });
  };
  Cab.ponche = (ev = 'ponche') => { Son.habla(ev); if (ev === 'ponche' && az(.7)) Son.cola('c_ponche', { dura: 4 }); };
  Cab.boleto = entra => { Son.habla(entra ? 'boletoc' : 'boleto'); if (az(.5)) Son.cola('c_boleto', { dura: 3 }); };

  /* ---------- Batazos ---------- */
  // El batazo largo se va contando mientras la bola vuela; el final se dice justo cuando cruza o cae
  Cab.larga = (seg, ses) => luego(260, ses, () => { const f = [Son.elige('largo')]; if (!f[0]) return; let t = .3 + f[0].d; for (const s of ['seva1', 'seva2', 'seva3']) { const e = Son.elige(s); if (!e || t + e.d * .72 > seg) break; f.push(e); t += e.d + .1; } Son.habla(f, { pausa: .08, dura: 3 }); });
  Cab.seVa = (seg, ses, j) => j?.per === 6 && Son.duro(Math.abs(Math.atan2(j.tr.pts[j.tr.cruce]?.x || 0, -(j.tr.pts[j.tr.cruce]?.z || -1))) < .27, seg) || Son.seVa() || Cab.larga(seg, ses); // el jonrón de la grabación, si está; si no, lo canta la cabina
  Cab.trasReal = (car, cambio) => { const f = car > 3 ? 'hrlleno' : cambio || (car > 1 ? 'entra' + car : ''); if (f) Son.cola(f, { dura: 3 }); }; // lo que falta por decir cuando termina
  Cab.jonron = (car, cambio, j) => { if (j?.per === 6) Son.noLoCreo(); if (Son.enReal()) return Cab.trasReal(car, cambio && alante(cambio)); const F = [car > 3 ? 'hrlleno' : az(.45) && Son.ix?.voz.hr2 ? 'hr2' : 'hr']; if (cambio) F.push(alante(cambio)); else if (car === 1) { if (az(.4)) F.push('hrsolo'); } else if (car < 4) F.push('entra' + car); Son.habla(F, { dura: 6 }); };
  Cab.perreo = g => { if (Son.enReal()) return; if (g === 6) return Son.cola(['cielo', 'c_cielo'], { dura: 5 }); const f = g === 2 || g === 5 ? ['c_perreo2'] : g === 3 ? ['c_perreo3'] : az(.6) ? ['perreo', 'c_perreo'] : [az(.5) ? 'perreo' : 'c_perreo']; Son.cola(g > 1 && az(.35) ? ['c_perreo'] : f, { dura: 4.5 }); };
  Cab.otravez = hr => Son.enReal() || Son.cola(hr ? ['c_rep', 'c_hr'] : 'c_rep', { dura: 4 });
  Cab.salen = () => { if (!Son.enReal() && Son.fila.length < 2) Son.cola('fi_sale', { dura: 2.5 }); };
  Cab.cadena = () => { if (Son.enReal()) return; Son.fila.length = Math.min(Son.fila.length, 0); Son.cola('fi_cadena', { dura: 3 }); if (az(.75)) Son.cola('c_cadena', { dura: 5 }); };
  Cab.fiesta = () => { if (!Son.enReal() && Son.fila.length < 1) Son.cola('c_hr', { dura: 2 }); };
  Cab.publico = () => { if (!Son.enReal() && az(.7)) Son.cola(colorMio().us ? 'c_publigl' : 'c_publico', { dura: 1.5 }); };
  Cab.hit = (j, cambio) => {
    const p = j.tr.pts[Math.min(j.tr.pts.length - 1, Math.max(8, j.tr.bote > 0 ? j.tr.bote : 40))], a = Math.atan2(p.x, -p.z); Son.habla([j.n === 1 ? (az(.62) ? a < -.24 ? 'hit_l' : a > .24 ? 'hit_r' : 'hit_c' : 'hit') : j.n === 2 ? 'doble' : 'triple', ...(j.carreras ? [alante(cambio) || 'entra' + Math.min(3, j.carreras)] : [])], { dura: 5 });
    if (az(j.n > 1 ? .7 : .55)) Son.cola(j.n > 1 ? 'c_doble' : 'c_hit', { dura: 3 });
  };
  Cab.out = (j, tr) => {
    const hondo = j.tipo === 'elevado' && tr.dist > 88 && !j.linea; Son.habla(j.tipo === 'rodado' ? j.doble ? 'matanza' : 'rodado' : j.sac ? 'sac' : hondo ? 'hondofin' : j.linea ? 'lineaout' : 'out'); if (az(hondo ? .8 : .5)) Son.cola(j.doble ? 'c_matanza' : j.tipo === 'rodado' ? 'c_rodado' : hondo ? 'c_hondo' : 'c_out', { dura: 3 });
  };
  // Si la carrera empata o da la ventaja se dice eso, que es lo que importa. a y b: el marcador de antes
  Cab.cambio = (a, b, car) => !car || a > b || a + car < b ? '' : a + car === b ? 'empata' : 'alante';

  /* ---------- Final ---------- */
  Cab.final = (gano, camp, dejado, me, riv) => Son.habla(camp ? ['campeones', 'c_campeon'] : gano ? [dejado ? 'dejado' : az(.65) ? 'gana_' + apo(me) : 'ganamos', 'c_gano'] : [az(.65) ? 'lleva_' + apo(riv) : 'perdimos', 'c_perdio'], { dura: 6 });
}
