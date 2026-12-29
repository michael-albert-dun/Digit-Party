// ---- Difference Digit Party engine (5x5, digits 1..9, an adjacent pair (a,b) scores |a-b|) ----
// Placing d on a cell scores the sum of |d - v| over its already-placed 8-neighbours v.
// Exact expectimax for <= EXACT_E empties, rollouts with a rule as continuation otherwise.
const NB = [], CLS = [];
for (let r = 0; r < 5; r++) for (let c = 0; c < 5; c++) {
  const i = r * 5 + c, nb = [];
  for (let dr = -1; dr <= 1; dr++) for (let dc = -1; dc <= 1; dc++) {
    if (!dr && !dc) continue;
    const rr = r + dr, cc = c + dc;
    if (rr < 0 || rr > 4 || cc < 0 || cc > 4) continue;
    nb.push(rr * 5 + cc);
  }
  NB.push(nb);
  const er = (r === 0 || r === 4), ec = (c === 0 || c === 4);
  CLS.push(er && ec ? 0 : (er || ec) ? 1 : 2);
}
const NBSET = new Uint8Array(625); for (let i = 0; i < 25; i++) for (const j of NB[i]) NBSET[i * 25 + j] = 1;
const EXACT_E = 6;
function gainAt(b, c, d) { let s = 0; const nb = NB[c]; for (let k = 0; k < nb.length; k++) { const v = b[nb[k]]; if (v) s += v > d ? v - d : d - v; } return s; }
function emptyCount(b) { let e = 0; for (let c = 0; c < 25; c++) if (!b[c]) e++; return e; }
// AVG[d]: expected |x - d| for a uniform random digit x: what an empty neighbour of a d is worth, roughly, once it is filled
const AVG = [0]; for (let d = 1; d <= 9; d++) { let s = 0; for (let x = 1; x <= 9; x++) s += Math.abs(x - d); AVG.push(s / 9); }
let MU = /*MU*/1.0;
// ---- continuation rule: the 55-number rule fitted in dp/difference (params/fit_r4.txt, mean 277.1 on 4000 held-out games) ----
// score(cell) = gain now + A[d][class] + B[d]*(empty neighbours) + H1[d]*sum_e max_x gain'(e,x) + H2[d]*sum_e (max_x gain'(e,x) - max_x gain(e,x))
//               + WN * (best score the next digit could get anywhere after this placement)
// where gain'(e,x) is gain(e,x) after the digit has been put on the cell. Layout: A 0..26 [(d-1)*3+class], B 27..35, H1 36..44, WN 45, H2 46..54.
const RP = [9.28534, 4.18923, -1.75909, 5.71427, 0.79239, -7.11005, 12.50908, 8.84607, -1.60105, 4.23679, -2.14196, -13.40047, 7.90376, -0.02933, -11.60647, -2.40861, -9.52072, -20.71854, 8.44698, 3.41717, -7.06000, 10.50512, 5.10241, -2.98157, 8.32300, 3.17396, -3.88269, 1.86809, 2.72463, 0.60452, 0.39620, 11.18745, -0.14902, 0.91660, 2.25022, 2.80062, 0.03942, 0.00856, 0.03159, 0.01606, -0.02455, 0.04049, 0.02547, 0.02836, 0.02649, 0.27000, 0.21943, 0.09749, 0.30448, 0.39988, -2.05626, 0.36488, 0.25650, 0.09830, 0.13390];
const GG = new Int32Array(25 * 10), GM = new Int32Array(25);
function rule(b, d, nxt) {
  for (let c = 0; c < 25; c++) if (!b[c]) { let m = 0; for (let x = 1; x <= 9; x++) { const g = gainAt(b, c, x); GG[c * 10 + x] = g; if (g > m) m = g; } GM[c] = m; }
  let best = -1, bs = -1e18;
  for (let c = 0; c < 25; c++) if (!b[c]) {
    let emp = 0, h1 = 0, h2 = 0; const nb = NB[c];
    for (let k = 0; k < nb.length; k++) {
      const e = nb[k]; if (b[e]) continue; emp++;
      let m = 0; for (let x = 1; x <= 9; x++) { const g = GG[e * 10 + x] + (x > d ? x - d : d - x); if (g > m) m = g; }
      h1 += m; h2 += m - GM[e];
    }
    let s = GG[c * 10 + d] + RP[(d - 1) * 3 + CLS[c]] + RP[27 + d - 1] * emp + RP[36 + d - 1] * h1 + RP[46 + d - 1] * h2;
    if (nxt && RP[45] !== 0) {
      let nbst = 0;
      for (let e = 0; e < 25; e++) if (!b[e] && e !== c) { let g = GG[e * 10 + nxt]; if (NBSET[c * 25 + e]) g += nxt > d ? nxt - d : d - nxt; if (g > nbst) nbst = g; }
      s += RP[45] * nbst;
    }
    if (s > bs) { bs = s; best = c; }
  }
  return best;
}
function compMove(b, e, d, nxt) {
  if (e === 1) { for (let c = 0; c < 25; c++) if (!b[c]) return c; }
  return rule(b, d, nxt);
}
// ---- exact solver ----
function canon(b) {   // a filled cell with no empty neighbour can never matter again
  const adj = new Uint8Array(25);
  for (let c = 0; c < 25; c++) if (!b[c]) for (const n of NB[c]) adj[n] = 1;
  for (let c = 0; c < 25; c++) if (b[c] && !adj[c]) b[c] = 10;
}
let memo = new Map();
function key(b, cur, nxt) {
  let lo = 0, hi = 0;
  for (let c = 0; c < 13; c++) lo = lo * 11 + b[c];
  for (let c = 13; c < 25; c++) hi = hi * 11 + b[c];
  return lo + '|' + (hi * 100 + cur * 10 + nxt);
}
function Vopt(b, cur, nxt, Q) {
  const e = emptyCount(b);
  let k = null;
  if (!Q) { k = key(b, cur, nxt); const m = memo.get(k); if (m !== undefined) return m; }
  let best = -1e18;
  if (Q) for (let c = 0; c < 25; c++) Q[c] = -1e9;
  for (let c = 0; c < 25; c++) if (!b[c]) {
    let v = gainAt(b, c, cur);
    if (e > 1) {
      const b2 = Int8Array.from(b); b2[c] = cur; canon(b2);
      if (e === 2) v += Vopt(b2, nxt, 0);
      else { let s = 0; for (let x = 1; x <= 9; x++) s += Vopt(b2, nxt, x); v += s / 9; }
    }
    if (Q) Q[c] = v;
    if (v > best) best = v;
  }
  if (!Q) memo.set(k, best);
  return best;
}
function makeRng(seed) {
  let s = (seed >>> 0) || 1;
  return () => { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; };
}
// ---- main entry: onProgress({Q:[25], n, exact, done, alive}); isCancelled() -> bool ----
// Rollout phase: every candidate cell is played on the same random futures. Cells that trail the leader by more than
// Z standard errors (paired difference) are dropped, so the remaining effort goes to the real contenders. With 12 or
// fewer empties the first two unknown digits are stratified (all 81 combinations equally often).
async function solve(board, cur, nxt, onProgress, isCancelled, opts) {
  opts = opts || {};
  const maxMs = opts.maxMs || 12000, Z = opts.z || 4;
  const b = Int8Array.from(board);
  const e = emptyCount(b), t = 25 - e;
  if (e === 0) { onProgress({ Q: null, n: 0, exact: true, done: true }); return; }
  if (e === 1) { nxt = 0; }
  if (e <= EXACT_E) {
    memo = new Map();
    const Q = new Float64Array(25);
    Vopt(Int8Array.from(b), cur, e === 1 ? 0 : nxt, Q);
    onProgress({ Q: Array.from(Q), n: 0, exact: true, done: true });
    memo = new Map();
    return;
  }
  const strat = e <= 12;
  const batch = strat ? 162 : 150;
  const maxN = Math.floor((opts.maxN || 20000) / batch) * batch;
  const cand = []; for (let c = 0; c < 25; c++) if (!b[c]) cand.push(c);
  const nc = cand.length, fut = new Int8Array(25), bb = new Int8Array(25);
  const S = new Float64Array(nc), V = new Int16Array(nc * maxN), frozen = new Float64Array(nc), alive = new Uint8Array(nc).fill(1);
  let aliveList = cand.map((_, k) => k);
  let h = 7; for (let c = 0; c < 25; c++) h = (h * 31 + b[c]) >>> 0; h = (h * 31 + cur * 10 + nxt) >>> 0;
  const rng = makeRng(h ^ 0x9e3779b9);
  const t0 = Date.now();
  let n = 0;
  const buildQ = () => {
    let L = aliveList[0]; for (const k of aliveList) if (S[k] > S[L]) L = k;
    const Q = new Array(25).fill(-1e9);
    for (let k = 0; k < nc; k++) Q[cand[k]] = alive[k] ? S[k] / n : S[L] / n - frozen[k];
    return { Q, L };
  };
  while (n < maxN) {
    const lim = Math.min(maxN, n + batch);
    for (; n < lim; n++) {
      for (let i = t + 2; i < 25; i++) fut[i] = 1 + Math.floor(rng() * 9);
      if (strat) { const s = n % 81; fut[t + 2] = 1 + (s % 9); fut[t + 3] = 1 + Math.floor(s / 9); }
      fut[t] = cur; fut[t + 1] = nxt;
      for (let q = 0; q < aliveList.length; q++) {
        const k = aliveList[q]; bb.set(b); const c0 = cand[k];
        let tot = gainAt(bb, c0, cur); bb[c0] = cur;
        for (let tt = t + 1; tt < 25; tt++) {
          const d = fut[tt], nx = tt < 24 ? fut[tt + 1] : 0;
          const c = compMove(bb, 25 - tt, d, nx);
          tot += gainAt(bb, c, d); bb[c] = d;
        }
        V[k * maxN + n] = tot; S[k] += tot;
      }
    }
    if (n >= 300 && aliveList.length > 1) {
      let L = aliveList[0]; for (const k of aliveList) if (S[k] > S[L]) L = k;
      const next = [];
      for (const k of aliveList) {
        if (k === L) { next.push(k); continue; }
        let sd1 = 0, sd2 = 0;
        for (let i = 0; i < n; i++) { const d = V[L * maxN + i] - V[k * maxN + i]; sd1 += d; sd2 += d * d; }
        const m = sd1 / n, se = Math.sqrt(Math.max(sd2 / n - m * m, 1e-12) / n);
        if (m > Z * se && m > 0.25) { alive[k] = 0; frozen[k] = m; } else next.push(k);
      }
      aliveList = next;
    }
    const { Q } = buildQ();
    const lastBatch = n >= maxN || Date.now() - t0 > maxMs || aliveList.length === 1 || (e === EXACT_E + 1 && n >= 3000);
    onProgress({ Q, n, exact: false, done: lastBatch && e !== EXACT_E + 1, alive: aliveList.length });
    if (isCancelled && isCancelled()) return;
    if (lastBatch) break;
    await new Promise(r => setTimeout(r, 0));
    if (isCancelled && isCancelled()) return;
  }
  if (e === EXACT_E + 1) {
    // one more empty than the exact limit: show the quick estimate first, then replace it with the exact answer
    await new Promise(r => setTimeout(r, 0));
    memo = new Map();
    const Qx = new Float64Array(25);
    Vopt(Int8Array.from(b), cur, nxt, Qx);
    memo = new Map();
    onProgress({ Q: Array.from(Qx), n: 0, exact: true, done: true });
  }
}
// ---- upper bound for a finished game ("ideal score"): |a-b| = number of thresholds k with a <= k < b, so the score is at most
// the sum over k = 1..8 of MC(n_k), n_k = number of digits <= k, MC(s) = most adjacent pairs separated by a set of s cells. ----
const MC = (function () {
  const NEG = -1e9, dp = [];  // dp[mask][count] for the row just processed
  const pc = m => { let n = 0; while (m) { n += m & 1; m >>= 1; } return n; };
  let cur = Array.from({ length: 32 }, () => new Array(26).fill(NEG));
  for (let m = 0; m < 32; m++) { let w = 0; for (let i = 0; i < 4; i++) w += ((m >> i) & 1) !== ((m >> (i + 1)) & 1) ? 1 : 0; cur[m][pc(m)] = w; }
  for (let row = 1; row < 5; row++) {
    const nx = Array.from({ length: 32 }, () => new Array(26).fill(NEG));
    for (let m2 = 0; m2 < 32; m2++) {
      let w = 0; for (let i = 0; i < 4; i++) w += ((m2 >> i) & 1) !== ((m2 >> (i + 1)) & 1) ? 1 : 0;
      const p2 = pc(m2);
      for (let m1 = 0; m1 < 32; m1++) {
        let x = w; for (let i = 0; i < 5; i++) for (let j = Math.max(0, i - 1); j <= Math.min(4, i + 1); j++) if (((m2 >> i) & 1) !== ((m1 >> j) & 1)) x++;
        for (let s = 0; s + p2 <= 25; s++) if (cur[m1][s] > NEG) { const v = cur[m1][s] + x; if (v > nx[m2][s + p2]) nx[m2][s + p2] = v; }
      }
    }
    cur = nx;
  }
  const res = new Array(26).fill(0);
  for (let s = 0; s <= 25; s++) for (let m = 0; m < 32; m++) if (cur[m][s] > res[s]) res[s] = cur[m][s];
  return res;
})();
function boundOf(digits) { let o = 0; for (let k = 1; k <= 8; k++) o += MC[digits.filter(d => d <= k).length]; return o; }
// Best arrangement of these digits on the board (the hindsight optimum, since placement order does not change the final score):
// simulated annealing over swaps, fixed seed so the page always reports the same value for the same game. A lower bound on the true
// optimum; measured to be within a few tenths of it on average (see README).
function hindsightOf(digits, restarts, iters) {
  restarts = restarts || 4; iters = iters || 400000;
  let st = 123456789 >>> 0; const rnd = () => { st ^= st << 13; st >>>= 0; st ^= st >>> 17; st ^= st << 5; st >>>= 0; return st / 4294967296; };
  const a = new Array(25); let best = 0;
  for (let r = 0; r < restarts; r++) {
    for (let i = 0; i < 25; i++) a[i] = digits[i];
    for (let i = 24; i > 0; i--) { const j = Math.floor(rnd() * (i + 1)); const t = a[i]; a[i] = a[j]; a[j] = t; }
    let cur = 0; for (let i = 0; i < 25; i++) for (const j of NB[i]) if (j > i) cur += Math.abs(a[i] - a[j]);
    let bst = cur;
    for (let it = 0; it < iters; it++) {
      const T = 3 * Math.pow(0.05 / 3, it / iters);
      const i = Math.floor(rnd() * 25), j = Math.floor(rnd() * 25);
      if (a[i] === a[j]) continue;
      let d = 0;
      for (const n of NB[i]) if (n !== j) d += Math.abs(a[j] - a[n]) - Math.abs(a[i] - a[n]);
      for (const n of NB[j]) if (n !== i) d += Math.abs(a[i] - a[n]) - Math.abs(a[j] - a[n]);
      if (d >= 0 || Math.exp(d / T) > rnd()) { const t = a[i]; a[i] = a[j]; a[j] = t; cur += d; if (cur > bst) bst = cur; }
    }
    if (bst > best) best = bst;
  }
  return best;
}
if (typeof module !== 'undefined') module.exports = { solve, gainAt, NB, CLS, compMove, rule, MC, boundOf, hindsightOf, Vopt, canon, emptyCount, setMU: v => { MU = v; }, AVG };
