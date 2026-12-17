const {solve}=require('./engine.js');
function rb(e,seed){let s=seed;const r=()=>{s=(s*1103515245+12345)&0x7fffffff;return s/0x7fffffff};
 const b=new Array(25).fill(0);const idx=[...Array(25).keys()].sort(()=>r()-.5);
 for(let i=e;i<25;i++) b[idx[i]]=1+Math.floor(r()*9); return b;}
(async()=>{
 for(const e of [5,6,7]) for(const sd of [1,2,3]){
  const b=rb(e,sd); const t0=Date.now(); await solve(b,3,5,()=>{},()=>false);
  console.log('empties',e,'seed',sd,(Date.now()-t0)+' ms');
 }})();
