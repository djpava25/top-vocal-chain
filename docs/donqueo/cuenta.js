// Que nadie pierda su carrera. El navegador de adentro de TikTok y de otras aplicaciones borra todo cuando lo cierras: aquí van la copia de respaldo, el usuario y la clave para abrirla donde sea, y la salida al navegador de verdad.

/* ---------- ¿El juego está abierto dentro de otra aplicación? ---------- */
const Tel = { ios: /iPhone|iPad|iPod/.test(navigator.userAgent) || /Macintosh/.test(navigator.userAgent) && navigator.maxTouchPoints > 1, and: /Android/i.test(navigator.userAgent) }, EsApp = () => !!navigator.standalone || matchMedia('(display-mode: standalone),(display-mode: minimal-ui)').matches; // EsApp: ya está instalado y abrió como app
const Dentro = (() => {
  if (!window.SITIO) return null; const u = navigator.userAgent, { ios, and } = Tel;
  let n = [['TikTok', /TikTok|musical_ly|Bytedance|ByteLocale|trill_/i], ['Instagram', /Instagram/i], ['Messenger', /MessengerForiOS|Orca-Android|FB_IAB\/MESSENGER/i], ['Facebook', /FBA[NV]|FB_IAB|FBIOS/], ['Snapchat', /Snapchat/i], ['X', /Twitter/i]].find(x => x[1].test(u))?.[0];
  if (!n && (and && /; wv\)/.test(u) || ios && !/Safari\/|CriOS|FxiOS|EdgiOS/.test(u) && !navigator.standalone)) n = 'esta aplicación';
  return n ? { n, ios, and, nav: ios ? 'Safari' : and ? 'Chrome' : 'tu navegador' } : null;
})();

/* ---------- Las carreras empacadas en texto, para un enlace o una galleta ---------- */
const Paquete = {};
{
  // lo que llega de la nube o de un enlace se revisa antes de usarlo
  const limpia = (o, n = 0) => { if (o === null || typeof o === 'boolean') return o; if (typeof o === 'number') return Number.isFinite(o) ? o : 0; if (typeof o === 'string') return o.replace(/[<>"`]/g, '').slice(0, 300); if (n > 9 || typeof o !== 'object') return null; if (Array.isArray(o)) return o.slice(0, 400).map(x => limpia(x, n + 1)); const r = {}; for (const k of Object.keys(o).slice(0, 200)) if (/^[\wñ-]{1,30}$/.test(k) && !/^(__proto__|constructor|prototype)$/.test(k)) r[k] = limpia(o[k], n + 1); return r; };
  const obj = o => !!o && typeof o === 'object' && !Array.isArray(o), num = (v, a, b, d = a) => Number.isFinite(v) ? Math.min(b, Math.max(a, v)) : d, lista = (o, k) => { if (!Array.isArray(o[k])) o[k] = []; }, id = s => String(s || '').replace(/\W/g, '').slice(0, 12), color = c => /^#[0-9a-f]{3,8}$/i.test(c);
  const valeT = T => obj(T) && !!LIGAS[T.liga] && obj(T.tab) && !!T.tab[T.yo] && Array.isArray(T.cal) && Object.keys(T.tab).every(e => !!EQ[e] && obj(T.tab[e]));
  const jugador = k => { // una carrera que se pueda jugar, o nada
    if (!obj(k) || k.v !== 1 || typeof k.ape !== 'string' || !k.ape || !obj(k.at) || !obj(k.asp) || !PUESTOS[k.pos] || !Pa_barrio[k.barrio] || !['barrio', 'tbs', 'lnb', 'uni', 'des', 'may'].includes(k.etapa)) return null; if (!ATR.every(([q]) => Number.isFinite(k.at[q]))) return null; if (k.etapa !== 'barrio' && !LIGAS[k.etapa].eq.includes(k.eq)) return null;
    k.id = id(k.id) || Paquete.nuevoId(); k.ape = k.ape.slice(0, 12); k.nom = String(k.nom || '').slice(0, 14); for (const [q] of ATR) k.at[q] = Math.round(num(k.at[q], 1, 99)); k.num = Math.floor(num(k.num, 0, 99)); k.h = num(k.h, 1.6, 2.4, PUESTOS[k.pos].h); for (const q of ['pts', 'din', 'juegos', 'temp', 'entr', 'ts']) k[q] = Math.max(0, Math.floor(num(k[q], 0, 9e15))); k.edad = Math.floor(num(k.edad, 15, 60, 18)); k.conf = num(k.conf, 0, 100, 50); k.ojo = num(k.ojo, 0, 100);
    for (const q of ['notas', 'tnotas', 'hist', 'logros']) lista(k, q); k.notas = k.notas.filter(Number.isFinite); k.tnotas = k.tnotas.filter(Number.isFinite); k.logros = k.logros.filter(l => Array.isArray(l) && l.length > 1); k.hist = k.hist.filter(h => obj(h) && ['p', 'r', 'a', 'j', 'nota'].every(q => Number.isFinite(h[q]))); for (const q of ['est', 'tot']) if (!obj(k[q])) k[q] = {}; if (!['banca', 'titular', 'estrella'].includes(k.rol)) k.rol = 'titular';
    k.asp.cara = Math.floor(num(k.asp.cara, 0, 15)); k.asp.piel = Math.floor(num(k.asp.piel, 0, 5)); if (k.asp.modelo !== undefined) k.asp.modelo = Math.floor(num(k.asp.modelo, 0, 4)); for (const q of ['zapato', 'zapato2', 'suela', 'tela']) if (!color(k.asp[q])) k.asp[q] = '#f4f4f4'; if (k.riv && !Pa_barrio[k.riv]) k.riv = null;
    if (k.etapa === 'barrio') k.T = null; else if (!valeT(k.T) || k.T.yo !== k.eq) k.T = Tor.nuevo(k.etapa, k.eq); if (k.contrato && !Number.isFinite(k.contrato.sal)) k.contrato = null; if (k.contrato) k.contrato.anos = Math.floor(num(k.contrato.anos, 0, 6, 1)); if (k.draft && !(obj(k.draft) && Number.isFinite(k.draft.pick) && (!k.draft.eq || EQ[k.draft.eq]))) delete k.draft; if (k.pend && (!obj(k.pend) || !['ofertas', 'temporada', 'libre', 'draft'].includes(k.pend.t) || k.pend.O && !(Array.isArray(k.pend.O) && k.pend.O.every(o => obj(o) && EQ[o.eq] && LIGAS[o.et] && Number.isFinite(o.sal))))) k.pend = null; return k;
  };
  Paquete.nuevoId = () => Math.random().toString(36).slice(2, 10);
  Paquete.torneo = o => { const T = limpia(o); return valeT(T) ? T : null; };
  Paquete.carreras = o => { o = limpia(o); const L = (Array.isArray(o?.L) ? o.L : []).slice(0, 12).map(jugador).filter(Boolean); return { act: Math.floor(num(o?.act, 0, Math.max(0, L.length - 1))), L, bor: (Array.isArray(o?.bor) ? o.bor : []).map(id).filter(Boolean).slice(-60) }; };
  Paquete.zip = async o => { const z = new TextEncoder().encode(JSON.stringify(o)); return window.CompressionStream ? new Uint8Array(await new Response(new Blob([z]).stream().pipeThrough(new CompressionStream('gzip'))).arrayBuffer()) : z; };
  Paquete.unzip = async b => JSON.parse(new TextDecoder().decode(await abre(b)));
  const texto = z => btoa(Array.from(z, b => String.fromCharCode(b)).join('')).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
  Paquete.cifra = async (S, tope) => { let c = texto(await Paquete.zip({ act: S.act, L: S.L, bor: S.bor })); if (c.length >= tope && S.L.length > 1) c = texto(await Paquete.zip({ act: 0, L: [S.L[S.act]] })); return c.length < tope ? c : ''; }; // si no caben todas, va la que estás jugando
  Paquete.descifra = async c => { const n = Paquete.carreras(await Paquete.unzip(Uint8Array.from(atob(c.replace(/-/g, '+').replace(/_/g, '/')), x => x.charCodeAt(0)).buffer)); if (!n.L.length) throw Error('eso no es una carrera'); return n; };
}

/* ---------- La segunda copia, por si el navegador pierde la primera ---------- */
const Copia = {
  K: ['carreras', 'torneo', 'ajustes', 'cuenta', 'online'], db: null, cd: 0, otra: null,
  abre() { return this.db ||= new Promise(r => { const t = setTimeout(() => r(null), 1500), fin = v => { clearTimeout(t); r(v); }; try { const q = indexedDB.open('donqueo', 1); q.onupgradeneeded = () => q.result.createObjectStore('k'); q.onsuccess = () => fin(q.result); q.onerror = q.onblocked = () => fin(null); } catch { fin(null); } }); },
  async pon(k, s) { if (!window.SITIO || !this.K.includes(k)) return; try { (await this.abre())?.transaction('k', 'readwrite').objectStore('k')[s ? 'put' : 'delete'](...(s ? [s, k] : [k])); } catch {} if (Dentro && k === 'carreras') this.carrera(s); },
  async lee(k) { const d = await this.abre(); return d ? new Promise(r => { setTimeout(() => r(null), 1500); try { const q = d.transaction('k').objectStore('k').get(k); q.onsuccess = () => r(q.result || null); q.onerror = () => r(null); } catch { r(null); } }) : null; },
  pega(k, v, d) { try { document.cookie = `${k}=${v || ''};path=${location.pathname.replace(/[^/]*$/, '')};max-age=${v ? d : 0};samesite=lax;secure`; } catch {} }, galleta(k, v) { if (Dentro) this.pega(k, v, 31536000); }, lata: k => document.cookie.match(new RegExp(`(?:^|; )${k}=([^;]+)`))?.[1] || '',
  async carrera(s) { if (!s) return this.galleta('dqc'); if (this.cd) { this.otra = s; return; } this.cd = 1; try { const S = JSON.parse(s), c = S.L.length ? await Paquete.cifra(S, 3700) : ''; if (c || !S.L.length) this.galleta('dqc', c); } catch {} setTimeout(() => { this.cd = 0; if (this.otra) { const o = this.otra; this.otra = null; this.carrera(o); } }, 4000); },
  async maleta() { if (!Tel.ios || Dentro) return; if (Cuenta.N) this.pega('dqk', `${encodeURIComponent(Cuenta.u)}.${Cuenta.k}`, 86400); if (Car.S.L.length) try { const c = await Paquete.cifra(Car.S, 3700); if (c) this.pega('dqc', c, 86400); } catch {} }, // en el iPhone, a la app recién instalada solo le llegan las galletas de Safari
  async restaura() { // al abrir: lo que le falte al navegador se saca de la otra copia
    if (!window.SITIO) return; const nueva = Tel.ios && !Dentro && EsApp(), vacia = () => { if (Tel.ios && !Dentro) for (const k of ['dqk', 'dqc']) if (this.lata(k)) this.pega(k); }; if (!nueva || lee('carreras')) vacia(); if (lee('carreras')) return;
    for (const k of this.K) { const b = await this.lee(k); if (b && !lee(k)) { try { pon(k, JSON.parse(b)); } catch {} } if (!this.db) break; }
    if (Dentro || nueva) { const c = this.lata('dqk').match(/^([^.]{1,90})\.([0-9a-f]{128})$/); if (c && !lee('cuenta')) try { pon('cuenta', { u: decodeURIComponent(c[1]), k: c[2] }); } catch {} const z = this.lata('dqc'); if (z && !lee('carreras')) try { pon('carreras', await Paquete.descifra(z)); } catch {} vacia(); }
  },
};

/* ---------- La cuenta: un usuario y una clave. Se guarda cifrada y nadie más la puede leer ---------- */
const Cuenta = {
  u: '', k: '', N: null, est: '', cuando: 0, visto: false, sucio: false, ocup: null, t: 0, llega: null, busca: false, quien: '', fue: 0, preg: '',
  va: () => !!window.SITIO && typeof Red !== 'undefined' && !!Red.nube && !!window.crypto?.subtle,
  norma: s => String(s).normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase().replace(/\s+/g, ' ').trim(),
  async hora() { if (this.df === undefined) { this.df = 0; try { const r = await fetch(location.pathname, { method: 'HEAD', cache: 'no-store' }), d = Date.parse(r.headers.get('date')); if (d && Math.abs(d - Date.now()) > 9e4) this.df = Math.round((d - Date.now()) / 1000); } catch {} } return this.df; }, // hay teléfonos con la fecha mal puesta
  async pone(u, k, N) { if (this.N && this.N !== N) this.N.cierra(); this.u = u; this.k = k; this.N = N || Red.nube(k, await this.hora()); pon('cuenta', { u, k }); Copia.galleta('dqk', `${encodeURIComponent(u)}.${k}`); },
  quita() { clearTimeout(this.t); this.t = 0; this.N?.cierra(); this.N = null; this.u = this.k = this.est = ''; this.visto = this.sucio = false; this.llega = null; pon('cuenta', null); Copia.galleta('dqk'); },
  datos: () => ({ v: 1, c: { act: Car.S.act, L: Car.S.L, bor: Car.S.bor }, t: Tor.T || null }),
  async trae(N) { const r = await N.lee(); if (!r) return null; const o = await Paquete.unzip(r.d.buffer); return { c: Paquete.carreras(o?.c), t: Paquete.torneo(o?.t) }; },
  hay: d => !!d && (d.c.L.length > 0 || !!d.t),
  // Une lo de la nube con lo de aquí. Del mismo jugador se queda el que tenga más juegos; si están iguales, el último que se guardó. Ninguno se pierde
  junta(n, entra) {
    const S = Car.S, act = Car.K()?.id, bor = [...new Set([...(S.bor || []), ...n.bor])].slice(-60), M = new Map(); let cambio = false, falta = S.L.some(k => !n.L.some(x => x.id === k.id)); for (const k of S.L) if (bor.includes(k.id)) cambio = true; else M.set(k.id, k);
    for (const k of n.L) { if (bor.includes(k.id)) { falta = true; continue; } const o = M.get(k.id), d = o ? (k.juegos | 0) - (o.juegos | 0) || (k.ts || 0) - (o.ts || 0) : 1; if (d > 0) { M.set(k.id, k); cambio = true; } else if (d < 0) falta = true; }
    S.L = [...M.values()]; S.bor = bor; const quiere = entra && n.L.length ? n.L[n.act]?.id : act; let a = S.L.findIndex(k => k.id === quiere); if (a < 0) a = S.L.reduce((m, k, i) => (k.ts || 0) > (S.L[m]?.ts || 0) ? i : m, 0); S.act = Math.max(0, a); if (cambio || entra) pon('carreras', S); return { cambio, falta };
  },
  aplica(pinta = true) { const d = this.llega; if (!d) return false; this.llega = null; const r = this.junta(d.c); if (d.t && (!Tor.T || (d.t.ts || 0) > (Tor.T.ts || 0))) { Tor.T = d.t; pon('torneo', Tor.T); } else if (Tor.T && (Tor.T.ts || 0) > (d.t?.ts || 0)) r.falta = true; if (r.falta) this.toca(); if (r.cambio && pinta) { if (UI.vista === 'portada') Menu.portada(); else if (UI.vista === 'hub') Car.hub('juego'); } return r.cambio; },
  toca(min = 0) { if (!this.N) return; this.sucio = true; if (!this.t && !this.ocup) this.t = setTimeout(() => this.sube(), Math.max(2500, min, 45000 - (Date.now() - this.cuando))); },
  sube() { // manda lo último que hay
    clearTimeout(this.t); this.t = 0; if (!this.N) return Promise.resolve(0);
    return this.ocup ||= (async () => { await 0; const N = this.N; let n = 0; try { if (!this.visto) await this.mira(); if (this.visto && !this.llega && this.N === N) { this.sucio = false; this.est = 'va'; this.pinta(); n = await N.guarda(await Paquete.zip(this.datos()), { basta: 4, al: k => { if (k === 2) { this.est = 'bien'; this.cuando = Date.now(); this.pinta(); } } }); } } catch (e) { console.warn('nube', e); } this.ocup = null; if (this.N !== N || this.llega) return 0; if (n > 1) { this.est = 'bien'; this.cuando = Date.now(); if (this.sucio) this.toca(); } else { this.est = 'falla'; this.toca(25000); } this.pinta(); return n; })();
  },
  async mira() { // al abrir: a lo mejor jugaste en otro aparato y en la nube hay algo más nuevo
    const N = this.N; let d; try { d = await this.trae(N); } catch { return false; } if (this.N !== N) return false; this.visto = true; this.est = 'bien'; this.cuando ||= Date.now(); if (!this.hay(d)) { if (Car.S.L.length || Tor.T) this.toca(); } else { this.llega = d; if (UI.modo === 'menu' && ['portada', 'hub'].includes(UI.vista) && !Pa.on) this.aplica(); } this.pinta(); return true;
  },
  async inicia() { const c = lee('cuenta'); if (!this.va() || !c?.k || !/^[0-9a-f]{128}$/.test(c.k)) return; this.busca = !Car.K(); if (this.busca && UI.vista === 'portada') Menu.portada(); await this.pone(c.u, c.k); const ok = await this.mira(); if (this.busca) { this.busca = false; if (UI.vista === 'portada') Menu.portada(); } if (!ok) { this.est = 'falla'; this.pinta(); this.toca(12000); } },
  texto() { return this.est === 'falla' ? 'Sin conexión con la nube. Aquí sigue guardada' : this.est === 'va' ? 'Guardando en la nube' : `Guardada en la nube · ${esc(this.u)}`; }, pinta() { const e = $('#cta'); if (e) { e.className = 'cta ' + this.est; e.innerHTML = this.texto(); } },
  falta: c => c.length < 6 ? 'La clave lleva 6 letras o números, por lo menos.' : '',
  facil: (u, c) => c === u || /^(.)\1+$/.test(c) || '01234567890123456789'.includes(c) || '98765432109876543210'.includes(c) || 'abcdefghijklmnopqrstuvwxyz'.includes(c) || ['qwerty', 'donqueo', 'basket', 'baloncesto', '123123', '112233'].includes(c) ? 'Esa clave la adivina cualquiera. Escoge otra.' : '',
  app: () => Dentro?.n === 'esta aplicación' ? 'Esta aplicación' : Dentro?.n || '',
  // El formulario. hace(u, c, di) devuelve algo cuando terminó, y nada si hay que corregir
  forma(o) { return new Promise(fin => {
    this.hoja(`<div class="cab"><h2>${o.t}</h2></div><p>${o.p}</p><form id="fcu" class="form" novalidate><label>Usuario<input id="us" name="username" autocomplete="username" autocapitalize="off" autocorrect="off" spellcheck="false" maxlength="20" enterkeyhint="next" value="${esc(o.u || '')}"></label><label>Clave<span><input id="cl" name="password" type="password" autocomplete="${o.nueva ? 'new-password' : 'current-password'}" maxlength="40" enterkeyhint="go"><button type="button" id="verc" aria-pressed="false">Ver</button></span></label><p class="mal" id="mal" role="alert" hidden></p><button class="gran centro" id="va">${o.b}</button></form>${o.nota ? `<p class="sub chico">${o.nota}</p>` : ''}<button class="lin" id="no">${o.no}</button>`, 'cuenta');
    const us = $('#us'), cl = $('#cl'), mal = $('#mal'), va = $('#va'), di = t => { mal.textContent = t; mal.hidden = !t; }; let oc = false; us.oninput = cl.oninput = () => di(''); $('#verc').onclick = e => { const v = cl.type === 'password'; cl.type = v ? 'text' : 'password'; e.target.textContent = v ? 'Tapar' : 'Ver'; e.target.setAttribute('aria-pressed', v); }; if (o.u) cl.focus();
    $('#fcu').onsubmit = async e => { e.preventDefault(); if (oc) return; const u = this.norma(us.value), c = this.norma(cl.value); if (u.length < 3) { di('El usuario lleva 3 letras, por lo menos.'); return us.focus(); } const f = this.falta(c) || (o.nueva ? this.facil(u, c) : ''); if (f) { di(f); return cl.focus(); } oc = true; Son.clic?.(); di(''); va.disabled = true; va.textContent = o.va; document.activeElement?.blur?.(); let r; try { r = await o.hace(u, c, di); } catch (x) { console.warn('cuenta', x); di('No hay conexión con la nube. Revisa tu internet y prueba otra vez.'); } oc = false; if (r) return fin(r); if (va.isConnected) { va.disabled = false; va.textContent = o.b; } };
    $('#no').onclick = () => { if (oc) return; Son.clic?.(); fin(null); };
  }); },
  hoja(h, v) { UI.modo = 'menu'; const k = Car.K(); Vit.alto = 0; Vit.cerca = 0; UI.panel(h, { e: k ? elEq(k.etapa === 'barrio' ? k.barrio : k.eq) : null, v }); },
  // Ponerle usuario y clave a la carrera que tienes aquí
  async ofrece(px) {
    const y = Car.K(), por = px || (Dentro ? `${this.app()} borra el juego cuando lo cierras.` : 'Así no se pierde aunque se borre de aquí.');
    const r = await this.forma({ t: `Guarda a ${esc(y?.ape || 'tu jugador')}`, p: `${por} Ponle un usuario y una clave: cuando vuelvas entras con eso, en este teléfono o en cualquier otro, y sigues donde ibas.`, u: this.quien, b: 'Guardar mi jugador', va: 'Guardando…', no: 'Ahora no', nueva: 1, nota: 'Que no sea la clave de otra cuenta tuya, y anótala: si se te olvida, no hay forma de recuperarla.', hace: async (u, c, di) => {
      const k = await Red.llave(u, c), N = Red.nube(k, await this.hora()); let d; try { d = await this.trae(N); } catch (e) { N.cierra(); throw e; } if (this.hay(d)) return { u, k, N, d };
      await this.pone(u, k, N); this.visto = true; if (await this.sube() > 1) return { listo: 1 }; this.quita(); di('No hay conexión con la nube. Revisa tu internet y prueba otra vez.');
    } });
    if (!r) return false; if (r.listo) { UI.dice(`Listo. Tu usuario es ${this.u}`); return true; }
    const q = r.d.c.L[r.d.c.act]; const si = await new Promise(f => { this.hoja(`<div class="cab"><h2>Ahí ya hay un jugador</h2></div><p class="cuento">Con ese usuario y esa clave está guardado <b>${esc(q ? `${q.ape} #${q.num}` : 'un torneo')}</b>${q ? `, con ${q.juegos} ${q.juegos === 1 ? 'juego' : 'juegos'}` : ''}. ¿Es tuyo?</p><button class="gran" id="si">Sí, es mío<small>${y ? 'Se quedan los dos' : 'Lo sigo'}</small></button><button class="seg" id="nop">No es mío<small>Escojo otro usuario</small></button>`, 'cuenta'); $('#si').onclick = () => { Son.clic?.(); f(true); }; $('#nop').onclick = () => { Son.clic?.(); f(false); }; });
    if (!si) { r.N.cierra(); this.quien = r.u; return this.ofrece(px); } await this.entro(r); return 'cambio';
  },
  async entro({ u, k, N, d }) { await this.pone(u, k, N); this.visto = true; this.est = 'bien'; this.cuando = Date.now(); this.quien = ''; const r = this.junta(d.c, true); if (d.t && (!Tor.T || (d.t.ts || 0) > (Tor.T.ts || 0))) { Tor.T = d.t; pon('torneo', Tor.T); } if (r.falta || Tor.T && !d.t) this.toca(); },
  // Entrar a una carrera que ya está en la nube
  async entra() {
    const r = await this.forma({ t: 'Entra a tu carrera', p: 'Con el usuario y la clave que le pusiste a tu jugador.', u: this.quien, b: 'Entrar', va: 'Buscando tu carrera…', no: 'Volver', hace: async (u, c, di) => {
      const k = await Red.llave(u, c), N = Red.nube(k, await this.hora()); let d; try { d = await this.trae(N); } catch (e) { N.cierra(); throw e; } if (!this.hay(d)) { N.cierra(); di('No hay ninguna carrera con ese usuario y esa clave. Mira que estén bien escritos.'); return; } return { u, k, N, d };
    } });
    this.quien = ''; if (!r) { Menu.portada(); return false; } await this.entro(r); UI.dice(`¡Qué bueno verte, ${Car.K()?.ape || r.u}!`); Car.K() ? Car.hub('juego') : Menu.portada(); return true;
  },
  async despues() { if (this.va() && !this.N && Dentro) await this.ofrece(); }, // acabas de crear tu jugador dentro de TikTok
  async pregunta() { const k = Car.K(), q = k && k.id + k.juegos; if (!this.va() || this.N || !k || k.pend || this.preg === q || ![1, 4, 10, 20].includes(k.juegos)) return; this.preg = q; await this.ofrece(); }, // y a los demás, cuando ya tienen algo que perder
  async sale(b) { b.disabled = true; b.textContent = 'Guardando lo último…'; const n = await this.sube(); if (n < 2) { b.disabled = false; b.textContent = 'Salir de esta cuenta'; UI.dice('No hay conexión. Si sales ahora pierdes lo último que jugaste'); return; } this.quita(); pon('carreras', null); pon('torneo', null); await espera(150); location.replace(location.pathname); },
  /* ---------- Salir al navegador de verdad ---------- */
  async enlace(ins) { const q = ins ? ['instalar'] : []; if (this.N) q.push(`entra=${encodeURIComponent(this.u)}`); else if (Car.S.L.length) { const c = await Paquete.cifra(Car.S, 6000); if (c) q.push(`carrera=${c}`); } return location.origin + location.pathname + (q.length ? '?' + q.join('&') : ''); },
  async fuera(ins) { // ins: quería instalarlo
    const casa = UI.vista === 'hub', u = await this.enlace(ins), D = Dentro || { nav: 'tu navegador' }, vuelve = () => { try { history.replaceState(null, '', location.pathname); } catch {} casa ? Car.hub('juego') : Menu.portada(); }; if (this.N && this.sucio) this.sube();
    try { history.replaceState(null, '', u); } catch {} // así, si lo abren con el menú de la aplicación, la carrera también va
    this.hoja(`<div class="cab"><h2>${ins ? `Instálalo desde ${D.nav}` : `Ábrelo en ${D.nav}`}</h2></div>${ins ? `<p>Dentro de ${D.n === 'esta aplicación' ? 'esta aplicación' : D.n} no se puede instalar. Ábrelo en ${D.nav} y ahí te sale el botón.</p>` : ''}${D.and || D.ios ? `<button class="gran centro" id="abr">Abrir en ${D.nav}</button><p class="sub">Si no se abre:</p>` : ''}<ol class="pasos"><li>Toca los tres puntos <b>⋯</b> que están arriba, en la esquina.</li><li>Escoge <b>Abrir en el navegador</b>.</li></ol><button class="seg centro" id="cop">Copiar el enlace</button><p class="sub chico">${this.N ? 'Allá entras con tu usuario y tu clave.' : Car.S.L.length ? 'El enlace lleva tu carrera: no lo compartas.' : 'Allá tu carrera se queda guardada en el teléfono.'}</p><button class="lin" id="vuelve">Volver</button>`, 'fuera');
    if ($('#abr')) $('#abr').onclick = () => { Son.clic?.(); const s = u.replace(/^https?:\/\//, ''); location.href = D.and ? `intent://${s}#Intent;scheme=https;action=android.intent.action.VIEW;category=android.intent.category.BROWSABLE;end` : `x-safari-https://${s}`; };
    $('#cop').onclick = async e => { const b = e.target; try { await navigator.clipboard.writeText(u); } catch { const i = document.createElement('input'); i.value = u; $('#panel').append(i); i.select(); try { document.execCommand('copy'); } catch {} i.remove(); } b.textContent = `Enlace copiado. Pégalo en ${D.nav}`; }; $('#vuelve').onclick = () => { Son.clic?.(); vuelve(); };
  },
  // lo que sale en la portada y en la carrera
  aviso(corto) { return Dentro && this.va() && !this.N ? `<div class="aviso dentro"><p><b>${this.app()} borra el juego cuando lo cierras.</b> ${corto ? '' : 'Ponle un usuario y una clave para no perder tu jugador.'}</p><div class="chips">${corto ? '' : '<button data-a="ctaGuarda" class="ya">Guardar mi jugador</button>'}<button data-a="ctaFuera">Abrir en ${Dentro.nav}</button></div></div>` : ''; },
  casa() { return !this.va() ? '' : this.N ? `<button class="cta ${this.est}" id="cta" data-a="cuenta">${this.texto()}</button>` : '<button class="seg" data-a="ctaGuarda">Guardar con usuario y clave<small>Para no perder tu carrera y abrirla en otro teléfono</small></button>'; },
  pagina() { // Mi cuenta
    this.hoja(`${UI.cab('Mi cuenta', 'portada')}${this.N ? `<p>Tu usuario es <b>${esc(this.u)}</b>. Con él y tu clave abres tu carrera en cualquier teléfono o computadora.</p><p class="cta ${this.est}" id="cta">${this.texto()}</p><button class="seg centro" data-a="ctaSale">Salir de esta cuenta</button>` : `<p>Ponle un usuario y una clave a tu carrera: no se pierde, y la abres en cualquier teléfono o computadora.</p>${Car.S.L.length ? '<button class="gran centro" data-a="ctaGuarda">Guardar con usuario y clave</button>' : ''}<button class="${Car.S.L.length ? 'seg' : 'gran'} centro" data-a="ctaEntra">Entrar a una carrera que ya tengo</button>`}<p class="sub chico">Se guarda cifrada. La clave nunca sale de tu teléfono y nadie más puede leer lo guardado.</p>`, 'cuenta');
  },
  /* ---------- Lo que trae la dirección: instalar, un usuario o una carrera completa ---------- */
  async delEnlace() {
    if (!window.SITIO) return; const s = location.hash + location.search; if (!s) return; if (/[?&]instalar\b/.test(s)) Instala.quiere = true; const q = s.match(/[?&]entra=([^&]{1,90})/), m = s.match(/carrera=([\w-]{40,16000})/); if (q) try { this.quien = this.norma(decodeURIComponent(q[1])).slice(0, 20); } catch {}
    if (m) try { const n = await Paquete.descifra(m[1]); Car.recarga(); this.junta(n, true); } catch (e) { console.warn('carrera', e?.message); } if (q || m || Instala.quiere) try { history.replaceState(null, '', location.pathname); } catch {}
  },
};
{
  const A = UI.acc; A.cuenta = () => Cuenta.pagina(); A.ctaFuera = () => Cuenta.fuera(); A.ctaEntra = () => Cuenta.entra(); A.ctaSale = b => Cuenta.sale(b);
  A.ctaGuarda = async () => { const v = UI.vista; const r = await Cuenta.ofrece(); if (r === 'cambio' || v === 'hub') Car.hub(r === 'cambio' ? 'juego' : undefined); else if (r && v === 'cuenta') Cuenta.pagina(); else Menu.portada(); };
}
addEventListener('pagehide', () => { if (Cuenta.sucio) Cuenta.sube(); });
document.addEventListener('visibilitychange', () => { const C = Cuenta; if (!C.N) return; if (document.hidden) { C.fue = Date.now(); if (C.sucio) C.sube(); } else if (C.fue && Date.now() - C.fue > 60000 && C.visto && !C.llega && !C.ocup) { C.visto = false; C.mira(); } }); // al volver después de un rato, se mira si seguiste en otro aparato
