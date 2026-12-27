// Jugadores: cuerpo, uniforme, caras de foto real, movimiento capturado y manos que de verdad agarran la bola.
const Jug = { listo: false, ES: 1.045, rim: { value: new THREE.Color(.30, .34, .42) }, amb: { value: 1 } }; // rim: la luz que les pega por detrás; amb: cuánta luz de ambiente hay
{
  let D, buf, A, abuf, nb, BI, ORD = []; const geos = {}, T = {}, HD = {}, d = 'datos/';
  const C3 = c => new THREE.Color(c), lin3 = a => new THREE.Vector3(a[0], a[1], a[2]);
  Jug.T = T;
  Jug.cargar = async () => {
    const lista = [Carga.json(d + 'jug.json'), Carga.bin(d + 'jug.geo.json'), Carga.json(d + 'clips.json'), Carga.bin(d + 'clips.geo.json'), Carga.tex(d + 'uni_n.webp', { an: 8 }), Carga.tex(d + 'uni_c.webp', { an: 8 }), Carga.tex(d + 'ojo.webp', { srgb: 1 }), Carga.tex(d + 'barbas.webp'), Carga.tex(d + 'caras.webp', { srgb: 1, an: 4 }), Carga.tex(d + 'cara1n.webp'), Carga.tex(d + 'tatuajes.webp', { an: 4 })];
    const le = letras(); [D, buf, A, abuf, T.n, T.c, T.ojo, T.bar, T.caras, T.cn, T.tat] = await Promise.all(lista); await le;
    const I = Jug.info = D._; nb = I.h.length; BI = Jug.BI = Object.fromEntries(I.h.map((h, i) => [h, i])); const falta = new Set(I.h.keys()); while (falta.size) for (const i of falta) if (I.p[i] < 0 || !falta.has(I.p[i])) { ORD.push(i); falta.delete(i); }
    prepara(); Jug.clips = A; Jug.listo = true;
  };
  Jug.cara = i => HD[i] ||= Promise.all([Carga.json(`${d}cab${i}.json`), Carga.bin(`${d}cab${i}.geo.json`), Carga.tex(`${d}cara${i}.webp`, { srgb: 1, an: 8 }), Carga.tex(`${d}cara${i}n.webp`, { an: 8 })]).then(([j, b, c, n]) => HD[i].ok = { g: arma(j, b), c, n }).catch(e => { delete HD[i]; throw e; });
  const arma = (m, b) => {
    const g = new THREE.BufferGeometry(), c = m.nv, p = new Int16Array(b, m.p, c * 4), fp = new Float32Array(c * 3), n4 = new Int8Array(b, m.n, c * 4), n3 = new Int8Array(c * 3), nu = new Uint16Array(b, m.uv, c * 2), fu = new Float32Array(c * 2);
    for (let i = 0; i < c; i++) for (let j = 0; j < 3; j++) { fp[i * 3 + j] = p[i * 4 + j] / 32767 * m.e; n3[i * 3 + j] = n4[i * 4 + j]; } for (let i = 0; i < c * 2; i++) fu[i] = nu[i] / 32768;
    { // los puntos repetidos en las costuras comparten la misma normal: si no, al engordar el músculo se abría una rendija en el hombro
      const M_ = new Map(), S = new Float32Array(c * 3), D_ = new Int32Array(c); for (let i = 0; i < c; i++) { const k = (p[i * 4] + 32768) * 4294967296 + (p[i * 4 + 1] + 32768) * 65536 + p[i * 4 + 2] + 32768; const q = M_.get(k); let d = i; if (q !== undefined) { for (const j of q) if (n3[j * 3] * n3[i * 3] + n3[j * 3 + 1] * n3[i * 3 + 1] + n3[j * 3 + 2] * n3[i * 3 + 2] > 6500) { d = j; break; } if (d === i) q.push(i); } else M_.set(k, [i]); D_[i] = d; for (let j = 0; j < 3; j++) S[d * 3 + j] += n3[i * 3 + j]; }
      for (let i = 0; i < c; i++) { const d = D_[i] * 3, l = 127 / (Math.hypot(S[d], S[d + 1], S[d + 2]) || 1); for (let j = 0; j < 3; j++) n3[i * 3 + j] = Math.round(S[d + j] * l); } }
    g.setAttribute('position', new THREE.BufferAttribute(fp, 3)); g.setAttribute('normal', new THREE.BufferAttribute(n3, 3, true)); g.setAttribute('uv', new THREE.BufferAttribute(fu, 2));
    g.setAttribute('skinIndex', new THREE.BufferAttribute(new Uint8Array(b, m.j, c * 4), 4)); g.setAttribute('skinWeight', new THREE.BufferAttribute(new Uint8Array(b, m.w, c * 4), 4, true)); g.setAttribute('aZ', new THREE.BufferAttribute(new Uint8Array(b, m.z, c * 2), 2));
    if (m.g !== undefined) for (let k = 0; k < 3; k++) g.setAttribute('aG' + k, new THREE.BufferAttribute(new Int8Array(b, m.g + k * c * 4, c * 4), 4, true));
    g.setIndex(new THREE.BufferAttribute(new Uint16Array(b, m.i, m.nt * 3), 1)); g.computeBoundingSphere(); g.boundingSphere.radius = 1.7; g.boundingSphere.center.set(0, 1, 0); return g;
  };
  const geo = n => geos[n] ||= arma(D[n], buf); Jug.geo = geo;

  /* ---------- Un solo material pinta todo: cada vértice dice de qué está hecho ---------- */
  const VS = `#include <common>
attribute vec2 aZ;attribute vec3 aG0,aG1,aG2;varying vec3 vB;varying vec3 vBn;varying vec2 vZ;varying vec2 vU;uniform float uGor2,uFue,uLar;uniform vec3 uGes,uVue;`;
  const VB = `#include <begin_vertex>
vB=position;vBn=normal;vZ=vec2(aZ.x,aZ.y/255.);vU=uv;
transformed+=(aG0*uGes.x+aG1*uGes.y+aG2*uGes.z)*.03;
{float ax=abs(position.x),y=position.y;float br=smoothstep(.20,.26,ax)*smoothstep(.62,.50,ax)*step(1.05,y);
 if(aZ.x<.5){transformed+=normal*(uFue*1.05*br);if(y<.80&&ax<.24)transformed+=normal*(uFue*.55*smoothstep(.10,.30,y)+uLar*(.010+.012*smoothstep(.45,.20,y))+(uLar<.5&&y<UMED?.0032:0.));}
 if(aZ.x<.5&&ax<.24&&y>.53&&y<1.02&&uLar<.5)transformed-=normal*.026*smoothstep(.55,.66,y);
 if(aZ.x>.5&&aZ.x<1.5){float bar=exp(-pow((y-1.12)/.13,2.))*smoothstep(-.04,.10,position.z);transformed+=normal*(uFue*.55*smoothstep(1.12,1.36,y)+uGor2*(.3+1.2*bar)*smoothstep(1.46,1.30,y));}
 if(aZ.x>1.5&&aZ.x<2.5)transformed+=normal*uGor2*.8*smoothstep(.72,.98,y);}`;
  // la tela se queda atrás cuando el cuerpo arranca o brinca
  const VK = `#include <skinning_vertex>
if(aZ.x>.5&&aZ.x<2.5){float k=aZ.x>1.5?smoothstep(1.00,.60,position.y):smoothstep(1.30,1.10,position.y)*smoothstep(1.02,1.08,position.y)*.55;transformed+=uVue*k;}`;
  const FC = `#include <common>
varying vec3 vB;varying vec3 vBn;varying vec2 vZ;varying vec2 vU;uniform sampler2D tN,tC,tCar,tCarN,tBar,tOjo,tTx,tTat;
uniform vec4 uCaja,uDis,uTat;uniform vec3 uTin,uTinB,uTinT,uBar,uPelo,uCam,uLad,uRib,uRi2,uPan,uPla,uZap,uZa2,uSue,uCal,uCin,uOj,uMan,uManC,uMal,uMalC,uInC,uMun;uniform float uInt,uPico,uLar,uMang,uSurco,uSudor,uAmb;uniform vec3 uRim;
float hs(vec3 p){return fract(sin(dot(floor(p),vec3(12.99,78.23,37.72)))*43758.5);}
float nz(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(hs(i),hs(i+vec3(1,0,0)),f.x),mix(hs(i+vec3(0,1,0)),hs(i+vec3(1,1,0)),f.x),f.y),mix(mix(hs(i+vec3(0,0,1)),hs(i+vec3(1,0,1)),f.x),mix(hs(i+vec3(0,1,1)),hs(i+vec3(1,1,1)),f.x),f.y),f.z);}
float linea(float d,float w){float f=fwidth(d)+1e-5;return 1.-smoothstep(w-f,w+f,abs(d));}
float dentro(float d){float f=fwidth(d)+1e-5;return smoothstep(-f,f,d);}
float estrella(vec2 p,float r){float a=atan(p.x,p.y),l=length(p);float k=6.28318/5.;a=abs(mod(a+k*.5,k)-k*.5);vec2 q=l*vec2(sin(a),cos(a));vec2 A=vec2(0.,r),B=.40*r*vec2(sin(k*.5),cos(k*.5));vec2 e=B-A,w=q-A;float s=e.x*w.y-e.y*w.x;float h=clamp(dot(w,e)/dot(e,e),0.,1.);return length(w-e*h)*(s<0.?-1.:1.);}
// escote: positivo = piel, en metros
float escote(vec3 q){float x=abs(q.x),k=pow(x/.086,2.3);float yf=mix(1.412+.10*k+.10*x,1.400+1.18*x,uPico),yb=1.480+.045*k;float f=smoothstep(-.030,0.,q.z);float s=mix(1.,mix(2.67*pow(x/.086,1.3)+.1,1.18,uPico),f);return (q.y-mix(yb,yf,f))/sqrt(1.+s*s);}
// dibujo del uniforme. p.x: distancia a la costura del lado, p.y: altura, lado: qué tan de lado está
vec3 dibujo(vec3 c,vec2 p,float lado,bool sh,float hilo){int t=int(uDis.x+.5);vec3 la=sh?uPla:uLad;
 if(t==1||t==6){float w=uDis.y+(sh?.010:0.)+(t==6?.030*sin(p.y*9.+1.):.020*smoothstep(1.30,1.05,p.y)*(sh?0.:1.));float e=w-abs(p.x);c=mix(c,la,dentro(e)*lado);c=mix(c,uRib,linea(e,uDis.z)*lado);}
 else if(t==2){c=mix(c,uRi2,linea((fract(hilo/uDis.y)-.5)*uDis.y,uDis.z)*.95);float e=.034-abs(p.x);c=mix(c,la,dentro(e)*lado);c=mix(c,uRib,linea(e,.0035)*lado);}
 else if(t==3){float y=p.y;if(!sh){c=mix(c,uRib,linea(y-1.352,.0040));c=mix(c,uRib,linea(y-1.304,.0040)*step(.5,uDis.w));}float e=.030-abs(p.x)-.012*sin(y*7.);c=mix(c,uRib,linea(e,.0036)*lado);}
 else if(t==4){float y=mod(p.y,.112)-.056;float r=.046;vec2 q=vec2(p.x-.030,y);float e=estrella(q,r);float on=lado*step(uDis.w*vB.x,0.);c=mix(c,la,(1.-smoothstep(-.0012,.0012,abs(e+.0055)-.0055))*on);float e2=estrella(q,r*.52);c=mix(c,uRi2,(1.-smoothstep(-.0012,.0012,abs(e2+.0028)-.0028))*on);}
 else if(t==5){float g=smoothstep(sh?1.05:1.42,sh?.62:1.02,p.y);float dt=step(.5,fract(p.y*52.+floor(hilo*48.)*.5));c=mix(c,la,sh?1.:clamp(g*1.15,0.,1.));}
 else if(t==7){float e=abs(vB.x*.80*sign(vBn.z)+(p.y-(sh?.80:1.24))*1.)-uDis.y;c=mix(c,la,dentro(-e));c=mix(c,uRib,linea(e,uDis.z));}
 return c;}
float gRug,gMet,gTela,gPiel,gCav,gFor;vec2 gN,gRel;`;
  const FM = `{
int z=int(vZ.x+.5);vec3 c=vec3(.8);gRug=.8;gMet=0.;gTela=0.;gPiel=0.;gCav=1.;gFor=0.;gN=vec2(0.);gRel=vec2(0.);vec3 q=vB/1.045;
if(z==20){vec2 u=uCaja.xy+vU*uCaja.zw;c=texture2D(tCar,u).rgb;float lu=dot(c,vec3(.3,.6,.1));vec3 k=texture2D(tBar,vU).rgb;float b=clamp(dot(k,uBar),0.,1.);
 #ifdef HEROE
 b*=.80+.35*nz(vec3(vU*vec2(620.,300.),1.));
 #endif
 c*=uTin;c=mix(c,uPelo*(.35+1.3*nz(vec3(vU*vec2(420.,190.),3.))),clamp(b,0.,.95));vec3 e=texture2D(tCarN,vU).rgb;gN=e.xy*2.-1.;gFor=1.;gRug=mix(.56,.34,clamp(e.z*1.5,0.,1.));gRug=mix(gRug,.72,b);gPiel=1.-b;gRug-=.12*uSudor*(1.-b);
 {float hl=1.772-1.05*max(0.,.078-q.z);float pe=smoothstep(-.004,.010,q.y-hl)*smoothstep(.30,.10,lu/max(dot(uTin,vec3(.3,.6,.1)),.05));gRug=mix(gRug,.86,pe);gPiel*=1.-pe;c=mix(c,uPelo*(.5+.9*nz(vB*420.)),pe*.65);}}
else if(z==0){c=pow(texture2D(tC,vU).rgb,vec3(2.2))*uTinB;vec3 e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gFor=1.;gCav=e.z;gRug=.50-.11*uSudor;gPiel=1.;float ax=abs(q.x);
 if(q.y>.86){ // brazos: por dónde va del hombro a la muñeca
  vec3 a=vec3(ax,q.yz),S=vec3(.210,1.428,-.025),E=vec3(.416,1.230,-.019),M=vec3(.588,1.046,.081);float t1=dot(a-S,E-S)/.08167,t2=dot(a-E,M-E)/.07344;bool iz=q.x>0.;
  if(uTat.x>0.){vec2 u=vec2(vU.x<.5?(vU.x-.009)/.269:(.991-vU.x)/.269,(vU.y-.012)/.497);float on=iz?step(1.5,mod(uTat.x,4.)):step(.5,mod(uTat.x,2.));float i=texture2D(tTat,vec2((fract(u.x+uTat.z)+uTat.y)*.25,u.y)).r*step(.06,u.y);c*=mix(vec3(1.),vec3(.26,.27,.30),i*on*uTat.w*smoothstep(-.35,.0,t1));}
  float s=0.;vec3 sc=uManC;
  if(uInt>.5){s=dentro(.55-t1)*step(t2,.3);sc=uInC;}
  if(uMang>.5){s=dentro(.62-t1)*step(t2,.3);sc=uCam;}
  float m=iz?uMan.y:uMan.x;if(m>.5){float v=dentro(t1-.30)*dentro(.93-t2);sc=mix(sc,uManC,v);s=max(s,v);}
  float mu=iz?uMun.y:uMun.x;if(mu>.5){float v=dentro(t2-.80)*dentro(.945-t2);sc=mix(sc,uManC,v);s=max(s,v);}
  c=mix(c,sc*(.90+.14*nz(vB*620.)),s);gRug=mix(gRug,.70,s);gPiel*=1.-s;gTela=max(gTela,s);gFor=mix(gFor,.35,s);
 }else{ // piernas
  float s=0.;vec3 sc=uCal;bool iz=q.x>0.;
  if(uLar>.5){s=1.;sc=uPan;gFor=.45;}
  else{float m=iz?uMal.y:uMal.x;if(m>.5){s=1.;sc=uMalC;}else if((iz?uMal.z:0.)>.5||(!iz&&uMal.z<-.5)){float v=dentro(q.y-.40)*dentro(.60-q.y);s=v;sc=uMalC;}
   float v=dentro(UMED/1.045-q.y);sc=mix(sc,uCal*(.93+.10*step(.5,fract(atan(q.x-(iz?.113:-.113),q.z)*14.))),v);s=max(s,v);}
  c=mix(c,sc*(.92+.12*nz(vB*560.)),s);gRug=mix(gRug,.72,s);gPiel*=1.-s;gTela=max(gTela,s);gFor=mix(gFor,min(gFor,.45),s);
 }}
else if(z==1){vec3 k=texture2D(tC,vU).rgb,e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gCav=e.z;gFor=1.;gTela=1.;gRug=.80;float es=escote(q);if(uMang>.5)es=min(es,q.y-1.492);
 float ax=abs(q.x),lado=smoothstep(.095,.115,ax)*smoothstep(1.345,1.305,q.y);c=dibujo(uCam,vec2(q.z+.012,q.y),lado,false,vU.x*T_/2048.*1.48);
 vec2 u;vec4 x=vec4(0.);if(vBn.z<-.02){u=vec2(.5-vB.x/.42,(vB.y-1.105)/.42);if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.)x=texture2D(tTx,vec2(u.x,u.y*.5));}else if(vBn.z>.02){u=vec2(.5+vB.x/.42,(vB.y-1.070)/.42);if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.)x=texture2D(tTx,vec2(u.x,.5+u.y*.5));}
 float rib=max(k.g*step(es,-.02),dentro(es+.0115));if(uMang>.5)rib=dentro(es+.012);c=mix(c,uRib,rib);c=mix(c,x.rgb,x.a*(1.-rib));gRug=mix(gRug,.62,x.a);
 #ifdef HEROE
 if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.){float ob=vBn.z<0.?0.:.5;vec2 e2=vec2(1./700.,0.);vec2 b=vec2(u.x,ob+u.y*.5);float gx=texture2D(tTx,b-e2.xy).a-texture2D(tTx,b+e2.xy).a,gy=texture2D(tTx,b-e2.yx*.5).a-texture2D(tTx,b+e2.yx*.5).a;gRel=vec2(gx*sign(vBn.z),gy)*.45;}
 #endif
 c*=.965+.05*nz(vB*vec3(900.,700.,900.));float su=uSudor*smoothstep(.45,.75,nz(vB*vec3(15.,9.,15.))+.35*smoothstep(1.22,1.40,vB.y));c*=1.-.16*su;
 float p=dentro(es);if(p>0.){vec3 pc=pow(k,vec3(2.2))*uTinT;c=mix(c,pc,p);gRug=mix(gRug,.52-.10*uSudor,p);gPiel=p;gTela=1.-p;}
 gCav*=1.-.45*exp(-pow((es+.001)/.0022,2.));}
else if(z==2){vec3 k=texture2D(tC,vU).rgb,e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gCav=e.z;gFor=1.;gTela=1.;gRug=.80;float ax=abs(q.x);float cx=mix(.0,.100,smoothstep(.98,.80,q.y));float lado=smoothstep(.030,.055,ax-cx);
 c=dibujo(uPan,vec2(q.z-.010,q.y),lado,true,vU.x*T_/2048.*1.35)*(.80+.40*k.r);
 if(uLar<.5){float r=max(dentro(.0095-(q.y-.548))*step(.5,uDis.w>=0.?1.:1.),0.);c=mix(c,uRib,r);
  if(vBn.z>.2&&q.x>0.){vec2 u=vec2((q.x-.045)/.105,(q.y-.575)/.082);if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.){vec4 x=texture2D(tTx,vec2(u.x*.25,.5+u.y*.0996));c=mix(c,x.rgb,x.a);}}}
 float w=dentro(q.y-.972);c=mix(c,mix(uRib,uPan*.75,step(.5,uLar)),w);gCav*=mix(1.,.85+.25*step(.5,fract(vU.x*150.)),w);
 c*=.965+.05*nz(vB*vec3(900.,700.,900.));}
else if(z==17){vec3 e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gCav=e.z;gFor=1.;c=uLar>.5?uPan:uCal;gTela=1.;gRug=.9;}
else if(z==4||z==5){vec3 k=texture2D(tC,vU).rgb,e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gFor=1.;gCav=e.z;vec3 b=mix(uZap,uZa2,clamp(k.b*1.2,0.,1.));b=mix(b,uSue,clamp(k.g*1.5,0.,1.));if(q.y<.030)b=mix(b,uSue,.85);c=mix(vec3(.014),b,smoothstep(.05,.60,k.r+k.g*.5));if(z==5)c=uSue*(.25+k.r*2.2);gRug=z==4?.40:.55;}
else if(z==8){c=texture2D(tOjo,vU).rgb;float h=(vB.y-uOj.y);c*=vec3(.80,.74,.70)*mix(.30,1.,smoothstep(.0085,-.001,h))*mix(.7,1.,smoothstep(-.0105,-.004,h));gRug=.055;}
else if(z==21){c=texture2D(tOjo,vU).rgb*.8;gRug=.3;}
else if(z==16){float n=nz(vB*165.),m=nz(vB*330.+7.);c=uPelo*(.45+.75*n+.35*m);gRug=.88;gRel=vec2(nz(vB*165.+vec3(.35,0.,0.))-n,nz(vB*165.+vec3(0.,.35,0.))-n)*2.6;}
else if(z==18){float s=abs(fract(vU.x*40.)-.5)*2.;float n=nz(vec3(vU.x*420.,vU.y*160.,2.));c=uPelo*(.35+.85*s*(.6+.8*n));gRug=.60;gRel=vec2((fract(vU.x*40.)-.5)*1.1,0.);}
else if(z==15){float h=nz(vec3(vU.x*12.,vU.y*900.,2.));c=uPelo*(.50+.8*h)*(.72+.5*step(.5,fract(vU.x+vU.y*36.)));gRug=.66;}
else if(z==19){c=uCin*(.90+.16*step(.5,fract(vU.x*150.)));gRug=.85;gTela=1.;}
else if(z==14){c=mix(vec3(.010,.012,.018),vec3(.05,.02,.09),pow(1.-abs(vBn.z),2.));gRug=.05;gMet=.55;}
else if(z==24||z==26){c=vec3(.02);gRug=.34;}
if(gTela>.5)c*=.88;diffuseColor.rgb=c;}`;
  const FN = `if(gFor>0.){vec2 g=gN;float zz=sqrt(max(.05,1.-dot(g,g)));normal=normalize(tbn*vec3(g*gFor*normalScale,zz));}\nif(gRel!=vec2(0.)){vec3 dx=dFdx(vB),dy=dFdy(vB);vec3 vx=dFdx(-vViewPosition),vy=dFdy(-vViewPosition);float de=dx.x*dy.y-dy.x*dx.y;if(abs(de)>1e-9){vec3 tx=(vx*dy.y-vy*dx.y)/de,ty=(vy*dx.x-vx*dy.x)/de;normal=normalize(normal+normalize(tx)*gRel.x+normalize(ty)*gRel.y);}}`;
  const FA = `float ao=vZ.y,cv=clamp(1.+(gCav-.8)*(gTela>.5?3.7:2.4),.22,1.12);{float a=mix(1.,ao,gPiel>.5?.88:.80);reflectedLight.indirectDiffuse*=a*cv;reflectedLight.indirectSpecular*=a*a*cv;reflectedLight.directDiffuse*=mix(1.,ao,.34)*mix(1.,cv,.62);reflectedLight.directSpecular*=mix(1.,ao,.5)*min(1.,cv);
float f=pow(1.-saturate(dot(normal,geometryViewDir)),3.);if(gTela>.5)reflectedLight.indirectDiffuse+=diffuseColor.rgb*f*.09;if(gPiel>.5){reflectedLight.indirectDiffuse*=vec3(1.06,.99,.95);reflectedLight.indirectDiffuse+=diffuseColor.rgb*vec3(1.,.40,.22)*f*.07;}
reflectedLight.indirectDiffuse*=uAmb;reflectedLight.indirectSpecular*=uAmb;{float r=1.-saturate(dot(normal,geometryViewDir));vec3 wn=inverseTransformDirection(normal,viewMatrix);reflectedLight.directDiffuse+=uRim*r*r*r*smoothstep(-.35,.80,wn.y)*mix(.4,1.,ao)*(.10+diffuseColor.rgb*(gTela>.5?.9:1.5));}}`;
  // la piel deja pasar un poco de luz roja por el borde de la sombra
  const FL = () => THREE.ShaderChunk.lights_physical_pars_fragment.replace('reflectedLight.directDiffuse += irradiance * BRDF_Lambert( material.diffuseColor );', `if(gPiel>.5){float w=dot(geometryNormal,directLight.direction);vec3 k=vec3(.36,.15,.09);vec3 e=clamp((w+k)/(1.+k),0.,1.);reflectedLight.directDiffuse+=e*e*(1.+.35*(1.-e))*directLight.color*BRDF_Lambert(material.diffuseColor);}else reflectedLight.directDiffuse+=irradiance*BRDF_Lambert(material.diffuseColor);`);
  const TONOS = [[.62, .345, .205], [.47, .235, .125], [.335, .150, .075], [.205, .085, .044], [.120, .050, .029]];
  Jug.tonoDe = i => { const m = Jug.info.caras[i].mejilla; let b = 0, e = 9; TONOS.forEach((t, k) => { const q = Math.abs(Math.log(m[1] / t[1])); if (q < e) { e = q; b = k; } }); return b; };
  const pielDe = o => { const I = Jug.info, F = I.caras[o.cara || 0], m = F.mejilla; let k = [1, 1, 1]; if (o.piel !== undefined && o.piel !== null) { const t = TONOS[clamp(Math.round(o.piel), 0, 4)], n = Jug.tonoDe(o.cara || 0); if (n !== Math.round(o.piel)) k = m.map((x, j) => lerp(1, t[j] / x, .88)); } const cu = m.map((x, j) => lerp(x, F.cuello[j], .35)); return { cara: k, brazo: m.map((x, j) => x * k[j] * .95 / I.brazo[j]), torso: cu.map((x, j) => x * k[j] * .98 / I.torso[j]) }; };
  Jug.material = o => {
    const p = pielDe(o), h = o.tipo === 'heroe', c = o.cara || 0, b = [[0, 0, 0], [0, 0, 1], [0, 1, 0], [1, 0, 0]][o.barba || 0], ds = o.dibujo || [0, 0, 0, 0], v2 = (a, x = 0) => V(a?.[0] || x, a?.[1] || x, a?.[2] || x);
    const u = { tN: { value: T.n }, tC: { value: T.c }, tCar: { value: T.caras }, tCarN: { value: T.cn }, tBar: { value: T.bar }, tOjo: { value: T.ojo }, tTx: { value: o.texto }, tTat: { value: T.tat }, uCaja: { value: new THREE.Vector4((c % 4) / 4, 1 - (Math.floor(c / 4) + 1) / 4, 1 / 4, 1 / 4) },
      uTin: { value: lin3(p.cara) }, uTinB: { value: lin3(p.brazo) }, uTinT: { value: lin3(p.torso) }, uBar: { value: V(...b) }, uPelo: { value: C3(o.pelo || '#120d0b') }, uCam: { value: C3(o.camisa) }, uLad: { value: C3(o.lado || o.camisa) }, uRib: { value: C3(o.ribete) }, uRi2: { value: C3(o.ribete2 || o.ribete) }, uPan: { value: C3(o.pantalon || o.camisa) }, uPla: { value: C3(o.ladoP || o.lado || o.camisa) },
      uDis: { value: new THREE.Vector4(...ds) }, uTat: { value: new THREE.Vector4(...(o.tatuaje || [0, 0, 0, 0])) }, uZap: { value: C3(o.zapato || '#f0f0f0') }, uZa2: { value: C3(o.zapato2 || '#8a8d94') }, uSue: { value: C3(o.suela || '#d8322c') }, uCal: { value: C3(o.media || '#f2f2f2') }, uCin: { value: C3(o.cinta || '#fff') }, uMan: { value: v2(o.mangas) }, uManC: { value: C3(o.mangaC || '#f2f2f2') }, uMun: { value: v2(o.munequeras) }, uMal: { value: v2(o.mallas) }, uMalC: { value: C3(o.mallaC || '#f2f2f2') }, uInC: { value: C3(o.interiorC || '#101114') }, uInt: { value: o.interior ? 1 : 0 },
      uPico: { value: o.pico ?? 1 }, uLar: { value: o.largo ? 1 : 0 }, uMang: { value: o.polo ? 1 : 0 }, uSudor: { value: o.sudor || 0 }, uGor2: { value: o.gordo || 0 }, uFue: { value: o.fuerte ?? .006 }, uOj: { value: V(...Jug.info.ojos[0]) }, uGes: { value: V() }, uVue: { value: V() }, uRim: Jug.rim, uAmb: Jug.amb };
    const m = new THREE.MeshStandardMaterial({ normalMap: T.n, roughness: 1, metalness: 1 }); m.userData.u = u; m.normalScale.set(1.15, 1.15); m.defines = { ...m.defines, T_: '2048.', UMED: (o.mediaAlto ?? .27).toFixed(3) }; if (h) m.defines.HEROE = 1;
    m.onBeforeCompile = s => {
      Object.assign(s.uniforms, u); s.vertexShader = s.vertexShader.replace('#include <common>', VS).replace('#include <begin_vertex>', VB).replace('#include <skinning_vertex>', VK);
      s.fragmentShader = s.fragmentShader.replace('#include <common>', FC).replace('#include <map_fragment>', FM).replace('#include <roughnessmap_fragment>', 'float roughnessFactor=gRug;').replace('#include <metalnessmap_fragment>', 'float metalnessFactor=gMet;').replace('#include <normal_fragment_maps>', FN).replace('#include <aomap_fragment>', FA).replace('#include <lights_physical_pars_fragment>', FL());
      Mo.gancho?.(s);
    };
    m.customProgramCacheKey = () => 'jug1' + (h ? 'h' : '') + m.defines.UMED + (Mo.ganchoK || ''); return m;
  };
  const letras = async () => { try { const L = await Carga.json(d + 'letras.json'); await Promise.all(Object.entries(L).map(async ([n, b]) => { const t = atob(b), u = new Uint8Array(t.length); for (let i = 0; i < u.length; i++) u[i] = t.charCodeAt(i); const f = new FontFace(n, u.buffer); await f.load(); document.fonts.add(f); })); } catch (e) { console.warn('letras', e); } };
  /* Letras del uniforme. 512 = 42 cm de tela. Mitad de arriba: el pecho; de abajo: la espalda */
  Jug.texto = o => lienzo(o.grande ? 1024 : 512, o.grande ? 2048 : 1024, (x, w) => {
    x.setTransform(w / 512, 0, 0, w / 512, 0, 0); x.clearRect(0, 0, 512, 1024); x.textAlign = 'center'; x.textBaseline = 'alphabetic'; const F = o.fuente || 'Graduate', FN_ = o.fuenteNum || F, ne = (n, v) => { if (n in x) x[n] = v; };
    const letra = (t, px, X, Y, max, { f = F, gor = .06, bor = 0, col = o.letra, cb = o.borde, esp = 0, arco = 0, incl = 0 } = {}) => {
      x.font = `${px}px "${f}","Anton",sans-serif`; ne('letterSpacing', '0px'); const an = [...t].map(c => x.measureText(c).width + esp), W = an.reduce((a, b) => a + b, -esp), k = Math.min(1, max / W); x.lineJoin = 'miter'; x.miterLimit = 2.5;
      for (const pa of bor && cb ? [1, 0] : [0]) { let u = -W / 2; [...t].forEach((c, i) => { const cx = u + (an[i] - esp) / 2; u += an[i]; x.save(); x.translate(X, Y); x.scale(k, k > .7 ? 1 : (k + .3)); if (arco) { const a = cx / arco; x.translate(arco * Math.sin(a), arco * (1 - Math.cos(a))); x.rotate(a); } else x.translate(cx, 0); x.transform(1, 0, incl, 1, 0, 0); x.lineWidth = px * gor + (pa ? px * bor * 2 : 0); x.strokeStyle = pa ? cb : col; x.fillStyle = col; x.strokeText(c, 0, 0); if (!pa) x.fillText(c, 0, 0); x.restore(); }); }
    };
    const est = (X, Y, r, c) => { x.fillStyle = c; x.beginPath(); for (let i = 0; i < 10; i++) { const a = -Math.PI / 2 + i * Math.PI / 5, q = i % 2 ? r * .42 : r; x[i ? 'lineTo' : 'moveTo'](X + Math.cos(a) * q, Y + Math.sin(a) * q); } x.fill(); };
    const P = (o.pecho || '').toUpperCase().split('|'), n = String(o.num ?? '');
    // pecho
    if (o.arte === 'estrellas') { for (let i = -4; i <= 4; i++) est(256 + i * 34, 166, 12, o.letra); letra(P[0], 62, 256, 252, 262, { bor: .03, esp: 1 }); letra(P[1] || '', 104, 256, 352, 262, { bor: .03, esp: 2 }); if (n) letra(n, 44, 172, 122, 60, { f: FN_ }); }
    else if (P.length > 1) { letra(P[0], 44, 256, 208, 270, { bor: o.borde ? .06 : 0, esp: 2 }); letra(P[1], 66, 256, 270, 300, { bor: o.borde ? .06 : 0, esp: 2, arco: o.arco || 0 }); if (n) letra(n, 130, 256, 402, 180, { f: FN_, bor: .05, col: o.numC || o.letra, cb: o.numB ?? o.borde }); }
    else if (P[0]) { letra(P[0], o.px || 92, 256, o.arco ? 206 : 220, 352, { gor: .03, bor: o.borde ? .045 : 0, esp: 4, arco: o.arco || 0, incl: o.incl || 0 }); if (n) letra(n, 172, 256, 388, 210, { f: FN_, gor: .03, bor: .045, col: o.numC || o.letra, cb: o.numB ?? o.borde }); }
    else if (n) letra(n, 170, 256, 340, 220, { f: FN_, bor: .05 });
    // espalda
    x.save(); x.translate(0, 512); const e = (o.apellido || '').toUpperCase(); if (e) letra(e, 46, 256, 124, 310, { f: o.fuenteAp || 'Anton', gor: .01, esp: 3 }); if (n) letra(n, 322, 256, 402, 330, { f: FN_, bor: .035, gor: .05, col: o.numC || o.letra, cb: o.numB ?? o.borde, esp: 4 }); x.restore();
    // el escudo del pantalón: 128x102 en la esquina de abajo del pecho
    x.clearRect(0, 410, 130, 102); if (o.sigla) { x.save(); letra(o.sigla, 56, 64, 484, 112, { bor: .06, col: o.sigC || o.letra, cb: o.sigB ?? o.borde }); x.restore(); }
  });

  /* ---------- Movimiento ---------- */
  const N27 = () => new Float32Array(29 * 4).map((_, i) => i % 4 === 3 ? 1 : 0), nueva = () => ({ q: N27(), p: new Float32Array(3) });
  const clip = n => { const c = A.c[n]; if (!c) throw new Error('movimiento ' + n); if (c.q) return c; const N = c[0], r = A.r?.[n]; return A.c[n] = { q: new Int16Array(abuf, c[2], N * A.b.length * 4), p: new Int16Array(abuf, c[3], N * 3), n: N, f: c[1], d: N / c[1], r: r ? Float32Array.from(r, v => v / 1000) : null }; };
  Jug.dur = n => clip(n).d; Jug.ev = n => A.ev[n]; Jug.vel = n => A.vel[n]; Jug.clip = clip;
  Jug.raiz = (n, t, o) => { const c = clip(n); if (!c.r) { o[0] = o[1] = o[2] = 0; return o; } const f = clamp(t * c.f, 0, c.n - 1.0001), i = Math.floor(f), u = f - i; for (let k = 0; k < 3; k++) o[k] = c.r[i * 3 + k] * (1 - u) + c.r[Math.min(i + 1, c.n - 1) * 3 + k] * u; return o; };
  function muestra(n, t, ciclo, o) {
    const c = clip(n), B = A.b, K = B.length; let f = t * c.f; if (ciclo) { f %= c.n; if (f < 0) f += c.n; } else f = clamp(f, 0, c.n - 1.0001); const i = Math.floor(f), j = ciclo ? (i + 1) % c.n : Math.min(i + 1, c.n - 1), u = f - i, Q = c.q, O = o.q;
    for (let k = 0; k < K; k++) { const a = (i * K + k) * 4, b = (j * K + k) * 4, e = B[k] * 4; let s = Q[a] * Q[b] + Q[a + 1] * Q[b + 1] + Q[a + 2] * Q[b + 2] + Q[a + 3] * Q[b + 3]; const v = s < 0 ? -u : u, w = 1 - u; const x = Q[a] * w + Q[b] * v, y = Q[a + 1] * w + Q[b + 1] * v, z = Q[a + 2] * w + Q[b + 2] * v, r = Q[a + 3] * w + Q[b + 3] * v, l = 1 / Math.sqrt(x * x + y * y + z * z + r * r); O[e] = x * l; O[e + 1] = y * l; O[e + 2] = z * l; O[e + 3] = r * l; }
    for (let m = 0; m < 3; m++) o.p[m] = (c.p[i * 3 + m] * (1 - u) + c.p[j * 3 + m] * u) / 4000; return o;
  }
  // mezcla b sobre a con peso w; m: peso por hueso
  function funde(a, b, w, o, m) {
    const X = a.q, Y = b.q, O = o.q; for (let k = 0; k < 29; k++) { const d = k * 4, v = m ? w * m[k] : w; if (v <= 0) { if (O !== X) { O[d] = X[d]; O[d + 1] = X[d + 1]; O[d + 2] = X[d + 2]; O[d + 3] = X[d + 3]; } continue; } const s = X[d] * Y[d] + X[d + 1] * Y[d + 1] + X[d + 2] * Y[d + 2] + X[d + 3] * Y[d + 3], q = s < 0 ? -v : v, p = 1 - v; const x = X[d] * p + Y[d] * q, y = X[d + 1] * p + Y[d + 1] * q, z = X[d + 2] * p + Y[d + 2] * q, r = X[d + 3] * p + Y[d + 3] * q, l = 1 / Math.sqrt(x * x + y * y + z * z + r * r || 1); O[d] = x * l; O[d + 1] = y * l; O[d + 2] = z * l; O[d + 3] = r * l; }
    const v = m ? w * m[0] : w; for (let k = 0; k < 3; k++) o.p[k] = a.p[k] + (b.p[k] - a.p[k]) * v; return o;
  }
  const copia = (a, o) => { o.q.set(a.q); o.p.set(a.p); return o; };
  // cuaterniones a mano, sin fabricar objetos
  const qm = (o, i, a, j, b, k) => { const ax = a[j], ay = a[j + 1], az = a[j + 2], aw = a[j + 3], bx = b[k], by = b[k + 1], bz = b[k + 2], bw = b[k + 3]; o[i] = ax * bw + aw * bx + ay * bz - az * by; o[i + 1] = ay * bw + aw * by + az * bx - ax * bz; o[i + 2] = az * bw + aw * bz + ax * by - ay * bx; o[i + 3] = aw * bw - ax * bx - ay * by - az * bz; };
  const qi = (o, a, j) => { o[0] = -a[j]; o[1] = -a[j + 1]; o[2] = -a[j + 2]; o[3] = a[j + 3]; };
  const rv = (o, i, q, j, x, y, z) => { const a = q[j], b = q[j + 1], c = q[j + 2], w = q[j + 3], u = 2 * (b * z - c * y), v = 2 * (c * x - a * z), t = 2 * (a * y - b * x); o[i] = x + w * u + b * t - c * v; o[i + 1] = y + w * v + c * u - a * t; o[i + 2] = z + w * t + a * v - b * u; };
  let OF, ARR, MASK = {}, RB = {};
  // marco: rotación que lleva dos ejes de reposo (a, b) a (A, B)
  const mk3 = (ax, ay, az, bx, by, bz) => { let l = 1 / Math.hypot(ax, ay, az); ax *= l; ay *= l; az *= l; let cx = ay * bz - az * by, cy = az * bx - ax * bz, cz = ax * by - ay * bx; l = 1 / (Math.hypot(cx, cy, cz) || 1); cx *= l; cy *= l; cz *= l; const dx = cy * az - cz * ay, dy = cz * ax - cx * az, dz = cx * ay - cy * ax; return [ax, ay, az, dx, dy, dz, cx, cy, cz]; };
  const m2q = (o, i, A_, B_) => { // q de la matriz M = A * B^T (columnas)
    const a = A_, b = B_; const m = (r, c) => a[r] * b[c] + a[3 + r] * b[3 + c] + a[6 + r] * b[6 + c]; const m00 = m(0, 0), m11 = m(1, 1), m22 = m(2, 2), t = m00 + m11 + m22; let x, y, z, w;
    if (t > 0) { const s = .5 / Math.sqrt(t + 1); w = .25 / s; x = (m(2, 1) - m(1, 2)) * s; y = (m(0, 2) - m(2, 0)) * s; z = (m(1, 0) - m(0, 1)) * s; } else if (m00 > m11 && m00 > m22) { const s = 2 * Math.sqrt(1 + m00 - m11 - m22); w = (m(2, 1) - m(1, 2)) / s; x = .25 * s; y = (m(0, 1) + m(1, 0)) / s; z = (m(0, 2) + m(2, 0)) / s; } else if (m11 > m22) { const s = 2 * Math.sqrt(1 + m11 - m00 - m22); w = (m(0, 2) - m(2, 0)) / s; x = (m(0, 1) + m(1, 0)) / s; y = .25 * s; z = (m(1, 2) + m(2, 1)) / s; } else { const s = 2 * Math.sqrt(1 + m22 - m00 - m11); w = (m(1, 0) - m(0, 1)) / s; x = (m(0, 2) + m(2, 0)) / s; y = (m(1, 2) + m(2, 1)) / s; z = .25 * s; }
    o[i] = x; o[i + 1] = y; o[i + 2] = z; o[i + 3] = w; };
  function prepara() {
    const I = Jug.info, J = I.j; OF = new Float32Array(nb * 3); I.p.forEach((p, i) => { for (let k = 0; k < 3; k++) OF[i * 3 + k] = J[i][k] - (p < 0 ? 0 : J[p][k]); });
    const arr = h => /^(col|cuello|cabeza|clav|brazo|ant|mano|dedos|pulgar)/.test(h); MASK.arriba = Float32Array.from(I.h, h => h === 'col1' ? .55 : arr(h) ? 1 : 0); MASK.abajo = Float32Array.from(I.h, h => h === 'col1' ? .45 : h === 'col2' ? .15 : arr(h) ? 0 : 1); MASK.brazos = Float32Array.from(I.h, h => h === 'col2' ? .35 : /^(clav|brazo|ant|mano|dedos|pulgar)/.test(h) ? 1 : 0); MASK.izq = Float32Array.from(I.h, h => /^(clav|brazo|ant|mano|dedos|pulgar).*L$/.test(h) ? 1 : 0); MASK.der = Float32Array.from(I.h, h => /^(clav|brazo|ant|mano|dedos|pulgar).*R$/.test(h) ? 1 : 0); MASK.tronco = Float32Array.from(I.h, h => h === 'cadera' ? .4 : /^(col|cuello|cabeza)/.test(h) ? 1 : 0);
    const di = (a, b) => J[b].map((x, k) => x - J[a][k]);
    for (const S of 'LR') { const b = BI['brazo' + S], a = BI['ant' + S], m = BI['mano' + S], mu = BI['muslo' + S], pi = BI['pierna' + S], pe = BI['pie' + S], M = I['m' + S]; const u = di(b, a), v = di(a, m), h = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]; const c = M[2].map((y, k) => y * .085 + M[3][k] * .022);
      RB[S] = { b, a, t: BI['antT' + S], m, l1: Math.hypot(...u), l2: Math.hypot(...v), U: mk3(...u, ...cruz(h, u)), V: mk3(...v, ...cruz(h, v)), H: mk3(...M[2], ...M[3]), c, ej: v.map(x => x / Math.hypot(...v)), n: M[3], y: M[2], x: M[1], cl: BI['clav' + S], sg: S === 'L' ? 1 : -1 };
      const p = di(mu, pi), r = di(pi, pe); RB['p' + S] = { mu, pi, pe, pu: BI['punta' + S], l1: Math.hypot(...p), l2: Math.hypot(...r), U: mk3(...p, 0, 0, 1), V: mk3(...r, 0, 0, 1) }; }
  }
  const cruz = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
  const SIN = [['camina', .97], ['trote', 2.6], ['corre', 4.56]], CON = [['driblaC', 1.3], ['trote', 2.6], ['correB', 4.54]];
  const tA = nueva(), tB = nueva(), tC = nueva(), tE = nueva(), tQ = new Float32Array(8), tP = new Float32Array(6), q0 = new THREE.Quaternion(), q1 = new THREE.Quaternion(), va = V(), vb = V(), vc = V(), eu = new THREE.Euler();

  Jug.crear = o => {
    const I = Jug.info, g = new THREE.Group(), hu = [], h = o.tipo === 'heroe', mat = Jug.material(o), cu = new THREE.Group(); g.userData.o = o; g.add(cu);
    for (let i = 0; i < nb; i++) { const b = new THREE.Bone(); b.position.set(OF[i * 3], OF[i * 3 + 1], OF[i * 3 + 2]); hu.push(b); } I.p.forEach((p, i) => p >= 0 && hu[p].add(hu[i]));
    const inv = I.j.map(j => new THREE.Matrix4().makeTranslation(-j[0], -j[1], -j[2])), sk = new THREE.Skeleton(hu, inv), I4 = new THREE.Matrix4(); cu.add(hu[0]);
    const piezas = {}, pieza = (n, k = n) => { const m = new THREE.SkinnedMesh(geo(n), mat); m.bind(sk, I4); m.castShadow = !o.lejos; m.receiveShadow = true; m.frustumCulled = false; if (k !== 'lentes' && !o.lejos) m.layers.enable(1); cu.add(m); return piezas[k] = m; };
    const c = o.cara || 0, fino = h || o.fino; pieza(o.lejos ? 'cuerpo_l' : fino ? 'cuerpo' : 'cuerpo_n', 'cuerpo'); pieza(`cab${c}_n`, 'cabeza'); if (o.peinado && o.peinado !== 'nada' && c !== 4) { const p = pieza('pelo_' + o.peinado, 'pelo'); if (h && ['dreads', 'twists', 'trenzas', 'mota', 'mono'].includes(o.peinado)) p.castShadow = false; } /* de cerca, las hebras sueltas dejaban manchas en la frente */ if (o.cinta) pieza('pelo_cinta', 'cinta'); if (o.lentes) pieza('lentes');
    let yaP = null; if (h) { const alta = q => { if (yaP?.fuera) return; piezas.cabeza.geometry = q.g; const u = mat.userData.u; u.tCar.value = q.c; u.tCarN.value = q.n; u.uCaja.value.set(0, 0, 1, 1); }; HD[c]?.ok ? alta(HD[c].ok) : Jug.cara(c).then(alta).catch(() => {}); }
    g.scale.setScalar(o.escala || 1); hu[BI.cabeza].scale.setScalar(1 / Math.pow(o.escala || 1, .75));
    const P = { g, cu, hu, mat, o, piezas, esc: o.escala || 1, pose: nueva(), foto: nueva(), GQ: new Float32Array(nb * 4), GP: new Float32Array(nb * 3), v: 0, vd: 0, modo: 'sin', fase: rnd(1), quieto: 0, ac: null, mz: 0, mt: 0, alza: 0, agache: 0, puno: [.30, .30], ik: { L: { w: 0, p: V(), n: V(), f: V() }, R: { w: 0, p: V(), n: V(), f: V() } }, brazos: null, wb: 0, cuer: { w: 0, baja: 0, dx: 0, incl: 0, lado: 0, tuer: 0, pies: 0, L: [.24, .08], R: [-.24, -.08] }, tq: rnd(3), pest: rnd(1, 4), mira: null, reposo: 'alerta', inc: 0, incz: 0, hv: V(), hp: null, vu: V() }; yaP = P;
    P.corta = (d = .14) => { copia(P.pose, P.foto); P.mz = d; P.mt = 0; return P; }; // de aquí en adelante, funde desde la pose que tiene
    P.accion = (n, { vel = 1, desde = 0, entra = .12, sale = .18, capa = null, ciclo = false, alFin = null } = {}) => { P.corta(entra); P.ac = { n, t: desde, vel, sale, capa, ciclo, alFin, d: Jug.dur(n), w: 1 }; return P; };
    P.suelta = (d = .2) => { if (P.ac) { P.corta(d); P.ac = null; } return P; };
    // gira un hueso en los ejes del cuerpo: x hacia adelante, y torcer, z hacia los lados
    const tuerce = (n, x, y, z) => { const i = BI[n], p = I.p[i], G = P.GQ, Q = P.pose.q; eu.set(x, y, z, 'YXZ'); q0.setFromEuler(eu); tQ[0] = q0.x; tQ[1] = q0.y; tQ[2] = q0.z; tQ[3] = q0.w; if (p >= 0) { const a = G[p * 4], b = G[p * 4 + 1], c = G[p * 4 + 2], w = G[p * 4 + 3]; qm(tQ, 4, tQ, 0, [a, b, c, w], 0); qm(tQ, 0, [-a, -b, -c, w], 0, tQ, 4); } qm(tQ, 4, tQ, 0, Q, i * 4); Q.set(tQ.subarray(4, 8), i * 4); };
    const postura = C => { const w = C.w; let L = P.junta('pieL', va); const lx = L.x, ly = L.y, lz = L.z; L = P.junta('pieR', va); const rx = L.x, ry = L.y, rz = L.z, p = C.pies * w; const X = P.GP, c2 = BI.col2 * 3, ya = Math.atan2(X[c2 + 2] - X[2], X[c2 + 1] - X[1]), inc = C.incl - Math.max(0, ya - .20) * .7, baja = C.baja < 0 ? C.baja : Math.max(0, C.baja - Math.max(0, .93 - X[1]) * .9); P.pose.p[0] += C.dx * w; P.pose.p[1] -= baja * w; tuerce('cadera', inc * .35 * w, C.tuer * .25 * w, C.lado * .25 * w); P.fk(); tuerce('col1', inc * .35 * w, C.tuer * .35 * w, C.lado * .40 * w); P.fk(); tuerce('col2', inc * .30 * w, C.tuer * .40 * w, C.lado * .35 * w); tuerce('cuello', -Math.max(0, inc) * .62 * w, -C.tuer * .7 * w, -C.lado * .6 * w); P.fk();
      const Lx = lerp(lx, C.L[0], p), Lz = lerp(lz, C.L[1], p), Rx = lerp(rx, C.R[0], p), Rz = lerp(rz, C.R[1], p); P.pierna('L', Lx, lerp(ly, C.aL || .106, p), Lz); P.pierna('R', Rx, lerp(ry, C.aR || .106, p), Rz); };
    P.fk = () => { const Q = P.pose.q, G = P.GQ, X = P.GP, pr = I.p; for (const i of ORD) { const p = pr[i], a = i * 4, b = i * 3; if (p < 0) { G[a] = Q[a]; G[a + 1] = Q[a + 1]; G[a + 2] = Q[a + 2]; G[a + 3] = Q[a + 3]; X[b] = OF[b] + P.pose.p[0]; X[b + 1] = OF[b + 1] + P.pose.p[1] + P.alza; X[b + 2] = OF[b + 2] + P.pose.p[2]; continue; } qm(G, a, G, p * 4, Q, a); rv(X, b, G, p * 4, OF[b], OF[b + 1], OF[b + 2]); X[b] += X[p * 3]; X[b + 1] += X[p * 3 + 1]; X[b + 2] += X[p * 3 + 2]; } };
    // centro de la palma en el espacio del cuerpo; r: separación hacia donde mira la palma
    P.palma = (S, out, r = 0) => { const R = RB[S], b = R.m * 3; rv(tP, 0, P.GQ, R.m * 4, R.c[0] + R.n[0] * r, R.c[1] + R.n[1] * r, R.c[2] + R.n[2] * r); return out.set(P.GP[b] + tP[0], P.GP[b + 1] + tP[1], P.GP[b + 2] + tP[2]); };
    P.palmaN = (S, out) => { const R = RB[S]; rv(tP, 0, P.GQ, R.m * 4, ...R.n); return out.set(tP[0], tP[1], tP[2]); };
    P.dedos = (S, out) => { const R = RB[S]; rv(tP, 0, P.GQ, R.m * 4, ...R.y); return out.set(tP[0], tP[1], tP[2]); };
    P.junta = (n, out) => { const b = BI[n] * 3; return out.set(P.GP[b], P.GP[b + 1], P.GP[b + 2]); };
    P.aMundo = v => { const e = P.esc, a = g.rotation.y, c = Math.cos(a), s = Math.sin(a), x = v.x * e, z = v.z * e; return v.set(g.position.x + x * c + z * s, g.position.y + v.y * e, g.position.z - x * s + z * c); };
    P.aCuerpo = v => { const e = 1 / P.esc, a = g.rotation.y, c = Math.cos(a), s = Math.sin(a), x = v.x - g.position.x, z = v.z - g.position.z; return v.set((x * c - z * s) * e, (v.y - g.position.y) * e, (x * s + z * c) * e); };
    // mira cómo estará el cuerpo en el segundo t de un movimiento, sin tocar lo que está haciendo
    P.enClip = (n, t, f) => { const q = Float32Array.from(P.pose.q), p = Float32Array.from(P.pose.p), al = P.alza; muestra(n, t, false, P.pose); P.alza = 0; P.fk(); const r = f(P); P.pose.q.set(q); P.pose.p.set(p); P.alza = al; P.fk(); return r; };
    // brazo: lleva la palma a p, mirando hacia n, con los dedos hacia f
    P.brazo = (S, p, n, f, w = 1, polo = null) => {
      if (w <= .001) return; const R = RB[S], Q = P.pose.q, G = P.GQ, X = P.GP; let sx = X[R.b * 3], sy = X[R.b * 3 + 1], sz = X[R.b * 3 + 2];
      // el hombro ayuda cuando la mano va para arriba
      const up = smooth((p.y - sy + .02) / .45) * w * .45; if (up > .01) { const cl = R.cl; tQ[0] = 0; tQ[1] = 0; tQ[2] = Math.sin(R.sg * up * .5); tQ[3] = Math.cos(R.sg * up * .5); qm(tQ, 4, Q, cl * 4, tQ, 0); Q.set(tQ.subarray(4, 8), cl * 4); cadena(cl); sx = X[R.b * 3]; sy = X[R.b * 3 + 1]; sz = X[R.b * 3 + 2]; }
      const A3 = mk3(f.x, f.y, f.z, n.x, n.y, n.z), qh = [0, 0, 0, 0]; m2q(qh, 0, A3, R.H); rv(tP, 0, qh, 0, R.c[0], R.c[1], R.c[2]); let dx = p.x - tP[0] - sx, dy = p.y - tP[1] - sy, dz = p.z - tP[2] - sz, L = Math.hypot(dx, dy, dz) || 1e-4; const mx = (R.l1 + R.l2) * .992, ux = dx / L, uy = dy / L, uz = dz / L; L = clamp(L, .10, mx);
      let px, py, pz; if (polo) { px = polo.x; py = polo.y; pz = polo.z; } else { px = R.sg * .55; py = -.75; pz = -.45; } let k = px * ux + py * uy + pz * uz; px -= k * ux; py -= k * uy; pz -= k * uz; k = 1 / (Math.hypot(px, py, pz) || 1); px *= k; py *= k; pz *= k;
      const a = (R.l1 * R.l1 - R.l2 * R.l2 + L * L) / (2 * L), y = Math.sqrt(Math.max(R.l1 * R.l1 - a * a, 1e-6)), ex = ux * a + px * y, ey = uy * a + py * y, ez = uz * a + pz * y, fx = ux * L - ex, fy = uy * L - ey, fz = uz * L - ez; const hx = py * uz - pz * uy, hy = pz * ux - px * uz, hz = px * uy - py * ux; // eje del codo
      const qu = [0, 0, 0, 0], qf = [0, 0, 0, 0], qx = [0, 0, 0, 0], ql = [0, 0, 0, 0]; const c1 = cruz([hx, hy, hz], [ex, ey, ez]), c2 = cruz([hx, hy, hz], [fx, fy, fz]); m2q(qu, 0, mk3(ex, ey, ez, ...c1), R.U); m2q(qf, 0, mk3(fx, fy, fz, ...c2), R.V);
      const pon = (i, par, gq) => { qi(qx, G, par * 4); qm(ql, 0, qx, 0, gq, 0); mezcla(Q, i * 4, ql, w); };
      pon(R.b, I.p[R.b], qu); fk1(R.b); pon(R.a, R.b, qf); fk1(R.a);
      // la torsión de la mano se reparte en el antebrazo
      qi(qx, G, R.a * 4); qm(ql, 0, qx, 0, qh, 0); const e = R.ej; let tw = 2 * Math.atan2(ql[0] * e[0] + ql[1] * e[1] + ql[2] * e[2], ql[3]); if (tw > Math.PI) tw -= 2 * Math.PI; if (tw < -Math.PI) tw += 2 * Math.PI; tw = clamp(tw, -2.2, 2.2) * .6; ql[0] = e[0] * Math.sin(tw / 2); ql[1] = e[1] * Math.sin(tw / 2); ql[2] = e[2] * Math.sin(tw / 2); ql[3] = Math.cos(tw / 2); mezcla(Q, R.t * 4, ql, w); fk1(R.t); pon(R.m, R.t, qh); fk1(R.m);
    };
    const mezcla = (Q, i, b, w) => { const s = Q[i] * b[0] + Q[i + 1] * b[1] + Q[i + 2] * b[2] + Q[i + 3] * b[3], v = s < 0 ? -w : w, p = 1 - w; const x = Q[i] * p + b[0] * v, y = Q[i + 1] * p + b[1] * v, z = Q[i + 2] * p + b[2] * v, r = Q[i + 3] * p + b[3] * v, l = 1 / Math.sqrt(x * x + y * y + z * z + r * r || 1); Q[i] = x * l; Q[i + 1] = y * l; Q[i + 2] = z * l; Q[i + 3] = r * l; };
    const fk1 = i => { const p = I.p[i], a = i * 4, b = i * 3; qm(P.GQ, a, P.GQ, p * 4, P.pose.q, a); rv(P.GP, b, P.GQ, p * 4, OF[b], OF[b + 1], OF[b + 2]); P.GP[b] += P.GP[p * 3]; P.GP[b + 1] += P.GP[p * 3 + 1]; P.GP[b + 2] += P.GP[p * 3 + 2]; const h1 = HIJ[i]; if (h1 !== undefined) { const q = h1 * 3; rv(P.GP, q, P.GQ, a, OF[q], OF[q + 1], OF[q + 2]); P.GP[q] += P.GP[b]; P.GP[q + 1] += P.GP[b + 1]; P.GP[q + 2] += P.GP[b + 2]; } };
    const HIJ = {}; for (const S of 'LR') { const R = RB[S]; HIJ[R.cl] = R.b; HIJ[R.b] = R.a; HIJ[R.a] = R.t; HIJ[R.t] = R.m; const L = RB['p' + S]; HIJ[L.mu] = L.pi; HIJ[L.pi] = L.pe; } const cadena = i => { let k = i; while (k !== undefined) { fk1(k); k = HIJ[k]; } };
    // pierna: el tobillo a (x,y,z), la rodilla hacia adelante; el pie conserva su giro
    P.pierna = (S, x, y, z, w = 1) => { const R = RB['p' + S], Q = P.pose.q, G = P.GQ, X = P.GP, b = R.mu * 3; const gp = [G[R.pe * 4], G[R.pe * 4 + 1], G[R.pe * 4 + 2], G[R.pe * 4 + 3]]; let dx = x - X[b], dy = y - X[b + 1], dz = z - X[b + 2], L = Math.hypot(dx, dy, dz); const ux = dx / L, uy = dy / L, uz = dz / L; L = clamp(L, .15, (R.l1 + R.l2) * .997); const kx = X[R.pi * 3] - X[b], ky = X[R.pi * 3 + 1] - X[b + 1], kz = X[R.pi * 3 + 2] - X[b + 2]; let k = kx * ux + ky * uy + kz * uz, px = kx - k * ux, py = ky - k * uy, pz = kz - k * uz; if (Math.hypot(px, py, pz) < .03) { rv(tP, 0, G, 0, 0, 0, 1); k = tP[0] * ux + tP[1] * uy + tP[2] * uz; px = tP[0] - k * ux; py = tP[1] - k * uy; pz = tP[2] - k * uz; } k = 1 / Math.hypot(px, py, pz); px *= k; py *= k; pz *= k;
      const a = (R.l1 * R.l1 - R.l2 * R.l2 + L * L) / (2 * L), h_ = Math.sqrt(Math.max(R.l1 * R.l1 - a * a, 1e-6)), ex = ux * a + px * h_, ey = uy * a + py * h_, ez = uz * a + pz * h_, fx = ux * L - ex, fy = uy * L - ey, fz = uz * L - ez, qu = [0, 0, 0, 0], qx = [0, 0, 0, 0], ql = [0, 0, 0, 0]; m2q(qu, 0, mk3(ex, ey, ez, px, py, pz), R.U); qi(qx, G, 0); qm(ql, 0, qx, 0, qu, 0); mezcla(Q, R.mu * 4, ql, w); fk1(R.mu); m2q(qu, 0, mk3(fx, fy, fz, px, py, pz), R.V); qi(qx, G, R.mu * 4); qm(ql, 0, qx, 0, qu, 0); mezcla(Q, R.pi * 4, ql, w); fk1(R.pi); qi(qx, G, R.pi * 4); qm(ql, 0, qx, 0, gp, 0); mezcla(Q, R.pe * 4, ql, w); fk1(R.pe); };
    // agarra la bola con las dos manos: b en el cuerpo, r radio; ej: de la derecha a la izquierda
    P.dosManos = (b, w = 1, giro = 0, r = .118) => { const c = Math.cos(giro), s = Math.sin(giro); for (const [S, k] of [['L', 1], ['R', -1]]) { va.set(c * k * r, 0, -s * k * r + (k > 0 ? 0 : -.0)); vb.copy(b).add(va); vc.set(-c * k, .05, s * k); P.brazo(S, vb, vc, vv.set(s * .55 + k * .12, .55, c * .80), w); } P.puno[0] = P.puno[1] = .22; };
    const vv = V();
    /* cada cuadro: 1) piernas según la velocidad, 2) la acción encima, 3) lo que haga falta con las manos, 4) a los huesos */
    P.tick = (dt, manos) => {
      P.tq += dt; const v = P.v, def = P.modo === 'def', an = Math.abs(P.vd), W = P.modo === 'bola' ? CON : SIN; let fr = 1 - smooth((an - .87) / .55), at = smooth((an - 1.95) / .55), la = Math.max(0, 1 - fr - at); let s;
      if (P.ac && !P.ac.capa && P.mz <= 0 && P.ac.w >= 1) s = null; else {
        let i = 0; while (i < 1 && v > W[i + 1][1]) i++; const [n0, v0] = W[i], [n1, v1] = W[i + 1], u = clamp((v - v0) / (v1 - v0)), d0 = Jug.dur(n0), d1 = Jug.dur(n1); let paso = lerp(v0 * d0, v1 * d1, u); if (v > v1) paso *= Math.pow(v / v1, .55); const pl = 2.65 * Jug.dur('ladoR'); paso = 1 / ((fr + at) / paso + la / pl); P.fase = (P.fase + dt * Math.max(v, .0) / paso) % 1; const f = P.fase;
        s = tA; const base = (o_, fa) => { if (u <= 0) return muestra(n0, fa * d0, true, o_); if (u >= 1) return muestra(n1, fa * d1, true, o_); muestra(n0, fa * d0, true, o_); muestra(n1, fa * d1, true, tB); return funde(o_, tB, u, o_); };
        base(tA, at > .5 ? 1 - f : f); if (la > .01) { muestra(P.vd > 0 ? 'ladoL' : 'ladoR', f * Jug.dur('ladoR'), true, tB); funde(tA, tB, la, tA, P.modo === 'bola' ? MASK.abajo : null); }
        const q = 1 - smooth((v - .12) / .65); if (q > .001) { muestra(def ? 'defiende' : P.modo === 'bola' ? 'amenaza' : P.reposo, P.tq, true, tB); funde(tA, tB, q, tA); }
        if (P.brazos) P.wb = Math.min(1, P.wb + dt * 6); else P.wb = Math.max(0, P.wb - dt * 6); if (P.brazos) P.bn = P.brazos; if (P.wb > 0 && P.bn) { muestra(P.bn, P.tq, true, tB); funde(tA, tB, P.wb * (1 - la * .8), tA, MASK.brazos); }
      }
      if (P.ac) { const a = P.ac; a.t += dt * a.vel; muestra(a.n, a.t, a.ciclo, tC); if (a.capa) { const w = a.ciclo ? 1 : Math.min(1, (a.d - a.t) / a.sale / 1); funde(tA, tC, clamp(w), tA, MASK[a.capa]); s = tA; } else { const w = a.ciclo ? 1 : clamp((a.d - a.t) / a.sale); a.w = w; if (s && w < 1) { funde(tA, tC, smooth(w), tA); s = tA; } else if (w < 1) { s = tC; } else s = tC; } if (!a.ciclo && a.t >= a.d) { const f = a.alFin; if (P.ac === a) { P.corta(.12); P.ac = null; } f?.(); } }
      if (P.mz > 0) { P.mt += dt; const w = smooth(P.mt / P.mz); if (w >= 1) P.mz = 0; else { funde(P.foto, s, w, tE); s = tE; } }
      copia(s, P.pose); P.fk();
      if (P.agache > .004) { const L = P.junta('pieL', va), lx = L.x, ly = L.y, lz = L.z, R = P.junta('pieR', vb), rx = R.x, ry = R.y, rz = R.z; P.pose.p[1] -= P.agache; P.fk(); P.pierna('L', lx, ly, lz); P.pierna('R', rx, ry, rz); }
      if (P.cuer.w > .004) postura(P.cuer);
      P.puno[0] += (.32 - P.puno[0]) * .2; P.puno[1] += (.32 - P.puno[1]) * .2; manos?.(P); P.aplica(dt);
    };
    const RISA = { celebra: [.35, .9], baila: [.22, 1], baila2: [.22, 1], festeja: [.4, .9], brinca: [.5, .9], brinca2: [.5, .9], desafora: [.85, .45], abraza: [.35, 1], fuerza: [.8, .3], llama: [.45, .9], tres: [.25, .7], hielo: [0, .5], musculo: [.8, .2], pecho: [.7, .4], donque1: [.55, 0], donque2: [.55, 0], donque3: [.55, 0], lamenta: [.2, -.4], corre: [.2, 0] };
    const gesto = dt => { const e = mat.userData.u.uGes.value, [b, r] = P.cara || RISA[P.ac?.n] || (P.v > 4 ? [.18, 0] : [0, 0]); P.pest -= dt; if (P.pest < -.16) P.pest = rnd(1.6, 5); e.x = .13 + .87 * (P.pest < 0 ? Math.sin(clamp(-P.pest / .16) * Math.PI) : 0); const k = 1 - Math.exp(-7 * Math.max(0, dt)); e.y += (b * (.75 + .25 * Math.sin(P.tq * 9)) - e.y) * k; e.z += (r - e.z) * k; };
    P.aplica = dt => {
      const Q = P.pose.q; for (const k of A.b) hu[k].quaternion.set(Q[k * 4], Q[k * 4 + 1], Q[k * 4 + 2], Q[k * 4 + 3]); hu[0].position.set(OF[0] + P.pose.p[0], OF[1] + P.pose.p[1] + P.alza, OF[2] + P.pose.p[2]);
      for (const [S, k, sg, mk] of [['L', 0, 1, I.mL], ['R', 1, -1, I.mR]]) { const c = P.puno[k]; va.set(...mk[1]); hu[BI['dedos' + S]].quaternion.setFromAxisAngle(va, sg * c * 1.45); hu[BI['dedos2' + S]].quaternion.setFromAxisAngle(va, sg * c * 1.75); vb.set(...mk[2]); hu[BI['pulgar' + S]].quaternion.setFromAxisAngle(vb, -sg * c * .75); }
      // la cabeza busca lo que hay que mirar
      if (P.mira) { P.junta('cabeza', va); vb.copy(P.mira); P.aCuerpo(vb); vb.sub(va); rv(tP, 0, P.GQ, BI.col2 * 4, 0, 0, 1); let y = Math.atan2(vb.x, vb.z) - Math.atan2(tP[0], tP[2]); y = Math.atan2(Math.sin(y), Math.cos(y)); const pt = clamp(-Math.atan2(vb.y, Math.hypot(vb.x, vb.z)) - P.cuer.incl * P.cuer.w * .5, -.9, .55); if (Math.abs(y) > 2.2) y = 0; y = clamp(y, -1.2, 1.2); const k = 1 - Math.exp(-9 * (dt || .016)); P.my = lerp(P.my || 0, y, k); P.mp = lerp(P.mp || 0, pt, k); q1.setFromEuler(eu.set(P.mp * .45, P.my * .45, 0, 'YXZ')); hu[BI.cuello].quaternion.slerp(q1, .8); hu[BI.cabeza].quaternion.slerp(q1, .8); }
      cu.rotation.set(P.inc, 0, P.incz);
      // la tela: un resorte que persigue la cadera
      const c0 = Math.cos(g.rotation.y), s0 = Math.sin(g.rotation.y); va.set(g.position.x, g.position.y + (P.pose.p[1] + P.alza) * P.esc, g.position.z); if (P.hp && dt > 0) { vb.copy(va).sub(P.hp).multiplyScalar(1 / dt); vc.copy(vb).sub(P.hv).multiplyScalar(1 / Math.max(dt, .008)); P.hv.copy(vb); const L = P.vu, k = Math.min(1, dt * 14); const tx = clamp(-vb.x * .0045 - vc.x * .0011, -.045, .045), ty = clamp(-vb.y * .010, -.02, .035), tz = clamp(-vb.z * .0045 - vc.z * .0011, -.045, .045); L.x += (tx - L.x) * k; L.y += (ty - L.y) * k; L.z += (tz - L.z) * k; mat.userData.u.uVue.value.set(L.x * c0 - L.z * s0, L.y, L.x * s0 + L.z * c0); } P.hp = (P.hp || V()).copy(va);
      if (h || o.fino) gesto(dt || 0);
    };
    P.hueso = (n, out = V()) => { hu[BI[n]].updateWorldMatrix(true, false); return hu[BI[n]].getWorldPosition(out); };
    P.quitar = () => { P.fuera = true; g.parent?.remove(g); mat.dispose(); const t = o.texto; if (!o.textoFijo) { t?.dispose?.(); if (t?.image?.getContext) t.image.width = t.image.height = 0; } sk.dispose?.(); };
    P.ver = v => { g.visible = v; }; return P;
  };
}
