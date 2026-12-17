import pandas as pd, numpy as np
a=pd.read_csv('d_a.csv'); b=pd.read_csv('d_b.csv'); b['pos']+=a.pos.max()+1
df = pd.concat([a,b], ignore_index=True)
g = df.groupby('pos')
df['QAc'] = df.QA - g.QA.transform('mean')
npos = df.pos.nunique()
orc = df[df.oracle==1].set_index('pos'); heu = df[df.heur==1].set_index('pos'); sim = df[df.simple==1].set_index('pos')
P = pd.DataFrame({'m':orc.m,'d':orc.d,'maxgain':orc.maxgain,'cntd':orc.cntd,'regH':orc.QB-heu.QB,'regS':orc.QB-sim.QB,
                  'orc_gain':orc.gain,'heu_gain':heu.gain,'nc':g.size()})
P['type'] = np.where(P.maxgain>0,'E: some cell gains', np.where(P.cntd==0,'S: no gain, digit not on board','O: no gain, digit on board'))
print("positions",npos)
print("overall regret heur %.3f  simple %.3f"%(P.regH.mean(),P.regS.mean()))
t = P.groupby('type').agg(n=('regH','size'),regH=('regH','mean'),regS=('regS','mean'))
t['freq%']=100*t.n/len(P); t['share_of_regret%']=100*t.n*t.regH/(len(P)*P.regH.mean()); print(t.round(3))
E = P[P.maxgain>0].copy()
E['orc_declines_greedy']=E.orc_gain<E.maxgain; E['heu_declines_greedy']=E.heu_gain<E.maxgain
print("\nType E: oracle declines max-gain cell %.1f%% of time; heuristic declines %.1f%%"%(100*E.orc_declines_greedy.mean(),100*E.heu_declines_greedy.mean()))
print(E.groupby(['orc_declines_greedy','heu_declines_greedy']).agg(n=('regH','size'),regH=('regH','mean')).round(3))
print("\nregret by move:"); print(P.groupby('m').regH.mean().round(3).to_string())
print("\nregret by digit (all types):"); print(P.groupby('d').agg(n=('regH','size'),regH=('regH','mean')).round(3).T.to_string())
P.to_pickle('P.pkl'); df.to_pickle('df.pkl')
