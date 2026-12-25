// Estadios: terreno, gradas con luz horneada, público, palmas, ciudad de fondo, cielo y pizarra.
const PARQUES = {
  quisqueya: { n: 'Estadio Quisqueya Juan Marichal', c: 'Santo Domingo' }, cibao: { n: 'Estadio Cibao', c: 'Santiago de los Caballeros' }, tetelo: { n: 'Estadio Tetelo Vargas', c: 'San Pedro de Macorís' },
  micheli: { n: 'Estadio Francisco Micheli', c: 'La Romana' }, javier: { n: 'Estadio Julián Javier', c: 'San Francisco de Macorís' }, barrio: { n: 'El play del barrio', c: 'Santo Domingo' },
};
const BASES = [V(0, 0, 0), V(19.4, 0, -19.4), V(0, 0, -38.8), V(-19.4, 0, -19.4), V(0, 0, 0)];
const Est = { nombre: null, animo: 0, u: null };
const SH = f => f.replace(/}\s*$/, '\n#include <tonemapping_fragment>\n#include <colorspace_fragment>\n}');
{
  const T = {}, U = { time: Mo.tiempo, uE: { value: 1 }, uTarde: { value: 0 }, uAnimo: { value: 0 }, uNe: { value: new THREE.Color() }, uNd: { value: .0004 }, uGan: { value: 1 } };
  let g, info, piz, pct, luces = [], amb, cielo;
  // manchas suaves que se repiten sin costura: desgaste, humedad y tono del terreno
  const ruido = () => { const N = 128, a = new Uint8Array(N * N * 4), oct = [[4, .5], [9, .28], [21, .16], [47, .1]]; for (let c = 0; c < 3; c++) { const G = oct.map(([f]) => Float32Array.from({ length: f * f }, () => Math.random())); let mi = 9, ma = -9; const v = new Float32Array(N * N); for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) { let q = 0; oct.forEach(([f, w], k) => { const u = x / N * f, t = y / N * f, i = Math.floor(u), j = Math.floor(t), g = (m, n) => G[k][(n % f) * f + m % f], s1 = smooth(u - i), s2 = smooth(t - j); q += w * lerp(lerp(g(i, j), g(i + 1, j), s1), lerp(g(i, j + 1), g(i + 1, j + 1), s1), s2); }); v[y * N + x] = q; mi = Math.min(mi, q); ma = Math.max(ma, q); } for (let i = 0; i < N * N; i++) a[i * 4 + c] = (v[i] - mi) / (ma - mi) * 255; } const t = new THREE.DataTexture(a, N, N); t.wrapS = t.wrapT = THREE.RepeatWrapping; t.minFilter = THREE.LinearMipmapLinearFilter; t.magFilter = THREE.LinearFilter; t.generateMipmaps = true; t.needsUpdate = true; return t; };
  Est.comunes = async () => { const d = 'datos/'; T.ru = ruido(); [T.ce, T.cn, T.ba, T.bn, T.co, T.as, T.ge, T.gm, T.pa] = await Promise.all([Carga.tex(d + 'cesped.webp', { srgb: 1, rep: 1, an: 16 }), Carga.tex(d + 'cesped_n.webp', { rep: 1, an: 8 }), Carga.tex(d + 'barro.webp', { srgb: 1, rep: 1, an: 16 }), Carga.tex(d + 'barro_n.webp', { rep: 1, an: 8 }), Carga.tex(d + 'concreto.webp', { srgb: 1, rep: 1 }), Carga.tex(d + 'asientos.png', { srgb: 1, rep: 1 }), Carga.tex(d + 'gente.webp', { srgb: 1 }), Carga.tex(d + 'gente_m.webp'), Carga.tex(d + 'palmas.webp', { srgb: 1 })]); };
  const cache = {};
  Est.traer = n => cache[n] || (cache[n] = Promise.all([Carga.json(`datos/est_${n}.json`), Carga.bin(`datos/est_${n}.geo.json`)]));
  // Anuncios pintados: negocios inventados y la firma del dueño del juego
  const ANUN = [['COLMADO LA GOMA', '#f4ead2', '#b3201f'], ['COLMADO DOÑA YOLA', '#f3c12f', '#7a1410'], ['CAFÉ LOMA ALTA', '#4a2412', '#f6e3b8'], ['ANALOGHM', '#101014', '#f2f2f2'], ['CHIMI EL PRIMO', '#d3331f', '#ffe27a'], ['FERRETERÍA EL TORNILLO', '#20509e', '#ffffff'], ['EMPANADAS YANI', '#f08a1c', '#fff6e0'], ['DJ PAVA MUSIC', '#5b1fa0', '#ffffff'], ['BANDERITA COMEDOR', '#1f7f8a', '#fff3cf'], ['HELADOS EL TIGUERE', '#e9588f', '#ffffff'], ['GUAGUAS DEL CIBAO', '#f2f2ee', '#1c49a8'], ['REPUESTOS LA CURVA', '#23262b', '#f4b51d'], ['PALMA REAL PINTURAS', '#1f7a43', '#ffffff'], ['PAN CALIENTE 24 H', '#fff0c9', '#a8371b'], ['TALLER PURO MOTOR', '#c4161f', '#ffffff'], ['PLAYA Y SOL TOURS', '#0e8fb8', '#fff2a8']];
  const letreros = () => T.an || (T.an = (() => { const t = lienzo(2048, 512, (x, w, h) => { ANUN.forEach((a, i) => { const X = (i % 4) * 512, Y = (i >> 2) * 128; x.save(); x.beginPath(); x.rect(X, Y, 512, 128); x.clip(); x.fillStyle = a[1]; x.fillRect(X, Y, 512, 128); x.globalAlpha = .16; x.fillStyle = a[2]; if (i % 3 === 0) { x.beginPath(); x.moveTo(X, Y + 128); x.lineTo(X + 120, Y); x.lineTo(X + 190, Y); x.lineTo(X + 70, Y + 128); x.fill(); } else if (i % 3 === 1) { x.beginPath(); x.arc(X + 470, Y + 20, 90, 0, 7); x.fill(); } else x.fillRect(X, Y + 100, 512, 28); x.globalAlpha = 1; x.font = `${i % 2 ? '' : 'italic '}900 74px "Saira Condensed","Arial Narrow",sans-serif`; x.textAlign = 'center'; x.textBaseline = 'middle'; x.fillText(a[0], X + 256, Y + 68, 462); x.restore(); }); }); t.anisotropy = 8; return t; })());
  const NIEBLA = 'uniform vec3 uNe;uniform float uNd;vec3 niebla(vec3 c,float d){return mix(uNe,c,exp(-d*uNd));}';

  /* Terreno: césped, barro, cal y pista se dibujan por fórmula sobre una sola malla */
  const terreno = (inf, luz, barrio) => {
    const rad = [0, .4, .75, 1, 1.35, 1.7, 2.05, 2.4, 2.74, 3.2, 5, 9, 16, 26, 40, 62, 95, 150, 260], ns = 64, p = [], ix = []; for (let i = 0; i < rad.length; i++) for (let j = 0; j < ns; j++) { const a = j / ns * Math.PI * 2, r = rad[i], h = barrio ? .10 * (1 - smooth((r - .5) / 1.9)) : .254 * (1 - smooth((r - .85) / 1.89)); p.push(Math.cos(a) * r, h, -18.44 + Math.sin(a) * r); if (i) { const b = (i - 1) * ns, c = i * ns, k = (j + 1) % ns; ix.push(b + j, b + k, c + j, c + j, b + k, c + k); } }
    const ge = new THREE.BufferGeometry(); ge.setAttribute('position', new THREE.Float32BufferAttribute(p, 3)); ge.setIndex(ix); ge.computeVertexNormals();
    const rt = new THREE.DataTexture(Float32Array.from(inf.r), 360, 1, THREE.RedFormat, THREE.FloatType); rt.minFilter = rt.magFilter = THREE.NearestFilter; rt.wrapS = THREE.RepeatWrapping; rt.needsUpdate = true;
    const m = new THREE.MeshStandardMaterial({ roughness: 1, metalness: 0 }), u = { tCe: { value: T.ce }, tCn: { value: T.cn }, tRu: { value: T.ru }, tBa: { value: T.ba }, tBn: { value: T.bn }, tLu: { value: luz }, tRa: { value: rt }, uC: { value: new THREE.Vector2(inf.campo[0], inf.campo[1]) }, uBarrio: { value: barrio ? 1 : 0 }, uNe: U.uNe, uNd: U.uNd };
    m.onBeforeCompile = s => {
      Object.assign(s.uniforms, u); s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vW;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvW=(modelMatrix*vec4(position,1.)).xyz;');
      s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>
        varying vec3 vW;uniform sampler2D tCe,tCn,tRu,tBa,tBn,tLu,tRa;uniform vec2 uC;uniform float uBarrio;${NIEBLA}
        float gT,gLu,gCo;vec3 gBn;
        float rm(vec2 p){float a=degrees(atan(p.x,-p.y))+180.;float f=fract(a);float i=floor(a);return mix(texture2D(tRa,vec2((i+.5)/360.,.5)).r,texture2D(tRa,vec2((i+1.5)/360.,.5)).r,f);}
        float caja(vec2 p,vec2 c,vec2 h){vec2 d=abs(p-c)-h;return length(max(d,0.))+min(max(d.x,d.y),0.);}
        float raya(float d,float w,float e){return 1.-smoothstep(w-e,w+e,abs(d));}`)
        .replace('#include <map_fragment>', `{
          vec2 p=vW.xz;float D=length(vW-cameraPosition),e=max(.012,D*.0011);
          float n1=(texture2D(tRu,p*.043).r-.5)*2.,n2=(texture2D(tRu,p*.0117+.37).g-.5)*2.,n3=(texture2D(tRu,p*.31+.21).b-.5)*2.;
          float r=length(p),q=.70710678,s1=(p.x-p.y)*q,s2=(-p.x-p.y)*q,o1=(p.x+p.y)*q,o2=(-p.x+p.y)*q,w=n3*.07+n1*.10;
          float R=rm(p),mo=length(p-vec2(0.,-18.44));if(r>max(R+34.,95.))discard;
          float t;
          if(uBarrio<.5){
            float arco=length(p-vec2(0.,-18.44))-28.96+w;float piel=max(arco,max(o1,o2)-1.5+w);
            float dentro=max(max(1.05-s1,1.05-s2),max(s1,s2)-26.35)+w*.6;for(int i=0;i<3;i++){vec2 b=i==0?vec2(19.4,-19.4):i==1?vec2(0.,-38.8):vec2(-19.4,-19.4);dentro=max(dentro,3.96-length(p-b)+w*.6);}
            dentro=max(dentro,max(3.96-r,2.75-mo)+w*.5);piel=max(piel,-dentro);float pista=R-4.7-r+w*2.;
            float d=min(min(piel,r-3.96+w*.6),min(mo-2.75+w*.4,pista));d=min(d,min(length(p-vec2(11.2,3.2)),length(p-vec2(-11.2,3.2)))-.78+w*.2);
            t=1.-smoothstep(-.05-e,.05+e,d);
          }else{float fo2=max(o1,o2);float g=smoothstep(-.10,.42,n2*.55+n1*.75+n3*.35+smoothstep(30.,62.,r)*.42+smoothstep(2.,7.,fo2)*.35-.22);t=1.-.92*g*max(smoothstep(29.,37.,mo),smoothstep(2.5,6.,fo2)*smoothstep(8.,16.,r))*(1.-smoothstep(R-6.,R-1.5,r)*.75);t=max(t,1.-smoothstep(3.,5.,r));}
          // grama bermuda: dos escalas giradas para que no se note la repetición, franjas de la podadora y desgaste
          vec3 c1=texture2D(tCe,p*.93).rgb,c2=texture2D(tCe,vec2(p.y,-p.x)*.347+.3).rgb;float lej=smoothstep(10.,55.,D);vec3 ce=mix(c1,c2,.38);ce=mix(ce,vec3(.063,.110,.030),lej*.55);
          vec2 vd=normalize(p-cameraPosition.xz+1e-4);float f=uBarrio>.5?0.:1.,sv=.10+D*.012;float a1=smoothstep(-sv,sv,sin(s1*.6283)),a2=smoothstep(-sv,sv,sin(s2*.6283));float br=((a1*2.-1.)*dot(vd,vec2(q,-q))+(a2*2.-1.)*dot(vd,vec2(-q,-q)))*f;ce*=1.+br*.20;ce=mix(ce,ce*vec3(1.16,1.05,.86),clamp(br*.5,0.,.5));
          ce*=vec3(.80,.86,.86)*(.94+.10*n2+.09*n1);ce=mix(ce,ce*vec3(1.55,1.18,.80),clamp(n2*.30-.02+n1*.12,0.,.42));
          float gas=exp(-dot(p-vec2(-9.,-37.5),p-vec2(-9.,-37.5))/9.)+exp(-dot(p-vec2(8.5,-37.5),p-vec2(8.5,-37.5))/9.)+exp(-dot(p-vec2(0.,-97.),p-vec2(0.,-97.))/14.)+exp(-dot(p-vec2(-36.,-78.),p-vec2(-36.,-78.))/14.)+exp(-dot(p-vec2(36.,-78.),p-vec2(36.,-78.))/14.);ce=mix(ce,vec3(.105,.095,.040),clamp(gas*.30*(.7+n1),0.,.35));
          vec3 b1=texture2D(tBa,p*.71).rgb,b2=texture2D(tBa,vec2(-p.y,p.x)*.233+.5).rgb;vec3 ba=mix(b1,b2,.42);ba*=.86+.13*n2+.11*n1;ba=mix(ba,ba*vec3(1.10,1.03,.96),clamp(n3*.5,0.,.5));
          // tierra removida por los tacos: cajas de bateo, lomita y bases
          float tac=max(smoothstep(1.9,.5,length((vec2(abs(p.x),p.y)-vec2(.98,.1))*vec2(1.,.8))),max(smoothstep(1.5,.3,length(p-vec2(0.,-17.2))),smoothstep(1.4,.4,mo)));float hue=smoothstep(.10,.62,n3*.6+(texture2D(tRu,p*1.13+.7).g-.5)*1.7);ba*=1.-tac*.24*hue;gCo=tac;
          if(uBarrio>.5){ba*=vec3(1.18,1.12,1.02);ce=ce*vec3(1.75,1.28,.95);}else ba=mix(ba,ba*vec3(.74,.70,.68),smoothstep(3.7,1.3,r)*.40+smoothstep(2.5,.7,mo)*.30);
          vec3 c=mix(ce,ba,t);
          // cal: líneas de foul, cajas de bateo, carril de primera y cajas de los coaches
          float ln=0.,des=smoothstep(-.35,.30,n3*.9+n1*.35+.12);float fo=.055;
          if(s1>1.66)ln=max(ln,raya(o1,fo,e));if(s2>1.66)ln=max(ln,raya(o2,fo,e));
          vec2 pa=vec2(abs(p.x),p.y);float bx=caja(pa,vec2(.98,0.),vec2(.61,.92));ln=max(ln,raya(bx,.04,e)*(uBarrio>.5?.75:1.));
          ln=max(ln,raya(pa.x-.56,.04,e)*step(.92,p.y)*step(p.y,2.45));ln=max(ln,raya(p.y-2.45,.04,e)*step(pa.x,.6));
          if(uBarrio<.5){ln=max(ln,raya(o1-.92,.045,e)*step(13.7,s1)*step(s1,27.4));ln=max(ln,raya(min(caja(vec2(s1,o1),vec2(27.4,6.2),vec2(3.05,1.5)),caja(vec2(s2,o2),vec2(27.4,6.2),vec2(3.05,1.5))),.045,e)*step(4.75,max(o1,o2)));}
          ln*=mix(1.,des,.62)*smoothstep(R+.2,R-.1,r);c=mix(c,vec3(.80,.79,.75),ln*.93);
          c=mix(c,vec3(.040,.041,.043)*(.8+n1*.6),smoothstep(R+.25,R+.8,r)*(1.-uBarrio));gT=t*(1.-ln*.6);gLu=dot(texture2D(tLu,vec2(p.x/uC.x+.5,1.-((p.y-uC.y)/uC.x+.5))).rgb,vec3(1.));vec3 lx=texture2D(tLu,vec2(p.x/uC.x+.5,1.-((p.y-uC.y)/uC.x+.5))).rgb;gBn=lx*lx*2.2;
          diffuseColor.rgb=c;}`)
        .replace('#include <normal_fragment_maps>', `{float D=length(vW-cameraPosition),k=exp(-D*.030);vec3 b=texture2D(tBn,vW.xz*.71).xyz*2.-1.,b2=texture2D(tBn,vec2(-vW.z,vW.x)*2.1).xyz*2.-1.;vec3 h=texture2D(tCn,vW.xz*.93).xyz*2.-1.;float tg=texture2D(tRu,vW.xz*1.13+.7).g,tx=texture2D(tRu,vW.xz*1.13+vec2(.7+.022,.7)).g,ty=texture2D(tRu,vW.xz*1.13+vec2(.7,.7+.022)).g;vec2 te=vec2(tg-tx,tg-ty)*3.2*gCo;
          vec2 g=mix(h.xy*vec2(1.,1.)*1.05,(b.xy*1.9+b2.xy*.8+te),gT)*k;vec3 nw=normalize(vec3(g.x,1.,g.y));vec3 g0=normalize(mat3(viewMatrix)*vec3(0.,1.,0.));vec3 n2_=normalize((viewMatrix*vec4(nw,0.)).xyz);normal=normalize(normal+n2_-g0);}`)
        .replace('#include <roughnessmap_fragment>', 'float roughnessFactor=mix(.86,.97,gT);')
        .replace('#include <aomap_fragment>', 'reflectedLight.directDiffuse*=gBn;reflectedLight.directSpecular*=gBn*.5;reflectedLight.indirectDiffuse*=mix(vec3(1.),gBn,.75);reflectedLight.indirectSpecular*=.3;')
        .replace('#include <opaque_fragment>', '#include <opaque_fragment>\ngl_FragColor.rgb=niebla(gl_FragColor.rgb,length(vW-cameraPosition)*.6);');
    }; m.customProgramCacheKey = () => 'ter2';
    const o = new THREE.Mesh(ge, m); o.receiveShadow = true; o.frustumCulled = false; return o;
  };

  /* Gradas y construcciones: color y luz por vértice, ya calculada */
  const gradas = (inf, ab) => {
    const N = inf.nq * 4, X = inf.ix, ge = new THREE.BufferGeometry(), i16 = k => new Int16Array(ab, X[k][0], X[k][1]), u8 = k => new Uint8Array(ab, X[k][0], X[k][1]);
    const p = i16('p'), fp = new Float32Array(N * 3); for (let i = 0; i < N * 3; i++) fp[i] = p[i] / 150; const uv = i16('uv'), fu = new Float32Array(N * 2); for (let i = 0; i < N * 2; i++) fu[i] = uv[i] / 256;
    ge.setAttribute('position', new THREE.BufferAttribute(fp, 3)); ge.setAttribute('uv', new THREE.BufferAttribute(fu, 2)); ge.setAttribute('c', new THREE.BufferAttribute(u8('c'), 4)); ge.setAttribute('ln', new THREE.BufferAttribute(u8('n'), 4)); ge.setAttribute('lt', new THREE.BufferAttribute(u8('t'), 4));
    const ix = new Uint32Array(inf.nq * 6); for (let i = 0; i < inf.nq; i++) ix.set([i * 4, i * 4 + 1, i * 4 + 2, i * 4, i * 4 + 2, i * 4 + 3], i * 6); ge.setIndex(new THREE.BufferAttribute(ix, 1));
    const m = new THREE.ShaderMaterial({ side: THREE.DoubleSide, uniforms: { ...U, tCo: { value: T.co }, tAs: { value: T.as }, tAn: { value: letreros() } }, vertexShader: 'attribute vec4 c,ln,lt;uniform float uTarde;varying vec3 vC,vL,vW;varying vec2 vU;varying float vM,vE;void main(){vC=pow(c.rgb/255.,vec3(2.2));vM=c.a;vec3 l=mix(ln.rgb,lt.rgb,uTarde)/255.;vL=l*l*2.2+mix(vec3(.088,.090,.098),vec3(.06,.07,.09),uTarde);vE=ln.a/100.;vU=uv;vec4 w=modelMatrix*vec4(position,1.);vW=w.xyz;gl_Position=projectionMatrix*viewMatrix*w;}',
      fragmentShader: SH(`uniform sampler2D tCo,tAs,tAn;uniform float uE,uTarde,time;varying vec3 vC,vL,vW;varying vec2 vU;varying float vM,vE;${NIEBLA}
        void main(){int m=int(vM+.5);vec3 c=vC,e=vec3(0.);vec3 l=vL;
          if(m==1){vec4 t=texture2D(tAs,vU*vec2(.5,1.));if(t.a<.45)discard;c*=t.rgb;}
          else if(m==0||m==5){vec3 t=texture2D(tCo,vU*.21).rgb;c*=.55+t.g*1.05;if(m==5){float x=abs(fract(vU.x/1.22)-.5);c*=1.-smoothstep(.485,.5,x)*.45;c*=.92+.08*smoothstep(0.,.35,vU.y);}else c*=.86+.14*smoothstep(0.,.10,vU.y);}
          else if(m==2){float x=fract(vU.x*3.);c*=.25+.75*smoothstep(.04,.07,min(x,1.-x));float g=vE>1.2?1.7:.44*mix(.22,1.,smoothstep(.05,.9,vU.y))*(.7+.5*fract(floor(vU.x*3.)*.37+vW.x*.013));e=vC*vE*g*(uTarde>.5?.25:1.)*(.15+.85*smoothstep(.04,.07,min(x,1.-x)));}
          else if(m==3){float i=floor(vU.x+.0001);float k=mod(i,16.);vec2 u=vec2((mod(k,4.)+clamp(vU.x-i,.004,.996))*.25,1.-(floor(k/4.)+1.-clamp(vU.y,.02,.98))*.25);c=texture2D(tAn,u).rgb*.92;l=max(l,vec3(.40,.39,.37)*(1.-uTarde));}
          else if(m==4){vec2 q=vec2(vU.x+vU.y,vU.x-vU.y)*9.;vec2 a=abs(fract(q)-.5);float d=length(fwidth(q));float w=min(.5,.07+d*.35);float al=smoothstep(.5-w,.5,max(a.x,a.y));if(d<1.2&&al<.3)discard;if(d>=1.2&&fract(sin(dot(floor(gl_FragCoord.xy),vec2(12.98,78.2)))*4375.5)>.28)discard;e=vC*vE;}
          else if(m==6){float d=fwidth(vU.x*4.2);c*=mix(.80+.28*sin(vU.x*26.4),.80,clamp(d*1.6,0.,1.));c*=1.-smoothstep(.47,.5,abs(fract(vU.y/3.)-.5))*.35;}
          else if(m==7){vec2 q=vU-.5;float r=length(q);if(uTarde<.5){e=vec3(1.,.965,.88)*(r<.46?mix(34.,9.,r*2.):.25);}c=vec3(.55);if(r>.49)discard;}
          else if(m==8){float x=vU.x*.30-time*.045,i=floor(x),k=mod(i,16.),X=x-i;vec2 u=vec2((mod(k,4.)+clamp(X,.004,.996))*.25,1.-(floor(k/4.)+1.-clamp(vU.y,.03,.97))*.25);c=vec3(.02);vec3 a=texture2D(tAn,u).rgb;float d=max(fwidth(vU.x*46.),fwidth(vU.y*20.));float pt=mix(1.35*smoothstep(.62,.25,length(fract(vec2(vU.x*46.,vU.y*20.))-.5)),.62,smoothstep(.25,.9,d));e=(a*a*1.1+a*.25)*pt*(uTarde>.5?1.4:2.1);}
          vec3 o=c*l*uE+e*(m==2?uE*1.15:1.);gl_FragColor=vec4(niebla(o,length(vW-cameraPosition)),1.);}`) });
    const o = new THREE.Mesh(ge, m); o.frustumCulled = false; return o;
  };

  /* Público: miles de fanáticos como láminas que miran a la cámara; se paran, saltan y aplauden */
  const TIN = [3, 7, 11, 17, 23, 27, 31, 3, 7, 11, 17, 23, 27, 31, 4, 10, 13, 14, 18, 24, 26], OTR = [0, 1, 2, 5, 6, 8, 9, 12, 15, 16, 19, 20, 21, 22, 25, 28, 29, 30, 5, 9, 1, 21, 25]; // con franela del equipo y con su propia ropa
  const publico = (inf, ab, col) => {
    const X = inf.ix, n = inf.ng, p = new Int16Array(ab, X.gp[0], X.gp[1]), a = new Uint8Array(ab, X.gn[0], X.gn[1]), b = new Uint8Array(ab, X.gt[0], X.gt[1]), sc = new Uint8Array(ab, X.gs[0], X.gs[1]);
    const ge = new THREE.InstancedBufferGeometry(); ge.setAttribute('position', new THREE.Float32BufferAttribute([-.5, 0, 0, .5, 0, 0, .5, 1, 0, -.5, 1, 0], 3)); ge.setIndex([0, 1, 2, 0, 2, 3]); ge.instanceCount = n;
    const P = new Float32Array(n * 3), S = new Float32Array(n * 4), K = new Uint8Array(n * 3), c = new THREE.Color(), otros = ['#f4f2ec', '#22252b', '#8b98a8', '#5e2b2b', '#d9d4c4', '#31476b'];
    for (let i = 0; i < n; i++) { for (let j = 0; j < 3; j++) P[i * 3 + j] = p[i * 3 + j] / 150; const s = sc[i * 2]; const eqp = rnd() < .64; S[i * 4] = eqp ? TIN[Math.floor(rnd(TIN.length))] : OTR[Math.floor(rnd(OTR.length))]; S[i * 4 + 1] = s === 3 || s > 3 && rnd() < .5 ? 2 : 0; S[i * 4 + 2] = rnd(1); S[i * 4 + 3] = rnd(1); const q = rnd(); c.set(s === 4 ? col.casa || col.izq : s === 5 ? col.otro || col.der : q < col.mezcla ? (s === 1 ? col.izq : s === 2 ? (rnd() < (col.visita ?? .4) ? col.der : col.izq) : rnd() < .75 ? col.izq : col.der) : otros[Math.floor(rnd(6))]); if (s > 3) for (let j = 0; j < 3; j++) { a[i * 3 + j] = Math.max(a[i * 3 + j], 108); b[i * 3 + j] = Math.max(b[i * 3 + j], 92); } K[i * 3] = c.r * 255; K[i * 3 + 1] = c.g * 255; K[i * 3 + 2] = c.b * 255; }
    const at = (k, d, z, nrm) => ge.setAttribute(k, new THREE.InstancedBufferAttribute(d, z, nrm)); at('aP', P, 3); at('aS', S, 4); at('aK', K, 3, true); at('an', a, 3, true); at('at', b, 3, true);
    const m = new THREE.ShaderMaterial({ side: THREE.DoubleSide, uniforms: { ...U, tG: { value: T.ge }, tM: { value: T.gm } }, vertexShader: `attribute vec3 aP,aK,an,at;attribute vec4 aS;uniform float time,uAnimo,uTarde;varying vec2 vU;varying vec3 vL,vK;varying float vD;
        void main(){float f=aS.y;float an_=smoothstep(aS.z*.75,aS.z*.75+.12,uAnimo);float fase=floor(time*(1.6+aS.w*1.6)+aS.z*9.);if(an_>.5)f=mod(fase,2.)<.5?1.:2.;else if(f<.5){float g=fract(aS.z*7.+time*.045);f=g>.965?2.:fract(aS.z*13.+floor(time*.12+aS.w*5.)*.37)>.6?3.:0.;}
          float y=an_*abs(sin(time*(5.+aS.w*3.)+aS.z*20.))*.13;vec3 d=cameraPosition-aP;d.y=0.;d=normalize(d);vec3 r=normalize(cross(vec3(0.,1.,0.),d));float es=.94+aS.w*.12;float m=aS.z<.5?-1.:1.;vec3 w=aP+r*position.x*1.72*es+vec3(0.,position.y*2.29*es+y-.03,0.)+d*.22;
          vU=vec2((mod(aS.x,16.)+.5+position.x*m*.985)/16.,1.-(floor(aS.x/16.+.01)*4.+f+1.-position.y*.996)/8.);vec3 l=mix(an,at,uTarde);vL=l*l*2.2;vK=aK;vD=length(w-cameraPosition);gl_Position=projectionMatrix*viewMatrix*vec4(w,1.);}`,
      fragmentShader: SH(`uniform sampler2D tG,tM;uniform float uE;varying vec2 vU;varying vec3 vL,vK;varying float vD;${NIEBLA}void main(){vec4 t=texture2D(tG,vU);if(t.a<.5)discard;float k=texture2D(tM,vU).r;vec3 c=mix(t.rgb*1.25,vK*(.10+t.g*1.75),k);gl_FragColor=vec4(niebla(c*(vL*.92+.035)*uE*1.15,vD),1.);}`) });
    const o = new THREE.Mesh(ge, m); o.frustumCulled = false; return o;
  };
  const halos = L => { // resplandor de las torres en el aire húmedo
    const n = L.length, ge = new THREE.InstancedBufferGeometry(); ge.setAttribute('position', new THREE.Float32BufferAttribute([-1, -1, 0, 1, -1, 0, 1, 1, 0, -1, 1, 0], 3)); ge.setIndex([0, 1, 2, 0, 2, 3]); ge.instanceCount = n; const A = new Float32Array(n * 3); L.forEach((l, i) => A.set(l.slice(0, 3), i * 3)); ge.setAttribute('a', new THREE.InstancedBufferAttribute(A, 3));
    const o = new THREE.Mesh(ge, new THREE.ShaderMaterial({ transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, vertexShader: 'attribute vec3 a;varying vec2 u;varying float k;void main(){u=position.xy;vec4 v=viewMatrix*vec4(a,1.);float d=-v.z;k=smoothstep(6.,40.,d);v.xy+=position.xy*(11.+d*.035);gl_Position=projectionMatrix*v;}', fragmentShader: SH('varying vec2 u;varying float k;void main(){float r=length(u);float a=pow(max(0.,1.-r),2.6);gl_FragColor=vec4(vec3(1.,.96,.88)*a*.34*k,1.);}') })); o.frustumCulled = false; o.renderOrder = 6; return o;
  };
  const plantas = L => {
    const n = L.length, ge = new THREE.InstancedBufferGeometry(); ge.setAttribute('position', new THREE.Float32BufferAttribute([-.5, 0, 0, .5, 0, 0, .5, .5, 0, -.5, .5, 0, .5, 1, 0, -.5, 1, 0], 3)); ge.setIndex([0, 1, 2, 0, 2, 3, 3, 2, 4, 3, 4, 5]); ge.instanceCount = n; const A = new Float32Array(n * 4), B = new Float32Array(n * 2); L.forEach((p, i) => { A.set([p[0], p[1], p[2], p[3]], i * 4); B.set([rnd(), rnd() < .5 ? -1 : 1], i * 2); }); ge.setAttribute('a', new THREE.InstancedBufferAttribute(A, 4)); ge.setAttribute('b', new THREE.InstancedBufferAttribute(B, 2));
    const m = new THREE.ShaderMaterial({ side: THREE.DoubleSide, uniforms: { ...U, tP: { value: T.pa } }, vertexShader: 'attribute vec4 a;attribute vec2 b;uniform float time;varying vec2 vU;varying float vD,vY;void main(){vec3 o=vec3(a.x,0.,a.y);vec3 d=cameraPosition-o;d.y=0.;d=normalize(d);vec3 r=normalize(cross(vec3(0.,1.,0.),d));float s=sin(time*.9+b.x*6.)*.35*position.y*position.y;vec3 w=o+r*(position.x*8.*a.w+s)+vec3(0.,position.y*16.*a.w-.15,0.);vU=vec2((a.z+.5+position.x*b.y*.99)*.25,position.y);vD=length(w-cameraPosition);vY=position.y;gl_Position=projectionMatrix*viewMatrix*vec4(w,1.);}', fragmentShader: SH(`uniform sampler2D tP;uniform float uE,uTarde;varying vec2 vU;varying float vD,vY;${NIEBLA}void main(){vec4 t=texture2D(tP,vU);if(t.a<.42)discard;vec3 c=pow(t.rgb,vec3(1.35));gl_FragColor=vec4(niebla(c*uE*mix(vec3(.30,.33,.36)*(.6+vY*.7),vec3(1.05,.88,.66),uTarde),vD),1.);}`) });
    const o = new THREE.Mesh(ge, m); o.frustumCulled = false; return o;
  };
  /* Ciudad de fondo y cielo */
  const fondo = (inf, tex, tarde) => {
    const R = 850, ge = new THREE.CylinderGeometry(R, R, 420, 96, 1, true); ge.translate(0, 190, 0);
    const alt = inf.fondo === 'barrio' ? 22 : 16; const m = new THREE.ShaderMaterial({ side: THREE.BackSide, transparent: true, depthWrite: false, uniforms: { ...U, tF: { value: tex }, uV: { value: new THREE.Vector4(inf.giro, inf.zoom, -1.5, alt) }, uB: { value: tarde ? .95 : 1.05 } }, vertexShader: 'varying vec3 vP;void main(){vP=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}', fragmentShader: SH('uniform sampler2D tF;uniform vec4 uV;uniform float uB,uTarde;varying vec3 vP;float U(float a){float u=((a/uV.y)+uV.x+55.)/110.;return 1.-abs(mod(u,2.)-1.);}void main(){float az=degrees(atan(vP.x,-vP.z)),el=degrees(atan(vP.y,850.));float v=(el/uV.y-uV.z)/uV.w;if(v>.995)discard;v=max(v,.004);vec4 t=textureLod(tF,vec2(U(az),v),0.);float w=smoothstep(158.,180.,abs(az))*.5;if(w>0.)t=mix(t,textureLod(tF,vec2(U(az-sign(az)*360.),v),0.),w);vec3 c=t.rgb;float l=max(c.r,max(c.g,c.b));c*=uB*(1.+(1.-uTarde)*smoothstep(.45,.95,l)*2.2);gl_FragColor=vec4(c,t.a);}') });
    const o = new THREE.Mesh(ge, m); o.renderOrder = -5; o.frustumCulled = false; return o;
  };
  const vecindario = (tarde, barrio) => {
    const ge = new THREE.RingGeometry(barrio ? 60 : 84, 870, 72, 8); ge.rotateX(-Math.PI / 2);
    const m = new THREE.ShaderMaterial({ uniforms: { ...U, tB: { value: T.ba } }, vertexShader: 'varying vec3 w;void main(){w=position+vec3(0.,-.25,0.);gl_Position=projectionMatrix*viewMatrix*vec4(w,1.);}', fragmentShader: SH(`uniform sampler2D tB;uniform float uTarde;varying vec3 w;${NIEBLA}float h(vec2 p){return fract(sin(dot(p,vec2(41.3,289.1)))*4375.8);}
      void main(){vec2 p=w.xz;p+=vec2(sin(p.y*.011),cos(p.x*.009))*9.;float D=length(w-cameraPosition);float n=clamp((texture2D(tB,p*.013).g-.1756)*16.,-1.,1.),k=clamp((texture2D(tB,p*.05).g-.1756)*15.,-1.,1.);
        vec2 B=vec2(74.,52.);vec2 c=p/B;vec2 ic=floor(c);vec2 f=fract(c)*B;float e=.25+D*.004;float calle=max(1.-smoothstep(7.-e,7.+e,f.x),1.-smoothstep(6.-e,6.+e,f.y));
        vec2 L=vec2(13.4,15.33);vec2 q=(f-vec2(7.,6.))/L;vec2 iq=floor(q)+ic*vec2(5.,3.);vec2 z=fract(q)*L;float r1=h(iq),r2=h(iq+3.7),r3=h(iq+9.1);vec2 a0=vec2(.9+r2*1.4,1.+r3*3.2),a1=L-vec2(.6+r1,1.+r2*2.4);vec2 s0=smoothstep(a0-e,a0+e,z)*(1.-smoothstep(a1-e,a1+e,z));float te=s0.x*s0.y*step(.09,r3);
        vec3 tc=r1<.40?vec3(.43,.43,.42):r1<.58?vec3(.33,.20,.14):r1<.76?vec3(.52,.49,.43):r1<.85?vec3(.17,.29,.42):r1<.93?vec3(.42,.15,.11):vec3(.23,.37,.28);tc*=(z.y>(a0.y+a1.y)*.5?1.08:.80)*(.9+.12*k);if(r1<.58)tc*=.95+.06*sin(z.x*9.)*exp(-D*.02);
        vec3 pa=mix(vec3(.23,.17,.10),vec3(.13,.19,.07),smoothstep(-.3,.4,k));float so=smoothstep(a1.x-e,a1.x+e,z.x)*(1.-smoothstep(a1.x+1.2,a1.x+2.6+e,z.x))*s0.y;pa*=1.-so*.5;
        vec3 a=mix(pa,tc,te);float ar=smoothstep(.10,.34,n*.8+k*.45-te*.25-calle*.5);a=mix(a,vec3(.055,.105,.035)*(1.1+k*.9),ar);a=mix(a,vec3(.20,.195,.19)*(.95+.1*k),calle*(1.-ar));
        a=mix(a,vec3(.150,.172,.105)*(.9+.35*n),smoothstep(240.,640.,D)*.9);
        if(uTarde>.5)a*=vec3(1.45,1.22,.98);else{vec2 g=vec2(f.x-3.5,f.y-3.);float d1=min(length(vec2(g.x,fract(f.y/26.)*26.-13.)),length(vec2(g.y,fract(f.x/24.67)*24.67-12.3)));vec3 lu=mix(vec3(1.,.60,.27),vec3(.86,.93,1.),step(.6,h(ic+2.2)));a=a*vec3(.034,.042,.070)+a*lu*exp(-d1*d1/70.)*.55+lu*exp(-d1*d1/.5)*2.4*exp(-D*.0016);float v=step(.80,h(floor(p/3.1)+5.));a+=vec3(1.,.66,.32)*v*(1.-calle)*(1.-ar)*.16*step(length(fract(p/3.1)-.5),.17);}
        gl_FragColor=vec4(niebla(a,D*1.5),1.);}`) });
    const o = new THREE.Mesh(ge, m); o.frustumCulled = false; return o;
  };
  const cieloMat = () => new THREE.ShaderMaterial({ side: THREE.BackSide, depthWrite: false, uniforms: { ...U, tN: { value: T.nu }, uA: { value: new THREE.Color() }, uB: { value: new THREE.Color() }, uH: { value: new THREE.Color() }, uSol: { value: V(-.8, .2, .3).normalize() } }, vertexShader: 'varying vec3 d;void main(){d=normalize(position);gl_Position=projectionMatrix*viewMatrix*vec4(position+cameraPosition,1.);}', fragmentShader: SH(`uniform sampler2D tN;uniform vec3 uA,uB,uH,uSol;uniform float uTarde,time;varying vec3 d;float h(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5);}
      void main(){vec3 v=normalize(d);float y=max(v.y,0.);vec3 c=mix(uB,uA,1.-exp(-y*4.2));c=mix(c,uH,exp(-y*13.));
        if(uTarde<.5){vec2 q=vec2(atan(v.x,v.z)*90.,v.y*140.);vec2 i=floor(q);float s=h(i);if(s>.9935){float r=length(fract(q)-.5);c+=vec3(.7,.8,1.)*smoothstep(.22,.0,r)*(s-.9935)*150.*(.6+.4*sin(time*3.+s*900.))*smoothstep(.12,.35,v.y);}}
        else{float g=max(dot(v,uSol),0.);c+=vec3(1.,.62,.32)*pow(g,18.)*.5;}
        float el=asin(clamp(v.y,-1.,1.))/1.0472;vec4 n=textureLod(tN,vec2(fract(atan(v.x,-v.z)/6.28318+.5),clamp(el,.002,1.)),0.);float a=n.a*smoothstep(0.,.05,v.y);vec3 nc=uTarde>.5?mix(vec3(.50,.40,.44),vec3(1.25,.93,.66),n.r)*1.0:mix(vec3(.030,.036,.066),vec3(.175,.135,.135),n.r*.9)*(1.+.9*exp(-y*5.));c=mix(c,nc,a*(uTarde>.5?.92:.8));gl_FragColor=vec4(c,1.);}`) });

  /* Pizarra electrónica */
  Est.pizarra = f => { if (!piz) return; const x = piz.image.getContext('2d'); x.save(); f(x, 1024, 512); x.restore(); piz.needsUpdate = true; };

  // Monta el estadio pedido. col: colores del público según el lado
  Est.montar = async (n, tarde, col) => {
    const [inf, ab] = await Est.traer(n); const kf = inf.fondo + (tarde ? '_tarde' : '_noche'); 
    const [luz, fo, nu] = await Promise.all([Carga.tex(`datos/luz_${n}_${tarde ? 'tarde' : 'noche'}.webp`, { mip: true }), Carga.tex(`datos/fondo_${kf}.webp`, { srgb: 1 }), T.nu || Carga.tex('datos/nubes.webp')]); T.nu = nu; nu.wrapS = THREE.RepeatWrapping;
    if (g) { Mo.S.remove(g); g.traverse(o => { o.geometry?.dispose(); if (o.material) { for (const k of ['tF', 'tLu']) o.material.uniforms?.[k]?.value?.dispose?.(); o.material.dispose(); } }); }
    g = new THREE.Group(); info = Est.info = inf; Est.nombre = n; Est.tarde = !!tarde; Mo.S.add(g); U.uTarde.value = tarde ? 1 : 0;
    const L = tarde ? { ne: '#c9a58a', nd: .00055, A: '#2c5f9e', B: '#8fb0c8', H: '#f0c49a' } : { ne: '#141a30', nd: .00075, A: '#050912', B: '#142040', H: '#3a3550' }; U.uNe.value.set(L.ne); U.uNd.value = L.nd;
    g.add(terreno(inf, luz, n === 'barrio')); g.add(gradas(inf, ab)); g.add(publico(inf, ab, col)); g.add(plantas(inf.palmas)); if (!tarde && inf.luces) g.add(halos(inf.luces)); g.add(fondo(inf, fo, tarde)); g.add(vecindario(tarde, n === 'barrio'));
    if (!cielo) { cielo = new THREE.Mesh(new THREE.SphereGeometry(1000, 32, 20), cieloMat()); cielo.renderOrder = -10; cielo.frustumCulled = false; Mo.S.add(cielo); } const cu = cielo.material.uniforms; cu.tN.value = nu; cu.uA.value.set(L.A); cu.uB.value.set(L.B); cu.uH.value.set(L.H);
    // bases, plato y goma
    const bl = new THREE.MeshStandardMaterial({ color: '#f1efe8', roughness: .55 }); for (let i = 1; i < 4; i++) { const b = new THREE.Mesh(new THREE.BoxGeometry(.46, .09, .46), bl); b.position.set(BASES[i].x, .045, BASES[i].z); b.rotation.y = Math.PI / 4; b.receiveShadow = b.castShadow = true; g.add(b); }
    const hp = new THREE.Shape(); hp.moveTo(-.216, .216); hp.lineTo(.216, .216); hp.lineTo(.216, 0); hp.lineTo(0, -.216); hp.lineTo(-.216, 0); const pl = new THREE.Mesh(new THREE.ShapeGeometry(hp), bl); pl.rotation.x = -Math.PI / 2; pl.position.y = .012; pl.receiveShadow = true; g.add(pl);
    const go = new THREE.Mesh(new THREE.BoxGeometry(.61, .03, .15), bl); go.position.set(0, n === 'barrio' ? .10 : .262, -18.44); go.receiveShadow = true; g.add(go);
    // pantalla
    piz = null; if (inf.piz) { const c = document.createElement('canvas'); c.width = 1024; c.height = 512; piz = new THREE.CanvasTexture(c); piz.colorSpace = THREE.SRGBColorSpace; piz.generateMipmaps = true; const p = inf.piz, m = new THREE.ShaderMaterial({ uniforms: { ...U, t: { value: piz } }, vertexShader: 'varying vec2 u;varying float d;void main(){u=uv;vec4 w=modelMatrix*vec4(position,1.);d=length(w.xyz-cameraPosition);gl_Position=projectionMatrix*viewMatrix*w;}', fragmentShader: SH('uniform sampler2D t;uniform float uTarde;varying vec2 u;varying float d;void main(){vec2 q=u*vec2(256.,128.);vec2 f=fract(q)-.5;float k=smoothstep(.55,.2,length(f));float a=clamp(fwidth(q.x)*1.4,0.,1.);vec3 c=texture2D(t,u).rgb;gl_FragColor=vec4(c*mix(k*1.5,.92,a)*mix(1.55,1.0,uTarde)+.006,1.);}') }); const o = new THREE.Mesh(new THREE.PlaneGeometry(p.w, p.h), m); o.position.set(...p.c); o.rotation.y = p.ry; g.add(o);
      const r = inf.rot, tr = lienzo(1024, 128, (x, w, h) => { x.fillStyle = inf.col[0]; x.fillRect(0, 0, w, h); x.fillStyle = inf.col[0].toLowerCase() === '#f0b81c' ? '#17171a' : '#fff'; x.font = '800 86px "Saira Condensed","Arial Narrow",sans-serif'; x.textAlign = 'center'; x.textBaseline = 'middle'; x.fillText(PARQUES[n].n.toUpperCase(), w / 2, h / 2 + 5, w - 60); }), ro = new THREE.Mesh(new THREE.PlaneGeometry(r.w, r.h), new THREE.MeshBasicMaterial({ map: tr, fog: false })); ro.material.color.setScalar(tarde ? .8 : .95); ro.position.set(...r.c); ro.rotation.y = r.ry; g.add(ro);
      Est.bandera(g, inf.asta[0], 'rd'); Est.bandera(g, inf.asta[1], col.izq); Est.pizarra((x, w, h) => { x.fillStyle = '#060a14'; x.fillRect(0, 0, w, h); }); }
    // luces para los peloteros, en la misma medida que la luz horneada
    luces.forEach(l => { Mo.S.remove(l); l.target && Mo.S.remove(l.target); l.dispose?.(); }); luces = []; const dir = (c, i, x, y, z, som) => { const l = new THREE.DirectionalLight(c, i); l.userData.d = V(x, y, z).normalize(); l.castShadow = !!som; if (som) { l.shadow.mapSize.set(Mo.calidad > 1 ? 2048 : 1024, Mo.calidad > 1 ? 2048 : 1024); l.shadow.bias = -.0005; l.shadow.normalBias = .03; l.shadow.radius = tarde ? 2 : 3; } Mo.S.add(l, l.target); luces.push(l); return l; };
    if (tarde) { dir('#ffd9a8', 5.4, -.80, .57, .15, 1); dir('#a9c6ff', .75, .6, .7, .5); amb = new THREE.HemisphereLight('#9dbdf2', '#8a5a34', 1.7); } else { dir('#fff6e6', 2.5, -.62, .80, .52, 1); dir('#f3f6ff', 1.7, .70, .78, .38, Mo.calidad > 1); dir('#eaf0ff', 1.25, .45, .80, -.62); dir('#fff1dc', 1.05, -.55, .78, -.55); amb = new THREE.HemisphereLight('#8fa3cc', '#5a4a30', .85); } Mo.S.add(amb); luces.push(amb);
    let E = 0; for (const l of luces) if (l.userData.d) E += l.intensity * l.userData.d.y; E += amb.intensity * .9; U.uE.value = E / Math.PI; Est.E = E / Math.PI;
    // reflejos: un estadio en miniatura
    const e = new THREE.Scene(); e.background = new THREE.Color(tarde ? '#7f9fc4' : '#0b1020'); const pon = (w, h, x, y, z, c, k) => { const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, .3), new THREE.MeshBasicMaterial({ color: new THREE.Color(c).multiplyScalar(k) })); m.position.set(x, y, z); m.lookAt(0, 0, 0); e.add(m); }; if (tarde) { pon(1.6, 1.6, -8, 5.7, 1.5, '#ffd9a0', 40); pon(30, 2.4, 0, .6, -10, '#c08a60', .8); } else { [[-7, 7, 6], [7, 7, 5], [6, 7, -7], [-6, 7, -7], [0, 7.5, 9]].forEach(p => pon(2.4, 1.5, ...p, '#fff4e0', 16)); pon(30, 2.2, 0, .6, -10, '#3a3f52', .8); pon(30, 3, 0, 1.2, 10, '#4a4648', .9); } const su = new THREE.Mesh(new THREE.BoxGeometry(40, .1, 40), new THREE.MeshBasicMaterial({ color: new THREE.Color(tarde ? '#6a4a2a' : '#4a3520') })); su.position.y = -1.6; e.add(su); Est.pm = Est.pm || new THREE.PMREMGenerator(Mo.R); Mo.S.environment?.dispose?.(); Est.env?.dispose(); Est.env = Est.pm.fromScene(e, .02); Mo.S.environment = Est.env.texture;
    const f = Mo.final.uniforms; f.ex.value = tarde ? .92 : 1.0; f.bl.value = tarde ? .28 : .55; f.des.value = tarde ? 1.06 : 1.1; f.som.value.set(...(tarde ? [.96, .99, 1.06] : [.92, .99, 1.12])); f.luz.value.set(...(tarde ? [1.05, 1, .92] : [1.02, 1, .97]));
    Est.foco(V(0, 0, -8), 14); return inf;
  };
  Est.foco = (p, r) => { for (const l of luces) if (l.userData.d) { l.target.position.copy(p); l.position.copy(p).addScaledVector(l.userData.d, 60); if (l.castShadow) { const s = l.shadow.camera; if (s.right !== r) { s.left = -r; s.right = r; s.top = r; s.bottom = -r; s.near = 20; s.far = 110; s.updateProjectionMatrix(); l.shadow.normalBias = clamp(r * .0034, .006, .035); l.shadow.bias = -.00012 - r * .00004; } } } };
  Est.bandera = (g, p, cual) => { const t = lienzo(256, 160, (x, w, h) => { if (cual === 'rd') { x.fillStyle = '#fff'; x.fillRect(0, 0, w, h); x.fillStyle = '#0b2f82'; x.fillRect(0, 0, w * .43, h * .41); x.fillRect(w * .57, h * .59, w * .43, h * .41); x.fillStyle = '#cf1226'; x.fillRect(w * .57, 0, w * .43, h * .41); x.fillRect(0, h * .59, w * .43, h * .41); x.fillStyle = '#1f6a35'; x.beginPath(); x.arc(w / 2, h / 2, 9, 0, 7); x.fill(); x.fillStyle = '#0b2f82'; x.fillRect(w / 2 - 5, h / 2 - 5, 10, 10); } else { x.fillStyle = cual; x.fillRect(0, 0, w, h); x.fillStyle = '#fff'; x.fillRect(0, h * .42, w, h * .16); } }); const m = new THREE.ShaderMaterial({ side: THREE.DoubleSide, uniforms: { ...U, t: { value: t } }, vertexShader: 'uniform float time;varying vec2 u;varying float s;void main(){u=uv;vec3 p=position;float k=uv.x;p.z+=sin(uv.x*7.-time*5.)*.35*k;p.y+=sin(uv.x*5.-time*4.)*.12*k;s=.8+.25*cos(uv.x*7.-time*5.)*k;gl_Position=projectionMatrix*modelViewMatrix*vec4(p,1.);}', fragmentShader: SH('uniform sampler2D t;uniform float uE;varying vec2 u;varying float s;void main(){gl_FragColor=vec4(texture2D(t,u).rgb*s*uE*.62,1.);}') }); const o = new THREE.Mesh(new THREE.PlaneGeometry(4.2, 2.6, 14, 1), m); o.position.set(p[0] + 2.1, p[1] + 4.0, p[2]); g.add(o); };
  Est.tick = dt => { Est.animo = Math.max(0, Est.animo - dt * .16); U.uAnimo.value = clamp(Est.animo); };
  Est.radio = ang => { const a = ang / RAD + 180, i = Math.floor(a), f = a - i, r = info.r; return lerp(r[((i % 360) + 360) % 360], r[(((i + 1) % 360) + 360) % 360], f); };
  Est.muro = () => info.muro;
}
const polar = (ang, r, y = 0) => V(Math.sin(ang) * r, y, -Math.cos(ang) * r);
