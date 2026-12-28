var {JSDOM}=require('jsdom'),fs=require('fs');var d=new JSDOM(fs.readFileSync(process.argv[2],'utf8'),{runScripts:'dangerously'});var w=d.window,doc=w.document;
function sleep(ms){return new Promise(r=>setTimeout(r,ms));}
(async()=>{
 var key=(k)=>doc.body.dispatchEvent(new w.KeyboardEvent('keydown',{key:k,bubbles:true}));
 var cur=doc.getElementById('cur'),nxt=doc.getElementById('nxt');
 cur.value='9';cur.dispatchEvent(new w.Event('input'));nxt.value='1';nxt.dispatchEvent(new w.Event('input'));
 await sleep(2500);
 console.log('rec:',doc.getElementById('rec').textContent,'|',doc.getElementById('sub').textContent.slice(0,70));
 // play a whole game with Enter (random digits), check the end
 for(var i=0;i<40 && !/complete/.test(doc.getElementById('rec').textContent);i++){ key('Enter'); await sleep(i<18?900:300); }
 console.log('end rec:',doc.getElementById('rec').textContent);
 console.log('stats:',doc.getElementById('stats').textContent);
 console.log('board:',doc.getElementById('bstr').value);
 process.exit(0);})();
