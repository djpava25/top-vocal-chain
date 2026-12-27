// Instalar el juego desde la página, como una app. En Android y en la computadora lo hace el navegador con un toque; en el iPhone se enseña cómo.
const Instala = {
  e: null, quiere: false, // e: lo que manda el navegador cuando ya deja instalar. quiere: llegó por el enlace de instalar
  puede() { return !!window.SITIO && !EsApp() && !Dentro && (!!this.e || (Tel.ios || Tel.and) && !lee('batazo-app')); },
  boton(corto) { return this.puede() ? '<button class="seg inst" id="inst"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3v11m0 0 4.5-4.5M12 14 7.5 9.5M4 16v3.5h16V16"/></svg>' + (corto ? 'Instalar' : 'Instalar el juego') + '</button>' : ''; },
  ata() { if ($('#inst')) $('#inst').onclick = () => { Son.abrir(); Son.clic(); this.e ? this.pide() : this.abre(); }; },
  luego() { if (!this.quiere) return; this.quiere = false; if (!EsApp()) Dentro ? Cuenta.fuera(1) : this.abre(); },
  async pide() { const e = this.e; this.e = null; let si = false; try { e.prompt(); si = (await e.userChoice)?.outcome === 'accepted'; } catch (x) { console.warn('instalar', x); } if (si) this.hecho(); else if (['portada', 'instala'].includes(UI.vista)) UI.portada(); },
  hecho() { pon('batazo-app', 1); dice(Tel.and ? 'Instalando. Búscalo en tu pantalla de inicio' : 'Listo, ya está instalado'); this.guarda(); if (['portada', 'instala'].includes(UI.vista)) UI.portada(); },
  async abre() { if (Tel.ios && G && Cuenta.va() && !Cuenta.N) await Cuenta.ofrece('En el iPhone la app abre aparte de Safari.'); this.pasos(); }, // el pelotero pasa a la app con su usuario y su clave
  pasos() {
    UI.vista = 'instala'; Copia.maleta(); const li = (...L) => `<ol class="pasos">${L.map(x => `<li>${x}</li>`).join('')}</ol>`, comp = '<svg class="comp" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 15V3m0 0L8 7m4-4 4 4M7 10H5v11h14V10h-2"/></svg>', saf = !/CriOS|FxiOS|EdgiOS/.test(navigator.userAgent);
    const como = this.e ? '<button class="gran" id="ya">Instalar</button>' : Tel.ios ? li(`Toca ${comp} <b>Compartir</b>. ${saf ? 'Si no lo ves, está dentro de los tres puntos <b>⋯</b>.' : 'Está al lado de la dirección o en el menú.'}`, 'Baja y escoge <b>Agregar a Inicio</b>. Si no sale, toca primero <b>Ver más</b>.', 'Deja encendido <b>Abrir como app web</b> y toca <b>Agregar</b>.') : Tel.and ? li('Toca los tres puntos <b>⋮</b> de la esquina.', 'Escoge <b>Instalar app</b> o <b>Agregar a la pantalla principal</b>.', 'Toca <b>Instalar</b>.') : '<p class="info">En Chrome o en Edge, toca el icono de instalar que sale en la barra de la dirección.</p>';
    UI.panel(`<h2>Instala Batazo</h2><p class="info">Queda en tu ${Tel.ios || Tel.and ? 'pantalla de inicio' : 'computadora'} como una app, con su icono, y se actualiza solo.</p>${como}${!Tel.ios || !G ? '' : `<p class="nota">${Cuenta.N ? `Si al abrirla no sale tu pelotero, toca «Ya tengo mi pelotero» y entra como <b>${esc(Cuenta.u)}</b>.` : 'Si al abrirla no sale tu pelotero, vuelve aquí y ponle usuario y clave.'}</p>`}<button class="lin" id="vuelve">Volver</button>`, 'abajo'); if (modo === 'menu') camMenu(false);
    if ($('#ya')) $('#ya').onclick = () => { Son.clic(); this.pide(); }; $('#vuelve').onclick = () => { Son.clic(); UI.portada(); };
  },
  async guarda() { // deja lo que ya se bajó listo para abrir sin internet, y bota lo de versiones viejas
    if (this.oc) return; this.oc = true; try {
      const b = location.origin + location.pathname.replace(/[^/]*$/, ''), c = await caches.open('batazo-1'), r = await fetch(b, { cache: 'no-cache' }), t = r.ok ? await r.clone().text() : '', V = t.match(/ v: '(\w+)'/)?.[1], H = JSON.parse(t.match(/ h: (\{[^}]*\})/)?.[1] || 'null'); if (!V || !H) throw Error('sin version');
      const S = new Set([...t.matchAll(/ src="([^"]+\?v=\w+)"/g)].map(m => new URL(m[1], b).href)), va = u => { const [p, v] = u.slice(b.length).split('?v='); return S.has(u) || !/\.js$/.test(p) && (H[p] || V) === v; };
      const baja = async u => { if (await c.match(u)) return; const x = await fetch(u); if (x.status !== 200) throw Error(u); if (/\.js\?/.test(u)) { const h = new Uint8Array(await crypto.subtle.digest('SHA-256', await x.clone().arrayBuffer())); if (Array.from(h.slice(0, 4), n => n.toString(16).padStart(2, '0')).join('') !== u.split('?v=')[1]) throw Error('a medio actualizar ' + u); } if (!await c.match(u)) await c.put(u, x); };
      for (const u of S) await baja(u); await c.put(b, r); // la página nueva entra cuando ya están todos sus archivos
      for (const q of await c.keys()) if (q.url.startsWith(b) && q.url !== b && !va(q.url)) await c.delete(q);
      for (const x of performance.getEntriesByType('resource')) if (x.name.startsWith(b) && x.name.includes('?v=') && va(x.name)) await baja(x.name);
    } catch (x) { console.info('guarda', x?.message); } this.oc = false;
  },
};
if (window.SITIO) {
  if (Tel.ios || Tel.and) { // el gesto de atrás del teléfono, en medio de un partido, abre la pausa en vez de cerrar el juego
    let tr = false; addEventListener('pointerup', () => { if (modo === 'juego' && !tr) { tr = true; try { history.pushState(null, ''); } catch {} } });
    addEventListener('popstate', () => { if (!tr) return; tr = false; if (modo === 'juego' && !$('#hud').hidden && $('#pausa').hidden) $('#sal').click(); });
  }
  if (Tel.ios) addEventListener('focusout', () => setTimeout(() => { if (!/INPUT|TEXTAREA/.test(document.activeElement?.tagName)) scrollTo(0, 0); }, 90)); // el iPhone a veces deja la pantalla corrida cuando se va el teclado
  addEventListener('beforeinstallprompt', e => { e.preventDefault(); Instala.e = e; if (lee('batazo-app')) bota('batazo-app'); if (UI.vista === 'instala') Instala.pasos(); else if (UI.vista === 'portada' && !$('#inst') && !UI.tocado) UI.portada(); });
  addEventListener('appinstalled', () => { Instala.e = null; if (!lee('batazo-app')) Instala.hecho(); });
  if (!Dentro && window.isSecureContext && 'serviceWorker' in navigator) { const va = () => { navigator.serviceWorker.register('sw.js').then(() => navigator.serviceWorker.ready).then(() => setTimeout(() => Instala.guarda(), 9000)).catch(() => {}); }; document.readyState === 'complete' ? va() : addEventListener('load', va); }
}
