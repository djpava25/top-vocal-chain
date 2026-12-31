// Batazo: entrega los premios del ranked cuando cierra la temporada.
// Lee la tabla con el mismo código del juego (red.js y ranked.js), comprueba las firmas, y anota a los ganadores en datos/premios.json. Lo que ya se entregó no se toca nunca más.
// node premios.mjs <carpeta del juego> [--mira]    --mira: enseña cómo va la tabla y no escribe nada
import fs from 'node:fs';
import vm from 'node:vm';

const D = process.argv[2] || 'docs/batazo', MIRA = process.argv.includes('--mira'), lee = f => fs.readFileSync(`${D}/${f}`, 'utf8'), AHORA = () => +process.env.BATAZO_AHORA || Date.now();
if (typeof WebSocket === 'undefined') throw Error('hace falta Node 22');
Object.assign(globalThis, { window: globalThis, document: { hidden: false, addEventListener() {} }, addEventListener() {}, UI: {}, Cuenta: { df: 0 }, lin: () => ({}), guardaLin() {} });
if (process.env.BATAZO_NUBE) globalThis.BATAZO_NUBE = process.env.BATAZO_NUBE.split(','); // para probar con relevos de mentira
const duelo = lee('duelo.js'), linea = ini => { const l = duelo.split('\n').find(x => x.startsWith(ini)); if (!l) throw Error('duelo.js cambió: no encuentro ' + ini); return l; }, zap = lee('spikes.js').match(/P: (\[[\d, ]+\]), TP: (\d+)/);
if (!zap) throw Error('spikes.js cambió: no encuentro los premios');
vm.runInThisContext(`const clamp = (v, a = 0, b = 1) => Math.max(a, Math.min(b, v));\n${linea('const clon = ')}\n${linea('const FEAS = ')}\n${linea('const decente = ')}`);
// La lista de equipos (dominicanos y venezolanos): la tabla la usa para saber de cuál es cada quien
const trozo = (f, ini) => { const s = lee(f), a = s.indexOf(ini), b = s.indexOf(f === 'reglas.js' ? '\n];' : '\n);', a); if (a < 0 || b < 0) throw Error(f + ' cambió: no encuentro ' + ini); return s.slice(a, b + 3); };
vm.runInThisContext(trozo('reglas.js', 'const EQ = [') + '\n' + trozo('venezuela.js', 'EQ.push('));
vm.runInThisContext(lee('red.js') + ';globalThis.Red = Red;'); vm.runInThisContext(lee('ranked.js') + ';globalThis.Rk = Rk;');

const P = JSON.parse(zap[1]), TP = +zap[2], F_ = `${D}/datos/premios.json`, H = JSON.parse(fs.readFileSync(F_, 'utf8')), T = (H.T | 0) + 1, fecha = t => new Date(t - 144e5).toISOString().slice(0, 16).replace('T', ' ');
const sal = (t, c = 0) => { console.log(t); setTimeout(() => process.exit(c), 200); };
const fila = (x, i) => `${String(i + 1).padStart(3)}  ${x.n.padEnd(18)} ${String(x.p).padStart(5)} puntos  ${x.g}-${x.l}  ${x.k.slice(0, 12)}`;
async function mira(n) { const L = await Rk.final(T, n); console.log(`Temporada ${T}: ${L.length} en la tabla`); L.slice(0, 12).forEach((x, i) => console.log(fila(x, i))); return L; }

async function va() {
  if (T > TP) return sal(`Los premios de la temporada ${TP} ya se entregaron.`);
  if (MIRA) { await mira(3); return sal(`La temporada ${T} cierra el ${fecha(Rk.fin(T))}, hora de RD.`); }
  if (AHORA() < Rk.fin(T) + 3 * 6e4) return sal(`La temporada ${T} no ha cerrado: cierra el ${fecha(Rk.fin(T))}, hora de RD.`);
  let L = await mira(6), antes = ''; // dos lecturas seguidas tienen que dar los mismos siete
  for (let i = 0; i < 5; i++) { const q = L.slice(0, 7).map(x => x.k + x.p).join(); if (q && q === antes) break; if (i === 4) return sal('Las lecturas no coinciden. Se prueba otra vez más tarde.', 1); antes = q; await new Promise(r => setTimeout(r, process.env.BATAZO_NUBE ? 200 : 15000)); L = await mira(6); }
  const dados = new Set(H.L.map(x => x.z)), quedan = P.filter(z => !dados.has(z)), N = L.slice(0, quedan.length).map((x, i) => ({ z: quedan[i], T, p: i + 1, k: x.k, n: x.n, e: x.q, pts: x.p, g: x.g, l: x.l }));
  fs.writeFileSync(F_, JSON.stringify({ v: 1, T, L: [...H.L, ...N] }, null, 1) + '\n'); if (process.env.BATAZO_ACTA) fs.writeFileSync(process.env.BATAZO_ACTA.replace('%', T), JSON.stringify({ T, cierre: new Date(Rk.fin(T)).toISOString(), tabla: L.slice(0, 50).map(x => ({ k: x.k, n: x.n, p: x.p, g: x.g, l: x.l, t: x.t })) }, null, 1) + '\n');
  sal(`Entregados: ${N.map(x => `#${x.p} ${x.n}`).join(', ')}`);
}
va().catch(e => sal(String(e?.stack || e), 1));
