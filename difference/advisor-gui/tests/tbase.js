// Paired baselines for the JS engine: greedy vs the rule for several MU, on the same sequences.
var E = require('../engine.js');
function seqOf(id) { var s = (id * 2654435761 + 12345) >>> 0, q = []; for (var i = 0; i < 25; i++) { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; q.push(1 + (s % 9)); } return q; }
function play(q, policy) { var b = new Int8Array(25), tot = 0; for (var t = 0; t < 25; t++) { var c = policy(b, q[t], t < 24 ? q[t + 1] : 0); tot += E.gainAt(b, c, q[t]); b[c] = q[t]; } return tot; }
var N = +process.argv[2] || 2000;
console.log('MC table:', E.MC.join(' '));
[0, 0.4, 0.6, 0.8, 1.0, 1.3].forEach(function (mu) {
  E.setMU(mu); var s = 0, bs = 0;
  for (var g = 0; g < N; g++) { var q = seqOf(1000 + g); s += play(q, function (b, d, n) { return E.rule(b, d, n); }); bs += E.boundOf(q); }
  console.log('MU', mu, 'mean', (s / N).toFixed(2), 'bound', (bs / N).toFixed(2), 'share', (100 * s / bs).toFixed(1) + '%');
});
