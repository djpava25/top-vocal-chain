// Emblemas inventados para cada equipo: una silueta, un fondo y sus tres letras, con sus colores.
const Esc = {};
{
  const W = 256, H = 282, lienzos = {}, urls = {}, c = W / 2;
  const mez = (a, b, k) => '#' + new THREE.Color(a).lerp(new THREE.Color(b), k).getHexString(), cla = q => { const k = new THREE.Color(q); return k.r * .2126 + k.g * .7152 + k.b * .0722; };
  const forma = (x, t, m) => { // t: silueta, m: cuánto se mete hacia adentro
    x.beginPath(); if (t === 0) { const l = 12 + m, r = W - l, a = 30 + m * .72, b = H - 6 - m * 1.22; x.moveTo(c, 6 + m * 1.05); x.bezierCurveTo(c + 32, a - 4, r - 38, a, r, a); x.lineTo(r, 138); x.bezierCurveTo(r, 204, c + 62, b - 24, c, b); x.bezierCurveTo(c - 62, b - 24, l, 204, l, 138); x.lineTo(l, a); x.bezierCurveTo(l + 38, a, c - 32, a - 4, c, 6 + m * 1.05); }
    else if (t === 1) x.arc(c, H / 2, 124 - m, 0, 7);
    else if (t === 2) { const k = 1 - m / 121; [[0, -1], [.93, -.55], [.93, .55], [0, 1], [-.93, .55], [-.93, -.55]].forEach(([p, q], i) => x[i ? 'lineTo' : 'moveTo'](c + p * 130 * k, H / 2 + q * 137 * k)); }
    else { const l = 14 + m, r = W - l, a = 16 + m, b = H - 6 - m * 1.4; x.moveTo(l, a + 22); x.lineTo(l + 26, a); x.lineTo(r - 26, a); x.lineTo(r, a + 22); x.lineTo(r, 158 - m * .1); x.lineTo(c, b); x.lineTo(l, 158 - m * .1); }
    x.closePath(); };
  const bola = (x, X, Y, r, f, li, an) => { x.save(); x.translate(X, Y); x.fillStyle = f; x.beginPath(); x.arc(0, 0, r, 0, 7); x.fill(); x.clip(); x.strokeStyle = li; x.lineWidth = an; x.beginPath(); x.moveTo(-r, 0); x.lineTo(r, 0); x.moveTo(0, -r); x.lineTo(0, r); x.stroke(); for (const s of [-1, 1]) { x.beginPath(); x.arc(s * r * 1.34, 0, r * .98, 0, 7); x.stroke(); } x.restore(); };
  const estre = (x, X, Y, r, f) => { x.fillStyle = f; x.beginPath(); for (let i = 0; i < 10; i++) { const a = -Math.PI / 2 + i * Math.PI / 5, q = i % 2 ? r * .42 : r; x[i ? 'lineTo' : 'moveTo'](X + Math.cos(a) * q, Y + Math.sin(a) * q); } x.fill(); };
  const FO = { tbs: [0, 3], lnb: [1, 2], may: [2, 1], barrio: [3] };
  Esc.lienzo = e => lienzos[e.id] ||= (() => {
    const q = document.createElement('canvas'); q.width = W; q.height = H; const x = q.getContext('2d'), r = semilla('esc' + e.id), S = FO[e.liga] || [0], t = S[Math.floor(r() * S.length)], p = Math.floor(r() * 4), a = e.c1, b = cla(e.c2) < .035 ? '#f3efe4' : e.c2, osc = '#0b0a0d', gr = (k0, k1) => { const g = x.createLinearGradient(0, 0, 0, H); g.addColorStop(0, k0); g.addColorStop(1, k1); return g; };
    forma(x, t, 0); x.fillStyle = osc; x.fill(); forma(x, t, 7); x.fillStyle = gr(mez(b, '#ffffff', .30), mez(b, '#000000', .30)); x.fill(); forma(x, t, 17); x.fillStyle = osc; x.fill(); forma(x, t, 21); x.fillStyle = gr(mez(a, '#ffffff', .12), mez(a, '#000000', .42)); x.fill();
    x.save(); x.clip(); const s = mez(a, '#000000', .38), cl = mez(a, '#ffffff', .16);
    if (p === 0) for (let i = 0; i < 18; i++) { x.fillStyle = i % 2 ? s : cl; x.globalAlpha = .55; x.beginPath(); x.moveTo(c, H * .80); const u = Math.PI + i * Math.PI / 18, v = u + Math.PI / 18; x.lineTo(c + Math.cos(u) * 320, H * .80 + Math.sin(u) * 320); x.lineTo(c + Math.cos(v) * 320, H * .80 + Math.sin(v) * 320); x.fill(); }
    else if (p === 1) for (let i = -1; i < 7; i++) { x.fillStyle = s; x.globalAlpha = .6; x.beginPath(); x.moveTo(i * 52, H); x.lineTo(i * 52 + 26, H); x.lineTo(i * 52 + 116, 0); x.lineTo(i * 52 + 90, 0); x.fill(); }
    else if (p === 2) for (let i = 0; i < 6; i++) { x.fillStyle = s; x.globalAlpha = .55; x.beginPath(); const y = 34 + i * 46; x.moveTo(0, y + 60); x.lineTo(c, y); x.lineTo(W, y + 60); x.lineTo(W, y + 82); x.lineTo(c, y + 22); x.lineTo(0, y + 82); x.fill(); }
    else { x.fillStyle = s; x.globalAlpha = .6; x.fillRect(c, 0, c, H); }
    x.globalAlpha = 1; bola(x, c, H * (t === 1 ? .905 : .875), t === 1 ? 74 : 78, '#e56a26', '#1d0c04', 6); x.lineWidth = 7; x.strokeStyle = osc; x.beginPath(); x.arc(c, H * (t === 1 ? .905 : .875), t === 1 ? 74 : 78, 0, 7); x.stroke();
    for (const k of t === 2 ? [0] : [-1, 0, 1]) estre(x, c + k * 34, (t === 1 ? 52 : t === 2 ? 54 : 62) + Math.abs(k) * (t === 1 ? 7 : t === 0 ? 3 : 0), k ? 10 : 14, b); x.restore();
    // las letras, grandes y con borde para que se lean chiquitas
    x.font = '108px "Anton",sans-serif'; x.textAlign = 'center'; x.textBaseline = 'alphabetic'; x.lineJoin = 'round'; const m = t === 2 ? 186 : 194, Y = H * (t === 1 ? .615 : .59); x.strokeStyle = osc; x.lineWidth = 17; x.strokeText(e.ab, c, Y, m); x.fillStyle = gr('#ffffff', '#e4dccb'); x.fillText(e.ab, c, Y, m);
    x.save(); forma(x, t, 21); x.clip(); const g = x.createLinearGradient(0, 0, W * .8, H * .8); g.addColorStop(0, 'rgba(255,255,255,.22)'); g.addColorStop(.46, 'rgba(255,255,255,.05)'); g.addColorStop(.47, 'rgba(255,255,255,0)'); x.fillStyle = g; x.fillRect(0, 0, W, H); x.restore(); return q; })();
  Esc.url = e => urls[e.id] ||= Esc.lienzo(e).toDataURL('image/png');
  Esc.html = (e, k = '') => `<img class="esc ${k}" src="${Esc.url(e)}" alt="" draggable="false">`;
}
