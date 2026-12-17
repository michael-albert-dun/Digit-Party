const {solve}=require('./engine.js');
async function run(str,cur,nxt,opts){
  const b=[...str].map(ch=>ch==='.'?0:+ch); let last; const t0=Date.now();
  await solve(b,cur,nxt,p=>{last=p;},()=>false,opts);
  const Q=last.Q; let best=-1e18; for(let c=0;c<25;c++) if(b[c]===0) best=Math.max(best,Q[c]);
  const rows=[]; for(let c=0;c<25;c++) if(b[c]===0) rows.push([best-Q[c],`(${Math.floor(c/5)},${c%5})`]); rows.sort((a,b)=>a[0]-b[0]);
  console.log(str,cur,nxt,last.exact?'exact':'n='+last.n,(Date.now()-t0)+'ms',rows.slice(0,5).map(r=>r[1]+' '+r[0].toFixed(2)).join('  '));
}
(async()=>{
  await run('3....3......6..8....8...7',9,4);
  await run('.'.repeat(25),8,2);
  await run('99122...22.88554.8..4..66',5,3);
  await run('3....3......6..8....8...7'.replace('3....3','3....3'),9,4,{maxN:20000});
})();
