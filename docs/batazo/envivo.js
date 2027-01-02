// Transmisión del torneo del sábado, solo para el dueño del juego: mira los partidos en vivo sin jugar, para pasarlos por TikTok.
// Este teléfono solo oye la sala de cada partido: los jugadores mandan cada lanzamiento y lo que pasó, y aquí se vuelve a dibujar en 3D, unos segundos detrás. No manda nada a las salas.
// Se entra desde la pantalla del torneo (el botón solo le sale al dueño) o por el enlace #envivo. Va cargado después de torneoui.js.
{
  /* ---------- Lo que repite cada jugador para la transmisión ---------- */
  // Quien se sienta tarde no oyó la presentación: en los partidos del torneo cada teléfono repite, antes de cada lanzamiento, los equipos, su pelotero y cómo va el juego
  const avisaTv = async () => {
    try {
      const M = Du.mesa, s = lin().rk?.s; if (!M?.tor || M.tipo !== 'torneo' || !s || !Du.S || !Du.P?.[0] || !Du.D) return; const d = { soy: Du.soy, eqs: Du.P.map(p => p.eq), yo: aspecto(miPerfil()), D: clon(Du.D) };
      M.tvF ||= await Red.firma(s, Tor.salaTexto(M.sec)); if (Du.mesa === M) Du.S?.manda('tv', { f: M.tvF, ...d });
    } catch (e) { console.warn('envivo', e); }
  };
  const bat0 = bateoEnLinea, lan0 = lanzoEnLinea;
  bateoEnLinea = function (ses) { avisaTv(); return bat0(ses); };
  lanzoEnLinea = function (ses) { avisaTv(); return lan0(ses); };

  /* ---------- Quién puede transmitir ---------- */
  // u: el usuario de su V de creador (esa firma solo la puede hacer él). h: el principio de la llave de su pelotero, la que va en su código de creador
  const DUENO = { u: ['djpavaproduce'], h: ['87714c0407b2dce808cc'] };
  const puede = () => { const v = Cr.yo(); return DUENO.h.includes(Cr.h()) || !!v && DUENO.u.includes(v.u); };

  /* ---------- El oído: se conecta a los mismos relevos del juego, solo a escuchar ---------- */
  const enc = new TextEncoder(), dec = new TextDecoder(), huella = async s => new Uint8Array(await crypto.subtle.digest('SHA-256', enc.encode(s)));
  const Oreja = {
    U: window.BATAZO_RELEVOS || ['nostr.overmind.lol', 'bucket.coracle.social', 'relay.primal.net', 'fanfares.nostr1.com', 'purplerelay.com', 'no.str.cr', 'nos.lol', 'soloco.nl', 'nostr.liberty.fans', 'yabu.me'].map(t => 'wss://' + t),
    T: new Map(), W: [], visto: new Set(), oye: null, on: false, q: '',
    async pon(secs) { // las salas que hay que oír ahora
      const N = new Map();
      for (const sec of secs) { const tema = Array.from((await huella('batazo/tema/' + sec)).subarray(0, 16), x => x.toString(16).padStart(2, '0')).join(''); N.set(tema, this.T.get(tema) || { sec, llave: await crypto.subtle.importKey('raw', await huella('batazo/llave/' + sec), 'AES-GCM', false, ['decrypt']) }); }
      if (!this.on) return; this.T = N; const q = [...N.keys()].sort().join(); if (q !== this.q) { this.q = q; this.W.forEach(r => this.pide(r)); }
    },
    pide(r) { if (r.w?.readyState !== 1) return; try { r.w.send(this.T.size ? JSON.stringify(['REQ', 'tv', { kinds: [29271], '#x': [...this.T.keys()], since: Math.floor(Date.now() / 1000) - 60 }]) : '["CLOSE","tv"]'); } catch {} },
    abre() { this.on = true; if (!this.W.length) this.W = this.U.map(url => ({ url, w: null, i: 0, r: 0 })); this.W.forEach(r => this.conecta(r)); },
    conecta(r) {
      if (!this.on || r.w && r.w.readyState < 2) return; let w; try { w = r.w = new WebSocket(r.url); } catch { return; }
      w.onopen = () => { r.i = 0; this.pide(r); }; w.onmessage = e => this.llega(e.data);
      w.onclose = w.onerror = () => { if (r.w !== w) return; r.w = null; if (this.on) { clearTimeout(r.r); r.r = setTimeout(() => this.conecta(r), 600 * 1.8 ** Math.min(6, r.i++)); } };
    },
    async llega(txt) {
      let d; try { d = JSON.parse(txt); } catch { return; } const e = d?.[0] === 'EVENT' && d[2]; if (!e || e.kind !== 29271 || typeof e.content !== 'string' || e.content.length > 24000 || this.visto.has(e.id)) return; const s = this.T.get(e.tags?.find(t => t[0] === 'x')?.[1]); if (!s) return;
      this.visto.add(e.id); if (this.visto.size > 5000) this.visto.delete(this.visto.values().next().value);
      try { const b = Uint8Array.from(atob(e.content), c => c.charCodeAt(0)), x = await crypto.subtle.decrypt({ name: 'AES-GCM', iv: b.subarray(0, 12) }, s.llave, b.subarray(12)); this.oye?.(s.sec, JSON.parse(dec.decode(x))); } catch {}
    },
    cierra() { this.on = false; this.q = ''; this.T.clear(); for (const r of this.W) { clearTimeout(r.r); const w = r.w; r.w = null; try { w?.close(); } catch {} } },
    abiertos() { return this.W.filter(r => r.w?.readyState === 1).length; },
  };

  /* ---------- Lo que se ha oído de cada sala ---------- */
  const Salas = new Map(), sala = (sec, m) => Salas.get(sec) || Salas.set(sec, { sec, m, t: 0, firma: {}, yo: {}, eqs: null, ia: null, D: null, antes: {}, K: new Map(), vistos: new Map(), rinde: '' }).get(sec);
  const entero = (v, n) => Number.isInteger(v) && v >= 0 && v < n, buenos = L => Array.isArray(L) && L.length === 2 && L.every(e => entero(e, EQ.length));
  const mira = (y, n) => { const a = aspecto(y); if (Zap.premio(a.zap)) delete a.zap; return { ...a, nombre: n, aj: 1 }; }; // el nombre es siempre el de las llaves; los premios ajenos no se enseñan sin comprobar
  const estado = (S, d, fijo) => { if (!d) return; const D = Re.limpia(d); D.bases = D.bases.map(x => x ? decente(String(x)) : 0); if (!S.D || D.k >= S.D.k) S.D = D; if (fijo || !S.antes[D.k + 1]) S.antes[D.k + 1] = D; }; // antes[k]: cómo iba el juego antes del lanzamiento k
  async function dato(S, L, t, d, de) { // L: cuál de los dos lo manda, 'a' o 'b'
    const i = d?.k | 0, K = () => S.K.get(i) || S.K.set(i, {}).get(i);
    if (t === 'tv') {
      if (S.firma[L] !== de) { if (!/^[0-9a-f]{128}$/.test(d?.f || '') || !await Red.cuadra(S.m[L].k, Tor.salaTexto(S.sec), d.f)) return; S.firma[L] = de; }
      if (entero(d.soy, 2) && buenos(d.eqs)) { S.ia = L === 'a' ? d.soy : 1 - d.soy; S.eqs = [...d.eqs]; }
      if (d.yo) S.yo[L] = mira(d.yo, S.m[L].n); estado(S, d.D, true);
    }
    else if (t === 'hola' && d?.yo) S.yo[L] = mira(d.yo, S.m[L].n);
    else if (t === 'empieza' && L === 'a' && buenos(d?.eqs)) { S.eqs = [...d.eqs]; S.ia = d.casa ? 1 : 0; }
    else if (t === 'lanza' && i > 0) K().z = limpiaZ(d);
    else if (t === 'res' && i > 0 && d.D) { K().res = d; if (!K().cierre) estado(S, d.D); }
    else if (t === 'cierre' && i > 0 && d.D) { K().cierre = d; estado(S, d.D, true); }
    else if (t === 'pide' && i > 0) K().pide = !!d.si;
    else if (t === 'estado' && d?.D) estado(S, d.D);
    else if (t === 'rinde') S.rinde = L;
    else if (t === 'frase' && FRASES[d] && Tv.viendo === S.m.id) dice(`${S.m[L].n}: ${FRASES[d]}`);
  }
  Oreja.oye = (sec, m) => {
    const S = Salas.get(sec); if (!S || !m || typeof m.s !== 'string' || m.s.length > 16) return; const L = m.d ? 'a' : 'b', P = Array.isArray(m.m) ? m.m.slice(0, 16) : [];
    if (S.firma[L] && S.firma[L] !== m.s && !P.some(x => x?.t === 'tv')) return; // ya se sabe cuál es el teléfono de ese jugador
    S.t = performance.now(); let V_ = S.vistos.get(m.s); if (!V_) S.vistos.set(m.s, V_ = new Set());
    for (const x of P.sort((a, b) => (a?.n | 0) - (b?.n | 0))) { if (!x || !Number.isInteger(x.n) || V_.has(x.n)) continue; V_.add(x.n); dato(S, L, x.t, x.d, m.s).catch(e => console.warn('envivo', e)); }
  };

  /* ---------- Las letras y los colores ---------- */
  document.head.insertAdjacentHTML('beforeend', `<style>
#tv{position:absolute;inset:0;pointer-events:none;z-index:3;font-family:"Saira Condensed","Arial Narrow",sans-serif}
#tv .tvtop{position:absolute;left:0;right:0;top:calc(var(--tvt) + var(--st));display:flex;gap:6px;justify-content:center;align-items:center;white-space:nowrap}
#tv .vivo{background:#d2202c;color:#fff;font-weight:900;font-style:italic;padding:2px 10px 2px 8px;letter-spacing:.04em}#tv .vivo i{display:inline-block;width:8px;height:8px;border-radius:50%;background:#fff;margin-right:6px;animation:tvp 1.2s infinite}@keyframes tvp{50%{opacity:.2}}
#tv .ron{background:#090d17e6;padding:2px 10px;font-weight:800}
#tv .tvn{position:absolute;left:8px;right:8px;top:calc(var(--tvt) + var(--st) + 82px);display:flex;gap:6px;justify-content:center;font-weight:800;line-height:1.1}
#tv .tvn span{background:#090d17e6;padding:3px 10px;border-bottom:4px solid var(--eq);max-width:46%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
#tv .tvw{position:absolute;left:0;right:0;top:calc(var(--tvt) + var(--st) + 114px);text-align:center;font-weight:700;font-size:15px;color:#f6f3eacc;text-shadow:0 1px 3px #000}
#tv .tvb{position:absolute;left:8px;right:8px;bottom:calc(12px + var(--sb));display:flex;gap:6px;justify-content:center;transition:opacity .4s}#tv .tvb button{pointer-events:auto;min-height:42px;background:#090d17e6}#tv.quieta .tvb{opacity:0}#tv.quieta .tvb button{pointer-events:none}
#juego{--tvt:8px}#juego.tvo{--tvt:8px}#juego.tvo.tvv{--tvt:64px}
#juego.tvo #arr{top:calc(var(--tvt) + var(--st) + 30px);justify-content:center}#juego.tvo #arr .der,#juego.tvo #pod,#juego.tvo #lanza,#juego.tvo #lec,#juego.tvo #gir,#juego.tvo #mus,#juego.tvo #sdif{display:none}
#juego.tvo #canto{top:calc(var(--tvt) + var(--st) + 142px)}#juego.tvo #hud[hidden]~#tv .tvn{visibility:hidden}
#juego.tvo #pitch{left:50%;right:auto;bottom:calc(64px + var(--sb));transform:translateX(-50%);white-space:nowrap;max-width:none}#juego.tvo #nota{top:auto;bottom:calc(108px + var(--sb))}
.tvl{display:grid;gap:8px}.tvl button{display:grid;text-align:left;width:100%;padding:9px 12px;background:#ffffff12;border-left:5px solid #ffffff30;line-height:1.15}.tvl button.on{border-left-color:#ff4b55;background:#d2202c2e}.tvl b{font-size:20px;font-weight:900;font-style:italic}.tvl small{color:var(--sub);font-weight:700;font-size:15px}
</style>`);

  /* ---------- La transmisión ---------- */
  const web = () => typeof Red !== 'undefined' && !!Red.cuadra;
  const Tv = window.EnVivo = {
    on: false, viendo: '', auto: false, vertical: true, cam: 0, ed: 0, M: null, demo: null, hecho: 0, mitad: '', turno: '', fp: '', tk: 0, puede,

    async abre(demo) {
      if (!puede()) return Tor.ver(); Son.abrir(); olvidaSala(); paraBuscar(); if (Du.mesa || Du.S) Du.cierra(); DL.cierra(); if (modo !== 'menu') salirAlMenu(); clearInterval(Tor.tk); Zap.deja?.();
      this.on = true; this.auto = false; this.viendo = ''; this.demo = null; Salas.clear(); Du.on = false; this.capa(); $('#juego').classList.toggle('tvv', Mo.w < Mo.h); Giro.acomoda(); this.despierta();
      UI.vista = 'tv'; UI.tema(); UI.panel('<h2>Transmisión</h2><p class="info">Cargando…</p><div class="busca"><i></i></div>', 'abajo'); camMenu(false);
      if (demo) return this.ensayo();
      Oreja.abre(); if (web()) await Cuenta.hora(); await this.trae(true); if (!this.on) return; this.lista(); clearInterval(this.tk); let n = 0;
      this.tk = setInterval(async () => { if (!this.on || this.demo) return clearInterval(this.tk); if (++n % 3 === 0) await this.trae(); else await this.salas(); if (UI.vista === 'tv') this.lista(); else if (UI.vista === 'tvllaves') this.llaves(); }, 2000);
    },
    async trae(ya) { this.ed = Tor.edicion(Tor.ahora()); await Tor.trae(ya); await Tor.fichas(this.ed, ya); await this.salas(); },
    async salas() { // qué partidos hay y qué salas hay que oír
      const d = Tor.d; if (!d || d.ed !== this.ed || !d.L.some(Boolean)) { this.M = null; return; } this.M = Tor.llaves(d, Tor.F, Tor.ahora()); const L = [];
      for (const m of Object.values(this.M)) if (m.a && m.b && (!m.listo || m.id === this.viendo)) for (let i = m.i; i <= Math.min(Tor.INTENTOS, m.i + 1); i++) { const sec = `torneo/${this.ed}/${m.id}/${i}/${m.a.k.slice(0, 12)}-${m.b.k.slice(0, 12)}`; sala(sec, { id: m.id, r: m.r, i, a: m.a, b: m.b }); L.push(sec); }
      await Oreja.pon(L);
    },
    sala(id) { const L = [...Salas.values()].filter(S => S.m.id === id); return L.filter(S => S.t).sort((a, b) => b.m.i - a.m.i)[0] || L.sort((a, b) => a.m.i - b.m.i)[0]; },
    vivo: S => !!S?.t && performance.now() - S.t < 20000,
    gano(id) { // quién ganó ese partido, si ya se sabe
      const m = this.M?.[id], S = this.sala(id); if (m?.listo && m.gana) return m.gana.n; if (!S) return ''; if (S.D?.fin && S.ia !== null) return S.m[S.D.fin.g === S.ia ? 'a' : 'b'].n; return S.rinde ? S.m[S.rinde === 'a' ? 'b' : 'a'].n : '';
    },
    marcadorDe(S) { if (!S?.D || S.ia === null || !S.D.k) return ''; const c = L => S.D.c[L === 'a' ? S.ia : 1 - S.ia]; return `${c('a')}-${c('b')} · ${S.D.alta ? 'alta' : 'baja'} del ${S.D.ent}`; },
    mejor() { // el partido que se está jugando y está más bueno: el más avanzado y más cerrado
      return Object.values(this.M || {}).filter(m => m.a && m.b && !this.gano(m.id) && this.vivo(this.sala(m.id))).map(m => { const D = this.sala(m.id).D; return [m.id, D ? D.ent * 10 - Math.abs(D.c[0] - D.c[1]) + (D.k ? 100 : 0) : 0]; }).sort((a, b) => b[1] - a[1])[0]?.[0] || '';
    },

    /* ---------- La lista de partidos ---------- */
    lista() {
      if (!this.on) return; const t = Tor.ahora(), M = this.M ? Object.values(this.M) : null, juegan = M?.filter(m => m.a && m.b && !m.listo) || [], hechos = M?.filter(m => m.listo && m.a && m.b && m.gana).slice(-4) || [], C = this.M && Tor.campeon(this.M), ed = this.ed;
      const fila = m => { const S = this.sala(m.id), g = this.gano(m.id), v = !g && this.vivo(S); return `<button data-p="${m.id}" class="${v ? 'on' : ''}"><b>${esc(m.a.n)} contra ${esc(m.b.n)}</b><small>${Tor.RONDAS[m.r - 1]} · ${g ? `ganó ${esc(g)}` : v ? `en vivo${this.marcadorDe(S) ? ' · ' + this.marcadorDe(S) : ' · entrando'}` : 'todavía no han entrado'}</small></button>`; };
      const cuerpo = !M ? `<p class="info">${t < Tor.cierra(ed) ? `Las llaves salen el sábado a las 4 p. m. y se juega a las 5 (${Tor.falta(Tor.sabado(ed))}).` : 'Esperando las llaves…'}</p>` : `${C ? `<div class="aviso oro"><h3>Campeón: ${esc(C.n)}</h3></div>` : ''}<div class="tvl">${juegan.map(fila).join('') || '<p class="info">No hay partidos pendientes en este momento.</p>'}${hechos.map(fila).join('')}</div>`;
      const h = `<h2>Transmisión <span class="tcod">${Tor.codigo(ed)}</span></h2>${cuerpo}${M ? '<button class="gran" id="tvauto">Transmitir solo<small>va saltando de partido en partido</small></button><button class="seg" id="tvll">Ver las llaves</button>' : ''}<button class="seg" id="tvdemo">Ensayar con un partido de mentira<small>para probar el LIVE antes del sábado</small></button><button class="lin" id="vuelve">Salir de la transmisión</button>`;
      if (h === this.h && $('#tvdemo')) return; this.h = h; const y = $('#panel').scrollTop; UI.vista = 'tv'; $('#tv').hidden = true; $('#juego').classList.remove('tvo'); UI.panel(h, 'abajo'); $('#panel').scrollTop = y;
      $$('[data-p]').forEach(x => x.onclick = () => { Son.abrir(); Son.clic(); this.auto = false; this.ver(x.dataset.p); }); const on = (id, f) => { if ($('#' + id)) $('#' + id).onclick = () => { Son.abrir(); Son.clic(); f(); }; };
      on('tvauto', () => { this.auto = true; this.sigue(); }); on('tvll', () => this.llaves()); on('tvdemo', () => this.ensayo()); on('vuelve', () => this.sal());
    },
    llaves() {
      if (!this.on || !this.M) return this.lista(); if (modo !== 'menu') { sesion++; salirAlMenu(); } this.viendo = ''; $('#tv').hidden = true; $('#juego').classList.remove('tvo'); const q = Tor.svg(this.M), n = q.replace(/id="tp\w+"|url\(#tp\w+\)/g, ''); if (UI.vista === 'tvllaves' && n === this.visto) return; this.visto = n; UI.vista = 'tvllaves';
      UI.panel(`<header><h2>Torneo en vivo <span class="tcod">${Tor.codigo(this.ed)}</span></h2><p class="nota">${this.auto ? 'En un momento seguimos con los partidos' : `${Tor.d.n} apuntados`}</p></header><div class="llv">${q}</div><div class="llvb"><button class="seg" id="vuelve">Partidos</button></div>`, 'llaves'); $('#vuelve').onclick = () => { Son.clic(); this.auto = false; this.h = ''; this.lista(); };
      if (this.auto) this.sigue();
    },
    async sigue() { // transmisión sola: al mejor partido que haya; si no hay, las llaves mientras tanto
      clearTimeout(this.ts); if (!this.on || !this.auto) return; const id = this.mejor(); if (id) return this.ver(id);
      if (UI.vista !== 'tvllaves') this.llaves(); else this.ts = setTimeout(() => this.sigue(), 3000);
    },

    /* ---------- La pantalla encima del juego ---------- */
    capa() {
      if (!$('#tv')) {
        $('#juego').insertAdjacentHTML('beforeend', '<div id="tv" hidden><div class="tvtop"><span class="vivo"><i></i>EN VIVO</span><span class="ron"></span></div><div class="tvn"></div><div class="tvw">Juega gratis en analoghm.store/batazo</div><div class="tvb"><button class="chip" data-tv="lista">Partidos</button><button class="chip" data-tv="cam">Cámara</button><button class="chip" data-tv="giro">Girar</button></div></div>');
        $$('[data-tv]').forEach(x => x.onclick = () => { Son.clic(); this.toca(); const q = x.dataset.tv; if (q === 'lista') { this.auto = false; return this.vuelve(); } if (q === 'cam') { this.cam = (this.cam + 1) % 3; dice(['Cámara de televisión', 'Cámara alta', 'Cámara del bateador'][this.cam]); return this.camara(); } this.vertical = !this.vertical; Giro.acomoda(); if (!this.vertical) Giro.avisa(1.5); $('#juego').classList.toggle('tvv', Mo.w < Mo.h && this.vertical); setTimeout(() => this.camara(), 80); });
        $('#juego').addEventListener('pointerdown', e => { if (this.on && this.viendo && e.target.id === 'mundo') { e.stopPropagation(); this.toca(); } }, true); // tocar la pantalla enseña los botones; no adelanta las jugadas
      }
    },
    toca() { const e = $('#tv'); e.classList.remove('quieta'); clearTimeout(this.tq); this.tq = setTimeout(() => e.classList.add('quieta'), 5000); },
    async despierta() { try { this.wl = await navigator.wakeLock?.request('screen'); } catch {} }, // que no se apague la pantalla en medio del LIVE
    vuelve() { sesion++; clearTimeout(this.ts); this.viendo = ''; Du.on = false; AL = null; if (modo !== 'menu') salirAlMenu(); else quitar(amigos); this.h = ''; if (this.demo) { this.demo = null; Salas.clear(); return this.abre(); } this.lista(); },
    sal() { this.on = false; this.auto = false; clearInterval(this.tk); clearTimeout(this.ts); sesion++; Oreja.cierra(); this.viendo = ''; Du.on = false; Du.P = Du.D = null; AL = null; if (this.cam0 !== undefined) Ajustes.cam = this.cam0; try { this.wl?.release(); } catch {} $('#tv').hidden = true; $('#juego').classList.remove('tvo', 'tvv'); Giro.acomoda(); if (modo !== 'menu') salirAlMenu(); Tor.ver(); },

    /* ---------- Ver un partido ---------- */
    plantel(S) {
      const ia = S.ia ?? 0, L = i => i === ia ? 'a' : 'b'; let eqs = S.eqs; if (!eqs) { const e = [S.m.a.e | 0, S.m.b.e | 0]; if (e[1] === e[0]) e[1] = (e[0] + 1) % 6; eqs = ia ? [e[1], e[0]] : e; }
      return [0, 1].map(i => ({ yo: S.yo[L(i)] || mira({ num: 27, cara: i ? 5 : 2, bate: 0, medias: 1, cadena: 1, cv: 2 }, S.m[L(i)].n), eq: eqs[i] }));
    },
    async monta(S, ses) {
      const P = this.plantel(S); Du.P = P; Du.orden = P.map(alineacion); Du.soy = 0; Du.on = true; Du.real = false; Du.S = null; Du.mesa = null; Du.D = S.D || Re.nuevo(); this.fp = JSON.stringify(P.map(p => [p.eq, p.yo])); this.mitad = this.turno = '';
      const [v, c] = P.map(p => EQ[p.eq]); UI.vista = 'tvjuego'; UI.panel(''); $('#tv').hidden = true;
      await irEstadio(c.est, false, c.c, colorVs(c.c, v.c), .34, [`${Tor.RONDAS[S.m.r - 1]} · ${PARQUES[c.est].n}`, `${S.m.a.n} contra ${S.m.b.n}`], '#f1f0ea', v.c); if (ses !== sesion) return false; Son.ambiente('juego', c);
      $('#juego').classList.add('tvo'); $('#juego').classList.toggle('tvv', Mo.w < Mo.h); $('#tv').hidden = false; $('#tv .ron').textContent = `${this.demo ? 'Ensayo' : 'Torneo'} · ${Tor.RONDAS[S.m.r - 1]}`; $('#tv .tvn').innerHTML = P.map(p => `<span style="${colEq(EQ[p.eq])}">${esc(p.yo.nombre)}</span>`).join(''); this.toca(); return true;
    },
    marca(D) {
      const E = Du.P.map(p => EQ[p.eq]), b = D.alta ? 0 : 1, q = Du.orden[b][D.ord[b]]; UI.marcador([[E[0], D.c[0]], [E[1], D.c[1]]], D, D.bol, D.str);
      pizarraJuego({ E, R: D.c, lin: D.lin, hits: D.h, outs: D.outs, c: E[b].c, quien: `#${q.num} ${q.nombre}`, ve: null, txt: 'TORNEO DEL SÁBADO' }, D.bol, D.str);
    },
    camara() {
      if (!this.on || !this.viendo || modo !== 'juego' || Abs.luz) return; const al = Mo.w < Mo.h; if (this.cam === 2) { camBate(true); return; } Tele.nitido(); Cam.vista = 0; Cam.vx = 0; verReceptor(true);
      if (this.cam === 0) { Cam.corte(V(-5.6, 5.6, -74), V(al ? -.42 : .35, 1.05, 0), al ? 5.4 : 2.9); Est.foco(V(0, 0, -8), 16); }
      else { Cam.corte(V(1.4, 4.6, 11.5), V(-.4, al ? .2 : .5, -9), al ? 20 : 15); Est.foco(V(0, 0, -7), 14); }
    },
    escena(D) { // pone en el terreno al que batea, los corredores y la cuenta
      const b = D.alta ? 0 : 1, mitad = `${D.ent}/${b}`, q = Du.orden[b][D.ord[b]]; Du.D = D;
      if (mitad !== this.mitad) { this.mitad = mitad; this.turno = ''; const e = EQ[Du.P[b].eq], r = EQ[Du.P[1 - b].eq]; AL = { e, local: b === 1, mio: true, orden: Du.orden[b] }; modo = 'juego'; quitar(amigos); hacerRival(r, b === 0); hacerYo(q, e, b === 1); prepara(); UI.tema(e); }
      const turno = `${mitad}/${D.ord[b]}/${D.bases.join()}`;
      if (turno !== this.turno) { this.turno = turno; hacerYo(q, AL.e, AL.local); reponer(D.bases); $('#hud').className = ''; UI.pitch(`Batea #${q.num} ${q.nombre}`); this.camara(); if (!D.bol && !D.str && rnd() < .55) Son.parlante(+q.num || 0); }
      this.marca(D);
    },
    async escogiendo(id, ses) { // todavía no se sabe con cuáles equipos juegan: se espera sin montar el estadio
      for (let n = 0; ; n++) {
        const S = this.sala(id); if (ses !== sesion || !this.on) return null; if (!S) { this.vuelve(); return null; } if (S.eqs || S.D?.k) return S; // con jugadas pero sin equipos (un teléfono con el juego viejo): se ve con sus colores de siempre
        if (this.auto && n % 5 === 4) { const o = this.mejor(); if (o && o !== id && this.sala(o)?.D?.k) { this.ver(o); return null; } } // otro ya está jugando: allá
        if (this.gano(id) || n > 2 && this.auto && !this.vivo(S)) { this.auto ? this.llaves() : (this.viendo = '', this.lista()); return null; }
        if (!n || UI.vista !== 'tvespera') { UI.vista = 'tvespera'; UI.panel(`<h2>${esc(S.m.a.n)} contra ${esc(S.m.b.n)}</h2><p class="info" id="tvq"></p><div class="busca"><i></i></div><button class="lin" id="vuelve">Partidos</button>`, 'abajo tarjeta'); $('#vuelve').onclick = () => { Son.clic(); this.auto = false; this.vuelve(); }; }
        $('#tvq').textContent = `${Tor.RONDAS[S.m.r - 1]} · ${this.vivo(S) ? 'están escogiendo equipo' : 'todavía no han entrado'}`; await new Promise(r => setTimeout(r, 1000));
      }
    },
    async ver(id) {
      clearTimeout(this.ts); Du.on = false; AL = null; if (modo !== 'menu') salirAlMenu(); else quitar(amigos); const ses = ++sesion; this.viendo = id; this.h = ''; if (this.cam0 === undefined) this.cam0 = Ajustes.cam; if (!this.demo) await this.salas(); if (ses !== sesion) return;
      let S = this.demo || await this.escogiendo(id, ses); if (!S || !await this.monta(S, ses)) return; let hecho = S.D ? S.D.k : 0, salto = null, quieto = reloj, visto = null; // quieto y salto van con el reloj del juego this.escena(S.D || Re.nuevo());
      for (;;) {
        if (ses !== sesion || !this.on) return; S = this.demo || this.sala(id); if (!S) return this.vuelve();
        if (JSON.stringify(this.plantel(S).map(p => [p.eq, p.yo])) !== this.fp) { if (!await this.monta(S, ses)) return; this.escena(S.D || Re.nuevo()); }
        if (S !== visto) { if (visto) { hecho = S.D?.k || 0; this.turno = ''; } visto = S; }
        const listos = [...S.K].filter(([k, p]) => k > hecho && p.z && p.res).map(([k]) => k).sort((a, b) => a - b); let k = listos[0];
        if (k && listos.length > 2) k = listos[listos.length - 1]; // se quedó atrás: salta a lo último
        if (k) { const p = S.K.get(k), D0 = S.antes[k] || Du.D; UI.nota(''); this.escena(D0); await this.narra(ses, p, D0); if (ses !== sesion) return; hecho = k; quieto = reloj; salto = null; continue; }
        const D = S.D; // se perdió algún lanzamiento: se pone al día con el marcador
        if (D && D.k > hecho) { salto ??= reloj; if (reloj - salto > 7) { hecho = D.k; salto = null; this.escena(D); } } else salto = null;
        const g = this.gano(id); if (g && (!D || D.k <= hecho)) return this.final(ses, S, g);
        if (D && D.k <= hecho) this.escena(D);
        const s = (reloj - quieto) * 1000; if (this.auto && s > 45000 && !this.vivo(S)) { const o = this.mejor(); if (o && o !== id) return this.ver(o); } // se fueron los dos: a otro partido
        if (s > 2500) { const b = Du.D.alta ? 0 : 1; UI.nota(!this.vivo(S) && !this.demo ? 'Esperando a los jugadores…' : `${esc(S.m[(1 - b) === (S.ia ?? 0) ? 'a' : 'b'].n)} está lanzando…`); Monte.espera(); this.paseo(s - 2500); }
        if (this.demo && s > 2500) this.inventa(); await espera(300);
      }
    },
    paseo(ms) { // mientras no pasa nada, la cámara va cambiando como en la televisión
      if (this.cam === 2 || Abs.luz) return; const n = (ms / 4500 | 0) % 4, al = Mo.w < Mo.h; if (n === this.np) return; this.np = n; const s = lado();
      if (n === 0) return this.camara(); Cam.vista = 0; Cam.vx = 0; Tele.nitido(); verReceptor(true);
      if (n === 1) { Cam.corte(V(2.9 * s, 1.5, -2.2), V(-.98 * s, 1.15, .62), al ? 30 : 22); Est.foco(V(-.98 * s, 0, .62), 3); }
      else if (n === 2) { Cam.corte(V(1.9, 1.7, -13.6), V(0, 1.35, -18.4), al ? 32 : 24); Est.foco(V(0, 0, -18.4), 3); }
      else { Cam.corte(V(30, 24, 34), V(0, 0, -30), al ? 62 : 40); Est.foco(V(0, 0, -30), 80); }
    },

    /* ---------- Un lanzamiento, contado como se ve desde la grada ---------- */
    async narra(ses, p, D0) {
      const z = p.z, b = D0.alta ? 0 : 1, q = Du.orden[b][D0.ord[b]]; let R = desenvuelve(p.res, z), D = R.D; Du.D = D0; this.np = -1; $('#canto').className = '';
      const vuela = lanzamiento(DNV, false, { dado: z, at: DAT, k: [D0.bol, D0.str], remoto: () => R }); this.camara(); await vuela; if (ses !== sesion) return; UI.pitch(`${z.tipo} a ${z.mph} mph`);
      if (R.res === 'cantado' || R.res === 'bola') { // el que pide revisión
        const d = Abs.mide(z.x, z.y), st = R.res === 'cantado', l = st ? b : 1 - b, fin = st ? D0.str > 1 : D0.bol > 2;
        if (Math.abs(d) <= Abs.CERCA && D0.rv[l]) {
          for (let i = 0; i < 20 && p.pide === undefined; i++) { await espera(250); if (ses !== sesion) return; }
          if (p.pide) {
            const ok = d >= 0 !== st, B = clon(D0), E = Du.P.map(x => EQ[x.eq]); if (!ok) B.rv[l]--; R.res = d >= 0 ? 'cantado' : 'bola'; R.D = Re.pasa(clon(B), R, q.nombre); D = R.D;
            Abs.anuncia(st, fin, D0.bol, D0.str, { pone: (bb, s) => this.marca({ ...D0, bol: bb, str: s }) }); await espera(700); if (ses !== sesion) return;
            await Abs.revisa(ses, { x: z.x, y: z.y, d, st, ok, fin, bol: D0.bol, str: D0.str, quien: st ? 'bat' : 'pit', eq: E[l], E, antes: D0.rv, L: B.rv, i: l, gana: ok, local: ok === (l === 1), nombre: Du.P[l].yo.nombre }); if (ses !== sesion) return; $('#tv').hidden = false; this.turno = ''; this.escena(D0); R.dicho = true;
            const S = this.demo || this.sala(this.viendo); if (S && (!S.D || S.D.k <= D.k)) S.D = D; if (S) S.antes[D.k + 1] = D;
          }
        }
      }
      if (R.res === 'contacto') return this.batazo(ses, p, R, D0);
      const bola = R.res === 'bola', turno = D.ord[b] !== D0.ord[b], K = !bola && turno;
      if (bola && turno) { UI.canto('Base por bolas', q.nombre); Cab.boleto(D.c[0] + D.c[1] > D0.c[0] + D0.c[1]); } else if (bola) { if (!R.dicho) { UI.canto('Bola', ''); Cab.lance('bola', D.bol, D.str); } }
      else if (K || !R.dicho) { UI.canto(K ? '¡Ponchado!' : 'Strike', R.res === 'abanico' ? 'Abanicó' : 'Sin tirarle'); if (K) Cab.ponche(R.res === 'cantado' ? 'mirando' : 'ponche'); else Cab.lance(R.res, D.bol, D.str); }
      if (K) { yo.anim('parado', { ciclo: true, mezcla: .5 }); Son.uy(); Monte.poncha(); } this.marca(turno ? { ...D0, str: K ? 2 : D0.str, outs: Math.min(3, D0.outs + (K ? 1 : 0)) } : D); Du.D = D; await espera(turno ? 1900 : 900); if (ses === sesion && turno) this.turno = '';
    },
    async batazo(ses, p, R, D0) {
      const c = R.c, j = R.j, tr = j.tr, b = D0.alta ? 0 : 1, q = Du.orden[b][D0.ord[b]], pies = Math.round(tr.dist * 3.28), antes = D0.alta ? D0.c : [D0.c[1], D0.c[0]], viva = !!j.vi && j.tipo !== 'foul', rb = j.tipo === 'hr' && j.rb; let D = R.D;
      $('#lanza').hidden = true; UI.pitch(`${Math.round(c.vel * 2.237)} mph · ${Math.round(c.la)}°`); if (c.q > .6) Son.grito(.4); if (j.tipo === 'foul') { UI.canto('Foul', ''); Cab.lance('foul', D0.bol, D.str, D0.str); }
      if (viva || rb) { // la jugada se decide en los teléfonos de ellos: se espera cómo quedó
        for (let i = 0; i < 80 && !p.cierre; i++) { await espera(250); if (ses !== sesion) return; }
        if (p.cierre) { D = Re.limpia(p.cierre.D); D.bases = D.bases.map(x => x ? decente(String(x)) : 0); const f = p.cierre.j; if (f && !rb) { if (RJ.includes(f.tipo)) j.tipo = f.tipo; j.n = ent_(f.n, 0, 4); j.carreras = ent_(f.carreras, 0, 4); j.outs = ent_(f.outs, 0, 2); j.doble = !!f.doble; j.sac = !!f.sac; if (Array.isArray(f.movs)) j.movs = f.movs.slice(0, 4).map(m => [ent_(m?.[0], 0, 3), ent_(m?.[1], 1, 4)]); } }
      }
      const cruza = () => { Cab.jonron(j.carreras, Cab.cambio(...antes, j.carreras)); UI.canto(j.carreras === 4 ? '¡Grand slam!' : '¡Se fue!', `${q.nombre} · ${pies} pies`, 'oro'); Son.grito(1); Fx.fuegos(AL.local ? 7 : 3, [[AL.e.c, '#fff'], ['#ffd23f', '#fff6e0']]); };
      AL.mio = false;
      if (rb) { const robo = p.cierre?.j?.tipo === 'elevado'; await Pared.juega({ tr, rb, f: campo[rb.f], ses, mio: false, ok: robo, alFuera: cruza, kg: 1.1 }); if (ses !== sesion) return; if (robo) Pared.saca(j, D0.bases, D0.outs); }
      else {
        if (j.tipo === 'hr') { j.per = Tele.elige(q.perreo); j.q = q; Perreo.prepara(j, q); Cab.larga(tr.cruce * DT, ses); luego(tr.cruce * DT * 1000 + 60, ses, cruza); }
        if (j.tipo === 'elevado' && tr.dist > 88 && !j.linea) Cab.larga(j.t, ses);
        if (j.tipo === 'hit') luego(Math.min(1500, (j.t || 1.5) * 800), ses, () => { Son.grito(.7); Est.animo = 1.3; Cab.hit(j, Cab.cambio(...antes, j.carreras)); UI.canto(j.regla ? '¡Doble por regla!' : ['', '¡Palo de hit!', '¡Doblete!', '¡Triple!'][j.n] || '¡Hit!', j.carreras ? j.carreras > 1 ? `Entran ${j.carreras}` : 'Entra una' : q.nombre); });
        j.alOut = () => { if (j.tipo === 'elevado') UI.canto(j.linea ? '¡Out de línea!' : '¡Out!', j.sac ? 'Elevado de sacrificio: entra una' : 'La atraparon'); else UI.canto(j.doble ? '¡Doble matanza!' : '¡Out en primera!', ''); Cab.out(j, tr); Son.grito(.5); };
        await animarJugada(j, DVEL);
      }
      if (ses !== sesion) return; AL.mio = true; Du.D = D; if (D.ent === D0.ent && D.alta === D0.alta || D.fin) this.marca({ ...D, ord: D0.ord });
      if (j.tipo === 'hr' && !rb) { UI.pitch(''); await Tele.perreo(j, ses, j.per); if (ses !== sesion) return; await celebrarHR(j); if (ses !== sesion) return; }
      this.turno = ''; if (j.tipo === 'hr' && D.ent === D0.ent && D.alta === D0.alta) this.mitad = '';
    },
    async final(ses, S, nombre) {
      const D = S.D, E = Du.P.map(p => EQ[p.eq]), e = E[Du.P.findIndex(p => p.yo.nombre === nombre)] || E[0]; if (D) this.marca({ ...D, outs: Math.min(3, D.outs) }); UI.nota(''); UI.pitch(''); const marc = D ? `${Math.max(...D.c)}-${Math.min(...D.c)}` : '';
      UI.canto(`¡Gana ${nombre}!`, marc, 'oro'); Son.grito(1); Est.animo = 4; Fx.fuegos(6, [[e.c, '#fff'], ['#ffd23f', '#fff6e0']]); this.camara(); await espera(3500); if (ses !== sesion) return;
      UI.panel(`<h2>Gana ${esc(nombre)}</h2><p class="info">${Tor.RONDAS[S.m.r - 1]} · ${esc(S.m.a.n)} contra ${esc(S.m.b.n)}</p>${D ? UI.tabla(E, D.c, D.lin, D.h, ENTR) : ''}<button class="seg" id="ok">${this.demo ? 'Volver' : 'Seguir'}</button>`, 'abajo tarjeta'); $('#tv').hidden = true; const sigue = () => { if (ses !== sesion) return; sesion++; this.viendo = ''; Du.on = false; AL = null; salirAlMenu(); this.h = ''; if (this.demo) return this.vuelve(); this.auto ? this.llaves() : this.lista(); }; $('#ok').onclick = () => { Son.clic(); sigue(); }; if (this.auto) this.ts = setTimeout(sigue, 9000);
    },

    /* ---------- Ensayo: un partido de mentira para probar el LIVE ---------- */
    ensayo() {
      Oreja.cierra(); clearInterval(this.tk); Salas.clear(); this.on = true; const k = c => c.repeat(64), m = { id: '1-0', r: 2, i: 1, a: { k: k('a'), n: 'El Flaco', e: 0 }, b: { k: k('b'), n: 'La Pared', e: 1 } };
      const S = sala('ensayo', m); S.t = performance.now(); S.ia = 1; S.eqs = [1, 0]; S.yo = { a: mira({ num: 9, cara: 3, bate: 1, medias: 1, cadena: 1, cv: 2 }, m.a.n), b: mira({ num: 34, cara: 6, barba: 2, bate: 0, medias: 0, cadena: 1, cv: 2 }, m.b.n) }; S.D = Re.nuevo(); S.antes[1] = S.D; this.demo = S; this.M = { '1-0': { ...m, listo: false } }; this.ver('1-0');
    },
    inventa() { // el siguiente lanzamiento del ensayo
      const S = this.demo, D = S.D, k = D.k + 1; if (D.fin || S.K.has(k)) return; S.t = performance.now(); const t = ['Recta', 'Slider', 'Curva', 'Cambio', 'Sinker'][rnd(5) | 0], z = sueltaDe(t, rnd(-.32, .32), rnd(.5, 1.2), rnd(-.05, .05)); z.k = k;
      let w = null; if (rnd() < (enZona(z) ? .7 : .25)) { const a = V(z.x + rnd(-.06, .06), z.y - .03 + rnd(-.05, .05), 0), err = rnd(-.04, .04), c = F.contacto(a.x - z.x, a.y - z.y, err, DAT, DNV, false, borde(z.x, z.y)); w = { a, c, err }; }
      const r = resuelve(D, z, w, 1); if (r.j?.vi) { delete r.j.vi; } if (r.j?.rb) delete r.j.rb; S.K.set(k, { z: limpiaZ(z), res: envuelve(r), pide: false }); S.D = r.D; S.antes[k + 1] = r.D;
    },
  };

  /* ---------- Cómo se entra ---------- */
  const pinta0 = Tor.pinta; Tor.pinta = function (ed) { pinta0.call(this, ed); if (UI.vista === 'torneo' && puede() && web() && !$('#tvb') && $('#como')) { $('#como').insertAdjacentHTML('beforebegin', '<button class="seg" id="tvb">Transmitir en vivo<small>solo tú ves este botón</small></button>'); $('#tvb').onclick = () => { Son.clic(); Tv.abre(); }; } };
  const canto0 = UI.canto; UI.canto = function (a, b, c) { return canto0.call(this, a, Tv.on && b === 'Te quitaron el jonrón' ? 'Le quitaron el jonrón' : b, c); }; // mirando, no le pasa a nadie «a ti»
  const giro0 = Giro.quiere; Giro.quiere = function () { return Tv.on && Tv.vertical ? false : giro0.call(this); }; // en vivo la pantalla va parada, como los LIVE de TikTok
  const enlace0 = Du.enlace; Du.enlace = () => { if (!/^#envivo$/i.test(location.hash)) return enlace0(); try { history.replaceState(null, '', location.pathname); } catch {} Cr.comprueba().catch(() => {}).then(() => puede() ? Tv.abre() : Tor.ver()); return true; };
  addEventListener('hashchange', () => { if (/^#envivo$/i.test(location.hash) && typeof Juego !== 'undefined' && Juego.listo) location.reload(); });
  addEventListener('resize', () => { if (Tv.on && Tv.viendo) setTimeout(() => { $('#juego').classList.toggle('tvv', Mo.w < Mo.h); Tv.camara(); }, 80); });
  document.addEventListener('visibilitychange', () => { if (!document.hidden && Tv.on) Tv.despierta(); });
}
