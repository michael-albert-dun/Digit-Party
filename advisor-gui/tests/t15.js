const {solve}=require('./engine.js');
async function ask(b,cur,nxt,N){ let last; await solve(b,cur,nxt,p=>{last=p;},()=>false,{maxN:N,maxMs:90000}); const Q=last.Q; let best=-1e18; for(let c=0;c<25;c++) if(!b[c]) best=Math.max(best,Q[c]);
  const rows=[]; for(let c=0;c<25;c++) if(!b[c]) rows.push([best-Q[c],c]); rows.sort((a,b)=>a[0]-b[0]); return rows; }
const rc=c=>`(${Math.floor(c/5)},${c%5})`;
(async()=>{
  const b=new Array(25).fill(0); b[0]=1; b[20]=2; b[24]=3; b[9]=8;
  for(let r=0;r<5;r++)console.log('  '+b.slice(r*5,r*5+5).map(v=>v||'.').join(' '));
  console.log('second 8, for each possible next digit (cell and points behind best):');
  for(let n=1;n<=9;n++){ const r=await ask(b,8,n,20000); console.log('next',n,'->',r.slice(0,4).map(x=>rc(x[1])+' '+x[0].toFixed(2)).join('  ')); }
})();
