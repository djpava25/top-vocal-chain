// La liga venezolana: ocho equipos, sus estadios, catorce juegos, el comodín y el Round Robin de cinco.
// Sus equipos van en la misma lista que los seis dominicanos, detrás de ellos (del 6 al 13): por el número se sabe en qué país juegas.
// Los escudos, las letras y los estadios son dibujo nuestro.
EQ.push(
  { id: 'caracas', n: 'Leones del Caracas', ap: 'Leones', art: 'los', de: 'del Caracas', co: 'Caracas', pl: 'Leones', ab: 'LEO', c: '#17181d', c2: '#f4c021', bo: '#f4c021', li: '#f4c021', ini: 'C', ra: '#24386e', est: 'monumental', ve: 1 },
  { id: 'magallanes', n: 'Navegantes del Magallanes', ap: 'Navegantes', art: 'los', de: 'del Magallanes', co: 'Magallanes', ab: 'MAG', c: '#122e6b', c2: '#ffffff', bo: '#e6b83c', ini: 'M', ra: '#1b4aa8', est: 'valencia', ve: 1 },
  { id: 'guaira', n: 'Tiburones de La Guaira', ap: 'Tiburones', art: 'los', de: 'de La Guaira', co: 'La Guaira', pl: 'Tiburones', ab: 'TIB', c: '#184a99', c2: '#ffffff', bo: '#d8232f', vi: '#d8232f', ini: 'G', est: 'universitario', ve: 1 },
  { id: 'aragua', n: 'Tigres de Aragua', ap: 'Tigres', art: 'los', de: 'de Aragua', co: 'Aragua', pl: 'Tigres', ab: 'TIG', c: '#f3ae1e', c2: '#15294f', ini: 'T', osc: 1, go: '#15294f', est: 'maracay', ve: 1 },
  { id: 'lara', n: 'Cardenales de Lara', ap: 'Cardenales', art: 'los', de: 'de Lara', co: 'Lara', pl: 'Cardenales', ab: 'CAR', c: '#c5162b', c2: '#ffffff', bo: '#1b1d24', ini: 'L', est: 'barquisimeto', ve: 1 },
  { id: 'caribes', n: 'Caribes de Anzoátegui', ap: 'Caribes', art: 'los', de: 'de Anzoátegui', co: 'Caribes', ab: 'ANZ', c: '#15233f', c2: '#f36f1f', bo: '#f36f1f', vi: '#f36f1f', li: '#f36f1f', ini: 'A', est: 'puertolacruz', ve: 1 },
  { id: 'zulia', n: 'Águilas del Zulia', ap: 'Águilas', art: 'las', de: 'del Zulia', co: 'Zulia', pl: 'Águilas', ab: 'ZUL', c: '#f07a18', c2: '#17171b', ini: 'Z', zeta: 1 /* la zeta de carta parece un dos: va de molde */, osc: 1, go: '#17171b', est: 'maracaibo', ve: 1 },
  { id: 'margarita', n: 'Bravos de Margarita', ap: 'Bravos', art: 'los', de: 'de Margarita', co: 'Margarita', pl: 'Bravos', ab: 'BRA', c: '#0e76b8', c2: '#ffd02e', bo: '#ffd02e', li: '#ffd02e', vi: '#ffd02e', ini: 'B', est: 'margarita', ve: 1 },
);
Object.assign(PARQUES, {
  monumental: { n: 'Estadio Monumental Simón Bolívar', c: 'Caracas', ve: 1 }, universitario: { n: 'Estadio Universitario', c: 'Caracas', ve: 1 }, valencia: { n: 'Estadio José Bernardo Pérez', c: 'Valencia', ve: 1 }, maracay: { n: 'Estadio José Pérez Colmenares', c: 'Maracay', ve: 1 },
  barquisimeto: { n: 'Estadio Antonio Herrera Gutiérrez', c: 'Barquisimeto', ve: 1 }, puertolacruz: { n: 'Estadio Chico Carrasquel', c: 'Puerto La Cruz', ve: 1 }, maracaibo: { n: 'Estadio Luis Aparicio El Grande', c: 'Maracaibo', ve: 1 }, margarita: { n: 'Estadio Nueva Esparta', c: 'Porlamar', ve: 1 },
});
// Dos vueltas de todos contra todos, cambiando de casa a cada rato: [visita, casa]
const vueltas = n => { const m = n - 1, R = Array.from({ length: m }, (_, r) => [r % 2 ? [r, m] : [m, r], ...Array.from({ length: n / 2 - 1 }, (_, k) => { const i = k + 1, a = (r + i) % m, b = (r - i + m) % m; return i % 2 ? [b, a] : [a, b]; })]); return R.concat(R.map(j => j.map(([a, b]) => [b, a]))); };
const MOMVE = [ // lo que pasa entre juego y juego cuando estás allá. Van al final de los demás: el número de cada uno se queda guardado
  { ve: 1, c: [5], q: 'La señora de la posada', f: 'Mijo, usted está muy flaco. Siéntese, que hay arepas y el café está recién colado.', o: [['Repetir', { con: 1, med: 3 }, 'La tercera te la envolvió para el camino. Llegaste al estadio con las manos calientes.'], ['Enseñarle a hacer mangú', { med: 6 }, 'Ahora en esa casa hay mangú los domingos y arepa los lunes.']] },
  { ve: 1, c: [5], b: 1, q: 'El que vende tequeños en la grada', f: '¡Epa, dominicano! Si la botas esta noche, los tequeños van por mi cuenta.', o: [['Trato hecho', { pod: 2 }, 'Se quedó sin tequeños en el quinto. Desde entonces te grita antes de cada turno.'], ['Mejor los pago yo', { med: 6 }, 'Le compraste la bandeja completa para los muchachos de la grada. Al otro día eran el doble.']] },
  { ve: 1, c: [5], q: 'Tu compañero de cuarto', f: 'Aquí en diciembre se oye gaita hasta en el ascensor. Vente, que hay una parranda en la esquina.', o: [['Ir un ratito', { med: 5, pts: 3 }, 'Terminaste tocando la charrasca. Nadie te preguntó de dónde eras.'], ['Quedarme en la jaula', { ojo: 1, vel: 1 }, 'La gaita se oía hasta allá. Bateaste al compás sin darte cuenta.']] },
  { ve: 1, c: [5], q: 'Tu mamá, por teléfono', f: '¿Y tú estás comiendo bien por allá? Aquí pusimos el juego en la sala, y tu papá no se quita la gorra de tu equipo.', o: [['Traerlos a un juego', { din: -150000, med: 10 }, 'Tu papá nunca había montado un avión. La foto en el home la tiene de portada en el teléfono.'], ['Mandarles las camisetas', { med: 5 }, 'Tu mamá se la pone para cocinar. Dice que trae suerte.']] },
  { ve: 1, c: [5], p: 1, q: 'El receptor', f: 'Pana, confía en mi guante. Si te la pido adentro, tírala adentro aunque te tiemblen las piernas.', o: [['Tirarla donde él diga', { ctl: 2 }, 'Tiraste nueve entradas sin mover la cabeza ni una vez.'], ['Enseñarle mi mejor pitcheo', { mov: 2 }, 'Lo recibió veinte veces hasta que dejó de botarlo. Ahora te lo pide con dos strikes.']] },
];
const APEVE = ['Rondón', 'Chirinos', 'Colmenares', 'Urdaneta', 'Briceño', 'Marcano', 'Guédez', 'Bracho', 'Rangel', 'Montilla', 'Escalona', 'Parra', 'Quintero', 'Zambrano', 'Villalobos', 'Mendoza', 'Salazar', 'Perdomo', 'Camacho', 'Navas'];
const LIGAINV = [
  { k: 'rd', n: 'La pelota dominicana', l: 'Pelota dominicana', en: 'en la pelota dominicana', a: 'a la pelota dominicana', la: 'la pelota dominicana', co: 'LIDOM', pais: 'República Dominicana', gent: 'dominicano' },
  { k: 've', n: 'La pelota venezolana', l: 'Pelota venezolana', en: 'en la pelota venezolana', a: 'a la pelota venezolana', la: 'la pelota venezolana', co: 'Venezuela', pais: 'Venezuela', gent: 'venezolano' },
];
const Ve = {
  REG: 14, RRJ: 8, CAL: vueltas(8), RR: vueltas(6).map(d => d.filter(p => !p.includes(5))), // con cinco equipos, en cada fecha descansa uno
  es: i => i > 5, // ese equipo de invierno es de Venezuela
  on: (g = G) => !!g && (g.cat ?? 5) === 5 && g.eq > 5, // estás jugando allá
  eqInv: (g = G) => !g ? null : (g.cat ?? 5) === 5 ? g.eq : g.alt?.[5]?.eq ?? null, // tu equipo de invierno, si ya firmaste con uno
  liga: i => LIGAINV[i > 5 ? 1 : 0],
  mia: (g = G) => { const i = Ve.eqInv(g); return i === null ? null : Ve.liga(i); },
  mismo: (i, eq = G.eq) => i > 5 === eq > 5, // de la misma liga que el tuyo
  mios: (eq = G?.eq ?? 0) => EQ.map((_, i) => i).filter(i => Ve.mismo(i, eq)),
  vec: (k, eq = G?.eq ?? 0) => { const L = Ve.mios(eq); return EQ[L[((L.indexOf(eq) + k) % L.length + L.length) % L.length]]; }, // el equipo que va k puestos después del tuyo
  pais: (g = G) => PAIS[Ve.on(g) ? 1 : 0], rivales: () => Ve.on() ? [110, 112, 113] : [111, 112, 113], sede: () => Ve.on() ? 'monumental' : 'quisqueya', // la Serie del Caribe
  parque: est => !!PARQUES[est]?.ve,
  voces(eq, modo) { // los paquetes de voz que hacen falta: los nombres de los equipos que juegan y lo propio de la liga
    const m = G?.partido, D = typeof Du !== 'undefined' && Du.on && Du.P ? Du.P.map(p => EQ[p?.eq]) : [eq, G && miEq(), m && equipo(m.riv)], L = [...new Set(D.filter(e => e?.ve).map(e => 'v_v' + e.id))]; return L.length || Ve.on() ? [...(modo === 'menu' && !G?.oferta ? [] : L), 'v_ve'] : [];
  },
  nombre: e => EQ.some(x => x !== e && x.ap === e?.ap) ? e.n : e.ap, // hay Tigres, Leones y Águilas en los dos países
  /* ---------- La temporada ---------- */
  dia: () => Ve.on() ? Ve.CAL[(G.j + G.temp - 1) % Ve.REG].map(p => p.map(k => k + 6)) : CAL[(G.j + G.temp - 1) % REG],
  ronda: (r = G.rr.r) => (Ve.RR[r] || []).map(p => p.map(k => G.rr.eqs[k])),
  gana: (a, b) => Math.random() < .5 + ((G.tabla[a]?.f || 0) - (G.tabla[b]?.f || 0)) * .35 ? a : b,
  salta() { while (G.rr.r < Ve.RR.length && !Ve.ronda().some(p => p.includes(G.eq))) { T.otros(Ve.ronda(), G.rr.t, G.rr.eqs); G.rr.r++; } }, // las fechas en que te toca descansar
  abreRR(quinto) { const o = T.orden(); G.fase = 'rr'; G.j = 0; G.serie = null; G.rr = { eqs: [...o.slice(0, 4).map(x => x.i), quinto], t: Array.from({ length: 5 }, () => ({ g: 0, p: 0, f: 0 })), r: 0 }; Ve.salta(); },
  cierraReg(o, pos) { // se acabaron los catorce juegos: cuatro pasan directo, el quinto y el sexto se juegan el último puesto y los otros dos se van
    if (pos > 5) return T.fin({ fuera: 'reg', pos: pos + 1 });
    if (pos > 3) { G.fase = 'comodin'; G.serie = { riv: o[pos === 4 ? 5 : 4].i, g: 0, p: 0, casa: pos === 4 }; return { paso: 'comodin', pos: pos + 1 }; }
    let q = o[4].i; if (Ve.gana(o[4].i, o[5].i) !== q && Ve.gana(o[4].i, o[5].i) !== q) q = o[5].i; Ve.abreRR(q); return { paso: 'rr', pos: pos + 1, com: q };
  },
  cierraCom(gano) { const s = G.serie; s[gano ? 'g' : 'p']++; const pide = s.casa ? 1 : 2; if (s.g >= pide) { Ve.abreRR(G.eq); return { paso: 'rr', pos: s.casa ? 5 : 6, com: G.eq }; } if (s.p >= 3 - pide) return T.fin({ fuera: 'comodin', pos: s.casa ? 5 : 6 }); return null; }, // al de quinto le basta con ganar uno; el de sexto tiene que ganar los dos
  hoyCom() { const s = G.serie; return { fase: 'comodin', riv: s.riv, casa: s.casa, est: EQ[s.casa ? G.eq : s.riv].est, tarde: false, inn: 9, f: Math.max(.15, (G.tabla[s.riv]?.f || 0) + .12), tit: `Juego del comodín${s.g + s.p ? ', el segundo' : ''}` }; },
  /* ---------- Carreras que llegan por un enlace ---------- */
  sanea(n, g, eq, tab, S, N) {
    const L = v => Array.isArray(v) ? v : [], va = { tabla: tab(n.tabla, 14), stats: S(n.stats) }, de = v => N(v, 6, 13), eqs = L(n.rr?.eqs).map(de), rr = eqs.length === 5 && new Set(eqs).size === 5 && eqs.includes(eq) ? { eqs, t: tab(n.rr.t, 5), r: N(n.rr.r, 0, Ve.RR.length) } : null, s = n.serie || {}, riv = de(s.riv), se = { g: N(s.g, 0, 1), p: N(s.p, 0, 1), casa: !!s.casa };
    if (n.fase === 'reg') Object.assign(g, va, { j: N(n.j, 0, Ve.REG - 1) }); else if (n.fase === 'comodin' && riv !== eq) Object.assign(g, va, { fase: 'comodin', j: Ve.REG, serie: { riv, ...se } });
    else if (n.fase === 'rr' && rr) { Object.assign(g, va, { fase: 'rr', j: N(n.j, 0, Ve.RRJ - 1), rr }); const G_ = G; G = g; Ve.salta(); if (rr.r >= Ve.RR.length) Object.assign(g, T.nueva(eq, g.nv)); G = G_; }
    else if (n.fase === 'final' && rr && riv !== eq) Object.assign(g, va, { fase: 'final', j: Ve.RRJ, rr, serie: { riv, ...se } });
    else if (n.fase === 'caribe' && rr) { const rc = v => { const x = N(v, 110, 113); return x === 111 ? 110 : x; }; Object.assign(g, va, { fase: 'caribe', j: Ve.RRJ, rr, serie: { riv: rc(s.riv), sig: rc(s.sig), g: N(s.g, 0, 1), p: 0 } }); }
  },
  /* ---------- Lo que se ve: el relámpago del Catatumbo, que de noche alumbra el lago sin que se oiga un trueno ---------- */
  relampago() {
    const ge = new THREE.CylinderGeometry(846, 846, 300, 48, 1, true, Math.PI - .95, 1.9); ge.translate(0, 120, 0);
    const m = new THREE.ShaderMaterial({ side: THREE.BackSide, transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, uniforms: { time: Mo.tiempo }, vertexShader: 'varying vec3 p;void main(){p=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}', fragmentShader: `uniform float time;varying vec3 p;
      float h(float n){return fract(sin(n*91.17)*47453.5);}float r(float x){float i=floor(x),f=fract(x);f=f*f*(3.-2.*f);return mix(h(i),h(i+1.),f);}
      void main(){float a=degrees(atan(p.x,-p.z)),e=degrees(atan(p.y,846.));vec3 c=vec3(0.);
        for(int k=0;k<3;k++){float K=float(k),t=time*(.31+.07*K)+K*3.7,i=floor(t),f=fract(t);float hay=step(.52,h(i+K*17.));float s=exp(-f*13.)+.7*exp(-abs(f-.16)*38.)*step(.4,h(i+5.+K))+.5*exp(-abs(f-.30)*30.)*step(.6,h(i+9.+K));s*=hay;
          float az=mix(-34.,30.,h(i*1.3+K*7.)),el=5.5+5.*h(i+2.);float d=length(vec2((a-az)*.52,(e-el)*1.05));c+=vec3(.46,.42,.86)*s*exp(-d*d*.045)*.85+vec3(.80,.78,1.)*s*exp(-d*d*.35)*.30;
          float q=(e-1.)*1.7+i*13.+K*31.;float x=az+(r(q)-.5)*5.+(r(q*2.7)-.5)*2.2+(r(q*7.)-.5)*.8;float w=.05+.012*e;float l=smoothstep(w,0.,abs(a-x))*step(e,el+1.5)*smoothstep(.6,1.4,e);c+=vec3(.95,.93,1.)*l*s*1.5*step(.45,h(i+11.+K));}
        gl_FragColor=vec4(c,1.);\n#include <tonemapping_fragment>\n#include <colorspace_fragment>\n}` });
    const o = new THREE.Mesh(ge, m); o.renderOrder = -6; o.frustumCulled = false; return o;
  },
  /* ---------- Firmar: un apartado para cada país ---------- */
  pinta(L, c, mio) { // las ofertas de la mesa, separadas por liga
    const T_ = LIGAINV.map((l, k) => ({ ...l, kk: l.k, k, O: L.map((o, i) => [o, i]).filter(([o]) => Ve.es(o.e) === !!k) })).filter(t => t.O.length); if (T_.length < 2) return null; let v = this.ve ?? (Ve.on() ? 1 : 0); if (!T_.some(t => t.k === v)) v = T_[0].k; this.ve = v; const t = T_.find(z => z.k === v);
    return `<div class="paises" role="tablist">${T_.map(z => `<button role="tab" data-pa="${z.k}" aria-selected="${z.k === v}"><i class="ban ban-${z.kk}"></i>${z.co}</button>`).join('')}</div><p class="nota lig">${v ? 'Ocho equipos y 14 juegos. Cuatro pasan directo al Round Robin, y el quinto y el sexto se juegan el comodín.' : 'Seis equipos y 10 juegos. Pasan cuatro al Round Robin.'}</p><div class="ofertas">${t.O.map(([o, i]) => mio(o, i)).join('')}</div>`;
  },
};
