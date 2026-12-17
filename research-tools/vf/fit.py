import numpy as np, sys
files=sys.argv[2:]; out=sys.argv[1]
D=np.vstack([np.loadtxt(f) for f in files]); NF=D.shape[1]-2
W=np.zeros((26,NF+1))
print("e  n   R2   resid_sd  sd_label")
for e in range(1,25):
    X=D[D[:,0]==e]; A=np.hstack([X[:,1:1+NF],np.ones((len(X),1))]); y=X[:,-1]
    mu=A.mean(0); sd=A.std(0); sd[sd==0]=1; sd[-1]=1; mu[-1]=0
    Z=(A-mu)/sd; lam=1e-3*len(X)
    w=np.linalg.solve(Z.T@Z+lam*np.eye(NF+1)*np.r_[np.ones(NF),0],Z.T@y)
    wr=w/sd; b0=w[-1]-np.sum(w[:-1]*mu[:-1]/sd[:-1]); W[e,:NF]=wr[:NF]; W[e,NF]=b0
    r=y-A@W[e]; print(e,len(X),"%.3f %.2f %.2f"%(1-r.var()/y.var(),r.std(),y.std()))
np.savetxt(out,W,fmt="%.6f")
