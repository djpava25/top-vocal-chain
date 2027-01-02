// Peloteros: cuerpo, uniforme y caras de foto real, con movimiento capturado.
const Pel = { listo: false, NC: 13 };
{
  let D, buf, A, abuf, geos = {}, T = {}, nb, BI; const HD = {};
  const q0 = new THREE.Quaternion(), q1 = new THREE.Quaternion(), eu = new THREE.Euler(), va = V(), vb = V(), vc = V(), YY = V(0, 1, 0), d = 'datos/', C3 = c => new THREE.Color(c);
  Pel.cargar = async cara => {
    const lista = [Carga.json(d + 'peloteros.json'), Carga.bin(d + 'peloteros.geo.json'), Carga.json(d + 'clips.json'), Carga.bin(d + 'clips.geo.json'), Carga.tex(d + 'uni_n.webp', { an: 8 }), Carga.tex(d + 'uni_c.webp', { an: 8 }), Carga.tex(d + 'ojo.webp', { srgb: 1 }), Carga.tex(d + 'barbas.webp'), Carga.tex(d + 'caras.webp', { srgb: 1 }), Carga.tex(d + 'cara1n.webp')];
    const hd = cara >= 0 ? Pel.cara(cara) : null, le = letras(), za = Zap.cargar(); [D, buf, A, abuf, T.n, T.c, T.ojo, T.bar, T.caras, T.cn] = await Promise.all(lista); await le; await za; if (hd) await hd.catch(() => {});
    nb = D._.h.length; BI = Object.fromEntries(D._.h.map((h, i) => [h, i])); Pel.BI = BI; Pel.J = D._.j; Pel.clips = A; Pel.info = D._; if (D._.caras.length < 13) D._.caras.push({ n: 'Inventada', mejilla: [0.3937, 0.177, 0.0873], cuello: [.1, .043, .021] }); Pel.listo = true; Remate.arma(); // los remates se arman en la pantalla de carga, no en pleno swing
  };
  // Cara en alta: malla fina, piel de cerca y relieve. Se baja solo la que hace falta
  Pel.cara = i => HD[i] ||= Promise.all([Carga.json(`${d}cab${i}.json`), Carga.bin(`${d}cab${i}.geo.json`), Carga.tex(`${d}cara${i}.webp`, { srgb: 1, an: 8 }), Carga.tex(`${d}cara${i}n.webp`, { an: 8 })]).then(([j, b, c, n]) => HD[i].ok = { g: arma(j, b), c, n }).catch(e => { delete HD[i]; throw e; });
  Pel.lejos = c => c > 11 ? 8 : c; // las caras nuevas no están en la hoja de caras de lejos: mientras baja la suya, se ve esta
  const arma = (m, b) => {
    const g = new THREE.BufferGeometry(), c = m.nv, p = new Int16Array(b, m.p, c * 4), fp = new Float32Array(c * 3), n4 = new Int8Array(b, m.n, c * 4), n3 = new Int8Array(c * 3), nu = new Uint16Array(b, m.uv, c * 2), fu = new Float32Array(c * 2);
    for (let i = 0; i < c; i++) for (let j = 0; j < 3; j++) { fp[i * 3 + j] = p[i * 4 + j] / 32767 * m.e; n3[i * 3 + j] = n4[i * 4 + j]; } for (let i = 0; i < c * 2; i++) fu[i] = nu[i] / 32768;
    g.setAttribute('position', new THREE.BufferAttribute(fp, 3)); g.setAttribute('normal', new THREE.BufferAttribute(n3, 3, true)); g.setAttribute('uv', new THREE.BufferAttribute(fu, 2));
    g.setAttribute('skinIndex', new THREE.BufferAttribute(new Uint8Array(b, m.j, c * 4), 4)); g.setAttribute('skinWeight', new THREE.BufferAttribute(new Uint8Array(b, m.w, c * 4), 4, true)); g.setAttribute('aZ', new THREE.BufferAttribute(new Uint8Array(b, m.z, c * 2), 2));
    if (m.g !== undefined) for (let k = 0; k < 3; k++) g.setAttribute('aG' + k, new THREE.BufferAttribute(new Int8Array(b, m.g + k * c * 4, c * 4), 4, true));
    g.setIndex(new THREE.BufferAttribute(new Uint16Array(b, m.i, m.nt * 3), 1)); g.computeBoundingSphere(); g.boundingSphere.radius = 1.6; g.boundingSphere.center.set(0, 1, 0); return g;
  };
  const geo = Pel.geo = n => geos[n] ||= n.includes('#') && !n.endsWith('*') ? Zap.une(n) : arma(D[n], buf);
  // el mismo cuerpo sin la mano izquierda y con la muñeca más fina (para que quepa en el guante), para quien lo tiene puesto
  const sinMano = n => geos[n + '*'] ||= (() => { const G = geo(n), I = G.index.array, J = G.attributes.skinIndex.array, W = G.attributes.skinWeight.array, H = [BI.antL, BI.antTL, BI.manoL, BI.dedosL, BI.pulgarL, BI.dedos2L], X = G.attributes.position.array, o = D._.j[BI.manoL], f = D._.mL[2], L = Math.hypot(...f), mano = v => { let s = 0; for (let k = v * 4; k < v * 4 + 4; k++) if (H.includes(J[k])) s += W[k]; return s > 127 && ((X[v * 3] - o[0]) * f[0] + (X[v * 3 + 1] - o[1]) * f[1] + (X[v * 3 + 2] - o[2]) * f[2]) / L > -.035; }, q = [], g = new THREE.BufferGeometry(); for (let i = 0; i < I.length; i += 3) if (!(mano(I[i]) && mano(I[i + 1]) && mano(I[i + 2]))) q.push(I[i], I[i + 1], I[i + 2]); for (const k in G.attributes) g.setAttribute(k, G.attributes[k]); const e = D._.j[BI.antL], d = o.map((x, k) => x - e[k]), ld = Math.hypot(...d), Y = X.slice(); for (let v = 0; v < Y.length / 3; v++) { let s = 0; for (let k = v * 4; k < v * 4 + 4; k++) if (H.includes(J[k])) s += W[k]; if (s <= 127) continue; const r = [0, 1, 2].map(k => X[v * 3 + k] - o[k]), t = (r[0] * d[0] + r[1] * d[1] + r[2] * d[2]) / ld; if (t < -.09) continue; const q = 1 - .4 * clamp((t + .09) / .055); for (let k = 0; k < 3; k++) { const eje = d[k] / ld * t; Y[v * 3 + k] = o[k] + eje + (r[k] - eje) * q; } } g.setAttribute('position', new THREE.BufferAttribute(Y, 3)); g.setIndex(new THREE.BufferAttribute(new Uint16Array(q), 1)); g.boundingSphere = G.boundingSphere; return g; })();

  /* Un solo material pinta todo: cada vértice dice de qué está hecho (piel, tela, cuero, metal...) */
  const VS = `#include <common>
attribute vec2 aZ;attribute vec3 aG0,aG1,aG2;varying vec3 vB;varying vec3 vBn;varying vec2 vZ;varying vec2 vU;uniform float uGor2,uFue,uMed;uniform vec3 uGes,uTre;`;
  const VB = `#include <begin_vertex>
vB=position;vBn=normal;vZ=vec2(aZ.x,aZ.y/255.);vU=uv;
transformed+=(aG0*uGes.x+aG1*uGes.y+aG2*uGes.z)*.03;
{float ax=abs(position.x),y=position.y;float tr=smoothstep(.12,.6,y)*(1.-smoothstep(1.52,1.62,y));
 if(aZ.x<3.5&&aZ.x>.5&&tr>0.){float bar=exp(-pow((y-1.12)/.14,2.))*smoothstep(-.04,.10,position.z);transformed+=normal*(uGor2*tr*(1.-smoothstep(.24,.40,ax)*.6)*(1.+1.1*bar)+uFue*tr*(.35+.65*smoothstep(1.18,1.36,y)));}
 if(uMed>.5&&aZ.x>1.5&&aZ.x<2.5&&y<.53){vec2 c=vec2(sign(position.x)*.116,.010),d=transformed.xz-c;transformed.xz=c+d*mix(1.,.0660/max(length(d),.02),smoothstep(.525,.44,y));}
 if(uMed>.5&&aZ.x>16.5&&aZ.x<17.5){vec2 c=vec2(sign(position.x)*.116,.010);transformed.xz=c+(transformed.xz-c)*mix(1.,.80,smoothstep(.415,.45,y));}
 if(aZ.x>12.5&&aZ.x<13.5)transformed.xz+=normalize(position.xz+vec2(0.,.004))*(uFue*1.05+.0015);
 if(aZ.x<.5)transformed+=normal*uFue*.55*smoothstep(.66,.44,ax);
 if(aZ.x>42.5&&aZ.x<43.5){float c=smoothstep(1.79,1.57,y);transformed+=uTre*c*c*(.85+.3*sin(position.x*70.+position.z*45.));}}`;
  const FC = `#include <common>
varying vec3 vB;varying vec3 vBn;varying vec2 vZ;varying vec2 vU;uniform sampler2D tN,tC,tCar,tCarN,tBar,tOjo,tTx;uniform float uRiP,uGuK,uMaK,uPol,uMed,uRay;uniform vec4 uCaja;uniform vec3 uTin,uTinB,uBar,uPelo,uCam,uPan,uRib,uRaC,uGor,uVis,uCas,uZap,uSue,uCor,uCue,uGua,uMan,uW,uWd,uMad,uMe,uFra,uCal,uOj;
float hs(vec3 p){return fract(sin(dot(floor(p),vec3(12.99,78.23,37.72)))*43758.5);}
float nz(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(hs(i),hs(i+vec3(1,0,0)),f.x),mix(hs(i+vec3(0,1,0)),hs(i+vec3(1,1,0)),f.x),f.y),mix(mix(hs(i+vec3(0,0,1)),hs(i+vec3(1,0,1)),f.x),mix(hs(i+vec3(0,1,1)),hs(i+vec3(1,1,1)),f.x),f.y),f.z);}
uniform sampler2D tZap,tZaD;uniform vec4 uZaR,uZaK;uniform vec2 uBv;uniform float uBvT,uTi;uniform vec3 uZaE;uniform vec3 uPro,uPro2;vec4 hm(vec2 h){return h.x<0.||h.x>1.||h.y<0.||h.y>1.?vec4(0.):texture2D(tTx,vec2(.8008+h.x*.1992,h.y*.082));}
float gRug,gMet,gTela,gPiel,gCav,gFor;vec2 gN,gRel;`;
  const FM = `{
int z=int(vZ.x+.5);vec3 c=vec3(.8);gRug=.8;gMet=0.;gTela=0.;gPiel=0.;gCav=1.;gFor=0.;gN=vec2(0.);gRel=vec2(0.);
if(z==20){vec2 q=uCaja.xy+vU*uCaja.zw;c=texture2D(tCar,q).rgb;float lu=dot(c,vec3(.3,.6,.1));vec3 k=texture2D(tBar,vU).rgb;float b=clamp(dot(k,uBar),0.,1.);
 #ifdef HEROE
 b*=.80+.35*nz(vec3(vU*vec2(620.,300.),1.));
 #endif
 c*=uTin;c=mix(c,uPelo*(.35+1.3*nz(vec3(vU*vec2(420.,190.),3.))),clamp(b,0.,.95));vec3 e=texture2D(tCarN,vU).rgb;gN=e.xy*2.-1.;gFor=1.;gRug=mix(.60,.36,clamp(e.z*1.5,0.,1.));gRug=mix(gRug,.72,b);gPiel=1.-b;}
else if(z==0){c=pow(texture2D(tC,vU).rgb,vec3(2.2))*uTinB;vec3 e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gFor=1.;gCav=e.z;gRug=.50;gPiel=1.;
 vec3 q=vec3(abs(vB.x),vB.yz);float s=dot(q-uW,uWd);
 if(uGuK>.5&&s>-.040){float t=smoothstep(-.040,-.037,s);float rib=smoothstep(.0,.0025,abs(s+.026)-.0085);vec3 g=mix(uRib,uGua,rib);float nud=smoothstep(.0,.002,abs(s-.052)-.004);g=mix(uRib*.8,g,nud);float pal=nz(vB*330.);g*=.80+.24*pal;g*=1.-.35*(1.-smoothstep(.0,.0016,abs(s+.0165)-.0004));c=mix(c,g,t);gRug=mix(gRug,.62,t);gPiel=1.-t;gTela=t;gFor=mix(1.,.45,t);gCav=mix(gCav,.8+(gCav-.8)*.6,t);}
 if(uMaK>.5&&s<-.075&&(uMaK>1.5||vB.x>0.)){float t=smoothstep(-.075,-.078,s);c=mix(c,uMan*(.86+.2*nz(vB*700.)),t);gRug=mix(gRug,.66,t);gPiel*=1.-t;gTela=max(gTela,t);gFor=mix(gFor,.55,t);}
}else if(z==1||z==2){if(uMed>.5&&z==2&&vB.y<.425)discard;vec3 k=texture2D(tC,vU).rgb,e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gCav=e.z;gFor=1.;c=z==1?uCam:uPan;gTela=1.;gRug=.90;
 if(uRay>.5){float a=(z==1&&vU.x>.56?vU.y:vU.x)*T_,fw=max(fwidth(a),.001),r=abs(fract(a/28.)-.5)*28.;c=mix(c,uRaC*.9,clamp((1.15-r)/fw+.5,0.,1.)*min(1.,2.3/fw));}
 c=mix(c,uRib,k.g*(z==1?1.:uRiP));
 if(z==1){vec2 q;vec4 x=vec4(0.);if(vBn.z<-.02){q=vec2(.5-vB.x/.42,(vB.y-1.115)/.42);if(q.x>0.&&q.x<1.&&q.y>0.&&q.y<1.&&(q.x<.79||q.y>.17)&&q.y>.1445)x=texture2D(tTx,vec2(q.x,q.y*.5));}else if(vBn.z>.02){q=vec2(.5+vB.x/.42,(vB.y-1.075)/.42);if(q.x>0.&&q.x<1.&&q.y>0.&&q.y<1.&&(q.x>.27||q.y>.21))x=texture2D(tTx,vec2(q.x,.5+q.y*.5));}
  c=mix(c,x.rgb,x.a*(1.-k.b));gRug=mix(gRug,.70,x.a);
  #ifdef HEROE
  if(q.x>0.&&q.x<1.&&q.y>(vBn.z<0.?.15:0.)&&q.y<1.){float ob=vBn.z<0.?0.:.5;vec2 e=vec2(1./700.,0.);vec2 b=vec2(q.x,ob+q.y*.5);float ax=texture2D(tTx,b-e.xy).a-texture2D(tTx,b+e.xy).a,ay=texture2D(tTx,b-e.yx*.5).a-texture2D(tTx,b+e.yx*.5).a;gRel=vec2(ax*sign(vBn.z),ay)*.55;}
  #endif
c=mix(c,vec3(.86),k.b);gRug=mix(gRug,.35,k.b);}
 else{c*=.66+.68*k.r;if(k.b>.75){c=vec3(.62,.60,.56)*(.3+k.r);gMet=1.;gRug=.30;gTela=0.;}else if(k.b>.25){c=uCor*(.35+1.3*k.r);gRug=.36;gTela=0.;}}
 if(uPol>0.&&gTela>.5){float p=z==2?smoothstep(.35,.62,nz(vB*vec3(14.,9.,14.))*.6+nz(vB*31.)*.4)*(exp(-pow((vB.y-.53)/.15,2.))+.55*exp(-pow((vB.y-.90)/.10,2.))*step(vBn.z,0.)):.35*smoothstep(.45,.7,nz(vB*vec3(11.,9.,11.)))*smoothstep(1.35,1.1,vB.y);c=mix(c,vec3(.30,.135,.062),clamp(p*uPol,0.,.85));}
}else if(z==12){c=uCam*.5;gTela=1.;gRug=.9;}
else if(z==17){vec3 e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gCav=e.z;gFor=1.;c=uCal;gTela=1.;gRug=.9;}
else if(z==23){c=uFra;gTela=1.;gRug=.8;c*=.9+.16*step(.5,fract(vU.x*150.));}
else if(z==4||z==5){vec3 k=texture2D(tC,vU).rgb,e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gFor=1.;gCav=e.z;c=mix(vec3(.02),z==4?uZap:uSue,smoothstep(.05,.62,k.r));gRug=z==4?.38:.6;if(uPol>0.)c=mix(c,vec3(.30,.135,.062),.35*uPol*smoothstep(.3,.6,nz(vB*40.)));}
else if(z==32){vec2 q=uZaR.xy+vU*uZaR.zw;c=texture2D(tZap,q).rgb;vec3 e=texture2D(tZaD,q).rgb;gN=e.xy*2.-1.;gFor=1.;gMet=step(.5,e.z);gRug=clamp(gMet>.5?e.z*2.-1.:e.z*2.,.07,1.);
 if(uZaK.w>0.){float l=dot(c,vec3(.3,.59,.11)),f=max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b));c=mix(c,uZaE*min(l/uZaK.w,1.3),smoothstep(.93,.985,dot(c,uZaK.xyz)/max(length(c),1e-4))*smoothstep(.01,.06,f));}
 #ifdef HEROE
 if(uZaK.w<0.){float f=max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b)),m=smoothstep(.945,.985,dot(c,uZaK.xyz)/max(length(c),1e-4))*smoothstep(.03,.15,f),o=.5+.5*sin(vB.z*26.-uTi*5.2);totalEmissiveRadiance+=vec3(.05,.62,1.)*m*(.55+1.5*o*o*o)*-uZaK.w;}
 #endif
 if(uPol>0.)c=mix(c,vec3(.30,.135,.062),min(.8,uPol*(.14+.5*smoothstep(.06,.012,vB.y))*smoothstep(.25,.6,nz(vB*40.))));}
else if(z==33){c=uCal*(.78+.22*smoothstep(-.4,.6,sin(atan(vB.z+.015,abs(vB.x)-.122)*34.)));gTela=1.;gRug=.92;}
else if(z==6){vec3 e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gFor=1.;gCav=e.z;c=uGor*(.93+.12*nz(vB*vec3(700.,900.,700.)));gRug=.86;gTela=1.;
 vec2 q=vec2(.5+vB.x/.074,(vB.y-1.829)/.058);if(vBn.z>.15&&vB.z>.1&&q.x>0.&&q.x<1.&&q.y>0.&&q.y<1.){vec4 x=texture2D(tTx,vec2(q.x*.25,.5+q.y*.0996));c=mix(c,x.rgb*(.86+.2*step(.5,fract((q.x+q.y)*16.))),x.a);}}
else if(z==7){vec3 e=texture2D(tN,vU).rgb;gN=e.xy*2.-1.;gFor=1.;gCav=e.z;c=uVis*(.93+.12*nz(vB*vec3(700.)));gRug=.86;gTela=1.;if(vBn.y<-.2){c=vec3(.055,.062,.055);}}
else if(z==8){vec2 q=vec2(vU.x,vU.y);c=texture2D(tOjo,q).rgb;float h=(vB.y-uOj.y);c*=vec3(.80,.74,.70)*mix(.30,1.,smoothstep(.0085,-.001,h))*mix(.7,1.,smoothstep(-.0105,-.004,h));gRug=.055;}
else if(z==21){c=texture2D(tOjo,vU).rgb*.8;gRug=.3;}
else if(z==9){c=uCas*(.96+.06*nz(vB*30.));gRug=.17+.10*smoothstep(.4,.8,nz(vB*18.));vec2 q=vec2(.5+vB.x/.080,(vB.y-1.832)/.064);if(vBn.z>.2&&vB.z>.1&&q.x>0.&&q.x<1.&&q.y>0.&&q.y<1.){vec4 x=texture2D(tTx,vec2(q.x*.25,.5+q.y*.0996));c=mix(c,x.rgb,x.a);}
 {float r=length(vec2(vB.z-.004,vB.y-1.738));if(vB.x>.05){c=mix(vec3(.004),c,smoothstep(.0135,.0155,r));gRug=mix(.9,gRug,smoothstep(.0135,.0155,r));}
 vec2 v=vec2(abs(vB.x)-.034,vB.z+.004);if(vB.y>1.9){float o=1.;for(int i=0;i<3;i++){vec2 w=abs(v-vec2(0.,float(i)*.032-.032))-vec2(.0025,.0095);o=min(o,length(max(w,0.))-.002);}c=mix(vec3(.004),c,smoothstep(0.,.0015,o));}}}
else if(z==22){c=vec3(.022);gRug=.95;}
else if(z==10){float g=nz(vB*60.),h=nz(vB*260.);c=uCue*(.62+.55*g)*(.82+.28*h);gRug=.50+.2*h;}
#ifdef HEROE
else if(z==11&&uBv.x>.5){float y=vB.y,a=atan(vB.z,vB.x),D=1./(1.+length(vViewPosition)*.10),e=uTi-uBvT,go=e>0.?exp(-e*1.5):0.;vec3 lu=vec3(.05,.62,1.);
 c=mix(vec3(.80,.84,.92),vec3(.013,.10,.80),smoothstep(.545,.30,y+.012*sin(a*2.+y*30.)));gRug=.13;
 if(y<.315&&y>.028){float s=fract(y*21.-a*.15915),m=smoothstep(.12,.0,abs(s-.5)-.36);c=mix(vec3(.004,.006,.016),vec3(.016,.022,.05),nz(vB*320.))*(.55+.45*m);gRug=.62;totalEmissiveRadiance+=lu*smoothstep(.075,.03,abs(s-.02))*(.22+2.*go);}
 else if(y<=.028||y>.850){c=vec3(.95,.56,.13);gMet=1.;gRug=.20;}
 float r=length(vB.xz),s=(y-.533)/.300;if(uBv.y<0.)s=1.-s;float w=mod(a+1.0472,2.0944)-1.0472,h=.5+w*r/.052;
 if(s>0.&&s<1.&&h>0.&&h<1.){vec4 x=texture2D(tTx,vec2(.0078+s*.7656,.0020+h*.0684));c=mix(c,x.rgb,x.a);gRug=mix(gRug,.26,x.a);}
 float l=exp(-pow((y-.515)/.0045,2.))+exp(-pow((y-.842)/.0045,2.)),v=y-.30-fract(uTi*.55)*.75;totalEmissiveRadiance+=lu*(l*(1.1+4.*go)+exp(-v*v/.0011)*step(.33,y)*.30+go*.50*step(.33,y));}
#endif
else if(z==11){float g=nz(vec3(vB.x*90.,vB.y*7.,vB.z*90.));c=uMad*(.70+.46*g);if(vB.y<.30&&vB.y>.03)c=mix(vec3(.030),vec3(.10),nz(vB*300.));gRug=.26+.3*step(vB.y,.30);if(vB.y>.50&&vB.y<.60&&vBn.z>.2){vec2 q=vec2((vB.y-.55)/.045,vB.x/.016);float e=length(q);c=mix(c,vec3(.05,.03,.02),smoothstep(.08,.0,abs(e-.85))*.8);}}
else if(z==13){c=uMe;gRug=.20;gMet=1.;}
else if(z==14){c=mix(vec3(.010,.012,.018),vec3(.05,.02,.09),pow(1.-abs(vBn.z),2.));gRug=.05;gMet=.55;}
else if(z==24){c=vec3(.016);gRug=.34;}
else if(z==26){c=vec3(.030);gRug=.32;gMet=.6;}
else if(z==25){vec2 q=vU;float g;if(q.y<1.0001){float a=abs(fract(q.y*7.)-.5),b=abs(fract(q.x*3.+.5)-.5);g=min((.5-a)/7.*1.0,b/3.*.9);g=smoothstep(.004,.016,g);c=mix(uCas*.10,uCas,g);float e=min(min(q.x,1.-q.x),min(q.y,1.-q.y));c=mix(uRib*.8,c,smoothstep(.030,.036,e));gRug=.62;}else{float y=q.y-1.;float a=abs(fract(y*5.)-.5);g=smoothstep(.0,.05,.5-a);float r=smoothstep(.0,.02,abs(abs(q.x-.5)-.22)-.006);c=uCas*mix(.12,1.,g)*mix(.35,1.,r);c=mix(uRib*.8,c,smoothstep(.03,.045,min(q.x,1.-q.x)));gRug=.30;}gTela=0.;}
else if(z==27||z==31){vec2 q=z==31?1.-vU:vU;float bo=min(min(q.x,1.-q.x),min(q.y,1.-q.y)*1.5),e=smoothstep(.055,.075,bo),g=min(abs(q.x-.285),abs(q.x-.715)),r=(1.-smoothstep(.008,.018,g))*e;
 c=mix(vec3(.016)*(.7+.6*nz(vB*500.)),uPro*(.95+.08*nz(vB*40.)),e);c*=mix(1.,.30,r);float v=smoothstep(.0,.006,abs(abs(q.x-.5)-.36)-.018)+smoothstep(.0,.02,abs(fract(q.y*7.)-.5)-.20);c*=mix(1.,.25,(1.-clamp(v,0.,1.))*e*step(.16,q.y)*step(q.y,.84));gRug=mix(.88,.27,e*(1.-r));gCav=mix(.55,.8,e);vec4 x=hm(vec2((q.x-.5)/.34+.5,(q.y-.56)/.20+.5));c=mix(c,uPro2,x.a*e);}
else if(z==28){c=uPro*(.66+.42*nz(vB*560.))*(.90+.12*sin(vU.y*170.));gRug=.95;gTela=1.;gCav=.72;vec4 x=hm(vec2((vU.x-.5)/.16+.5,(vU.y-.5)/.62+.5));c=mix(c,uPro2,x.a*.9);}
else if(z==29){c=vec3(.020)*(.7+.6*nz(vB*620.));gRug=.85;gTela=1.;gCav=.66;}
else if(z==30){vec2 q=vU;float a=fract(q.x*2.);c=uPro*(.88+.16*nz(vB*320.));gRug=.50;float k=smoothstep(.0,.012,abs(abs(a-.5)-.40)-.010);c*=mix(.45,1.,k);c=mix(vec3(.018),c,smoothstep(.0,.006,abs(q.y-.30)-.045));vec4 x=hm(vec2((a-.5)/.42+.5,(q.y-.60)/.17+.5));c=mix(c,uPro2,x.a);}
#ifdef HEROE
else if(z==35){vec2 p=vU*2.-1.;float r=length(p),a=atan(p.y,p.x),f=abs(fract(a*1.9099+floor(r*3.)*.5)-.5)*2.;c=mix(vec3(.05,.22,1.),vec3(.004,.030,.42),smoothstep(.0,1.,r*.8-p.y*.35))*(.62+.75*f*f);float s=abs(length(vec2(abs(p.x)-1.62,p.y*.9))-.95);c=mix(c,vec3(.30,.50,1.),(1.-smoothstep(.02,.05,s))*step(r,.95)*.8);gRug=.07;gMet=.0;totalEmissiveRadiance+=c*.10;}
#endif
else if(z==41){c=(uPelo*(1.2+2.4*vU.x)+vec3(.030,.0185,.0120)*vU.x*vU.x)*(.45+1.5*vU.y);gRug=mix(.58,.36,vU.y);}
else if(z==42){float b=texture2D(tBar,vU).r,n=nz(vec3(vU*vec2(560.,430.),5.));if(b<.42+.5*n)discard;c=uPelo*(.35+1.1*n);gRug=.9;}
else if(z==43){float f=fract(vU.x*2.+vU.y),g=sin(f*3.1416),h=nz(vec3((f+vU.x*2.)*9.,vU.y*2.6,2.)),e=smoothstep(1.74,1.585,vB.y);c=mix(uPelo*1.25,vec3(.082,.041,.020),e*.62)*(.45+.75*h)*(.30+.85*g);gN=vec2(.86,.5)*(f-.5)*-1.25;gFor=1.;gRug=.60;gCav=.55+.3*g;}
else if(z==15){float h=nz(vec3(vU.x*40.,vU.y*60.,2.));c=uPelo*(.55+.9*h)*(.75+.5*step(.5,fract(vU.x*3.+vU.y*26.)));gRug=.62;}
diffuseColor.rgb=c;}`;
  const FN = `if(gFor>0.){vec2 g=gN;float zz=sqrt(max(.05,1.-dot(g,g)));normal=normalize(tbn*vec3(g*gFor*normalScale,zz));}\nif(gRel!=vec2(0.)){vec3 dx=dFdx(vB),dy=dFdy(vB);vec3 vx=dFdx(-vViewPosition),vy=dFdy(-vViewPosition);float de=dx.x*dy.y-dy.x*dx.y;if(abs(de)>1e-9){vec3 tx=(vx*dy.y-vy*dx.y)/de,ty=(vy*dx.x-vx*dy.x)/de;normal=normalize(normal+normalize(tx)*gRel.x+normalize(ty)*gRel.y);}}`;
  const FA = `float ao=vZ.y,cv=clamp(1.+(gCav-.8)*2.4,.25,1.12);{float a=mix(1.,ao,gPiel>.5?.88:.80);reflectedLight.indirectDiffuse*=a*cv;reflectedLight.indirectSpecular*=a*a*cv;reflectedLight.directDiffuse*=mix(1.,ao,.30)*mix(1.,cv,.62);reflectedLight.directSpecular*=mix(1.,ao,.5)*min(1.,cv);
float f=pow(1.-saturate(dot(normal,geometryViewDir)),3.);if(gTela>.5)reflectedLight.indirectDiffuse+=diffuseColor.rgb*f*.09;if(gPiel>.5){reflectedLight.indirectDiffuse*=vec3(1.06,.99,.95);reflectedLight.indirectDiffuse+=diffuseColor.rgb*vec3(1.,.40,.22)*f*.07;}}`;
  // la piel deja pasar un poco de luz roja por el borde de la sombra
  const FL = () => THREE.ShaderChunk.lights_physical_pars_fragment.replace('reflectedLight.directDiffuse += irradiance * BRDF_Lambert( material.diffuseColor );', `if(gPiel>.5){float w=dot(geometryNormal,directLight.direction);vec3 k=vec3(.36,.15,.09);vec3 e=clamp((w+k)/(1.+k),0.,1.);reflectedLight.directDiffuse+=e*e*(1.+.35*(1.-e))*directLight.color*BRDF_Lambert(material.diffuseColor);}else reflectedLight.directDiffuse+=irradiance*BRDF_Lambert(material.diffuseColor);`);
  const lin3 = a => new THREE.Vector3(a[0], a[1], a[2]);
  // tono: la cara trae su piel; el ajuste la lleva hacia el tono pedido sin perder la foto
  const TONOS = [[.62, .345, .205], [.47, .235, .125], [.335, .150, .075], [.205, .085, .044], [.105, .042, .024]];
  Pel.tonoDe = i => { const m = Pel.info.caras[i].mejilla; let b = 0, e = 9; TONOS.forEach((t, k) => { const q = Math.abs(Math.log(m[1] / t[1])); if (q < e) { e = q; b = k; } }); return b; };
  const pielDe = o => { const F = Pel.info.caras[o.cara || 0], m = F.mejilla; let k = [1, 1, 1]; if (o.piel !== undefined && o.piel !== null) { const t = TONOS[clamp(Math.round(o.piel), 0, 4)], n = Pel.tonoDe(o.cara || 0); if (n !== Math.round(o.piel)) k = m.map((x, j) => lerp(1, t[j] / x, .88)); } const f = F.f || (F.f = 1); return { cara: k.map(x => x * f), brazo: m.map((x, j) => x * k[j] * .92 / Pel.info.brazo[j]) }; };
  Pel.material = o => {
    const p = pielDe(o), h = o.tipo === 'heroe', c = Pel.lejos(o.cara || 0), tu_ = o.barba === Barba.TUPIDA, b = [[0, 0, 0], [0, 0, 1], [0, 1, 0], [1, 0, 0], [1, 0, 0]][o.barba || 0];
    const u = { tN: { value: T.n }, tC: { value: T.c }, tCar: { value: T.caras }, tCarN: { value: T.cn }, tBar: { value: tu_ ? Barba.textura() : T.bar }, uTre: { value: V() }, tOjo: { value: T.ojo }, tTx: { value: o.texto }, uCaja: { value: new THREE.Vector4((c % 4) / 4, 1 - (Math.floor(c / 4) + 1) / 3, 1 / 4, 1 / 3) }, uTin: { value: lin3(p.cara) }, uTinB: { value: lin3(p.brazo) }, uBar: { value: V(...b) }, uPelo: { value: C3(o.pelo || '#17110e') }, uCam: { value: C3(o.camisa) }, uPan: { value: C3(o.pantalon) }, uRib: { value: C3(o.ribete) }, uRiP: { value: o.franja ?? 1 }, uRay: { value: o.rayas ? 1 : 0 }, uRaC: { value: C3(o.rayaC || o.ribete) }, uGor: { value: C3(o.gorra) }, uVis: { value: C3(o.visera) }, uCas: { value: C3(o.casco || o.gorra) }, uZap: { value: C3(o.zapato || '#1b1c20') }, uSue: { value: C3(o.suela || '#8d8f94') }, uCor: { value: C3(o.correa || '#121214') }, uCue: { value: C3(o.cuero || '#7a3f18') }, uGua: { value: C3(o.guantilla || '#e8e8ea') }, uGuK: { value: o.guantillas ? 1 : 0 }, uMan: { value: C3(o.manga || o.franela || o.gorra || '#111') }, uMaK: { value: o.mangas || 0 }, uFra: { value: C3(o.franela || o.gorra || '#111') }, uCal: { value: C3(o.calceta || o.gorra || '#111') }, uMed: { value: o.medias ? 1 : 0 }, uGor2: { value: o.gordo || 0 }, uFue: { value: o.fuerte ?? .006 }, uPol: { value: o.polvo || 0 }, uW: { value: V(...D._.mL[0]) }, uWd: { value: V(...D._.mL[2]) }, uMad: { value: C3(o.madera || '#b07a3f') }, uMe: { value: C3(o.metal || '#e0a63c') }, uOj: { value: V(...D._.ojos[0]) }, uGes: { value: V() }, ...Cuerpo.forma(o.forma | 0, D._, BI), tZap: { value: T.c }, tZaD: { value: T.n }, uZaR: { value: new THREE.Vector4(0, 0, 1, 1) }, uZaK: { value: new THREE.Vector4() }, uBv: { value: new THREE.Vector2(o.bv ? 1 : 0, o.zurdo ? -1 : 1) }, uBvT: { value: -99 }, uTi: Mo.tiempo, uZaE: { value: new THREE.Color() }, uPro: { value: C3(o.prot || '#1d4fc0') }, uPro2: { value: C3(o.prot && Prot.clara(o.prot) ? '#121316' : '#f4f3ee') } };
    const m = new THREE.MeshStandardMaterial({ normalMap: T.n, roughness: 1, metalness: 1 }); m.userData.u = u; m.normalScale.set(1.1, 1.1); m.defines = { ...m.defines, T_: '2048.' }; if (h) m.defines.HEROE = 1;
    m.onBeforeCompile = s => {
      Object.assign(s.uniforms, u); s.vertexShader = s.vertexShader.replace('#include <common>', VS + Cuerpo.VS(nb)).replace('#include <begin_vertex>', VB + Cuerpo.VB(nb));
      s.fragmentShader = s.fragmentShader.replace('#include <common>', FC).replace('#include <map_fragment>', FM).replace('#include <roughnessmap_fragment>', 'float roughnessFactor=gRug;').replace('#include <metalnessmap_fragment>', 'float metalnessFactor=gMet;').replace('#include <normal_fragment_maps>', FN).replace('#include <aomap_fragment>', FA).replace('#include <lights_physical_pars_fragment>', FL());
    };
    m.customProgramCacheKey = () => 'pel5' + (h ? 'h' : ''); return m;
  };
  // Letras del uniforme, como cosidas: nombre del equipo en cursiva con su rabo, número de bloque y apellido en la espalda
  const letras = async () => { try { const L = await Carga.json(d + 'letras.json'); await Promise.all(Object.entries(L).map(async ([n, b]) => { const t = atob(b), u = new Uint8Array(t.length); for (let i = 0; i < u.length; i++) u[i] = t.charCodeAt(i); const f = new FontFace(n, u.buffer); await f.load(); document.fonts.add(f); })); } catch (e) { console.warn('letras', e); } };
  Pel.texto = o => lienzo(o.chico ? 256 : 1024, o.chico ? 512 : 2048, (x, w, h) => { const k = w / 512; x.setTransform(k, 0, 0, k, 0, 0); w = 512; h = 1024;
    const CU = 'Molle,"Saira Condensed","Arial Narrow",cursive', BL = 'Graduate,"Saira Condensed","Arial Narrow",sans-serif'; x.clearRect(0, 0, w, h); x.textAlign = 'center'; x.textBaseline = 'alphabetic'; x.lineJoin = 'round'; const ne = (n, v) => { if (n in x) x[n] = v; };
    // número o apellido de bloque: la letra fina se engorda con su propio trazo y se rodea del segundo color
    const bloque = (t, px, X, Y, max, gor, bor, esp = 0) => { x.font = `${px}px ${BL}`; ne('letterSpacing', esp + 'px'); x.lineJoin = 'miter'; x.miterLimit = 3; const W = x.measureText(t).width, f = Math.min(1, max / W); x.save(); x.translate(X, Y); x.scale(f, 1); if (bor && o.borde !== '#0000') { x.lineWidth = gor + bor * 2; x.strokeStyle = o.borde; x.strokeText(t, 0, 0); } x.lineWidth = gor; x.strokeStyle = x.fillStyle = o.letra; x.strokeText(t, 0, 0); x.fillText(t, 0, 0); x.restore(); ne('letterSpacing', '0px'); x.lineJoin = 'round'; };
    const frente = () => { // 512 = 42 cm de tela
      const p = o.pecho || ''; if (p && o.blo) { // letras de bloque en arco
        const T_ = p.toUpperCase(), R = 640; let px = 96; x.font = `${px}px ${BL}`; const W0 = [...T_].reduce((s, c) => s + x.measureText(c).width + 5, -5); px = Math.min(px, 96 * 366 / W0); x.font = `${px}px ${BL}`; const e = 5 * px / 96, w_ = [...T_].map(c => x.measureText(c).width + e), W = w_.reduce((a, b) => a + b, -e);
        x.lineJoin = 'miter'; x.miterLimit = 3; for (const k of [1, 0]) { if (k && o.borde === '#0000') continue; let u = -W / 2; [...T_].forEach((c, i) => { const a = (u + (w_[i] - e) / 2) / R; u += w_[i]; x.save(); x.translate(256 + R * Math.sin(a), 206 + R * (1 - Math.cos(a))); x.rotate(a); x.lineWidth = px * (k ? .20 : .085); x.strokeStyle = k ? o.borde : o.letra; x.fillStyle = o.letra; x.strokeText(c, 0, 0); if (!k) x.fillText(c, 0, 0); x.restore(); }); } x.lineJoin = 'round';
      } else if (p) { x.save(); x.translate(256, 196); x.rotate(-.13); x.font = `100px ${CU}`; const W = x.measureText(p).width, px = Math.min(128, 100 * 352 / W); x.font = `${px}px ${CU}`; const A = x.measureText(p).width; x.lineWidth = px * (o.trazo || .15); x.strokeStyle = o.borde; const rabo = () => { x.beginPath(); x.moveTo(A * .47, px * .10); x.bezierCurveTo(A * .30, px * .36, -A * .10, px * .30, -A * .40, px * .47); x.bezierCurveTo(-A * .12, px * .40, A * .22, px * .52, A * .50, px * .12); x.closePath(); }; if (o.borde !== '#0000') { rabo(); x.stroke(); x.strokeText(p, 0, 0); } x.fillStyle = o.letra; rabo(); x.fill(); x.lineWidth = px * .022; x.strokeStyle = o.letra; x.strokeText(p, 0, 0); x.fillText(p, 0, 0); x.restore(); }
      if (o.num !== '' && o.num !== undefined) bloque(String(o.num), 100, 362, 372, 128, 13, 6); if (o.ve) Cr.pinta(x, 403, 67, 26); };
    const espalda = () => { x.save(); x.translate(0, 512); const e = (o.apellido || '').toUpperCase(); if (e && o.ve) { x.font = `54px ${BL}`; ne('letterSpacing', '3px'); const w = Math.min(278, x.measureText(e).width); ne('letterSpacing', '0px'); bloque(e, 54, 256 - 27, 118, 278, 5, 0, 3); Cr.pinta(x, 256 - 27 + w / 2 + 34, 98, 25); } else if (e) bloque(e, 54, 256, 118, 330, 5, 0, 3); if (o.num !== '' && o.num !== undefined) bloque(String(o.num), 236, 256, 398, 300, 32, 12, 4); x.restore(); };
    if (o.bv) { x.save(); x.clearRect(0, 950, 410, 74); Cr.viral(x, 200, 987, 44, 380); x.restore(); } // el nombre del bate de los creadores
    const lado = f => { if (!o.zurdo) return f(); x.save(); x.translate(512, 0); x.scale(-1, 1); f(); x.restore(); }; lado(frente); lado(espalda);
    if (o.prot) { x.save(); x.clearRect(410, 940, 102, 84); if (o.zurdo) { x.translate(922, 0); x.scale(-1, 1); } x.font = '900 66px "Saira Condensed","Arial Narrow",sans-serif'; x.fillStyle = '#fff'; x.fillText('HM', 461, 1005, 92); x.restore(); } // la marca, en los protectores
    // gorra: cuadro de 128x102 en la esquina de abajo de la mitad del frente
    const ini = o.ini || ''; x.clearRect(0, 410, 130, 102); if (ini) { x.save(); if (o.zurdo) { x.translate(128, 0); x.scale(-1, 1); } const cur = ini.length < 3 && !o.iniB; x.font = cur ? `${ini.length > 1 ? 84 : 104}px ${CU}` : `900 ${o.iniB ? 96 : 58}px "Saira Condensed","Arial Narrow",sans-serif`; x.strokeStyle = o.gBorde; x.lineWidth = 12; x.fillStyle = o.gLetra; const Y = cur ? 488 : 482; if (o.gBorde !== '#0000') x.strokeText(ini, 64, Y, 118); x.lineWidth = 3; x.strokeStyle = o.gLetra; x.strokeText(ini, 64, Y, 118); x.fillText(ini, 64, Y, 118); x.restore(); }
  });
  const clip = n => { const c = A.c[n]; if (c.q) return c; const N = c[0]; return A.c[n] = { q: new Int16Array(abuf, c[2], N * A.b.length * 4), p: new Int16Array(abuf, c[3], N * 3), b: c.length > 4 ? new Int16Array(abuf, c[4], N * 6) : null, n: N, f: c[1], d: N / c[1] }; };
  Pel.dur = n => clip(n).d; Pel.ev = n => A.ev[n]; Pel.vel = n => A.vel[n]; Pel.guardia = m => m.o.bt ? 'guardia' + m.o.bt : 'guardia'; Pel.carga = m => m.o.bt ? 'carga' + m.o.bt : 'carga'; Pel.lanza = m => m.o.pt ? 'lanza1' : 'lanza';
  const nueva = () => ({ q: new Float32Array(27 * 4).fill(0).map((_, i) => i % 4 === 3 ? 1 : 0), p: new Float32Array(3), b: new Float32Array(6), hb: 0 });
  function muestra(n, t, ciclo, o) { // lee la pose del movimiento n en el segundo t
    const c = clip(n), K = A.b.length; let f = t * c.f; if (ciclo) { f %= c.n; if (f < 0) f += c.n; } else f = clamp(f, 0, c.n - 1.0001); const i = Math.floor(f), j = ciclo ? (i + 1) % c.n : Math.min(i + 1, c.n - 1), u = f - i;
    for (let k = 0; k < K; k++) { const a = (i * K + k) * 4, b = (j * K + k) * 4, d = A.b[k] * 4; let s = 0; for (let m = 0; m < 4; m++) s += c.q[a + m] * c.q[b + m]; s = s < 0 ? -1 : 1; let l = 0; for (let m = 0; m < 4; m++) { const v = c.q[a + m] * (1 - u) + c.q[b + m] * u * s; o.q[d + m] = v; l += v * v; } l = 1 / Math.sqrt(l); for (let m = 0; m < 4; m++) o.q[d + m] *= l; }
    for (let m = 0; m < 3; m++) o.p[m] = (c.p[i * 3 + m] * (1 - u) + c.p[j * 3 + m] * u) / 4000; o.hb = c.b ? 1 : 0; if (c.b) for (let m = 0; m < 6; m++) o.b[m] = (c.b[i * 6 + m] * (1 - u) + c.b[j * 6 + m] * u) / (m < 3 ? 8000 : 32000); return o;
  }
  function funde(a, b, w, o) { for (let k = 0; k < 27; k++) { const d = k * 4; let s = 0; for (let m = 0; m < 4; m++) s += a.q[d + m] * b.q[d + m]; s = s < 0 ? -1 : 1; let l = 0; for (let m = 0; m < 4; m++) { const v = a.q[d + m] * (1 - w) + b.q[d + m] * w * s; o.q[d + m] = v; l += v * v; } l = 1 / Math.sqrt(l || 1); for (let m = 0; m < 4; m++) o.q[d + m] *= l; } for (let m = 0; m < 3; m++) o.p[m] = lerp(a.p[m], b.p[m], w); if (b.hb) { for (let m = 0; m < 6; m++) o.b[m] = a.hb ? lerp(a.b[m], b.b[m], w) : b.b[m]; o.hb = 1; } else o.hb = a.hb && w < .5 ? (o.b.set(a.b), 1) : 0; return o; }
  const tA = nueva(), tB = nueva(), tC = nueva(), tD = nueva(), tE = nueva(), copia_ = (a, b) => { b.q.set(a.q); b.p.set(a.p); b.b.set(a.b); b.hb = a.hb; };
  Pel.crear = o => {
    if (o.alto === undefined) Object.assign(o, o.gordo ? { alto: 1, forma: 0 } : Cuerpo.otro(o)); // los de la computadora: cada uno con su cuerpo
    const g = new THREE.Group(), hu = [], h = o.tipo === 'heroe', mat = Pel.material(o), al = o.alto || 1; g.userData.o = o;
    for (let i = 0; i < nb; i++) { const b = new THREE.Bone(), p = D._.p[i], j = D._.j[i]; b.position.set(...(p < 0 ? j : j.map((x, k) => x - D._.j[p][k]))); hu.push(b); } D._.p.forEach((p, i) => p >= 0 && hu[p].add(hu[i]));
    if (al !== 1) { hu[0].scale.setScalar(al); hu[BI.cabeza].scale.setScalar(al ** -.5); } // la estatura: crece todo, y la cabeza menos
    const inv = D._.j.map(j => new THREE.Matrix4().makeTranslation(-j[0], -j[1], -j[2])), sk = new THREE.Skeleton(hu, inv), I4 = new THREE.Matrix4(); g.add(hu[0]);
    const piezas = {}, pieza = (n, k = n, G = geo(n)) => { if (piezas[k]) return piezas[k]; const m = new THREE.SkinnedMesh(G, mat); m.bind(sk, I4); m.castShadow = true; m.receiveShadow = h || !!o.fino; m.frustumCulled = !h; if (k === 'guante' || k === 'mascotin') m.boundingSphere = G.boundingSphere; g.add(m); return piezas[k] = m; };
    const P = { g, hu, mat, o, piezas, sk, pose: nueva(), ant: nueva(), act: null, t: 0, mezcla: 0, tm: 0, puno: [.35, .35], lleva: true, risa: 0, pest: rnd(1, 4) }, fino = h || o.fino, c = o.cara || 0, zp = !Zap.listo ? 0 : o.zap ?? Zap.azar(o), zc = `${o.medias ? 'm' : ''}${o.zurdo ? 'z' : ''}`, zl = zp === 9 ? 8 : zp, zf = zp ? `#${zp}${zc}` : ''; let nc = (fino ? 'cuerpo' : 'cuerpo_n') + (zl ? `#${zl}${zc}` : ''); o.zp = zp; // los spikes van cosidos al cuerpo
    if (zp) { const u = mat.userData.u, l = Zap.lejos(zl), t = Zap.tinte(zl, o); u.tZap.value = l.c; u.tZaD.value = l.d; u.uZaR.value.set(...l.r); if (t) { u.uZaK.value.copy(t.k); u.uZaE.value.copy(t.t); } }
    pieza(nc, 'cuerpo'); pieza(`cab${Pel.lejos(c)}_n`, 'cabeza'); const hc = h || c > 11;
    // de cerca, los tuyos en grande
    if (h && zp) { const alta = q => { if (P.fuera) return; const u = mat.userData.u; nc = 'cuerpo' + zf + 'h'; piezas.cuerpo.geometry = geo(nc); u.tZap.value = q.c; u.tZaD.value = q.d; u.uZaR.value.set(0, 0, 1, 1); if (zp === 9) u.uZaK.value.set(...Zap.LUZ, -1); Zap.usa(zp); }; P.zap = Zap.alta(zp).then(alta).catch(() => {}); } if (o.medias) pieza('medias');
    if (hc) { const alta = q => { if (P.fuera) return; piezas.cabeza.geometry = q.g; if (o.barba === Barba.TUPIDA) { const G = Barba.geo(q.g, c + (h ? 'h' : 'n'), h), k = pieza('barba', 'barba', G); k.geometry = G; k.castShadow = false; } const u = mat.userData.u; u.tCar.value = q.c; u.tCarN.value = q.n; u.uCaja.value.set(0, 0, 1, 1); }; HD[c]?.ok ? alta(HD[c].ok) : Pel.cara(c).then(alta).catch(() => {}); }
    if (o.tipo === 'rec' || o.receptor) for (const n of ['cascoR', 'careta', 'peto', 'canilleras', 'mascotin']) pieza(n); if (o.tipo === 'amp') pieza('careta');
    if (o.tipo !== 'corr' && o.tipo !== 'rec' && !o.receptor) pieza(fino ? 'gorra' : 'gorra_n', 'gorra'); if (h || o.tipo === 'corr') { pieza(h ? 'casco' : 'casco_n', 'casco').visible = !h; }
    if (o.tipo === 'npc' && !o.sinGuante || o.guante) pieza(fino ? 'guanteL' : 'guanteL_n', 'guante'); if (o.lentes) pieza('lentes'); if (o.cadena) pieza('cadena'); if (o.dije && h) pieza('dije', 'dije', Cr.dije()); if (o.trenzas > 1) pieza('trenzas', 'trenzas', Barba.trenzas(BI)); else if (o.trenzas) pieza('trenzas'); if (o.barba === Barba.TUPIDA) pieza('barba', 'barba', hc && HD[c]?.ok ? Barba.geo(HD[c].ok.g, c + (h ? 'h' : 'n'), h) : Barba.geo(geo(`cab${Pel.lejos(c)}_n`), Pel.lejos(c) + 'n')).castShadow = false;
    if (o.prot) { if (o.cod || o.esq || o.mun) pieza('prot', 'prot', Prot.geo(o)); if (o.qui && h) pieza('quijada', 'quijada', Prot.quijada()).visible = false; if (o.mit && h) pieza('miton', 'miton', Prot.miton()).visible = false; }
    P.casco = v => { if (piezas.gorra) piezas.gorra.visible = v === false; if (piezas.casco) piezas.casco.visible = !!v; if (piezas.quijada) piezas.quijada.visible = !!v; };
    P.prote = v => { const g = piezas.prot; if (!g || !o.cod) return; if (v || o.esq || o.mun) g.geometry = Prot.geo(v ? o : { esq: o.esq, mun: o.mun, medias: o.medias, zp }); g.visible = !!(v || o.esq || o.mun); }; // con la codera o sin ella
    P.miton = v => { if (!piezas.miton) return false; piezas.miton.visible = !!v; if (v) P.puno[0] = .04; return true; }; // se lo pone cuando ya está en base // null: sin nada en la cabeza
    P.cascoSuelto = S => { const G = new THREE.Group(), m = new THREE.Mesh(geo(h ? 'casco' : 'casco_n'), mat); m.position.set(0, -1.80, -.01); m.castShadow = true; G.add(m); if (piezas.quijada) { const q = new THREE.Mesh(piezas.quijada.geometry, mat); q.position.copy(m.position); G.add(q); } S.add(G); return G; };
    P.gorraSuelta = S => { if (!piezas.gorra) return null; const g = new THREE.Group(), m = new THREE.Mesh(piezas.gorra.geometry, mat); m.position.set(0, -1.80, -.01); m.castShadow = true; g.add(m); g.visible = false; S.add(g); return g; }; // para llevarla en la mano
    P.lanzaBate = S => { if (!P.bate) return null; P.bb.updateWorldMatrix(true, false); const m = new THREE.Mesh(P.bate.geometry, mat), q = new THREE.Quaternion(), e = V(); P.bb.matrixWorld.decompose(m.position, q, e); m.quaternion.copy(q); m.castShadow = true; S.add(m); P.lleva = false; P.bate.visible = false; return m; };
    if (o.bate) { P.bate = new THREE.SkinnedMesh(o.bv ? Cr.bate() : geo('bate'), mat); const bb = new THREE.Bone(); P.bb = bb; bb.scale.setScalar(al); g.add(bb); const sb = new THREE.Skeleton(Array(nb).fill(bb), Array.from({ length: nb }, () => new THREE.Matrix4())); P.bate.bind(sb, I4); P.bate.castShadow = true; P.bate.frustumCulled = false; g.add(P.bate); }
    // reproduce un movimiento; al cambiar, funde desde la pose actual
    P.anim = (n, { t = 0, ciclo = false, vel = 1, mezcla = .22, igual = false } = {}) => { if (P.act === n && !igual) { P.vel = vel; return P; } if (P.act) { funde(P.pose, P.pose, 0, P.ant); P.mezcla = mezcla; P.tm = 0; } P.act = n; P.t = t; P.ciclo = ciclo; P.vel = vel; P.sw = null; P.des = null; return P; };
    // el movimiento lo llevó lejos de su punto: su punto se muda para donde están los pies, y lo que venga después sale de ahí
    P.asienta = suelo => {
      const a = g.rotation.y, [x, , z] = P.pose.p, X = x * al * g.scale.x, Z = z * al, y0 = g.position.y; if (Math.hypot(x, z) < .01) return P; g.position.x += Math.cos(a) * X + Math.sin(a) * Z; g.position.z += -Math.sin(a) * X + Math.cos(a) * Z; if (suelo) g.position.y = suelo(g.position.x, g.position.z); const dy = (g.position.y - y0) / al;
      for (const o of [P.pose, P.ant]) { o.p[0] -= x; o.p[1] -= dy; o.p[2] -= z; } const d = P.des || [0, 0, 0]; P.des = [d[0] + x, d[1] + dy, d[2] + z]; return P;
    };
    P.gesto = (n, { ciclo = false, max = 1, tronco = .55, vel = 1 } = {}) => { P.encima = n ? { n, t: 0, ciclo, max, tronco, vel } : null; return P; }; // un gesto de los brazos y la cabeza por encima de lo que hagan las piernas
    P.swing = (x, y, t = 0, vel = 1, mezcla = .05) => { if (al !== 1) { x = ((.66 + .64 * x) / al - .66) / .64; y = ((.42 + .86 * y) / al - .42) / .86; } Remate.arma(); P.anim('sw', { t, vel, mezcla, igual: true }); P.sw = [clamp(x) * 2, clamp(y) * 2]; P.swk = o.bt === 11 && Adios.arma() ? 'k' : ''; return P; };
    P.tick = dt => {
      P.t += dt * P.vel / (al !== 1 && (P.act === 'corre' || P.act === 'trote' || P.act === 'camina') ? al : 1); let s; { const va_ = P.sw ? smooth(clamp((P.t - (P.swk ? Adios.ABRE : Remate.T0)) / .12)) * (1 - smooth(clamp((P.t - Remate.VUELVE - .3) / .25))) : 0; P.abre = P.abre ? lerp(P.abre, va_, 1 - Math.exp(-14 * dt)) : va_; if (P.abre < .02) P.abre = 0; }
      if (P.sw) { const [x, y] = P.sw, a = Math.min(1, Math.floor(y)), b = Math.min(1, Math.floor(x)), u = x - b, v = y - a, z = P.swk; muestra(`sw${a}${b}${z}`, P.t, false, tA); muestra(`sw${a}${b + 1}${z}`, P.t, false, tB); funde(tA, tB, u, tC); muestra(`sw${a + 1}${b}${z}`, P.t, false, tA); muestra(`sw${a + 1}${b + 1}${z}`, P.t, false, tB); funde(tA, tB, u, tD); s = funde(tC, tD, v, tA); } else s = muestra(P.act, P.t, P.ciclo, tA); if (P.des) for (let m = 0; m < 3; m++) s.p[m] -= P.des[m];
      if (P.encima) { const c = P.encima; c.t += dt * (c.vel || 1); const D_ = Pel.dur(c.n), w = c.max * smooth(c.t / .22) * (c.ciclo && !c.fin ? 1 : 1 - smooth((c.t - (c.fin ?? D_ - .26)) / .26)); if (!c.ciclo && c.t > D_ || c.fin && c.t > c.fin + .3) P.encima = null; else if (w > .003) { muestra(c.n, c.t, !!c.ciclo, tE); if (s !== tA) copia_(s, tA); s = tA; for (let k = 1; k < 19; k++) { const d = k * 4, u = k < 5 ? w * c.tronco : w; let q = 0; for (let m = 0; m < 4; m++) q += s.q[d + m] * tE.q[d + m]; q = q < 0 ? -1 : 1; let l = 0; for (let m = 0; m < 4; m++) { const x = s.q[d + m] * (1 - u) + tE.q[d + m] * u * q; s.q[d + m] = x; l += x * x; } l = 1 / Math.sqrt(l || 1); for (let m = 0; m < 4; m++) s.q[d + m] *= l; } } }
      if (P.mezcla > 0) { P.tm += dt; const w = smooth(P.tm / P.mezcla); if (w >= 1) P.mezcla = 0; else s = funde(P.ant, s, w, tB); }
      funde(s, s, 0, P.pose); P.aplica(); if (h) gesto(dt); if (o.trenzas > 1) Barba.cuelga(P, dt);
    };
    const RISA = { celebra: [.35, .9], baila: [.22, 1], baila2: [.22, 1], festeja: [.4, .9], brinca: [.5, .9], brinca2: [.5, .9], cadenon: [.3, .9], cielo: [.12, .6], admira: [0, .35], alcielo: [.12, .55], desafora: [.85, .45], abraza: [.35, 1], abrazaz: [.35, 1], fuerza: [.8, .3], llama: [.45, .9], corre: [.22, 0], menu: [0, .10], parado: [0, .0] };
    const gesto = dt => { const e = mat.userData.u.uGes.value, [b, r] = P.gestoFijo || RISA[P.act] || [0, 0]; P.pest -= dt; if (P.pest < -.16) P.pest = rnd(1.6, 5); e.x = .13 + .87 * (P.pest < 0 ? Math.sin(clamp(-P.pest / .16) * Math.PI) : 0); const k = 1 - Math.exp(-7 * Math.max(0, dt)); e.y += (b * (.75 + .25 * Math.sin(P.t * 9)) - e.y) * k; e.z += (r - e.z) * k; };
    P.aplica = () => {
      const gu = piezas.guante || piezas.mascotin; if (gu) { const q = gu.visible ? sinMano(nc) : geo(nc); if (piezas.cuerpo.geometry !== q) piezas.cuerpo.geometry = q; }
      const s = P.pose; for (const k of A.b) hu[k].quaternion.set(s.q[k * 4], s.q[k * 4 + 1], s.q[k * 4 + 2], s.q[k * 4 + 3]); const j = D._.j[0]; hu[0].position.set(j[0] + s.p[0], j[1] + s.p[1], j[2] + s.p[2]); if (h) piso(); if (al !== 1) hu[0].position.multiplyScalar(al);
      for (const [S, k, sg, mk] of [['L', 0, 1, D._.mL], ['R', 1, -1, D._.mR]]) { const c = k ? P.puno[1] * (1 - .8 * (P.abre || 0)) : piezas.miton?.visible ? .04 : P.puno[0]; va.set(...mk[1]); hu[BI['dedos' + S]].quaternion.setFromAxisAngle(va, sg * c * 1.45); hu[BI['dedos2' + S]].quaternion.setFromAxisAngle(va, sg * c * 1.75); vb.set(...mk[2]); hu[BI['pulgar' + S]].quaternion.setFromAxisAngle(vb, -sg * c * .75); }
      if (P.mira) { hu[0].updateMatrixWorld(true); const cu = hu[BI.cuello], ca = hu[BI.cabeza]; ca.getWorldPosition(va); vb.copy(P.mira).sub(va); g.getWorldQuaternion(q0).invert(); vb.applyQuaternion(q0); vc.setFromMatrixColumn(hu[BI.col2].matrixWorld, 2).normalize().applyQuaternion(q0); if (g.scale.x < 0) { vb.x = -vb.x; vc.x = -vc.x; } let y = Math.atan2(vb.x, vb.z) - Math.atan2(vc.x, vc.z); y = Math.atan2(Math.sin(y), Math.cos(y)); const pt = clamp(-Math.atan2(vb.y, Math.hypot(vb.x, vb.z)), -.9, .6); y = clamp(y, -1.25, 1.25); P.my = lerp(P.my || 0, y, .14); P.mp = lerp(P.mp || 0, pt, .14); q1.setFromEuler(new THREE.Euler(P.mp * .45, P.my * .45, 0, 'YXZ')); cu.quaternion.slerp(q1, .85); ca.quaternion.slerp(q1, .85); }
      if (P.alcance?.w > .01) alcanza(P.alcance.p, P.alcance.w);
      if (P.bate) { P.bate.visible = !!s.hb && P.lleva; if (s.hb) { vb.set(s.b[3], s.b[4], s.b[5]).normalize(); P.bb.position.set(s.b[0], s.b[1], s.b[2]).multiplyScalar(al); P.bb.quaternion.setFromUnitVectors(YY, vb); } }
    };
    // los pies de tu pelotero no se entierran: la punta se dobla contra el suelo y, si hace falta, el tobillo sube y la rodilla se acomoda
    const piso = () => {
      const y0 = -g.position.y / al; if (Math.abs(y0) > .1) return; // en la lomita el suelo no es parejo
      const X = Pel.pi ||= { v: Array.from({ length: 9 }, () => V()), q: Array.from({ length: 6 }, () => new THREE.Quaternion()) }, v = X.v, q = X.q, Q0 = hu[0].quaternion;
      for (const S of 'LR') {
        const a = hu[BI['muslo' + S]], b = hu[BI['pierna' + S]], c = hu[BI['pie' + S]], d = hu[BI['punta' + S]], Qa = q[0].copy(Q0).multiply(a.quaternion), Qb = q[1].copy(Qa).multiply(b.quaternion), Qc = q[2].copy(Qb).multiply(c.quaternion);
        const A = v[0].copy(a.position).applyQuaternion(Q0).add(hu[0].position), B = v[1].copy(b.position).applyQuaternion(Qa).add(A), C = v[2].copy(c.position).applyQuaternion(Qb).add(B); let y = v[3].copy(d.position).applyQuaternion(Qc).add(C).y - y0; const sube = Math.min(.2, .032 - y);
        if (sube > .001) {
          const u1 = v[4].copy(B).sub(A), l1 = u1.length(), u2 = v[5].copy(C).sub(B), l2 = u2.length(); u1.divideScalar(l1); u2.divideScalar(l2); C.y += sube; const w = v[6].copy(C).sub(A), L = clamp(w.length(), Math.abs(l1 - l2) + .02, l1 + l2 - .002); w.normalize();
          const p = v[7].copy(u1).addScaledVector(w, -u1.dot(w)); if (p.lengthSq() < 1e-6) p.set(0, 0, 1).addScaledVector(w, -w.z); p.normalize(); const k = clamp((l1 * l1 + L * L - l2 * l2) / (2 * l1 * L), -1, 1), n1 = v[8].copy(w).multiplyScalar(k).addScaledVector(p, Math.sqrt(1 - k * k)), n2 = w.multiplyScalar(L).addScaledVector(n1, -l1).normalize();
          Qa.premultiply(q[3].setFromUnitVectors(u1, n1)); Qb.premultiply(q[3].setFromUnitVectors(u2, n2)); a.quaternion.copy(q[3].copy(Q0).invert()).multiply(Qa); b.quaternion.copy(q[3].copy(Qa).invert()).multiply(Qb); c.quaternion.copy(q[3].copy(Qb).invert()).multiply(Qc); y += sube;
        }
        const w = v[4].set(S === 'L' ? .249 : -.249, 0, .9685).applyQuaternion(Qc), lim = -clamp((y - .034) / .09); if (w.y > lim - .01) continue; const r = Math.hypot(w.x, w.z); if (r < .05) continue;
        const h2 = Math.sqrt(1 - lim * lim) / r, w2 = v[5].set(w.x * h2, lim, w.z * h2), R = q[3].setFromUnitVectors(w, w2), an = 2 * Math.acos(Math.min(1, Math.abs(R.w))); if (an > 1.2) R.slerp(q[4].identity(), 1 - 1.2 / an); d.quaternion.premultiply(q[5].copy(Qc).invert().multiply(R).multiply(Qc));
      }
    };
    // el brazo del mascotín llega solo hasta un punto: el codo se acomoda por debajo y la palma queda de frente a la bola
    const alcanza = (T0, w) => {
      const iS = BI.brazoL, iE = BI.antL, iT = BI.antTL, iH = BI.manoL, J = D._.j, mk = D._.mL, X = Pel.ik ||= { m: new THREE.Matrix4(), i: new THREE.Matrix4(), v: Array.from({ length: 16 }, () => V()), q: Array.from({ length: 12 }, () => new THREE.Quaternion()) }, v = X.v, q = X.q; g.updateMatrixWorld(true); X.i.copy(g.matrixWorld).invert();
      const T = v[0].copy(T0).applyMatrix4(X.i), S = v[1].setFromMatrixPosition(hu[iS].matrixWorld).applyMatrix4(X.i), qg = g.getWorldQuaternion(q[0]).invert(), qp = q[1].copy(qg).multiply(hu[BI.clavL].getWorldQuaternion(q[2])), n = v[2].set(0, .08, 1).normalize();
      const d1 = v[3].set(...J[iE]).sub(v[4].set(...J[iS])), l1 = d1.length(), d2 = v[5].set(...J[iH]).sub(v[4].set(...J[iE])), l2 = d2.length(), L1 = l1 * al, L2 = l2 * al; d1.divideScalar(l1); d2.divideScalar(l2);
      const f = v[6].copy(T).sub(S); f.addScaledVector(n, -f.dot(n)).multiplyScalar(.9); f.y += lerp(-.55, .34, smooth((T.y - .34) / .44)); f.addScaledVector(n, -f.dot(n)).normalize(); // los dedos: para abajo si viene baja, para arriba si viene alta
      const bo = P.bolsa || [0, .10, .04], W = v[7].copy(T).addScaledVector(f, -bo[1] * al).addScaledVector(n, -bo[2] * al).addScaledVector(v[14].crossVectors(f, n), -bo[0] * al).sub(S), DD = clamp(W.length(), .16 * al, L1 + L2 - .006); W.normalize(); const pp = v[8].set(.62, -1, -.35); pp.addScaledVector(W, -pp.dot(W)).normalize(); const cA = clamp((L1 * L1 + DD * DD - L2 * L2) / (2 * L1 * DD), -1, 1), sA = Math.sqrt(1 - cA * cA);
      const u1 = v[9].copy(W).multiplyScalar(cA).addScaledVector(pp, sA), u2 = v[10].copy(W).multiplyScalar(DD).addScaledVector(u1, -L1).normalize();
      const Qb = q[3].copy(qp).multiply(hu[iS].quaternion), R1 = q[4].setFromUnitVectors(v[11].copy(d1).applyQuaternion(Qb), u1); Qb.premultiply(R1); const Qa = q[5].copy(Qb).multiply(hu[iE].quaternion), R2 = q[6].setFromUnitVectors(v[11].copy(d2).applyQuaternion(Qa), u2); Qa.premultiply(R2);
      hu[iS].quaternion.slerp(q[7].copy(qp).invert().multiply(Qb), w); hu[iE].quaternion.slerp(q[7].copy(Qb).invert().multiply(Qa), w);
      const fr = v[11].set(...mk[2]), nr = v[12].set(...mk[3]), cr = v[13].crossVectors(fr, nr), c = v[14].crossVectors(f, n), A = X.m.makeBasis(f, n, c), B = X.i.makeBasis(fr, nr, cr).transpose(), Qh = q[8].setFromRotationMatrix(A.multiply(B)), hl = q[9].copy(Qa).invert().multiply(Qh), k = hl.x * d2.x + hl.y * d2.y + hl.z * d2.z, tw = q[10].set(d2.x * k, d2.y * k, d2.z * k, hl.w).normalize(), me = q[11].identity().slerp(tw, .5);
      hu[iT].quaternion.slerp(me, w); hu[iH].quaternion.slerp(me.invert().multiply(hl), w);
    };
    P.huesoDe = n => hu[BI[n]]; P.origen = n => V(...D._.j[BI[n]]);
    P.hueso = (n, out = V()) => { hu[BI[n]].updateWorldMatrix(true, false); return hu[BI[n]].getWorldPosition(out); };
    P.mano = (S, out = V()) => { const h = hu[BI['mano' + S]], mk = D._['m' + S]; h.updateWorldMatrix(true, false); out.set(mk[0][0] + mk[2][0] * .085 + mk[3][0] * .03 - D._.j[BI['mano' + S]][0], mk[0][1] + mk[2][1] * .085 + mk[3][1] * .03 - D._.j[BI['mano' + S]][1], mk[0][2] + mk[2][2] * .085 + mk[3][2] * .03 - D._.j[BI['mano' + S]][2]); return out.applyMatrix4(h.matrixWorld); };
    P.suelto = () => { const m = new THREE.Mesh(geo('bate'), mat); m.castShadow = true; return m; }; // el mismo material sin esqueleto: el bate cuando sale volando
    // el material no se bota al quitarlo: si se botara, sus gráficos habría que prepararlos otra vez en pleno juego, y ahí se sentía el tirón
    P.quitar = () => { P.fuera = true; g.parent?.remove(g); const t = o.texto; t?.dispose?.(); if (t?.image?.getContext) t.image.width = t.image.height = 0; sk.dispose?.(); }; // el lienzo de las letras se suelta en el acto: en el iPhone la memoria de lienzos es poca y al lanzar cambia el bateador a cada rato
    P.anim(o.inicio || 'parado', { ciclo: true, t: rnd(3) }); return P;
  };
}
