import numpy as np, csv, pickle, time
from sklearn.neural_network import MLPRegressor
from feat import regret
def load(files):
    B=[];C=[];Cu=[];Nx=[];Y=[];G=[]; gi=0
    for fn in files:
        last=None
        for row in csv.reader(open(fn)):
            g,e,cur,nxt,bs,cell,Q,mc=row
            if (fn,g)!=last: last=(fn,g); gi+=1
            B.append([0 if ch=='.' else int(ch) for ch in bs]); C.append(int(cell)); Cu.append(int(cur)); Nx.append(int(nxt)); Y.append(float(Q)); G.append(gi)
    return np.array(B),np.array(C),np.array(Cu),np.array(Nx),np.array(Y),np.array(G)
def enc(B,C,Cu,Nx):
    n=len(B); X=np.zeros((n,25*10+25+10+10),np.float32)
    B2=B.copy(); B2[np.arange(n),C]=Cu
    for c in range(25): X[np.arange(n),c*10+B2[:,c]]=1
    X[np.arange(n),250+C]=1; X[np.arange(n),275+Cu]=1; X[np.arange(n),285+Nx]=1
    return X
def center(Y,G):
    idx=np.unique(G,return_inverse=True)[1]; return Y-(np.bincount(idx,Y)/np.bincount(idx))[idx]
tr=load(['d4/a8.csv','d4/b8.csv']); te=load(['d3/te8.csv'])
Xtr=enc(*tr[:4]); Xte=enc(*te[:4]); Ytr=center(tr[4],tr[5]); 
Ftr,_,_=pickle.load(open('d4/tr8.pkl','rb')),0,0
(F,_,_)=pickle.load(open('d4/tr8.pkl','rb')); (Fte,_,_)=pickle.load(open('d4/te8.pkl','rb'))
mu=F.mean(0); sd=F.std(0)+1e-9
A=np.hstack([Xtr,(F-mu)/sd]); Bm=np.hstack([Xte,(Fte-mu)/sd])
for name,(a,b) in {'raw board only':(Xtr,Xte),'raw + 33 features':(A,Bm)}.items():
    t=time.time(); m=MLPRegressor(hidden_layer_sizes=(256,128),alpha=1e-3,batch_size=512,learning_rate_init=1e-3,max_iter=25,early_stopping=True,n_iter_no_change=4,random_state=0).fit(a,Ytr)
    print(f'{name:20s} test regret {regret(m.predict(b),te[4],te[5]):.3f}  ({time.time()-t:.0f}s, {m.n_iter_} epochs)',flush=True)
