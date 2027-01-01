// Torneo del sábado, la parte que se ve: inscripción, llaves, la sala de cada partido y los premios puestos en el pelotero.
// Se engancha al juego desde aquí, sin tocar los otros archivos. Va cargado después de juego.js. La lógica está en torneo.js.
{
  const web = () => !!window.SITIO && typeof Red !== 'undefined' && !!Red.ficha && !!Red.firma, DEMO = !window.SITIO; // DEMO: la copia privada, donde no hay línea
  const corto_ = (n, l = 12) => n.length > l ? n.slice(0, l - 1) + '…' : n;
  Object.assign(Tor, {
    d: null, F: new Map(), Fed: 0, td: 0, tf: 0,
    ahora: () => Date.now() + ((typeof Cuenta !== 'undefined' && Cuenta.df) || 0) * 1000,
    k: () => DEMO ? 'a'.repeat(64) : Zap.llave(),

    /* ---------- Traer: lo que escribe la página y las fichas de la gente ---------- */
    pone(d) { const q = this.doc(d); if (!q) return false; if (this.d && (q.ed < this.d.ed || q.ed === this.d.ed && q.campeones.length < this.d.campeones.length)) return false; this.d = q; return true; },
    async trae(ya) {
      if (DEMO) return this.demoDoc(); if (!this.d) this.pone(lee('batazo-torneo-doc')); if (!ya && this.td && performance.now() - this.td < 3e4) return this.d; this.td = performance.now();
      const F = async u => { const r = await fetch(u, { cache: 'no-store' }); if (!r.ok) throw Error(r.status); return r.json(); }, t = Math.floor(Date.now() / 3e4); let ok = false;
      try { ok = this.pone(await F('datos/torneo.json' + (window.SITIO ? '?t=' + t : ''))); } catch {}
      if (window.SITIO && this.ahora() >= this.cierra(this.edicion(this.ahora())) - 6e4) try { ok = this.pone(await F('https://raw.githubusercontent.com/djpava25/top-vocal-chain/main/docs/batazo/datos/torneo.json?t=' + t)) || ok; } catch {} // si la página todavía no se ha puesto al día
      if (ok) pon('batazo-torneo-doc', this.d); return this.d;
    },
    async fichas(ed, ya) {
      if (DEMO) return this.demoF(); if (this.Fed !== ed) { this.F = new Map(); this.Fed = ed; this.tf = 0; this.tt = 0; } if (!web() || !ya && this.tf && performance.now() - this.tf < 12e3) return this.F; this.tf = performance.now();
      const todo = !(this.d?.ed >= ed) && !(this.tt && performance.now() - this.tt < 6e4); // antes del sorteo se cuentan todos, como mucho una vez por minuto
      try { await Red.abrir(); for (const x of await Red.fichas('tor' + ed, 6, 9e3, todo)) { const f = this.ficha(x.d, ed); if (f && !(this.F.get(x.k)?.t >= x.t) && await Red.legitima(x.e)) this.F.set(x.k, { ...f, t: x.t }); } if (todo) this.tt = performance.now(); this.red = 1; } catch (e) { console.warn('torneo', e); this.red = 0; this.tf = 0; }
      this.mia_(ed); return this.F;
    },
    mia_(ed) { // lo tuyo de este teléfono manda sobre lo que devuelvan los relevos
      const s = this.local(ed), k = this.k(); if (!s.in || k.length !== 64) return; const a = this.F.get(k), r = [...s.r]; for (const x of a?.r || []) if (!r.some(y => y[0] === x[0] && y[1] === x[1])) r.push(x);
      const y = aspecto(miPerfil()); this.F.set(k, { v: 1, ed, n: y.nombre, e: lin().eq ?? 0, c: s.c, r, j: s.j, t: a?.t || 0 });
    },

    /* ---------- Lo tuyo ---------- */
    local(ed) { const s = lee('batazo-torneo'); return s?.ed === ed ? s : { ed, in: 0, c: 0, r: [], j: null }; },
    guardaS: s => pon('batazo-torneo', s),
    apuntado(ed) { return !!this.local(ed).in || this.F.has(this.k()); },
    esSabado(ed) { return this.ahora() >= this.sabado(ed) - 17 * 36e5; },
    async manda(ed) {
      const r = Rk.yo(); if (!web() || !r?.s) return 0; await this.fichas(ed, true); const s = this.local(ed), f = this.F.get(r.k); if (!s.in && !f) return 0; s.in = 1; if (f) { s.c = s.c || f.c; s.r = [...s.r, ...f.r.filter(x => !s.r.some(y => y[0] === x[0] && y[1] === x[1]))].slice(-16); }
      const y = aspecto(miPerfil()), d = { v: 1, ed, n: y.nombre, e: lin().eq ?? 0, c: s.c, r: s.r, j: s.j }; this.guardaS(s); this.F.set(r.k, { ...d, t: Math.floor(this.ahora() / 1000) });
      let n = 0; try { n = await Red.ficha(r.s, 'tor' + ed, parseInt(r.k[0], 16) % 6, d, Cuenta.df || 0); } catch (e) { console.warn('torneo', e); }
      const q = this.local(ed); q.sucia = n ? 0 : 1; this.guardaS(q); return n;
    },
    async apunta(ed) {
      const s = this.local(ed); s.in = 1; if (this.esSabado(ed)) s.c = 1; this.guardaS(s); const n = await this.manda(ed); if (!n) { const q = this.local(ed); q.in = 0; this.guardaS(q); this.F.delete(this.k()); } return n;
    },
    reporta(T, gana, por) { // cómo quedó tu partido
      const s = this.local(T.ed); s.in = 1; s.r = [...s.r.filter(x => !(x[0] === T.id && x[1] === T.i)), [T.id, T.i, gana, por || '', this.ahora()]].slice(-16); s.j = null; this.guardaS(s); this.mia_(T.ed); this.reintenta(T.ed);
    },
    reintenta(ed, n = 0) { this.manda(ed).then(ok => { if (!ok && n < 12) setTimeout(() => this.reintenta(ed, n + 1), 15e3); }).catch(() => {}); },
    jugando(T) { const s = this.local(T.ed); s.in = 1; s.j = [T.id, T.i, this.ahora()]; this.guardaS(s); this.manda(T.ed).catch(() => {}); },
    vivo() { return this.d && this.d.ed >= this.edicion(this.ahora()) - (DEMO ? 99 : 0) ? this.llaves(this.d, this.F, this.ahora()) : null; }, // las llaves de este sábado, si ya se sortearon

    /* ---------- Textos ---------- */
    fecha(t) { const f = o => new Intl.DateTimeFormat('es-DO', o).format(t), h = f({ hour: 'numeric', minute: '2-digit' }), rd = new Intl.DateTimeFormat('es-DO', { hour: 'numeric', minute: '2-digit', timeZone: 'America/Santo_Domingo' }).format(t); return `${f({ weekday: 'long', day: 'numeric', month: 'long' })}, ${h}${h === rd ? '' : ` (${rd} en RD)`}`; },
    falta(t) { const m = Math.max(0, Math.ceil((t - this.ahora()) / 6e4)); return m > 2880 ? `faltan ${Math.floor(m / 1440)} días` : m > 90 ? `faltan ${Math.floor(m / 60)} h ${m % 60} min` : `faltan ${m} min`; },
    linea() { const t = this.ahora(), ed = this.edicion(t); return DEMO ? 'Míralo y pruébalo contra la máquina' : t >= this.sabado(ed) ? '¡Se está jugando ahora!' : this.esSabado(ed) ? 'Hoy a las 5 p. m. · apúntate antes de las 4' : 'Sábados a las 5 p. m. · apúntate'; },

    /* ---------- El dibujo de cada premio ---------- */
    dibujo(ed, w = 96) {
      const p = this.premio(ed), a = this.tono(ed, 66, 95), b = this.tono(ed, 40), c = this.tono(ed, 18), i = `tp${ed}${this.nd = (this.nd || 0) + 1}`, g = `<linearGradient id="${i}" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="${a}"/><stop offset=".5" stop-color="${b}"/><stop offset=".62" stop-color="${a}"/><stop offset="1" stop-color="${c}"/></linearGradient>`, o = '#ffcf3f';
      const F = {
        b: `<g transform="rotate(-38 60 60)"><path d="M6 55.500h7v9H6z" fill="${o}"/><path d="M12 57.500L44 57C58 55 70 50 98 49c9 0 14 4 14 11s-5 11-14 11c-28-1-40-6-54-8l-32-.5z" fill="url(#${i})" stroke="${c}" stroke-width="1.500"/><path d="M13 57.500h24v5H13z" fill="#111"/><path d="M17 57.500l5 5M25 57.500l5 5M33 57.500l4 4" stroke="${b}" stroke-width="1.500"/><path d="M48 56.300v7.400M103 49.800v20.400" stroke="${o}" stroke-width="3"/><text x="76" y="63.500" font-size="9.500" font-weight="900" font-style="italic" fill="#fff" stroke="${c}" stroke-width="2.200" paint-order="stroke" text-anchor="middle">SÁBADO #${ed}</text></g>`,
        g: `<path d="M34 104C18 92 12 70 16 52c2-7 11-6 12 1l4 16V26c0-9 13-9 13 0v28l2-34c1-9 13-8 13 1l-1 33 6-30c2-9 14-6 12 3l-6 31 12-22c5-8 15-2 11 6L81 72c-2 18-9 27-18 32z" fill="url(#${i})" stroke="${c}" stroke-width="2.500"/><path d="M31 71C45 58 66 58 81 68M38 100h24" fill="none" stroke="${o}" stroke-width="3" stroke-linecap="round"/><circle cx="54" cy="83" r="13" fill="${c}" stroke="${o}" stroke-width="2.500"/><text x="54" y="87.500" font-size="12" font-weight="900" fill="#fff" text-anchor="middle">#${ed}</text>`,
        m: [['', 14], ['matrix(-1 0 0 1 120 0)', 14]].map(([t]) => `<g transform="${t}"><path d="M14 108L12 78 6 54c-2-7 7-9 9-3l7 17-1-46c0-7 9-7 9 0l2 34 2-42c0-7 10-7 10 0l-1 43 4-34c1-7 10-5 9 2l-4 45-3 38z" fill="url(#${i})" stroke="${c}" stroke-width="2"/><path d="M13 90l38 1" stroke="${o}" stroke-width="6"/><path d="M19 72l28-5M23 80l24-3" stroke="${o}" stroke-width="2.200"/></g>`).join('') + `<text x="32" y="106" font-size="10" font-weight="900" fill="#fff" text-anchor="middle">#${ed}</text><text x="88" y="106" font-size="10" font-weight="900" fill="#fff" text-anchor="middle">#${ed}</text>`,
      };
      return `<svg class="tpd" viewBox="0 0 120 120" width="${w}" height="${w}" role="img" aria-label="${p.nombre}"><defs>${g}</defs><circle cx="60" cy="60" r="56" fill="${b}" opacity=".16"/>${F[p.t]}</svg>`;
    },
    carta(ed, dueno) { const p = this.premio(ed); return `<button class="tpre" data-ver="${ed}" style="--t:${this.tono(ed, 55)}">${this.dibujo(ed, 92)}<span><small>${dueno ? 'Lo ganó' : 'El premio'}</small><b>${p.nombre}</b><em>${dueno ? esc(dueno) : 'Solo el campeón lo tendrá. No se vuelve a dar.'}</em><i>Toca para verlo puesto</i></span></button>`; },

    /* ---------- El premio puesto en el pelotero ---------- */
    mios() { return DEMO ? lin().torDemo || [] : (this.d?.campeones || []).filter(c => c.k === this.k()).map(c => c.ed); },
    puesto(y) { // lo que lleva puesto. tpx: ya se comprobó. aj: es de otra persona y falta comprobarlo
      if (!y) return {}; if (y.tpx) return y.tpx; if (y.aj || !(y.mio || y === G?.yo || y === lin().yo || y === UI.borr)) return {}; const E = lin().tor || {}, M = this.mios(), o = {}; for (const t of ['b', 'g', 'm']) if (E[t] && M.includes(E[t]) && this.premio(E[t]).t === t) o[t] = E[t]; return o;
    },
    color: ed => new THREE.Color(Tor.tono(ed, 46)),
    viste(m, y) {
      const q = this.puesto(y), u = m?.mat?.userData.u; if (!u?.uTp) return m;
      if (q.g) { u.uTp.value.y = 1; u.uTpG.value.copy(this.color(q.g)); }
      if (q.m) { u.uTp.value.z = 1; u.uTpM.value.copy(this.color(q.m)); }
      if (q.b && m.bate && Cr.bate) { u.uTp.value.x = 1; u.uTpB.value.copy(this.color(q.b)); m.bate.geometry = Cr.bate(); this.graba(m, q.b, y); }
      return m;
    },
    graba(m, ed, y) { // el número del sábado y el nombre, en la parte gruesa del bate
      const t = m.o.texto, c = t?.image; if (!c?.getContext) return; const x = c.getContext('2d'), k = c.width / 512; x.save(); x.setTransform(k, 0, 0, k, 0, 0); x.clearRect(0, 950, 410, 74); x.textAlign = 'center'; x.textBaseline = 'middle'; x.lineJoin = 'round'; x.strokeStyle = '#05070d'; x.fillStyle = '#fff';
      const di = (s, px, Y, col) => { x.font = `italic 900 ${px}px "Saira Condensed","Arial Narrow",sans-serif`; x.lineWidth = px * .18; x.strokeText(s, 200, Y, 380); x.fillStyle = col; x.fillText(s, 200, Y, 380); };
      di(`SÁBADO #${ed}`, 46, 972, '#ffd75a'); di(aspecto(y).nombre.toUpperCase(), 28, 1008, '#fff'); x.restore(); t.needsUpdate = true;
    },
    ensaya(ed) { // para verlo puesto, aunque no sea tuyo
      if (modo !== 'menu' || !yo) return; const t = this.premio(ed).t, base = miPerfil() || { cara: 1, num: 27, bate: 0, medias: 1, cadena: 1, nombre: '' }, y = { ...base, tpx: { [t]: ed } }, e = G ? miEq() : PAIS[0]; Zap.deja?.(); yo.quitar(); yo = null; yo = t === 'g' ? defensor(y, e, true) : heroe(y, e, true); /* yo = null: que el de guante no herede la camisa ya borrada */ Mo.S.add(yo.g); ponMenu();
      const el = yo, t0 = reloj, s = lado(), v0 = UI.vista, r = $('#panel').getBoundingClientRect(), al = Mo.w / Mo.h < 1 && r.width > Mo.w * .85; let fin = false, mio;
      const acaba = Zap.deja = () => { if (fin) return; fin = true; if (Zap.deja === acaba) Zap.deja = null; if (paso === mio) paso = null; if (modo !== 'menu') return; if (yo === el) hacerYo(base, e); camMenu(false); };
      if (t === 'm') { yo.lleva = false; yo.puno = [.3, .3]; yo.anim('parado', { ciclo: true, mezcla: 0 }); } if (t === 'g') { yo.puno = [.5, .5]; yo.anim('parado', { ciclo: true, mezcla: 0 }); }
      camMenu(false); if (al) Cam.vista = clamp(.5 - (r.top / 2 + 8) / Mo.h, 0, .36);
      mio = paso = () => {
        const q = reloj - t0; if (yo !== el || modo !== 'menu' || UI.vista !== v0 || q > 9) return acaba(); yo.g.updateMatrixWorld(true);
        if (t === 'b') { const m = V(0, .56, 0).applyMatrix4(yo.bb.matrixWorld); yo.g.rotation.y = s * (.16 + .22 * Math.sin(q * .9)); Cam.va_(V(m.x - .10 * s, m.y + .04, m.z + 1.72), V(m.x + .02 * s, m.y - .02, m.z), al ? 27 : 25, 6); Est.foco(m, 1.8); }
        else { const m = yo.hueso(t === 'g' ? (yo.zurdo ? 'manoR' : 'manoL') : 'manoL', V()), n = t === 'm' ? yo.hueso('manoR', V()) : m, p = V((m.x + n.x) / 2, (m.y + n.y) / 2, (m.z + n.z) / 2); yo.g.rotation.y = s * (-.5 + .5 * Math.sin(q * .8)); Cam.va_(V(p.x, p.y + .18, p.z + (t === 'm' ? 1.7 : 1.35)), p, al ? 30 : 24, 6); Est.foco(p, 1.7); }
      };
    },
    ataCartas() { $$('[data-ver]').forEach(x => x.onclick = () => { Son.clic(); this.ensaya(+x.dataset.ver); }); },

    /* ---------- En línea: el que trae un premio lo firma con su llave, y el otro teléfono lo comprueba ---------- */
    texto: (sec, q) => `batazo/trofeo/${sec}/${q.b || 0}/${q.g || 0}/${q.m || 0}`,
    async ensena(D) { const M = D.mesa, s = lin().rk?.s; if (!D.real || !D.S || !M?.sec || !s) return; const q = this.puesto({ ...miPerfil(), mio: 1 }); if (!q.b && !q.g && !q.m) return; try { const f = await Red.firma(s, this.texto(M.sec, q)); if (D.mesa === M) D.S?.manda('tro', { q, f }); } catch (e) { console.warn('trofeo', e); } },
    async mira(D, d) {
      const M = D.mesa, q = d?.q; if (!M?.otro || !q || !/^[0-9a-f]{128}$/.test(d.f || '')) return; await this.trae(); const C = this.d?.campeones || [], E = ['b', 'g', 'm'].filter(t => q[t]).map(t => [t, C.find(c => c.ed === q[t] && this.premio(c.ed).t === t)]); if (!E.length || E.some(([, c]) => !c || c.k !== E[0][1].k)) return;
      if (!await Red.cuadra(E[0][1].k, this.texto(M.sec, q), d.f) || D.mesa !== M || !M.otro) return; const tpx = Object.fromEntries(E.map(([t]) => [t, q[t]])); M.otro.yo.tpx = tpx; const y = D.P?.[1 - D.soy]?.yo; if (y) y.tpx = tpx; const l = D.orden?.[1 - D.soy]?.[0]; if (l) l.tpx = tpx; if (!D.on) verMesa();
    },

    /* ---------- Pantallas ---------- */
    async ver() {
      olvidaSala(); paraBuscar(); if (Du.mesa || Du.S) Du.cierra(); DL.cierra(); if (modo !== 'menu') salirAlMenu(); else { quitar(amigos); caras = ''; hacerYo(miPerfil() || undefined); } camMenu(false); UI.vista = 'torneo'; UI.tema(); Son.gala = 0; clearInterval(this.tk);
      if (!DEMO) UI.panel('<h2>Torneo del sábado</h2><p class="info">Cargando…</p><div class="busca"><i></i></div><button class="lin" id="vuelve">Volver</button>', 'abajo'); if ($('#vuelve')) $('#vuelve').onclick = () => { Son.clic(); verLinea(); };
      if (web()) await Cuenta.hora(); await this.trae(true); const ed = DEMO ? this.d.ed : this.edicion(this.ahora()); if (UI.vista !== 'torneo') return; this.pinta(ed); await this.fichas(ed, true); if (UI.vista !== 'torneo') return; this.pinta(ed); if (this.local(ed).sucia) this.manda(ed);
      this.tk = setInterval(async () => { if (UI.vista !== 'torneo') return clearInterval(this.tk); await this.trae(); const e = DEMO ? this.d.ed : this.edicion(this.ahora()); await this.fichas(e); if (UI.vista === 'torneo' && !Zap.deja) this.pinta(e); }, 2e4);
      this.entrega();
    },
    pinta(ed) {
      if (UI.vista !== 'torneo') return; const t = this.ahora(), k = this.k(), sorteado = this.d?.ed === ed && this.d.L.some(Boolean), anulado = this.d?.ed === ed && !sorteado, M = sorteado ? this.llaves(this.d, this.F, t) : null, mio = M && this.mio(M, k), dentro = M && this.d.L.some(p => p?.k === k), C = M && this.campeon(M), yaApuntado = this.apuntado(ed), s = this.local(ed), n = this.F.size, ult = [...(this.d?.campeones || [])].reverse(), sig = this.sabado(ed);
      const cab = `<h2>Torneo del sábado <span class="tcod">${this.codigo(ed)}</span></h2><p class="info">${DEMO ? 'Aquí en tu copia se ensaya contra la máquina. El torneo de verdad es en la página.' : `${this.fecha(sig)}${t < sig ? ` · ${this.falta(sig)}` : ''}`}</p>`;
      let h = '';
      if (sorteado) {
        if (C) h = `<div class="aviso oro"><h3>${C.k === k ? '¡Ganaste el torneo!' : `Campeón: ${esc(C.n)}`}</h3><p>${ult.some(c => c.ed === ed) ? 'El premio ya está entregado.' : 'El premio se entrega en la noche, cuando se confirman las llaves.'}</p></div>`;
        else if (mio) { const otro = mio.a.k === k ? mio.b : mio.a; h = t < this.d.inicio ? `<div class="aviso oro"><h3>Te tocó: contra ${esc(otro.n)}</h3><p>${this.RONDAS[mio.r - 1]}. Vuelve a las ${new Intl.DateTimeFormat('es-DO', { hour: 'numeric', minute: '2-digit' }).format(this.d.inicio)}: si no entras en 5 minutos, pasa tu rival.</p></div>` : `<div class="aviso oro"><h3>${mio.empates ? 'Empate: se repite' : 'Te toca jugar'}</h3><p>${this.RONDAS[mio.r - 1]} contra ${esc(otro.n)}.</p></div><button class="gran" id="juega">${DEMO ? 'Jugar mi partido contra la máquina' : 'Jugar mi partido'}</button>${DEMO ? '<button class="seg" id="salta">Saltarlo y ganar<small>solo en tu copia, para probar rápido</small></button>' : ''}`; }
        else if (dentro) { const m = this.sigue(M, k); h = `<p class="info">${m && m.listo && m.gana?.k !== k ? 'Quedaste fuera. El sábado que viene hay otro.' : m?.estado === 'confirmando' ? 'Confirmando tu resultado. En unos minutos sale tu próximo rival.' : 'Esperando a tu próximo rival. Mira las llaves.'}</p>`; }
        else h = `<p class="info">${yaApuntado ? 'Esta vez no te tocó en el sorteo. El sábado que viene hay otro.' : 'Las llaves de hoy ya están sorteadas. Míralas, y apúntate para el otro sábado.'}</p>`;
        h += `<button class="${mio && t >= this.d.inicio ? 'seg' : 'gran'}" id="llv">Ver las llaves</button>`;
      } else if (anulado) h = '<p class="info">Este sábado no se apuntó suficiente gente. El que viene hay otro.</p>';
      else if (t >= this.cierra(ed)) h = '<div class="aviso oro"><h3>Sorteando las llaves…</h3><p>Salen en unos minutos. Deja esta pantalla o vuelve antes de las 5.</p></div><div class="busca"><i></i></div>';
      else if (!web()) h = '<a class="gran" href="https://analoghm.store/batazo/#torneo" target="_blank" rel="noopener">Apúntate en analoghm.store</a>';
      else h = `${yaApuntado ? `<div class="aviso oro"><h3>Estás apuntado</h3><p>${this.esSabado(ed) && s.c ? 'Confirmado. A las 4 salen las llaves.' : 'El sábado entra antes de las 4 y confirma: los confirmados tienen preferencia en el sorteo.'}</p></div>${this.esSabado(ed) && !s.c ? '<button class="gran" id="apu">Confirmar que voy</button>' : ''}` : '<button class="gran" id="apu">Apúntate</button>'}<p class="info">${n ? `${n} ${n === 1 ? 'persona apuntada' : 'personas apuntadas'}. ` : ''}Hay 16 puestos y se sortean el sábado a las 4.</p><button class="seg" id="voz">Pasar la voz<small>Manda el enlace y el código ${this.codigo(ed)}</small></button>`;
      const ant = ult.find(c => c.ed !== ed) || (C ? null : ult[0]);
      UI.panel(`${cab}${h}${this.carta(ed, ult.find(c => c.ed === ed)?.n)}${ant && ant.ed !== ed ? this.carta(ant.ed, ant.n) : ''}${DEMO ? '<button class="seg" id="otravez">Empezar el ensayo de nuevo<small>cada vuelta trae el premio siguiente</small></button>' : ''}<button class="lin" id="como">Cómo se juega</button><button class="lin" id="vuelve">Volver</button>`, 'abajo');
      const on = (id, f) => { if ($('#' + id)) $('#' + id).onclick = () => { Son.clic(); f(); }; };
      on('vuelve', () => verLinea()); on('como', () => this.reglas()); on('llv', () => this.verLlaves()); on('juega', () => this.jugar()); on('salta', () => { this.demoFin(true); this.pinta(this.d.ed); this.entrega(); }); on('otravez', () => { this.demoNuevo(); this.pinta(this.d.ed); }); this.ataCartas();
      if ($('#apu')) $('#apu').onclick = () => { Son.abrir(); Son.clic(); const f = async () => { if (UI.vista !== 'torneo') await this.ver(); const b = $('#apu'); if (b) { b.disabled = true; b.textContent = 'Apuntando…'; } const ok = await this.apunta(ed); if (UI.vista !== 'torneo') return; this.pinta(ed); if (!ok) return dice('No hay conexión. Prueba otra vez'); if (typeof Cuenta !== 'undefined' && Cuenta.va() && !Cuenta.N && Dentro) { await Cuenta.ofrece(`Para no perder tu puesto en el torneo (y tu premio si ganas).`); this.ver(); } }; miPerfil() ? f() : verPerfil(f); };
      on('voz', async () => { const u = `${location.origin}${location.pathname}#torneo`, texto = `¿Quieres participar en el torneo de Batazo? Apúntate. Sábados a las 5 p. m. (hora de RD) y el campeón se gana un ítem que nadie más tiene. Código: ${this.codigo(ed)}`, b = $('#voz'); if (navigator.share && matchMedia('(pointer:coarse)').matches) { try { await navigator.share({ title: 'Torneo de Batazo', text: texto, url: u }); return; } catch (e) { if (e.name === 'AbortError') return; } } try { await navigator.clipboard.writeText(`${texto} ${u}`); b.textContent = 'Copiado. Pégalo donde quieras'; } catch { b.textContent = u.replace(/^https?:\/\//, ''); } });
    },
    reglas() { UI.vista = 'reglastor'; UI.panel(`<h2>Cómo se juega</h2><ul class="pasos rkl"><li>Te apuntas cuando quieras antes del sábado a las 4 p. m. (hora de RD). Solo sale el nombre de tu pelotero.</li><li>A las 4 se sortean 16 puestos. Entran primero los que confirmaron ese día.</li><li>A las 5 empiezan las llaves. Cada cruce es un partido en vivo de tres entradas. El que gana avanza.</li><li>Tienes 5 minutos para entrar a tu partido. Si no llegas, pasa tu rival.</li><li>El que se va o se rinde en medio del partido, pierde.</li><li>Si cada uno marca que ganó (se cortó la señal, por ejemplo), es empate y se repite.</li><li>El campeón se gana el premio de ese sábado. Solo él lo puede usar y no se vuelve a dar.</li></ul><button class="gran" id="ok">Entendido</button>`, 'abajo'); $('#ok').onclick = () => { Son.clic(); this.ver(); }; },

    /* ---------- Las llaves ---------- */
    svg(M) {
      const k = this.k(), C = [72, 198, 324, 450], X = [6, 140, 264, 388], W = [122, 112, 112, 100], H = 34, ed = this.d.ed; let lineas = '', cajas = '', sellos = '';
      const xx = (c, der) => der ? 1000 - X[c] - W[c] : X[c];
      const caja = (c, der, cy, p, m) => { const gana = m?.listo && p && m.gana?.k === p.k, fuera = m?.listo && p && m.gana && !gana, x = xx(c, der); cajas += `<g class="${gana ? 'g' : ''}${fuera ? ' f' : ''}${p?.k === k ? ' yo' : ''}${p ? '' : ' v'}"><rect x="${x}" y="${cy - H / 2}" width="${W[c]}" height="${H}" rx="5"/><text x="${x + W[c] / 2}" y="${cy + 6}">${p ? esc(corto_(p.n, c === 3 ? 10 : 12)) : m && (c ? m.sabea && m.sabeb : true) ? '—' : ''}</text></g>`; };
      const une = (c, der, y1, y2, y3, activa) => { const x0 = der ? xx(c, der) : xx(c, der) + W[c], x1 = der ? xx(c + 1, der) + W[c + 1] : xx(c + 1, der), xm = (x0 + x1) / 2; lineas += `<path class="${activa}" d="M${x0} ${y1}H${xm}V${y2}H${x0}M${xm} ${y3}H${x1}"/>`; };
      const sello = (x, y, t, cl) => { const w = t.length * 9 + 16; sellos += `<g class="s ${cl}"><rect x="${x - w / 2}" y="${y - 12}" width="${w}" height="24" rx="6"/><text x="${x}" y="${y + 5}">${t}</text></g>`; };
      const marca = (m, x, y) => { if (m.estado === 'empate' || m.empates && !m.listo) sello(x, y, 'EMPATE', 'e'); else if (m.estado === 'jugando') sello(x, y, 'EN VIVO', 'j'); else if (m.estado === 'confirmando') sello(x, y, 'CONFIRMANDO', 'c'); };
      for (const m of Object.values(M)) {
        const { r, n } = m;
        if (r < 4) { const der = r === 1 ? n >= 4 : r === 2 ? n >= 2 : n === 1, j = n % 4, ya = r === 1 ? [C[j] - 24, C[j] + 24] : r === 2 ? [C[(2 * n) % 4], C[(2 * n + 1) % 4]] : [135, 387], yb = r === 1 ? C[j] : r === 2 ? (ya[0] + ya[1]) / 2 : 261; caja(r - 1, der, ya[0], m.a, m); caja(r - 1, der, ya[1], m.b, m); une(r - 1, der, ya[0], ya[1], yb, m.listo && m.gana ? 'on' : ''); const x0 = der ? xx(r - 1, der) : xx(r - 1, der) + W[r - 1]; marca(m, x0 + (der ? -6 : 6), r === 1 ? C[j] : yb); }
        else { caja(3, false, 261, m.a, m); caja(3, true, 261, m.b, m); lineas += `<path class="${m.gana ? 'on' : ''}" d="M${xx(3, false) + W[3]} 261H${xx(3, true)}M500 261V150"/>`; marca(m, 500, 300); }
      }
      const c = this.campeon(M), p = this.premio(ed);
      const centro = `<g class="camp${c ? ' ya' : ''}"><rect x="410" y="96" width="180" height="56" rx="8"/><text x="500" y="119" class="t">CAMPEÓN</text><text x="500" y="142">${c ? esc(corto_(c.n, 15)) : '¿Quién será?'}</text></g><g transform="translate(456 2) scale(.74)">${this.dibujo(ed, 120).replace('<svg', '<svg x="0" y="0"')}</g><text x="500" y="340" class="pn">${p.nombre}</text>`;
      return `<svg class="llvs" viewBox="0 0 1000 500" preserveAspectRatio="xMidYMid meet" role="img" aria-label="Llaves del torneo">${lineas}${cajas}${centro}${sellos}</svg>`;
    },
    async verLlaves() {
      olvidaSala(); if (Du.mesa || Du.S) Du.cierra(); if (modo !== 'menu') salirAlMenu(); camMenu(false); UI.vista = 'llaves'; clearInterval(this.tk); Zap.deja?.(); await this.trae(); if (!this.d?.L.some(Boolean)) return this.ver(); const ed = this.d.ed; let visto = '';
      const pinta = () => { if (UI.vista !== 'llaves') return; const M = this.llaves(this.d, this.F, this.ahora()), mio = this.mio(M, this.k()), puede = mio && this.ahora() >= this.d.inicio, q = this.svg(M) + puede; if (q.replace(/id="tp\w+"|url\(#tp\w+\)/g, '') === visto) return; visto = q.replace(/id="tp\w+"|url\(#tp\w+\)/g, '');
        UI.panel(`<header><h2>Llaves <span class="tcod">${this.codigo(ed)}</span></h2><p class="nota">${this.d.n} apuntados</p></header><div class="llv">${this.svg(M)}</div><div class="llvb">${puede ? '<button class="gran" id="juega">Jugar mi partido</button>' : ''}<button class="seg" id="vuelve">Volver</button></div>`, 'llaves'); $('#vuelve').onclick = () => { Son.clic(); this.ver(); }; if ($('#juega')) $('#juega').onclick = () => { Son.abrir(); Son.clic(); this.jugar(); }; };
      pinta(); await this.fichas(ed, true); pinta(); this.tk = setInterval(async () => { if (UI.vista !== 'llaves') return clearInterval(this.tk); await this.trae(); await this.fichas(ed); pinta(); }, 1e4);
    },

    /* ---------- Tu partido ---------- */
    async jugar() {
      clearInterval(this.tk); const ed = this.d.ed; await this.fichas(ed, true); const M_ = this.llaves(this.d, this.F, this.ahora()), k = this.k(), m = this.mio(M_, k); if (!m || this.ahora() < this.d.inicio) return this.verLlaves(); const a = m.a.k === k, otro = a ? m.b : m.a;
      const T = { ed, id: m.id, i: m.i, rk: otro.k, rn: otro.n, re: otro.e, ronda: this.RONDAS[m.r - 1], desde: this.ahora(), ok: false };
      if (DEMO) return entraMesa({ tipo: 'maquina', dueno: true, sec: '', cod: '', modo: 'partido', tor: { ...T, demo: 1 } });
      try { await Red.abrir(); } catch { return dice('No hay conexión. Prueba otra vez'); }
      entraMesa({ tipo: 'torneo', dueno: a, sec: `torneo/${ed}/${m.id}/${m.i}/${m.a.k.slice(0, 12)}-${m.b.k.slice(0, 12)}`, cod: '', modo: 'partido', tor: T }); this.vigilaSala(Du.mesa);
    },
    vigilaSala(M) { // la espera: si el rival no llega en 5 minutos, pasas; y si ya están los dos, a los 40 segundos se escoge equipo solo
      clearInterval(M.tk); let juntos = 0; M.tk = setInterval(() => {
        if (Du.mesa !== M || Du.on) return clearInterval(M.tk); const T = M.tor, t = this.ahora();
        if (!M.otro) { juntos = 0; const q = this.ESPERA - (t - T.desde), e = $('#tespera'); if (q > 0) { if (e) e.textContent = `Si no llega en ${Math.floor(q / 6e4)}:${String(Math.floor(q / 1000) % 60).padStart(2, '0')}, pasas tú.`; } else if (!T.paso && Red.conexiones() >= 2) { T.paso = 1; this.reporta(T, this.k(), 'nollego'); clearInterval(M.tk); Du.cierra(); UI.vista = 'aviso'; aviso(`${T.rn} no llegó`, 'Pasas tú. Se confirma en 3 minutos, y ahí sale tu próximo rival en las llaves.', 'Ver las llaves', () => this.verLlaves()); } return; }
        if (!T.ok) { if (Date.now() - (T.vio || Date.now()) > 12e3) { T.vio = 0; Du.conecta(M); M.otro = null; verMesa(); } return; } // alguien que no es tu rival se metió en la sala
        juntos ||= Date.now(); if (!M.listo && Date.now() - juntos > 4e4) { if (M.eq === null || M.eq === M.otro.eq) { const L = EQ.map((e, i) => i).filter(i => i > 5 === M.otro.eq > 5 && i !== M.otro.eq); M.eq = L[rnd(L.length) | 0]; } M.listo = true; Du.dime(); verMesa(); Du.arranca(); }
      }, 500);
    },
    salaTexto: sec => `batazo/torneo/sala/${sec}`,
    async firmaSala(D) { const M = D.mesa, s = lin().rk?.s; if (!s || !M?.sec) return; try { const f = await Red.firma(s, this.salaTexto(M.sec)); if (D.mesa === M) D.S?.manda('tor', { f }); } catch (e) { console.warn('torneo', e); } },
    async reconoce(D, d) { const M = D.mesa; if (!M?.tor || !/^[0-9a-f]{128}$/.test(d?.f || '') || !await Red.cuadra(M.tor.rk, this.salaTexto(M.sec), d.f) || D.mesa !== M) return; M.tor.ok = true; if (M.tor.pend) { const p = M.tor.pend; M.tor.pend = null; D.llego('empieza', p); } else D.arranca(); if (!D.on && UI.vista === 'mesa') verMesa(); },
    mesa(M) { // la sala, vestida de torneo
      const p = $('#panel'), T = M.tor, o = M.otro; p.querySelector('.modos')?.remove(); for (const n of p.querySelectorAll('.sala,#comparte')) n.remove();
      if (!o) { const h = p.querySelector('h2'), i = p.querySelector('.info'); if (h) h.textContent = `${T.ronda}: contra ${T.rn}`; if (i) i.innerHTML = `Esperando a que ${esc(T.rn)} entre. No cierres esta pantalla. <b id="tespera"></b>`; }
      p.insertAdjacentHTML('afterbegin', `<p class="ttag">Torneo del sábado · ${T.ronda}</p>`); const v = $('#vuelve'); if (v) { v.textContent = 'Volver a las llaves'; v.onclick = () => { Son.clic(); Du.cierra(); T.demo ? this.ver() : this.verLlaves(); }; }
    },
    termina(T, gano, por) { if (T.demo) return this.demoFin(gano); this.reporta(T, gano ? this.k() : T.rk, por); },

    /* ---------- La entrega del premio ---------- */
    async entrega() { // ¿ganaste alguno que no has visto?
      await this.trae(); const L = lin(), v = L.torVistos || [], ed = this.mios().find(e => !v.includes(e)); if (!ed || modo !== 'menu' || Du.mesa || !['portada', 'casa', 'torneo', 'linea'].includes(UI.vista) || Zap.deja) return; const p = this.premio(ed); L.torVistos = [...v, ed]; guardaLin(); UI.vista = 'ganetor'; clearInterval(this.tk);
      UI.panel(`<h2>¡Campeón del torneo!</h2>${this.dibujo(ed, 170)}<p>Te ganaste <b>${p.nombre}</b>. Es tuyo para siempre: nadie más lo puede usar y no se vuelve a dar.</p><button class="gran" id="ok">Ponérmelo</button><button class="lin" id="no">Después</button>`, 'abajo tarjeta'); camMenu(false); Son.toca('aplauso', .9, { bus: 'gente' }); Fx.papelitos(true, V(0, 0, -5), this.tono(ed, 60), '#ffd23f'); setTimeout(() => { if (modo === 'menu') Fx.limpia(); }, 9000);
      $('#no').onclick = () => { Son.clic(); this.ver(); }; $('#ok').onclick = () => { Son.clic(); L.tor = { ...L.tor, [p.t]: ed }; guardaLin(); if (!miPerfil()) return this.ver(); this.ver().then(() => setTimeout(() => this.ensaya(ed), 300)); };
    },

    /* ---------- En Pelotero ---------- */
    editor() {
      const M = this.mios(), E = lin().tor || {}; return `<div class="campo alto ttro"><span><b>Premios del torneo</b></span>${M.length ? `<div class="chips">${M.map(ed => { const p = this.premio(ed); return `<button type="button" class="chip" data-tor="${ed}" aria-pressed="${E[p.t] === ed}" style="--t:${this.tono(ed, 55)}">${p.nombre}</button>`; }).join('')}</div>` : '<p class="nota">Gana un torneo de sábado y tu premio sale aquí.</p>'}</div>`;
    },
    ataEditor(b) { $$('[data-tor]').forEach(x => x.onclick = () => { const ed = +x.dataset.tor, t = this.premio(ed).t, L = lin(), si = L.tor?.[t] !== ed; L.tor = { ...L.tor }; if (si) L.tor[t] = ed; else delete L.tor[t]; guardaLin(); Son.clic(); $$('[data-tor]').forEach(y => y.setAttribute('aria-pressed', L.tor[this.premio(+y.dataset.tor).t] === +y.dataset.tor)); UI.tocado = 1; if (modo === 'menu') { hacerYo(b, G ? miEq() : PAIS[0]); if (si) this.ensaya(ed); } }); },

    /* ---------- El ensayo de tu copia: las mismas llaves, con gente inventada y contra la máquina ---------- */
    NOMBRES: ['El Flaco', 'Tito', 'La Pared', 'Cheo', 'Papo', 'Moreno', 'Yiyo', 'El Toro', 'Kiko', 'Nano', 'Pelú', 'Chispa', 'Bebo', 'Raulín', 'Quico'],
    demoS() { let s = lee('batazo-torneo-demo'); if (!s) pon('batazo-torneo-demo', s = { v: 1, ed: 1, inicio: Date.now() - 1000, r: {} }); return s; },
    demoDoc() { const s = this.demoS(), yo_ = { k: this.k(), n: aspecto(miPerfil()).nombre, e: lin().eq ?? 0 }, L = Array(16).fill(null); [yo_, ...this.NOMBRES.map((n, i) => ({ k: (i + 1).toString(16).padStart(64, '0'), n, e: i % 6 }))].forEach((p, i) => { L[i] = p; }); return this.d = { v: 1, demo: 1, ed: s.ed, inicio: s.inicio, n: 16, L, campeones: (lin().torDemo || []).map(ed => ({ ed, k: this.k(), n: yo_.n, t: 0 })) }; },
    demoF() { const s = this.demoS(); return this.F = new Map(Object.entries(s.r).map(([k, r]) => [k, { r, j: null }])); },
    demoNuevo() { const s = this.demoS(); pon('batazo-torneo-demo', { v: 1, ed: s.ed + 1, inicio: Date.now() - 1000, r: {} }); this.demoDoc(); this.demoF(); },
    demoFin(gano) { // tu partido como quedó; los demás de la ronda se deciden solos
      const s = this.demoS(); this.demoDoc(); let M = this.llaves(this.d, this.demoF(), Date.now()); const k = this.k(), mio = this.mio(M, k); if (!mio) return; const anota = (m, g) => { for (const p of [m.a, m.b]) (s.r[p.k] ||= []).push([m.id, m.i, g.k, '', Date.now()]); };
      anota(mio, gano ? (mio.a.k === k ? mio.a : mio.b) : (mio.a.k === k ? mio.b : mio.a)); const otros = () => Object.values(M).filter(m => !m.listo && m.a && m.b && m.a.k !== k && m.b.k !== k && (gano ? m.r <= mio.r : true));
      for (let v = 0; v < 5; v++) { for (const m of otros()) anota(m, rnd() < .5 ? m.a : m.b); pon('batazo-torneo-demo', s); M = this.llaves(this.d, this.demoF(), Date.now()); if (!otros().length) break; }
      const c = this.campeon(M); if (c?.k === k) { const L = lin(); if (!(L.torDemo || []).includes(s.ed)) { L.torDemo = [...(L.torDemo || []), s.ed]; guardaLin(); } this.demoDoc(); }
    },
  });

  Tor.pone(lee('batazo-torneo-doc')); if (web()) setTimeout(() => Tor.trae().catch(() => {}), 4000); // los premios que ya hay, para verlos puestos desde que abre

  /* ---------- Las letras y los colores ---------- */
  document.head.insertAdjacentHTML('beforeend', `<style>
.tcod{font-size:17px;font-style:normal;background:#ffffff1f;padding:2px 8px;vertical-align:3px;letter-spacing:.06em}
.torb{display:grid;gap:2px;text-align:left;width:100%;padding:10px 14px 11px;background:linear-gradient(100deg,#2f7bff40,#ffffff12 70%);border-left:5px solid #5aa2ff}.torb b{font-size:22px;font-weight:900;font-style:italic;line-height:1.05}.torb small{color:var(--sub);font-weight:700;font-size:16px}.portada .torb{max-width:400px;background:linear-gradient(100deg,#1b4fb8e6,#0b101ce6 80%)}
.tpre{display:grid;grid-template-columns:auto 1fr;gap:12px;align-items:center;text-align:left;width:100%;padding:8px 12px;background:#ffffff0f;border-left:5px solid var(--t)}.tpre span{display:grid;line-height:1.15}.tpre small{color:var(--sub);font-weight:700}.tpre b{font-size:22px;font-weight:900;font-style:italic;color:var(--t);filter:brightness(1.35)}.tpre em{font-style:normal;font-size:16px}.tpre i{font-style:normal;font-size:14px;color:var(--sub);text-decoration:underline}
.tpd{display:block;flex:none;margin:0 auto}.ttag{font-weight:800;color:var(--oro);text-align:center;letter-spacing:.04em}.ttro .chip{border-left:6px solid var(--t)}.ttro .chip[aria-pressed=true]{box-shadow:0 0 0 3px var(--oro)}
#juego #panel.llaves{left:0;right:0;top:0;bottom:0;width:auto;max-height:none;border:0;grid-template-rows:auto minmax(0,1fr) auto;align-content:stretch;gap:6px;padding-top:calc(8px + var(--st));background:#070a12f5}
.llv{min-height:0;overflow:auto;display:grid;align-items:center}.llvs{width:100%;height:100%;min-width:680px;font-family:"Saira Condensed","Arial Narrow",sans-serif}#juego #panel.llaves~#mus{display:none}
.llvb{display:flex;gap:6px;justify-content:center}.llvb button{flex:1;min-height:46px;max-width:360px}
.llvs path{fill:none;stroke:#ffffff55;stroke-width:2}.llvs path.on{stroke:#ffc933;stroke-width:3}.llvs rect{fill:#ffffff14;stroke:#ffffff50;stroke-width:1.5}.llvs text{fill:#f6f3ea;font-size:18px;font-weight:700;text-anchor:middle}
.llvs g.g rect{fill:#ffc933;stroke:#fff3b4}.llvs g.g text{fill:#1a1200;font-weight:900}.llvs g.f{opacity:.45}.llvs g.v rect{fill:#ffffff08;stroke:#ffffff30}.llvs g.yo rect{stroke:#5aa2ff;stroke-width:4}
.llvs .camp rect{stroke:#ffc933;stroke-width:2.5;fill:#ffc93318}.llvs .camp.ya rect{fill:#ffc933}.llvs .camp text{font-size:21px;font-weight:900;font-style:italic}.llvs .camp.ya text{fill:#1a1200}.llvs .camp .t{font-size:14px;font-style:normal;letter-spacing:.12em;fill:#ffc933}.llvs .camp.ya .t{fill:#5a3a00}.llvs .pn{font-size:16px;fill:#aab3c7}
.llvs .s rect{fill:#1f8f3f;stroke:#8dffb0}.llvs .s text{font-size:14px;font-weight:900;fill:#eaffef}.llvs .s.j rect{fill:#b3202c;stroke:#ff9d8f}.llvs .s.c rect{fill:#22304f;stroke:#8fb4ff}
</style>`);

  /* ---------- El premio en 3D: se le añade al material de los peloteros ---------- */
  const oro = 'vec3(1.,.55,.05)';
  Tor.shader = f => f.replace('uniform vec2 uBv;', 'uniform vec2 uBv;uniform vec3 uTp,uTpB,uTpG,uTpM;')
    .replace('else if(z==11&&uBv.x>.5){', `else if(z==11&&uTp.x>.5){float y=vB.y,a=atan(vB.z,vB.x),p=fract(y*7.+a*.3183);
 c=uTpB*(.80+.4*nz(vec3(a*9.,y*40.,0.)));c=mix(c,${oro},(1.-smoothstep(.05,.08,abs(p-.5)))*step(.36,y)*step(y,.80));gRug=.20;gMet=.80;
 if(y<.315&&y>.028){float s=fract(y*24.-a*.15915);c=mix(vec3(.01),uTpB*.45,step(.62,s));gRug=.55;gMet=.15;}
 else if(y<=.028||y>.850||abs(y-.505)<.007||abs(y-.838)<.007){c=${oro};gMet=1.;gRug=.18;}
 float r=length(vB.xz),s=(y-.533)/.300;if(uBv.y<0.)s=1.-s;float w=mod(a+1.0472,2.0944)-1.0472,h=.5+w*r/.052;
 if(s>0.&&s<1.&&h>0.&&h<1.){vec4 x=texture2D(tTx,vec2(.0078+s*.7656,.0020+h*.0684));c=mix(c,x.rgb,x.a);gRug=mix(gRug,.34,x.a);gMet=mix(gMet,.15,x.a);}
 totalEmissiveRadiance+=uTpB*(.14+.5*pow(max(0.,sin(y*11.-uTi*3.)),10.));}
else if(z==11&&uBv.x>.5){`)
    .replace('else if(z==10){', `else if(z==10&&uTp.y>.5){float g=nz(vB*260.),q=fract((vB.x+vB.y*.7+vB.z)*17.);c=uTpG*(.80+.35*g);c=mix(c,${oro},1.-step(.13,q));gMet=.70;gRug=.26;totalEmissiveRadiance+=uTpG*(.10+.35*pow(max(0.,sin(vB.y*24.-uTi*3.)),12.));}
else if(z==10){`)
    .replace('c=mix(c,g,t);gRug=mix(gRug,.62,t);', `c=mix(c,g,t);gRug=mix(gRug,.62,t);if(uTp.z>.5){vec3 q=uTpM*(.75+.5*pal);q=mix(q,${oro},1.-step(.24,fract((vB.x+vB.y)*34.)));c=mix(c,q,t);gMet=mix(gMet,.75,t);gRug=mix(gRug,.24,t);totalEmissiveRadiance+=uTpM*.22*t;}`);
  const mat0 = Pel.material;
  Pel.material = o => {
    const m = mat0(o), u = m.userData.u; u.uTp = { value: new THREE.Vector3() }; u.uTpB = { value: new THREE.Color() }; u.uTpG = { value: new THREE.Color() }; u.uTpM = { value: new THREE.Color() };
    const antes = m.onBeforeCompile, clave = m.customProgramCacheKey; m.onBeforeCompile = (s, r) => { antes(s, r); Object.assign(s.uniforms, { uTp: u.uTp, uTpB: u.uTpB, uTpG: u.uTpG, uTpM: u.uTpM }); s.fragmentShader = Tor.shader(s.fragmentShader); }; m.customProgramCacheKey = () => clave.call(m) + 'tor'; return m;
  };

  /* ---------- Los enganches con el juego ---------- */
  const heroe0 = heroe; heroe = function (y, e, local) { return Tor.viste(heroe0(y, e, local), y); };
  const defensor0 = defensor; defensor = function (y, e, local, ...x) { return Tor.viste(defensor0(y, e, local, ...x), y); };
  const rival0 = hacerRival; hacerRival = function (e, local, barrio, op) { // en línea, el que lanza es un muñeco del equipo: si el otro tiene guante de premio, se le pone
    const r = rival0(e, local, barrio, op); if (Du.on && Du.D && Du.P?.[0]) { const p = Du.P[Du.D.alta ? 1 : 0]?.yo, q = Tor.puesto(p), u = pit?.mat?.userData.u; if (q.g && u?.uTp) { u.uTp.value.y = 1; u.uTpG.value.copy(Tor.color(q.g)); } } return r;
  };
  const mesa0 = verMesa; verMesa = function () { mesa0(); const M = Du.mesa; if (M?.tor && !Du.on && UI.vista === 'mesa') Tor.mesa(M); };
  const fin0 = terminarDuelo; terminarDuelo = function () { const M = Du.mesa, D = Du.D; if (M?.tor && D?.fin && !M.tor.hecho) { M.tor.hecho = 1; Tor.termina(M.tor, D.fin.g === Du.soy, D.fin.por); } return fin0(); };
  const pinta0 = pintaFin; pintaFin = function () {
    pinta0(); const M = Du.mesa; if (!M?.tor || UI.vista !== 'fin') return; $('#otra')?.remove(); $('#nuevo')?.remove(); const b = $('#sale'); if (b) { b.className = 'gran'; b.textContent = 'Ver las llaves'; b.onclick = () => { Son.clic(); const demo = M.tor.demo; Du.sal(); demo ? Tor.ver().then(() => Tor.entrega()) : Tor.verLlaves(); }; }
  };
  const O = {}; for (const f of ['saluda', 'llego', 'arranca', 'monta', 'guarda', 'conecta', 'sal', 'salio']) O[f] = Du[f];
  Du.saluda = function () { O.saluda.call(this); const M = this.mesa; if (!M || !this.S) return; Tor.ensena(this); if (M.tipo === 'torneo') Tor.firmaSala(this); };
  Du.llego = function (t, d) {
    const M = this.mesa; if (t === 'tro') return Tor.mira(this, d);
    if (M?.tor) { if (t === 'tor') return Tor.reconoce(this, d); if (M.tipo === 'torneo') { if (t === 'empieza' && !M.tor.ok) { M.tor.pend = d; return; } if (t === 'hola') { M.tor.vio ||= Date.now(); if (d?.yo) d = { ...d, yo: { ...d.yo, nombre: M.tor.rn } }; } } else if (t === 'hola' && M.tor.demo) d = { ...d, yo: { ...d.yo, nombre: M.tor.rn } }; }
    return O.llego.call(this, t, d);
  };
  Du.arranca = function () { const M = this.mesa; if (M?.tipo === 'torneo' && !M.tor.ok) return; return O.arranca.call(this); };
  Du.monta = function (sigue) { const M = this.mesa; if (M?.tor && !M.tor.demo) Tor.jugando(M.tor); return O.monta.call(this, sigue); };
  Du.guarda = function () { O.guarda.call(this); if (this.real && this.mesa?.tor) { const g = lee('batazo-duelo'); if (g) pon('batazo-duelo', { ...g, tor: this.mesa.tor }); } };
  Du.conecta = function (M) { if (M.vuelve) { const g = lee('batazo-duelo'); if (g?.tor && g.sec === M.sec) Object.assign(M, { tipo: 'torneo', tor: { ...g.tor, ok: true } }); } return O.conecta.call(this, M); };
  Du.sal = function (rinde) { const M = this.mesa; if (rinde && M?.tor && this.on && !this.D?.fin && !M.tor.hecho) { M.tor.hecho = 1; Tor.termina(M.tor, false, 'rinde'); } return O.sal.call(this, rinde); };
  Du.salio = function () { const M = this.mesa; if (M?.tor && !this.on) Object.assign(M.tor, { ok: false, vio: 0, pend: null, desde: Tor.ahora() }); return O.salio.call(this); };

  const linea0 = verLinea; verLinea = function () {
    linea0(); if (UI.vista !== 'linea') return; $('#panel h2')?.insertAdjacentHTML('afterend', `<button class="torb" id="tor"><b>Torneo del sábado</b><small>${Tor.linea()}</small></button>`); if ($('#tor')) $('#tor').onclick = () => { Son.abrir(); Son.clic(); Tor.ver(); };
    const c = $('#cod'), e = $('#entra'); if (c && e) { const antes = e.onclick, va = () => /^\s*sab\d\d\s*$/i.test(c.value) ? Tor.ver() : antes(); e.onclick = va; c.onkeydown = x => { if (x.key === 'Enter') va(); }; } // el código del torneo también entra por aquí
  };
  const portada0 = UI.portada; UI.portada = function () {
    portada0.call(this); const b = $('#lin'); if (b) { (b.closest('.dos') || b).insertAdjacentHTML('beforebegin', `<button class="torb" id="ptor"><b>Torneo del sábado</b><small>${Tor.linea()}</small></button>`); $('#ptor').onclick = () => { Son.abrir(); Son.clic(); Tor.ver(); }; } Tor.entrega();
  };
  const editor0 = UI.editor; UI.editor = function (b, pie) { const h = editor0.call(this, b, pie), i = h.indexOf('<div class="campo alto"><span>Protectores</span>'); return i < 0 ? h : h.slice(0, i) + Tor.editor() + h.slice(i); };
  const atar0 = UI.atarEditor; UI.atarEditor = function (b, e) { atar0.call(this, b, e); Tor.ataEditor(b); };
  const enlace0 = Du.enlace; Du.enlace = () => { if (/^#torneo$/i.test(location.hash) && !(lee('batazo-duelo')?.D && Date.now() - lee('batazo-duelo').t < 90000)) { try { history.replaceState(null, '', location.pathname); } catch {} Tor.ver(); return true; } return enlace0(); };
  addEventListener('hashchange', () => { if (/^#torneo$/i.test(location.hash) && typeof Juego !== 'undefined' && Juego.listo) location.reload(); });
}
