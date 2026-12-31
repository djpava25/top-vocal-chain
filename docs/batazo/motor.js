// Motor gráfico: carga de datos, peloteros con movimiento real, iluminación y acabado de imagen.
// Unidades en metros. El home está en (0,0,0) y el campo se abre hacia -z. La primera base queda en +x.
const V = (x, y, z) => new THREE.Vector3(x, y, z);
const rnd = (a = 1, b) => b === undefined ? Math.random() * a : a + Math.random() * (b - a);
const lerp = (a, b, t) => a + (b - a) * t;
const clamp = (v, a = 0, b = 1) => Math.max(a, Math.min(b, v));
const smooth = t => { t = clamp(t); return t * t * (3 - 2 * t); };
const RAD = Math.PI / 180;
const Mo = { tiempo: { value: 0 }, calidad: 2, nivel: 0 };

/* ---------- Carga con progreso real ---------- */
const conVer = u => u + (window.SITIO?.v ? '?v=' + (SITIO.h?.[u] || SITIO.v) : ''); // en la página, cada versión pide sus propios archivos y no mezcla con los guardados
const Carga = {
  hecho: 0, total: 1, aviso: () => {},
  async bytes(url) { // baja un archivo; los .gz se abren aquí mismo
    const r = await fetch(conVer(url)); if (!r.ok) throw new Error(url + ' ' + r.status);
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
  let R, rt, br = [], tri, esc2, cam2, mFin, mBri, mBlu, mLej, mGot, seco = null, lj = [], w = 1, h = 1;
  const vs = 'varying vec2 u;void main(){u=uv;gl_Position=vec4(position.xy,0.,1.);}';
  Mo.iniciar = canvas => {
    R = Mo.R = new THREE.WebGLRenderer({ canvas, antialias: false, powerPreference: 'high-performance', stencil: false });
    R.shadowMap.enabled = true; R.shadowMap.type = movil() && Mo.quiero() !== 'nitida' ? THREE.PCFShadowMap : THREE.PCFSoftShadowMap; R.shadowMap.autoUpdate = true; // en el teléfono el borde suave de la sombra cuesta mucho y casi no se ve
    Mo.hdr = !!R.extensions.get('EXT_color_buffer_float') || !!R.extensions.get('EXT_color_buffer_half_float');
    Mo.S = new THREE.Scene(); Mo.C = new THREE.PerspectiveCamera(40, 1, .25, 1400);
    esc2 = new THREE.Scene(); cam2 = new THREE.OrthographicCamera(-1, 1, 1, -1, 0, 1); tri = new THREE.Mesh(new THREE.PlaneGeometry(2, 2)); tri.frustumCulled = false; esc2.add(tri);
    const sh = (f, u) => new THREE.ShaderMaterial({ vertexShader: vs, fragmentShader: 'varying vec2 u;' + f, uniforms: u, depthTest: false, depthWrite: false });
    mBri = sh('uniform sampler2D t;uniform vec2 p;uniform float k;vec3 s(vec2 o){vec3 c=min(texture2D(t,u+o*p).rgb,vec3(24.));float b=max(c.r,max(c.g,c.b));return c*(max(0.,b-k)/max(b,1e-4))/(1.+b*.12);}void main(){gl_FragColor=vec4((s(vec2(-1.,-1.))+s(vec2(1.,-1.))+s(vec2(-1.,1.))+s(vec2(1.,1.)))*.25,1.);}', { t: { value: null }, p: { value: new THREE.Vector2() }, k: { value: 1.05 } });
    mBlu = sh('uniform sampler2D t;uniform vec2 d;void main(){vec4 c=texture2D(t,u)*.227;c+=(texture2D(t,u+d*1.385)+texture2D(t,u-d*1.385))*.316;c+=(texture2D(t,u+d*3.231)+texture2D(t,u-d*3.231))*.0703;gl_FragColor=c;}', { t: { value: null }, d: { value: new THREE.Vector2() } });
    mLej = sh(`uniform sampler2D t,z;uniform vec4 lente;uniform vec2 pl,px;float dis(float d){return pl.x*pl.y/(pl.y-d*(pl.y-pl.x));}void main(){vec4 s=vec4(0.);for(int i=0;i<4;i++){vec2 o=vec2(i==0||i==2?-1.:1.,i<2?-1.:1.)*px;float d=dis(texture2D(z,u+o).r),k=clamp((abs(d-lente.x)-lente.y)/d*lente.z,0.,1.);k=max(k,.004);s+=vec4(min(texture2D(t,u+o).rgb,vec3(12.))*k,k);}gl_FragColor=s*.25;}`, { t: { value: null }, z: { value: null }, lente: { value: new THREE.Vector4() }, pl: { value: new THREE.Vector2(.25, 1400) }, px: { value: new THREE.Vector2() } });
    mFin = Mo.final = sh(`uniform sampler2D t,b0,b1,b2,z,le;uniform float ex,bl,vi,time,des,ca,nit;uniform vec3 som,luz;uniform vec2 px,pl,rm;uniform vec4 lente;
      float dis(float d){return pl.x*pl.y/(pl.y-d*(pl.y-pl.x));} float des_(float d){return clamp((abs(d-lente.x)-lente.y)/d*lente.z,0.,1.);} // des_: qué tan fuera de foco está algo a esa distancia
      vec3 aces(vec3 x){return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);}
      float az(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
      void main(){vec2 q=u-.5;vec3 c;
        if(ca>0.){c=vec3(texture2D(t,u+q*ca).r,texture2D(t,u).g,texture2D(t,u-q*ca).b);}else c=texture2D(t,u).rgb;
        if(nit>0.){vec3 m=(texture2D(t,u+vec2(px.x,0.)).rgb+texture2D(t,u-vec2(px.x,0.)).rgb+texture2D(t,u+vec2(0.,px.y)).rgb+texture2D(t,u-vec2(0.,px.y)).rgb)*.25;c=max(c+clamp(c-m,-.22*c,.22*c)*nit,0.);}
        if(lente.z>0.){float d=dis(texture2D(z,u).r),k=des_(d);if(k>.004){
          if(k<.52){float a=k,n=1.;vec3 s=c;vec2 g=vec2(1.,0.);for(int i=0;i<12;i++){float ra=sqrt((float(i)+.5)/12.)*a;g=mat2(-.7374,.6755,-.6755,-.7374)*g;vec2 o=u+g*ra*rm;float e=dis(texture2D(z,o).r),p=e>d-.12?1.:clamp(des_(e)/ra,0.,1.);s+=min(texture2D(t,o).rgb,vec3(10.))*p;n+=p;}c=s/n;}
          vec4 f=texture2D(le,u);c=mix(c,f.rgb/max(f.a,1e-3),smoothstep(.2,.52,k));}}
        vec3 b=texture2D(b0,u).rgb*.42+texture2D(b1,u).rgb*.34+texture2D(b2,u).rgb*.30;
        c=c+b*bl; c*=ex*(1.-vi*smoothstep(.25,1.05,length(q*vec2(.92,1.12))*1.25));
        c=aces(c); c=mix(c,c*c*(3.-2.*c),.12); float l=dot(c,vec3(.2126,.7152,.0722)); c=mix(c*som,c*luz,smoothstep(.0,.75,l)); c=mix(vec3(l),c,des);
        c=pow(clamp(c,0.,1.),vec3(1./2.2)); c+=(az(u*vec2(913.,711.)+fract(time)*7.)-.5)*.018; gl_FragColor=vec4(c,1.);}`,
      { t: { value: null }, b0: { value: null }, b1: { value: null }, b2: { value: null }, ex: { value: 1 }, bl: { value: .5 }, vi: { value: .30 }, time: Mo.tiempo, des: { value: .92 }, ca: { value: 0 }, som: { value: new THREE.Vector3(.96, 1, 1.05) }, luz: { value: new THREE.Vector3(1.03, 1, .96) }, px: { value: new THREE.Vector2() }, z: { value: null }, le: { value: null }, nit: { value: .55 }, lente: { value: new THREE.Vector4() }, rm: { value: new THREE.Vector2(.0165, .0165) }, pl: { value: new THREE.Vector2(.25, 1400) } });
    mGot = sh('uniform sampler2D t,g;void main(){vec4 k=texture2D(g,u);vec2 o=(k.rg-.5)*.34;vec3 c=texture2D(t,u).rgb,q=texture2D(t,clamp(u+o,.002,.998)).rgb;q=q*(.78+.44*k.b)+smoothstep(.80,1.,k.b)*.5;gl_FragColor=vec4(mix(c,q,smoothstep(.12,.55,k.a)),1.);}', { t: { value: null }, g: { value: null } });
    Mo.lente = mFin.uniforms.lente.value; // x: distancia enfocada, y: margen nítido, z: fuerza (0 = todo nítido)
    Mo.grafica(Mo.quiero());
  };
  /* ---------- Gráficos: se busca que vaya a 60 por segundo ---------- */
  // Del más nítido al más liviano: tope de resolución, tope de puntos en pantalla, muestras para los bordes, tamaño de las sombras, fondo desenfocado y nitidez
  const NIVELES = [[2, 4.2e6, 4, 2048, true, .55], [1.6, 3e6, 4, 2048, true, .55], [1.5, 2.1e6, 2, 1024, true, .55], [1.25, 1.5e6, 2, 1024, false, .45], [1, 1e6, 0, 1024, false, .45]];
  const ULTIMO = NIVELES.length - 1, movil = () => matchMedia('(pointer:coarse)').matches, flojo = () => movil() && /Android/i.test(navigator.userAgent) && ((navigator.deviceMemory || 8) <= 4 || (navigator.hardwareConcurrency || 8) <= 4);
  const recuerdo = v => { try { if (v === undefined) return +localStorage.getItem('batazo-nivel') || 0; localStorage.setItem('batazo-nivel', v); } catch { return 0; } }; // es de este aparato: no viaja con la cuenta
  let veo = [], calma = 30, prueba = null, fijo = false;
  const pone = n => { Mo.nivel = n; veo = []; calma = 30; Mo.medir(); };
  Mo.quiero = () => ['nitida', 'fluida'].includes(Ajustes.graf) ? Ajustes.graf : 'auto';
  // 'auto' baja solo si el aparato no llega; 'nitida' se queda arriba; 'fluida' va liviana desde el principio
  Mo.grafica = k => { fijo = k !== 'auto'; prueba = null; pone(k === 'nitida' ? 0 : k === 'fluida' ? 3 : Math.max(flojo() ? 2 : movil() ? 1 : 0, Math.min(ULTIMO, recuerdo() - 1))); }; // se prueba un escalón más arriba que la última vez, por si ya puede
  Mo.dosSombras = () => Mo.calidad > 1 && (Mo.quiero() === 'nitida' || !movil() && Mo.nivel < 2); // de noche, la segunda sombra solo donde sobra máquina

  const crear = () => {
    rt?.dispose(); br.forEach(x => x.forEach(y => y.dispose())); const W = Math.max(2, Math.round(w * Mo.pr)), H = Math.max(2, Math.round(h * Mo.pr)), tipo = Mo.hdr ? THREE.HalfFloatType : THREE.UnsignedByteType;
    rt = new THREE.WebGLRenderTarget(W, H, { type: tipo, samples: Mo.calidad > 0 ? NIVELES[Mo.nivel][2] : 0, depthBuffer: true }); rt.texture.generateMipmaps = false; if (Mo.calidad > 0) { rt.depthTexture = new THREE.DepthTexture(W, H, THREE.UnsignedIntType); rt.depthTexture.minFilter = rt.depthTexture.magFilter = THREE.NearestFilter; } br = []; lj.forEach(x => x.dispose()); lj = [0, 1].map(() => new THREE.WebGLRenderTarget(Math.max(2, W / 3 | 0), Math.max(2, H / 3 | 0), { type: tipo, depthBuffer: false }));
    let a = W >> 2, b = H >> 2; for (let i = 0; i < 3; i++) { a = Math.max(2, a); b = Math.max(2, b); br.push([0, 1].map(() => new THREE.WebGLRenderTarget(a, b, { type: tipo, depthBuffer: false }))); a >>= 1; b >>= 1; if (i) { a >>= 1; b >>= 1; } }
  };
  Mo.medir = () => { const e = R.domElement.parentElement; const nw = e.clientWidth || 1, nh = e.clientHeight || 1; w = nw; h = nh; document.documentElement.style.setProperty('--vh', nh + 'px'); const [tope, puntos, , sombra] = NIVELES[Mo.nivel]; Mo.pr = Math.min(devicePixelRatio || 1, tope, Math.sqrt(puntos / (w * h))); Mo.S.traverse(l => { if (l.isDirectionalLight && l.castShadow && l.shadow.mapSize.x !== sombra) { l.shadow.map?.dispose(); l.shadow.map = null; l.shadow.mapSize.set(sombra, sombra); } }); Mo.sombra = sombra; R.setPixelRatio(Mo.pr); R.setSize(w, h, false); Mo.w = w; Mo.h = h; Mo.C.aspect = w / h; Mo.encuadre?.(); Mo.C.updateProjectionMatrix(); crear(); };
  const pasa = (m, d) => { tri.material = m; R.setRenderTarget(d); R.render(esc2, cam2); };
  Mo.pintar = () => {
    R.setRenderTarget(rt); R.clear(); R.render(Mo.S, Mo.C);
    mBri.uniforms.t.value = rt.texture; mBri.uniforms.p.value.set(1 / rt.width, 1 / rt.height); pasa(mBri, br[0][0]);
    for (let i = 0; i < 3; i++) { const [A, B] = br[i]; if (i) { mBlu.uniforms.t.value = br[i - 1][0].texture; mBlu.uniforms.d.value.set(.5 / A.width, 0); pasa(mBlu, A); } for (let k = 0; k < (i ? 2 : 1); k++) { mBlu.uniforms.t.value = A.texture; mBlu.uniforms.d.value.set((1 + k) / A.width, 0); pasa(mBlu, B); mBlu.uniforms.t.value = B.texture; mBlu.uniforms.d.value.set(0, (1 + k) / A.height); pasa(mBlu, A); } }
    const u = mFin.uniforms, L = u.lente.value; if (L.z > 0 && rt.depthTexture && NIVELES[Mo.nivel][4]) { const [A, B] = lj, q = mLej.uniforms; q.t.value = rt.texture; q.z.value = rt.depthTexture; q.lente.value.copy(L); q.px.value.set(.75 / rt.width, .75 / rt.height); pasa(mLej, A); for (let k = 0; k < 3; k++) { mBlu.uniforms.t.value = A.texture; mBlu.uniforms.d.value.set((.8 + k * 1.1) / A.width, 0); pasa(mBlu, B); mBlu.uniforms.t.value = B.texture; mBlu.uniforms.d.value.set(0, (.8 + k * 1.1) / A.height); pasa(mBlu, A); } u.le.value = A.texture; u.z.value = rt.depthTexture; u.rm.value.set(.0165 * rt.height / rt.width, .0165); } else L.z = 0;
    u.px.value.set(1 / rt.width, 1 / rt.height); u.nit.value = Mo.calidad > 1 ? NIVELES[Mo.nivel][5] : 0; u.t.value = rt.texture; u.b0.value = br[0][0].texture; u.b1.value = br[1][0].texture; u.b2.value = br[2][0].texture;
    if (!Mo.gotas) { if (seco) { seco.dispose(); seco = null; } return pasa(mFin, null); }
    const [W, H] = [Math.max(2, Math.round(w * Mo.pr)), Math.max(2, Math.round(h * Mo.pr))]; if (!seco || seco.width !== W || seco.height !== H) { seco?.dispose(); seco = new THREE.WebGLRenderTarget(W, H, { depthBuffer: false }); } pasa(mFin, seco); mGot.uniforms.t.value = seco.texture; mGot.uniforms.g.value = Mo.gotas; pasa(mGot, null);
  };
  Mo.gotas = null; // la textura de las gotas que hay en el lente: rg, para dónde dobla lo que se ve; b, el brillo; a, dónde hay gota
  // Deja listos de una vez los gráficos de todo lo que hay en el terreno, aunque esté escondido (y de lo que va a salir después, en `mas`):
  // si no, cada uno se preparaba la primera vez que salía, justo en el lanzamiento o en el batazo, y el juego daba un tirón
  Mo.prepara = (mas = []) => {
    if (!rt || Mo.directo) return; const nuevos = mas.filter(o => o && !o.parent), vis = [], cul = []; nuevos.forEach(o => Mo.S.add(o));
    Mo.S.traverse(o => { if (o.isLight) return; if (!o.visible) { vis.push(o); o.visible = true; } if (o.frustumCulled) { cul.push(o); o.frustumCulled = false; } });
    try {
      R.setRenderTarget(rt); R.clear(); R.render(Mo.S, Mo.C);
      if (mas.gotas && lj.length) { mGot.uniforms.t.value = mGot.uniforms.g.value = rt.texture; pasa(mGot, lj[0]); }
      if (lj.length && rt.depthTexture) { const q = mLej.uniforms; q.t.value = rt.texture; q.z.value = rt.depthTexture; q.lente.value.set(10, 5, .5, 0); q.px.value.set(.75 / rt.width, .75 / rt.height); pasa(mLej, lj[0]); }
    } catch (e) { console.warn('preparar', e); }
    R.setRenderTarget(null); vis.forEach(o => { o.visible = false; }); cul.forEach(o => { o.frustumCulled = true; }); nuevos.forEach(o => Mo.S.remove(o)); calma = 30; veo = [];
  };
  Mo.directo = false; const pintarHDR = Mo.pintar;
  Mo.pintar = () => { if (!Mo.directo) return pintarHDR(); R.setRenderTarget(null); R.toneMapping = THREE.ACESFilmicToneMapping; R.toneMappingExposure = 1.15; R.render(Mo.S, Mo.C); };
  const claridad = () => { const G = R.getContext(), W = G.drawingBufferWidth, H = G.drawingBufferHeight, p = new Uint8Array(4); let m = 0, n = 0; for (let i = 1; i < 6; i++) for (let j = 1; j < 6; j++) { G.readPixels(W * i / 6 | 0, H * j / 6 | 0, 1, 1, G.RGBA, G.UNSIGNED_BYTE, p); m = Math.max(m, p[0], p[1], p[2]); n++; } return m; };
  Mo.probar = () => { // devuelve el modo que sí se ve en este equipo
    const modos = [() => {}, () => { Mo.calidad = 0; Mo.medir(); }, () => { Mo.hdr = false; Mo.medir(); }, () => { Mo.directo = true; }]; let i = 0; for (; i < modos.length; i++) { try { modos[i](); Mo.pintar(); if (claridad() > 14) break; } catch (e) { console.warn('modo', i, e); } } return Mo.modo = i; };
  // Mientras se juega, mira cómo va. Si no llega a 60, baja un escalón. Si ni en lo más liviano mejora nada,
  // es que el aparato va a 30 por su cuenta (ahorro de batería) y se le devuelve la calidad.
  Mo.rendimiento = dt => {
    if (fijo || dt > .25 || modo !== 'juego') return; if (calma > 0) { calma--; return; }
    veo.push(dt); if (veo.length < 60) return; veo.sort((a, b) => a - b); const m = veo.slice(0, 51).reduce((s, x) => s + x, 0) / 51; veo = []; // sin contar los tirones sueltos
    if (m < .0192) { prueba = null; return; } // va bien; se sigue mirando, porque el teléfono se calienta
    prueba ||= { m, n: Mo.nivel };
    if (Mo.nivel < ULTIMO) { pone(Mo.nivel + 1); recuerdo(Mo.nivel); return; }
    if (m > prueba.m * .93 && m > .031 && m < .036) { pone(prueba.n); recuerdo(prueba.n); }
    fijo = true;
  };
}
