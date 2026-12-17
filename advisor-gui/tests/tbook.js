const fs=require('fs');
let src=fs.readFileSync('engine.js','utf8').replace('/*BOOKDATA*/',fs.readFileSync('/mnt/user-data/uploads/claude/dp/book/book_data.txt','utf8'));
fs.writeFileSync('/tmp/engine_book.js',src);
const E=require('/tmp/engine_book.js');
const top=(Q,b,n=5)=>{const r=[];let best=-1e18;for(let c=0;c<25;c++)if(!b[c]&&Q[c]>-1e8)best=Math.max(best,Q[c]);for(let c=0;c<25;c++)if(!b[c]&&Q[c]>-1e8)r.push([best-Q[c],c]);r.sort((a,b)=>a[0]-b[0]);return r.slice(0,n).map(x=>`(${Math.floor(x[1]/5)},${x[1]%5}) ${x[0].toFixed(2)}`).join('  ');};
async function run(b,cur,nxt,opts){let last;const t0=Date.now();await E.solve(b,cur,nxt,p=>{last=p},()=>false,opts);return {last,ms:Date.now()-t0};}
(async()=>{
 console.log('book sizes',E.BOOK.F.size,E.BOOK.S.size,E.BOOK.n);
 const empty=Array(25).fill(0);
 for(const [c,n] of [[8,8],[2,6],[9,1]]){ const r=await run(empty,c,n); console.log(`first ${c} ${n}: book=${!!r.last.book} ${r.ms}ms  ${top(r.last.Q,empty,6)}`); }
 // second move: single digit at several cells in the same orbit, compare book vs live search
 for(const [p,d1,c,n] of [[4,8,5,6],[19,3,9,9],[22,7,2,7],[11,5,5,5]]){
   const b=Array(25).fill(0); b[p]=d1;
   const bk=await run(b,c,n); const lv=await run(b,c,n,{noBook:true,maxN:20000,maxMs:60000});
   console.log(`second: ${d1} at (${Math.floor(p/5)},${p%5}) cur ${c} nxt ${n}`); console.log('   book:',bk.last.book,top(bk.last.Q,b)); console.log('   live:',top(lv.last.Q,b),`(${lv.ms}ms)`);
 }
 // a non-book position still works
 const b3=Array(25).fill(0); b3[0]=1;b3[1]=2; const r3=await run(b3,3,4,{maxN:3000}); console.log('two tiles: book=',!!r3.last.book);
})();
