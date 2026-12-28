// Signed Digit Party advisor engine (5x5, magnitudes 1..D, pair score +-d; D is set by build.py). Mirrors ../heur.h, ../sg.h, ../advisor.cpp.
// Board: array of 25 ints (0 empty, +-1..9). PARAMS is replaced at build time by the 101 numbers of the tuned rule.
var SG = (function () {
  var PARAMS = [/*PARAMS*/];
  var D = /*D*/5, NV = 2 * D;
  var NC = 25, NB = [], CLS = [];
  for (var r = 0; r < 5; r++) for (var c = 0; c < 5; c++) {
    var a = r * 5 + c, l = [];
    for (var dr = -1; dr <= 1; dr++) for (var dc = -1; dc <= 1; dc++) {
      if (!dr && !dc) continue; var rr = r + dr, cc = c + dc;
      if (rr >= 0 && rr < 5 && cc >= 0 && cc < 5) l.push(rr * 5 + cc);
    }
    NB[a] = l; var er = (r == 0 || r == 4), ec = (c == 0 || c == 4); CLS[a] = (er && ec) ? 0 : (er || ec) ? 1 : 2;
  }
  var VALS = []; for (var m = 1; m <= D; m++) { VALS.push(m); VALS.push(-m); }
  function gainAt(b, c, v) {
    var m = Math.abs(v), s = 0, n = NB[c];
    for (var k = 0; k < n.length; k++) { var w = b[n[k]]; if (w && Math.abs(w) === m) s += ((w > 0) === (v > 0)) ? 1 : -1; }
    return s * m;
  }
  function emptyCount(b) { var e = 0; for (var i = 0; i < NC; i++) if (!b[i]) e++; return e; }
  function hscore(b, c, v, nx) {
    var m = Math.abs(v), emp = 0, diff = 0, opp = 0, same = 0, n = NB[c];
    for (var k = 0; k < n.length; k++) { var w = b[n[k]]; if (!w) emp++; else if (Math.abs(w) !== m) diff++; else if ((w > 0) !== (v > 0)) opp++; else same++; }
    var s = (same - opp) * m;
    s += PARAMS[(m - 1) * 3 + CLS[c]] + PARAMS[27 + m - 1] * emp + PARAMS[36 + m - 1] * diff + PARAMS[45 + m - 1] * opp;
    if (nx && Math.abs(nx) === m && emp > 0) s += ((nx > 0) === (v > 0) ? PARAMS[54] : PARAMS[55]) * m;
    // version-2 features (see ../heur.h): group liberties, other same-class digits, poisoned empty neighbours, opposite-class total, opposite-class at distance 2
    var vis = [], lib = [], st = [c], libs = 0, grp = 0, cls = 0, oppt = 0, poison = 0, opp2 = 0, y, j, x;
    vis[c] = true;
    while (st.length) { x = st.pop(); var nb = NB[x]; for (var q = 0; q < nb.length; q++) { y = nb[q]; if (y === c) continue; if (b[y] === v) { if (!vis[y]) { vis[y] = true; grp++; st.push(y); } } else if (!b[y] && !lib[y]) { lib[y] = true; libs++; } } }
    for (y = 0; y < NC; y++) { if (b[y] === v) cls++; else if (b[y] === -v) oppt++; }
    for (var k2 = 0; k2 < n.length; k2++) { var nn = n[k2]; if (b[nn]) continue; var nl = NB[nn]; for (j = 0; j < nl.length; j++) { var w2 = nl[j]; if (w2 !== c && b[w2] === -v) { poison++; break; } } }
    var r0 = (c / 5) | 0, c0 = c % 5;
    for (y = 0; y < NC; y++) if (b[y] === -v) { var dr = Math.abs(((y / 5) | 0) - r0), dc = Math.abs(y % 5 - c0); if (Math.max(dr, dc) === 2) opp2++; }
    s += PARAMS[56 + m - 1] * libs + PARAMS[65 + m - 1] * (cls - grp) + PARAMS[74 + m - 1] * poison + PARAMS[83 + m - 1] * oppt + PARAMS[92 + m - 1] * opp2;
    return s;
  }
  function hchoose(b, v, nx) {
    var best = -1, bs = -1e18;
    for (var c = 0; c < NC; c++) if (!b[c]) { var s = hscore(b, c, v, nx); if (s > bs) { bs = s; best = c; } }
    return best;
  }
  // exact value with memo (plain keys; intended for <= 5 empties)
  var memo = new Map();
  function U(b, y) { // expected remaining total, holding y, next digit unknown
    var e = emptyCount(b); if (e === 0) return 0;
    var key = b.join(',') + '|' + y, h = memo.get(key); if (h !== undefined) return h;
    var v;
    if (e === 1) v = Vx(b, y, 0, null);
    else { v = 0; for (var i = 0; i < NV; i++) v += Vx(b, y, VALS[i], null); v /= NV; }
    memo.set(key, v); return v;
  }
  function Vx(b, cur, nxt, Q) {
    var e = emptyCount(b), best = -1e18;
    for (var c = 0; c < NC; c++) if (!b[c]) {
      var v = gainAt(b, c, cur);
      if (e > 1) { b[c] = cur; v += U(b, nxt); b[c] = 0; }
      if (Q) Q[c] = v;
      if (v > best) best = v;
    }
    return best;
  }
  // advise: returns {cells:[{cell,value,exact}], exact:bool} sorted by value (value = expected points still to come, including this move)
  function advise(board, cur, nxt, R, exactE) {
    var b = board.slice(), e = emptyCount(b), res = [], c;
    if (e === 1) { for (c = 0; c < NC; c++) if (!b[c]) res.push({ cell: c, value: gainAt(b, c, cur), exact: true }); return { cells: res, exact: true }; }
    if (e <= exactE + 1) {
      var Q = new Array(NC); if (memo.size > 400000) memo.clear(); Vx(b, cur, nxt, Q);
      for (c = 0; c < NC; c++) if (!b[c]) res.push({ cell: c, value: Q[c], exact: true });
    } else {
      var L = e - 2, fut = []; for (var i = 0; i < R * L; i++) fut.push(VALS[(Math.random() * NV) | 0]);
      for (c = 0; c < NC; c++) if (!b[c]) {
        var sum = 0;
        for (var r = 0; r < R; r++) {
          var b2 = b.slice(), tot = gainAt(b2, c, cur); b2[c] = cur;
          var left = e - 1, v = nxt, fi = r * L;
          while (left > 0) {
            var nx = left > 1 ? fut[fi] : 0, cc = hchoose(b2, v, nx);
            tot += gainAt(b2, cc, v); b2[cc] = v; v = nx; fi++; left--;
          }
          sum += tot;
        }
        res.push({ cell: c, value: sum / R, exact: false });
      }
    }
    res.sort(function (x, y) { return y.value - x.value; });
    return { cells: res, exact: e <= exactE + 1 };
  }
  return { D: D, advise: advise, hchoose: hchoose, gainAt: gainAt, emptyCount: emptyCount, setParams: function (p) { PARAMS = p; }, getParams: function () { return PARAMS; } };
})();
if (typeof module !== 'undefined') module.exports = SG;
