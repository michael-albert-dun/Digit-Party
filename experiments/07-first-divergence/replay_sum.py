import csv,collections,math,statistics as st
grp={r['game']:r['group'] for r in csv.DictReader(open('replay_groups.csv'))}
res={r['game']:r for r in csv.DictReader(open('../02-score-distribution/results/dist_all.csv'))}
rows=[]
for l in open('results/replay_out.txt'):
    p=l.split()
    if len(p)>=12: rows.append(dict(g=p[0],t=int(p[1]),e=int(p[2]),cur=int(p[3]),nxt=int(p[4]),rc=int(p[5]),ac=int(p[6]),est=float(p[7]),se=float(p[8]),how=p[9],board=p[10],fut=p[11]))
print(len(rows),"games replayed\n")
print("group   n   never-differ  mean move of first divergence | mean est. (advisor - rules) at that move | actual game gap")
for G in ('worst','middle','best'):
    R=[r for r in rows if grp.get(r['g'])==G]
    if not R: continue
    D=[r for r in R if r['t']>=0]; nd=len(R)-len(D)
    gap=st.mean(float(res[r['g']]['advisor_score'])-float(res[r['g']]['rules_score']) for r in R)
    print(f"{G:7s} {len(R):4d} {nd:6d}        {st.mean(r['t']+1 for r in D):6.1f}                         {st.mean(r['est'] for r in D):+6.2f}                               {gap:+6.2f}")
print("\nFirst-divergence move number (1-25), by group:")
for G in ('worst','middle','best'):
    R=[r for r in rows if grp.get(r['g'])==G and r['t']>=0]
    h=collections.Counter((r['t']+1-1)//3*3+1 for r in R)
    print(f"  {G:7s}"+"  ".join(f"{k}-{k+2}:{h[k]}" for k in sorted(h)))
print("\nIn the WORST group: how many games had a first decision the rollouts rate as clearly better for the advisor (est>2se),")
print("roughly equal, or clearly worse -- i.e. unlucky futures versus a mistaken choice:")
R=[r for r in rows if grp.get(r['g'])=='worst' and r['t']>=0 and r['how']=='rollout']
good=sum(1 for r in R if r['est']>2*r['se']); bad=sum(1 for r in R if r['est']<-2*r['se']); print(f"  advisor choice clearly better: {good}   about equal: {len(R)-good-bad}   clearly worse (rollout noise or continuation-policy bias): {bad}   (of {len(R)} rollout-evaluated)")
print("\nLargest estimated disagreements (advisor's cell vs rules' cell), with the board:")
for r in sorted(rows,key=lambda r:-abs(r['est']))[:12]:
    print(f"  game {r['g']} ({grp.get(r['g'])}) move {r['t']+1} cur {r['cur']} next {r['nxt']}  rules cell {r['rc']} vs advisor cell {r['ac']}  est {r['est']:+.2f} ±{r['se']:.2f}  board {r['board']}")
