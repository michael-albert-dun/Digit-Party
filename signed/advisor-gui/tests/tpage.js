var {JSDOM} = require('jsdom'), fs = require('fs');
var html = fs.readFileSync(process.argv[2], 'utf8');
var d = new JSDOM(html, {runScripts: 'dangerously'}); var w = d.window, doc = w.document;
var btn = function (t) { return Array.from(doc.querySelectorAll('button')).find(function (b) { return b.textContent === t; }); };
function sleep(ms) { return new Promise(function (r) { setTimeout(r, ms); }); }
(async function () {
  btn('\u22124').click(); btn('3').click();            // now = -4, next = 3
  await sleep(600);
  console.log('info:', doc.getElementById('info').textContent);
  var rec = doc.querySelector('.cell.rec'); console.log('recommended cell present:', !!rec, 'neg now class:', doc.getElementById('now').className);
  rec.click(); await sleep(50);
  console.log('after place: now', doc.getElementById('now').textContent, 'next [', doc.getElementById('next').textContent, '] empties', doc.getElementById('empt').textContent);
  btn('\u22124').click(); await sleep(600);   // next = -4
  var cs = doc.querySelectorAll('.cell.neg'); console.log('red tiles on board:', cs.length, 'rec present', !!doc.querySelector('.cell.rec'));
  btn('Undo').click(); await sleep(20); console.log('after undo empties', doc.getElementById('empt').textContent);
  process.exit(0);
})();
