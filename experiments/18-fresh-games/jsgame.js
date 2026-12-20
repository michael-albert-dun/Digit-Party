// Plays whole games with the browser advisor's engine (advisor-gui/engine.js + opening book), as the userscript would, and prints "id naive score".
// Usage: node jsgame.js <book_data.txt> <first id> <last id>      (env DP_JS_MAXMS = per-move time cap in ms, default 12000, as in the userscript)
const fs = require('fs'), path = require('path');
const bookFile = process.argv[2], g0 = +process.argv[3], g1 = +process.argv[4];
const maxMs = +(process.env.DP_JS_MAXMS || 12000);
const src = fs.readFileSync(path.join(__dirname, '..', '..', 'advisor-gui', 'engine.js'), 'utf8').replace('/*BOOKDATA*/', fs.readFileSync(bookFile, 'utf8').trim());
const E = new Function(src + ';return {solve, gainAt};')();
// same game generator as src/sim.cpp mkseq (xorshift64, seed 5000000+id)
const M = (1n << 64n) - 1n;
function mkseq(id) { let rs = (BigInt(5000000 + id) * 0x9E3779B97F4A7C15n + 12345n) & M; const rnd = () => { rs ^= (rs << 13n) & M; rs ^= rs >> 7n; rs ^= (rs << 17n) & M; return rs; }; for (let i = 0; i < 10; i++) rnd(); const s = []; for (let i = 0; i < 25; i++) s.push(Number(rnd() % 9n) + 1); return s; }
const EK = [0,0,1,3,6,8,11,14,17,20,23,26,30,33,36,39,43,46,49,53,56,60,63,66,69,72];
function naive(seq) { const c = new Array(10).fill(0); seq.forEach(d => c[d]++); let o = 0; for (let d = 1; d <= 9; d++) o += d * EK[c[d]]; return o; }
(async () => {
  for (let g = g0; g < g1; g++) {
    const seq = mkseq(g), board = new Array(25).fill(0); let score = 0;
    for (let t = 0; t < 25; t++) {
      const cur = seq[t], nxt = t < 24 ? seq[t + 1] : 0; let last = null;
      await E.solve(board.slice(), cur, nxt, (p) => { if (p && p.Q) last = p; }, () => false, { maxMs });
      let best = -1; for (let c = 0; c < 25; c++) if (!board[c] && last.Q[c] > -1e8 && (best < 0 || last.Q[c] > last.Q[best])) best = c;
      score += E.gainAt(board, best, cur); board[best] = cur;
    }
    console.log(g, naive(seq), score);
  }
})();
