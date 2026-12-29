// jsdom test: click "Play out" at top speed and wait for the game to finish.  node tplayout.js Difference-Digit-Party-Advisor.html  (needs: npm i jsdom)
var {JSDOM}=require('jsdom'),fs=require('fs');var d=new JSDOM(fs.readFileSync(process.argv[2],'utf8'),{runScripts:'dangerously'});var w=d.window,doc=w.document;
function sleep(ms){return new Promise(r=>setTimeout(r,ms));}
(async()=>{
 var spd=doc.getElementById('spd');spd.value=100;spd.dispatchEvent(new w.Event('input'));
 doc.getElementById('playOut').click();
 var t0=Date.now();
 while(Date.now()-t0<150000 && !/complete/.test(doc.getElementById('rec').textContent)){await sleep(2000);}
 await sleep(500);
 console.log('secs',(Date.now()-t0)/1000,'| rec:',doc.getElementById('rec').textContent,'| button:',doc.getElementById('playOut').textContent);
 console.log('stats:',doc.getElementById('stats').textContent);
 process.exit(0);})();
