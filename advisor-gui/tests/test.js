const {solve}=require('./engine.js');
async function run(str,cur,nxt,opts){
  const b=[...str].map(ch=>ch==='.'?0:+ch);
  let last; const t0=Date.now();
  await solve(b,cur,nxt,p=>{last=p;},()=>false,opts);
  const Q=last.Q; let best=-1e18; for(let c=0;c<25;c++) if(b[c]===0) best=Math.max(best,Q[c]);
  const rows=[]; for(let c=0;c<25;c++) if(b[c]===0) rows.push([best-Q[c],`(${Math.floor(c/5)},${c%5})`]);
  rows.sort((a,b)=>a[0]-b[0]);
  console.log(str,cur,nxt,last.exact?'exact':'n='+last.n,(Date.now()-t0)+'ms',rows.slice(0,5).map(r=>r[1]+' '+r[0].toFixed(2)).join('  '));
}
(async()=>{
  await run('99122...22.88554.8..4..66',5,3);
  await run('2.6.3'+'2....'+'....7'+'.....'+'4.9.8',9,8, {maxN:6000});
  await run('3441'+'2'+'344.6'+'779.6'+'7..88'+'5.888',4,1,{maxN:6000});
  await run('21663'+'226.4'+'55..7'+'49988'+'49988',2,5);
  await run('21663'+'22 6.4'.replace(' ','')+'55..7'+'499.8'+'49988',4,8);
  await run('.'.repeat(25),8,2,{maxN:4000});
})();
