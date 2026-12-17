const cur_=require('./engine.js'), prev=(()=>{const fs=require('fs');fs.writeFileSync('/tmp/eng_prev.js',fs.readFileSync('engine_prev.js','utf8'));return require('/tmp/eng_prev.js')})();
async function run(E,str,cur,nxt,opts){ const b=[...str].map(ch=>ch==='.'?0:+ch); let last; const t0=Date.now(); await E.solve(b,cur,nxt,p=>{last=p;},()=>false,opts);
  const Q=last.Q; let best=-1e18; for(let c=0;c<25;c++) if(!b[c]) best=Math.max(best,Q[c]);
  const rows=[]; for(let c=0;c<25;c++) if(!b[c]) rows.push([best-Q[c],`(${Math.floor(c/5)},${c%5})`]); rows.sort((a,b)=>a[0]-b[0]);
  return `${(Date.now()-t0).toString().padStart(6)}ms n=${last.n} alive=${last.alive} `+rows.slice(0,5).map(r=>r[1]+' '+r[0].toFixed(2)).join('  '); }
(async()=>{
 const tests=[['3....3......6..8....8...7',9,4],['99122...22.88554.8..4..66',5,3],['.'.repeat(24)+'8',2,6],['1...................2...3',8,8],['21663'+'2.6..'+'55..7'+'.99.8'+'49988',2,4]];
 for(const [s,c,n] of tests){ console.log(s,c,n); console.log('  old:',await run(prev,s,c,n,{maxN:15000,maxMs:60000})); console.log('  new:',await run(cur_,s,c,n,{maxN:20000,maxMs:12000})); }
})();
