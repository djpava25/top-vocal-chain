// Batazo: el torneo del sábado. A las 4 p. m. (RD) sortea las llaves y, cuando hay campeón, anota su premio en datos/torneo.json.
// Lee las fichas con el mismo código del juego (red.js y torneo.js). Un premio ya entregado no se toca nunca más.
// node torneo.mjs <carpeta del juego> [--mira]    --mira: enseña cómo va y no escribe nada
import fs from 'node:fs';
import vm from 'node:vm';
import crypto_ from 'node:crypto';

const D = process.argv[2] || 'docs/batazo', MIRA = process.argv.includes('--mira'), lee = f => fs.readFileSync(`${D}/${f}`, 'utf8'), AHORA = () => +process.env.BATAZO_AHORA || Date.now();
if (typeof WebSocket === 'undefined') throw Error('hace falta Node 22');
Object.assign(globalThis, { window: globalThis, document: { hidden: false, addEventListener() {} }, addEventListener() {} });
if (process.env.BATAZO_NUBE) globalThis.BATAZO_NUBE = process.env.BATAZO_NUBE.split(','); // para probar con relevos de mentira
const duelo = lee('duelo.js'), linea = ini => { const l = duelo.split('\n').find(x => x.startsWith(ini)); if (!l) throw Error('duelo.js cambió: no encuentro ' + ini); return l; };
vm.runInThisContext(`const clamp = (v, a = 0, b = 1) => Math.max(a, Math.min(b, v));\n${linea('const FEAS = ')}\n${linea('const decente = ')}`);
vm.runInThisContext(lee('red.js') + ';globalThis.Red = Red;'); vm.runInThisContext(lee('torneo.js') + ';globalThis.Tor = Tor;');

const F_ = `${D}/datos/torneo.json`, fecha = t => new Date(t - 144e5).toISOString().slice(0, 16).replace('T', ' ');
const sal = (t, c = 0) => { console.log(t); setTimeout(() => process.exit(c), 200); };
const pausa = () => new Promise(r => setTimeout(r, process.env.BATAZO_NUBE ? 200 : 8000));

// Las fichas de una edición: se le pregunta varias veces a los relevos y se junta todo, con la firma comprobada
async function fichas(ed, veces = 4) {
  const M = new Map(); let bien = 0;
  for (let i = 0; i < veces; i++) { try { for (const x of await Red.fichas('tor' + ed, 6, 3e4, true)) { const f = Tor.ficha(x.d, ed); if (f && !(M.get(x.k)?.t >= x.t) && await Red.legitima(x.e)) M.set(x.k, { ...f, t: x.t }); } bien++; } catch (e) { console.log('lectura fallida', e.message); } if (i < veces - 1) await pausa(); }
  if (!bien) throw Error('sin conexión');
  return M;
}
const escribe = d => fs.writeFileSync(F_, JSON.stringify(d, null, 1) + '\n');

async function va() {
  const doc = Tor.doc(JSON.parse(fs.readFileSync(F_, 'utf8'))), ahora = AHORA(), hechos = [];
  if (!doc) throw Error('datos/torneo.json está dañado');
  // 1) el campeón de las llaves que ya están sorteadas
  if (doc.ed && !doc.campeones.some(c => c.ed === doc.ed) && doc.L.some(Boolean) && ahora > doc.inicio + 20 * 6e4) {
    const M = Tor.llaves(doc, await fichas(doc.ed), ahora), c = Tor.campeon(M);
    for (const m of Object.values(M)) if (m.a || m.b) console.log(`${m.id.padEnd(4)} ${(m.a?.n || '—').padEnd(18)} contra ${(m.b?.n || '—').padEnd(18)} ${m.listo ? 'pasa ' + (m.gana?.n || 'nadie') : m.estado}`);
    if (c) { if (!MIRA) { doc.campeones.push({ ed: doc.ed, k: c.k, n: c.n, t: ahora }); escribe(doc); } hechos.push(`Campeón del sábado #${doc.ed}: ${c.n} (${Tor.premio(doc.ed).nombre})`); }
    else console.log('Todavía no hay campeón.');
  }
  // 2) el sorteo de este sábado
  const ed = Tor.edicion(ahora);
  if (MIRA) { const F = await fichas(ed, 2); console.log(`Sábado #${ed} (${fecha(Tor.sabado(ed))}, hora de RD): ${F.size} apuntados`); }
  else if (doc.ed < ed && ahora >= Tor.cierra(ed) && ahora < Tor.sabado(ed) + 2 * 36e5) {
    const S = Tor.sorteo(await fichas(ed), () => crypto_.randomInt(0, 2 ** 40) / 2 ** 40), inicio = Math.max(Tor.sabado(ed), ahora + 10 * 6e4);
    escribe({ v: 1, ed, inicio, n: S.n, L: S.n >= 2 ? S.L : Array(16).fill(null), campeones: doc.campeones });
    hechos.push(S.n >= 2 ? `Sorteadas las llaves del sábado #${ed}: ${Math.min(16, S.n)} de ${S.n}` : `Sábado #${ed}: no hubo suficientes apuntados (${S.n})`);
  }
  sal(hechos.join('\n') || 'Nada que hacer.');
}
va().catch(e => sal(String(e?.stack || e), 1));
