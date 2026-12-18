const fs=require('fs'); const which=process.argv[2]; const E=require(which);
const rows=[]; for(const l of fs.readFileSync('/tmp/fit/disagree_out.txt','utf8').split('\n')){ const p=l.split(' '); if(p[0]==='D'||p[0]==='A'){ const e=+p[3]; if(e<9||e>17) continue; const g=+p[1]; if(g%7!==0) continue;
  const cur=+p[4],nxt=+p[5]; const m1=p[0]==='D'?+p[7]:+p[6]; const bs=p[0]==='D'?p[11]:p[7]; rows.push({e,cur,nxt,m1,b:Int8Array.from(bs.split('').map(ch=>ch==='.'?0:+ch))}); } }
const sel=rows.filter((_,i)=>i%6===0).slice(0,60);
(async()=>{ let agree=0; for(const r of sel){ let last; await E.solve(r.b,r.cur,r.nxt,p=>{last=p},()=>false,{noBook:true,maxN:6000,maxMs:60000}); let best=-1,bq=-1e18; for(let c=0;c<25;c++) if(!r.b[c]&&last.Q[c]>bq){bq=last.Q[c];best=c;} if(best===r.m1) agree++; }
  console.log(which,'agrees with the C++ advisor (old-rule rollouts) on',agree,'of',sel.length); })();
