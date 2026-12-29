// Barba con volumen: encima de la barba pintada va pelo de verdad, con grueso, caída bajo el mentón y borde peludo.
// Sale de la misma malla de la cara y usa sus huesos y sus gestos, así que no flota: donde termina la barba, el grueso llega a cero.
const Barba = (() => {
  const CANAL = [null, 2, 1, 0], FUERTE = [0, .50, .30, 1], FLECOS = 4; // por estilo (1 candado, 2 corta, 3 cerrada): canal de la máscara y cuánto crece
  const sm = (a, b, x) => { const t = clamp((x - a) / (b - a)); return t * t * (3 - 2 * t); };
  let PX = null, PW = 0, PH = 0; const hechas = new Map();
  const pixeles = () => { if (PX) return PX; const im = Jug.T.bar.image, c = document.createElement('canvas'); PW = c.width = im.width; PH = c.height = im.height; const x = c.getContext('2d', { willReadFrequently: true }); x.drawImage(im, 0, 0); return PX = x.getImageData(0, 0, PW, PH).data; };
  const toma = (u, v, k) => { const x = clamp(Math.round(u * PW - .5), 0, PW - 1), y = clamp(Math.round((1 - v) * PH - .5), 0, PH - 1); return PX[(y * PW + x) * 4 + k] / 255; };
  const suave = (u, v, k) => { let s = toma(u, v, k) * 2; for (let i = 0; i < 8; i++) { const a = i * Math.PI / 4; s += toma(u + Math.cos(a) * 4.5 / PW, v + Math.sin(a) * 4.5 / PH, k); } return s / 10; };

  // cuánto sale el pelo en cada punto de la cara (metros), con la barba cerrada entera
  const largo = (x, y, z) => {
    const quijada = sm(1.724, 1.664, y), menton = sm(1.692, 1.650, y) * Math.exp(-((x / .052) ** 2)) * sm(.040, .100, z);
    let l = .0022 + .0100 * quijada + .0250 * menton;
    const bigote = sm(1.695, 1.701, y) * sm(.046, .030, Math.abs(x)) * sm(.105, .118, z); l = lerp(l, .0052, bigote);
    l *= lerp(.35, 1, sm(.000, .050, z)); // junto a la oreja va pegada
    return { l, menton, quijada: quijada * (1 - bigote) };
  };

  // por debajo de esta línea, de la oreja al mentón, no crece: así el borde sigue la quijada y no baja al cuello en escalones
  const linea = (y, z) => { const yb = lerp(1.674, 1.612, sm(.012, .092, z)); return sm(yb - .006, yb + .009, y); };

  // el candado es bigote y chiva unidos: la franja alrededor de la boca se toma del dibujo de la barba cerrada
  const boca = (x, y) => sm(.047, .038, Math.abs(x)) * sm(1.650, 1.660, y) * sm(1.723, 1.714, y);

  const mezcla = (a, b) => { // el punto nuevo entre dos: lo mismo a medias, incluidos los huesos que lo mueven
    const m = { p: a.p.map((v, i) => (v + b.p[i]) / 2), n: a.n.map((v, i) => (v + b.n[i]) / 2), uv: [(a.uv[0] + b.uv[0]) / 2, (a.uv[1] + b.uv[1]) / 2], g: a.g && a.g.map((v, i) => (v + b.g[i]) / 2), h: new Map() };
    for (const q of [a, b]) for (const [k, w] of q.h) m.h.set(k, (m.h.get(k) || 0) + w / 2); return m; };

  const arma = (G, estilo) => {
    pixeles(); const A = G.attributes, ix = G.index.array, k = CANAL[estilo];
    const P = A.position.array, N = A.normal.array, U = A.uv.array, J = A.skinIndex.array, W = A.skinWeight.array, Z = A.aZ.array, GS = A.aG0 ? [A.aG0.array, A.aG1.array, A.aG2.array] : null;
    const V_ = [], de = new Map(), vert = i => { let q = de.get(i); if (q === undefined) { const h = new Map(); for (let j = 0; j < 4; j++) if (W[i * 4 + j]) h.set(J[i * 4 + j], (h.get(J[i * 4 + j]) || 0) + W[i * 4 + j] / 255);
      q = V_.push({ p: [P[i * 3], P[i * 3 + 1], P[i * 3 + 2]], n: [N[i * 3] / 127, N[i * 3 + 1] / 127, N[i * 3 + 2] / 127], uv: [U[i * 2], U[i * 2 + 1]], g: GS && GS.flatMap(a => [a[i * 4] / 127, a[i * 4 + 1] / 127, a[i * 4 + 2] / 127]), h }) - 1; de.set(i, q); } return q; };
    let T = [];
    for (let t = 0; t < ix.length; t += 3) {
      const a = ix[t], b = ix[t + 1], c = ix[t + 2]; if (Z[a * 2] !== 20 || Z[b * 2] !== 20 || Z[c * 2] !== 20 || Math.min(P[a * 3 + 1], P[b * 3 + 1], P[c * 3 + 1]) > 1.775) continue;
      const anillo = estilo === 1 && [a, b, c].some(i => P[i * 3 + 2] > .10 && boca(P[i * 3] * .8, P[i * 3 + 1]) > 0);
      let hay = 0; for (const [x, y, z] of [[1, 0, 0], [0, 1, 0], [0, 0, 1], [.5, .5, 0], [0, .5, .5], [.5, 0, .5], [.33, .33, .34]]) hay = Math.max(hay, toma(U[a * 2] * x + U[b * 2] * y + U[c * 2] * z, U[a * 2 + 1] * x + U[b * 2 + 1] * y + U[c * 2 + 1] * z, k));
      if (hay > .25 || anillo) T.push([vert(a), vert(b), vert(c)]);
    }
    let cara = 0; for (let i = 0; i < A.position.count; i++) if (Z[i * 2] === 20) cara++;
    for (let pasada = cara > 1000 ? 1 : 0; pasada < 2; pasada++) { // la malla de la cara es gruesa: se parte para que la barba salga redonda (la de primer plano ya viene fina)
      const M = new Map(), medio = (a, b) => { const c = a < b ? a * 65536 + b : b * 65536 + a; let q = M.get(c); if (q === undefined) { q = V_.push(mezcla(V_[a], V_[b])) - 1; M.set(c, q); } return q; };
      T = T.flatMap(([a, b, c]) => { const d = medio(a, b), e = medio(b, c), f = medio(c, a); return [[a, d, f], [d, b, e], [f, e, c], [d, e, f]]; });
    }
    for (const v of V_) { v.t = linea(v.p[1], v.p[2]) * lerp(1, .66, sm(1.714, 1.750, v.p[1])); /* arriba la patilla se va perdiendo en el pelo */ v.m = suave(v.uv[0], v.uv[1], k); if (estilo === 1 && v.p[2] > .10) v.m = Math.max(v.m, suave(v.uv[0], v.uv[1], 0) * boca(v.p[0], v.p[1])); v.m *= v.t; }
    T = T.filter(t => t.some(i => V_[i].m > .12));
    // hacia dónde y cuánto crece cada punto
    for (const v of V_) {
      const [x, y, z] = v.p, L = largo(x, y, z), borde = sm(.22, .92, v.m), nl = Math.hypot(...v.n) || 1, n = v.n.map(c => c / nl);
      const caida = .62 * L.menton + .16 * L.quijada, d = [n[0] * (1 - caida), n[1] * (1 - caida) - caida, n[2] * (1 - caida) + .30 * caida], dl = Math.hypot(...d) || 1;
      const l = L.l * FUERTE[estilo] * borde + .0007 * borde; v.o = d.map(c => c / dl * l); v.borde = borde; v.n = n; v.q = v.p.map((c, i) => c + v.o[i]);
    }
    // el grueso se alisa un poco con los vecinos: sin esto el mentón salía con picos
    const vec = V_.map(() => new Set()); for (const [a, b, c] of T) { vec[a].add(b).add(c); vec[b].add(a).add(c); vec[c].add(a).add(b); }
    for (let pasada = 0; pasada < 3; pasada++) { const nuevo = V_.map((v, i) => { if (!vec[i].size) return v.o; const s = [0, 0, 0]; for (const j of vec[i]) for (let c = 0; c < 3; c++) s[c] += V_[j].o[c] / vec[i].size; return v.o.map((c, q) => lerp(c, s[q], .55) * (v.borde < .05 ? v.borde * 20 : 1)); }); V_.forEach((v, i) => { v.o = nuevo[i]; v.q = v.p.map((c, q) => c + v.o[q]); }); }
    // normales de la superficie ya crecida (los puntos repetidos en la costura comparten la suya)
    const clave = v => Math.round(v.p[0] * 2e4) + ',' + Math.round(v.p[1] * 2e4) + ',' + Math.round(v.p[2] * 2e4), S = new Map();
    for (const t of T) { const [a, b, c] = t.map(i => V_[i].q), e = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], f = [c[0] - a[0], c[1] - a[1], c[2] - a[2]], n = [e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0]];
      for (const i of t) { const key = clave(V_[i]), s = S.get(key) || [0, 0, 0]; for (let j = 0; j < 3; j++) s[j] += n[j]; S.set(key, s); } }
    for (const v of V_) { const s = S.get(clave(v)); if (s) { const l = Math.hypot(...s) || 1; v.nq = s.map((c, j) => lerp(v.n[j], c / l, .8 * v.borde)); } else v.nq = v.n; }
    const nv = V_.length, capas = FLECOS + 1, c = nv * capas, pos = new Float32Array(c * 3), off = new Float32Array(c * 3), nor = new Float32Array(c * 3), uv = new Float32Array(c * 2), capa = new Float32Array(c * 3), sj = new Uint8Array(c * 4), sw = new Uint8Array(c * 4), gs = GS ? [0, 1, 2].map(() => new Float32Array(c * 3)) : null;
    V_.forEach((v, i) => {
      const h = [...v.h].sort((a, b) => b[1] - a[1]).slice(0, 4), tot = h.reduce((a, b) => a + b[1], 0) || 1; let usado = 0; const pesos = h.map(([, w]) => Math.round(w / tot * 255)); for (const w of pesos) usado += w; if (pesos.length) pesos[0] += 255 - usado;
      for (let s = 0; s < capas; s++) { const q = s * nv + i; pos.set(v.p, q * 3); off.set(v.o, q * 3); nor.set(v.nq, q * 3); uv.set(v.uv, q * 2); capa[q * 3] = s; capa[q * 3 + 1] = v.borde; capa[q * 3 + 2] = v.t; h.forEach(([b], j) => { sj[q * 4 + j] = b; sw[q * 4 + j] = pesos[j]; }); gs?.forEach((a, j) => a.set(v.g.slice(j * 3, j * 3 + 3), q * 3)); }
    });
    const ind = new Uint16Array(T.length * 3 * capas); for (let s = 0, o = 0; s < capas; s++) for (const t of T) for (const i of t) ind[o++] = s * nv + i; // primero el cuerpo de la barba, después los pelitos
    const g = new THREE.BufferGeometry(), pon = (n, a, s, norm) => g.setAttribute(n, new THREE.BufferAttribute(a, s, norm));
    pon('position', pos, 3); pon('aOff', off, 3); pon('normal', nor, 3); pon('uv', uv, 2); pon('aCapa', capa, 3); pon('skinIndex', sj, 4); pon('skinWeight', sw, 4, true); gs?.forEach((a, j) => pon('aG' + j, a, 3));
    g.setIndex(new THREE.BufferAttribute(ind, 1)); g.boundingSphere = new THREE.Sphere(new THREE.Vector3(0, 1.7, 0), .3); g.userData.cuerpo = T.length * 3;
    return g;
  };
  const de = (G, estilo) => { const k = G.uuid + estilo; let g = hechas.get(k); if (!g) hechas.set(k, g = arma(G, estilo)); return g; };

  const VS = `#include <common>
attribute vec3 aOff,aG0,aG1,aG2,aCapa;uniform vec3 uGes;uniform float uLargo;varying vec3 vB;varying vec3 vP;varying vec3 vBn;varying vec2 vU;varying vec3 vCapa;`;
  const VB = `#include <begin_vertex>
vCapa=aCapa;vU=uv;vBn=normal;vP=position;vB=position+aOff*uLargo;
transformed=vB+normal*aCapa.x*aCapa.y*.00105+(aG0*uGes.x+aG1*uGes.y+aG2*uGes.z)*.03;`;
  const FC = `#include <common>
varying vec3 vB;varying vec3 vP;varying vec3 vBn;varying vec2 vU;varying vec3 vCapa;uniform sampler2D tBar;uniform vec3 uBar,uPelo,uRim;uniform float uAmb,uFu;
float hs(vec3 p){return fract(sin(dot(floor(p),vec3(12.99,78.23,37.72)))*43758.5);}
float nz(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(hs(i),hs(i+vec3(1,0,0)),f.x),mix(hs(i+vec3(0,1,0)),hs(i+vec3(1,1,0)),f.x),f.y),mix(mix(hs(i+vec3(0,0,1)),hs(i+vec3(1,0,1)),f.x),mix(hs(i+vec3(0,1,1)),hs(i+vec3(1,1,1)),f.x),f.y),f.z);}
vec4 rizos(vec3 p){vec3 i=floor(p-.5);float d=9.;vec3 m=vec3(0.);for(int k=0;k<8;k++){vec3 g=i+vec3(float(k&1),float((k>>1)&1),float(k>>2));vec3 o=g+.15+.7*vec3(hs(g),hs(g+19.),hs(g+47.))-p;float e=dot(o,o);if(e<d){d=e;m=o;}}return vec4(m,sqrt(d));}
vec3 gRe3;float gHondo;`;
  const FM = `{
vec3 t0=texture2D(tBar,vU).rgb,t1=texture2D(tBar,vU,1.8).rgb; // la segunda es la misma máscara borrosa: el borde sale deshilachado y no recortado
float m=mix(dot(t0,uBar),dot(t1,uBar),.55),lej=smoothstep(.30,1.05,length(fwidth(vB))*300.);
if(uBar.b>.5&&vP.z>.10)m=max(m,mix(t0.r,t1.r,.55)*smoothstep(.047,.038,abs(vP.x))*smoothstep(1.650,1.660,vP.y)*smoothstep(1.723,1.714,vP.y));
m*=vCapa.z;
vec3 w=vB*vec3(300.,235.,300.)+vCapa.x*vec3(3.7,1.9,5.3);w+=1.6*vec3(nz(vB*110.),nz(vB*110.+9.),nz(vB*110.+23.));vec4 r=rizos(w);float gr=nz(vB*95.);
float h=nz(vec3(vB.x*1250.,vB.y*330.,vB.z*1250.)+vCapa.x*5.1),f=nz(vB*760.+vCapa.x*7.3); // h: hebras, alargadas hacia abajo
if(vCapa.x<.5){if(m+((nz(vB*520.)-.5)*.55+(h-.5)*.75)*(1.-lej)<.47)discard;}
else{float s=(vCapa.x-1.)/${(FLECOS - 1).toFixed(1)};if(lej>.75||m<.42+.12*s||vCapa.y<.12)discard;if(r.w+(f-.5)*.60+(h-.5)*.45>mix(.52,.27,s)-lej*.5)discard;}
vec3 n=normalize(vBn),a=normalize(cross(n,vec3(.31,.95,.11))),e=cross(n,a);vec2 q=vec2(dot(r.xyz,a),dot(r.xyz,e));
float es=.5+.5*sin(atan(q.y,q.x+1e-5)+r.w*13.),k=smoothstep(.90,.10,r.w);float lu=mix((.24+.90*k)*(.55+.75*es)*(.45+1.10*h),.72,lej);
vec3 c=(uPelo*1.40+vec3(.0058,.0044,.0036))*lu*(.55+.90*gr)*(1.+.30*vCapa.x/${FLECOS.toFixed(1)});
vec3 gd=vec3(nz(vB*330.+vec3(.35,0.,0.)),nz(vB*330.+vec3(0.,.35,0.)),nz(vB*330.+vec3(0.,0.,.35)))-nz(vB*330.);gRe3=(-gd*2.6-(a*q.x+e*q.y)*.70)*(1.-lej);
gHondo=mix(mix(.45,1.,k),.78,lej)*mix(.72,1.,smoothstep(1.625,1.690,vB.y));
diffuseColor.rgb=c;}`;
  const FN = `#include <normal_fragment_maps>
{vec3 dx=dFdx(vB),dy=dFdy(vB),vx=dFdx(-vViewPosition),vy=dFdy(-vViewPosition);float a=dot(dx,dx),b=dot(dx,dy),e=dot(dy,dy),de=a*e-b*b;if(de>1e-22){vec2 s=vec2(dot(gRe3,dx),dot(gRe3,dy));normal=normalize(normal+((e*s.x-b*s.y)*vx+(a*s.y-b*s.x)*vy)/de);}}`;
  const FA = `{reflectedLight.indirectDiffuse*=uAmb*gHondo;reflectedLight.indirectSpecular*=uAmb*.22*gHondo;reflectedLight.directDiffuse*=mix(1.,gHondo,.6);reflectedLight.directSpecular*=.45*gHondo;
float r=1.-saturate(dot(normal,geometryViewDir));vec3 wn=inverseTransformDirection(normal,viewMatrix);reflectedLight.directDiffuse+=uRim*r*r*r*smoothstep(-.35,.80,wn.y)*(.035+diffuseColor.rgb*1.2);if(uFu>.001)reflectedLight.directDiffuse+=vec3(1.9,.42,.045)*uFu*(r*r*r*(.35+.65*smoothstep(.8,-.45,wn.y))*.55+.006);}`;
  const material = (base, fuerte) => {
    const u = base.userData.u, m = new THREE.MeshStandardMaterial({ roughness: .66, metalness: 0 });
    const mio = { tBar: u.tBar, uBar: u.uBar, uPelo: u.uPelo, uRim: u.uRim, uAmb: u.uAmb, uFu: u.uFu, uGes: u.uGes, uLargo: { value: fuerte } };
    m.onBeforeCompile = s => {
      Object.assign(s.uniforms, mio); s.vertexShader = s.vertexShader.replace('#include <common>', VS).replace('#include <begin_vertex>', VB);
      s.fragmentShader = s.fragmentShader.replace('#include <common>', FC).replace('#include <map_fragment>', FM).replace('#include <normal_fragment_maps>', FN).replace('#include <aomap_fragment>', FA);
      Mo.gancho?.(s);
    };
    m.customProgramCacheKey = () => 'barba1' + (Mo.ganchoK || ''); return m;
  };

  const ojo = new THREE.Vector3();
  const pon = P => {
    const o = P.o, estilo = o.barba | 0, cab = P.piezas.cabeza; if (!cab || o.lejos || !CANAL[estilo] && CANAL[estilo] !== 0) return;
    const vario = o.cara === 5 ? 1 : 1 - .18 * ((o.cara || 0) * .618 % 1); // no todas igual de largas, y la misma cara siempre igual
    const mat = material(P.mat, estilo === 3 ? vario : 1), m = new THREE.SkinnedMesh(de(cab.geometry, estilo), mat); let puesta = cab.geometry;
    m.bind(cab.skeleton, cab.bindMatrix); m.castShadow = false; m.receiveShadow = true; m.frustumCulled = false; m.layers.enable(1); P.cu.add(m); P.barba = m;
    m.updateMatrixWorld = function (f) {
      const c = P.piezas.cabeza; this.visible = c.visible; // con un jugador 3D de cara propia, la cabeza del juego no sale
      if (c.geometry !== puesta) { puesta = c.geometry; this.geometry = de(puesta, estilo); }
      // los pelitos sueltos solo de cerca y si el teléfono va sobrado
      ojo.set(P.g.position.x, P.g.position.y + 1.72 * P.esc, P.g.position.z); const cerca = Mo.C ? ojo.distanceTo(Mo.C.position) * Math.tan(Mo.C.fov * Math.PI / 360) : 0;
      const g = this.geometry, todo = g.index.count, uno = g.userData.cuerpo; this.userData.dibuja = Mo.calidad > 0 && cerca < 1.3 ? todo : uno;
      THREE.SkinnedMesh.prototype.updateMatrixWorld.call(this, f);
    };
    m.onBeforeRender = function () { this.geometry.setDrawRange(0, this.userData.dibuja ?? Infinity); };
    const quitar = P.quitar; if (quitar) P.quitar = () => { quitar(); mat.dispose(); };
  };

  const crear = Jug.crear; Jug.crear = o => { const P = crear(o); try { if ((P.o.barba | 0) > 0) pon(P); } catch (e) { console.warn('barba', e); } return P; };
  return { pon, de, largo };
})();
