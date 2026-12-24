// Motor gráfico: carga de datos, peloteros con movimiento real, iluminación y acabado de imagen.
// Unidades en metros. El home está en (0,0,0) y el campo se abre hacia -z. La primera base queda en +x.
const V = (x, y, z) => new THREE.Vector3(x, y, z);
const rnd = (a = 1, b) => b === undefined ? Math.random() * a : a + Math.random() * (b - a);
const lerp = (a, b, t) => a + (b - a) * t;
const clamp = (v, a = 0, b = 1) => Math.max(a, Math.min(b, v));
const smooth = t => { t = clamp(t); return t * t * (3 - 2 * t); };
const RAD = Math.PI / 180;
const Mo = { tiempo: { value: 0 }, calidad: 2 };

/* ---------- Carga con progreso real ---------- */
const Carga = {
  hecho: 0, total: 1, aviso: () => {},
  async bytes(url) { // baja un archivo; los .gz se abren aquí mismo
    const r = await fetch(url); if (!r.ok) throw new Error(url + ' ' + r.status);
    const lec = r.body?.getReader?.(); let ab;
    if (lec) { const p = []; let n = 0; for (;;) { const { done, value } = await lec.read(); if (done) break; p.push(value); n += value.length; this.hecho += value.length; this.aviso(Math.min(1, this.hecho / this.total)); } const u = new Uint8Array(n); let o = 0; for (const c of p) { u.set(c, o); o += c.length; } ab = u.buffer; }
    else { ab = await r.arrayBuffer(); this.hecho += ab.byteLength; this.aviso(Math.min(1, this.hecho / this.total)); }
    return ab;
  },
  async bin(url) { const t = atob((await this.json(url)).datos), u = new Uint8Array(t.length); for (let i = 0; i < u.length; i++) u[i] = t.charCodeAt(i); return abre(u.buffer); },
  async json(url) { return JSON.parse(new TextDecoder().decode(await this.bytes(url))); },
  async tex(url, { srgb = false, rep = false, an = 4, voltea = true, mip = true } = {}) {
    const b = new Blob([await this.bytes(url)], { type: url.endsWith('.webp') ? 'image/webp' : url.endsWith('.png') ? 'image/png' : 'image/jpeg' });
    const u = URL.createObjectURL(b), im = new Image(); await new Promise((ok, no) => { im.onload = ok; im.onerror = () => no(new Error(url)); im.src = u; }); URL.revokeObjectURL(u);
    const t = new THREE.Texture(im); t.colorSpace = srgb ? THREE.SRGBColorSpace : THREE.NoColorSpace; if (rep) t.wrapS = t.wrapT = THREE.RepeatWrapping; t.anisotropy = an; t.flipY = voltea; if (!mip) { t.generateMipmaps = false; t.minFilter = THREE.LinearFilter; } t.needsUpdate = true; return t;
  },
};
// abre los datos comprimidos; si el navegador no trae descompresor, usa uno pequeño del CDN
const abre = async ab => { const b = new Uint8Array(ab); if (b[0] !== 0x1f || b[1] !== 0x8b) return ab; if (window.DecompressionStream) return new Response(new Blob([ab]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer(); const f = await import('https://cdn.jsdelivr.net/npm/fflate@0.8.2/esm/browser.js'); return f.gunzipSync(b).buffer; };
const lienzo = (w, h, f, srgb = true) => { const c = document.createElement('canvas'); c.width = w; c.height = h; f(c.getContext('2d'), w, h); const t = new THREE.CanvasTexture(c); t.colorSpace = srgb ? THREE.SRGBColorSpace : THREE.NoColorSpace; t.anisotropy = 4; return t; };

/* ---------- Render y acabado: HDR, resplandor, tono de película ---------- */
{
  let R, rt, br = [], tri, esc2, cam2, mFin, mBri, mBlu, w = 1, h = 1;
  const vs = 'varying vec2 u;void main(){u=uv;gl_Position=vec4(position.xy,0.,1.);}';
  Mo.iniciar = canvas => {
    R = Mo.R = new THREE.WebGLRenderer({ canvas, antialias: false, powerPreference: 'high-performance', stencil: false });
    R.shadowMap.enabled = true; R.shadowMap.type = THREE.PCFSoftShadowMap; R.shadowMap.autoUpdate = true;
    Mo.hdr = !!R.extensions.get('EXT_color_buffer_float') || !!R.extensions.get('EXT_color_buffer_half_float');
    Mo.S = new THREE.Scene(); Mo.C = new THREE.PerspectiveCamera(40, 1, .25, 1400);
    esc2 = new THREE.Scene(); cam2 = new THREE.OrthographicCamera(-1, 1, 1, -1, 0, 1); tri = new THREE.Mesh(new THREE.PlaneGeometry(2, 2)); tri.frustumCulled = false; esc2.add(tri);
    const sh = (f, u) => new THREE.ShaderMaterial({ vertexShader: vs, fragmentShader: 'varying vec2 u;' + f, uniforms: u, depthTest: false, depthWrite: false });
    mBri = sh('uniform sampler2D t;uniform vec2 p;uniform float k;vec3 s(vec2 o){vec3 c=min(texture2D(t,u+o*p).rgb,vec3(24.));float b=max(c.r,max(c.g,c.b));return c*(max(0.,b-k)/max(b,1e-4))/(1.+b*.12);}void main(){gl_FragColor=vec4((s(vec2(-1.,-1.))+s(vec2(1.,-1.))+s(vec2(-1.,1.))+s(vec2(1.,1.)))*.25,1.);}', { t: { value: null }, p: { value: new THREE.Vector2() }, k: { value: 1.05 } });
    mBlu = sh('uniform sampler2D t;uniform vec2 d;void main(){vec3 c=texture2D(t,u).rgb*.227;c+=(texture2D(t,u+d*1.385).rgb+texture2D(t,u-d*1.385).rgb)*.316;c+=(texture2D(t,u+d*3.231).rgb+texture2D(t,u-d*3.231).rgb)*.0703;gl_FragColor=vec4(c,1.);}', { t: { value: null }, d: { value: new THREE.Vector2() } });
    mFin = Mo.final = sh(`uniform sampler2D t,b0,b1,b2;uniform float ex,bl,vi,time,des,ca;uniform vec3 som,luz;uniform vec2 px;
      vec3 aces(vec3 x){return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);}
      float az(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
      void main(){vec2 q=u-.5;vec3 c;
        if(ca>0.){c=vec3(texture2D(t,u+q*ca).r,texture2D(t,u).g,texture2D(t,u-q*ca).b);}else c=texture2D(t,u).rgb;
        vec3 b=texture2D(b0,u).rgb*.42+texture2D(b1,u).rgb*.34+texture2D(b2,u).rgb*.30;
        c=c+b*bl; c*=ex*(1.-vi*smoothstep(.25,1.05,length(q*vec2(.92,1.12))*1.25));
        c=aces(c); float l=dot(c,vec3(.2126,.7152,.0722)); c=mix(c*som,c*luz,smoothstep(.0,.75,l)); c=mix(vec3(l),c,des); c=mix(c,c*c*(3.-2.*c),.22);
        c=pow(clamp(c,0.,1.),vec3(1./2.2)); c+=(az(u*vec2(913.,711.)+fract(time)*7.)-.5)*.018; gl_FragColor=vec4(c,1.);}`,
      { t: { value: null }, b0: { value: null }, b1: { value: null }, b2: { value: null }, ex: { value: 1 }, bl: { value: .5 }, vi: { value: .42 }, time: Mo.tiempo, des: { value: 1.08 }, ca: { value: 0 }, som: { value: new THREE.Vector3(.95, 1, 1.07) }, luz: { value: new THREE.Vector3(1.03, 1, .955) }, px: { value: new THREE.Vector2() } });
    Mo.pr = Math.min(devicePixelRatio || 1, 2); Mo.medir();
  };
  const crear = () => {
    rt?.dispose(); br.forEach(x => x.forEach(y => y.dispose())); const W = Math.max(2, Math.round(w * Mo.pr)), H = Math.max(2, Math.round(h * Mo.pr)), tipo = Mo.hdr ? THREE.HalfFloatType : THREE.UnsignedByteType;
    rt = new THREE.WebGLRenderTarget(W, H, { type: tipo, samples: Mo.calidad > 0 ? 4 : 0, depthBuffer: true }); rt.texture.generateMipmaps = false; br = [];
    let a = W >> 2, b = H >> 2; for (let i = 0; i < 3; i++) { a = Math.max(2, a); b = Math.max(2, b); br.push([0, 1].map(() => new THREE.WebGLRenderTarget(a, b, { type: tipo, depthBuffer: false }))); a >>= 1; b >>= 1; if (i) { a >>= 1; b >>= 1; } }
  };
  Mo.medir = () => { const e = R.domElement.parentElement; const nw = e.clientWidth || 1, nh = e.clientHeight || 1; w = nw; h = nh; R.setPixelRatio(Mo.pr); R.setSize(w, h, false); Mo.w = w; Mo.h = h; Mo.C.aspect = w / h; Mo.encuadre?.(); Mo.C.updateProjectionMatrix(); crear(); };
  const pasa = (m, d) => { tri.material = m; R.setRenderTarget(d); R.render(esc2, cam2); };
  Mo.pintar = () => {
    R.setRenderTarget(rt); R.clear(); R.render(Mo.S, Mo.C);
    mBri.uniforms.t.value = rt.texture; mBri.uniforms.p.value.set(1 / rt.width, 1 / rt.height); pasa(mBri, br[0][0]);
    for (let i = 0; i < 3; i++) { const [A, B] = br[i]; if (i) { mBlu.uniforms.t.value = br[i - 1][0].texture; mBlu.uniforms.d.value.set(.5 / A.width, 0); pasa(mBlu, A); } for (let k = 0; k < (i ? 2 : 1); k++) { mBlu.uniforms.t.value = A.texture; mBlu.uniforms.d.value.set((1 + k) / A.width, 0); pasa(mBlu, B); mBlu.uniforms.t.value = B.texture; mBlu.uniforms.d.value.set(0, (1 + k) / A.height); pasa(mBlu, A); } }
    const u = mFin.uniforms; u.t.value = rt.texture; u.b0.value = br[0][0].texture; u.b1.value = br[1][0].texture; u.b2.value = br[2][0].texture; pasa(mFin, null);
  };
  Mo.directo = false; const pintarHDR = Mo.pintar;
  Mo.pintar = () => { if (!Mo.directo) return pintarHDR(); R.setRenderTarget(null); R.toneMapping = THREE.ACESFilmicToneMapping; R.toneMappingExposure = 1.15; R.render(Mo.S, Mo.C); };
  const claridad = () => { const G = R.getContext(), W = G.drawingBufferWidth, H = G.drawingBufferHeight, p = new Uint8Array(4); let m = 0, n = 0; for (let i = 1; i < 6; i++) for (let j = 1; j < 6; j++) { G.readPixels(W * i / 6 | 0, H * j / 6 | 0, 1, 1, G.RGBA, G.UNSIGNED_BYTE, p); m = Math.max(m, p[0], p[1], p[2]); n++; } return m; };
  Mo.probar = () => { // devuelve el modo que sí se ve en este equipo
    const modos = [() => {}, () => { Mo.calidad = 0; Mo.medir(); }, () => { Mo.hdr = false; Mo.medir(); }, () => { Mo.directo = true; }]; let i = 0; for (; i < modos.length; i++) { try { modos[i](); Mo.pintar(); if (claridad() > 14) break; } catch (e) { console.warn('modo', i, e); } } return Mo.modo = i; };
  // Ajusta la resolución según responda el teléfono. Si bajar no ayuda (por ejemplo, en ahorro de batería), la devuelve.
  let suma = 0, n = 0, prueba = null, fijo = false;
  const baja = () => { if (Mo.pr > 1.5) Mo.pr = 1.5; else if (Mo.pr > 1.2) Mo.pr = 1.2; else if (Mo.calidad > 1) { Mo.calidad = 1; Mo.bajar?.(); } else if (Mo.pr > .95) Mo.pr = .95; else return false; return true; };
  Mo.rendimiento = dt => {
    if (fijo || dt > .2) return; suma += dt; if (++n < 50) return; const m = suma / n; suma = n = 0;
    if (prueba && m > prueba.m * .88) { if (++prueba.k > 2 || !baja()) { Mo.pr = prueba.pr; Mo.calidad = prueba.cal; prueba = null; fijo = true; } Mo.medir(); return; }
    prueba = null; if (m > .0262) { prueba = { m, pr: Mo.pr, cal: Mo.calidad, k: 1 }; if (baja()) Mo.medir(); else { prueba = null; fijo = true; } }
  };
}

/* ---------- Peloteros ---------- */
const Pel = { listo: false };
{
  let D, buf, A, abuf, geos = {}, T = {}, nb, BI;
  const q0 = new THREE.Quaternion(), q1 = new THREE.Quaternion(), va = V(), vb = V(), vc = V(), YY = V(0, 1, 0);
  Pel.cargar = async () => {
    const d = 'datos/'; [D, buf, A, abuf, T.n, T.m, T.po, T.pc, T.pm, T.ojo] = await Promise.all([Carga.json(d + 'peloteros.json'), Carga.bin(d + 'peloteros.geo.json'), Carga.json(d + 'clips.json'), Carga.bin(d + 'clips.geo.json'), Carga.tex(d + 'uni_n.webp'), Carga.tex(d + 'uni_m.webp'), Carga.tex(d + 'piel_o.webp', { srgb: 1 }), Carga.tex(d + 'piel_c.webp', { srgb: 1 }), Carga.tex(d + 'piel_m.webp'), Carga.tex(d + 'ojo.webp', { srgb: 1 })]);
    nb = D._.h.length; BI = Object.fromEntries(D._.h.map((h, i) => [h, i])); Pel.BI = BI; Pel.J = D._.j; Pel.clips = A; Pel.listo = true;
  };
  const geo = (n, cara = 0) => {
    const k = n + cara; if (geos[k]) return geos[k]; const m = D[n], g = new THREE.BufferGeometry(), c = m.nv; let p = new Int16Array(buf, m.p, c * 4);
    if (cara && m.c) { p = p.slice(); const [q, o1, o2] = m.c[cara - 1], ix = new Uint16Array(buf, o1, q), dv = new Int16Array(buf, o2, q * 3), f = .02 / m.e; for (let i = 0; i < q; i++) for (let j = 0; j < 3; j++) p[ix[i] * 4 + j] += dv[i * 3 + j] * f; }
    const fp = new Float32Array(c * 3); for (let i = 0; i < c; i++) for (let j = 0; j < 3; j++) fp[i * 3 + j] = p[i * 4 + j] / 32767 * m.e;
    g.setAttribute('position', new THREE.BufferAttribute(fp, 3)); g.setAttribute('normal', new THREE.BufferAttribute(new Int8Array(buf, m.n, c * 4), 4, true)); const nu = new Uint16Array(buf, m.uv, c * 2), fu = new Float32Array(c * 2); for (let i = 0; i < c * 2; i++) fu[i] = nu[i] / 32768; g.setAttribute('uv', new THREE.BufferAttribute(fu, 2));
    const n3 = new Int8Array(c * 3), n4 = new Int8Array(buf, m.n, c * 4); for (let i = 0; i < c; i++) for (let j = 0; j < 3; j++) n3[i * 3 + j] = n4[i * 4 + j]; g.setAttribute('normal', new THREE.BufferAttribute(n3, 3, true));
    g.setAttribute('skinIndex', new THREE.BufferAttribute(new Uint8Array(buf, m.j, c * 4), 4)); g.setAttribute('skinWeight', new THREE.BufferAttribute(new Uint8Array(buf, m.w, c * 4), 4, true)); g.setAttribute('aZ', new THREE.BufferAttribute(new Uint8Array(buf, m.z, c * 2), 2)); g.setIndex(new THREE.BufferAttribute(new Uint16Array(buf, m.i, m.nt * 3), 1)); g.computeBoundingSphere(); g.boundingSphere.radius = 1.6; g.boundingSphere.center.set(0, 1, 0); return geos[k] = g;
  };
  // Un solo material pinta todo el cuerpo: cada vértice dice de qué está hecho (piel, tela, cuero, metal...)
  const comunes = {}; const C3 = c => new THREE.Color(c);
  Pel.material = o => {
    const u = { tM: { value: T.m }, tPO: { value: T.po }, tPC: { value: T.pc }, tPM: { value: T.pm }, tOjo: { value: T.ojo }, tTx: { value: o.texto }, uPiel: { value: o.piel }, uTin: { value: C3(o.tinte || '#fff') }, uPelo: { value: C3(o.pelo || '#0d0b0a') }, uBar: { value: o.barba }, uCam: { value: C3(o.camisa) }, uPan: { value: C3(o.pantalon) }, uRib: { value: C3(o.ribete) }, uRiP: { value: o.franja ?? 1 }, uGor: { value: C3(o.gorra) }, uVis: { value: C3(o.visera) }, uCas: { value: C3(o.casco || o.gorra) }, uZap: { value: C3(o.zapato || '#15161a') }, uSue: { value: C3(o.suela || '#e9e9ea') }, uCor: { value: C3(o.correa || '#121214') }, uCue: { value: C3(o.cuero || '#8a4a1c') }, uGua: { value: C3(o.guantilla || '#e8e8ea') }, uGuK: { value: o.guantillas ? 1 : 0 }, uMan: { value: C3(o.manga || '#111') }, uMaK: { value: o.mangas || 0 }, uGor2: { value: o.gordo || 0 }, uPol: { value: o.polvo || 0 }, uW: { value: V(...D._.mL[0]) }, uWd: { value: V(...D._.mL[2]) }, uHom: { value: new THREE.Vector2() }, uMad: { value: C3(o.madera || '#b07a3f') }, uMe: { value: C3(o.metal || '#d9a53a') } };
    const m = new THREE.MeshStandardMaterial({ normalMap: T.n, roughness: 1, metalness: 1 }); m.userData.u = u; m.normalScale.set(1.15, 1.15);
    m.onBeforeCompile = s => {
      Object.assign(s.uniforms, u);
      s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nattribute vec2 aZ;varying vec3 vB;varying vec3 vBn;varying vec2 vZ;varying vec2 vU;uniform float uGor2;uniform vec2 uHom;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvB=position;vBn=normal;vZ=vec2(aZ.x,aZ.y/255.);vU=uv;if(uGor2!=0.&&position.y>.12&&position.y<1.62){float g=smoothstep(.12,.5,position.y)*(1.-smoothstep(1.45,1.62,position.y))*(1.-smoothstep(.22,.36,abs(position.x))*.6);transformed+=normal*uGor2*g*(1.+.9*smoothstep(.0,.12,position.z)*exp(-pow((position.y-1.17)/.13,2.)));}{vec3 q=vec3(abs(position.x)-.238,position.y-1.572,position.z-.005);float h=exp(-dot(q*vec3(1.,1.,.8),q)/.0085)*(position.x>0.?uHom.x:uHom.y);transformed-=vec3(sign(position.x)*.022,.026,0.)*h;}');
      s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>
        varying vec3 vB;varying vec3 vBn;varying vec2 vZ;varying vec2 vU;uniform sampler2D tM,tPO,tPC,tPM,tOjo,tTx;uniform float uPiel,uBar,uRiP,uGuK,uMaK,uPol;uniform vec3 uTin,uPelo,uCam,uPan,uRib,uGor,uVis,uCas,uZap,uSue,uCor,uCue,uGua,uMan,uW,uWd,uMad,uMe;
        float hs(vec3 p){return fract(sin(dot(floor(p),vec3(12.99,78.23,37.72)))*43758.5);}
        float nz(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(hs(i),hs(i+vec3(1,0,0)),f.x),mix(hs(i+vec3(0,1,0)),hs(i+vec3(1,1,0)),f.x),f.y),mix(mix(hs(i+vec3(0,0,1)),hs(i+vec3(1,0,1)),f.x),mix(hs(i+vec3(0,1,1)),hs(i+vec3(1,1,1)),f.x),f.y),f.z);}
        float gRug,gMet,gTela,gPiel;`)
        .replace('#include <map_fragment>', `{
          int z=int(vZ.x+.5);vec3 c=vec3(.8);gRug=.8;gMet=0.;gTela=0.;gPiel=0.;
          if(z==0){c=mix(texture2D(tPO,vU).rgb,texture2D(tPC,vU).rgb,uPiel)*uTin;vec3 k=texture2D(tPM,vU).rgb;c=mix(c,uPelo,k.g*.93);c=mix(c,uPelo,k.r*uBar);c=mix(c,uPelo*.7,k.b*.9);gRug=mix(.47,.8,max(k.g,k.r*uBar));gPiel=1.;
            vec3 q=vec3(abs(vB.x),vB.yz);float s=dot(q-uW,uWd);
            if(uGuK>.5&&s>-.035){float t=smoothstep(-.035,-.030,s);vec3 g=mix(uGua,uRib,step(.055,s)*step(s,.075)*.85);g=mix(g,uRib,step(s,-.016)*.9);c=mix(c,g*(.86+.14*nz(vB*420.)),t);gRug=.72;gPiel=0.;}
            if(uMaK>.5&&s<-.075&&q.x>.24&&(uMaK>1.5||vB.x>0.)){c=uMan*(.9+.1*nz(vB*600.));gRug=.7;gPiel=0.;}
          }else if(z==1||z==2){vec3 k=texture2D(tM,vU).rgb;c=z==1?uCam:uPan;float r=k.r*(z==1?1.:uRiP);c=mix(c,uRib,r);c*=1.-k.g*.4;gTela=1.;gRug=.88;
            if(z==1){vec2 d;vec4 x=vec4(0.);if(vBn.z<-.05){d=vec2(.5-vB.x/.42,(vB.y-1.185)/.40);if(d.x>0.&&d.x<1.&&d.y>0.&&d.y<1.)x=texture2D(tTx,vec2(d.x,d.y*.5));}else if(vBn.z>.05){d=vec2(.5+vB.x/.42,(vB.y-1.185)/.40);if(d.x>0.&&d.x<1.&&d.y>0.&&d.y<1.&&(d.x>.27||d.y>.21))x=texture2D(tTx,vec2(d.x,.5+d.y*.5));}c=mix(c,x.rgb,x.a*(1.-k.b));c=mix(c,vec3(.93),k.b);}
            c*=.93+.07*nz(vB*vec3(900.,900.,900.));
            if(uPol>0.){float p=z==2?smoothstep(.35,.62,nz(vB*vec3(14.,9.,14.))*.6+nz(vB*31.)*.4)*(exp(-pow((vB.y-.60)/.16,2.))+.5*exp(-pow((vB.y-.93)/.10,2.))*step(vBn.z,0.)):.0;c=mix(c,vec3(.33,.16,.08),clamp(p*uPol,0.,.85));}
          }else if(z==3){c=uCor;gRug=.38;}
          else if(z==4){c=uZap;gRug=.42;float l=step(vB.y,.052);c=mix(c,uSue*.9,l*.0);}
          else if(z==5){c=uSue;gRug=.6;}
          else if(z==6){c=uGor;gRug=.9;gTela=1.;float a=fract(vU.x*6.+.5);float l=smoothstep(.05,.02,abs(a-.5))*step(vU.y,.96);c*=1.-l*.3;c*=.94+.06*nz(vB*900.);if(vU.y>.985)c*=.9;
            vec2 d=vec2(.5+vB.x/.070,(vB.y-1.876)/.058);if(vBn.z>.2&&vB.z>.1&&d.x>0.&&d.x<1.&&d.y>0.&&d.y<1.){vec4 x=texture2D(tTx,vec2(d.x*.25,.5+d.y*.25*.8));c=mix(c,x.rgb,x.a);}}
          else if(z==7){c=vU.y<.5?uVis*mix(.72,1.,smoothstep(0.,.16,vU.y)):uVis*.42;gRug=.9;gTela=1.;float r=vU.y<.5?vU.y*2.:(vU.y-.5)*2.;float l=smoothstep(.18,.05,abs(fract(r*7.)-.5));c*=1.-l*.13;}
          else if(z==8){c=texture2D(tOjo,vU).rgb*vec3(.82,.72,.70);gRug=.08;}
          else if(z==9){c=uCas;gRug=.2;vec2 d=vec2(.5+vB.x/.074,(vB.y-1.885)/.062);if(vBn.z>.2&&vB.z>.1&&d.x>0.&&d.x<1.&&d.y>0.&&d.y<1.){vec4 x=texture2D(tTx,vec2(d.x*.25,.5+d.y*.25*.8));c=mix(c,x.rgb,x.a);}}
          else if(z==10){c=uCue*(.72+.4*nz(vB*60.))*(.85+.2*nz(vB*260.));gRug=.55;}
          else if(z==11){float g=nz(vec3(vB.x*90.,vB.y*7.,vB.z*90.));c=uMad*(.72+.42*g);if(vB.y<.30&&vB.y>.03)c=mix(vec3(.035),vec3(.10),nz(vB*300.));gRug=.33;}
          else if(z==12){c=uRib*.9;gRug=.9;}
          else if(z==13||z==16){c=z==13?uMe:vec3(.72);gRug=.24;gMet=1.;}
          else if(z==14){c=vec3(.012,.014,.02);gRug=.06;gMet=.35;}
          else if(z==15){c=uPelo*(.7+.8*step(.5,fract(vU.x*22.+vU.y*1.5)));gRug=.7;}
          diffuseColor.rgb=c;}`)
        .replace('#include <roughnessmap_fragment>', 'float roughnessFactor=gRug;').replace('#include <metalnessmap_fragment>', 'float metalnessFactor=gMet;')
        .replace('#include <normal_fragment_maps>', `{vec3 mp=vec3(0.,0.,1.);if(vZ.x>.5&&vZ.x<2.5){mp=texture2D(normalMap,vU).xyz*2.-1.;mp.xy*=normalScale;normal=normalize(tbn*mp);}}`)
        .replace('#include <aomap_fragment>', `float ao=mix(1.,vZ.y,gTela>.5?.62:.9);reflectedLight.indirectDiffuse*=ao;reflectedLight.indirectSpecular*=ao*ao;reflectedLight.directDiffuse*=mix(1.,ao,.35);
          if(vZ.x>1.5&&vZ.x<2.5){float l=dot(reflectedLight.indirectDiffuse,vec3(.333))*2.7,d=dot(reflectedLight.directDiffuse,vec3(.333)),e=smoothstep(.16,.06,abs(vB.x))*smoothstep(.74,.86,vB.y)*smoothstep(1.03,.98,vB.y);reflectedLight.indirectDiffuse=mix(reflectedLight.indirectDiffuse,vec3(l),e*smoothstep(l,0.,d));} // entre las piernas la tela blanca rebota la luz
          {vec3 nn=normal;float f=pow(1.-saturate(dot(nn,geometryViewDir)),3.);if(gTela>.5)reflectedLight.indirectDiffuse+=diffuseColor.rgb*f*.10;if(gPiel>.5){reflectedLight.directDiffuse+=reflectedLight.indirectDiffuse*vec3(.16,.04,.01);reflectedLight.indirectDiffuse+=diffuseColor.rgb*vec3(1.,.42,.24)*f*.10;}}`);
    };
    m.customProgramCacheKey = () => 'pel1'; return m;
  };
  // Letras del uniforme: nombre del equipo al pecho, apellido y número en la espalda, iniciales en la gorra
  Pel.texto = o => lienzo(o.chico ? 256 : 512, o.chico ? 512 : 1024, (x, w, h) => { if (o.chico) { x.scale(.5, .5); w *= 2; h *= 2; }
    const F = '"Saira Condensed","Barlow Condensed","Arial Narrow",sans-serif'; x.clearRect(0, 0, w, h); x.textAlign = 'center'; x.textBaseline = 'alphabetic'; x.lineJoin = 'round';
    const pinta = (t, px, X, Y, max, b = 10, esp = 0) => { x.font = `italic 900 ${px}px ${F}`; if ('letterSpacing' in x) x.letterSpacing = esp + 'px'; x.lineWidth = b; x.strokeStyle = o.borde; x.strokeText(t, X, Y, max); x.fillStyle = o.letra; x.fillText(t, X, Y, max); };
    // frente (mitad de arriba): y crece hacia arriba en el cuerpo, 512 px = 40 cm
    const p = o.pecho || '', L = p.length, px = L > 8 ? 92 : L > 6 ? 104 : 124; x.save(); x.translate(256, 205); x.rotate(-.075); pinta(p, px, 0, 0, 400, 11, 1); x.restore(); if (o.num !== '') { x.font = ''; pinta(String(o.num), 118, 366, 338, 130, 10); }
    // espalda (mitad de abajo)
    const e = (o.apellido || '').toUpperCase(); x.save(); x.translate(0, 512); x.font = `800 60px ${F}`; if ('letterSpacing' in x) x.letterSpacing = '3px'; x.fillStyle = o.letra; x.fillText(e, 256, 122, 330); const f2 = `900 286px ${F}`; x.font = f2; if ('letterSpacing' in x) x.letterSpacing = '0px'; x.lineWidth = 20; x.strokeStyle = o.borde; x.strokeText(o.num, 256, 372, 330); x.fillStyle = o.letra; x.fillText(o.num, 256, 372, 330); x.restore();
    // gorra: cuadro de 128x102 en la esquina de abajo de la mitad del frente
    x.clearRect(0, 410, 130, 102); x.font = `900 ${o.ini.length > 2 ? 62 : 84}px ${F}`; x.lineWidth = 9; x.strokeStyle = o.gBorde; x.fillStyle = o.gLetra; const inic = () => { x.strokeText(o.ini, 64, 490, 120); x.fillText(o.ini, 64, 490, 120); };
    if (o.zurdo) { const c = document.createElement('canvas'), W = x.canvas.width, H = x.canvas.height; c.width = W; c.height = H; c.getContext('2d').drawImage(x.canvas, 0, 0); x.save(); x.setTransform(1, 0, 0, 1, 0, 0); x.clearRect(0, 0, W, H); x.translate(W, 0); x.scale(-1, 1); x.drawImage(c, 0, 0); x.restore(); x.clearRect(0, 410, 130, 102); x.save(); x.translate(128, 0); x.scale(-1, 1); inic(); x.restore(); } else inic();
  });
  const clip = n => { const c = A.c[n]; if (c.q) return c; const N = c[0]; return A.c[n] = { q: new Int16Array(abuf, c[2], N * A.b.length * 4), p: new Int16Array(abuf, c[3], N * 3), b: c.length > 4 ? new Int16Array(abuf, c[4], N * 6) : null, n: N, f: c[1], d: N / c[1] }; };
  Pel.dur = n => clip(n).d; Pel.ev = n => A.ev[n]; Pel.vel = n => A.vel[n];
  const nueva = () => ({ q: new Float32Array(27 * 4).fill(0).map((_, i) => i % 4 === 3 ? 1 : 0), p: new Float32Array(3), b: new Float32Array(6), hb: 0 });
  function muestra(n, t, ciclo, o) { // lee la pose del movimiento n en el segundo t
    const c = clip(n), K = A.b.length; let f = t * c.f; if (ciclo) { f %= c.n; if (f < 0) f += c.n; } else f = clamp(f, 0, c.n - 1.0001); const i = Math.floor(f), j = ciclo ? (i + 1) % c.n : Math.min(i + 1, c.n - 1), u = f - i;
    for (let k = 0; k < K; k++) { const a = (i * K + k) * 4, b = (j * K + k) * 4, d = A.b[k] * 4; let s = 0; for (let m = 0; m < 4; m++) s += c.q[a + m] * c.q[b + m]; s = s < 0 ? -1 : 1; let l = 0; for (let m = 0; m < 4; m++) { const v = c.q[a + m] * (1 - u) + c.q[b + m] * u * s; o.q[d + m] = v; l += v * v; } l = 1 / Math.sqrt(l); for (let m = 0; m < 4; m++) o.q[d + m] *= l; }
    for (let m = 0; m < 3; m++) o.p[m] = (c.p[i * 3 + m] * (1 - u) + c.p[j * 3 + m] * u) / 4000; o.hb = c.b ? 1 : 0; if (c.b) for (let m = 0; m < 6; m++) o.b[m] = (c.b[i * 6 + m] * (1 - u) + c.b[j * 6 + m] * u) / (m < 3 ? 8000 : 32000); return o;
  }
  function funde(a, b, w, o) { for (let k = 0; k < 27; k++) { const d = k * 4; let s = 0; for (let m = 0; m < 4; m++) s += a.q[d + m] * b.q[d + m]; s = s < 0 ? -1 : 1; let l = 0; for (let m = 0; m < 4; m++) { const v = a.q[d + m] * (1 - w) + b.q[d + m] * w * s; o.q[d + m] = v; l += v * v; } l = 1 / Math.sqrt(l || 1); for (let m = 0; m < 4; m++) o.q[d + m] *= l; } for (let m = 0; m < 3; m++) o.p[m] = lerp(a.p[m], b.p[m], w); if (b.hb) { for (let m = 0; m < 6; m++) o.b[m] = a.hb ? lerp(a.b[m], b.b[m], w) : b.b[m]; o.hb = 1; } else o.hb = a.hb && w < .5 ? (o.b.set(a.b), 1) : 0; return o; }
  const tA = nueva(), tB = nueva(), tC = nueva(), tD = nueva();
  Pel.crear = o => {
    const g = new THREE.Group(), hu = [], mat = Pel.material(o); g.userData.o = o;
    for (let i = 0; i < nb; i++) { const b = new THREE.Bone(), p = D._.p[i], j = D._.j[i]; b.position.set(...(p < 0 ? j : j.map((x, k) => x - D._.j[p][k]))); hu.push(b); } D._.p.forEach((p, i) => p >= 0 && hu[p].add(hu[i]));
    const inv = D._.j.map(j => new THREE.Matrix4().makeTranslation(-j[0], -j[1], -j[2])), sk = new THREE.Skeleton(hu, inv), I4 = new THREE.Matrix4(); g.add(hu[0]);
    const piezas = {}, pieza = n => { if (piezas[n]) return piezas[n]; const m = new THREE.SkinnedMesh(geo(n, D[n].c ? o.cara || 0 : 0), mat); m.bind(sk, I4); m.castShadow = true; m.receiveShadow = o.tipo === 'heroe'; m.frustumCulled = o.tipo !== 'heroe'; g.add(m); return piezas[n] = m; };
    const P = { g, hu, mat, o, piezas, sk, pose: nueva(), ant: nueva(), act: null, t: 0, mezcla: 0, tm: 0, puno: [.35, .35], lleva: true };
    pieza(o.tipo || 'npc'); if (o.tipo === 'heroe') { pieza('gorra'); pieza('casco').visible = false; if (o.lentes) pieza('lentes'); if (o.cadena) pieza('cadena'); if (o.trenzas) pieza('trenzas'); }
    P.casco = v => { if (piezas.gorra) piezas.gorra.visible = !v; if (piezas.casco) piezas.casco.visible = v; };
    P.lanzaBate = S => { if (!P.bate) return null; P.bb.updateWorldMatrix(true, false); const m = new THREE.Mesh(geo('bate'), mat), q = new THREE.Quaternion(), e = V(); P.bb.matrixWorld.decompose(m.position, q, e); m.quaternion.copy(q); m.castShadow = true; S.add(m); P.lleva = false; P.bate.visible = false; return m; };
    if (o.bate) { P.bate = new THREE.SkinnedMesh(geo('bate'), mat); const bb = new THREE.Bone(); P.bb = bb; g.add(bb); const sb = new THREE.Skeleton(Array(nb).fill(bb), Array.from({ length: nb }, () => new THREE.Matrix4())); P.bate.bind(sb, I4); P.bate.castShadow = true; P.bate.frustumCulled = false; g.add(P.bate); }
    // reproduce un movimiento; al cambiar, funde desde la pose actual
    P.anim = (n, { t = 0, ciclo = false, vel = 1, mezcla = .22, igual = false } = {}) => { if (P.act === n && !igual) { P.vel = vel; return P; } if (P.act) { funde(P.pose, P.pose, 0, P.ant); P.mezcla = mezcla; P.tm = 0; } P.act = n; P.t = t; P.ciclo = ciclo; P.vel = vel; P.sw = null; return P; };
    P.swing = (x, y, t = 0, vel = 1, mezcla = .05) => { P.anim('sw', { t, vel, mezcla, igual: true }); P.sw = [clamp(x) * 2, clamp(y) * 2]; return P; };
    P.tick = dt => {
      P.t += dt * P.vel; let s;
      if (P.sw) { const [x, y] = P.sw, a = Math.min(1, Math.floor(y)), b = Math.min(1, Math.floor(x)), u = x - b, v = y - a; muestra(`sw${a}${b}`, P.t, false, tA); muestra(`sw${a}${b + 1}`, P.t, false, tB); funde(tA, tB, u, tC); muestra(`sw${a + 1}${b}`, P.t, false, tA); muestra(`sw${a + 1}${b + 1}`, P.t, false, tB); funde(tA, tB, u, tD); s = funde(tC, tD, v, tA); } else s = muestra(P.act, P.t, P.ciclo, tA);
      if (P.mezcla > 0) { P.tm += dt; const w = smooth(P.tm / P.mezcla); if (w >= 1) P.mezcla = 0; else s = funde(P.ant, s, w, tB); }
      funde(s, s, 0, P.pose); P.aplica();
    };
    P.aplica = () => {
      const s = P.pose; for (const k of A.b) hu[k].quaternion.set(s.q[k * 4], s.q[k * 4 + 1], s.q[k * 4 + 2], s.q[k * 4 + 3]); const j = D._.j[0]; hu[0].position.set(j[0] + s.p[0], j[1] + s.p[1], j[2] + s.p[2]);
      for (const [S, k, sg, mk] of [['L', 0, 1, D._.mL], ['R', 1, -1, D._.mR]]) { const c = P.puno[k]; va.set(...mk[1]); hu[BI['dedos' + S]].quaternion.setFromAxisAngle(va, sg * c * 1.45); hu[BI['dedos2' + S]].quaternion.setFromAxisAngle(va, sg * c * 1.75); vb.set(...mk[2]); hu[BI['pulgar' + S]].quaternion.setFromAxisAngle(vb, -sg * c * .75); }
      for (const [S, k] of [['L', 'x'], ['R', 'y']]) { const a = BI['brazo' + S], j = D._.j, e = BI['ant' + S]; vb.set(j[e][0] - j[a][0], j[e][1] - j[a][1], j[e][2] - j[a][2]).normalize().applyQuaternion(hu[a].quaternion).applyQuaternion(hu[BI['clav' + S]].quaternion); mat.userData.u.uHom.value[k] = smooth((-vb.y - .70) / .28); }
      if (P.mira) { hu[0].updateMatrixWorld(true); const cu = hu[BI.cuello], ca = hu[BI.cabeza]; ca.getWorldPosition(va); vb.copy(P.mira).sub(va); g.getWorldQuaternion(q0).invert(); vb.applyQuaternion(q0); vc.setFromMatrixColumn(hu[BI.col2].matrixWorld, 2).normalize().applyQuaternion(q0); if (g.scale.x < 0) { vb.x = -vb.x; vc.x = -vc.x; } let y = Math.atan2(vb.x, vb.z) - Math.atan2(vc.x, vc.z); y = Math.atan2(Math.sin(y), Math.cos(y)); const pt = clamp(-Math.atan2(vb.y, Math.hypot(vb.x, vb.z)), -.9, .6); y = clamp(y, -1.25, 1.25); P.my = lerp(P.my || 0, y, .14); P.mp = lerp(P.mp || 0, pt, .14); q1.setFromEuler(new THREE.Euler(P.mp * .45, P.my * .45, 0, 'YXZ')); cu.quaternion.slerp(q1, .85); ca.quaternion.slerp(q1, .85); }
      if (P.bate) { P.bate.visible = !!s.hb && P.lleva; if (s.hb) { vb.set(s.b[3], s.b[4], s.b[5]).normalize(); P.bb.position.set(s.b[0], s.b[1], s.b[2]); P.bb.quaternion.setFromUnitVectors(YY, vb); } }
    };
    P.hueso = (n, out = V()) => { hu[BI[n]].updateWorldMatrix(true, false); return hu[BI[n]].getWorldPosition(out); };
    P.mano = (S, out = V()) => { const h = hu[BI['mano' + S]], mk = D._['m' + S]; h.updateWorldMatrix(true, false); out.set(mk[0][0] + mk[2][0] * .085 + mk[3][0] * .03 - D._.j[BI['mano' + S]][0], mk[0][1] + mk[2][1] * .085 + mk[3][1] * .03 - D._.j[BI['mano' + S]][1], mk[0][2] + mk[2][2] * .085 + mk[3][2] * .03 - D._.j[BI['mano' + S]][2]); return out.applyMatrix4(h.matrixWorld); };
    P.quitar = () => { g.parent?.remove(g); mat.dispose(); o.texto?.dispose?.(); sk.dispose?.(); };
    P.anim(o.inicio || 'parado', { ciclo: true, t: rnd(3) }); return P;
  };
}
