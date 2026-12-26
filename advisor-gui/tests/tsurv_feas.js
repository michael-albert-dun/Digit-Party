// Checks svFeasible (JS) against the C++ hindsight.h on cases made by anti-player/test_feas_dump.cpp.  usage: node tests/tsurv_feas.js cases.txt [engine file]
const fs = require('fs'), path = require('path');
const E = require(path.resolve(process.argv[3] || path.join(__dirname, '..', 'engine_all.js')));
let n = 0, bad = 0, capped = 0, ms = 0;
for (const line of fs.readFileSync(process.argv[2], 'utf8').split('\n')) {
  const p = line.trim().split(/\s+/); if (p.length < 4) continue;
  const b = Int8Array.from(p[0], ch => +ch), dg = Int8Array.from(p[1], ch => +ch), want = +p[2], nodes = +p[3];
  const t0 = process.hrtime.bigint(); E.svPrep(b); const got = E.svFeasible(dg, dg.length) ? 1 : 0; ms += Number(process.hrtime.bigint() - t0) / 1e6; n++;
  if (got !== want) { if (nodes > 150000) capped++; else { bad++; if (bad < 5) console.log('MISMATCH', line, 'js', got); } }
}
console.log(n + ' cases, mismatches ' + bad + ', differing only where the C++ node cap was nearly reached: ' + capped + ', mean ' + (1000 * ms / n).toFixed(1) + ' us per case');
