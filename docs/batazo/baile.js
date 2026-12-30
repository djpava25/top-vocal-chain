// El baile al ganar: los pasos de un video que mandó el dueño (solo el movimiento) y su audio. Tú al frente, el equipo detrás; un toque lo salta.
const Baile = { DUR: 11.75, AUDIO: 'baile' };
{
  const RAD_ = Math.PI / 180;
  // Cada clave está escrita como la siente el que baila (x: a su izquierda, z: a su frente). yaw es para dónde está parado; aquí se gira todo junto
  const BASE_ = { yaw: 0, pel: [0, -.08, 0], cab_: 4, rol: 0, esp: 6, tor: 0, lado: 0, mX: 2, mY: 0,
    mL: [.25, .86, .20], fL: [0, -1, .15], nL: [-1, 0, 0], cL: [.6, -.2, -1], mR: [-.25, .86, .20], fR: [0, -1, .15], nR: [1, 0, 0], cR: [-.6, -.2, -1],
    pL: [.17, .106, .05], pR: [-.17, .106, -.03], gL: 12, gR: -12, rL: .15, rR: .15, tL: 0, tR: 0 };
  // de lado: remando con los puños (estirados, más abajo y recogidos)
  const EXT = { mL: [.14, 1.12, .48], fL: [-.1, -.15, 1], nL: [-1, 0, 0], cL: [.9, -.8, -.2], mR: [-.12, 1.24, .50], fR: [.1, -.1, 1], nR: [1, 0, 0], cR: [-.9, -.8, -.2] };
  const EXT2 = { ...EXT, mL: [.14, 1.02, .44], mR: [-.12, 1.12, .47] };
  const JALA = { ...EXT, mR: [-.14, 1.50, .30], fR: [0, .5, 1], cR: [-1, -.5, 0], mL: [.07, 1.14, .26], fL: [-.5, .1, 1] };
  // las rodillas: juntándose hacia adentro o abriéndose en rombo
  const ADENTRO = { pL: [.22, .106, .06], pR: [-.22, .106, 0], rL: -.4, rR: -.4, gL: -4, gR: 4 };
  const AFUERA = { pL: [.15, .106, .07], pR: [-.15, .106, 0], rL: .5, rR: .5, gL: 20, gR: -20 };
  const PASOS = [
    // entra cerca de la cámara, inclinado, y sube las manos
    [0, { pel: [0, -.13, .02], cab_: 8, esp: 24, mX: -16, mL: [.24, .90, .42], fL: [0, -.7, .7], cL: [1, -.2, -.4], mR: [-.24, .90, .42], fR: [0, -.7, .7], cR: [-1, -.2, -.4], pL: [.17, .106, .10], pR: [-.18, .106, -.10], rL: .25, rR: .25 }],
    [.22, { esp: 20, mL: [.30, .92, .44], mR: [-.30, .96, .42] }],
    [.36, { pel: [0, -.09, 0], esp: 10, mX: -6, mR: [-.62, 1.24, .30], fR: [-.8, -.2, .5], nR: [0, -1, 0], cR: [-.4, -1, -.3], mL: [.40, 1.34, .34], fL: [0, .2, 1], nL: [-.6, -.6, .3], cL: [1, -.8, 0] }],
    [.52, { pel: [0, -.07, 0], esp: 2, mX: -2, mR: [-.52, 1.70, .18], fR: [-.1, 1, .15], nR: [.1, 0, 1], cR: [-1, -.8, .1], mL: [.50, 1.52, .22], fL: [.2, 1, .15], nL: [-.1, 0, 1], cL: [1, -.8, .1] }],
    [.70, { pel: [0, -.11, 0], rL: .35, rR: .35, mR: [-.47, 1.72, .14], mL: [.50, 1.56, .18] }],
    [.90, { pel: [0, -.07, 0], mR: [-.55, 1.68, .12], mL: [.53, 1.52, .20] }],
    [1.10, { mR: [-.50, 1.62, .16], mL: [.55, 1.32, .36], fL: [.35, -.25, .9], nL: [0, -1, -.2] }],
    [1.28, { mR: [-.58, 1.24, .28], fR: [-.7, -.35, .55], nR: [0, -1, 0], cR: [-.8, -.8, -.3], mL: [.50, 1.04, .32], fL: [.35, -.65, .6], nL: [-.3, -.6, -.7], cL: [.9, -.5, -.5] }],
    [1.44, { pel: [0, -.09, 0], mR: [-.44, .98, .30], fR: [-.35, -.8, .45], mL: [.34, .86, .28] }],
    [1.62, { esp: 8, mX: 6, mR: [-.18, .84, .26], fR: [0, -1, .2], nR: [.2, 0, -1], cR: [-.6, -.2, -1], mL: [.18, .84, .26], fL: [0, -1, .2], nL: [-.2, 0, -1], cL: [.6, -.2, -1] }],
    // los puños a la cadera y abajo
    [1.82, { pel: [0, -.13, -.02], esp: 12, rL: .3, rR: .3, mR: [-.24, .86, .20], nR: [1, 0, 0], cR: [-.9, 0, -.8], mL: [.24, .86, .20], nL: [-1, 0, 0], cL: [.9, 0, -.8] }],
    [2.02, { pel: [0, -.14, -.02], mR: [-.28, .88, .18], mL: [.28, .88, .18] }],
    // los codos arriba y las manos colgando
    [2.20, { pel: [0, -.13, 0], mR: [-.30, 1.06, .32], fR: [.05, -1, .1], nR: [0, -.1, -1], cR: [-1, .75, -.15], mL: [.30, 1.06, .32], fL: [-.05, -1, .1], nL: [0, -.1, -1], cL: [1, .75, -.15] }],
    [2.36, { pel: [0, -.09, 0], mR: [-.32, 1.09, .30], mL: [.32, 1.09, .30] }],
    [2.52, { mR: [-.38, .98, .30], mL: [.38, .98, .30], cR: [-1, .4, -.4], cL: [1, .4, -.4] }],
    [2.66, { pel: [0, -.09, 0], mR: [-.50, .89, .26], fR: [-.4, -.9, .2], nR: [.2, -.3, -.95], cR: [-1, 0, -.5], mL: [.50, .89, .26], fL: [.4, -.9, .2], nL: [-.2, -.3, -.95], cL: [1, 0, -.5] }],
    [2.90, { pel: [0, -.10, 0], mR: [-.45, .95, .28], mL: [.45, .95, .28] }],
    [3.10, { pel: [0, -.07, 0], esp: 2, mR: [-.53, .99, .20], fR: [-.2, -1, .2], cR: [-1, .6, -.4], mL: [.53, .99, .20], fL: [.2, -1, .2], cL: [1, .6, -.4] }],
    [3.30, { pel: [0, -.12, 0], mR: [-.48, .95, .24], mL: [.48, .95, .24] }],
    [3.50, { pel: [0, -.08, 0], mR: [-.58, .94, .22], fR: [-.65, -.55, .5], nR: [0, -.75, -.65], cR: [-1, .1, -.5], mL: [.56, .93, .28], fL: [.65, -.55, .5], nL: [0, -.75, -.65], cL: [1, .1, -.5] }],
    [3.70, { pel: [0, -.13, 0], mR: [-.55, .92, .30], fR: [-.6, -.3, .75], mL: [.52, .91, .32], fL: [.6, -.3, .75] }],
    [3.90, { pel: [0, -.12, 0], esp: 10, mR: [-.30, 1.18, .32], fR: [0, -1, .1], nR: [0, -.1, -1], cR: [-1, .85, -.1], mL: [.30, 1.18, .32], fL: [0, -1, .1], nL: [0, -.1, -1], cL: [1, .85, -.1] }],
    // cae el ritmo: puños como corriendo y se va poniendo de lado
    [4.05, { yaw: -5, mR: [-.24, 1.20, .34], mL: [.16, 1.12, .36], cR: [-1, -.1, -.1], cL: [1, -.1, -.1] }],
    [4.25, { yaw: -14, pel: [0, -.12, 0], esp: 8, mR: [-.30, 1.40, .26], fR: [0, .35, 1], nR: [1, 0, 0], cR: [-1, -.9, -.1], mL: [.02, 1.08, .32], fL: [-1, 0, .25], nL: [0, 0, -1], cL: [1, -.7, -.2], pL: [.16, .106, .06], pR: [-.16, .106, -.04] }],
    [4.50, { yaw: -30, pel: [0, -.16, 0], mR: [-.28, 1.50, .28], mL: [.06, 1.06, .34] }],
    [4.75, { yaw: -52, pel: [0, -.11, 0], mY: -8, mR: [-.20, 1.30, .40], fR: [0, 0, 1], mL: [.10, 1.12, .40], fL: [-.3, 0, 1], nL: [-1, 0, 0], pL: [.15, .106, .02], pR: [-.15, .106, -.02], gL: 14, gR: -14 }],
    [4.95, { yaw: -66, ...EXT, pel: [0, -.16, 0], esp: 2, cab_: -2 }],
    [5.20, { ...EXT2, pel: [0, -.10, 0] }],
    [5.45, { ...JALA, pel: [0, -.15, 0] }],
    [5.68, { mR: [-.14, 1.47, .30], pel: [0, -.10, 0] }],
    [5.92, { ...EXT, pel: [0, -.16, 0] }],
    [6.18, { ...EXT2, pel: [0, -.10, 0] }],
    [6.42, { ...EXT, mL: [.14, 1.14, .48], pel: [0, -.16, 0] }],
    [6.62, { ...JALA, pel: [0, -.11, 0] }],
    [6.80, { pel: [0, -.14, 0] }],
    [6.98, { ...EXT, pel: [0, -.10, 0] }],
    [7.20, { ...EXT2, pel: [0, -.16, 0] }],
    [7.45, { yaw: -50, pel: [0, -.11, 0], mR: [-.24, 1.52, .26], fR: [0, .6, .8], cR: [-1, -.6, -.1], mL: [.12, 1.02, .32] }],
    [7.65, { yaw: -30, pel: [0, -.14, 0], mR: [-.30, 1.40, .30], mL: [.20, 1.06, .30], cL: [1, -.7, -.2] }],
    // de frente, manos arriba
    [7.85, { yaw: 0, mY: 0, pel: [0, -.13, 0], esp: 10, cab_: 4, mR: [-.34, 1.36, .32], fR: [-.05, .9, .45], nR: [.35, 0, 1], cR: [-1, -.9, -.1], mL: [.34, 1.32, .32], fL: [.05, .9, .45], nL: [-.35, 0, 1], cL: [1, -.9, -.1], pL: [.18, .106, .05], pR: [-.18, .106, -.03], gL: 10, gR: -10 }],
    [8.05, { pel: [0, -.17, 0], mR: [-.36, 1.40, .30], mL: [.36, 1.34, .30] }],
    // el paso: una mano pellizcando arriba, rodillas adentro y afuera
    [8.23, { ...ADENTRO, pel: [-.03, -.11, 0], esp: 14, cab_: 6, mX: 0, mR: [-.31, 1.40, .28], fR: [.05, 1, .2], nR: [1, 0, .2], cR: [-.8, -1, 0], mL: [.38, 1.08, .22], fL: [0, -.1, 1], nL: [-1, 0, 0], cL: [1, -.4, -.5] }],
    [8.47, { ...AFUERA, pel: [0, -.16, 0], mR: [-.31, 1.35, .28], mL: [.38, 1.03, .22] }],
    [8.73, { ...ADENTRO, pel: [.03, -.11, 0], mR: [-.31, 1.43, .28], mL: [.38, 1.10, .22] }],
    [8.97, { ...AFUERA, pL: [.23, .106, .05], pR: [-.23, .106, 0], rL: .55, rR: .55, gL: 24, gR: -24, pel: [0, -.18, 0], mR: [-.31, 1.33, .28], mL: [.38, 1.01, .22] }],
    [9.23, { ...ADENTRO, pel: [-.03, -.11, 0], mR: [-.31, 1.43, .28], mL: [.38, 1.10, .22] }],
    [9.47, { ...AFUERA, pL: [.19, .106, .06], pR: [-.19, .106, 0], pel: [0, -.15, 0], mR: [-.31, 1.37, .28], mL: [.38, 1.05, .22] }],
    // abajo, el brazo estirado para el lado y bien agachado
    [9.68, { pel: [0, -.14, 0], esp: 16, mR: [-.12, 1.04, .40], fR: [.4, -.6, .7], nR: [0, -.8, -.6], cR: [-1, -.2, -.4], mL: [.04, 1.00, .40], fL: [-.4, -.6, .7], nL: [0, -.8, -.6], cL: [1, -.2, -.4], pL: [.24, .106, .05], pR: [-.24, .106, 0], gL: 18, gR: -18, rL: .45, rR: .45 }],
    [9.95, { pel: [.04, -.23, 0], lado: -9, tor: -6, mR: [-.72, 1.20, .14], fR: [-1, -.2, .25], nR: [0, -1, 0], cR: [-.3, -.4, -1], mL: [-.04, 1.00, .36], fL: [-1, .05, .2], nL: [0, 0, -1], cL: [1, -.3, 0], pL: [.30, .106, .05], pR: [-.30, .106, 0], gL: 26, gR: -26, rL: .6, rR: .6 }],
    [10.15, { pel: [.03, -.19, 0], mR: [-.70, 1.15, .14], mL: [-.02, .97, .36] }],
    [10.30, { pel: [.04, -.22, 0], mR: [-.70, 1.19, .12] }],
    // y el paso de las rodillas con los pies juntos
    [10.56, { pel: [0, -.12, 0], lado: 0, tor: 0, esp: 6, mX: -2, mR: [-.22, 1.48, .24], fR: [.25, 1, .2], nR: [1, 0, -.3], cR: [-.6, -1, 0], mL: [.36, .94, .18], fL: [.1, -1, .2], nL: [-1, 0, 0], cL: [.7, -.2, -1], pL: [.13, .106, .06], pR: [-.13, .106, .01], gL: 12, gR: -12, rL: .25, rR: .25 }],
    [10.72, { pel: [0, -.15, 0], pL: [.19, .106, .06], pR: [-.19, .106, .01], rL: -.2, rR: -.2, gL: -2, gR: 2 }],
    [10.96, { pel: [0, -.17, 0], pL: [.09, .106, .07], pR: [-.09, .106, .02], rL: .75, rR: .75, gL: 30, gR: -30, mR: [-.22, 1.43, .24], mL: [.36, .90, .18] }],
    [11.21, { pel: [0, -.08, 0], pL: [.10, .106, .06], pR: [-.10, .106, .01], rL: 0, rR: 0, gL: 4, gR: -4, mR: [-.22, 1.50, .24], mL: [.36, .95, .18] }],
    [11.45, { pel: [0, -.17, 0], pL: [.18, .106, .06], pR: [-.18, .106, .01], rL: -.2, rR: -.2, gL: -2, gR: 2, mR: [-.22, 1.44, .24] }],
    [11.75, { pel: [0, -.15, 0], pL: [.09, .106, .07], pR: [-.09, .106, .02], rL: .7, rR: .7, gL: 28, gR: -28, mR: [-.22, 1.47, .24], mL: [.36, .91, .18] }],
  ];
  const gira = (y, p) => { const c = Math.cos(y * RAD_), s = Math.sin(y * RAD_); return [p[0] * c + p[2] * s, p[1], -p[0] * s + p[2] * c]; };
  const nx = p => [-p[0], p[1], p[2]];
  // el zurdo se dibuja volteado: se le graba el baile al revés para que en pantalla salga igual que los demás
  const voltea = P => ({ ...P, yaw: -P.yaw, mY: -P.mY, tor: -P.tor, lado: -P.lado, rol: -P.rol, pel: nx(P.pel), mL: nx(P.mR), fL: nx(P.fR), nL: nx(P.nR), cL: nx(P.cR), mR: nx(P.mL), fR: nx(P.fL), nR: nx(P.nL), cR: nx(P.cL), pL: nx(P.pR), pR: nx(P.pL), gL: -P.gR, gR: -P.gL, rL: P.rR, rR: P.rL, tL: P.tR, tR: P.tL });
  function claves(zurdo) {
    let ant = BASE_; return PASOS.map(([t, cambio]) => {
      ant = { ...ant, ...cambio }; let P = zurdo ? voltea(ant) : ant; const y = P.yaw, o = { ...P, yaw: y, gL: P.gL + y, gR: P.gR + y };
      for (const k of ['pel', 'mL', 'mR', 'fL', 'fR', 'nL', 'nR', 'pL', 'pR']) o[k] = gira(y, P[k]);
      return [t, o];
    });
  }
  Gesto.L.ganabaile = () => [claves(false), 0]; Gesto.L.ganabailez = () => [claves(true), 0];

  // cuánto cierra cada mano en cada momento: [desde, izquierda, derecha]
  const PUNOS = [[0, .25, .25], [1.75, 1, 1], [2.15, .2, .2], [4.1, .9, .9], [7.75, .35, .35], [8.2, .85, .55]];
  // los de atrás: a los lados y más al fondo
  const SITIOS = [[-.78, -1.35], [.78, -1.35], [-.44, -3.0], [.44, -3.0]], Z0 = -6.4;
  let pista = null;
  const trae = () => Son.ctx ? Son.traer(Baile.AUDIO).then(b => (pista = b)).catch(() => null) : Promise.resolve(null);
  Baile.quiere = () => Ajustes.tele !== false;
  // se deja listo al empezar el partido, para que al último out no haya tranque
  Baile.prepara = () => { if (!Baile.quiere() || !Pel.listo) return; Gesto.arma(yo?.zurdo ? 'ganabailez' : 'ganabaile', 'ganabaile'); trae(); };

  Baile.va = async (me, local) => {
    const ses = sesion, c = Son.ctx; let b = pista;
    if (!b && c && Ajustes.son) { b = await Promise.race([trae(), new Promise(r => setTimeout(() => r(null), 1800))]); if (ses !== sesion) return; }
    const z = G.yo.zurdo ? 1 : 0, mio = z ? 'ganabailez' : 'ganabaile'; Gesto.arma(mio, 'ganabaile');
    if (yo) yo.quitar(); yo = heroe(G.yo, me, local); Mo.S.add(yo.g);
    quitar(amigos); SITIOS.forEach((s, i) => Momento.gente(me, local, i));
    const todos = [yo, ...amigos];
    todos.forEach((m, i) => { const [x, zz] = i ? SITIOS[i - 1] : [0, 0]; m.g.position.set(x, 0, Z0 + zz); m.g.rotation.y = 0; m.g.visible = true; m.lleva = false; if (m.bate) m.bate.visible = false; if (m.piezas.guante) m.piezas.guante.visible = false; m.casco(false); m.puno = [.25, .25]; m.anim(i ? 'ganabaile' : mio, { mezcla: 0 }); m.vel = 0; m.tick(0); });
    Fx.zona.visible = false; UI.pitch(''); UI.nota(''); $('#canto').className = ''; $('#hud').hidden = true; Cam.vista = 0; Cam.vx = 0; Tele.nitido(); Est.animo = 1.8;

    await new Promise(fin => {
      let ya = false, src = null, gan = null, t0a = null; const t0 = reloj, p = V(), m_ = V(), ojos = V(0, 1.75, Z0 + 5);
      const acaba = () => {
        if (ya) return; ya = true; clearInterval(vigila);
        if (src) try { gan.gain.setTargetAtTime(0, c.currentTime, .06); src.stop(c.currentTime + .25); } catch {}
        if (c) { const g = Son.b.gente.gain; g.cancelScheduledValues(c.currentTime); g.setTargetAtTime(1, c.currentTime, .3); }
        if (paso === baila) paso = null; toque = null;
        todos.forEach(m => { m.gestoFijo = null; m.mira = null; });
        if (ses === sesion) { quitar(amigos); Fiesta.quita(); }
        fin();
      };
      const vigila = setInterval(() => { if (ses !== sesion) acaba(); }, 200); // si sale al menú, se calla
      if (c) { // calla lo demás mientras suena
        Son.silencio(); Son.callaCanto(); for (const n of ['merengue', 'organo']) Son.lazo(n, 0, { seda: .3 }); Son.proxCanto = c.currentTime + 40;
        const g = Son.b.gente.gain; g.cancelScheduledValues(c.currentTime); g.setTargetAtTime(b && Ajustes.son ? .18 : .7, c.currentTime, .15);
        if (b && Ajustes.son) { src = c.createBufferSource(); gan = c.createGain(); gan.gain.value = .7; src.buffer = b; src.connect(gan).connect(Son.b.mus); t0a = c.currentTime + .03; src.start(t0a); }
      }
      toque = () => { if (reloj - t0 > .7) acaba(); };
      const baila = paso = () => {
        if (ses !== sesion) return acaba();
        // el cuerpo sigue al audio: si el teléfono se traba un momento, no se desfasa
        const porSon = t0a !== null && c.state === 'running', t = clamp(porSon ? c.currentTime - t0a : reloj - t0, 0, Baile.DUR);
        const boca = t > 7.75 && t < 9.6 ? [.65, .5] : [.22, 1]; todos.forEach((m, i) => { m.gestoFijo = i ? [.22, 1] : boca; });
        let pu = PUNOS[0]; for (const q of PUNOS) if (t >= q[0]) pu = q;
        todos.forEach((m, i) => { m.t = t; const zur = !i && z; m.puno = [pu[zur ? 2 : 1], pu[zur ? 1 : 2]]; m.mira = ojos; });
        // él entra cerca y se va para atrás a su sitio, caminando
        yo.g.position.z = Z0 + lerp(1.25, 0, smooth(t / 1.5));
        const al = Mo.w / Mo.h < 1, u = smooth(t / 1.8), v = smooth((t - 9.4) / .8);
        p.set(Math.sin(t * .45) * .14, al ? 1.34 : 1.30, Z0 + (al ? 5.1 : 5.3) - .25 * u); m_.set(0, lerp(1.20, al ? .98 : 1.0, u) - .08 * v, Z0 + lerp(.7, 0, u));
        Cam.corte(p, m_, al ? 20 : 23); ojos.set(p.x, p.y + 1.6, p.z); // mira un poco por encima de la cámara, para que la visera no le tape los ojos
        Est.foco(V(0, 0, Z0 - .8), 3.4);
        // termina con el audio; en un teléfono lento el reloj del juego se atrasa y no debe alargarlo
        if ((porSon ? c.currentTime - t0a : reloj - t0) > Baile.DUR + .1) acaba();
      };
      baila();
    });
    yo.gestoFijo = null; yo.mira = null;
  };
}
