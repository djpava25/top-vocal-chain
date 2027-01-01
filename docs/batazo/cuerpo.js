// El cuerpo de cada pelotero: estatura y complexión. Solo cambia cómo se ve: no la fuerza, ni la velocidad, ni la zona de strike.
// talla: 0 normal, 1 bajito, 2 alto. cuerpo: 0 normal, 1 flaco, 2 fuerte, 3 gordo. alto: la escala. forma: el cuerpo.
const Cuerpo = {
  ALTO: [1, .925, 1.072],
  T: [[1, 'Bajito'], [0, 'Normal'], [2, 'Alto']],
  F: [[1, 'Flaco'], [0, 'Normal'], [2, 'Fuerte'], [3, 'Gordo']],
  copia: y => ({ ...(y?.talla ? { talla: clamp(y.talla | 0, 0, 2) } : {}), ...(y?.cuerpo ? { cuerpo: clamp(y.cuerpo | 0, 0, 3) } : {}) }),
  // tu pelotero y los de los demás jugadores (cv: 2) usan lo que escogieron; los de la computadora tienen cada uno el suyo
  de(y) { return y && y.cv !== 2 ? this.otro(y) : { alto: this.ALTO[y?.talla | 0] || 1, forma: clamp(y?.cuerpo | 0, 0, 3) }; },
  // Los de la computadora, según la posición (como F.puestos, y 8 el receptor): siempre sale igual para el mismo pelotero
  PUESTOS: [
    [[1.05, 0], [1.04, 1], [1.02, 0], [1.065, 2], [1, 0]], // lanzador
    [[1.055, 2], [1.045, 3], [1.065, 0], [1.02, 3]], // primera
    [[.935, 1], [.95, 0], [.945, 2], [.975, 1]], // segunda
    [[.975, 1], [1, 0], [.95, 0], [1.02, 1]], // campocorto
    [[1, 2], [1.025, 0], [.98, 2], [1.01, 3]], // tercera
    [[1, 2], [1.035, 0], [.975, 3], [.99, 0]], // jardín izquierdo
    [[1, 1], [.975, 0], [1.04, 1], [1.01, 0]], // jardín central
    [[1.06, 2], [1.035, 0], [1.05, 2], [1, 0]], // jardín derecho
    [[.965, 2], [.955, 3], [.985, 2], [.97, 0]], // receptor
  ],
  RESTO: [[1, 0], [1.01, 0], [1.05, 0], [.95, 1], [1.02, 2], [.975, 3], [.99, 0], [1.04, 1], [.945, 2], [1.06, 2]],
  otro(q, pos) {
    let h = 2166136261; const a = String(q.apellido || q.nombre || '').trim().split(/\s+/).pop().toLowerCase(); for (const c of a || `${q.num ?? ''}|${q.cara ?? ''}`) h = Math.imul(h ^ c.charCodeAt(0), 16777619) >>> 0;
    const L = this.PUESTOS[pos] || this.RESTO, [alto, forma] = L[(h >>> 7) % L.length];
    return { alto: +(alto + ((h >>> 17) % 21 - 10) / 1000).toFixed(3), forma };
  },

  /* ---------- La forma ---------- */
  // cuánto engorda o adelgaza cada parte, medido desde su hueso (0.2 = un 20 % más ancha). panza y pecho: cuánto salen al frente, en metros
  FORMAS: [
    null,
    { cadera: -.09, col1: -.15, col2: -.11, cuello: -.10, cabeza: -.025, clav: -.08, brazo: -.22, ant: -.17, antT: -.11, muslo: -.17, pierna: -.13, panza: -.004, pecho: -.006 }, // flaco
    { cadera: .02, col1: -.01, col2: .26, cuello: .28, cabeza: 0, clav: .28, brazo: .66, ant: .40, antT: .17, muslo: .23, pierna: .21, panza: -.003, pecho: .028 }, // fuerte
    { cadera: .24, col1: .34, col2: .19, cuello: .28, cabeza: .065, clav: .09, brazo: .30, ant: .18, antT: .08, muslo: .26, pierna: .15, panza: .072, pecho: .006 }, // gordo
  ],
  _u: [],
  // los números que le tocan a cada hueso (se calculan una vez por forma y los comparten todos los que la tengan)
  forma(n, D, BI) {
    if (this._u[n]) return this._u[n];
    const N = D.h.length, A = Array.from({ length: N }, () => new THREE.Vector4(0, 0, 0, 0)), E = Array.from({ length: N }, () => new THREE.Vector3(0, 1, 0)), K = this.FORMAS[n], J = i => new THREE.Vector3(...D.j[i]);
    // cada hueso, hasta dónde llega: el torso es un eje derecho; los brazos y las piernas, el suyo
    const pon = (nombre, k, hasta) => { const i = BI[nombre]; if (i === undefined) return; const a = J(i); A[i].set(a.x, a.y, a.z, k); if (hasta) E[i].copy(J(BI[hasta])).sub(a).normalize(); };
    if (K) {
      for (const [b, k] of [['cadera', K.cadera], ['col1', K.col1], ['col2', K.col2], ['cuello', K.cuello], ['cabeza', K.cabeza]]) pon(b, k);
      for (const S of 'LR') { pon('clav' + S, K.clav, 'brazo' + S); pon('brazo' + S, K.brazo, 'ant' + S); pon('ant' + S, K.ant, 'antT' + S); pon('antT' + S, K.antT, 'mano' + S); pon('muslo' + S, K.muslo, 'pierna' + S); pon('pierna' + S, K.pierna, 'pie' + S); }
      for (const S of 'LR') A[BI['clav' + S]].y -= .06; // el hombro engorda hacia arriba sin encoger el cuello
    }
    return this._u[n] = { uFoA: { value: A }, uFoE: { value: E }, uFoP: { value: new THREE.Vector3(K ? 1 : 0, K?.panza || 0, K?.pecho || 0) } };
  },
  // lo que se le añade al material de los peloteros
  VS: n => `\n#ifdef USE_SKINNING\nuniform vec4 uFoA[${n}];uniform vec3 uFoE[${n}],uFoP;\n#endif\n`,
  VB: n => `
#ifdef USE_SKINNING
if(uFoP.x>.5&&abs(aZ.x-11.)>.5){vec3 o_=vec3(0.);float to=0.;for(int i=0;i<4;i++){float w=skinWeight[i];if(w<=0.)continue;int b=int(skinIndex[i]+.5);if(b>=${n})continue;vec3 r=position-uFoA[b].xyz,e=uFoE[b];r-=e*dot(r,e);float l=length(r);o_+=r*uFoA[b].w*w*min(1.,.16/max(l,.001));if(b<3||b==5||b==12)to+=w;}
 float y=position.y,fr=smoothstep(-.02,.09,position.z)*(1.-smoothstep(.15,.27,abs(position.x)))*to;
 o_.z+=fr*(uFoP.y*exp(-pow((y-1.09)/.14,2.))+uFoP.z*exp(-pow((y-1.40)/.09,2.)));transformed+=o_;}
#endif`,
};
