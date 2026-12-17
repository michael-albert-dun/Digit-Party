import csv,collections,statistics as st
D=[];G={}
for l in open('results/traj_out.txt'):
    p=l.split()
    if p and p[0]=='D' and len(p)>=11: D.append(dict(g=p[1],mv=int(p[2]),e=int(p[3]),est=float(p[8]),se=float(p[9])))
    elif p and p[0]=='G' and len(p)==4: G[p[1]]=(int(p[2]),int(p[3]))
done=set(G); D=[d for d in D if d['g'] in done]; n=len(G)
print(f"{n} games, {len(D)} disagreements ({len(D)/n:.1f} per game); mean value of the advisor's choice over the rules' at a disagreement: {st.mean(d['est'] for d in D):+.2f}\n")
print("by move:  decisions disagreed | mean value | share worth >=1 pt | >=2 pts | >=3 pts | negative beyond noise")
for lo,hi in ((1,2),(3,4),(5,6),(7,8),(9,10),(11,12),(13,14),(15,16),(17,18),(19,20),(21,22),(23,25)):
    R=[d for d in D if lo<=d['mv']<=hi]
    if not R: continue
    f=lambda c:100*sum(1 for d in R if c(d))/len(R)
    print(f"  {lo:2d}-{hi:2d}: {len(R):4d} ({100*len(R)/(n*(hi-lo+1)):3.0f}% of decisions) | {st.mean(d['est'] for d in R):+5.2f} | {f(lambda d:d['est']>=1):4.0f}% | {f(lambda d:d['est']>=2):4.0f}% | {f(lambda d:d['est']>=3):4.0f}% | {f(lambda d:d['est']<-2*max(d['se'],1e-9) and d['se']>0):3.0f}%")
per=collections.defaultdict(list)
for d in D: per[d['g']].append(d['est'])
big=[max(per[g]) if per[g] else 0 for g in G]
print("\nPer game: largest single disagreement value (points)")
for t in (0.5,1,2,3,4):
    print(f"  games with some single decision worth >= {t}: {100*sum(1 for b in big if b>=t)/n:4.0f}%")
tot=[sum(x for x in per[g] if x>0) for g in G]
print(f"\nPer game: sum of the positive disagreement values: mean {st.mean(tot):.2f}, median {st.median(tot):.2f}, p90 {sorted(tot)[int(.9*n)]:.2f}")
pos=[g for g in G if sum(x for x in per[g] if x>0)>0]
top3=[sum(sorted([x for x in per[g] if x>0],reverse=True)[:3])/sum(x for x in per[g] if x>0) for g in pos]
base=[min(1,3/len([x for x in per[g] if x>0])) for g in pos]
print(f"Share of a game's total positive value sitting in its 3 largest decisions: mean {100*st.mean(top3):.0f}%  (if each game's gains were spread equally it would be {100*st.mean(base):.0f}%; a bigger gap means a few critical decisions)")
