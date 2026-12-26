// Plays whole games with the JS survival advisor on boards taken from a C++ game log and compares the outcome with the C++ corner-bonus hindsight player on the same boards.
// usage: node tests/tsurv_games.js first last [log file] [engine file]    (first/last = index into the log file, 0-based)
const fs = require('fs'), path = require('path');
const E = require(path.resolve(process.argv[5] || path.join(__dirname, '..', 'engine_all.js')));
const lo = +process.argv[2], hi = +process.argv[3];
const log = process.argv[4] || path.join(__dirname, '..', '..', 'anti-player', 'results', 'hind_moves_c05all.txt');
const lines = fs.readFileSync(log, 'utf8').split('\n').filter(l => l.trim()).slice(lo, hi + 1);
(async () => {
  let n = 0, jsZero = 0, cZero = 0, disc1 = 0, disc2 = 0, ms = 0;
  for (const line of lines) {
    const p = line.trim().split(/\s+/), dg = p[3], cSurv = +p[2]; const b = new Int8Array(25); let surv = 25; const t0 = Date.now();
    for (let t = 0; t < 25; t++) {
      const d = +dg[t], nx = t < 24 ? +dg[t + 1] : 0; let res = null;
      await E.solveSurvive(Array.from(b), d, nx, r => { res = r; }, null, {});
      let c = res.mode === 'policy' ? res.Q.indexOf(Math.max(...res.Q)) : E.svChoose(res.Q, res.policy);
      for (const j of E.NB[c]) if (b[j] === d && surv === 25) surv = t;
      b[c] = d;
    }
    ms += Date.now() - t0; n++; jsZero += surv === 25; cZero += cSurv === 25; if (surv === 25 && cSurv < 25) disc1++; if (surv < 25 && cSurv === 25) disc2++;
  }
  console.log(`${n} games: JS zero ${jsZero}, C++ zero ${cZero}; JS zero & C++ failed ${disc1}, JS failed & C++ zero ${disc2}; ${(ms / n / 1000).toFixed(1)} s per game`);
})();
