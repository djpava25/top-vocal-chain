// El perreo de la sien: las manos arriba de la cabeza, los dedos en las sienes, la lengua afuera, el vaivén y la mirada fija.
// Aquí está el movimiento y el botón para hacerlo después de una buena jugada.
const Perreo = window.Perreo = { D: 4.8 };
{
  Jug.VIRTUAL.sien = ['parado', Perreo.D];
  const V = () => new THREE.Vector3(), H = V(), p = V(), f = V(), n = V(), polo = V(), pi = V(), pd = V();
  const s = (a, b, t) => smooth((t - a) / (b - a));
  /* Cada postura de las manos, para la izquierda (la derecha es su espejo): dónde va la palma contado desde la base de la cabeza (0-2),
     hacia dónde van los dedos (3-5), hacia dónde mira la palma (6-8), hacia dónde sale el codo (9-11)
     y cuánto se cierra cada cosa: índice y del medio (12-13), anular y meñique (14-15), pulgar (16). */
  const ARRIBA = [.150, .285, .125, -.45, 1, .02, 0, 0, 1, 1, -.10, .10, 0, .04, 1, 1, -.40];
  const SIEN = [.190, .085, .085, -1, .26, -.06, -.10, -.50, .86, 1, -.55, .10, .04, .18, .85, .95, .40];
  const GARRA = [.265, .150, .130, -.72, .68, .12, -.25, -.20, .95, 1, -.50, -.10, .12, .55, .30, .70, -.25];
  const FIJO = [.200, .125, .080, -1, .34, 0, -.10, -.40, .90, 1, -.45, .05, .10, .42, .55, .65, .05];
  const K = new Float32Array(17), mezcla = (B, u) => { if (u > 0) for (let i = 0; i < 17; i++) K[i] += (B[i] - K[i]) * u; };

  const lengua = () => {
    const m = new THREE.Mesh(new THREE.SphereGeometry(1, 14, 10), new THREE.MeshStandardMaterial({ color: '#a53c50', roughness: .36, metalness: 0 }));
    m.visible = false; m.castShadow = false; return m;
  };

  Jug.quitaGesto = P => { P.ges = null; P.cara = null; if (P.lengua) P.lengua.visible = false; };

  Jug.GESTOS.sien = P => {
    const D = Perreo.D, t = Math.min(P.ac.t, D);
    const vai = s(1.70, 2.05, t) * (1 - s(2.95, 3.30, t)), fijo = s(3.55, 3.90, t) * (1 - s(4.40, 4.75, t)), ph = (t - 1.8) * Math.PI * 2;
    const brazo = s(0, .34, t) * (1 - s(3.02, 3.42, t)) + s(3.55, 3.88, t) * (1 - s(4.38, D, t));
    const quieto = smooth(1 - (P.v - .3) / 1.0); // caminando, las piernas son del paso
    // el cuerpo: saca el pecho, se menea y marca el ritmo con las rodillas
    const pecho = .11 * vai + .10 * fijo, lado = .09 * Math.sin(ph * 1.1) * vai, baja = (.050 * Math.abs(Math.sin(ph * 1.1)) * vai + .045 * fijo) * quieto;
    if (baja > .002) { const L = P.junta('pieL', pi), R = P.junta('pieR', pd); P.pose.p[1] -= baja; P.fk(); P.pierna('L', L.x, L.y, L.z); P.pierna('R', R.x, R.y, R.z); }
    if (pecho > .002 || Math.abs(lado) > .002) { P.tuerce('col1', pecho * .5, 0, lado * .5); P.fk(); P.tuerce('col2', pecho * .5, 0, lado * .5); P.fk(); }
    // las manos
    K.set(ARRIBA); mezcla(SIEN, s(.92, 1.28, t)); mezcla(GARRA, s(1.78, 2.10, t)); if (t > 3.3) K.set(FIJO);
    if (brazo > .001) {
      P.junta('cabeza', H);
      for (const [S, sg, i] of [['L', 1, 0], ['R', -1, 1]]) {
        const late = .032 * Math.sin(ph * 2.2 + i * 2.2) * vai;
        p.set(H.x + sg * (K[0] + late), H.y + K[1] + late * .8, H.z + K[2]); f.set(sg * K[3], K[4], K[5]).normalize(); n.set(sg * K[6], K[7], K[8]).normalize(); polo.set(sg * K[9], K[10], K[11]);
        P.brazo(S, p, n, f, brazo, polo);
      }
    }
    // la cabeza: de lado al empezar, de frente con los dedos en las sienes, vaivén con la lengua afuera, mira a un lado y clava la mirada
    const G = P.ges ||= {};
    G.m = brazo; G.d1 = K[12]; G.d2 = K[13]; G.o1 = K[14]; G.o2 = K[15]; G.t = K[16];
    G.c = s(0, .25, t) * (1 - s(D - .35, D, t));
    G.hy = (t < 3.05 ? 1.02 * (1 - s(.95, 1.30, t)) : -.62 * s(3.05, 3.35, t) * (1 - s(3.55, 3.85, t))) + .10 * Math.sin(ph * .55) * vai;
    G.hx = lerp(.16, .06, s(.95, 1.30, t)) * (1 - s(1.7, 2.0, t)) + (-.08 + .10 * Math.sin(ph * 2.2)) * vai + .24 * s(3.55, 3.85, t);
    G.hz = .21 * Math.sin(ph * 1.1) * vai;
    G.len = s(1.68, 1.88, t) * (1 - s(3.05, 3.30, t));
    P.cara = t > 1.62 && t < 3.30 ? [.95, .1] : t >= 3.30 && t < D - .3 ? [.02, -.45] : [.12, 0];
    if (G.len > .03) {
      if (!P.lengua) { P.lengua = lengua(); P.hu[Jug.BI.cabeza].add(P.lengua); }
      const r = Math.sin(ph * 2.2) * vai, l = P.lengua; l.scale.set(.0158, .0068, .030 * (.45 + .55 * G.len));
      l.position.set(r * .004, .022 - .004 * G.len, .108 + .024 * G.len); l.rotation.set(.66 + .08 * r, r * .10, 0);
    }
    P.fluye = true; // los brazos van a su aire: que no los frene el suavizado
  };

  /* ---------- El botón: sale un momento después de tu canasta o tu tapón ---------- */
  let quien = null, hasta = 0, espera = null, hastaE = 0, btn = null, raf = 0, antes = false;
  const mio = j => j && Pa.on && Pa.mio >= 0 && !Pa.c.auto && !Pa.c.mira && !Pa.c.demo && (Pa.modo === 'jugador' ? j === Pa.cu : j.eq === Pa.mio);
  Perreo.ocupado = j => j === espera || j?.P.ac?.n === 'sien';
  const boton = () => {
    if (btn) return btn;
    const e = document.createElement('style');
    e.textContent = '#bperreo{position:absolute;right:calc(228px + var(--sd));bottom:calc(58px + var(--sb));min-width:112px;height:50px;padding:0 18px;border-radius:26px;border:2px solid #fff;background:linear-gradient(180deg,#ff4d8d,#c3155c);color:#fff;font:400 22px/1 "Anton",sans-serif;letter-spacing:.04em;display:flex;align-items:center;justify-content:center;gap:9px;box-shadow:0 8px 20px #000a;animation:perreo-late .55s ease-in-out infinite alternate}#bperreo[hidden]{display:none}#bperreo kbd{display:none;font:900 14px "Saira Condensed",sans-serif;background:#f4f4f4;color:#141012;border-radius:11px;padding:3px 7px}body.pad #bperreo kbd{display:block}@keyframes perreo-late{to{transform:scale(1.07)}}';
    document.head.appendChild(e);
    btn = document.createElement('button'); btn.id = 'bperreo'; btn.hidden = true; btn.setAttribute('aria-label', 'Hacer el perreo'); btn.innerHTML = '<span>PERREO</span><kbd></kbd>';
    btn.addEventListener('pointerdown', ev => { ev.preventDefault(); ev.stopPropagation(); Perreo.dale(); });
    document.querySelector('#hud').appendChild(btn); return btn;
  };
  const cierra = () => { quien = null; if (btn) btn.hidden = true; };
  const haz = j => {
    if (!Pa.J.includes(j) || Bola.due === j || j.piso > 0) return;
    if (!TV.perreo(j)) j.P.accion('sien', { capa: 'arriba', entra: .2, sale: .3 }); // sin repeticiones, lo hace sin parar el juego
    TV.bancaDice(j.eq, 'bien'); Arena.animo = Math.max(Arena.animo, j.eq === 0 ? 1 : .6);
  };
  const vuelta = () => {
    raf = 0; if (!Pa.on) { cierra(); espera = null; return; }
    if (espera) { if (!Pa.J.includes(espera) || Pa.reloj > hastaE) espera = null; else if (!espera.a && !(espera.piso > 0) && !Pa.repe && !Pa.pausa) { const j = espera; espera = null; haz(j); } }
    if (quien) {
      if (Pa.reloj > hasta || !Pa.J.includes(quien) || Bola.due === quien || UI.modo !== 'juego') cierra();
      else {
        const ve = !Pa.repe && !Pa.pausa; boton().hidden = !ve;
        btn.lastChild.textContent = typeof Control !== 'undefined' && Control.ps ? 'L1' : 'LB';
        // en el control: LB (si en ese momento no sirve para otra cosa) o apretando la palanca derecha
        let ya = false; try { for (const g of navigator.getGamepads?.() || []) if (g && g.connected) ya ||= !!g.buttons[11]?.pressed || !!g.buttons[4]?.pressed && UI.k !== 'bola' && UI.k !== 'sin'; } catch {}
        if (ve && ya && !antes) Perreo.dale(); antes = ya;
      }
    }
    if (quien || espera) raf = requestAnimationFrame(vuelta);
  };
  Perreo.abre = j => { quien = j; hasta = Pa.reloj + 4.5; antes = true; Jug.cara(j.P.o.cara || 0).catch(() => {}); boton(); if (!raf) raf = requestAnimationFrame(vuelta); };
  Perreo.dale = () => {
    const j = quien; if (!j || !Pa.on || Pa.pausa || Pa.repe) return; cierra(); espera = j; hastaE = Pa.reloj + 5;
    if (!raf) raf = requestAnimationFrame(vuelta);
  };
  Perreo.ev = (n, d) => { if ((n === 'canasta' && d.tipo !== 'libre' || n === 'tapon') && UI.modo === 'juego' && mio(d.j)) Perreo.abre(d.j); };
  const ev0 = Jue.ev; Jue.ev = (n, d) => { ev0(n, d); try { Perreo.ev(n, d); } catch (e) { console.warn('perreo', e); } };
  addEventListener('keydown', e => { if (e.key.toLowerCase() === 'g' && !e.repeat && quien && UI.modo === 'juego') Perreo.dale(); });
}
