// En el celular el juego va acostado. Si la pantalla se queda parada (con el giro bloqueado, o dentro de TikTok), se dibuja de lado y la persona voltea el teléfono.
const Giro = {
  on: false, esc: false, W: 0, m: null, R: null, q: '', salio: false, mio: false, acomoda: null, // on: dibujado de lado. esc: escribiendo, con el teclado afuera. acomoda: vuelve a medir el juego (juego.js)
  tel: matchMedia('(pointer:coarse)').matches && Math.min(screen.width, screen.height) < 560,
  ini: (() => { try { return JSON.parse(localStorage.getItem('batazo-ajustes'))?.hor; } catch {} })(),
  quiere() { return this.tel && (typeof Ajustes === 'undefined' ? this.ini : Ajustes.hor) !== false; },
  parado() { return this.esc || typeof UI !== 'undefined' && !$('#panel').hidden && ['cuenta', 'mover', 'instala', 'fuera'].includes(UI.vista); }, // lo que se escribe, y los pasos en el menú del navegador, se leen con el teléfono parado
  mide() { if (!this.m) { this.m = document.createElement('div'); this.m.style.cssText = 'position:fixed;inset:0;visibility:hidden;pointer-events:none;z-index:-1'; document.body.prepend(this.m); } return [this.m.clientWidth || innerWidth, this.m.clientHeight || innerHeight]; },
  debe(w, h) { return h > w && this.quiere() && !this.parado(); },
  mira() {
    const E = document.documentElement, [w, h] = this.mide(), on = this.debe(w, h), a = on ? h : w, b = on ? w : h; this.W = w; this.on = on;
    E.classList.toggle('giro', on); E.classList.toggle('tel', this.tel); E.classList.toggle('alta', h > w && !this.parado()); E.style.setProperty('--uw', a / 100 + 'px'); E.style.setProperty('--uh', b / 100 + 'px'); this.reglas(a, b); this.orienta(); if (!on) document.getElementById('voltea')?.remove();
  },
  sigue() { if (this.tel && this.acomoda && this.debe(...this.mide()) !== this.on || this.q && this.q !== this.cual()) this.acomoda?.(); }, // cambió la pantalla del menú
  // Las reglas de tamaño del diseño miran la pantalla del teléfono; dibujado de lado hay que contestarles con el tamaño del juego
  reglas(w, h) {
    if (!this.R) { if (!this.on) return; this.R = []; const junta = L => { for (const r of L) { if (r.media && /width|height|orientation|aspect/.test(r.media.mediaText)) this.R.push([r, r.media.mediaText]); if (r.cssRules) junta(r.cssRules); } }; for (const s of document.styleSheets) try { junta(s.cssRules); } catch {} }
    for (const [r, t] of this.R) { const q = this.on ? this.cumple(t, w, h) ? 'all' : 'not all' : t; if (r.media.mediaText !== q) r.media.mediaText = q; }
  },
  cumple: (t, w, h) => t.split(',').some(c => c.split(/\band\b/).every(f => { const m = f.match(/(min|max)-(width|height|aspect-ratio)\s*:\s*([\d.]+)(?:px)?(?:\s*\/\s*([\d.]+))?/); if (m) { const v = m[2] === 'width' ? w : m[2] === 'height' ? h : w / h, n = m[3] / (m[4] || 1); return m[1] === 'min' ? v >= n : v <= n; } const o = f.match(/orientation\s*:\s*(\w+)/); return !o || (o[1] === 'landscape') === w > h; })),
  // Del dedo en la pantalla al punto en el juego
  x(e) { return this.on ? e.clientY : e.clientX; }, y(e) { return this.on ? this.W - e.clientX : e.clientY; },
  caja(e) { const r = e.getBoundingClientRect(); return this.on ? { left: r.top, right: r.bottom, top: this.W - r.right, bottom: this.W - r.left, width: r.height, height: r.width } : r; },
  // Al abrir: que la persona sepa que tiene que voltearlo
  avisa(seg = 1.9) {
    if (!this.on || document.getElementById('voltea')) return; const d = document.createElement('div'); d.id = 'voltea'; d.innerHTML = '<svg viewBox="0 0 48 48" aria-hidden="true"><rect x="14" y="4" width="20" height="40" rx="4"/><path d="M21 39h6"/></svg><b>Voltea el teléfono</b>'; document.body.append(d); const fue = () => { d.className = 'fue'; setTimeout(() => d.remove(), 380); }; d.onpointerdown = fue; setTimeout(fue, seg * 1000);
  },
  // En Android el navegador deja acostar la pantalla de verdad: instalado siempre, y en la página cuando está a pantalla completa
  cual() { return this.quiere() && !this.parado() ? 'landscape' : 'portrait'; },
  orienta() { if (!window.SITIO || !this.tel || typeof EsApp === 'undefined' || !Tel.and || !(EsApp() || document.fullscreenElement)) { this.q = ''; return; } const q = this.cual(); if (q === this.q) return; this.q = q; try { screen.orientation.lock(q).catch(() => {}); } catch {} },
  async llena() { if (!window.SITIO || !this.quiere() || !Tel.and || Dentro || EsApp() || this.salio || this.parado() || document.fullscreenElement) return; try { await document.documentElement.requestFullscreen({ navigationUI: 'hide' }); this.orienta(); } catch {} },
  iniciar() { // cuando el juego ya está listo
    if (!this.tel) return; const letra = e => e?.tagName === 'INPUT' && !/button|checkbox|radio|range/.test(e.type);
    let alto = 0, tec = false; addEventListener('focusin', e => { if (!letra(e.target) || this.esc) return; this.esc = true; alto = visualViewport?.height || 0; tec = false; if (document.fullscreenElement) { this.mio = true; document.exitFullscreen().catch(() => {}); } this.sigue(); });
    addEventListener('focusout', () => setTimeout(() => { if (this.esc && !letra(document.activeElement)) { this.esc = false; this.sigue(); } }, 220));
    visualViewport?.addEventListener('resize', () => { if (!this.esc) return; const h = visualViewport.height; if (h < alto * .8) tec = true; else if (tec && h > alto * .92) document.activeElement?.blur?.(); }); // cerró el teclado: ya terminó
    addEventListener('keydown', e => { if (e.key === 'Enter' && letra(e.target) && !e.target.closest('form')) setTimeout(() => e.target.blur(), 0); });
    addEventListener('click', e => { if (e.target.closest?.('.gran:not(a):not(#comparte):not(#lleva)') && !e.target.closest('form')) this.llena(); }, true); // compartir e instalar gastan el toque en lo suyo
    document.addEventListener('fullscreenchange', () => { if (document.fullscreenElement) return; this.q = ''; if (!this.mio) this.salio = true; this.mio = false; }); // si la persona se sale, no se le vuelve a poner
    this.orienta(); $('#gir').onclick = () => { Son.abrir(); Son.clic(); this.pon(Ajustes.hor === false); };
  },
  pon(si) { Ajustes.hor = si; pon('batazo-ajustes', Ajustes); this.acomoda(); if (si) this.avisa(1.5); $('#gir').setAttribute('aria-label', si ? 'Poner el juego vertical' : 'Poner el juego horizontal'); },
};
Giro.mira(); Giro.avisa();
