// Replays the tuned policy (svPolicy) on logged games from the C++ player and compares every move with the logged policy cells.
// usage: node tests/tsurv_policy.js [engine file] [log file]
const fs = require('fs'), path = require('path');
const E = require(path.resolve(process.argv[2] || path.join(__dirname, '..', 'engine_all.js')));
const log = process.argv[3] || path.join(__dirname, '..', '..', 'anti-player', 'results', 'hind_moves_c05all.txt');
let games = 0, moves = 0, bad = 0;
for (const line of fs.readFileSync(log, 'utf8').split('\n')) {
  const p = line.trim().split(/\s+/); if (p.length < 6) continue;
  const dg = p[3], cq = p[5]; const b = new Int8Array(25); games++;
  for (let t = 0; t < 25; t++) {
    const d = +dg[t], nx = t < 24 ? +dg[t + 1] : 0, want = cq.charCodeAt(t) - 97, got = E.svPolicy(b, d, nx); moves++;
    if (got !== want) { bad++; if (bad <= 5) console.log('MISMATCH game', p[0], 'move', t, 'js', got, 'c++', want); }
    b[want] = d;
  }
}
console.log(games + ' games, ' + moves + ' moves, mismatches ' + bad);
