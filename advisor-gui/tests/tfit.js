const fs=require('fs'); const E=require('./engine.js');
let n=0,bad=0,near=0;
for(const l of fs.readFileSync('/tmp/p4/weights/round2.testpos','utf8').trim().split('\n')){ const [e,cur,nxt,bs,py,mg]=l.split(' '); const b=Int8Array.from(bs.split('').map(ch=>ch==='.'?0:+ch)); const c=E.fitMove(b,+e,+cur,+nxt); n++; if(c!==+py){ bad++; if(+mg<1e-4) near++; } }
console.log(n,'positions;',bad,'differ from the Python fit (',near,'near-ties )');
