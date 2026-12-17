import numpy as np, pickle, csv, sys
from feat import NAMES, demean, regret
def midreg(fn):
    pos={}
    for g,e,cur,nxt,bs,cell,Q,mc in csv.reader(open(fn)):
        p=pos.setdefault(g,[0,None,-1e9]); q=float(Q); p[2]=max(p[2],q)
        if mc=='1': p[1]=q
    return np.mean([p[2]-p[1] for p in pos.values()])
base=['gain','gainN','pot_e','emp','diff']
for e in [int(x) for x in sys.argv[1:]]:
    Xtr,Ytr,Gtr,Xte,Yte,Gte=pickle.load(open(f'd3/f{e}.pkl','rb'))
    Dtr=demean(Xtr,Gtr); Dte=demean(Xte,Gte); ytr=demean(Ytr,Gtr)
    def fit(cols):
        idx=[NAMES.index(c) for c in cols]; A=Dtr[:,idx]; w=np.linalg.lstsq(A,ytr,rcond=None)[0]
        res=ytr-A@w; return w,idx,1-res.var()/ytr.var()
    def tre(cols):
        w,idx,r2=fit(cols); return regret(Xte[:,idx]@w,Yte,Gte),regret(Xtr[:,idx]@w,Ytr,Gtr),r2
    cols=list(base); r=tre(cols)
    print(f'\n=== e={e}  current midgame rule test regret {midreg(f"d3/te{e}.csv"):.3f}')
    print(f'base {cols}: test regret {r[0]:.3f} train {r[1]:.3f} R2 {r[2]:.3f}')
    pool=[n for n in NAMES if n not in cols]
    for step in range(5):
        best=None
        for n in pool:
            w,idx,r2=fit(cols+[n])
            if best is None or r2>best[1]: best=(n,r2)
        cols.append(best[0]); pool.remove(best[0]); r=tre(cols)
        w,idx,_=fit(cols)
        print(f'+ {best[0]:12s} R2 {best[1]:.3f}  test regret {r[0]:.3f} (train {r[1]:.3f})')
    print('  final weights:',{n:round(float(x),3) for n,x in zip(cols,fit(cols)[0])})
