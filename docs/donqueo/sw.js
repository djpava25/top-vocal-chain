// El juego instalado: abre rápido, y también sin internet con lo que ya se bajó. La página se pide nueva cada vez, así que se actualiza sola.
const CAJA = 'donqueo-1', AQUI = new URL('./', self.location).href, sinQ = u => u.split(/[?#]/)[0];
self.addEventListener('install', () => self.skipWaiting());
self.addEventListener('activate', e => e.waitUntil((async () => { for (const k of await caches.keys()) if (k.startsWith('donqueo-') && k !== CAJA) await caches.delete(k); await self.clients.claim(); })()));
self.addEventListener('fetch', e => {
  const r = e.request, u = r.url; if (r.method !== 'GET' || r.headers.has('range')) return;
  if (r.mode === 'navigate') { if (sinQ(u) === AQUI || sinQ(u) === AQUI + 'index.html') e.respondWith(pagina()); }
  else if (u.startsWith(AQUI) && /\?v=\w+$/.test(u)) e.respondWith(fijo(e, r, u));
  else if (/^https:\/\/fonts\.(googleapis|gstatic)\.com\//.test(u)) e.respondWith(letra(e, r, u));
});
async function pagina() { // primero la de internet; si no hay señal o tarda mucho, la última que quedó completa (la guarda el juego, en instala.js)
  const red = fetch(AQUI, { cache: 'no-cache' }).then(r => { if (!r.ok) throw Error(r.status); return r; }), vieja = await (await caches.open(CAJA)).match(AQUI); if (!vieja) return red;
  return Promise.race([red, new Promise(r => setTimeout(() => r(vieja), 5000))]).catch(() => vieja);
}
// La versión de un .js sale de su contenido: si no coincide (la página se estaba actualizando), se usa pero no se guarda
const suyo = async (r, u) => !/\.(js|css)\?v=/.test(u) || Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', await r.arrayBuffer())).slice(0, 4), x => x.toString(16).padStart(2, '0')).join('') === u.split('?v=')[1];
async function fijo(e, r, u) { // cada archivo lleva su versión en el nombre: si ya está, no se baja más
  const c = await caches.open(CAJA), v = await c.match(u); if (v) return v; const n = await fetch(r);
  if (n.status === 200 && n.type === 'basic') { const k = n.clone(), z = n.clone(); e.waitUntil(suyo(z, u).then(si => si && c.put(u, k)).catch(() => {})); } return n;
}
async function letra(e, r, u) { const c = await caches.open(CAJA), v = await c.match(u); if (v) return v; try { const n = await fetch(u, { mode: 'cors', credentials: 'omit' }); if (n.ok) e.waitUntil(c.put(u, n.clone()).catch(() => {})); return n; } catch { return fetch(r); } }
