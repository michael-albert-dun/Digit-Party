var SG = require('../engine_built.js'), fs = require('fs');
var L = fs.readFileSync(__dirname + '/positions.txt', 'utf8').trim().split('\n').slice(0, 25);
L.forEach(function (l, t) { if (t % 4 && t < 24) return; var f = l.split(' '), b = f.slice(0, 25).map(Number), t0 = Date.now(); var r = SG.advise(b, +f[25], +f[26], 150, 4); console.log('empties ' + (25 - t) + ': ' + (Date.now() - t0) + ' ms, best cell ' + r.cells[0].cell + ' (rule ' + f[27] + ')'); });
