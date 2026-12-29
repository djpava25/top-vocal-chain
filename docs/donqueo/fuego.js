// Takeover: el que está metiendo se va calentando, y cuando se llena se prende en fuego por un rato. Aquí van también las estrellas y los nombres debajo de los jugadores.
const Fuego = { DUR: 60 };
{
  const va = V(), vb = V(), vc = V(), hy = Math.hypot, DUR = Fuego.DUR, F = [];
  // en tu equipo de la carrera las figuras se sacan otra vez, contándote a ti
  Fuego.marcaFiguras = c => Pa.eq.forEach(E => { E.pl.forEach(d => { d.fig = d.yo && c.rol === 'estrella' ? 1 : 0; }); figuras(E.pl).forEach(d => { d.fig = 1; }); });

  /* ---------- El calor: sube con las canastas, más si van seguidas, y se enfría con los fallos y con el tiempo ---------- */
  const sube = (j, v) => { v *= Pa.Q(j, 'calor'); if (j.fu) { j.fu.t = Math.min(DUR, j.fu.t + v * 34); return; } j.cal = clamp((j.cal || 0) + v * (j.d.fig ? 1.15 : 1) * clamp(Math.sqrt(120 / (Pa.c.cuarto || 120)), .8, 1.3)); /* en juegos cortos se calienta más rápido */ if (j.cal > .45 && window.Son) Son.calienta?.(); if (j.cal >= 1) prende(j); };
  const baja = (j, v) => { if (j.fu) j.fu.t -= v * 42; else j.cal = Math.max(0, (j.cal || 0) - v); };
  const falla = j => { j.rac = 0; baja(j, .10); };
  const prende = Fuego.prende = j => { j.cal = 1; j.fu = { t: DUR, k: 0, s: rnd(9), n: 0 }; const a = { ...j.d.at }; for (const k in a) a[k] = Math.min(99, a[k] + (/tri|med|ban|don/.test(k) ? 14 : 8)); j.at = a; j.en = 1; Pa.ev('fuego', { j }); };
  const apaga = (j, di = true) => { j.fu = null; j.cal = .12; j.rac = 0; j.at = j.d.at; if (di) Pa.ev('apaga', { j }); };
  let tiro = null, tA = 0, perA = 0, aro = null; const cola = [];
  Fuego.ev = (n, d) => {
    if (Pa.c?.demo) return;
    if (n === 'canasta') { const j = d.j; if (d.tipo === 'libre') return sube(j, .03); if (j.fu) { d.fuego = 1; j.fu.n++; aro = { R: Arena.aros[Pa.lado(j.eq) > 0 ? 1 : 0], t: 1.25 }; } const r = Math.min(3, j.rac || 0); j.rac = (j.rac || 0) + 1; sube(j, ((d.vale === 3 ? .30 : .20) + (d.tipo === 'donqueo' ? .06 : 0)) * (1 + .25 * r)); if (d.pas && d.pas !== j) sube(d.pas, .05); }
    else if (n === 'tiro') tiro = d.tipo === 'libre' ? null : d;
    else if (n === 'tapon') { sube(d.j, .10); falla(d.a); tiro = null; }
    else if (n === 'robo' || n === 'corta') { sube(d.j, .08); if (d.a) baja(d.a, .06); }
    else if (n === 'rebote') sube(d.j, .02);
  };

  /* ---------- Las llamas ---------- */
  const NQ = 176; let mal, G, piso = [], n = 0;
  const ruido = () => { // manchas suaves que se repiten sin costura
    const S = 128, D = new Uint8Array(S * S * 4), r = semilla('candela'), capa = c => { const T = Float32Array.from({ length: c * c }, () => r()), s = x => x * x * (3 - 2 * x); return (x, y) => { x *= c / S; y *= c / S; const i = Math.floor(x), j = Math.floor(y), u = s(x - i), v = s(y - j), g = (a, b) => T[(b % c) * c + a % c]; return (g(i, j) * (1 - u) + g(i + 1, j) * u) * (1 - v) + (g(i, j + 1) * (1 - u) + g(i + 1, j + 1) * u) * v; }; };
    const suma = L => { const C = L.map(([c, a]) => [capa(c), a]), t = L.reduce((q, [, a]) => q + a, 0); return (x, y) => C.reduce((q, [f, a]) => q + f(x, y) * a, 0) / t; }, A = suma([[4, 1], [8, .7], [16, .4], [32, .2]]), B = suma([[8, 1], [16, .7], [32, .4], [64, .2]]); for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) { const o = (y * S + x) * 4; D[o] = clamp((A(x, y) - .5) * 1.9 + .5) * 255; D[o + 1] = clamp((B(x, y) - .5) * 1.9 + .5) * 255; D[o + 3] = 255; }
    const t = new THREE.DataTexture(D, S, S); t.wrapS = t.wrapT = THREE.RepeatWrapping; t.magFilter = THREE.LinearFilter; t.minFilter = THREE.LinearMipmapLinearFilter; t.generateMipmaps = true; t.needsUpdate = true; return t; };
  Fuego.iniciar = () => {
    const tR = { value: ruido() }, junta = { transparent: true, depthWrite: false, blending: THREE.CustomBlending, blendSrc: THREE.OneFactor, blendDst: THREE.OneMinusSrcAlphaFactor };
    // cada llama es una lengua que mira a la cámara: nace en un punto del cuerpo, sube y se queda atrás si el jugador corre
    G = new THREE.InstancedBufferGeometry(); const P = [], I = [], K = 6; for (let i = 0; i <= K; i++) P.push(-1, i / K, 0, 1, i / K, 0); for (let i = 0; i < K; i++) { const a = i * 2; I.push(a, a + 1, a + 3, a, a + 3, a + 2); } G.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); G.setIndex(I); for (const k of ['aP', 'aV', 'aK']) G.setAttribute(k, new THREE.InstancedBufferAttribute(new Float32Array(NQ * 4), 4).setUsage(THREE.DynamicDrawUsage)); G.instanceCount = 0;
    mal = new THREE.Mesh(G, new THREE.ShaderMaterial({ ...junta, side: THREE.DoubleSide, uniforms: { time: Mo.tiempo, tR }, vertexShader: `attribute vec4 aP,aV,aK;uniform float time;varying vec2 q;varying vec3 k;
void main(){float y=position.y,h=aV.w,s=aK.x*6.2832;q=position.xy;k=aK.xyw;vec3 c=aP.xyz,v=normalize(cameraPosition-c);c-=v*aK.z;
 vec3 d=vec3(0.,h*(1.-aK.w),0.)-aV.xyz*(h*.24);vec3 r=normalize(cross(d,v));float o=sin(time*7.3+s+y*3.6)*.16+sin(time*12.1+s*2.3+y*6.)*.08;
 vec3 p=c+d*(y-.10)+r*(position.x+o*y*1.5)*aP.w;gl_Position=projectionMatrix*viewMatrix*vec4(p,1.);}`,
      fragmentShader: SH(`uniform sampler2D tR;uniform float time;varying vec2 q;varying vec3 k;
void main(){float y=q.y,s=k.x;vec2 a=vec2(q.x*.20+s*3.7,y*.40-time*.95+s*5.1);float n=texture2D(tR,a).r,m=texture2D(tR,vec2(q.x*.42-s*2.9,y*.85-time*1.65)).g;
 float x=q.x+(m-.5)*.75*y,w=.86*pow(1.-y,.62)*smoothstep(-.10,.20,y);float f=1.-abs(x)/(w+.02);f=clamp(f,0.,1.);f=f*1.35+(n*.62+m*.38-.62)*(.75+1.25*y);f=smoothstep(.10,.95,f)*smoothstep(1.,.80,y)*k.y;
 vec3 c=mix(vec3(.52,.018,.002),vec3(.95,.140,.008),smoothstep(.04,.40,f));c=mix(c,vec3(1.,.36,.035),smoothstep(.32,.70,f));c=mix(c,vec3(1.,.68,.21),smoothstep(.66,1.,f));
 float al=smoothstep(0.,.32,f);gl_FragColor=vec4(c*al*(.95+f*1.15),al*.84);}`) }));
    mal.frustumCulled = false; mal.renderOrder = 7; mal.visible = false; Mo.S.add(mal);
    // el piso debajo del que está prendido: una corona de fuego y su claridad
    for (let i = 0; i < 2; i++) { const m = new THREE.ShaderMaterial({ ...junta, polygonOffset: true, polygonOffsetFactor: -3, polygonOffsetUnits: -3, uniforms: { time: Mo.tiempo, tR, e: { value: 0 }, s: { value: i * .37 } }, vertexShader: 'varying vec2 u;void main(){u=position.xy;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}', fragmentShader: SH(`uniform sampler2D tR;uniform float time,e,s;varying vec2 u;
void main(){float r=length(u),a=atan(u.y,u.x)/6.28318;float n=texture2D(tR,vec2(a*3.+s,r*.55-time*.42)).r,m=texture2D(tR,vec2(a*6.-s,r*1.1-time*.80)).g;float t=n*.6+m*.4;
 float b=smoothstep(.60,.67,r),L=.70+.52*max(t-.30,0.)*1.7;float f=b*(1.-smoothstep(L-.12,L+.05,r));f+=(1.-smoothstep(.015,.05,abs(r-.665)))*.55;f=clamp(f,0.,1.)*e;
 vec3 c=mix(vec3(.62,.020,.002),vec3(1.,.20,.012),smoothstep(1.05,.68,r)*(.45+.8*t));c=mix(c,vec3(1.,.55,.12),smoothstep(.70,1.,f)*smoothstep(.80,.64,r));
 float g=exp(-r*r*1.5)*e*(.85+.15*sin(time*17.+s*9.)*sin(time*7.)),h=smoothstep(.70,.25,r)*e*(.55+.45*t);gl_FragColor=vec4(c*f*1.5+vec3(.60,.075,.006)*(g*.40+h*.30),f*.90+g*.16+h*.30);}`) }); const o = new THREE.Mesh(new THREE.PlaneGeometry(3.2, 3.2), m); o.rotation.x = -Math.PI / 2; o.renderOrder = 2; o.visible = false; Mo.S.add(o); piso.push(o); }
    caja = $('#nombres'); caja.innerHTML = Array.from({ length: 10 }, () => `<div class="nj" hidden>${ESTRELLA}<b></b></div>`).join(''); E = [...caja.children].map(e => ({ e, b: e.lastElementChild, c: null, t: null, v: false }));
  };
  const llama = (p, w, h, v, s, k, tras, tipo = 0) => { if (n >= NQ || k < .02) return; const o = n * 4, A = G.attributes, a = A.aP.array, b = A.aV.array, c = A.aK.array; a[o] = p.x; a[o + 1] = p.y; a[o + 2] = p.z; a[o + 3] = w; b[o] = v.x; b[o + 1] = v.y; b[o + 2] = v.z; b[o + 3] = h; c[o] = s; c[o + 1] = k; c[o + 2] = tras; c[o + 3] = tipo; n++; };
  // de dónde salen: [hueso, ancho, alto, corrido hacia atrás de la cámara, subida, cuántas]
  const PTS = [['cabeza', .19, .42, .15, .06, 1], ['col2', .30, .64, .22, .02, 2], ['cadera', .25, .54, .19, 0, 2], ...['L', 'R'].flatMap(s => [['brazo' + s, .16, .50, .09, .02, 2], ['ant' + s, .12, .40, .05, 0, 1], ['mano' + s, .11, .38, .02, 0, 2], ['pierna' + s, .13, .40, .08, 0, 1], ['pie' + s, .14, .40, .04, -.03, 2]])];
  const cuerpo = (j, dt) => { const f = j.fu, P = j.P, g = P.g.position; f.k = Math.min(1, f.k + dt * 1.6); f.v ||= V(); if (f.x !== undefined && dt > 1e-4) { vc.set((g.x - f.x) / dt, 0, (g.z - f.z) / dt); if (vc.length() < 11) f.v.lerp(vc, 1 - Math.exp(-dt * 9)); } f.x = g.x; f.z = g.z; f.ini = (f.ini ?? 1) * Math.exp(-dt * 2.4); if (!P.g.visible) return false;
    const fin = clamp(f.t / 6), k = f.k * (.55 + .45 * fin), T = (1 + f.ini * .9) * (1 + .28 * smooth((Mo.C.position.distanceTo(g) - 7) / 9)), /* de lejos las llamas van más grandes, para que se noten en el teléfono */ poco = Mo.calidad < 1; PTS.forEach(([h, w, a, tr, sb, c], i) => { P.junta(h, va); va.y += sb; P.aMundo(va); for (let q = 0; q < (poco ? 1 : c); q++) { const s = (i * .137 + q * .41 + f.s) % 1, u = .82 + .30 * Math.sin(Mo.tiempo.value * (3.1 + s * 3) + s * 40); vb.set(va.x + Math.sin(s * 50) * w * .45, va.y, va.z + Math.cos(s * 70) * w * .45); llama(vb, w * P.esc * (.92 + .2 * q) * T, a * P.esc * u * T, f.v, s, k, tr * (q ? .35 : 1)); } });
    P.mat.userData.u.uFu.value = k * (.80 + .20 * Math.sin(Mo.tiempo.value * 19 + f.s) * Math.sin(Mo.tiempo.value * 7.3)); f.b = (f.b || 0) + dt * (poco ? 7 : 16); while (f.b > 1) { f.b--; P.junta(['manoL', 'manoR', 'pieL', 'pieR', 'col2', 'brazoL', 'brazoR'][Math.floor(rnd(7))], va); P.aMundo(va); Fx.brasa(va, f.v); } return true; };
  const pelota = (p, v, k, vuela) => { cola.unshift([p.x, p.y, p.z, v.x, v.y, v.z]); if (cola.length > 30) cola.pop(); vb.copy(v).multiplyScalar(vuela ? 1 : .5); if (!vuela) { for (let i = 0; i < 3; i++) llama(p, .15, .38, vb, i * .31 + .05, k, i ? -.05 : .06); return; } for (let i = 0; i < 5; i++) llama(p, [.20, .17, .15, .12, .10][i], [.16, .24, .32, .42, .52][i], vb, i * .27 + .05, k, i < 2 ? .05 : -.02, 1); for (let i = 4; i < cola.length; i += 4) { const c = cola[i], u = 1 - i / 34; if (hy(c[0] - p.x, c[1] - p.y, c[2] - p.z) > 6) break; va.set(c[0], c[1], c[2]); vb.set(c[3], c[4], c[5]); llama(va, .15 * u, .30, vb, i * .173, k * u * .9, 0, 1); llama(va, .11 * u, .42, vb, i * .291, k * u * .8, 0, 1); } };
  // lo que está ardiendo en este cuadro
  const pinta = dt => {
    n = 0; let q = 0; F.length = 0; const vivo = Pa.on && !Pa.c?.demo && UI.modo !== 'menu', rep = vivo && TV.enRepe(); if (vivo) for (const j of Pa.J) { const u = j.P.mat.userData.u.uFu; if (!j.fu) { if (u.value) u.value = 0; continue; } F.push(j); if (cuerpo(j, dt)) { const o = piso[q++]; if (o) { const p = j.P.g.position, m = o.material.uniforms; o.visible = true; o.position.set(p.x, .014 + q * .001, p.z); o.scale.setScalar((1 + j.fu.ini * .7) * .94); m.e.value = j.fu.k * (.5 + .5 * clamp(j.fu.t / 6)); } } if (F.length > 2) break; }
    for (; q < 2; q++) if (piso[q].visible) piso[q].visible = false;
    if (vivo) { const b = Fx.bola.position, D = rep ? null : Bola.due, aire = rep ? TV.repD()?.fuego : Bola.est === 'aire' && Bola.ult?.fu && !(Pa.tiroI?.ya); if (D?.fu) pelota(b, D.fu.v || vc.set(0, 0, 0), .62 * D.fu.k, false); else if (aire) pelota(b, rep ? vc.set(0, 0, 0) : Bola.v, 1, true); else cola.length = 0;
      if (aro) { aro.t -= dt; const R = aro.R, k = clamp(aro.t / .8); if (aro.t <= 0 || !R) aro = null; else for (let i = 0; i < 12; i++) { const a = i / 12 * 6.2832, r = ARO_R + .02; va.set(R.x + Math.cos(a) * r, ARO_Y + .01, Math.sin(a) * r); vb.set(0, 0, 0); llama(va, .12, .30 + .28 * k, vb, i * .083, k, 0); if (i % 2) { va.y -= .30; va.x = R.x + Math.cos(a) * .15; va.z = Math.sin(a) * .15; llama(va, .09, .28, vb, i * .17, k * .8, 0); } } } }
    G.instanceCount = n; mal.visible = n > 0; if (n) for (const k of ['aP', 'aV', 'aK']) { const a = G.attributes[k]; a.clearUpdateRanges(); a.addUpdateRange(0, n * 4); a.needsUpdate = true; } };
  Fuego.borra = () => { tiro = aro = null; cola.length = 0; F.length = 0; if (mal) { mal.visible = false; piso.forEach(o => { o.visible = false; }); } };

  /* ---------- Estrellas y nombres ---------- */
  const ESTRELLA = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 1.6l3.1 6.8 7.4.8-5.5 5 1.5 7.3L12 17.8l-6.5 3.7L7 14.2 1.500 9.200l7.400-.8z"/></svg>'; let caja, E = []; Fuego.svg = ESTRELLA;
  // el nombre de los tuyos sale cuando tu equipo tiene la bola; la estrella de las figuras, siempre
  const nombres = () => { const on = Pa.on && !Pa.c.demo && UI.modo === 'juego' && !Pa.repe && !TV.toma && ['juego', 'saque', 'salto', 'muerta'].includes(Pa.fase), nom = on && Pa.fase !== 'muerta' && Pa.fase !== 'salto', C = Mo.C.position; for (let i = 0; i < 10; i++) { const L = E[i], j = on ? Pa.J[i] : null, yo = !!j && nom && (Pa.mio < 0 ? Bola.due === j : Pa.pos === Pa.mio && j.eq === Pa.mio), v = !!j && j.P.g.visible && (yo || j.d.fig || !!j.fu); if (L.v !== v) { L.v = v; L.e.hidden = !v; } if (!v) continue;
      const t = j.d.ape; if (L.t !== t) { L.t = t; L.b.textContent = t; } const c = 'nj' + (j.d.fig ? ' fig' : '') + (yo ? ' nom' : '') + (j.fu ? ' arde' : '') + (Pa.manda(j) ? ' tu' : '') + (Pa.mio >= 0 && j.eq !== Pa.mio ? ' riv' : ''); if (L.c !== c) { L.c = c; L.e.className = c; }
      const g = j.P.g.position, dx = C.x - g.x, dz = C.z - g.z, d = hy(dx, dz) || 1, [x, y, ok] = UI.aPant(g.x + dx / d * .50, 0, g.z + dz / d * .50); L.e.style.transform = ok ? `translate(${x.toFixed(1)}px,${y.toFixed(1)}px) translate(-50%,0)` : 'translate(-999px,0)'; } };

  Fuego.tick = dt => {
    if (Pa.on && !Pa.c.demo && Pa.J) { // el tiempo corre con el reloj del juego
      let c = 0; if (Pa.per === perA) c = clamp(tA - Pa.t, 0, 3); tA = Pa.t; perA = Pa.per; if (tiro && (tiro.ya || Pa.tiroI !== tiro)) { if (!tiro.ya) falla(tiro.j); tiro = null; }
      if (c > 0) for (const j of Pa.J) { if (j.fu) { j.fu.t -= c; j.en = Math.min(1, j.en + c * .05); if (j.fu.t <= 0) apaga(j); } else if (j.cal > 0) j.cal = Math.max(0, j.cal - c * .0016); } }
    if (mal) { pinta(dt); nombres(); } };
}
