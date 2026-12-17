import numpy as np, pickle, csv, sys
from feat import NAMES
from lg import fitset
e=int(sys.argv[1])
Xtr,Ytr,Gtr,Xte,Yte,Gte=pickle.load(open(f'd3/f{e}.pkl','rb'))
cols=list(NAMES); idx,ws,mu,sd,w=fitset(cols,Xtr,Ytr,Gtr)
sc=((Xte[:,idx]-mu)/sd)@w
pos={}
for g,ee,cur,nxt,bs,cell,Q,mc in csv.reader(open(f'd3/te{e}.csv')):
    pos.setdefault(int(g),{'cur':int(cur),'nxt':int(nxt),'b':bs,'cells':[],'Q':[]}); p=pos[int(g)]; p['cells'].append(int(cell)); p['Q'].append(float(Q))
k=0; R=[]
for g in sorted(pos):
    p=pos[g]; n=len(p['cells']); s=sc[k:k+n]; k+=n; q=np.array(p['Q']); ch=int(np.argmax(s)); R.append((q.max()-q[ch],g,ch,int(np.argmax(q))))
R=np.array(R)
print('e',e,'regret quantiles: share of total regret from positions with regret>1: %.2f, >0.5: %.2f; share of positions with regret>0.05: %.2f'%(R[R[:,0]>1,0].sum()/R[:,0].sum(),R[R[:,0]>0.5,0].sum()/R[:,0].sum(),(R[:,0]>0.05).mean()))
for r,g,ch,bt in sorted(R.tolist(),reverse=True)[:int(sys.argv[2])]:
    p=pos[int(g)]; b=p['b']; q=p['Q']; cells=p['cells']
    print(f'\nregret {r:.2f}  cur {p["cur"]} next {p["nxt"]}  model picks {divmod(cells[int(ch)],5)} (Q {q[int(ch)]:.2f}), oracle picks {divmod(cells[int(bt)],5)} (Q {q[int(bt)]:.2f})')
    for i in range(5): print('   '+' '.join(b[i*5:i*5+5]))
