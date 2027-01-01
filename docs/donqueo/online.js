// En línea: la copa de la semana y los retos entre amigos, con trofeos y medallas de los patrocinadores (sin dinero).
// No hay servidor propio ni registro: cada quien firma sus marcadores con una llave que se queda en su teléfono y los publica
// en los mismos relevos públicos de Nostr que guardan las carreras (red.js). Lo publicado (apodo y marcadores) lo ve cualquiera.
// Todos juegan los mismos tres juegos contra la máquina; la tabla compara quién gana más y por cuánto.
const Online = window.Online = {};
{
  const A = UI.acc, JOR = 3, SEG_CUARTO = 60, DIFICULTAD = 1, DIA = 864e5, DR = 144e5; // Santo Domingo va 4 horas detrás de UTC todo el año
  // cuánto dura un reto va en su código, así los dos juegan lo mismo: 6 letras, juegos de 4 minutos; con una b al final, de 8; con una c, de 10
  const LARGO = { b: 120, c: 150 }, segDe = id => (id.startsWith('reto-') && LARGO[id.slice(11)]) || SEG_CUARTO, minDe = id => segDe(id) * 4 / 60;
  // lo que se gana no es dinero: va a la vitrina
  const PREMIO = { 1: ['Trofeo de campeón', '#ffcf3a'], 2: ['Medalla de plata', '#d5dbe3'], 3: ['Medalla de bronce', '#d08a52'], invicto: ['Medalla de invicto', '#ff5a1f'], reto: ['Trofeo del reto', '#ffcf3a'] };
  // AnalogHM y Dj Pava Music son del dueño del juego. Tumbao, Guayacán y Frío Frío son marcas inventadas
  const MARCAS = [
    { n: 'AnalogHM', que: 'Plugins de audio', a: '#141a44', b: '#27338a', c: '#ffffff', f: 'Anton', logo: 1 },
    { n: 'Tumbao', que: 'Tenis', a: '#8f2806', b: '#d9500f', c: '#fff4e6', f: 'Bungee' },
    { n: 'Dj Pava Music', que: 'Música', a: '#0c0d12', b: '#2a2438', c: '#ffcf3a', f: 'Anton' },
    { n: 'Guayacán', que: 'Ropa deportiva', a: '#0f3d2a', b: '#1d7a4f', c: '#f4fff8', f: 'Bungee' },
    { n: 'Frío Frío', que: 'Bebidas', a: '#0a4a66', b: '#0f7f9c', c: '#ffffff', f: 'Bungee' },
  ];
  const cartel = m => ({ a: m.a, b: m.b, t: m.n.toUpperCase(), f: m.f, c: m.c, ch: 1, logo: m.logo });
  const carteles = m => MARCAS.filter(x => x !== m).flatMap(x => [cartel(m), cartel(x)]); // en la cancha, el que pone la copa sale una sí y una no

  /* ---------- Apodos ---------- */
  const limpio = s => String(s ?? '').normalize('NFC').replace(/[^\p{L}\p{N} ._-]/gu, '').replace(/\s+/g, ' ').trim().slice(0, 14).trim();
  const feo = s => { const t = s.normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase(); return /(mamaguev|mamague|maric|mierd|verga|pendej|hitler|nazi|nigg|fuck|hijueput|puta|puto|singa|guevo)/.test(t.replace(/[^a-z0-9]/g, '')) || /(^|[^a-z])(culo|toto|cono|nema|mmg)([^a-z]|$)/.test(t); };

  /* ---------- Lo que se guarda en este aparato ---------- */
  let E_ = null, pk_ = '';
  const est = () => { if (!E_) { const o = lee('online') || {}; E_ = { n: limpio(o.n), sk: typeof o.sk === 'string' ? o.sk : '', vitrina: Array.isArray(o.vitrina) ? o.vitrina.filter(v => v && PREMIO[v.p] && typeof v.id === 'string') : [], salas: o.salas && typeof o.salas === 'object' ? o.salas : {} }; } return E_; };
  const guarda = () => { const e = est(), L = Object.keys(e.salas); if (L.length > 16) for (const k of L.sort((a, b) => (e.salas[a].ts || 0) - (e.salas[b].ts || 0)).slice(0, L.length - 16)) delete e.salas[k]; pon('online', e); };
  let df = 0; const ahora = () => Math.floor(Date.now() / 1000) + df; // df: hay teléfonos con la hora mal puesta
  const hora = async () => { if (window.SITIO) try { df = await Cuenta.hora() || 0; } catch {} };
  const sala = id => est().salas[id] ||= { r: [null, null, null], ya: [0, 0, 0], pub: 0, ts: ahora() };
  const hechos = s => s ? s.r.filter(Boolean).length : 0;

  /* ---------- Las salas ---------- */
  const semana = () => { const d = new Date(ahora() * 1000 - DR), lunes = Date.UTC(d.getUTCFullYear(), d.getUTCMonth(), d.getUTCDate()) - ((d.getUTCDay() + 6) % 7) * DIA; return 'copa-' + new Date(lunes).toISOString().slice(0, 10); };
  const info = id => {
    if (id.startsWith('copa-')) { const lunes = Date.parse(id.slice(5) + 'T00:00:00Z'), n = Math.round(lunes / (7 * DIA)), m = MARCAS[n % MARCAS.length]; return { id, copa: true, ini: lunes + DR, fin: lunes + 7 * DIA + DR, marca: m, titulo: 'Copa ' + m.n }; }
    const cod = id.slice(5).toUpperCase(), m = MARCAS[Math.floor(semilla(id)() * MARCAS.length)]; return { id, copa: false, cod, marca: m, titulo: 'Reto ' + cod };
  };
  const cerrada = S => S.copa && ahora() * 1000 >= S.fin;
  // los tres juegos de una sala salen de su nombre, así a todos les tocan iguales: [tu equipo, el rival]
  const juegos = id => { const r = semilla('online ' + id), L = [...LIGAS.tbs.eq]; for (let i = L.length - 1; i > 0; i--) { const j = Math.floor(r() * (i + 1)); [L[i], L[j]] = [L[j], L[i]]; } return [[L[0], L[1]], [L[2], L[3]], [L[4], L[5]]]; };

  /* ---------- La red ---------- */
  const CON = () => !!window.SITIO && typeof Red !== 'undefined' && !!Red.curva && !!window.crypto?.subtle && !!window.WebSocket;
  const relevos = () => window.DONQUEO_NUBE || Red.relevos;
  const etiqueta = id => 'donqueo-online/1/' + id;
  const hex = b => Array.from(b, x => x.toString(16).padStart(2, '0')).join('');
  const bytes = h => Uint8Array.from(h.match(/../g), x => parseInt(x, 16));
  const huella = async ev => new Uint8Array(await crypto.subtle.digest('SHA-256', new TextEncoder().encode(JSON.stringify([0, ev.pubkey, ev.created_at, ev.kind, ev.tags, ev.content]))));
  const secreto = () => { const e = est(); if (!/^[0-9a-f]{64}$/.test(e.sk)) { e.sk = hex(Red.curva.keygen().secretKey); guarda(); } return bytes(e.sk); };
  const miPk = () => !CON() ? 'yo' : pk_ ||= hex(Red.curva.getPublicKey(secreto()));
  // abre un relevo, manda una cosa y espera la respuesta que haga falta
  const habla = (url, msg, oye, ms) => new Promise(fin => {
    let w, ya = false, t = 0; const cierra = v => { if (ya) return; ya = true; clearTimeout(t); try { w?.close(); } catch {} fin(v); };
    t = setTimeout(() => cierra(null), ms); try { w = new WebSocket(url); } catch { return cierra(null); }
    w.onopen = () => { try { w.send(msg); } catch { cierra(null); } }; w.onerror = w.onclose = () => cierra(null);
    w.onmessage = m => { let d; try { d = JSON.parse(m.data); } catch { return; } if (!Array.isArray(d)) return; const v = oye(d); if (v !== undefined) cierra(v); };
  });
  const publica = async ev => { const msg = JSON.stringify(['EVENT', ev]); return (await Promise.all(relevos().map(u => habla(u, msg, d => d[0] === 'OK' && d[1] === ev.id ? d[2] === true || /duplicate/i.test(d[3] || '') : undefined, 9000)))).filter(Boolean).length; };
  const consulta = async id => {
    const sub = 'd' + Math.random().toString(36).slice(2, 8), msg = JSON.stringify(['REQ', sub, { kinds: [30078], '#d': [etiqueta(id)], limit: 300 }]), M = new Map(); let bien = 0;
    const todos = Promise.all(relevos().map(u => habla(u, msg, d => { if (d[1] !== sub) return; if (d[0] === 'EVENT') { const e = d[2]; if (e && typeof e.id === 'string' && M.size < 1000) M.set(e.id, e); return; } if (d[0] === 'EOSE') return true; if (d[0] === 'CLOSED') return false; }, 8000).then(ok => { if (ok) bien++; })));
    await Promise.race([todos, espera(4500).then(() => bien >= 3 ? 0 : todos)]); // con tres que contesten no se espera a los lentos
    if (!bien && !M.size) throw Error('sin conexión'); return [...M.values()];
  };
  // lo que llega de la red es de desconocidos: solo entra si está bien firmado y tiene la forma que toca
  const marcador = q => q === null || Array.isArray(q) && q.length === 2 && q.every(x => Number.isInteger(x) && x >= 0 && x <= 150) && q[0] !== q[1];
  const revisa = async (ev, S) => {
    if (!ev || ev.kind !== 30078 || typeof ev.content !== 'string' || ev.content.length > 400 || !Number.isInteger(ev.created_at) || !/^[0-9a-f]{64}$/.test(ev.pubkey) || !/^[0-9a-f]{128}$/.test(ev.sig) || !Array.isArray(ev.tags) || !ev.tags.some(t => Array.isArray(t) && t[0] === 'd' && t[1] === etiqueta(S.id))) return null;
    if (S.copa && (ev.created_at * 1000 < S.ini - 36e5 || ev.created_at * 1000 > S.fin + 36e5)) return null; // en la copa no entra lo que llega tarde
    let o; try { o = JSON.parse(ev.content); } catch { return null; }
    const n = limpio(o?.n); if (n.length < 3 || !Array.isArray(o.r) || o.r.length !== JOR || !o.r.every(marcador) || !o.r.some(Boolean)) return null;
    try { const h = await huella(ev); if (hex(h) !== ev.id || !await Red.curva.verifyAsync(bytes(ev.sig), h, bytes(ev.pubkey))) return null; } catch { return null; }
    return { pk: ev.pubkey, n: feo(n) ? 'Jugador' : n, r: o.r, t: ev.created_at };
  };
  const tabla = async id => {
    const S = info(id), L = (await consulta(id)).filter(e => e && typeof e === 'object').sort((a, b) => b.created_at - a.created_at), M = new Map();
    for (const ev of L) { if (M.has(ev.pubkey)) continue; const j = await revisa(ev, S); if (j) M.set(j.pk, j); if (M.size >= 100) break; }
    return [...M.values()];
  };
  const sube = async id => {
    const e = est(), s = e.salas[id]; if (!CON() || !e.n || !hechos(s)) return 0;
    const sk = secreto(); s.ts = Math.max((s.ts || 0) + 1, ahora()); guarda();
    const ev = { pubkey: miPk(), created_at: s.ts, kind: 30078, tags: [['d', etiqueta(id)]], content: JSON.stringify({ n: e.n, r: s.r }) }, n0 = hechos(s), h = await huella(ev);
    ev.id = hex(h); ev.sig = hex(await Red.curva.signAsync(h, sk)); const n = await publica(ev); if (n) { s.pub = n0; guarda(); } return n;
  };
  // la tabla completa: los demás y lo mío (lo mío manda lo de este teléfono)
  const arma = (id, otros = []) => {
    const e = est(), s = e.salas[id], yo = miPk(), L = otros.filter(j => j.pk !== yo);
    if (hechos(s)) L.push({ pk: yo, n: e.n || 'Tú', r: s.r, t: s.ts || 0, yo: true });
    return L.map(j => { const J = j.r.filter(Boolean); return { ...j, j: J.length, g: J.filter(q => q[0] > q[1]).length, p: J.filter(q => q[0] < q[1]).length, d: J.reduce((a, q) => a + q[0] - q[1], 0), f: J.reduce((a, q) => a + q[0], 0) }; }).sort((a, b) => b.g - a.g || a.p - b.p || b.d - a.d || b.f - a.f || a.t - b.t);
  };

  /* ---------- Los premios ---------- */
  const copaSVG = (color, alto = 26) => `<svg viewBox="0 0 24 24" width="${alto}" height="${alto}" aria-hidden="true" style="vertical-align:middle;margin-right:8px;flex:none"><path fill="${color}" d="M6 3h12v2h3v3c0 2.5-1.8 4.4-4.100 4.900A6 6 0 0 1 13 15.900V18h3v3H8v-3h3v-2.100a6 6 0 0 1-3.900-3C4.800 12.400 3 10.500 3 8V5h3zm0 4H5v1c0 1.200.6 2.200 1.500 2.600C6.200 9.900 6 9 6 8zm12 0v1c0 1-.2 1.900-.5 2.600.9-.4 1.500-1.400 1.5-2.600V7z"/></svg>`;
  const premia = (id, p) => { const e = est(); if (e.vitrina.some(v => v.id === id && v.p === p)) return; e.vitrina.unshift({ id, p }); e.vitrina.length = Math.min(e.vitrina.length, 30); guarda(); UI.dice(`¡Ganaste: ${PREMIO[p][0].toLowerCase()}!`); };
  let cobrando = false;
  const cobraCopas = async () => {
    if (cobrando || !CON()) return false; cobrando = true; let cambio = false;
    try {
      for (const id in est().salas) {
        const s = est().salas[id]; if (!id.startsWith('copa-') || s.cobrado || !hechos(s)) continue; const S = info(id); if (ahora() * 1000 < S.fin + 36e5) continue;
        let L; try { L = arma(id, await tabla(id)); } catch { continue; } if (s.cobrado) continue; s.cobrado = 1; cambio = true; guarda();
        const i = L.findIndex(j => j.yo); if (L.length > 1 && i >= 0 && i < 3 && L[i].g > 0) premia(id, i + 1);
      }
    } finally { cobrando = false; }
    return cambio;
  };
  // en un reto gana el que quede arriba cuando dos o más terminaron
  const premiaReto = (id, L) => {
    const s = est().salas[id]; if (!CON() || info(id).copa || !s || s.cobrado) return;
    const T = L.filter(j => j.j === JOR); if (T.length < 2 || !T[0].yo || !T[0].g) return; s.cobrado = 1; premia(id, 'reto'); guarda();
  };

  /* ---------- Pantallas ---------- */
  const panel = (html, m, v) => UI.panel(html, { v, e: m ? { c1: m.b, c2: m.c } : null });
  const banda = (m, t, s) => `<div style="background:linear-gradient(100deg,${m.a},${m.b});color:${m.c};padding:13px 16px 14px;box-shadow:inset 0 -4px 0 ${m.c}"><div style="font:400 ${m.f === 'Anton' ? 28 : 22}px/1.1 '${m.f}',sans-serif;text-transform:uppercase">${esc(t)}</div><div style="font-weight:700;font-size:16px;line-height:1.2;margin-top:4px">${esc(s)}</div></div>`;
  const patrocinan = () => `<p class="sub chico">Patrocinan: ${MARCAS.map(m => m.n).join(' · ')}</p>`;
  const sinRed = () => !CON() ? '<div class="aviso"><p>En esta copia no hay conexión con otros jugadores: eso funciona en analoghm.store/donqueo. Aquí puedes jugar y ver las pantallas.</p></div>' : '';

  let actual = '', pest = 'juegos', quiere = ''; const VISTO = {};
  const entra = () => { actual = ''; if (Pa.on) Jue.quita(); UI.modo = 'menu'; };

  const inicio = () => {
    const e = est(); if (!e.n) return apodo(); entra(); const id = semana(), S = info(id), s = e.salas[id], dias = Math.ceil((S.fin - ahora() * 1000) / DIA);
    const retos = Object.keys(e.salas).filter(k => k.startsWith('reto-')).sort((a, b) => (e.salas[b].ts || 0) - (e.salas[a].ts || 0)).slice(0, 4);
    Menu.fondo(juegos(id)[0][0]);
    panel(`${UI.cab('En línea', 'portada')}${sinRed()}${banda(S.marca, S.titulo, `La copa de la semana · ${dias <= 1 ? 'cierra hoy a medianoche' : 'cierra el domingo a medianoche'} (hora de RD)`)}<p class="sub">Tres juegos de ${minDe(id)} minutos contra la máquina, iguales para todos. Gana la copa el que más juegos gane; si empatan, decide la diferencia de puntos.</p><ul class="logros">${[['1.º de la semana', 1], ['2.º de la semana', 2], ['3.º de la semana', 3], ['Ganar los tres', 'invicto']].map(([t, p]) => `<li><span>${t}</span><b>${copaSVG(PREMIO[p][1], 20)}${PREMIO[p][0].replace(' de campeón', '').replace(' de invicto', '')}</b></li>`).join('')}</ul><button class="gran" data-a="onSala" data-v="${id}">${hechos(s) >= JOR ? 'Ver la tabla' : 'Jugar la copa'}<small>${hechos(s)} de ${JOR} juegos</small></button><button class="seg" data-a="onNuevo">Retar a un amigo<small>Te doy un código</small></button><button class="seg" data-a="onCodigo">Tengo un código<small>Entra a su reto</small></button>${retos.length ? `<h3>Tus retos</h3>${retos.map(k => `<button class="seg" data-a="onSala" data-v="${k}">${esc(info(k).titulo)}<small>${hechos(e.salas[k])} de ${JOR} juegos · ${minDe(k)} min</small></button>`).join('')}` : ''}<h3>Tu vitrina</h3>${e.vitrina.length ? `<ul class="logros">${e.vitrina.slice(0, 8).map(v => `<li><span>${copaSVG(PREMIO[v.p][1])}${PREMIO[v.p][0]}</span><b>${esc(info(v.id).titulo)}</b></li>`).join('')}</ul>` : '<p class="sub">Todavía está vacía.</p>'}<p class="sub">Juegas como <b>${esc(e.n)}</b>.</p><button class="lin" data-a="onApodo">Cambiar apodo</button>${patrocinan()}`, S.marca, 'online');
  };

  const forma = (titulo, texto, campo, boton, alDar) => {
    panel(`${UI.cab(titulo, 'portada')}<p>${texto}</p><form id="fon" class="form" novalidate>${campo}<p class="mal" id="mal" role="alert" hidden></p><button class="gran centro">${boton}</button></form>`, null, 'online');
    const i = $('#fon input'), mal = $('#mal'), di = t => { mal.textContent = t; mal.hidden = !t; }; i.oninput = () => di('');
    $('#fon').onsubmit = ev => { ev.preventDefault(); if (window.Son) Son.clic?.(); const m = alDar(i.value); if (m) { di(m); i.focus(); } else document.activeElement?.blur?.(); };
  };
  const apodo = () => {
    entra(); Menu.fondo(); const e = est();
    forma('Tu apodo', 'Con este nombre sales en las tablas. Lo puede ver cualquiera, así que no pongas tu nombre completo ni datos tuyos.', `<label>Apodo<input id="ap" maxlength="14" autocomplete="off" autocorrect="off" spellcheck="false" enterkeyhint="go" value="${esc(e.n)}"></label>`, 'Listo', v => {
      const n = limpio(v); if (n.length < 3) return 'El apodo lleva 3 letras o números, por lo menos.'; if (feo(n)) return 'Escoge otro apodo.';
      e.n = n; guarda(); for (const id in e.salas) if (!cerrada(info(id))) sube(id).catch(() => {}); // las tablas abiertas cogen el nombre nuevo
      if (quiere) { const id = quiere; quiere = ''; abre(id); } else inicio();
    });
  };
  const codigo = () => {
    entra(); Menu.fondo();
    forma('Entrar a un reto', 'Escribe el código de 6 o 7 letras o números que te mandaron.', '<label>Código<input id="co" maxlength="7" autocomplete="off" autocapitalize="characters" autocorrect="off" spellcheck="false" enterkeyhint="go"></label>', 'Entrar', v => { const c = v.trim().toLowerCase(); if (!/^[a-z0-9]{6}[bc]?$/.test(c)) return 'Son 6 o 7 letras o números.'; abre('reto-' + c); });
  };

  const fila = (id, i, q) => { const [a, b] = juegos(id)[i].map(elEq); return `<li><span>${i + 1}. ${Esc.html(a, 'mini')}${esc(a.n)} vs. ${esc(b.n)}</span><b>${q ? `${q[0] > q[1] ? 'Ganaste' : 'Perdiste'} ${q[0]}-${q[1]}` : '–'}</b></li>`; };
  const pinta = () => {
    const id = actual, S = info(id), s = sala(id), v = VISTO[id] || {}, L = arma(id, v.L), J = juegos(id), prox = s.r.findIndex(q => !q), yo = L.findIndex(j => j.yo), y = $('#panel').scrollTop;
    let c = '';
    if (pest === 'juegos') {
      c = `<ul class="logros">${s.r.map((q, i) => fila(id, i, q)).join('')}</ul>`;
      if (cerrada(S)) c += '<p class="cuento">Esta copa ya cerró.</p>';
      else if (prox >= 0) { const [a, b] = J[prox].map(elEq); c += `${UI.vs(a, b, `<span>Tú</span><b>${esc(a.n)}</b>`, `<span>Rival</span><b>${esc(b.n)}</b>`)}${s.ya[prox] ? '<p class="sub">Este juego se quedó a medias. Si se vuelve a cortar, cuenta como perdido.</p>' : ''}<button class="gran" data-a="onJuega">Jugar el juego ${prox + 1}<small>Juego de ${minDe(id)} min</small></button>`; }
      else c += `<p class="cuento">Ya jugaste los tres${yo >= 0 && L.length > 1 ? `: vas ${yo + 1}.º de ${L.length}` : ''}.</p><button class="gran" data-a="onTab" data-v="tabla">Ver la tabla</button>`;
    } else {
      c = v.va ? '<p class="sub">Buscando a los demás…</p>' : v.mal ? '<p class="cuento">No pude conectar. Revisa el internet y dale a Actualizar.</p>' : '';
      c += L.length ? `<div class="tw"><table><tr><th>Jugador</th><th>G</th><th>P</th><th>Dif</th></tr>${L.slice(0, 50).map((j, i) => `<tr class="${j.yo ? 'mio' : ''}"><td>${i + 1}. ${esc(j.n)}${!i && j.g ? ' <span class="sub chico">va ganando</span>' : ''}</td><td>${j.g}</td><td>${j.p}</td><td>${j.d > 0 ? '+' : ''}${j.d}</td></tr>`).join('')}</table></div>` : v.va ? '' : '<p class="cuento">Todavía no hay resultados. Sé el primero.</p>';
      if (CON()) c += '<button class="seg centro" data-a="onActualiza">Actualizar</button>';
    }
    const premio = S.copa ? `Al cerrar la semana, el campeón se lleva el trofeo de ${S.marca.n} y el 2.º y el 3.º una medalla: aparecen en tu vitrina cuando vuelvas a entrar.` : `Se lleva el trofeo de ${S.marca.n} el que quede arriba cuando dos o más hayan jugado los tres.`;
    panel(`${UI.cab(S.copa ? 'La copa' : 'Reto', 'onInicio')}${sinRed()}${banda(S.marca, S.titulo, `Juegos de ${minDe(id)} min · patrocina ${S.marca.n} · ${S.marca.que}`)}${!S.copa && CON() ? '<button class="seg" data-a="onInvita">Mandar el reto<small>A un amigo</small></button>' : ''}<div class="tabs"><button data-a="onTab" data-v="juegos" aria-pressed="${pest === 'juegos'}">Mis juegos</button><button data-a="onTab" data-v="tabla" aria-pressed="${pest === 'tabla'}">Tabla</button></div>${c}<p class="sub chico">${premio}</p>`, S.marca, 'sala');
    $('#panel').scrollTop = y;
  };
  const carga = async id => {
    if (!CON() || VISTO[id]?.va) return; VISTO[id] = { ...VISTO[id], va: true, mal: false }; if (actual === id && UI.vista === 'sala') pinta();
    try { const s = est().salas[id]; if (s && s.pub < hechos(s) && !cerrada(info(id))) await sube(id); const L = await tabla(id); VISTO[id] = { L }; premiaReto(id, arma(id, L)); }
    catch (x) { console.warn('online', x?.message); VISTO[id] = { L: VISTO[id]?.L, mal: true }; }
    if (actual === id && UI.vista === 'sala') pinta();
  };
  const abre = (id, p = 'juegos') => {
    if (!est().n) { quiere = id; return apodo(); }
    const s = sala(id); let cortado = false; for (let i = 0; i < JOR; i++) if (!s.r[i] && s.ya[i] >= 2) { s.r[i] = [0, 20]; cortado = true; } if (cortado) s.pub = Math.min(s.pub, hechos(s) - 1);
    guarda(); entra(); actual = id; pest = p; const k = s.r.findIndex(q => !q); Menu.fondo(juegos(id)[k < 0 ? 0 : k][0]); $('#panel').scrollTop = 0; pinta(); carga(id);
  };

  /* ---------- Jugar ---------- */
  const juega = id => {
    const S = info(id), s = sala(id), i = s.r.findIndex(q => !q); if (i < 0 || cerrada(S)) return abre(id, 'tabla');
    s.ya[i]++; guarda();
    const anota = pts => { if (s.r[i]) return; s.r[i] = [pts[0], pts[1]]; guarda(); if (S.copa && s.r.every(q => q && q[0] > q[1])) premia(id, 'invicto'); delete VISTO[id]?.va; sube(id).then(() => carga(id)).catch(() => {}); };
    const vuelve = () => { abre(id); if (window.Son) Son.menu?.(); };
    Jue.jugar({ eq: juegos(id)[i], mio: 0, cuarto: segDe(id), dif: DIFICULTAD, modo: 'equipo', online: id, patro: carteles(S.marca), titulo: S.titulo, sub: `Juego ${i + 1} de ${JOR}`, alFinTxt: 'Ver cómo vas', salirTxt: 'Salir y perder este juego',
      alAcabar: r => anota(r.pts), // se apunta al sonar la chicharra, aunque cierren antes de tocar el botón
      alFin: r => { anota(r.pts); UI.cortina(() => { Jue.quita(); vuelve(); }); },
      alSalir: () => { anota([0, 20]); vuelve(); } });
  };

  A.online = async () => { entra(); const q = quiere; if (!est().n) { apodo(); hora(); return; } quiere = ''; if (q) abre(q); else inicio(); await hora(); if (await cobraCopas() && UI.vista === 'online') inicio(); };
  A.onInicio = () => inicio();
  A.onApodo = () => apodo();
  A.onSala = b => abre(b.dataset.v);
  A.onTab = b => { pest = b.dataset.v; pinta(); if (pest === 'tabla' && !VISTO[actual]) carga(actual); };
  A.onActualiza = () => { delete VISTO[actual]?.va; carga(actual); };
  A.onJuega = () => juega(actual);
  A.onCodigo = () => codigo();
  A.onNuevo = () => { entra(); Menu.fondo(); panel(`${UI.cab('Retar a un amigo', 'onInicio')}<p>¿Cuánto dura cada juego del reto? Tu amigo juega lo mismo que tú.</p><button class="gran" data-a="onCrea" data-v="c">10 minutos<small>Cuartos de 2:30</small></button><button class="seg" data-a="onCrea" data-v="b">8 minutos<small>Cuartos de 2</small></button><button class="seg" data-a="onCrea" data-v="">4 minutos<small>Cuartos de 1, como la copa</small></button>`, null, 'online'); };
  A.onCrea = b => { const c = 'abcdefghjkmnpqrstuvwxyz23456789', n = crypto.getRandomValues(new Uint8Array(6)); abre('reto-' + Array.from(n, x => c[x % c.length]).join('') + b.dataset.v); };
  A.onInvita = async b => {
    const S = info(actual), url = `${location.origin}${location.pathname}?reto=${S.cod.toLowerCase()}`, text = `Te reto en Donqueo, juegos de ${minDe(actual)} minutos. El código es ${S.cod}`;
    try { if (navigator.share) { await navigator.share({ title: 'Donqueo', text, url }); return; } } catch (x) { if (x?.name === 'AbortError') return; }
    try { await navigator.clipboard.writeText(`${text}\n${url}`); b.textContent = 'Copiado. Pégaselo a tu amigo'; } catch { b.textContent = `Mándale el código ${S.cod}`; }
  };
  Online.juegos = juegos; Online.info = info; Online.arma = arma; Online.semana = semana; Online.MARCAS = MARCAS;

  // llegó por el enlace de un reto: se guarda el código y se abre cuando el juego esté listo
  const llego = (location.search + location.hash).match(/[?&#]reto=([a-z0-9]{6}[bc]?)(?![a-z0-9])/i)?.[1]?.toLowerCase();
  if (llego) { quiere = 'reto-' + llego; try { history.replaceState(null, '', location.pathname); } catch {} const t = setInterval(() => { if (!window.LISTO) return; clearInterval(t); if (UI.modo === 'menu' && UI.vista === 'portada') A.online(); }, 250); }
}
