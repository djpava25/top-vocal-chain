// La dificultad: cinco niveles, de Rookie a Salón de la Fama. Aquí está lo que cambia en cada uno y las pantallas para escogerlo.
// Normal es el juego de siempre: todos sus números valen lo mismo que antes de que hubiera niveles.
const DIF = [
  { n: 'Rookie', c: '#46c878', paga: .75, nota: .86, v: '−25% de puntos' },
  { n: 'Normal', c: '#4fc3ff', paga: 1, nota: 1, v: 'Puntos normales' },
  { n: 'Difícil', c: '#ffc933', paga: 1.25, nota: 1.12, v: '+25% de puntos' },
  { n: 'Súper Estrella', c: '#ff8a2a', paga: 1.6, nota: 1.3, v: '+60% de puntos' },
  { n: 'Salón de la Fama', c: '#ff4d4d', paga: 2, nota: 1.5, v: 'El doble de puntos' },
];
const Dif = {};
{
  /* ---------- Las reglas ---------- */
  // lo que le toca al que está jugando
  const YO = {
    ven: [1.30, 1, .86, .74, .62], // el tamaño de lo verde
    mio: [[1.16, 1.16, 1.16], [1, 1, 1], [1, .92, .84], [.99, .85, .70], [.98, .77, .55]], // cuánto entra: en lo verde vivo, en lo verde y a destiempo
    cont: [.85, 1, 1.05, 1.11, 1.18], // cuánto molesta la mano en la cara
    tap: [.68, .62, .55, .48, .40], // el tiro de un toque, sin medir
    banU: [1.10, 1, .96, .92, .88], bomU: [1.12, 1, .96, .91, .86], // bandejas y bombitas
    robU: [1.3, 1, .88, .76, .66], tapaU: [1.35, 1.25, 1.18, 1.10, 1.02], caeU: [.4, .6, .68, .77, .86], // robar, tapar y que lo bailen a uno
    falR: [.6, 1, 1.12, 1.25, 1.38], falU: [.8, 1, 1.06, 1.12, 1.18], cansa: [.8, 1, 1.08, 1.18, 1.28], // faltas y piernas
    barra: [1, 1, 1, 1, 0], // el medidor del tiro
    doble: [0, 0, 0, .45, .8], // qué tanto le mandan dos
  };
  // de los que mueve la computadora: [los tuyos, los otros]
  const ELLOS = {
    pulso: [[1, 1, 1, 1, 1], [1.15, 1, .90, .82, .74]], tiro: [[1.12, 1, .98, .97, .96], [.84, 1, 1.07, 1.11, 1.17]], ban: [[1.10, 1, .99, .98, .97], [.88, 1, 1.04, 1.07, 1.11]], bom: [[1.10, 1, .98, .97, .96], [.86, 1, 1.05, 1.10, 1.16]],
    tapa: [[1.1, 1, 1, 1, 1], [.6, 1, 1.18, 1.30, 1.40]], salta: [[.70, .70, .70, .70, .70], [.40, .70, .80, .88, .95]], roba: [[.95, .85, .82, .79, .76], [.5, .85, 1, 1.10, 1.22]], mete: [[1, 1, 1, 1, 1], [.5, 1, 1.18, 1.32, 1.45]],
    falta: [[1, 1, 1.03, 1.06, 1.10], [1.25, 1, .90, .82, .74]], pica: [[.40, .40, .40, .40, .40], [.58, .40, .30, .21, .13]], cambia: [[.32, .32, .32, .32, .32], [.12, .32, .40, .47, .54]], lento: [[1, 1, 1, 1, 1], [1.5, 1.05, .84, .71, .60]],
    corte: [[.4, .8, 1.05, 1.22, 1.4], [1.25, 1, .90, .80, .72]], // de quién es el pase
    rompe: [[1.3, 1, .86, .74, .64], [.7, 1, 1.10, 1.20, 1.28]], tobi: [[1.14, 1, .90, .80, .70], [1, 1, 1, 1, 1]], duerme: [[1, .62, .46, .32, .22], [.34, .50, .55, .60, .64]], // de quién es la bola
    piensa: [[1, 1, 1, 1, 1], [1.3, 1, .92, .84, .76]], ruido: [[1, 1, 1, 1, 1], [1.5, 1, .85, .70, .55]], calma: [[0, 0, 0, 0, 0], [-.05, 0, .01, .02, .03]], reb: [[0, 0, 0, 0, 0], [.10, 0, -.02, -.04, -.06]], pega: [[0, 0, 0, 0, 0], [.30, 0, -.04, -.08, -.12]], pie: [[1, 1, 1, 1, 1], [.96, 1, 1.01, 1.02, 1.03]], calor: [[1.2, 1, .96, .92, .88], [.6, 1, 1.06, 1.12, 1.18]],
  };
  // En la carrera uno mueve a un solo jugador: el nivel completo lo siente uno y el que lo marca. Los demás cambian menos, para que el juego se decida en tus manos
  Dif.reglas = (i, modo) => { const q = { s: null }, p = [1, 1, .5, .65, .72][i], med = L => L[1] + (L[i] - L[1]) * p; for (const k in YO) q[k] = YO[k][i]; for (const k in ELLOS) q[k] = ELLOS[k].map(L => L[i]); if (modo === 'jugador' && i > 1) { q.s = {}; for (const k in ELLOS) q.s[k] = ELLOS[k].map(med); } return q; };
  { let k_ = -1, q_ = null; Object.defineProperty(Pa, 'q', { get() { const k = (Pa.dif ?? 1) * 2 + (Pa.modo === 'jugador' ? 1 : 0); if (k !== k_) { k_ = k; q_ = Dif.reglas(Pa.dif ?? 1, Pa.modo); } return q_; } }); }
  Pa.Q = (j, k) => { const q = Pa.q, c = Pa.cu; return (q.s && j !== c && j.h !== c && c?.h !== j ? q.s : q)[k][j.eq === Pa.mio ? 0 : 1]; };

  /* ---------- Cuál es ---------- */
  Dif.i = () => { const v = Math.round(+Ajustes.dif); return v >= 0 && v < DIF.length ? v : 1; };
  Dif.pon = i => { Ajustes.dif = i; Ajustes.difv = 1; guardaAj(); if (Pa.on && UI.modo === 'pausa' && !Pa.c.mira && !Pa.c.online) { Pa.dif = Pa.c.dif = i; if (Jue.c) Jue.c.dif = i; Pa.dm = Math.min(Pa.dm ?? i, i); UI.hud(); } }; // el juego paga por el nivel más fácil que se usó
  Dif.nota = d => DIF[d ?? 1].nota; Dif.paga = d => DIF[d ?? 1].paga;

  /* ---------- Cómo se ve ---------- */
  const DIB = ['<circle cx="12" cy="12" r="9"/><path d="M3 12h18M12 3v18M5.7 5.6c3.300 3.700 3.300 9.100 0 12.800M18.300 5.600c-3.300 3.700-3.300 9.100 0 12.800"/>', '<ellipse cx="12" cy="6.400" rx="8.600" ry="2.700"/><path d="M4.600 8.600l2.500 11.600M19.400 8.600l-2.500 11.600M9.300 9.200l3.900 11M14.700 9.200l-3.900 11M5.900 14.600h12.200"/>', '<path class="r" d="M12.300 2.200c.6 3.700 5.700 5.500 5.700 11.200a6 6 0 0 1-12 .200c0-2.700 1.500-4.200 2.400-5.900.6 1.300 1.400 2 2.300 2.200-.5-2.900-.1-5.600 1.600-7.700z"/>', '<path class="r" d="M12 2.400l2.900 6.100 6.700.900-4.900 4.700 1.200 6.600-5.900-3.200-5.900 3.200 1.200-6.600-4.900-4.700 6.700-.900z"/>', '<path class="r" d="M2.800 6.800l4.900 4.300L12 4l4.300 7.100 4.900-4.300-1.900 10.400H4.700z"/><path d="M4.700 20.600h14.600"/>'];
  const DICE = [
    ['Para aprender y para lucirse', ['Lo verde del tiro es más grande', 'Te defienden de lejos', 'El otro equipo falla más']],
    ['Ni fácil ni difícil', ['El juego de siempre']],
    ['Se acabó el tiro regalado', ['Lo verde es más chiquito', 'Te defienden pegado y brincan a taparte', 'Te cortan el pase flojo']],
    ['Te calientas y te mandan dos', ['Lo verde es bien chiquito', 'Si estás metiendo, te defienden dos', 'Tiro a destiempo casi nunca entra', 'Te cansas más rápido']],
    ['Sin barra y sin perdón', ['Sin barra: mides el tiro a puro ojo', 'Te mandan dos a cada rato', 'Te quitan la bola si te descuidas', 'Al que dejes solo, la mete']],
  ];
  const dib = Dif.dibujo = i => `<svg viewBox="0 0 24 24" aria-hidden="true">${DIB[i]}</svg>`, A = UI.acc;
  Dif.lista = v => `<div class="difs" role="group" aria-label="Dificultad">${DIF.map((D, i) => `<button data-a="difV" data-v="${i}" aria-pressed="${i === v}" style="--c:${D.c}">${dib(i)}<b>${D.n}</b><em>${D.v}</em><span>${DICE[i][0]}</span><ul>${DICE[i][1].map(t => `<li>${t}</li>`).join('')}</ul></button>`).join('')}</div>`;
  // el botón que va en cada menú antes de jugar
  Dif.boton = ret => { const i = Dif.i(), D = DIF[i]; return `<button class="ndif" data-a="dif" data-v="${ret}" style="--c:${D.c}">${dib(i)}<span><small>Dificultad</small><b>${D.n}</b></span><em${Ajustes.difv ? '' : ' class="nue"'}>${Ajustes.difv ? 'Cambiar' : 'Nuevo'}</em></button>`; };
  // la marca con el nombre del nivel: en el cartel, en el juego (de Difícil para arriba) y al final
  Dif.sello = (d, t = '') => d == null ? '' : `<p class="sdif" style="--c:${DIF[d].c}">${dib(d)}<span>${t}${DIF[d].n}</span></p>`;
  // en el juego va debajo del nombre de uno; se acomoda sola a donde esté esa ficha
  let tag = null; const muestra = si => { tag.hidden = !si; $('#hud').classList.toggle('condif', si); }; Dif.esconde = () => { if (tag) muestra(false); }; Dif.tag = () => { const ve = Pa.on && Pa.dif > 1 && !Pa.c.auto && !Pa.c.online, y = $('#yo'); if (!tag) { if (!ve) return; tag = document.createElement('div'); tag.id = 'tdif'; y.after(tag); } muestra(ve); if (!ve) return; const D = DIF[Pa.dif]; tag.style.setProperty('--c', D.c); tag.innerHTML = dib(Pa.dif) + D.n; tag.style.left = y.offsetLeft + 'px'; tag.style.top = y.offsetTop + y.offsetHeight + 5 + 'px'; };
  Dif.mini = d => d == null || d === 1 ? '' : `<i class="mdif" style="--c:${DIF[d].c}" title="${DIF[d].n}">${dib(d)}</i>`;
  // en Salón de la Fama no hay barra: los consejos no la pueden mencionar
  Dif.texto = t => Pa.on && !Pa.q.barra ? t.replace('suelta cuando la barra llegue a lo verde', 'suelta cuando tengas la bola arriba').replace('suéltalo en lo verde', 'suéltalo cuando tengas la bola arriba') : t;

  /* ---------- La pantalla para escogerla ---------- */
  let op = null; const ir = o => { const f = o.ret; if (f === 'hub') Car.hub(); else A[f]?.(); if (o.y) $('#panel').scrollTop = o.y; };
  Dif.marca = v => { $$('.difs button').forEach((b, i) => b.setAttribute('aria-pressed', i === v)); const b = $(`.difs button:nth-child(${v + 1})`), p = $('#panel'), g = p.querySelector('.gran'); if (!b) return; const r = b.getBoundingClientRect(), m = g ? g.getBoundingClientRect().top : p.getBoundingClientRect().bottom, giro = document.documentElement.classList.contains('giro') || document.body.classList.contains('giro'); if (giro) { b.scrollIntoView({ block: 'nearest' }); return; } if (r.bottom > m - 8) p.scrollTop += r.bottom - m + 8; };
  Dif.abre = o => { op = { v: Dif.i(), ...o }; const css = $('#panel').style.cssText; UI.modo = 'menu'; UI.panel(`${UI.cab(op.estreno ? 'Ahora tú escoges la dificultad' : '¿Qué tan difícil?', op.estreno ? '' : 'difVuelve')}<p class="sub">${op.estreno ? 'Tu carrera sigue igual. Si la dejas en Normal, el juego es el mismo de siempre.' : 'Mientras más difícil, más puntos ganas en tu carrera.'} La cambias cuando quieras.</p>${Dif.lista(op.v)}<button class="gran" data-a="difListo">${DIF[op.v].n}</button><p class="sub chico">En línea no cuenta: ahí todos juegan igual.</p>`, { cls: 'dif', v: 'dif' }); $('#panel').style.cssText = css; pie(); if (op.v > 1) Dif.marca(op.v); };
  const pie = () => { const g = $('#panel [data-a="difListo"]'); if (g) g.textContent = `${op.v === op.i0 ? 'Seguir' : 'Jugar'} en ${DIF[op.v].n}`; };
  A.dif = b => { const i = Dif.i(); if (!Ajustes.difv) { Ajustes.difv = 1; guardaAj(); } Dif.abre({ ret: b.dataset.v, y: $('#panel').scrollTop, i0: i }); };
  A.difV = b => { const v = +b.dataset.v; if (op) { op.v = v; Dif.marca(v); pie(); } Dif.alEscoger?.(v); };
  A.difVuelve = () => { const o = op; op = null; ir(o); };
  A.difListo = () => { const o = op; op = null; Dif.pon(o.v); ir(o); };

  /* ---------- En la pausa ---------- */
  Dif.enPausa = () => Jue.c?.online ? '' : `<button class="seg centro" data-a="difP" aria-expanded="false">Dificultad<small>${DIF[Pa.dif].n}</small></button><div class="op" id="difp" hidden></div>`;
  A.difP = b => { const o = $('#difp'); o.hidden = !o.hidden; b.setAttribute('aria-expanded', !o.hidden); if (o.hidden) return; o.innerHTML = `<div class="chips">${DIF.map((D, i) => `<button data-a="difPv" data-v="${i}" aria-pressed="${i === Pa.dif}">${D.n}</button>`).join('')}</div><p class="sub chico">${Jue.c?.modo === 'jugador' ? 'Cambia desde ahora mismo. Este juego te paga como el nivel más fácil que uses.' : 'Cambia desde ahora mismo.'}</p>`; };
  A.difPv = b => { const v = +b.dataset.v; Dif.pon(v); b.parentElement.querySelectorAll('button').forEach(x => x.setAttribute('aria-pressed', x === b)); $('[data-a="difP"] small').textContent = DIF[v].n; };
}
