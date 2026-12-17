// whole-game check of the continuation policy: JS vs C++ (about 132.45 expected for the new policy)
const fs=require('fs'); const src=fs.readFileSync('engine.js','utf8')+'\n;module.exports.compMove=compMove;module.exports.hpolicy=hpolicy;';
fs.writeFileSync('/tmp/eng_t.js',src); const E=require('/tmp/eng_t.js'); const {gainAt}=E;
let s=1234567; const rnd=()=>{s^=s<<13;s>>>=0;s^=s>>>17;s^=s<<5;s>>>=0;return s/4294967296};
let tot=0,N=60000;
for(let g=0;g<N;g++){const seq=[];for(let i=0;i<25;i++)seq.push(1+Math.floor(rnd()*9));const b=new Int8Array(25);let sc=0;
 for(let t=0;t<25;t++){const d=seq[t],nx=t<24?seq[t+1]:0;const c=E.compMove(b,25-t,d,nx);sc+=gainAt(b,c,d);b[c]=d;}tot+=sc;}
console.log('mean score over',N,'games:',(tot/N).toFixed(2));
