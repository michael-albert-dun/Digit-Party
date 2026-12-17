const {solve}=require('./engine.js');
(async()=>{ const b=new Array(25).fill(0); b[0]=1; b[20]=2; b[24]=3; let last;
 await solve(b,8,8,p=>{last=p;},()=>false,{maxN:20000,maxMs:90000}); const Q=last.Q; let best=-1e18; for(let c=0;c<25;c++) if(!b[c]) best=Math.max(best,Q[c]);
 const rows=[]; for(let c=0;c<25;c++) if(!b[c]) rows.push([best-Q[c],c]); rows.sort((a,b)=>a[0]-b[0]);
 console.log('JS advisor, first 8 (next 8):',rows.slice(0,8).map(r=>`(${Math.floor(r[1]/5)},${r[1]%5}) ${r[0].toFixed(2)}`).join('  '));
})();
