import pandas as pd, numpy as np, sys
df = pd.read_pickle('df.pkl'); P = pd.read_pickle('P.pkl')
df['corner']=(df.cls==0).astype(float); df['edge']=(df.cls==1).astype(float)
df['isgreedy']=(df.gain==df.maxgain)&(df.maxgain>0)
for c in ['lib','nemp','ndiff','nsame']: df[c+'_d']=df[c]*df.d
df['gain_x_lib']=df.gain*df.lib
df['gn_d']=df.gainnext
df['ndiff_gt']= (df.ndiff>0).astype(float)
df['nemp_sq']=df.nemp**2
df['isgreedy']=df.isgreedy.astype(float)
feats=['gain','isgreedy','lib','lib_d','nemp','nemp_d','nemp_sq','ndiff','ndiff_d','nsame','nsame_d','corner','edge','pot','gn_d']
df['QAc']=df.QA-df.groupby('pos').QA.transform('mean')
for f in feats: df[f+'_c']=df[f]-df.groupby('pos')[f].transform('mean')
train = (df.pos%2==0); test=~train
orcB = df[df.oracle==1].set_index('pos').QB
def regret(sel, w, mask_pos=None):
    X=df[[f+'_c' for f in sel]].values; s=pd.Series(X@w,index=df.index)
    ch=s[test].groupby(df.pos[test]).idxmax()
    qb=df.QB.loc[ch.values].values; ob=orcB.loc[ch.index].values
    r=pd.Series(ob-qb,index=ch.index)
    if mask_pos is not None: r=r[r.index.isin(mask_pos)]
    return r.mean(), len(r)
def fit(sel, extra_mask=None):
    m=train if extra_mask is None else train&extra_mask
    X=df.loc[m,[f+'_c' for f in sel]].values; y=df.loc[m,'QAc'].values
    return np.linalg.lstsq(X,y,rcond=None)[0]
def forward(maxk, pos_subset=None, label=''):
    mk = None if pos_subset is None else df.pos.isin(pos_subset)
    sel=[]; 
    for k in range(maxk):
        best=None
        for f in feats:
            if f in sel: continue
            w=fit(sel+[f],mk); r,n=regret(sel+[f],w,pos_subset)
            if best is None or r<best[0]: best=(r,f,w)
        sel.append(best[1]); print(f"  {label} +{best[1]:10s} test regret {best[0]:.3f}  (n={n})")
    w=fit(sel,mk); print("   final weights:",dict(zip(sel,np.round(w,3))))
    return sel
print("heuristic regret on test positions: %.3f ; simple rule %.3f"%(P.regH[P.index%2==1].mean(), P.regS[P.index%2==1].mean()))
S_pos=set(P.index[P.type.str.startswith('S')]); E_pos=set(P.index[P.type.str.startswith('E')])
print("ALL positions:"); forward(7,None,'all')
print("E (some cell gains):"); forward(7,E_pos,'E')
print("S (seed placement):"); forward(6,S_pos,'S')
