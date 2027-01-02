// Bateador ambidiestro: a la zurda contra un pitcher derecho y a la derecha contra un zurdo.
// En el pelotero se guarda amb: 1 junto con zurdo: 1, que es su lado de siempre: en el menú, en los duelos en línea
// (ahí todos los pitchers son derechos) y en una versión del juego que todavía no conozca esto.
// Solo cambia de qué lado se para. Ni el tiempo ni la fuerza dependen del lado.
const Ambi = {
  L: [['d', 'A la derecha'], ['z', 'A la zurda'], ['a', 'Ambidiestro']],
  cual: y => y?.amb ? 'a' : y?.zurdo ? 'z' : 'd',
  pon(y, k) { y.zurdo = k === 'd' ? 0 : 1; y.amb = k === 'a' ? 1 : 0; },
  copia: y => y?.amb ? { amb: 1, zurdo: 1 } : {},

  // de qué lado se para ahora: 1 a la zurda. pit.ajeno lo lleva solo el pitcher rival de un partido de tu carrera
  lado: y => y?.amb ? pit?.ajeno && pit.zurdo ? 0 : 1 : y?.zurdo ? 1 : 0,

  // ¿El pitcher rival de este partido es zurdo? Uno de cada tres, y solo si bateas de los dos lados: a los demás no les cambia nada.
  // Se decide una vez por partido, para que al volver a entrar siga siendo el mismo
  zurdo(m) {
    if (!m || !G?.yo?.amb) return 0;
    if (m.pz === undefined) { const n = (G.carrera?.jj | 0) + (m.fase && m.fase !== 'reg' ? m.riv | 0 : 0), b = n / 3 | 0; m.pz = n % 3 === (b * 7 + (G.temp | 0) * 5 + (G.eq | 0)) % 3 ? 1 : 0; }
    return m.pz;
  },
  dice: () => !G?.yo?.amb || !pit?.ajeno ? '' : `<p class="nota">${pit.zurdo ? 'El pitcher es zurdo: bateas a la derecha.' : 'El pitcher es derecho: bateas a la zurda.'}</p>`,

  /* ---------- En el menú ---------- */
  editor(y) { const k = this.cual(y); return `<div class="campo alto"><span>Batea</span><div class="chips">${this.L.map(([v, t]) => `<button class="chip" data-lb="${v}" aria-pressed="${v === k}" aria-label="Batea: ${t}">${t}</button>`).join('')}</div><p class="nota" id="lbn"${k === 'a' ? '' : ' hidden'}>A la zurda contra un pitcher derecho y a la derecha contra un zurdo. En línea bateas a la zurda.</p></div>`; },
  ata(y, f) { $$('[data-lb]').forEach(x => x.onclick = () => { this.pon(y, x.dataset.lb); $$('[data-lb]').forEach(q => q.setAttribute('aria-pressed', q === x)); $('#lbn').hidden = !y.amb; f(ensayaBate); }); },
  // el ensayo lo enseña de un lado y después del otro
  voltea(y, e) { const z = yo.zurdo ? 0 : 1; Perreo.deja?.(); yo.quitar(); yo = heroe({ ...y, amb: 0, zurdo: z }, e, true); yo.puno = [1, 1]; Mo.S.add(yo.g); ponMenu(); ensayaBate(y, e); },
};
