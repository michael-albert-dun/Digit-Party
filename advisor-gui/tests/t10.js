const fs=require('fs'); const src=fs.readFileSync('engine.js','utf8')+'\n;module.exports.x={compMove,hpolicy,midMove,newRule,ruleMove,QE,gainAt};';
fs.writeFileSync('/tmp/eng_t.js',src); const {compMove,hpolicy,midMove,newRule,ruleMove,QE,gainAt}=require('/tmp/eng_t.js').x;
const pols={
 'p1+endgame':(b,e,d,nx)=> e>=2&&e<=6?ruleMove(QE[e],b,e,d,nx):(e===1?b.indexOf(0):hpolicy(b,d,nx)),
 'p1+mid(e5..17)+endgame':(b,e,d,nx)=> e>=2&&e<=6?ruleMove(QE[e],b,e,d,nx):(e===1?b.indexOf(0):(e<=17?midMove(b,d,nx):hpolicy(b,d,nx))),
 'new':compMove};
for(const [name,f] of Object.entries(pols)){
 let s=1234567; const rnd=()=>{s^=s<<13;s>>>=0;s^=s>>>17;s^=s<<5;s>>>=0;return s/4294967296};
 let tot=0,N=100000;
 for(let g=0;g<N;g++){const seq=[];for(let i=0;i<25;i++)seq.push(1+Math.floor(rnd()*9));const b=new Int8Array(25);let sc=0;
  for(let t=0;t<25;t++){const d=seq[t],nx=t<24?seq[t+1]:0;const c=f(b,25-t,d,nx);sc+=gainAt(b,c,d);b[c]=d;}tot+=sc;}
 console.log(name.padEnd(26),(tot/N).toFixed(2));}
