# independent brute force for adv.cpp: raw boards, no symmetry, no clever key.   usage: python3 adv_brute.py N pool [A|B]
import sys
from functools import lru_cache
N=int(sys.argv[1]); pool=[int(x) for x in sys.argv[2].split(',')]; objs=sys.argv[3] if len(sys.argv)>3 else 'AB'
cells=[(r,c) for r in range(N) for c in range(N)]
nb={i:[j for j,(r2,c2) in enumerate(cells) if j!=i and abs(r2-cells[i][0])<=1 and abs(c2-cells[i][1])<=1] for i in range(len(cells))}
K=len(pool); eps=1e-7; sys.setrecursionlimit(10000)
def better(obj,c,b):
    mw,mt,ml=c; bw,bt,bl=b
    if obj=='A':
        s=mw-ml; bs=bw-bl
        return s>bs+eps or (abs(s-bs)<=eps and mw>bw+eps)
    return mw>bw+eps or (abs(mw-bw)<=eps and mt>bt+eps)
for obj in objs:
    @lru_cache(None)
    def val(b):
        rem=list(pool)
        for v in b:
            if v: rem[v-1]-=1
        R=sum(rem); empt=[i for i,v in enumerate(b) if v==0]
        if not empt or R==0: return (0.0,1.0)
        W=T=0.0
        for k in range(1,K+1):
            if rem[k-1]<=0: continue
            p=rem[k-1]/R; best=None
            for c in empt:
                if any(b[n]==k for n in nb[c]): continue
                b2=list(b); b2[c]=k; ch=val(tuple(b2)); cand=(1-ch[0]-ch[1],ch[1],ch[0])
                if best is None or better(obj,cand,best): best=cand
            if best: W+=p*best[0]; T+=p*best[1]
        return (W,T)
    w,t=val((0,)*len(cells)); print("BRUTE obj=%s  win %.6f  tie %.6f  loss %.6f  states %d"%(obj,w,t,1-w-t,val.cache_info().currsize))
