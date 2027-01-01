// Detalles de transmisión en tu turno: dónde cruzó cada lanzamiento, el rastreo de la bola en el aire y la tarjeta del bateador.
// Solo en carrera. En línea (duelos y torneo) no se muestra nada de esto.
const Detalles = {};
{
  const X0 = -0.66, X1 = 0.66, Y0 = 0.08, Y1 = 1.62, K = 300; // metros que cubre el dibujo sobre el plato y puntos por metro
  const COL = { bola: '#2a9d52', strike: '#d9342c', foul: '#d98e0f', juego: '#2873e0' };
  let lista = [], activo = false, malla = null, lz = null, tex = null, caja = null, ras = null, tjb = null, num = null, vuelo = null, alfa = 1, frente = false, tarj = 0;
  const linea = () => Du.on; // en línea no se toca nada

  const monta = () => {
    if (caja) return;
    const st = document.createElement('style');
    st.textContent = '#lzs{position:absolute;left:max(10px,var(--sl));top:calc(62px + var(--st));display:grid;gap:2px;font-weight:700;font-size:14px;line-height:1.1;pointer-events:none}#lzs[hidden]{display:none}#lzs div{display:flex;align-items:center;gap:6px;background:#0a0e18c7;padding:2px 9px 2px 3px;justify-self:start}#lzs i{display:grid;place-items:center;width:18px;height:18px;border-radius:50%;background:var(--c);font-style:normal;font-weight:900;font-size:13px}#lzs b{font-weight:900;font-variant-numeric:tabular-nums;color:var(--sub)}'
      + '#tjb{position:absolute;left:max(10px,var(--sl));top:calc(62px + var(--st));display:flex;background:#0a0e18f0;line-height:1.05;pointer-events:none;animation:entraR .3s both}#tjb[hidden]{display:none}#tjb>b{display:grid;place-content:center;padding:0 10px;background:var(--eq);color:var(--so);font-size:25px;font-weight:900;font-style:italic}#tjb>div{display:grid;align-content:center;padding:4px 10px 5px}#tjb strong{font-size:18px;font-weight:900;font-style:italic;white-space:nowrap}#tjb span{font-size:13px;color:var(--sub);white-space:nowrap}#tjb .c{justify-items:center;border-left:1px solid var(--linea);padding:4px 8px}#tjb .c strong{font-style:normal;font-variant-numeric:tabular-nums}#tjb .c span{font-size:11px}'
      + '#ras{position:absolute;right:max(10px,var(--sr));top:calc(62px + var(--st));display:flex;background:#0a0e18f2;border-top:4px solid var(--oro);pointer-events:none;line-height:1}#ras[hidden]{display:none}#ras div{display:grid;justify-items:center;gap:0;padding:4px 7px 5px;min-width:52px}#ras div+div{border-left:1px solid var(--linea)}#ras small{font-size:10px;font-weight:700;color:var(--sub);letter-spacing:.06em}#ras b{font-size:21px;font-weight:900;font-style:italic;font-variant-numeric:tabular-nums}#ras i{font-style:normal;font-size:11px;color:var(--sub);font-weight:700}#ras .d{min-width:72px}#ras .d b{font-size:29px;color:var(--oro)}'
      + '@media(max-aspect-ratio:1/1){html:not(.giro) body:not(.giro) #ras{right:auto;left:50%;transform:translateX(-50%);top:calc(112px + var(--st))}}#hud.vuela #pod{opacity:0}#hud.vuela #pod button{pointer-events:none}';
    document.head.append(st);
    const hud = document.querySelector('#hud');
    caja = document.createElement('div'); caja.id = 'lzs'; caja.hidden = true;
    ras = document.createElement('div'); ras.id = 'ras'; ras.hidden = true;
    tjb = document.createElement('div'); tjb.id = 'tjb'; tjb.hidden = true;
    ras.innerHTML = '<div><small>SALIDA</small><b class="v"></b><i>mph</i></div><div><small>ÁNGULO</small><b class="a"></b><i>grados</i></div><div><small>ALTURA</small><b class="h"></b><i>pies</i></div><div class="d"><small>DISTANCIA</small><b class="p"></b><i>pies</i></div>';
    hud.append(caja, ras, tjb);
    num = { v: ras.querySelector('.v'), a: ras.querySelector('.a'), h: ras.querySelector('.h'), p: ras.querySelector('.p') };
    lz = document.createElement('canvas'); lz.width = (X1 - X0) * K | 0; lz.height = (Y1 - Y0) * K | 0;
    tex = new THREE.CanvasTexture(lz); tex.colorSpace = THREE.SRGBColorSpace;
    malla = new THREE.Mesh(new THREE.PlaneGeometry(X1 - X0, Y1 - Y0), new THREE.MeshBasicMaterial({ map: tex, transparent: true, depthWrite: false, side: THREE.DoubleSide, fog: false }));
    malla.position.set((X0 + X1) / 2, (Y0 + Y1) / 2, 0.004); malla.renderOrder = 19; malla.visible = false;
    Mo.S.add(malla);
  };

  // los puntos numerados sobre el plato, como en la tele
  const dibuja = () => {
    const x = lz.getContext('2d');
    x.clearRect(0, 0, lz.width, lz.height);
    lista.forEach((l, i) => {
      const r = 0.043 * K, nuevo = i === lista.length - 1,
        px = clamp(((frente ? -l.x : l.x) - X0) * K, r + 3, lz.width - r - 3), py = clamp((Y1 - l.y) * K, r + 3, lz.height - r - 3);
      x.globalAlpha = nuevo ? 1 : 0.72;
      x.beginPath(); x.arc(px, py, r, 0, 6.2832); x.fillStyle = COL[l.res]; x.fill();
      x.lineWidth = nuevo ? 3 : 1.6; x.strokeStyle = '#fff'; x.stroke();
      x.fillStyle = '#fff'; x.font = '900 ' + Math.round(r * 1.35) + 'px "Saira Condensed","Arial Narrow",sans-serif'; x.textAlign = 'center'; x.textBaseline = 'middle';
      x.fillText(l.n, px, py + 1);
    });
    x.globalAlpha = 1;
    tex.needsUpdate = true;
    caja.innerHTML = lista.slice(-5).map(l => `<div style="--c:${COL[l.res]}"><i>${l.n}</i>${l.tipo}<b>${l.mph}</b></div>`).join('');
  };

  const borra = () => { lista = []; if (caja) { dibuja(); caja.hidden = true; malla.visible = false; } };

  // empieza tu turno: zona limpia y tu tarjeta de bateador, arriba para no tapar el plato
  Detalles.turno = m => {
    if (linea()) return;
    monta(); borra(); activo = true;
    if (Ajustes.tele === false) return;
    const s = m.linea, c = (v, t) => `<div class="c"><strong>${v}</strong><span>${t}</span></div>`;
    tjb.style.cssText = colEq(colorMio());
    tjb.innerHTML = `<b>${esc(String(G.yo.num))}</b><div><strong>${esc(G.yo.nombre)}</strong><span>${POS[G.yo.pos]?.n || ''}</span></div>${c(avg(G.stats), 'AVG')}${c(G.stats.hr || 0, 'HR')}${c(`${s.h}-${s.vb}`, 'HOY')}`;
    tjb.hidden = false;
    tarj = reloj + 4;
  };
  const sinTarjeta = () => { tarj = 0; if (tjb) tjb.hidden = true; };

  // un lanzamiento ya cantado: r es lo que devolvió lanzamiento(); res: bola, strike, foul o juego
  Detalles.lanzamiento = (r, res) => {
    if (linea() || !activo || !caja || !isFinite(r.x) || !isFinite(r.y)) return;
    sinTarjeta();
    lista.push({ n: lista.length + 1, x: r.x, y: r.y, tipo: r.tipo, mph: r.mph, res });
    dibuja();
  };

  // la bola en el aire: la distancia va subiendo mientras vuela. Llamar justo cuando arranca la jugada
  Detalles.rastreo = (j, c) => {
    if (linea() || !caja || j.tipo === 'foul' || c.la < 12) return;
    const tr = j.tr, fin = tr.bote > 0 ? tr.bote : tr.pts.length - 1,
      hasta = j.tipo === 'elevado' && j.t ? Math.min(fin, Math.round(j.t / DT)) : fin;
    const pies = p => Math.round(Math.hypot(p.x, p.z) * 3.28);
    vuelo = { t0: reloj, tr, hasta, alto: 0, ses: sesion, total: j.tipo === 'hr' ? Math.round(tr.dist * 3.28) : pies(tr.pts[hasta]), pies };
    num.v.textContent = Math.round(c.vel * 2.237); num.a.textContent = Math.round(c.la) + '°';
    num.h.textContent = '0'; num.p.textContent = '0';
    sinTarjeta(); ras.hidden = false;
  };

  const finVuelo = () => { vuelo = null; if (ras) ras.hidden = true; };
  const sinHud = () => document.querySelector('#hud').classList.remove('vuela');
  Detalles.vuela = () => { if (!linea() && caja) document.querySelector('#hud').classList.add('vuela'); }; // sin botones mientras la bola está en juego
  Detalles.fin = () => { activo = false; borra(); sinTarjeta(); finVuelo(); sinHud(); };
  Detalles.limpia = () => Detalles.fin();
  Detalles.bola = () => { finVuelo(); sinHud(); }; // lanzamiento nuevo: se va el rastreo

  Detalles.tick = dt => {
    if (!caja) return;
    if (tarj && (reloj >= tarj || (Fx.bola.visible && Fx.bola.position.z > -15) || linea())) sinTarjeta(); // se va cuando la bola ya viene
    const ver = activo && !linea() && modo === 'juego' && Fx.zona.visible && lista.length > 0;
    malla.visible = ver; caja.hidden = !ver;
    if (ver) {
      const f = Mo.C.position.z < 0; // la cámara de TV mira desde el jardín: se voltea para que los números se lean
      if (f !== frente) { frente = f; malla.rotation.y = f ? Math.PI : 0; dibuja(); }
      alfa += ((Juego.prox ? 0.34 : 1) - alfa) * Math.min(1, dt * 8); // con la bola en camino casi no se ven
      malla.material.opacity = alfa;
    }
    if (vuelo) {
      if (vuelo.ses !== sesion || linea()) return finVuelo();
      const t = reloj - vuelo.t0, i = Math.min(Math.floor(t / DT), vuelo.hasta), p = vuelo.tr.pts[i];
      vuelo.alto = Math.max(vuelo.alto, p.y);
      num.h.textContent = Math.round(vuelo.alto * 3.28);
      num.p.textContent = i >= vuelo.hasta ? vuelo.total : Math.min(vuelo.total, vuelo.pies(p));
      if (t > vuelo.hasta * DT + 2.4) finVuelo();
    }
  };
}
