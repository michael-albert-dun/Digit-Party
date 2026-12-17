const {solve}=require('./engine.js');
async function ask(b,cur,nxt,N){ let last; await solve(b,cur,nxt,p=>{last=p;},()=>false,{maxN:N,maxMs:60000}); const Q=last.Q; let best=-1e18; for(let c=0;c<25;c++) if(!b[c]) best=Math.max(best,Q[c]);
  const rows=[]; for(let c=0;c<25;c++) if(!b[c]) rows.push([best-Q[c],c]); rows.sort((a,b)=>a[0]-b[0]); return rows; }
const rc=c=>`(${Math.floor(c/5)},${c%5})`;
(async()=>{
  const b=new Array(25).fill(0); const seq=[1,2,3,8,8];
  for(let i=0;i<4;i++){ const rows=await ask(b,seq[i],seq[i+1],15000); b[rows[0][1]]=seq[i]; console.log(`place ${seq[i]} (next ${seq[i+1]}) at ${rc(rows[0][1])}; runner-up ${rc(rows[1][1])} ${rows[1][0].toFixed(2)}`); }
  const show=()=>{for(let r=0;r<5;r++)console.log('  '+b.slice(r*5,r*5+5).map(v=>v||'.').join(' '));}; show();
  const rows=await ask(b,8,8,15000); console.log('first 8 (next 8):',rows.slice(0,4).map(r=>rc(r[1])+' '+r[0].toFixed(2)).join('  '));
  const first=rows[0][1]; b[first]=8; show();
  console.log('--- second 8, for each possible next digit ---');
  for(let n=1;n<=9;n++){ const r=await ask(b,8,n,15000); console.log('next',n,'->',r.slice(0,4).map(x=>rc(x[1])+' '+x[0].toFixed(2)).join('  ')); }
})();
