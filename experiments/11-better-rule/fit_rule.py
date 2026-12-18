# Fits the middle-game rule (13-18 and 8-12 empties) from the experiment-10 log and writes newrule_weights.txt (+ newrule_testpos.txt, used to check the C++ port against this script).
# Needs numpy and scipy.  Usage (from this folder):  python3 fit_rule.py weights/roundK.txt log1 [log2 ...]
#   logs: experiment-10 log and any results/dagger_rN.txt (all pooled).  Writes weights/roundK.txt and weights/roundK.testpos.
import numpy as np, sys, math
from scipy.optimize import minimize
NB=[[(r+dr)*5+c+dc for dr in(-1,0,1) for dc in(-1,0,1) if (dr or dc) and 0<=r+dr<5 and 0<=c+dc<5] for r in range(5) for c in range(5)]
def kind(c):
    r,k=divmod(c,5); n=(r in(0,4))+(k in(0,4)); return n   # 2 corner, 1 edge, 0 inner
SYM=[]
for t in range(8):
    m=[0]*25
    for i in range(25):
        r,c=divmod(i,5); a,b=(c,r) if t&4 else (r,c); rr=4-a if t&1 else a; cc=4-b if t&2 else b; m[i]=rr*5+cc
    SYM.append(m)
def symeq(bd,d,c1,c2):
    if c1==c2: return True
    x=list(bd); y=list(bd); x[c1]=d; y[c2]=d
    return any(all(x[i]==y[m[i]] for i in range(25)) for m in SYM)
def orbit(c):
    r,k=divmod(c,5); r=min(r,4-r); k=min(k,4-k); a,b=sorted((r,k)); return {(0,0):0,(0,1):1,(0,2):2,(1,1):3,(1,2):4,(2,2):5}[(a,b)]
def cluster_info(bd,c,cur):
    seen=set(); stack=[j for j in NB[c] if bd[j]==cur]; ncl=0; mem=set()
    for j in stack:
        if j in mem: continue
        ncl+=1; st=[j]; mem.add(j)
        while st:
            u=st.pop()
            for v in NB[u]:
                if bd[v]==cur and v not in mem: mem.add(v); st.append(v)
    lib=set()
    for u in list(mem)+[c]:
        for v in NB[u]:
            if bd[v]==0 and v!=c: lib.add(v)
    return ncl,len(lib),len(mem)
FN=['gain_cur','gain_nxt','empty_nb','diff_nb','corner','edge','pot*(e-2)/9','nextLoss','minPotAfter','lostOther*k','same_cnt','nxt_cnt','orb1','orb2','orb3','orb4','orb5','cur*emp','cur*corner','cur*edge','ncur_board*emp','e*emp','e*corner','e*edge','clusters','liberties','cluster_size','cur*liberties','cur*clusters']
def feats(bd,cur,nxt,e):
    E=[c for c in range(25) if bd[c]==0]
    gN={c:nxt*sum(1 for j in NB[c] if bd[j]==nxt) for c in E}
    potc={c:sum(bd[j] for j in NB[c]) for c in range(25)}
    gNall=max(gN.values()); kk=1-(8/9)**(e-1); out={}
    for c in E:
        nb=[bd[j] for j in NB[c]]; adj=set(NB[c])
        emp=sum(1 for v in nb if v==0); diff=sum(1 for v in nb if v and v!=cur); pot=sum(nb)
        same=sum(1 for v in nb if v==cur); sn=sum(1 for v in nb if v==nxt)
        gNa=0; minp=1000; anyo=False
        for c2 in E:
            if c2==c: continue
            anyo=True; gNa=max(gNa,gN[c2]+(nxt if (cur==nxt and c2 in adj) else 0)); minp=min(minp,potc[c2]+(cur if c2 in adj else 0))
        if not anyo: gNa=0; minp=0
        cnt=[0]*10
        for v in nb:
            if v: cnt[v]+=1
        lost=max([d*cnt[d] for d in range(1,10) if d!=cur] or [0])
        k=kind(c)
        o=orbit(c); ncl,lib,csz=cluster_info(bd,c,cur); nb_cur=sum(1 for v in bd if v==cur)
        out[c]=[cur*same,nxt*sn,emp,diff,k==2,k==1,(e-2)*pot/9,gNall-gNa,minp,lost*kk,same,sn,o==1,o==2,o==3,o==4,o==5,cur*emp,cur*(k==2),cur*(k==1),nb_cur*emp,e*emp,e*(k==2),e*(k==1),ncl,lib,csz,cur*lib,cur*ncl]
    return out
dec=[]
import sys
OUT=sys.argv[1]; LOGS=sys.argv[2:]
for l in (ln for fn in LOGS for ln in open(fn)):
    p=l.split()
    if p[0]=='A': g,mv,e,cur,nxt,cell,bs=int(p[1]),int(p[2]),int(p[3]),int(p[4]),int(p[5]),int(p[6]),p[7]; m0=m1=cell; est=0.0; D=0
    elif p[0]=='D': g,mv,e,cur,nxt,m0,m1,est,bs=int(p[1]),int(p[2]),int(p[3]),int(p[4]),int(p[5]),int(p[6]),int(p[7]),float(p[8]),p[11]; D=1
    else: continue
    if e<8: continue
    bd=[0 if ch=='.' else int(ch) for ch in bs]
    dec.append(dict(g=g,mv=mv,e=e,cur=cur,nxt=nxt,m0=m0,m1=m1,est=est,D=D,bd=bd))
print(len(dec),"decisions with >=8 empties")
for d in dec: d['F']=feats(d['bd'],d['cur'],d['nxt'],d['e'])
STG={'B (e 13-18)':(13,18),'C (e 8-12)':(8,12)}
def build(ds):
    n=len(ds); X=np.zeros((n,25,len(FN))); M=np.zeros((n,25),bool); y=np.zeros(n,int)
    for i,d in enumerate(ds):
        for c,f in d['F'].items(): X[i,c]=f; M[i,c]=True
        y[i]=d['m1']
    return X,M,y
def fit(X,M,y,w,lam,mu,sd):
    Z=(X-mu)/sd; Z=Z*M[:,:,None]; n=len(y)
    def nll(th):
        s=Z@th; s=np.where(M,s,-1e9); s=s-s.max(1,keepdims=True); ex=np.exp(s)*M; Zs=ex.sum(1); P=ex/Zs[:,None]
        ll=s[np.arange(n),y]-np.log(Zs); f=-(w*ll).sum()/w.sum()+lam*(th@th)
        Ey=(P[:,:,None]*Z).sum(1); g=-(w[:,None]*(Z[np.arange(n),y]-Ey)).sum(0)/w.sum()+2*lam*th
        return f,g
    r=minimize(nll,np.zeros(Z.shape[2]),jac=True,method='L-BFGS-B'); return r.x
def predict(X,M,th,mu,sd):
    Z=(X-mu)/sd; s=np.where(M,Z@th,-1e9); return s.argmax(1)
res={}
for name,(lo,hi) in STG.items():
    ds=[d for d in dec if lo<=d['e']<=hi]; tr=[d for d in ds if d['g']%5!=0]; te=[d for d in ds if d['g']%5==0]
    Xtr,Mtr,ytr=build(tr); Xte,Mte,yte=build(te); mu=Xtr.reshape(-1,len(FN))[Mtr.reshape(-1)].mean(0); sd=Xtr.reshape(-1,len(FN))[Mtr.reshape(-1)].std(0)+1e-9
    print(f"\n=== stage {name}: train {len(tr)} test {len(te)} decisions; old rule agrees with advisor on test: {100*np.mean([d['D']==0 or symeq(d['bd'],d['cur'],d['m0'],d['m1']) for d in te]):.1f}% (all D rows are true disagreements by construction)")
    for wname,wf in(('imitation (all weights 1)',lambda d:1.0),('value-weighted (1+2*max(est,0) on disagreements)',lambda d:1.0+2*max(d['est'],0) if d['D'] else 1.0)):
        w=np.array([wf(d) for d in tr]); th=fit(Xtr,Mtr,ytr,w,1e-3,mu,sd); pr=predict(Xte,Mte,th,mu,sd)
        agree=[(pr[i]==d['m1']) or symeq(d['bd'],d['cur'],int(pr[i]),d['m1']) for i,d in enumerate(te)]
        Dte=[i for i,d in enumerate(te) if d['D']]; Ate=[i for i,d in enumerate(te) if not d['D']]
        fixed=np.mean([agree[i] for i in Dte]); kept=np.mean([agree[i] for i in Ate])
        # known value proxy: new==advisor -> est ; new==old rule -> 0 ; else unknown
        known=0.0; unk=0; 
        for i,d in enumerate(te):
            if not d['D']: 
                if not agree[i]: unk+=1
                continue
            if agree[i]: known+=d['est']
            elif symeq(d['bd'],d['cur'],int(pr[i]),d['m0']): pass
            else: unk+=1
        print(f"  {wname}: agrees with advisor on test {100*np.mean(agree):.1f}%   (fixes {100*fixed:.0f}% of the old rule's disagreements; keeps {100*kept:.0f}% of its agreements)  "
              f"known gain on test {known/ (len(set(d['g'] for d in te))):.2f} pts/game (of {sum(d['est'] for d in te if d['D'])/len(set(d['g'] for d in te)):.2f} available), unknown-outcome decisions {unk}")
        res[(name,wname)]=(th,mu,sd)
    th,mu_,sd_=res[(name,'value-weighted (1+2*max(est,0) on disagreements)')]
    print("  value-weighted weights (per 1 sd of feature):",', '.join(f"{n}={v:+.2f}" for n,v in zip(FN,th)))

import json
with open(OUT,'w') as f:
    for name,(lo,hi) in STG.items():
        th,mu,sd=res[(name,'value-weighted (1+2*max(est,0) on disagreements)')]
        f.write(f"{lo} {hi} "+" ".join(f"{x:.9g}" for x in th)+" "+" ".join(f"{x:.9g}" for x in mu)+" "+" ".join(f"{x:.9g}" for x in sd)+"\n")
with open(OUT.replace('.txt','.testpos'),'w') as f:
    n=0
    for name,(lo,hi) in STG.items():
        th,mu,sd=res[(name,'value-weighted (1+2*max(est,0) on disagreements)')]
        ds=[d for d in dec if lo<=d['e']<=hi and d['g']%5==0][:150]
        X,M,y=build(ds); pr=predict(X,M,th,mu,sd)
        # also report the margin so near-ties can be recognised
        Z=(X-mu)/sd; sc=np.where(M,Z@th,-1e9)
        for i,d in enumerate(ds):
            srt=np.sort(sc[i])[::-1]; f.write(f"{d['e']} {d['cur']} {d['nxt']} {''.join('.' if v==0 else str(v) for v in d['bd'])} {int(pr[i])} {srt[0]-srt[1]:.6f}\n")
print("nfeat",len(FN))
