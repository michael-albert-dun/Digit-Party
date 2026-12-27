// JS engine vs C++: rule choices and exact values on dumped positions.
var SG = require('../engine_built.js'), fs = require('fs');
var L = fs.readFileSync(__dirname + '/positions.txt', 'utf8').trim().split('\n'), bad = 0, badx = 0, nx_ = 0;
L.forEach(function (l) {
  var f = l.split(' '), b = f.slice(0, 25).map(Number), v = +f[25], nx = +f[26], c = +f[27], ex = f[28];
  if (SG.hchoose(b, v, nx) !== c) bad++;
  if (ex !== 'nan') { nx_++; var r = SG.advise(b, v, nx, 1, 4); if (Math.abs(r.cells[0].value - +ex) > 1e-6) badx++; }
});
console.log(L.length + ' positions: rule mismatches ' + bad + '; exact checks ' + nx_ + ', mismatches ' + badx);
