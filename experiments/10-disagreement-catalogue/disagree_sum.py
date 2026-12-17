# First-pass summary of results/disagree_out.txt (see README.md).  Lines:  A id move e cur nxt cell board | D id move e cur nxt rulesCell advCell est se method board | G id nd score
import collections, math
NB=[[(r+dr)*5+c+dc for dr in(-1,0,1) for dc in(-1,0,1) if (dr or dc) and 0<=r+dr<5 and 0<=c+dc<5] for r in range(5) for c in range(5)]
def kind(c):
    r,k=divmod(c,5); n=(r in(0,4))+(k in(0,4)); return 'corner' if n==2 else 'edge' if n==1 else 'inner'
def feats(bd,c,cur,nxt):
    nb=[bd[j] for j in NB[c]]
    return dict(now=int(cur)*sum(1 for v in nb if v==cur), nxt=int(nxt)*sum(1 for v in nb if v==nxt), emp=sum(1 for v in nb if v=='.'), kind=kind(c),
                same=sum(1 for v in nb if v==cur))
D=[];A=[];games=0
for l in open('results/disagree_out.txt'):
    p=l.split()
    if not p: continue
    if p[0]=='G': games+=1
    elif p[0]=='A': A.append(dict(move=int(p[2]),e=int(p[3])))
    elif p[0]=='D':
        d=dict(g=int(p[1]),move=int(p[2]),e=int(p[3]),cur=int(p[4]),nxt=int(p[5]),m0=int(p[6]),m1=int(p[7]),est=float(p[8]),se=float(p[9]),how=p[10],bd=p[11])
        d['useful']= d['est']>0.3 and (d['se']==0 or d['est']>2*d['se'])
        d['harm']  = d['est']<-0.3 and (d['se']==0 or d['est']<-2*d['se'])
        bd=[int(x) if x!='.' else '.' for x in d['bd']]; bd=[str(x) for x in bd]
        d['fr']=feats(bd,d['m0'],str(d['cur']),str(d['nxt'])); d['fa']=feats(bd,d['m1'],str(d['cur']),str(d['nxt']))
        D.append(d)
print(f"{games} games, {len(D)} disagreements ({len(D)/max(games,1):.1f} per game); useful (advisor clearly better) {sum(d['useful'] for d in D)}, clearly worse {sum(d['harm'] for d in D)}")
print("'useful' = estimated gain over the rules' cell > 0.3 points and > 2 standard errors (exact solves count as certain).\n")
stages=[(1,4),(5,8),(9,12),(13,16),(17,20),(21,25)]
print("stage (moves)   decisions  disagree%   mean est   useful%   |  adv-rules: immediate gain  gain with next digit  empty neighbours | advisor cell: corner/edge/inner %")
for lo,hi in stages:
    dd=[d for d in D if lo<=d['move']<=hi]; na=sum(1 for a in A if lo<=a['move']<=hi); tot=na+len(dd)
    if not dd: continue
    m=lambda f:sum(f(d) for d in dd)/len(dd)
    kc=collections.Counter(d['fa']['kind'] for d in dd)
    print(f"{lo:3d}-{hi:<3d}        {tot:8d}    {100*len(dd)/max(tot,1):5.1f}%    {m(lambda d:d['est']):+6.2f}    {100*m(lambda d:d['useful']):5.1f}%   |   {m(lambda d:d['fa']['now']-d['fr']['now']):+6.2f}              {m(lambda d:d['fa']['nxt']-d['fr']['nxt']):+6.2f}            {m(lambda d:d['fa']['emp']-d['fr']['emp']):+6.2f}    |  "
          f"{100*kc['corner']/len(dd):.0f}/{100*kc['edge']/len(dd):.0f}/{100*kc['inner']/len(dd):.0f}")
print("\nrules' cell kind -> advisor's cell kind (all disagreements, and the 'useful' ones):")
for sel,name in((D,'all'),([d for d in D if d['useful']],'useful')):
    c=collections.Counter((d['fr']['kind'],d['fa']['kind']) for d in sel); print(' ',name,dict(c))
top=sorted(D,key=lambda d:-d['est'])[:12]
print("\nthe 12 largest estimated gains (board before the move; * = advisor's cell, r = rules' cell):")
for d in top:
    print(f"game {d['g']} move {d['move']}  cur {d['cur']} next {d['nxt']}  est {d['est']:+.2f} (se {d['se']:.2f}, {d['how']})")
    for r in range(5):
        print('   '+' '.join(('*' if r*5+c==d['m1'] else 'r' if r*5+c==d['m0'] else d['bd'][r*5+c]) for c in range(5)))
