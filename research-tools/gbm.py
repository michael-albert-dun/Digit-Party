import numpy as np, pickle, sys, time
from sklearn.ensemble import HistGradientBoostingRegressor
from feat import NAMES, regret
from lg import fitset
for e in [int(x) for x in sys.argv[1:]]:
    Xtr,Ytr,Gtr,Xte,Yte,Gte=pickle.load(open(f'd3/f{e}.pkl','rb'))
    def center(X,Y,G):
        idx=np.unique(G,return_inverse=True)[1]; n=idx.max()+1
        m=np.bincount(idx,Y,minlength=n)/np.bincount(idx,minlength=n); Xm=np.zeros((n,X.shape[1]))
        for j in range(X.shape[1]): Xm[:,j]=np.bincount(idx,X[:,j],minlength=n)/np.bincount(idx,minlength=n)
        return X-Xm[idx], Y-m[idx]
    Xc,Yc=center(Xtr,Ytr,Gtr); Xtc,Ytc=center(Xte,Yte,Gte)
    npos=len(np.unique(Gtr)); print(f'\n=== e={e}  train rows {len(Ytr)} positions {npos}  test positions {len(np.unique(Gte))}')
    idx,ws,mu,sd,w=fitset(list(NAMES),Xtr,Ytr,Gtr)
    print('linear all-features test regret %.3f'%regret((Xte[:,idx]-mu)/sd@w,Yte,Gte))
    for name,XA,XB in [('raw',Xtr,Xte),('raw+centered',np.hstack([Xtr,Xc]),np.hstack([Xte,Xtc]))]:
        for lr,it,leaf in [(0.05,300,15)]:
            t=time.time(); m=HistGradientBoostingRegressor(learning_rate=lr,max_iter=it,max_leaf_nodes=leaf,min_samples_leaf=40,l2_regularization=1.0,random_state=0).fit(XA,Yc)
            print(f'GBM {name:13s} test regret {regret(m.predict(XB),Yte,Gte):.3f} train {regret(m.predict(XA),Ytr,Gtr):.3f}  ({time.time()-t:.0f}s)')
