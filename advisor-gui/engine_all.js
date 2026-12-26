// ---- Digit Party engine: exact expectimax for <=7 empties, rollout oracle otherwise ----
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
const P1 = [0.66829,1.30581,0.87735,0.33704,-0.65066,-2.65431,1.7011,1.04305,-0.70461,3.98299,1.47631,-0.21126,2.33385,0.36249,1.26168,2.39618,1.74667,0.75661,2.48777,-0.22751,-3.62227,3.26642,0.64704,-2.49055,3.47107,2.14702,0.22287,-0.37937,0.47972,-0.13957,0.36547,-0.32035,0.07522,1.11586,0.92742,0.44834,-0.97157,0.04216,-0.4978,-0.36156,-1.42342,-1.06321,0.46021,-0.43378,-0.83321,0.85801];
// endgame rule weights by number of empty cells (index = empties): a, b, g, d
const QE = [null, null, [1,0,0,0], [0.39,0.55,-0.64,0.30], [0.35,0.21,-0.03,0.17], [0.23,0.38,-0.04,0.34], [0.05,0.19,-0.04,0.19]];

function gainAt(b, c, d) { let n = 0; const nb = NB[c]; for (let k = 0; k < nb.length; k++) if (b[nb[k]] === d) n++; return n * d; }
function emptyCount(b) { let e = 0; for (let c = 0; c < 25; c++) if (!b[c]) e++; return e; }

function hpolicy(b, d, nxt) {
  let best = -1, bs = -1e18;
  for (let c = 0; c < 25; c++) if (!b[c]) {
    let emp = 0, diff = 0; const nb = NB[c];
    for (let k = 0; k < nb.length; k++) { const v = b[nb[k]]; if (!v) emp++; else if (v !== d) diff++; }
    let s = gainAt(b, c, d) + P1[(d - 1) * 3 + CLS[c]] + P1[27 + d - 1] * emp + P1[36 + d - 1] * diff;
    if (nxt === d && emp > 0) s += P1[45] * d;
    if (s > bs) { bs = s; best = c; }
  }
  return best;
}
function ruleMove(q, b, e, cur, nxt) {
  let best = -1, bs = -1e18;
  for (let c = 0; c < 25; c++) if (!b[c]) {
    let emp = 0, diff = 0, ps = 0; const nb = NB[c];
    for (let k = 0; k < nb.length; k++) { const v = b[nb[k]]; if (!v) emp++; else if (v < 10) { ps += v; if (v !== cur) diff++; } }
    const s = gainAt(b, c, cur) - q[0] * (e >= 2 ? gainAt(b, c, nxt) : 0) - q[1] * (e >= 3 ? e - 2 : 0) * ps / 9 - q[2] * emp - q[3] * diff;
    if (s > bs + 1e-12) { bs = s; best = c; }
  }
  return best;
}
// ---- midgame rule (moves 9-21): points, neighbour-sum, edge, next digit's gain, room to grow ----
const L_seen = new Uint8Array(25), L_lib = new Uint8Array(25), L_st = new Int32Array(25);
function liberties(b, c, d) {
  L_seen.fill(0); L_lib.fill(0); let sp = 0;
  const nb0 = NB[c];
  for (let k = 0; k < nb0.length; k++) { const v = nb0[k]; if (b[v] === d && !L_seen[v]) { L_seen[v] = 1; L_st[sp++] = v; } }
  while (sp) {
    const nb = NB[L_st[--sp]];
    for (let k = 0; k < nb.length; k++) {
      const y = nb[k]; if (y === c) continue;
      if (b[y] === d) { if (!L_seen[y]) { L_seen[y] = 1; L_st[sp++] = y; } } else if (!b[y]) L_lib[y] = 1;
    }
  }
  let n = 0; for (let i = 0; i < 25; i++) n += L_lib[i]; return n;
}
function midMove(b, cur, nxt) {
  let best = -1, bs = -1e18;
  for (let c = 0; c < 25; c++) if (!b[c]) {
    let ps = 0; const nb = NB[c]; for (let k = 0; k < nb.length; k++) ps += b[nb[k]];
    const s = gainAt(b, c, cur) - 0.120 * ps + (CLS[c] === 1 ? 0.306 : 0) - 0.176 * gainAt(b, c, nxt) + 0.791 * liberties(b, c, cur);
    if (s > bs + 1e-12) { bs = s; best = c; }
  }
  return best;
}
// ---- rule for 7-12 empties, fitted to rollout values ----
const WN = [0.8922, -0.1050, -0.0508, -0.1727, -0.6620, -0.6982, -0.0481, -0.1213];
const N_E = new Int32Array(25), N_gN = new Int32Array(25), N_potc = new Int32Array(25), N_cnt = new Int32Array(10), N_adj = new Uint8Array(25);
const KK = []; for (let e = 0; e <= 25; e++) KK.push(1 - Math.pow(8 / 9, e - 1));
function newRule(b, e, cur, nxt) {
  let ne = 0, gNall = 0;
  for (let c = 0; c < 25; c++) {
    let s = 0; const nb = NB[c]; for (let k = 0; k < nb.length; k++) s += b[nb[k]];
    N_potc[c] = s;
    if (!b[c]) { N_E[ne++] = c; const g = gainAt(b, c, nxt); N_gN[c] = g; if (g > gNall) gNall = g; } else N_gN[c] = 0;
  }
  const kk = KK[e];
  let best = -1, bs = -1e18;
  for (let i = 0; i < ne; i++) {
    const c = N_E[i]; let emp = 0, diff = 0, pot = 0; N_cnt.fill(0); N_adj.fill(0);
    const nb = NB[c];
    for (let k = 0; k < nb.length; k++) { const v = nb[k]; N_adj[v] = 1; const x = b[v]; if (!x) emp++; else { pot += x; N_cnt[x]++; if (x !== cur) diff++; } }
    let gNa = 0, minp = 1000;
    if (ne > 1) {
      for (let j = 0; j < ne; j++) { const c2 = N_E[j]; if (c2 === c) continue;
        const g = N_gN[c2] + ((cur === nxt && N_adj[c2]) ? nxt : 0); if (g > gNa) gNa = g;
        const p = N_potc[c2] + (N_adj[c2] ? cur : 0); if (p < minp) minp = p; }
    } else minp = 0;
    let lost = 0; for (let d = 1; d <= 9; d++) if (d !== cur) { const v = d * N_cnt[d]; if (v > lost) lost = v; }
    const s = WN[0] * gainAt(b, c, cur) + WN[1] * gainAt(b, c, nxt) + WN[2] * (e - 2) * pot / 9 + WN[3] * emp + WN[4] * diff + WN[5] * (gNall - gNa) + WN[6] * minp + WN[7] * lost * kk;
    if (s > bs + 1e-12) { bs = s; best = c; }
  }
  return best;
}
// ---- fitted middle-game rule (experiment 11, round 2): used as the rollout continuation at 8..18 empties ----
// score(c) = sum_k W[k]*x_k(c), W = th/sd from a fit of the full advisor's choices; features as in newrule.cpp (29 of them).
const FITW = new Array(26).fill(null);
FITW[13] = Float64Array.from([0.675362634,0.0377582136,-0.03901568,-0.471610942,1.52317343,0.178579213,-0.0917151444,-0.605527037,-0.011071339,0.108316163,2.19434503,-0.605317843,-0.873620066,1.9469787,-1.76248012,0.727664502,3.13669598,-0.0162941167,-0.622831546,-0.0452087254,-0.0686588604,-0.0171706466,0.163930166,-0.00234645792,1.81224873,-0.426363352,-0.0476769878,0.0531916632,0.268437457]);
FITW[14] = FITW[13];
FITW[15] = FITW[13];
FITW[16] = FITW[13];
FITW[17] = FITW[13];
FITW[18] = FITW[13];
FITW[8] = Float64Array.from([0.536864475,-0.036745878,0.169122285,-0.543161095,0.835198359,0.472815751,-0.072476746,-0.406038387,-0.0234055777,-0.0553178938,1.0527382,-0.482072433,-0.0385175533,1.26906607,-0.90977166,0.198275641,1.36780874,0.00282061374,-0.554270477,-0.0543488609,-0.0367014334,-0.0523772124,0.11360924,-0.106572797,0.915523055,-0.249180108,-0.390914545,0.0379624098,0.227843357]);
FITW[9] = FITW[8];
FITW[10] = FITW[8];
FITW[11] = FITW[8];
FITW[12] = FITW[8];
const ORB = [0,1,2,1,0, 1,3,4,3,1, 2,4,5,4,2, 1,3,4,3,1, 0,1,2,1,0];
const F_potc = new Int32Array(25), F_gN = new Int32Array(25), F_E = new Int32Array(25), F_adj = new Uint8Array(25), F_cnt = new Int32Array(10);
const F_mem = new Uint8Array(25), F_lib = new Uint8Array(25), F_st = new Int32Array(25);
function fitMove(b, e, cur, nxt) {
  const W = FITW[e];
  let ne = 0, gNall = 0, nbCur = 0;
  for (let c = 0; c < 25; c++) {
    let s = 0; const nb = NB[c]; for (let k = 0; k < nb.length; k++) s += b[nb[k]];
    F_potc[c] = s; if (b[c] === cur) nbCur++;
    if (!b[c]) { F_E[ne++] = c; const g = gainAt(b, c, nxt); F_gN[c] = g; if (g > gNall) gNall = g; } else F_gN[c] = 0;
  }
  const kk = KK[e];
  let best = -1, bs = -1e18;
  for (let i = 0; i < ne; i++) {
    const c = F_E[i]; const nb = NB[c]; F_adj.fill(0); F_cnt.fill(0);
    let emp = 0, diff = 0, pot = 0, same = 0, sn = 0;
    for (let k = 0; k < nb.length; k++) { const v = nb[k]; F_adj[v] = 1; const x = b[v];
      if (!x) emp++; else { pot += x; F_cnt[x]++; if (x !== cur) diff++; if (x === cur) same++; if (x === nxt) sn++; } }
    let gNa = 0, minp = 1000;
    if (ne > 1) {
      for (let j = 0; j < ne; j++) { const c2 = F_E[j]; if (c2 === c) continue;
        const g = F_gN[c2] + ((cur === nxt && F_adj[c2]) ? nxt : 0); if (g > gNa) gNa = g;
        const p = F_potc[c2] + (F_adj[c2] ? cur : 0); if (p < minp) minp = p; }
    } else minp = 0;
    let lost = 0; for (let d = 1; d <= 9; d++) if (d !== cur) { const v = d * F_cnt[d]; if (v > lost) lost = v; }
    const kd = CLS[c] === 0 ? 2 : CLS[c] === 1 ? 1 : 0, o = ORB[c];
    // clusters of cells equal to cur that this placement would join
    F_mem.fill(0); let ncl = 0, csz = 0;
    for (let k = 0; k < nb.length; k++) { const j = nb[k]; if (b[j] !== cur || F_mem[j]) continue;
      ncl++; let sp = 0; F_st[sp++] = j; F_mem[j] = 1;
      while (sp) { const u = F_st[--sp]; csz++; const nu = NB[u]; for (let q = 0; q < nu.length; q++) { const v = nu[q]; if (b[v] === cur && !F_mem[v]) { F_mem[v] = 1; F_st[sp++] = v; } } } }
    F_lib.fill(0); let lib = 0;
    for (let u = 0; u < 25; u++) if (F_mem[u] || u === c) { const nu = NB[u]; for (let q = 0; q < nu.length; q++) { const v = nu[q]; if (!b[v] && v !== c && !F_lib[v]) { F_lib[v] = 1; lib++; } } }
    const s = W[0] * cur * same + W[1] * nxt * sn + W[2] * emp + W[3] * diff + W[4] * (kd === 2) + W[5] * (kd === 1) + W[6] * (e - 2) * pot / 9 + W[7] * (gNall - gNa) + W[8] * minp + W[9] * lost * kk
      + W[10] * same + W[11] * sn + W[12] * (o === 1) + W[13] * (o === 2) + W[14] * (o === 3) + W[15] * (o === 4) + W[16] * (o === 5)
      + W[17] * cur * emp + W[18] * cur * (kd === 2) + W[19] * cur * (kd === 1) + W[20] * nbCur * emp + W[21] * e * emp + W[22] * e * (kd === 2) + W[23] * e * (kd === 1)
      + W[24] * ncl + W[25] * lib + W[26] * csz + W[27] * cur * lib + W[28] * cur * ncl;
    if (s > bs) { bs = s; best = c; }
  }
  return best;
}

// continuation policy used inside rollouts (e = empties before this move)
function compMove(b, e, d, nxt) {
  if (e >= 2 && e <= 6) return ruleMove(QE[e], b, e, d, nxt);
  if (e === 1) { for (let c = 0; c < 25; c++) if (!b[c]) return c; }
  if (e >= 8 && e <= 18) return fitMove(b, e, d, nxt);
  if (e >= 7 && e <= 12) return newRule(b, e, d, nxt);
  if (e >= 13 && e <= 17) return midMove(b, d, nxt);
  return hpolicy(b, d, nxt);
}

// ---- exact solver ----
function canon(b) {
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

// ---- deterministic PRNG ----
function makeRng(seed) {
  let s = (seed >>> 0) || 1;
  return () => { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; };
}

// ---- main entry: onProgress({Q:[25], n, exact, done, alive}); isCancelled() -> bool ----
// Rollout phase: every candidate cell is played on the same random futures. Cells that trail the leader by more than
// 4 standard errors (paired difference) are dropped, so the remaining effort goes to the real contenders. With 12 or
// fewer empties the first two unknown digits are stratified (all 81 combinations equally often).

// ---- opening book: first two moves, searched offline (see build). Keys: first move (cur,nxt); second move (orbit of first cell, first digit, cur, nxt)
const BOOK_DATA = "/*BOOKDATA*/";
const BTR = []; for (let t = 0; t < 8; t++) { const a = new Array(25); for (let r = 0; r < 5; r++) for (let c = 0; c < 5; c++) { let rr = r, cc = c; if (t & 1) cc = 4 - cc; if (t & 2) rr = 4 - rr; if (t & 4) { const x = rr; rr = cc; cc = x; } a[r * 5 + c] = rr * 5 + cc; } BTR.push(a); }
const BREP = [0, 1, 2, 6, 7, 12];
const BOOK = { F: new Map(), S: new Map(), n: { F: 0, S: 0 } };
(function () {
  if (!BOOK_DATA || BOOK_DATA.charAt(0) === '/') return;
  const parts = BOOK_DATA.split(';');
  BOOK.n.F = parseInt(parts[0].split(',')[0], 10); BOOK.n.S = parseInt(parts[0].split(',')[1], 10);
  for (let i = 1; i < parts.length; i++) { const p = parts[i]; if (!p) continue; const k = p.indexOf(':'); BOOK[p.charAt(0)].set(p.slice(1, k), p.slice(k + 1)); }
})();
function bookDecode(s) { const r = new Array(25); for (let c = 0; c < 25; c++) { const v = parseInt(s.substr(2 * c, 2), 36); r[c] = v >= 1295 ? null : v; } return r; }
// returns regrets (hundredths of a point behind best) per cell for the actual board, or null if not in the book
function bookLookup(b, cur, nxt) {
  if (!cur || !nxt) return null;
  let filled = 0, p = -1; for (let c = 0; c < 25; c++) if (b[c]) { filled++; p = c; }
  if (filled === 0) { const s = BOOK.F.get('' + cur + nxt); return s ? { reg: bookDecode(s), n: BOOK.n.F } : null; }
  if (filled !== 1) return null;
  for (let o = 0; o < 6; o++) for (let g = 0; g < 8; g++) if (BTR[g][p] === BREP[o]) {
    const s = BOOK.S.get('' + o + b[p] + cur + nxt); if (!s) return null;
    const canon = bookDecode(s), reg = new Array(25);
    for (let c = 0; c < 25; c++) reg[c] = canon[BTR[g][c]];
    return { reg, n: BOOK.n.S };
  }
  return null;
}

async function solve(board, cur, nxt, onProgress, isCancelled, opts) {
  opts = opts || {};
  const maxMs = opts.maxMs || 12000, Z = opts.z || 4;
  const b = Int8Array.from(board);
  const e = emptyCount(b), t = 25 - e;
  if (e === 0) { onProgress({ Q: null, n: 0, exact: true, done: true }); return; }
  if (e === 1) { nxt = 0; }
  if (e >= 24 && !(opts && opts.noBook)) {
    const bk = bookLookup(b, cur, nxt);
    if (bk) { const Q = new Array(25).fill(-1e9); for (let c = 0; c < 25; c++) if (!b[c] && bk.reg[c] !== null) Q[c] = -bk.reg[c] / 100; onProgress({ Q, n: bk.n, exact: false, done: true, book: true }); return; }
  }
  if (e <= 6) {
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
    // drop cells that are clearly behind the leader (paired comparison on the same futures)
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
    const lastBatch = n >= maxN || Date.now() - t0 > maxMs || aliveList.length === 1 || (e === 7 && n >= 3000);
    onProgress({ Q, n, exact: false, done: lastBatch && e !== 7, alive: aliveList.length });
    if (isCancelled && isCancelled()) return;
    if (lastBatch) break;
    await new Promise(r => setTimeout(r, 0));
    if (isCancelled && isCancelled()) return;
  }
  if (e === 7) {
    // 7 empties: show the quick estimate first, then replace it with the exact answer (can take several seconds)
    await new Promise(r => setTimeout(r, 0));
    memo = new Map();
    const Qx = new Float64Array(25);
    Vopt(Int8Array.from(b), cur, nxt, Qx);
    memo = new Map();
    onProgress({ Q: Array.from(Qx), n: 0, exact: true, done: true });
  }
}

if (typeof module !== 'undefined') module.exports = { solve, gainAt, NB, CLS, bookLookup, BOOK, fitMove, compMove };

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
