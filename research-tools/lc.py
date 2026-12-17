import numpy as np, pickle, time, sys
import lg, feat
from feat import NAMES, regret
from feat2 import NEW
from sklearn.ensemble import HistGradientBoostingRegressor
ALL=list(NAMES)+NEW; lg.NAMES=ALL
Xtr,Ytr,Gtr=pickle.load(open('d4/tr8.pkl','rb')); Xte,Yte,Gte=pickle.load(open('d4/te8.pkl','rb'))
def center(X,Y,G):
    idx=np.unique(G,return_inverse=True)[1]; n=idx.max()+1; c=np.bincount(idx,minlength=n)
    m=np.bincount(idx,Y,minlength=n)/c; Xm=np.stack([np.bincount(idx,X[:,j],minlength=n)/c for j in range(X.shape[1])],1)
    return X-Xm[idx],Y-m[idx]
def sub(npos):
    keep=Gtr<npos  # group ids are contiguous 0..N-1 by position order
    return Xtr[keep],Ytr[keep],Gtr[keep]
Xtc,Ytc=center(Xte,Yte,Gte)
print('positions  | linear27  linear33 | GBM27c   GBM33c')
for npos in [4000,8000,16000,32000,56000]:
    X,Y,G=sub(npos); res=[]
    for ncols in (27,33):
        cols=ALL[:ncols]; idx,ws,mu,sd,w=lg.fitset(cols,X,Y,G)
        res.append(regret((Xte[:,idx]-mu)/sd@w,Yte,Gte))
    Xc,Yc=center(X,Y,G)
    for ncols in (27,33):
        A=np.hstack([X[:,:ncols],Xc[:,:ncols]]); B=np.hstack([Xte[:,:ncols],Xtc[:,:ncols]])
        m=HistGradientBoostingRegressor(learning_rate=0.05,max_iter=400,max_leaf_nodes=31,min_samples_leaf=40,l2_regularization=1.0,random_state=0).fit(A,Yc)
        res.append(regret(m.predict(B),Yte,Gte))
    print(f'{npos:9d}  |  {res[0]:.3f}    {res[1]:.3f}  |  {res[2]:.3f}    {res[3]:.3f}',flush=True)
