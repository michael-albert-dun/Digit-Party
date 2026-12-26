# independent check of adv.cpp's ADV_VS strategy comparisons (raw boards).   usage: python3 adv_brute_vs.py N pool [A|B]
import sys
from functools import lru_cache
N=int(sys.argv[1]); pool=[int(x) for x in sys.argv[2].split(',')]; objs=sys.argv[3] if len(sys.argv)>3 else 'AB'
cells=[(r,c) for r in range(N) for c in range(N)]; n=len(cells)
nb={i:[j for j,(r2,c2) in enumerate(cells) if j!=i and abs(r2-cells[i][0])<=1 and abs(c2-cells[i][1])<=1] for i in range(n)}
K=len(pool); eps=1e-7; sys.setrecursionlimit(10000)
def better(obj,c,b):
    mw,mt,ml=c; bw,bt,bl=b
    if obj=='A':
        s=mw-ml; bs=bw-bl
        return s>bs+eps or (abs(s-bs)<=eps and mw>bw+eps)
    return mw>bw+eps or (abs(mw-bw)<=eps and mt>bt+eps)
def tri(w,t): return (w,t,1-w-t)
def setup(b):
    rem=list(pool)
    for v in b:
        if v: rem[v-1]-=1
    return rem,[i for i,v in enumerate(b) if v==0]
def legal(b,empt,k): return [c for c in empt if not any(b[x]==k for x in nb[c])]
for obj in objs:
    @lru_cache(None)
    def eq(b):
        rem,empt=setup(b); R=sum(rem)
        if not empt or R==0: return (0.0,1.0)
        W=T=0.0
        for k in range(1,K+1):
            if rem[k-1]<=0: continue
            best=None
            for c in legal(b,empt,k):
                b2=list(b); b2[c]=k; ch=eq(tuple(b2)); cand=(1-ch[0]-ch[1],ch[1],ch[0])
                if best is None or better(obj,cand,best): best=cand
            if best: W+=rem[k-1]/R*best[0]; T+=rem[k-1]/R*best[1]
        return (W,T)
    def evaluate(p1,p2):
        pols=(p1,p2)
        @lru_cache(None)
        def ev(b):
            rem,empt=setup(b); R=sum(rem)
            if not empt or R==0: return (0.0,1.0)
            pl=pols[(n-len(empt))&1]; W=T=0.0
            for k in range(1,K+1):
                if rem[k-1]<=0: continue
                cs=legal(b,empt,k)
                if not cs: continue
                opts=[]
                for c in cs:
                    b2=list(b); b2[c]=k; b2=tuple(b2); ch=ev(b2); e2=eq(b2)
                    opts.append(((1-ch[0]-ch[1],ch[1],ch[0]),(1-e2[0]-e2[1],e2[1],e2[0])))
                if pl=='rand': sel=[o[0] for o in opts]
                elif pl=='br':
                    bi=0
                    for i in range(1,len(opts)):
                        if better(obj,opts[i][0],opts[bi][0]): bi=i
                    sel=[opts[bi][0]]
                else:
                    bi=0
                    for i in range(1,len(opts)):
                        if better(obj,opts[i][1],opts[bi][1]): bi=i
                    sel=[o[0] for o in opts if not better(obj,opts[bi][1],o[1]) and not better(obj,o[1],opts[bi][1])]
                W+=rem[k-1]/R*sum(x[0] for x in sel)/len(sel); T+=rem[k-1]/R*sum(x[1] for x in sel)/len(sel)
            return (W,T)
        return ev((0,)*n)
    for name,a,b in [("equilibrium vs equilibrium","eq","eq"),("equilibrium (1st) vs random (2nd)","eq","rand"),("best response (1st) vs random (2nd)","br","rand"),("random (1st) vs random (2nd)","rand","rand"),("random (1st) vs equilibrium (2nd)","rand","eq"),("random (1st) vs best response (2nd)","rand","br")]:
        w,t=evaluate(a,b); print("BRUTEVS obj=%s %-40s win %.6f tie %.6f loss %.6f"%(obj,name,w,t,1-w-t))
