// Que nadie pierda su carrera. El navegador de adentro de TikTok y de otras aplicaciones borra todo cuando lo cierras: aquí van la copia de respaldo, el usuario y la clave para abrirla donde sea, y la salida al navegador de verdad.

/* ---------- ¿El juego está abierto dentro de otra aplicación? ---------- */
const Dentro = (() => {
  if (!window.SITIO) return null; const u = navigator.userAgent, ios = /iPhone|iPad|iPod/.test(u) || /Macintosh/.test(u) && navigator.maxTouchPoints > 1, and = /Android/i.test(u);
  let n = [['TikTok', /TikTok|musical_ly|Bytedance|ByteLocale|trill_/i], ['Instagram', /Instagram/i], ['Messenger', /MessengerForiOS|Orca-Android|FB_IAB\/MESSENGER/i], ['Facebook', /FBA[NV]|FB_IAB|FBIOS/], ['Snapchat', /Snapchat/i], ['X', /Twitter/i]].find(x => x[1].test(u))?.[0];
  if (!n && (and && /; wv\)/.test(u) || ios && !/Safari\/|CriOS|FxiOS|EdgiOS/.test(u) && !navigator.standalone)) n = 'esta aplicación';
  return n ? { n, ios, and, nav: ios ? 'Safari' : and ? 'Chrome' : 'tu navegador' } : null;
})();

/* ---------- La segunda copia, por si el navegador pierde la primera ---------- */
const Copia = {
  K: ['batazo-v2', 'batazo-linea', 'batazo-ajustes', 'batazo-cuenta'], db: null,
  abre() { return this.db ||= new Promise(r => { const t = setTimeout(() => r(null), 1500), fin = v => { clearTimeout(t); r(v); }; try { const q = indexedDB.open('batazo', 1); q.onupgradeneeded = () => q.result.createObjectStore('k'); q.onsuccess = () => fin(q.result); q.onerror = q.onblocked = () => fin(null); } catch { fin(null); } }); },
  async pon(k, s) { if (!window.SITIO || !this.K.includes(k)) return; try { (await this.abre())?.transaction('k', 'readwrite').objectStore('k')[s ? 'put' : 'delete'](...(s ? [s, k] : [k])); } catch {} if (Dentro && k === CLAVE) this.carrera(s); },
  async lee(k) { const d = await this.abre(); return d ? new Promise(r => { setTimeout(() => r(null), 1500); try { const q = d.transaction('k').objectStore('k').get(k); q.onsuccess = () => r(q.result || null); q.onerror = () => r(null); } catch { r(null); } }) : null; },
  galleta(k, v) { if (Dentro) try { document.cookie = `${k}=${v || ''};path=${location.pathname.replace(/[^/]*$/, '')};max-age=${v ? 31536000 : 0};samesite=lax;secure`; } catch {} }, lata: k => document.cookie.match(new RegExp(`(?:^|; )${k}=([^;]+)`))?.[1] || '',
  async carrera(s) { if (!s) return this.galleta('bzc'); if (this.cd) { this.otra = s; return; } this.cd = 1; try { const c = await cifra(JSON.parse(s)); if (c.length < 3700) this.galleta('bzc', c); } catch {} setTimeout(() => { this.cd = 0; if (this.otra) { const o = this.otra; this.otra = null; this.carrera(o); } }, 4000); },
  async restaura() { // al abrir: lo que le falte al navegador se saca de la otra copia
    if (!window.SITIO || lee(CLAVE)) return;
    for (const k of this.K) { const b = await this.lee(k); if (b && !lee(k)) { try { pon(k, JSON.parse(b)); } catch {} } if (!this.db) break; }
    if (Dentro) { const c = this.lata('bzk').match(/^([^.]{1,90})\.([0-9a-f]{128})$/); if (c && !lee('batazo-cuenta')) pon('batazo-cuenta', { u: decodeURIComponent(c[1]), k: c[2] }); const z = this.lata('bzc'); if (z && !lee(CLAVE)) try { pon(CLAVE, await descifra(z)); } catch {} }
    Object.assign(Ajustes, lee('batazo-ajustes'));
  },
};

/* ---------- Lo que llega de la nube se revisa antes de usarlo ---------- */
const limpia = (o, n = 0) => { if (o === null || typeof o === 'boolean') return o; if (typeof o === 'number') return Number.isFinite(o) ? o : 0; if (typeof o === 'string') return o.replace(/[<>"`]/g, '').slice(0, 400); if (n > 9 || typeof o !== 'object') return null; if (Array.isArray(o)) return o.slice(0, 500).map(x => limpia(x, n + 1)); const r = {}; for (const k of Object.keys(o).slice(0, 200)) if (/^[\wñ-]{1,30}$/.test(k) && !/^(__proto__|constructor|prototype)$/.test(k)) r[k] = limpia(o[k], n + 1); return r; };
const vale = g => !!g && g.v === 2 && !!g.yo?.at && Number.isInteger(g.eq) && g.eq >= 0 && g.eq < 6 && (g.cat === undefined || !!CATS[g.cat]), entera = g => vale(g) && typeof g.yo.nombre === 'string' && !!g.carrera && !!g.stats && Array.isArray(g.tabla);
const empaca = async o => { const z = new TextEncoder().encode(JSON.stringify(o)); return window.CompressionStream ? new Uint8Array(await new Response(new Blob([z]).stream().pipeThrough(new CompressionStream('gzip'))).arrayBuffer()) : z; };

/* ---------- La cuenta: un usuario y una clave. Se guarda cifrada y nadie más la puede leer ---------- */
const Cuenta = {
  u: '', k: '', N: null, est: '', cuando: 0, visto: false, sucio: false, ocup: null, t: 0, nueva: null, busca: false, quien: '', base: 0, fue: 0,
  va: () => !!window.SITIO && typeof Red !== 'undefined' && !!Red.nube && !!window.crypto?.subtle,
  norma: s => String(s).normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase().replace(/\s+/g, ' ').trim(),
  async hora() { if (this.df === undefined) { this.df = 0; try { const r = await fetch(location.pathname, { method: 'HEAD', cache: 'no-store' }), d = Date.parse(r.headers.get('date')); if (d && Math.abs(d - Date.now()) > 9e4) this.df = Math.round((d - Date.now()) / 1000); } catch {} } return this.df; }, // hay teléfonos con la fecha mal puesta
  async pone(u, k, N) { if (this.N && this.N !== N) this.N.cierra(); this.u = u; this.k = k; this.N = N || Red.nube(k, await this.hora()); pon('batazo-cuenta', { u, k }); Copia.galleta('bzk', `${encodeURIComponent(u)}.${k}`); },
  quita() { clearTimeout(this.t); this.t = 0; this.N?.cierra(); this.N = null; this.u = this.k = this.est = ''; this.visto = this.sucio = false; this.nueva = null; bota('batazo-cuenta'); Copia.galleta('bzk'); },
  datos() { const l = lin(); return { v: 1, g: G || null, l: l.yo || l.g || l.p ? { yo: l.yo, eq: l.eq, g: l.g, p: l.p, tb: l.tb, tl: l.tl } : null }; },
  async trae(N) { const r = await N.lee(); if (!r) return null; const o = limpia(JSON.parse(new TextDecoder().decode(await abre(r.d.buffer)))), g = entera(o?.g) ? Banco.alDia(o.g) : null; if (g) { if (!Array.isArray(g.partido?.lin) || !Array.isArray(g.partido.bases)) g.partido = null; if (g.otras) g.otras = g.otras.filter(entera).map(x => Banco.alDia(x)); } return { g, l: o?.l || null }; },
  linea(l) { if (!l) return; const L = lin(); if (!L.yo && l.yo?.nombre) { L.yo = caraNueva(l.yo); L.eq = l.eq; } L.g = Math.max(L.g | 0, l.g | 0); L.p = Math.max(L.p | 0, l.p | 0); L.tb ||= l.tb; L.tl ||= l.tl; pon('batazo-linea', L); },
  junta(n) { const ids = new Set([n.id, ...(n.otras || []).map(x => x.id)]), m = G ? [{ ...G, otras: undefined }, ...(G.otras || [])].filter(x => !ids.has(x.id)) : []; if (m.length) n.otras = [...(n.otras || []), ...m].slice(0, 6); return n; }, // las carreras que solo estaban aquí no se pierden
  adopta(n) { G = this.junta(n); previo = null; pon(CLAVE, G); },
  toca(min = 0) { if (!this.N) return; this.sucio = true; if (!this.t && !this.ocup) this.t = setTimeout(() => this.sube(), Math.max(2500, min, 45000 - (Date.now() - this.cuando))); },
  sube() { // manda lo último que hay
    clearTimeout(this.t); this.t = 0; if (!this.N) return Promise.resolve(0);
    return this.ocup ||= (async () => { await 0; const N = this.N; let n = 0; try { if (!this.visto) await this.mira(); if (this.visto && !this.nueva && this.N === N) { this.sucio = false; this.est = 'va'; this.pinta(); n = await N.guarda(await empaca(this.datos()), { basta: 4, al: k => { if (k === 2) { this.est = 'bien'; this.cuando = Date.now(); this.pinta(); } } }); } } catch (e) { console.warn('nube', e); } this.ocup = null; if (this.N !== N || this.nueva) return 0; if (n > 1) { this.est = 'bien'; this.cuando = Date.now(); if (this.sucio) this.toca(); } else { this.est = 'falla'; this.toca(25000); } this.pinta(); return n; })();
  },
  async mira() { // al abrir: a lo mejor jugaste en otro aparato y en la nube hay algo más nuevo
    const N = this.N; let d; try { d = await this.trae(N); } catch { return false; } if (this.N !== N) return false; this.visto = true; this.linea(d?.l); const n = d?.g; if (!n || G && n.ts <= this.base) { if (G ? G.ts > (n?.ts || 0) : !n && lin().yo) this.toca(); this.est = 'bien'; this.cuando ||= Date.now(); this.pinta(); return true; } // base: cómo estaba la carrera de aquí la última vez que se supo de la nube
    if (!G || G.ts <= this.base && modo === 'menu' && ['portada', 'casa'].includes(UI.vista) && !UI.tocado) { const casa = UI.vista === 'casa'; this.adopta(n); this.est = 'bien'; this.cuando = Date.now(); if (casa) UI.recarga(); else if (UI.vista === 'portada') { if (modo === 'menu') hacerYo(); UI.portada(); } } else this.nueva = n; return true;
  },
  async inicia() { const c = lee('batazo-cuenta'); if (!this.va() || !c?.k || !/^[0-9a-f]{128}$/.test(c.k)) return; this.base = G?.ts || 0; this.busca = !G; if (this.busca && UI.vista === 'portada') UI.portada(); await this.pone(c.u, c.k); const ok = await this.mira(); this.busca = false; if (!G && UI.vista === 'portada') UI.portada(); if (!ok) { this.est = 'falla'; this.pinta(); this.toca(12000); } },
  texto() { return this.est === 'falla' ? 'Sin conexión con la nube. Aquí sigue guardada' : this.est === 'va' ? 'Guardando en la nube' : `Guardada en la nube · ${esc(this.u)}`; }, pinta() { const e = $('#cta'); if (e) { e.className = 'cta ' + this.est; e.innerHTML = this.texto(); } },
  falta: c => c.length < 6 ? 'La clave lleva 6 letras o números, por lo menos.' : '',
  facil: (u, c) => c === u || /^(.)\1+$/.test(c) || '01234567890123456789'.includes(c) || '98765432109876543210'.includes(c) || 'abcdefghijklmnopqrstuvwxyz'.includes(c) || ['qwerty', 'batazo', 'beisbol', 'pelota', '123123', '112233'].includes(c) ? 'Esa clave la adivina cualquiera. Escoge otra.' : '',
  // El formulario. hace(u, c, di) devuelve algo cuando terminó, y nada si hay que corregir
  forma(o) { return new Promise(fin => {
    UI.vista = 'cuenta'; UI.panel(`<h2>${o.t}</h2><p class="info">${o.p}</p><form id="fcu" class="form" novalidate><label>Usuario<input id="us" name="username" autocomplete="username" autocapitalize="off" autocorrect="off" spellcheck="false" maxlength="20" enterkeyhint="next" value="${esc(o.u || '')}"></label><label>Clave<span><input id="cl" name="password" type="password" autocomplete="${o.nueva ? 'new-password' : 'current-password'}" maxlength="40" enterkeyhint="go"><button type="button" id="ver" aria-pressed="false">Ver</button></span></label><p class="mal" id="mal" role="alert" hidden></p><button class="gran" id="va">${o.b}</button></form>${o.nota ? `<p class="nota">${o.nota}</p>` : ''}${o.mas || ''}<button class="lin" id="no">${o.no}</button>`, 'abajo'); if (modo === 'menu') camMenu(false);
    const us = $('#us'), cl = $('#cl'), mal = $('#mal'), va = $('#va'), di = t => { mal.textContent = t; mal.hidden = !t; }; let oc = false; us.oninput = cl.oninput = () => di(''); $('#ver').onclick = e => { const v = cl.type === 'password'; cl.type = v ? 'text' : 'password'; e.target.textContent = v ? 'Tapar' : 'Ver'; e.target.setAttribute('aria-pressed', v); }; if (o.u) cl.focus();
    $('#fcu').onsubmit = async e => { e.preventDefault(); if (oc) return; const u = this.norma(us.value), c = this.norma(cl.value); if (u.length < 3) { di('El usuario lleva 3 letras, por lo menos.'); return us.focus(); } const f = this.falta(c) || (o.nueva ? this.facil(u, c) : ''); if (f) { di(f); return cl.focus(); } oc = true; Son.clic(); di(''); va.disabled = true; va.textContent = o.va; let r; try { r = await o.hace(u, c, di); } catch (x) { console.warn('cuenta', x); di('No hay conexión con la nube. Revisa tu internet y prueba otra vez.'); } oc = false; if (r) return fin(r); if (va.isConnected) { va.disabled = false; va.textContent = o.b; } };
    $('#no').onclick = () => { if (oc) return; Son.clic(); fin(null); }; o.ata?.(fin);
  }); },
  // Ponerle usuario y clave a la carrera que tienes aquí
  async ofrece() {
    const y = miPerfil(), por = Dentro ? `${Dentro.n === 'esta aplicación' ? 'Esta aplicación' : Dentro.n} borra el juego cuando lo cierras.` : 'Así no se pierde aunque se borre de aquí.';
    const r = await this.forma({ t: `Guarda a ${esc((y?.nombre || 'tu pelotero').split(' ')[0])}`, p: `${por} Ponle un usuario y una clave: cuando vuelvas entras con eso, en este teléfono o en cualquier otro, y sigues donde ibas.`, u: this.quien, b: 'Guardar mi pelotero', va: 'Guardando…', no: 'Ahora no', nueva: 1, nota: 'Que no sea la clave de otra cuenta tuya, y anótala: si se te olvida, no hay forma de recuperarla.', hace: async (u, c, di) => {
      const k = await Red.llave(u, c), N = Red.nube(k, await this.hora()); let d; try { d = await this.trae(N); } catch (e) { N.cierra(); throw e; } if (d?.g || d?.l) return { u, k, N, d };
      await this.pone(u, k, N); this.visto = true; if (await this.sube() > 1) return { listo: 1 }; this.quita(); di('No hay conexión con la nube. Revisa tu internet y prueba otra vez.');
    } });
    if (!r) return false; if (r.listo) { dice(`Listo. Tu usuario es ${this.u}`); return true; }
    const g = r.d.g, q = g?.yo || r.d.l.yo; const si = await new Promise(f => { UI.panel(`<h2>Ahí ya hay un pelotero</h2><p class="info">Con ese usuario y esa clave está guardado <b>${esc(q?.nombre || 'otro pelotero')}</b>${g ? `, con ${juegos(g)}` : ''}. ¿Es tuyo?</p><button class="gran" id="si">Sí, es mío<small>${G ? 'Lo sigo, y este se queda en Mis carreras' : 'Lo sigo'}</small></button><button class="seg" id="nop">No es mío<small>Escojo otro usuario u otra clave</small></button>`, 'abajo tarjeta'); $('#si').onclick = () => { Son.clic(); f(true); }; $('#nop').onclick = () => { Son.clic(); f(false); }; });
    if (!si) { r.N.cierra(); this.quien = r.u; return this.ofrece(); } await this.pone(r.u, r.k, r.N); this.visto = true; this.linea(r.d.l); if (g) { this.adopta(g); guardar(); } this.toca(); return 'cambio';
  },
  // Entrar a una carrera que ya está en la nube
  async entra() {
    const r = await this.forma({ t: 'Entra a tu carrera', p: 'Con el usuario y la clave que le pusiste a tu pelotero.', u: this.quien, b: 'Entrar', va: 'Buscando tu carrera…', no: 'Volver', mas: '<button class="lin" id="enl">Tengo un enlace de mi carrera</button>', ata: fin => { $('#enl').onclick = () => { Son.clic(); fin({ enlace: 1 }); }; }, hace: async (u, c, di) => {
      const k = await Red.llave(u, c), N = Red.nube(k, await this.hora()); let d; try { d = await this.trae(N); } catch (e) { N.cierra(); throw e; } if (!d?.g && !d?.l) { N.cierra(); di('No hay ninguna carrera con ese usuario y esa clave. Mira que estén bien escritos.'); return; } return { u, k, N, d };
    } });
    this.quien = ''; if (!r) return UI.portada(); if (r.enlace) return UI.mover(); const { g, l } = r.d; await this.pone(r.u, r.k, r.N); this.visto = true; this.est = 'bien'; this.cuando = Date.now(); this.linea(l); if (!g) { if (G) this.toca(); dice(`¡Qué bueno verte, ${lin().yo?.nombre || r.u}!`); return UI.portada(); }
    if (G && G.id !== g.id && G.carrera.jj) { this.nueva = g; return this.escoge(); } const h = G; if (h && h.id === g.id && h.ts > g.ts) this.toca(); else this.adopta(g); UI.tab = 'jugar'; UI.recarga(); dice(`¡Qué bueno verte, ${G.yo.nombre}!`);
  },
  escoge() { // en la nube hay una y aquí hay otra: decide la persona
    const n = this.nueva, pone = de => { Son.clic(); this.nueva = null; if (de) this.adopta(n); else { this.junta(G); const m = [n, ...(n.otras || [])].filter(x => x.id !== G.id && !(G.otras || []).some(z => z.id === x.id)).map(x => ({ ...x, otras: undefined })); if (m.length) G.otras = [...(G.otras || []), ...m].slice(0, 6); G.ts = Math.max(G.ts, n.ts); } guardar(); this.toca(); UI.tab = 'jugar'; UI.recarga(); };
    if (modo !== 'menu') salirAlMenu(); UI.vista = 'traer'; UI.panel(`<h2>¿Cuál carrera sigues?</h2><p class="info">En tu cuenta hay una y aquí hay otra. ${G.id === n.id ? 'Es el mismo pelotero, con distintos juegos.' : 'La que no escojas se queda en Mis carreras.'}</p><button class="gran" id="nueva">${esc(n.yo.nombre)}, ${juegos(n)}<small>la de tu cuenta</small></button><button class="seg" id="esta">${esc(G.yo.nombre)}, ${juegos(G)}<small>la de aquí</small></button>`, 'abajo tarjeta'); $('#nueva').onclick = () => pone(1); $('#esta').onclick = () => pone(0);
  },
  async despues() { if (this.va() && !this.N && Dentro) await this.ofrece(); }, // acabas de crear tu pelotero dentro de TikTok
  async pregunta() { if (!this.va() || this.N || !G || ![1, 4, 10, 20].includes(G.carrera.jj)) return; await this.ofrece(); }, // y a los demás, cuando ya tienen algo que perder
  async sale(b) { b.disabled = true; b.textContent = 'Guardando lo último…'; const n = await this.sube(); if (n < 2) { b.disabled = false; b.textContent = 'Salir de esta cuenta'; dice('No hay conexión. Si sales ahora pierdes lo último que jugaste'); return; } this.quita(); bota(CLAVE); bota('batazo-linea'); location.replace(location.pathname); },
  /* ---------- Salir al navegador de verdad ---------- */
  async enlace() { const b = location.origin + location.pathname; if (this.N) return `${b}?entra=${encodeURIComponent(this.u)}`; if (!G) return b; const c = await cifra(G); return c.length < 6000 ? `${b}?carrera=${c}` : b; },
  async fuera() {
    const casa = UI.vista === 'casa', u = await this.enlace(), D = Dentro || { nav: 'tu navegador' }, vuelve = () => { try { history.replaceState(null, '', location.pathname); } catch {} casa ? UI.casa() : UI.portada(); }; if (this.N && this.sucio) this.sube();
    try { history.replaceState(null, '', u); } catch {} // así, si lo abren con el menú de la aplicación, la carrera también va
    UI.vista = 'fuera'; UI.panel(`<h2>Ábrelo en ${D.nav}</h2>${D.and || D.ios ? `<button class="gran" id="abr">Abrir en ${D.nav}</button><p class="info">Si no se abre:</p>` : ''}<ol class="pasos"><li>Toca los tres puntos <b>⋯</b> que están arriba, en la esquina.</li><li>Escoge <b>Abrir en el navegador</b>.</li></ol><button class="seg" id="cop">Copiar el enlace</button><p class="nota">${this.N ? 'Allá entras con tu usuario y tu clave.' : G ? 'El enlace lleva tu carrera: no lo compartas.' : 'Allá tu carrera se queda guardada en el teléfono.'}</p><button class="lin" id="vuelve">Volver</button>`, 'abajo'); if (modo === 'menu') camMenu(false);
    if ($('#abr')) $('#abr').onclick = () => { Son.clic(); const s = u.replace(/^https?:\/\//, ''); location.href = D.and ? `intent://${s}#Intent;scheme=https;action=android.intent.action.VIEW;category=android.intent.category.BROWSABLE;end` : `x-safari-https://${s}`; };
    $('#cop').onclick = async e => { const b = e.target; try { await navigator.clipboard.writeText(u); } catch { const i = document.createElement('input'); i.value = u; $('#panel').append(i); i.select(); try { document.execCommand('copy'); } catch {} i.remove(); } b.textContent = `Enlace copiado. Pégalo en ${D.nav}`; }; $('#vuelve').onclick = () => { Son.clic(); vuelve(); };
  },
  aviso() { return Dentro && this.va() && !this.N ? `<div class="aviso oro dentro"><p><b>${Dentro.n === 'esta aplicación' ? 'Esta aplicación' : Dentro.n} borra el juego cuando lo cierras.</b> Guarda tu pelotero con usuario y clave.</p><button class="chip" id="fuera">Abrir en ${Dentro.nav}</button></div>` : ''; },
  casa() { if (!this.va()) return ''; if (this.N) return `<button class="cta ${this.est}" id="cta">${this.texto()}</button>`; return Dentro ? `<div class="aviso oro dentro"><p><b>${Dentro.n === 'esta aplicación' ? 'Esta aplicación' : Dentro.n} borra el juego cuando lo cierras.</b> Ponle un usuario y una clave para no perder tu pelotero.</p><div class="chips"><button class="chip oro" id="gua">Guardar mi pelotero</button><button class="chip" id="fuera">Abrir en ${Dentro.nav}</button></div></div>` : '<button class="seg" id="gua">Guardar con usuario y clave<small>Para no perder tu carrera y abrirla en otro teléfono</small></button>'; },
  ata() { if ($('#cta')) $('#cta').onclick = () => { Son.clic(); UI.mover(); }; if ($('#gua')) $('#gua').onclick = async () => { Son.clic(); const casa = UI.vista === 'casa', r = await this.ofrece(); if (r === 'cambio' && casa) return UI.recarga(); casa ? UI.casa() : UI.portada(); }; if ($('#fuera')) $('#fuera').onclick = () => { Son.clic(); this.fuera(); }; if ($('#ent')) $('#ent').onclick = () => { Son.abrir(); Son.clic(); this.entra(); }; },
};
addEventListener('pagehide', () => { if (Cuenta.sucio) Cuenta.sube(); });
document.addEventListener('visibilitychange', () => { const C = Cuenta; if (!C.N) return; if (document.hidden) { C.base = G?.ts || 0; C.fue = Date.now(); if (C.sucio) C.sube(); } else if (C.fue && Date.now() - C.fue > 60000 && C.visto && !C.nueva && !C.ocup) { C.visto = false; C.mira(); } }); // al volver después de un rato, se mira si seguiste en otro aparato
