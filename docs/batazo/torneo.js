// Torneo del sábado: te apuntas, a las 4 p. m. (hora de RD) se sortean 16 puestos y a las 5 se juegan las llaves en vivo. El campeón se gana un ítem que nadie más tiene.
// No hay servidor. El sorteo y la entrega del premio los hace la acción 'Batazo - torneo del sábado' (.github/batazo/torneo.mjs), que escribe datos/torneo.json.
// Cada jugador deja su ficha firmada en los relevos del juego en línea (inscripción y resultados), y las llaves salen de juntar esas fichas: todos las calculan igual.
const Tor = {
  ED1: Date.parse('2027-01-02T21:00:00Z'), SEMANA: 6048e5, CUPOS: 16, GRACIA: 3 * 6e4, RONDA: 25 * 6e4, ESPERA: 5 * 6e4, INTENTOS: 3,
  RONDAS: ['Octavos', 'Cuartos', 'Semifinal', 'Final'], TIPOS: [['b', 'Bate'], ['g', 'Guante'], ['m', 'Guantillas']],
  ORDEN: [0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15], // así, con menos de 16, los pases quedan repartidos

  /* ---------- Cuándo ---------- */
  sabado: ed => Tor.ED1 + (ed - 1) * Tor.SEMANA, cierra: ed => Tor.sabado(ed) - 36e5, // la inscripción cierra una hora antes
  edicion: t => Math.max(1, Math.ceil((t - Tor.ED1 - 4 * 36e5) / Tor.SEMANA) + 1), // el sábado a las 9 p. m. ya se está apuntando la gente para el otro
  codigo: ed => `SAB${String(ed % 100).padStart(2, '0')}`, // lleva 0 y 1 o letras que no salen en los códigos de sala
  premio(ed) { const [t, n] = this.TIPOS[(ed - 1) % 3], h = (ed * 137.508 + 190) % 360; return { ed, t, n, nombre: `${n} del Sábado #${ed}`, h: Math.round(h) }; },
  tono(ed, l = 45, s = 85) { return `hsl(${this.premio(ed).h}, ${s}%, ${l}%)`; }, // con comas: así lo entiende también el motor 3D

  /* ---------- Lo que llega de fuera se revisa ---------- */
  nombre: n => { const x = String(n || '').replace(/[<>&"`]/g, '').trim().slice(0, 18) || 'El Prospecto'; return typeof decente === 'function' ? decente(x) : x; },
  jugador(x) { return x && /^[0-9a-f]{64}$/.test(x.k || '') ? { k: x.k, n: this.nombre(x.n), e: Math.min(5, Math.max(0, x.e | 0)) } : null; },
  doc(d) { if (!d || d.v !== 1) return null; return { v: 1, ed: Math.max(0, d.ed | 0), inicio: Number(d.inicio) || 0, n: Math.max(0, d.n | 0), L: Array.from({ length: 16 }, (_, i) => this.jugador(d.L?.[i])), campeones: (Array.isArray(d.campeones) ? d.campeones : []).slice(-60).filter(c => c?.ed > 0 && /^[0-9a-f]{64}$/.test(c.k || '')).map(c => ({ ed: c.ed | 0, k: c.k, n: this.nombre(c.n), t: Number(c.t) || 0 })) }; },
  ficha(d, ed) {
    if (!d || d.v !== 1 || d.ed !== ed) return null;
    const r = (Array.isArray(d.r) ? d.r : []).slice(0, 16).filter(x => Array.isArray(x) && /^[1-4]-[0-7]$/.test(x[0]) && /^[0-9a-f]{64}$/.test(x[2] || '')).map(x => [x[0], Math.min(3, Math.max(1, x[1] | 0)), x[2], String(x[3] || '').slice(0, 8), Number(x[4]) || 0]);
    return { v: 1, ed, n: this.nombre(d.n), e: Math.min(5, Math.max(0, d.e | 0)), c: d.c ? 1 : 0, r, j: Array.isArray(d.j) && /^[1-4]-[0-7]$/.test(d.j[0]) ? [d.j[0], d.j[1] | 0, Number(d.j[2]) || 0] : null };
  },

  /* ---------- El sorteo: primero los que confirmaron el sábado ---------- */
  sorteo(F, azar = Math.random) { // F: Map llave -> ficha
    const baraja = L => { for (let i = L.length - 1; i > 0; i--) { const j = Math.floor(azar() * (i + 1)); [L[i], L[j]] = [L[j], L[i]]; } return L; };
    const T = [...F].map(([k, f]) => ({ k, n: f.n, e: f.e, c: f.c })), L = [...baraja(T.filter(x => x.c)), ...baraja(T.filter(x => !x.c))].slice(0, this.CUPOS), S = Array(16).fill(null);
    L.forEach((p, i) => { S[this.ORDEN[i]] = { k: p.k, n: p.n, e: p.e }; }); return { n: T.length, L: S };
  },

  /* ---------- Las llaves: salen de los puestos sorteados y de lo que cada quien firmó ---------- */
  llaves(doc, F, ahora) {
    const M = {}, rep = (p, id, i) => F.get(p.k)?.r.find(x => x[0] === id && x[1] === i), juega = (p, id, i) => { const j = F.get(p.k)?.j; return j && j[0] === id && j[1] === i ? j[2] : 0; };
    for (let r = 1; r <= 4; r++) for (let n = 0; n < 16 >> r; n++) {
      const id = `${r}-${n}`, lado = q => r === 1 ? { p: doc.L[2 * n + q], t: doc.inicio } : (x => x.listo ? { p: x.gana, t: x.t } : null)(M[`${r - 1}-${2 * n + q}`]);
      const A = lado(0), B = lado(1), m = M[id] = { id, r, n, a: A?.p || null, b: B?.p || null, sabea: !!A, sabeb: !!B, gana: null, listo: false, estado: 'espera', i: 1, t: 0, empates: 0 };
      if (!A || !B) continue;
      const desde = m.desde = Math.max(A.t, B.t, doc.inicio), fin = (gana, estado, t = desde) => Object.assign(m, { gana, estado, listo: true, t });
      if (!m.a && !m.b) { fin(null, 'vacio'); continue; }
      if (!m.a || !m.b) { fin(m.a || m.b, 'pase'); continue; }
      const es = k => k === m.a.k ? m.a : k === m.b.k ? m.b : null;
      // no vale lo fechado en el futuro, ni darse por ganador antes de que el cruce pudiera jugarse (o de esperar al rival)
      const val = (x, quien) => x && es(x[2]) && x[4] <= ahora + 2 * 6e4 && (x[2] !== quien.k || x[4] >= desde + (x[3] === 'nollego' ? this.ESPERA : 0) - 6e4) ? x : null;
      m.estado = 'empate';
      for (let i = 1; i <= this.INTENTOS; i++) {
        m.i = i; const ra = val(rep(m.a, id, i), m.a), rb = val(rep(m.b, id, i), m.b);
        if (!ra && !rb) {
          const j = Math.max(juega(m.a, id, i), juega(m.b, id, i));
          if (j && ahora - j < 45 * 6e4) m.estado = 'jugando';
          else if (!doc.demo && ahora > desde + this.RONDA * i) fin(null, 'vacio', desde + this.RONDA * i); // no apareció ninguno de los dos
          else m.estado = 'listo';
          break;
        }
        if (ra && rb) { if (ra[2] === rb[2]) { fin(es(ra[2]), 'hecho', Math.max(ra[4], rb[4])); break; } m.empates = i; if (i === this.INTENTOS) m.estado = 'empate'; continue; } // cada uno dice que ganó: se repite
        const x = ra || rb, mio = ra ? m.a : m.b, otro = ra ? m.b : m.a;
        if (x[2] === otro.k) { fin(otro, 'hecho', x[4]); break; }
        if (ahora - x[4] >= this.GRACIA) fin(mio, x[3] ? 'pase' : 'hecho', x[4] + this.GRACIA); else { m.estado = 'confirmando'; m.va = mio; }
        break;
      }
    }
    return M;
  },
  campeon: M => M['4-0']?.listo ? M['4-0'].gana : null,
  // mi partido pendiente, si me toca jugar
  mio(M, k) { return Object.values(M).find(m => !m.listo && !(m.estado === 'confirmando' && m.va?.k === k) && m.sabea && m.sabeb && m.a && m.b && (m.a.k === k || m.b.k === k)) || null; }, // si ya marcaste que ganaste y se está confirmando, no hay nada que jugar
  sigue(M, k) { return Object.values(M).filter(m => m.a?.k === k || m.b?.k === k).pop() || null; }, // hasta dónde llegué
};
