// ---- Misere survival mode (appended to engine.js by build_html.py) ----
// Goal: finish all 25 placements without ever putting two equal digits next to each other (score 0).  Player = "corner-bonus hindsight-greedy" from anti-player/hindsight_player.cpp:
// for every free cell, estimate the chance that the rest of the game can still be finished with no equal pair IF the remaining digits were known in advance (N sampled futures, the same futures
// for every cell, the next digit is the real one), add 0.05 per empty corner left after the move, and play the best cell; exact ties go to the tuned policy's own choice (anti.cpp, best_zero.txt).
// Once a pair is on the board the survival goal is lost and the advisor only suggests the tuned score-minimising policy move.
const SV_PAR = [-5.727965,-0.282400,-0.007606,-7.286281,1.321709,0.909975,-4.668482,-0.048575,-0.168670,-4.914759,0.311831,-0.496611,-9.318511,0.081159,-0.081559,-5.175053,1.927712,0.155029,-1.634100,1.464231,-0.622368,-4.564140,0.330687,0.134573,-4.057486,2.143362,-0.792108,-0.000420,-0.017769,0.000000,0.063817,0.168571,1.176733,0.760099,-0.046961,0.691379,0.016615,1.194850,0.729553,1.878259,0.076063,-0.482969,1.006800,0.761712,1.285973,2.186866,-21.137558,-0.079319,0.582173,0.133058,0.183214,0.256052,2.356648,-0.292039,0.334508,3.041160,-0.279306,-0.530590,-0.080593,-0.042607,-0.495117,-1.222171,-0.630503,-0.286081,-0.459441,4.882553,0.236686,0.626320,0.043947,-0.289152,0.041370,-0.250421,0.889249,1.667256,0.210758,0.364490,0.296154,-0.185313,-0.240001,-0.301801,-0.195036,-1.962518,-0.055107,-0.134634,0.178533,-1.012999,3.333220,-3.366432,0.106548];
const SV_ADJ = []; for (let c = 0; c < 25; c++) { const a = new Uint8Array(25); for (const j of NB[c]) a[j] = 1; SV_ADJ.push(a); }
const SV_ADJM = NB.map((nb, c) => { let m = 1 << c; for (const j of nb) m |= 1 << j; return m; });
function svPop(x) { x = x - ((x >>> 1) & 0x55555555); x = (x & 0x33333333) + ((x >>> 2) & 0x33333333); return (((x + (x >>> 4)) & 0x0f0f0f0f) * 0x01010101) >>> 24; }
// tuned policy (anti.cpp antiMove): the cell with the highest weighted feature score
function svPolicy(b, d, nxt) {
  let e = 0; for (let c = 0; c < 25; c++) if (!b[c]) e++;
  const m = new Int32Array(25);
  for (let c = 0; c < 25; c++) { let mm = 0; for (const j of NB[c]) { const v = b[j]; if (v) mm |= 1 << v; } m[c] = mm; }
  const P = SV_PAR, qo = 47 + (e >= 13 ? 0 : 21);
  let best = -1, bs = -1e18;
  for (let c = 0; c < 25; c++) if (!b[c]) {
    let emp = 0, diff = 0, g = 0;
    for (const j of NB[c]) { const v = b[j]; if (!v) emp++; else if (v !== d) diff++; else g++; }
    let s = P[46] * g * d + P[(d - 1) * 3 + CLS[c]] + P[27 + d - 1] * emp + P[36 + d - 1] * diff;
    if (nxt === d && emp > 0) s += P[45] * d;
    s += P[qo + d - 1] * svPop(m[c]);
    let nd = 0; for (const c2 of NB[c]) if (!b[c2] && !((m[c2] >> d) & 1)) nd++;
    s += P[qo + 9 + d - 1] * nd;
    if (nxt) {
      let safe = 0;
      for (let c2 = 0; c2 < 25; c2++) if (!b[c2] && c2 !== c) { const unsafe = ((m[c2] >> nxt) & 1) || (d === nxt && SV_ADJ[c][c2]); if (!unsafe) safe++; }
      s += P[qo + 18] * Math.min(safe, 6) + P[qo + 19] * (safe === 0 ? 1 : 0) + P[qo + 20] * (((m[c] >> nxt) & 1) ? 1 : 0);
    }
    if (s > bs) { bs = s; best = c; }
  }
  return best;
}
// hindsight feasibility: can the digits (known in advance) be placed in the empty cells with no equal adjacent pair (also against digits already on the board)?
const SV_CAP = 200000;
const svSAFE = new Int32Array(10), svCnt = new Int32Array(10), svOrd = new Int32Array(10);
let svK = 0, svNODE = 0, svFails = new Set(), svEmptyMask = 0;
function svRec(M, i) {
  if (i === svK) return M === 0;
  const key = M * 32 + i; if (svFails.has(key)) return false;
  if (++svNODE > SV_CAP) return false;
  const d = svOrd[i], c = svCnt[d], avail = M & svSAFE[d];
  if (svPop(avail) < c) { svFails.add(key); return false; }
  const ok = svPick(avail, c, 0, 0, M, i);
  if (!ok && svNODE <= SV_CAP) svFails.add(key);
  return ok;
}
function svPick(avail, need, chosen, idx, M, i) {
  if (need === 0) return svRec(M & ~chosen, i + 1);
  if (svPop(avail >>> idx) < need) return false;
  for (let c = idx; c < 25; c++) if ((avail >>> c) & 1) {
    if (svPick(avail & ~SV_ADJM[c], need - 1, chosen | (1 << c), c + 1, M, i)) return true;
    if (svNODE > SV_CAP) return false;
  }
  return false;
}
function svPrep(b) {   // per board: which empty cells can take which digit
  svSAFE.fill(0); svEmptyMask = 0;
  for (let c = 0; c < 25; c++) if (!b[c]) {
    svEmptyMask |= 1 << c; let nm = 0; for (const j of NB[c]) { const v = b[j]; if (v) nm |= 1 << v; }
    for (let d = 1; d <= 9; d++) if (!((nm >> d) & 1)) svSAFE[d] |= 1 << c;
  }
}
const svOrdCmp = (x, y) => svCnt[x] !== svCnt[y] ? svCnt[y] - svCnt[x] : svPop(svSAFE[x]) - svPop(svSAFE[y]);
function svFeasible(digits, k) {   // after svPrep(board); digits[0..k-1] are the k remaining digits
  svCnt.fill(0); for (let i = 0; i < k; i++) svCnt[digits[i]]++;
  const ord = []; for (let d = 1; d <= 9; d++) if (svCnt[d]) ord.push(d);
  ord.sort(svOrdCmp); svK = ord.length; for (let i = 0; i < svK; i++) svOrd[i] = ord[i];
  if (svFails.size) svFails = new Set(); svNODE = 0;
  return svRec(svEmptyMask, 0);
}
function svHasPair(b) { for (let c = 0; c < 25; c++) if (b[c]) for (const j of NB[c]) if (j > c && b[j] === b[c]) return true; return false; }
function svCornerBonus(b2) { let n = 0; for (const c of [0, 4, 20, 24]) if (!b2[c]) n++; return 0.05 * n; }
// main entry, same calling convention as solve(): onProgress({Q:[25] (higher is better), H:[25] hindsight %, n, kind, mode, done})
//   mode 'survive': Q = 100 * (hindsight chance + corner bonus); cells that would make a pair now get Q = -1e9 (and H = -1).  `best` = the recommended cell.
//   mode 'policy' : a pair already exists (or every cell makes one): Q is 0 for the policy's cell and below 0 for the others.
async function solveSurvive(board, cur, nxt, onProgress, isCancelled, opts) {
  opts = opts || {};
  const HN = opts.hn || 1000, BATCH = 250;
  const b = Int8Array.from(board);
  let e = 0; for (let c = 0; c < 25; c++) if (!b[c]) e++;
  if (e === 0) { onProgress({ Q: null, n: 0, exact: true, done: true, kind: 'survive' }); return; }
  if (e === 1) nxt = 0;
  const pol = svPolicy(b, cur, nxt);
  const cand = []; for (let c = 0; c < 25; c++) if (!b[c]) cand.push(c);
  const nc = cand.length;
  const forced = cand.map(c => gainAt(b, c, cur) > 0);
  const policyMode = svHasPair(b) || forced.every(x => x);
  if (policyMode) {
    const Q = new Array(25).fill(-1e9);
    for (const c of cand) Q[c] = c === pol ? 0 : -1 - gainAt(b, c, cur) / 10;
    onProgress({ Q, best: pol, n: 0, exact: true, done: true, kind: 'survive', mode: 'policy', broken: svHasPair(b) });
    return;
  }
  if (e === 1) {
    const Q = new Array(25).fill(-1e9); Q[cand[0]] = 100;
    onProgress({ Q, H: Q.slice(), best: cand[0], n: 0, exact: true, done: true, kind: 'survive', mode: 'survive' });
    return;
  }
  const bonus = new Float64Array(nc), hits = new Float64Array(nc), prep = [];
  for (let k = 0; k < nc; k++) {
    if (forced[k]) { prep.push(null); continue; }
    const b2 = Int8Array.from(b); b2[cand[k]] = cur; bonus[k] = svCornerBonus(b2); prep.push(b2);
  }
  let h = 11; for (let c = 0; c < 25; c++) h = (h * 31 + b[c]) >>> 0; h = (h * 31 + cur * 10 + nxt) >>> 0;
  const rng = makeRng(h ^ 0x85ebca6b);
  const d = new Int8Array(25), m = e - 2;   // digits after the next one, drawn at random
  let n = 0;
  const maxMs = opts.maxMs || 15000, t0 = Date.now();
  // the feasibility of a position depends only on the board, so SAFE is prepared once per candidate and reused for every sampled future
  const preps = prep.map(b2 => { if (!b2) return null; svPrep(b2); return { safe: Int32Array.from(svSAFE), mask: svEmptyMask }; });
  const total = e === 2 ? 1 : HN;
  const report = (done) => {
    const Q = new Array(25).fill(-1e9), H = new Array(25).fill(-1);
    for (let k = 0; k < nc; k++) { if (forced[k]) { Q[cand[k]] = -1e9; continue; } const p = hits[k] / n; H[cand[k]] = 100 * p; Q[cand[k]] = 100 * (p + bonus[k]); }
    onProgress({ Q, H, best: svChoose(Q, pol), n, exact: e === 2, done, kind: 'survive', mode: 'survive', policy: pol });
  };
  while (n < total) {
    const lim = Math.min(total, n + BATCH);
    for (; n < lim; n++) {
      d[0] = nxt; for (let i = 0; i < m; i++) d[1 + i] = 1 + Math.floor(rng() * 9);
      for (let k = 0; k < nc; k++) if (preps[k]) { svSAFE.set(preps[k].safe); svEmptyMask = preps[k].mask; if (svFeasible(d, e - 1)) hits[k]++; }
    }
    const last = n >= total || Date.now() - t0 > maxMs;
    report(last);
    if (last) break;
    if (isCancelled && isCancelled()) return;
    await new Promise(r => setTimeout(r, 0));
    if (isCancelled && isCancelled()) return;
  }
}
// ties (to 1e-12) go to the policy's own cell, otherwise the lowest-numbered cell, as in hindsight_player.cpp
function svChoose(Q, pol) {
  let bv = -1e18; for (let c = 0; c < 25; c++) if (Q[c] > -1e8 && Q[c] > bv) bv = Q[c];
  if (pol >= 0 && Q[pol] > -1e8 && Q[pol] >= bv - 1e-12) return pol;
  for (let c = 0; c < 25; c++) if (Q[c] > -1e8 && Q[c] >= bv - 1e-12) return c;
  return -1;
}
if (typeof module !== 'undefined') { module.exports.solveSurvive = solveSurvive; module.exports.svPolicy = svPolicy; module.exports.svChoose = svChoose; module.exports.svPrep = svPrep; module.exports.svFeasible = svFeasible; }
