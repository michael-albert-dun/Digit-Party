import numpy as np, csv, sys, pickle
from multiprocessing import Pool
from feat import NB, feats, NAMES
NEW=['S1','S2','HH','sharedLib','sharedW','curSharedLib']
def newfeats(b,cur,c):
    b2=list(b); b2[c]=cur
    m1=[0]*25; m2=[0]*25; hh=0
    for x in range(25):
        if b2[x]: continue
        cnt={}
        for v in NB[x]:
            if b2[v]: cnt[b2[v]]=cnt.get(b2[v],0)+1
        vals=sorted((d*k for d,k in cnt.items()),reverse=True)
        if vals: m1[x]=vals[0]
        if len(vals)>1: m2[x]=vals[1]
        if sum(1 for d in cnt if d>=6)>=2: hh+=1
    # cluster of the placed cell
    seen={c}; st=[c]; lib=set()
    while st:
        x=st.pop()
        for y in NB[x]:
            if b2[y]==cur and y not in seen: seen.add(y); st.append(y)
            elif b2[y]==0: lib.add(y)
    shared=[x for x in lib if m2[x]>0]
    return [sum(m1),sum(m2),hh,len(shared),sum(m2[x] for x in shared),cur*len(shared)]
def rows(args):
    fn,gs=args
    out=[]
    for g,p in gs:
        for k,c in enumerate(p['cells']):
            out.append((g,feats(p['b'],p['cur'],p['nxt'],p['e'],c)+newfeats(p['b'],p['cur'],c),p['Q'][k]))
    return out
def build(files,tag):
    pos={}
    for fi,fn in enumerate(files):
        for row in csv.reader(open(fn)):
            g,e,cur,nxt,bs,cell,Q,mc=row; key=(fi,int(g))
            p=pos.setdefault(key,{'e':int(e),'cur':int(cur),'nxt':int(nxt),'b':[0 if ch=='.' else int(ch) for ch in bs],'cells':[],'Q':[]})
            p['cells'].append(int(cell)); p['Q'].append(float(Q))
    items=list(pos.items()); ch=[items[i::16] for i in range(16)]
    with Pool(2) as pl: res=pl.map(rows,[(None,c) for c in ch])
    X=[];Y=[];G=[]
    gid={k:i for i,(k,_) in enumerate(items)}
    for r in res:
        for k,f,q in r: X.append(f); Y.append(q); G.append(gid[k])
    X=np.array(X,float);Y=np.array(Y);G=np.array(G)
    pickle.dump((X,Y,G),open(f'd4/{tag}.pkl','wb')); print(tag,X.shape,len(set(G)))
if __name__=='__main__':
    build(['d3/te8.csv'],'te8')
    build(['d4/a8.csv','d4/b8.csv'],'tr8')
