import numpy as np, sys, csv, itertools
NB=[]
for r in range(5):
    for c in range(5):
        NB.append([ (r+dr)*5+c+dc for dr in(-1,0,1) for dc in(-1,0,1) if (dr or dc) and 0<=r+dr<5 and 0<=c+dc<5])
CLS=[0 if (i//5 in(0,4) and i%5 in(0,4)) else 1 if (i//5 in(0,4) or i%5 in(0,4)) else 2 for i in range(25)]
def liberties(b,c,d):
    seen=set();lib=set();st=[]
    for v in NB[c]:
        if b[v]==d and v not in seen: seen.add(v);st.append(v)
    while st:
        x=st.pop()
        for y in NB[x]:
            if y==c: continue
            if b[y]==d and y not in seen: seen.add(y);st.append(y)
            elif b[y]==0: lib.add(y)
    return len(lib),len(seen)
NAMES=['gain','gainN','pot_e','emp','diff','same','edge','corner','lib','clsize','nbrEmptyPot','minPotAfter','zeroAfter','isoAfter','nextLoss','curOther','curOtherCnt','cur_emp','cur_diff','cur_same','potraw','nn','potMax','potMaxK','lostOther','lostOtherK','nbrBigEmpty']
def feats(b,cur,nxt,e,c):
    nb=NB[c]; E=[i for i in range(25) if b[i]==0]
    gain=cur*sum(b[v]==cur for v in nb); gainN=nxt*sum(b[v]==nxt for v in nb)
    pot=sum(b[v] for v in nb); emp=sum(b[v]==0 for v in nb); diff=sum(b[v]!=0 and b[v]!=cur for v in nb); same=sum(b[v]==cur for v in nb)
    lib,cs=liberties(b,c,cur)
    def potc(i,after):
        return sum(b[v] for v in NB[i])+(cur if after and c in NB[i] else 0)
    nbrEmptyPot=sum(potc(v,False) for v in nb if b[v]==0)
    rest=[i for i in E if i!=c]
    pots=[potc(i,True) for i in rest]
    minPot=min(pots) if pots else 0
    zero=sum(p==0 for p in pots)
    iso=sum(all(b[v]!=0 or v==c for v in NB[i]) for i in rest)
    gN_all=max((nxt*sum(b[v]==nxt for v in NB[i]) for i in E),default=0)
    gN_after=max((nxt*sum(b[v]==nxt for v in NB[i])+(nxt if (cur==nxt and c in NB[i]) else 0) for i in rest),default=0)
    cur_other=max((cur*sum(b[v]==cur for v in NB[i]) for i in rest),default=0)
    cur_cnt=sum(sum(b[v]==cur for v in NB[i])>0 for i in rest)
    cnt={}
    for v in nb:
        if b[v]: cnt[b[v]]=cnt.get(b[v],0)+1
    potMax=max((d*k for d,k in cnt.items()),default=0)
    lost=max((d*k for d,k in cnt.items() if d!=cur),default=0)
    kk=1-(8/9.0)**(e-1)
    # best-digit potential of the empty neighbours (room for a big cluster)
    nbe=sum(max((d*sum(b[w]==d for w in NB[v]) for d in range(1,10)),default=0) for v in nb if b[v]==0)
    return [gain,gainN,(e-2)*pot/9.0,emp,diff,same,CLS[c]==1,CLS[c]==0,lib,cs,nbrEmptyPot,minPot,zero,iso,gN_all-gN_after,cur_other,cur_cnt,cur*emp,cur*diff,cur*same,pot,len(nb),potMax,potMax*kk,lost,lost*kk,nbe]
def load(fn):
    pos={}
    for row in csv.reader(open(fn)):
        g,e,cur,nxt,bs,cell,Q,mc=row
        pos.setdefault(int(g),{'e':int(e),'cur':int(cur),'nxt':int(nxt),'b':[0 if ch=='.' else int(ch) for ch in bs],'cells':[],'Q':[],'mid':None})
        p=pos[int(g)]; p['cells'].append(int(cell)); p['Q'].append(float(Q))
        if mc=='1': p['mid']=int(cell)
    X=[];Y=[];G=[];MID=[]
    for g,p in pos.items():
        for k,c in enumerate(p['cells']):
            X.append(feats(p['b'],p['cur'],p['nxt'],p['e'],c)); Y.append(p['Q'][k]); G.append(g)
        MID.append(p['mid'] in p['cells'] and p['cells'].index(p['mid']))
    return np.array(X,float),np.array(Y),np.array(G),np.array(MID)
def demean(X,G):
    idx=np.unique(G,return_inverse=True)[1]; n=idx.max()+1
    cnt=np.bincount(idx,minlength=n)
    Xd=X.copy()
    if X.ndim==1: return X-np.bincount(idx,X,minlength=n)[idx]/cnt[idx]
    for j in range(X.shape[1]): Xd[:,j]=X[:,j]-np.bincount(idx,X[:,j],minlength=n)[idx]/cnt[idx]
    return Xd
def regret(score,Y,G):
    # mean regret of argmax score per position (ties broken by first)
    idx=np.unique(G,return_inverse=True)[1]; tot=0;n=idx.max()+1
    order=np.argsort(idx,kind='stable'); 
    starts=np.r_[0,np.cumsum(np.bincount(idx))]
    for i in range(n):
        s=order[starts[i]:starts[i+1]]; tot+=Y[s].max()-Y[s][np.argmax(score[s])]
    return tot/n
if __name__=='__main__':
    es=[int(x) for x in sys.argv[1:]]
    import pickle
    for e in es:
        Xtr,Ytr,Gtr,_=load(f'd3/tr{e}.csv'); Xte,Yte,Gte,_=load(f'd3/te{e}.csv')
        pickle.dump((Xtr,Ytr,Gtr,Xte,Yte,Gte),open(f'd3/f{e}.pkl','wb'))
        print('e',e,Xtr.shape,Xte.shape)
