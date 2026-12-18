const E=require(process.argv[2]); const b=new Array(25).fill(0); b[0]=3;b[6]=3;b[12]=5;b[18]=5;b[24]=7;b[4]=1;b[20]=6; // 7 tiles, 18 empties
(async()=>{ const t0=Date.now(); let last; await E.solve(b,9,6,p=>{last=p},()=>false,{noBook:true,maxN:1500,maxMs:600000,z:1e9}); console.log(process.argv[2],Date.now()-t0,'ms for',last.n,'futures'); })();
