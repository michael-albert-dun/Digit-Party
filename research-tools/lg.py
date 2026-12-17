import numpy as np, pickle, sys
from scipy.optimize import minimize
from feat import NAMES, regret
def prep(G):
    idx=np.unique(G,return_inverse=True)[1]; return idx, idx.max()+1
def make_loss(X,Y,G,tau,l2):
    idx,n=prep(G)
    # target distribution softmax(Y/tau) within positions
    def seg_softmax(v):
        m=np.full(n,-1e18); np.maximum.at(m,idx,v); ex=np.exp(v-m[idx]); s=np.bincount(idx,ex,minlength=n); return ex/s[idx]
    T=seg_softmax(Y/tau)
    def loss(w):
        u=X@w; m=np.full(n,-1e18); np.maximum.at(m,idx,u); ex=np.exp(u-m[idx]); s=np.bincount(idx,ex,minlength=n)
        logp=u-m[idx]-np.log(s[idx]); P=ex/s[idx]
        L=-(T*logp).sum()/n+l2*(w@w)
        grad=X.T@(P-T)/n+2*l2*w
        return L,grad
    return loss
def fitset(cols,Xtr,Ytr,Gtr,tau=0.4,l2=1e-4):
    idx=[NAMES.index(c) for c in cols]; A=Xtr[:,idx]; mu=A.mean(0); sd=A.std(0)+1e-9
    loss=make_loss((A-mu)/sd,Ytr,Gtr,tau,l2)
    w=minimize(loss,np.zeros(len(idx)),jac=True,method='L-BFGS-B').x
    return idx,w/sd,mu,sd,w
if __name__=='__main__':
    base=['gain','gainN','pot_e','emp','diff']
    sets={'base5':base,'+nextLoss':base+['nextLoss'],'+nextLoss+minPotAfter':base+['nextLoss','minPotAfter'],
          '+nextLoss+minPot+same+curOther':base+['nextLoss','minPotAfter','same','curOther'],'all':list(NAMES)}
    for e in [int(x) for x in sys.argv[1:]]:
        Xtr,Ytr,Gtr,Xte,Yte,Gte=pickle.load(open(f'd3/f{e}.pkl','rb'))
        print(f'\n=== e={e}')
        for name,cols in sets.items():
            idx,ws,mu,sd,w=fitset(cols,Xtr,Ytr,Gtr)
            sc_te=(Xte[:,idx]-mu)/sd@w; sc_tr=(Xtr[:,idx]-mu)/sd@w
            print(f'{name:34s} test regret {regret(sc_te,Yte,Gte):.3f}  train {regret(sc_tr,Ytr,Gtr):.3f}')
            if name in('+nextLoss+minPot+same+curOther','all'): print('     weights (raw units):',{c:round(float(x),3) for c,x in zip(cols,ws)})
