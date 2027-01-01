// Pelota, efectos, cámara y ayudas de bateo.
const ZONA = { w: .27, a: .5, b: 1.2 };
const HDR = (c, k) => new THREE.Color(c).multiplyScalar(k);

/* ---------- Cámara: cada plano se define por el lado corto de la pantalla ---------- */
const Cam = { p: V(0, 1.7, 8), m: V(0, 1.3, -6), f: 26, k: 0, ma: V(0, 1.3, -6), fa: 26, golpe: 0, vista: 0, va: 0, deriva: 0 };
{
  const fv = f => { const a = Mo.w / Mo.h; return a < 1 ? Math.min(82, 2 * Math.atan(Math.tan(f * RAD / 2) / a) / RAD) : f * 1.12; };
  const pone = () => { const C = Mo.C; C.fov = fv(Cam.fa); C.lookAt(Cam.ma); if (Math.abs(Cam.va) > .001 || Cam.vx) C.setViewOffset(Mo.w, Mo.h, Mo.w * (Cam.vx || 0), Mo.h * Cam.va, Mo.w, Mo.h); else if (C.view?.enabled) C.clearViewOffset(); C.updateProjectionMatrix(); };
  Mo.encuadre = () => { if (Mo.C) Mo.C.fov = fv(Cam.fa); };
  Cam.corte = (p, m, f) => { Cam.p.copy(p); Cam.m.copy(m); if (f) Cam.f = f; Cam.k = 0; Mo.C.position.copy(p); Cam.ma.copy(m); Cam.fa = Cam.f; Cam.va = Cam.vista; pone(); };
  Cam.va_ = (p, m, f, k = 4) => { Cam.p.copy(p); Cam.m.copy(m); if (f) Cam.f = f; Cam.k = k; };
  Cam.tick = dt => {
    const u = Cam.k ? 1 - Math.exp(-Cam.k * dt) : 1; Mo.C.position.lerp(Cam.p, u); Cam.ma.lerp(Cam.m, Cam.k ? 1 - Math.exp(-Cam.k * 1.5 * dt) : 1); Cam.fa = lerp(Cam.fa, Cam.f, u); Cam.va = lerp(Cam.va, Cam.vista, 1 - Math.exp(-6 * dt));
    if (Cam.golpe > .001) { Cam.golpe *= Math.exp(-9 * dt); const g = Cam.golpe; Mo.C.position.x += (Math.random() - .5) * g; Mo.C.position.y += (Math.random() - .5) * g; } pone();
  };
}

const Fx = {};
{
  let S, bola, som, estela, zona, aro, mira, pci, pcb, chis, polvo, papel, marca;
  const N = 28, hist = [];
  const calco = (frag, un, w = 1, h = 1) => { const m = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, depthTest: false, side: THREE.DoubleSide, uniforms: { time: Mo.tiempo, ...un }, vertexShader: 'varying vec2 u;void main(){u=(uv-.5)*2.;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}', fragmentShader: SH('varying vec2 u;uniform float time;' + frag) }); const o = new THREE.Mesh(new THREE.PlaneGeometry(w, h), m); o.renderOrder = 20; o.visible = false; S.add(o); return o; };
  const puntos = (n, suma) => {
    const g = new THREE.BufferGeometry(), P = new Float32Array(n * 3), C = new Float32Array(n * 4), T = new Float32Array(n); g.setAttribute('position', new THREE.BufferAttribute(P, 3)); g.setAttribute('c', new THREE.BufferAttribute(C, 4)); g.setAttribute('t', new THREE.BufferAttribute(T, 1));
    const m = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, blending: suma ? THREE.AdditiveBlending : THREE.NormalBlending, uniforms: { h: { value: 800 } }, vertexShader: 'attribute vec4 c;attribute float t;uniform float h;varying vec4 k;void main(){k=c;vec4 v=modelViewMatrix*vec4(position,1.);gl_Position=projectionMatrix*v;gl_PointSize=min(t*h*projectionMatrix[1][1]/-v.z,220.);if(c.a<=0.)gl_Position=vec4(2.,2.,2.,1.);}', fragmentShader: SH(suma ? 'varying vec4 k;void main(){float r=length(gl_PointCoord-.5)*2.;float a=exp(-r*r*5.)+smoothstep(.35,.0,r);if(r>1.)discard;gl_FragColor=vec4(k.rgb*a*k.a,1.);}' : 'varying vec4 k;void main(){float r=length(gl_PointCoord-.5)*2.;float a=smoothstep(1.,.1,r);if(a<=0.)discard;gl_FragColor=vec4(k.rgb,a*a*k.a);}') });
    const o = new THREE.Points(g, m); o.frustumCulled = false; o.renderOrder = suma ? 8 : 7; S.add(o); return { o, P, C, T, L: Array.from({ length: n }, () => null), i: 0, n };
  };
  const echa = (s, p, v, c, vida, t, g = -9.8, roce = 0, crece = 0, a = 1) => { const i = s.i = (s.i + 1) % s.n; s.L[i] = { p: p.clone(), v, c, vida, d: vida, t, g, roce, crece, a }; };
  const corre = (s, dt) => { let vivo = false; for (let i = 0; i < s.n; i++) { const q = s.L[i]; if (!q) continue; q.vida -= dt; if (q.vida <= 0) { s.L[i] = null; s.C[i * 4 + 3] = 0; vivo = true; continue; } vivo = true; q.v.y += q.g * dt; if (q.roce) q.v.multiplyScalar(Math.exp(-q.roce * dt)); q.p.addScaledVector(q.v, dt); if (q.p.y < .03) { q.p.y = .03; q.v.y *= -.3; q.v.x *= .6; q.v.z *= .6; } q.p.toArray(s.P, i * 3); const u = q.vida / q.d; s.C[i * 4] = q.c.r; s.C[i * 4 + 1] = q.c.g; s.C[i * 4 + 2] = q.c.b; s.C[i * 4 + 3] = q.a * (u < .6 ? u / .6 : 1); s.T[i] = q.t * (1 + q.crece * (1 - u)); } if (vivo) for (const k of ['position', 'c', 't']) s.o.geometry.attributes[k].needsUpdate = true; s.o.material.uniforms.h.value = Mo.R.domElement.height * .5; s.o.visible = vivo; };
  const esf = (r = 1) => { const a = rnd(6.283), z = rnd(-1, 1), q = Math.sqrt(1 - z * z); return V(Math.cos(a) * q * r, z * r, Math.sin(a) * q * r); };

  Fx.iniciar = () => {
    S = Mo.S;
    const tx = lienzo(512, 256, (x, w, h) => { x.fillStyle = '#f3efe6'; x.fillRect(0, 0, w, h); for (let i = 0; i < 500; i++) { x.fillStyle = `rgba(120,100,80,${Math.random() * .05})`; x.fillRect(rnd(w), rnd(h), 3, 2); } x.lineCap = 'round'; const A = .44, pt = T => [((T / 2 + A * Math.sin(2 * T)) / 6.28318 % 1 + 1) % 1 * w, (Math.PI / 2 - (Math.PI / 2 - A) * Math.cos(T)) / Math.PI * h]; for (let k = 0; k < 216; k++) { const T = k / 216 * 4 * Math.PI, a = pt(T), b = pt(T + .02), an = Math.atan2(b[1] - a[1], b[0] - a[0]); if (Math.abs(b[0] - a[0]) > 60) continue; x.strokeStyle = '#c3202a'; x.lineWidth = 3; for (const s of [-1, 1]) { x.beginPath(); x.moveTo(a[0], a[1]); x.lineTo(a[0] + Math.cos(an + s * 1.05) * 9, a[1] + Math.sin(an + s * 1.05) * 9); x.stroke(); } } });
    bola = Fx.bola = new THREE.Mesh(new THREE.SphereGeometry(.037, 24, 16), new THREE.MeshStandardMaterial({ map: tx, roughness: .5, emissive: '#ffffff', emissiveMap: tx, emissiveIntensity: .30 })); bola.castShadow = true; bola.visible = false; S.add(bola);
    // estela: cinta que mira a la cámara
    const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(new Float32Array(N * 6), 3)); g.setAttribute('a', new THREE.BufferAttribute(new Float32Array(N * 4), 2)); const ix = []; for (let i = 0; i < N - 1; i++) { const a = i * 2; ix.push(a, a + 1, a + 2, a + 2, a + 1, a + 3); } g.setIndex(ix);
    estela = new THREE.Mesh(g, new THREE.ShaderMaterial({ transparent: true, depthWrite: false, side: THREE.DoubleSide, blending: THREE.AdditiveBlending, uniforms: { c: { value: new THREE.Color('#fff') } }, vertexShader: 'attribute vec2 a;varying vec2 q;void main(){q=a;gl_Position=projectionMatrix*viewMatrix*vec4(position,1.);}', fragmentShader: SH('uniform vec3 c;varying vec2 q;void main(){float e=1.-q.y*q.y;gl_FragColor=vec4(c*q.x*q.x*e,1.);}') })); estela.frustumCulled = false; estela.visible = false; S.add(estela);
    zona = Fx.zona = calco('float m(vec2 p,float w){vec2 d=abs(abs(p)-vec2(.94,.96));float a=1.-smoothstep(w*.5,w,min(d.x*1.25,d.y*.8));return a;}void main(){vec2 p=abs(u);float in_=step(p.x,.965)*step(p.y,.975);float b=(1.-smoothstep(.012,.026,abs(p.x-.94)*.77))*step(p.y,.97)+(1.-smoothstep(.012,.026,abs(p.y-.96)*1.))*step(p.x,.965);b=min(b,1.);float esq=step(.62,p.x)*step(.70,p.y);float gr=(1.-smoothstep(.003,.014,abs(p.x-.313)*.77))+(1.-smoothstep(.003,.014,abs(p.y-.32)));float a=b*mix(.34,.95,esq)+gr*.11*in_+.035*in_;gl_FragColor=vec4(vec3(1.02),a);}', {}, ZONA.w * 2 + .04, ZONA.b - ZONA.a + .04); zona.position.set(0, (ZONA.a + ZONA.b) / 2, 0);
    aro = calco('uniform float r,a;uniform vec3 c;void main(){float d=length(u);float e=fwidth(d)*1.5+.004;float g=.030;float k=smoothstep(r-g-e,r-g+e,d)*(1.-smoothstep(r-e,r+e,d));float p=1.-smoothstep(.045,.045+e*2.,d);gl_FragColor=vec4(c*1.7,(k+p*.95)*a);}', { r: { value: .9 }, a: { value: 1 }, c: { value: new THREE.Color('#ffd21a') } }, 1.3, 1.3);
    mira = calco('uniform float r;uniform vec3 c;void main(){float d=length(u);float e=fwidth(d)*1.5+.004;float k=smoothstep(r-.05-e,r-.05+e,d)*(1.-smoothstep(r-e,r+e,d));gl_FragColor=vec4(c,k*.9+(1.-smoothstep(r-e,r,d))*.13);}', { r: { value: .9 }, c: { value: new THREE.Color('#fff') } }, 1, 1);
    // el PCI: cuatro arcos (hasta donde llega el swing normal), un aro fino por dentro (el de poder), puntos por fuera (el de contacto) y un plato en el centro
    pci = calco(`uniform float r,a,k,n,b;uniform vec3 c;uniform vec2 q;
      float L(float x,float w,float e){return 1.-smoothstep(w-e,w+e,abs(x));}
      void main(){
        float R=r*k,d=length(u),e=fwidth(d)*1.1+.0015,t=atan(u.y,u.x),x=abs(fract(t*.63662+.5)-.5)*2.,g=min(abs(u.x),abs(u.y)),w=.020+.006*n,f=1.-n;
        float m=L(d-R,w,e)*smoothstep(.27,.33,x),o=L(d-R,w+.022,e+.012)*smoothstep(.20,.30,x);
        m=max(m,L(g,.010,e)*L(d-R,.052,e));o=max(o,L(g,.024,e+.01)*L(d-R,.066,e+.01));
        m=max(m,L(d-r*.76,.006,e)*.62*f);m=max(m,L(d-r*1.3,.007,e)*step(.5,fract(t*5.7296))*.55*f);
        vec2 p=u/(.062+.012*n);float h=max(max(abs(p.x)-1.,p.y-.80),(abs(p.x)-p.y-1.)*.707);
        m=max(m,1.-smoothstep(-e*9.,e*9.,h));o=max(o,1.-smoothstep(.10,.55,h));
        float fo=(1.-smoothstep(R-e,R+e,d))*(.05+.10*n),A=max(m,o*.5);vec3 T=vec3(.02,.03,.06),K=mix(T,c*1.25,m);
        if(fo>A){K=c;A=fo;}
        float B=length(u-q);A=max(A,b*(1.-smoothstep(.075,.10,B))*.85);K=mix(K,T,b*(1.-smoothstep(.075,.10,B)));K=mix(K,vec3(1.6),b*(1.-smoothstep(.055-e,.055+e,B)));A=max(A,b*(1.-smoothstep(.055-e,.055+e,B)));
        gl_FragColor=vec4(K,A*a);
      }`, { r: { value: .3 }, a: { value: 1 }, k: { value: 1 }, n: { value: 0 }, b: { value: 0 }, q: { value: new THREE.Vector2() }, c: { value: new THREE.Color('#fff') } }, 1.3, 1.3); pci.renderOrder = 22;
    // el PCI con forma de bate: el contorno del barril, que se va borrando hacia las manos, y el punto donde más duro le das. g: para dónde quedan las manos
    pcb = calco(`uniform float r,a,k,n,b,f;uniform vec3 c;uniform vec2 q,g;
      float L(float x,float w,float e){return 1.-smoothstep(w-e,w+e,abs(x));}
      void main(){
        vec2 P=u*1.1,p=P/k;float e=(fwidth(P.x)+fwidth(P.y))*.5/k,s=dot(p,g),t=abs(dot(p,vec2(-g.y,g.x))),W=.053,E=.165,C=.034;
        vec2 h=vec2(-s-(E-C),t-(W-C));float d=s>0.?t-mix(W,.0175,smoothstep(.05,.50,s)):min(max(h.x,h.y),0.)+length(max(h,0.))-C;
        float lw=max(.0050,e*1.15)*(1.+.30*n),v=1.-smoothstep(.24,.72,s),m=L(d,lw,e*.8)*v;
        m=max(m,L(s+E-.038,lw*.5,e*.8)*(1.-smoothstep(-e,e,d))*.55);
        float o=(1.-smoothstep(lw,lw+.013,abs(d)))*v,j=length(p),pt=1.-smoothstep(.026-e,.026+e,j);
        m=max(m,pt);o=max(o,1.-smoothstep(.026,.040,j));
        float fo=(1.-smoothstep(-e,e,d))*v*(.13+.30*n);
        float R=length(P),x=abs(fract(atan(P.y,P.x)*.31831+.5)-.5)*2.;m=max(m,f*L(R-r*k,.0048+e*.4,e)*(1.-smoothstep(.40,.46,x)));o=max(o,f*(1.-smoothstep(.006,.018,abs(R-r*k)))*(1.-smoothstep(.42,.50,x)));
        vec3 T=vec3(.02,.03,.05),K=mix(T,c*1.25,m);float A=max(m,o*.42);if(fo>A){K=mix(T,c,.25+.6*n);A=fo;}
        float B=length(P-q),b1=b*(1.-smoothstep(.049,.064,B)),b2=b*(1.-smoothstep(.037-e,.037+e,B));A=max(A,b1*.85);K=mix(K,T,b1);K=mix(K,vec3(1.6),b2);A=max(A,b2);
        gl_FragColor=vec4(K,A*a);
      }`, { r: { value: .2 }, a: { value: 1 }, k: { value: 1 }, n: { value: 0 }, b: { value: 0 }, f: { value: 0 }, q: { value: new THREE.Vector2() }, g: { value: new THREE.Vector2(-.9, .44) }, c: { value: new THREE.Color('#ffe21a') } }, 2.2, 2.2); pcb.renderOrder = 22;
    // el sitio adonde tienes que llegar, pintado en el terreno
    marca = calco('uniform float a;uniform vec3 c;void main(){float d=length(u),e=fwidth(d)*1.5+.004;float g=smoothstep(.70-e,.70+e,d)*(1.-smoothstep(.93-e,.93+e,d));float p=fract(time*1.5),q=(1.-smoothstep(.04,.10,abs(d-(1.-p)*.68)))*(p*.8);gl_FragColor=vec4(c*1.5,(g+q*.7+(1.-smoothstep(.6,.72,d))*.10)*a);}', { a: { value: 1 }, c: { value: new THREE.Color('#ffd21a') } }, 2, 2); marca.rotation.x = -Math.PI / 2; marca.renderOrder = 2; marca.material.depthTest = true; marca.material.polygonOffset = true; marca.material.polygonOffsetFactor = -4; marca.material.polygonOffsetUnits = -4;
    chis = puntos(900, true); polvo = puntos(220, false);
    // sombra suave debajo de cada pelotero y de la bola
    const sg = new THREE.PlaneGeometry(1, 1); sg.rotateX(-Math.PI / 2); som = new THREE.InstancedMesh(sg, new THREE.ShaderMaterial({ transparent: true, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -2, vertexShader: 'varying vec2 u;void main(){u=uv*2.-1.;gl_Position=projectionMatrix*modelViewMatrix*instanceMatrix*vec4(position,1.);}', fragmentShader: SH('varying vec2 u;void main(){float d=length(u);float a=smoothstep(1.,.0,d);gl_FragColor=vec4(0.,0.,0.,a*a*.66);}') }), 48); som.frustumCulled = false; som.renderOrder = 1; S.add(som);
    // papelitos de celebración
    const pn = 260, pg = new THREE.InstancedBufferGeometry(); pg.setAttribute('position', new THREE.Float32BufferAttribute([-.05, -.03, 0, .05, -.03, 0, .05, .03, 0, -.05, .03, 0], 3)); pg.setIndex([0, 1, 2, 0, 2, 3]); pg.instanceCount = pn; const pa = new Float32Array(pn * 4), pc = new Float32Array(pn); for (let i = 0; i < pn; i++) { pa.set([rnd(-7, 7), rnd(0, 9), rnd(-6, 6), rnd()], i * 4); pc[i] = i % 3; } pg.setAttribute('a', new THREE.InstancedBufferAttribute(pa, 4)); pg.setAttribute('k', new THREE.InstancedBufferAttribute(pc, 1));
    papel = new THREE.Mesh(pg, new THREE.ShaderMaterial({ side: THREE.DoubleSide, uniforms: { time: Mo.tiempo, c0: { value: new THREE.Color() }, c1: { value: new THREE.Color() }, c2: { value: new THREE.Color('#fff') }, o: { value: V() } }, vertexShader: 'attribute vec4 a;attribute float k;uniform float time;uniform vec3 o,c0,c1,c2;varying vec3 c;void main(){float t=time*(.8+a.w*.5)+a.w*40.;float y=mod(a.y-t,9.);float r=t*(3.+a.w*4.);vec3 p=position;p.yz=mat2(cos(r),-sin(r),sin(r),cos(r))*p.yz;p.xz=mat2(cos(r*.7),-sin(r*.7),sin(r*.7),cos(r*.7))*p.xz;c=(k<.5?c0:k<1.5?c1:c2)*(.55+.45*abs(cos(r)));gl_Position=projectionMatrix*viewMatrix*vec4(p+o+vec3(a.x+sin(t*1.3+a.w*9.)*.3,y,a.z+cos(t+a.w*5.)*.3),1.);}', fragmentShader: SH('varying vec3 c;void main(){gl_FragColor=vec4(c,1.);}') })); papel.frustumCulled = false; papel.visible = false; S.add(papel);
  };
  Fx.papelitos = (v, p, a, b) => { papel.visible = !!v; if (v) { papel.material.uniforms.o.value.copy(p); papel.material.uniforms.c0.value.set(a); papel.material.uniforms.c1.value.set(b); } };
  // corazones que suben alrededor del que la botó: los de un creador en vivo
  let cora = null, coT = 0, coS = 0; const armaCora = () => {
    const n = 90, g = new THREE.InstancedBufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute([-1, -1, 0, 1, -1, 0, 1, 1, 0, -1, 1, 0], 3)); g.setIndex([0, 1, 2, 0, 2, 3]); g.instanceCount = n; const a = new Float32Array(n * 4), b = new Float32Array(n * 2); for (let i = 0; i < n; i++) { const r = Math.sqrt(rnd(.10, 1)) * 3.3, t = rnd(6.283); a.set([Math.cos(t) * r, rnd(), Math.sin(t) * r, rnd()], i * 4); b.set([rnd(.075, .17), i % 5], i * 2); } g.setAttribute('a', new THREE.InstancedBufferAttribute(a, 4)); g.setAttribute('b', new THREE.InstancedBufferAttribute(b, 2));
    cora = new THREE.Mesh(g, new THREE.ShaderMaterial({ transparent: true, depthWrite: false, uniforms: { time: Mo.tiempo, o: { value: V() }, w: { value: 0 } }, vertexShader: 'attribute vec4 a;attribute vec2 b;uniform float time,w;uniform vec3 o;varying vec2 u;varying vec4 k;void main(){u=position.xy;float s=.16+a.w*.13,f=fract(a.y+time*s),h=f*4.6;float z=b.x*smoothstep(0.,.10,f)*(1.+.16*sin(time*9.+a.w*20.));vec3 q=o+vec3(a.x+sin(time*1.7+a.w*17.)*.20*f,h-.1,a.z+cos(time*1.3+a.w*11.)*.20*f);vec4 v=viewMatrix*vec4(q,1.);float g=sin(time*2.1+a.w*30.)*.30;v.xy+=mat2(cos(g),-sin(g),sin(g),cos(g))*position.xy*z;k=vec4(b.y<1.?vec3(.90,.008,.022):b.y<2.?vec3(.95,.045,.16):b.y<3.?vec3(.78,.004,.03):b.y<4.?vec3(.02,.12,.85):vec3(.95,.36,.42),w*(1.-smoothstep(.62,1.,f)));gl_Position=projectionMatrix*v;}', fragmentShader: SH('varying vec2 u;varying vec4 k;void main(){vec2 p=vec2(abs(u.x),u.y+.22)*1.12;float d=p.y+p.x>1.?length(p-vec2(.25,.75))-.353553:min(length(p-vec2(0.,1.)),length(p-.5*max(p.x+p.y,0.)))*sign(p.x-p.y);float e=fwidth(d)+.004,m=1.-smoothstep(-e,e,d);if(m*k.a<.01)discard;vec3 c=k.rgb*(.62+.55*smoothstep(-.9,.8,u.y))+vec3(.62)*exp(-dot(u-vec2(-.44,.40),u-vec2(-.44,.40))*20.);gl_FragColor=vec4(c,m*k.a);}') })); cora.frustumCulled = false; cora.renderOrder = 9; cora.visible = false; S.add(cora);
  };
  Fx.corazones = (v, dura = 14) => { if (v && !cora) armaCora(); coT = v ? dura : Math.min(coT, .01); if (cora && !v && coS < .02) cora.visible = false; };
  const laten = dt => { if (!cora) return; coT -= dt; coS += ((coT > 0 ? 1 : 0) - coS) * (1 - Math.exp(-3.2 * dt)); cora.visible = coS > .02; if (cora.visible) { cora.material.uniforms.w.value = coS; if (yo?.g) cora.material.uniforms.o.value.lerp(yo.g.position, coT > 0 && cora.userData.va ? 1 - Math.exp(-5 * dt) : 1); cora.userData.va = true; } else cora.userData.va = false; };
  Fx.ALTA = 4.5; let yAnt = 0; // desde esta altura la bola deja estela: más abajo, la cinta blanca parecía un bate junto al guante
  Fx.sube = p => { const s = p.y > Fx.ALTA && p.y > yAnt - .001; yAnt = p.y; return s; };
  Fx.estela = (v, p, color = '#ffffff', brillo = 1.2, ancho = .05, dura = .4) => { if (!v) { estela.visible = false; hist.length = 0; return; } const ah = Mo.tiempo.value, u0 = hist[0]; if (!u0 || ah - (hist[1]?.t ?? -9) >= dura / (N - 2)) hist.unshift(p.clone()), hist[0].t = ah; else { u0.copy(p); u0.t = ah; } while (hist.length > N || hist.length && ah - hist[hist.length - 1].t > dura) hist.pop(); estela.material.uniforms.c.value.set(color).multiplyScalar(brillo); estela.userData.w = ancho; const P = estela.geometry.attributes.position, A = estela.geometry.attributes.a, d = V(), e = V(), n = V(); for (let i = 0; i < N; i++) { const q = hist[Math.min(i, hist.length - 1)], r = hist[Math.min(i + 1, hist.length - 1)]; d.copy(q).sub(r); e.copy(Mo.C.position).sub(q); const dist = e.length(); n.crossVectors(d, e).normalize().multiplyScalar(ancho * Math.max(1, dist * .055) * Math.max(.06, 1 - i / Math.max(1, hist.length - 1))); /* se afina hasta la cola: parece estela y no un palo */ if (!isFinite(n.x)) n.set(0, 0, 0); P.setXYZ(i * 2, q.x + n.x, q.y + n.y, q.z + n.z); P.setXYZ(i * 2 + 1, q.x - n.x, q.y - n.y, q.z - n.z); const a = i < hist.length - 1 ? 1 - i / N : 0; A.setXY(i * 2, a, 1); A.setXY(i * 2 + 1, a, -1); } P.needsUpdate = A.needsUpdate = true; estela.visible = hist.length > 1; };
  Fx.verAro = (v, x, y, r, a, c) => { aro.visible = v; if (v) { aro.position.set(x, y, .001); aro.material.uniforms.r.value = clamp(r / .65, .07, .93); aro.material.uniforms.a.value = a; if (c) aro.material.uniforms.c.value.set(c); } };
  Fx.marca = (v, p, r = 1, c = '#ffd21a', a = 1) => { marca.visible = !!v; if (v) { marca.position.set(p.x, .03, p.z); marca.scale.setScalar(r); marca.material.uniforms.c.value.set(c); marca.material.uniforms.a.value = a; } };
  Fx.verMira = (v, p, r, c = '#ffffff') => { mira.visible = v; if (v) { mira.position.copy(p); mira.scale.setScalar(r / .45); mira.material.uniforms.c.value.set(c); } };
  // x, y: el centro. r: hasta dónde llega el swing normal. k: cuánto se encoge o se abre con el que hiciste. n: 1 cuando ya hiciste el swing. b: por dónde pasó la bola
  Fx.verPci = (v, x, y, r, { k = 1, n = 0, a = 1, c = '#ffffff', b = null, g = null, arcos = 0 } = {}) => { // con g es un bate; sin g, el círculo
    v = !!v && a > .01; pci.visible = v && !g; pcb.visible = v && !!g; if (!v) return; const o = g ? pcb : pci, z = g ? 1 : .65, U = o.material.uniforms; o.position.set(x, y, .002); U.r.value = r / z; U.k.value = k; U.n.value = n; U.a.value = a; U.c.value.set(c); U.b.value = b ? 1 : 0; if (b) U.q.value.set((b.x - x) / z, (b.y - y) / z); if (g) { U.g.value.set(g[0], g[1]); U.f.value = arcos; }
  };
  Fx.chispas = (p, n = 26, c = ['#fff', '#ffd23f'], v = 5, brillo = 3) => { for (let i = 0; i < n; i++) echa(chis, p, esf(v * rnd(.3, 1)), HDR(c[i % c.length], brillo), rnd(.15, .45), rnd(.03, .07), -7, 1.5); };
  Fx.polvo = (p, n = 12, k = 1, c = '#a07a58') => { for (let i = 0; i < n; i++) { const e = esf(1); echa(polvo, V(p.x + e.x * .2, Math.max(.08, p.y), p.z + e.z * .2), V(e.x * 1.3 * k, rnd(.4, 1.6) * k, e.z * 1.3 * k), HDR(c, rnd(.55, .9) * Est.E * .75), rnd(.5, 1.3), rnd(.18, .42) * k, -1.6, 2.2, 2.6, .5); } };
  Fx.vapor = p => echa(polvo, p, V(rnd(-.10, .10), rnd(.42, .75), rnd(-.10, .10)), HDR('#cdd6e0', .42 * Est.E), rnd(1.0, 1.7), rnd(.12, .2), .15, .8, 2.6, .36); // el humito de la olla
  Fx.cohete = (p, c) => { const n = 130, K = c.map(x => HDR(x, 5)); for (let i = 0; i < n; i++) { const e = esf(rnd(17, 24)); echa(chis, p, e, K[i % K.length], rnd(1.1, 2.0), rnd(.5, .9), -4, 1.15); } };
  Fx.fuegos = (n = 6, cols) => { for (let i = 0; i < n; i++) setTimeout(() => { Fx.cohete(polar(rnd(-.55, .55), 150, rnd(38, 66)), cols[i % cols.length]); Son.toca('cohete', .5); }, i * 360 + rnd(120)); };
  const M4 = new THREE.Matrix4(), q0 = new THREE.Quaternion(), va = V(), vb = V();
  Fx.sombras = L => { let i = 0; for (const [x, y, z, r, k] of L) { if (i >= 48) break; M4.compose(va.set(x, y + .012, z), q0, vb.set(r * 2, 1, r * 2 * (k || .8))); som.setMatrixAt(i++, M4); } som.count = i; som.instanceMatrix.needsUpdate = true; };
  Fx.tick = dt => { corre(chis, dt); corre(polvo, dt); laten(dt); };
  Fx.limpia = () => { Fx.estela(false); Fx.verAro(false); Fx.verMira(false); Fx.verPci(false); Fx.marca(false); zona.visible = false; bola.visible = false; papel.visible = false; coT = coS = 0; if (cora) cora.visible = false; };
}
