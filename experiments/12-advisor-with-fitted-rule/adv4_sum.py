# Paired comparison: advisor with the fitted rule (results/parts/pool_<name>.txt: game naive rules newAdvisor) vs the old advisor (../02-score-distribution/results/dist_all.csv).
import sys,csv,math
name=sys.argv[1] if len(sys.argv)>1 else 'round2'
old={}
for r in csv.DictReader(open('../02-score-distribution/results/dist_all.csv')):
    old[int(r['game'])]=(float(r['naive_opt']),float(r['rules_score']),float(r['advisor_score']))
new={}
for l in open(f'results/parts/pool_{name}.txt'):
    p=l.split()
    if len(p)==4: new[int(p[0])]=tuple(map(float,p[1:]))
ids=sorted(g for g in new if g in old)
if not ids: print("no overlapping games yet"); sys.exit()
bad=sum(1 for g in ids if abs(old[g][0]-new[g][0])>1e-9 or abs(old[g][1]-new[g][1])>1e-9)
if bad: print(f"WARNING: {bad} games where naive optimum or rules score differ between the two runs (different game definition?)")
d=[new[g][2]-old[g][2] for g in ids]; n=len(d); m=sum(d)/n; s=math.sqrt(sum((x-m)**2 for x in d)/max(n-1,1)/n)
pn=[100*new[g][2]/new[g][0] for g in ids]; po=[100*old[g][2]/old[g][0] for g in ids]
print(f"{n} paired games ({name}):")
print(f"  old advisor {sum(old[g][2] for g in ids)/n:.2f}   advisor with fitted rule {sum(new[g][2] for g in ids)/n:.2f}   difference {m:+.2f} +- {s:.2f} points per game")
print(f"  per-game % of naive optimum: old {sum(po)/n:.2f}%   new {sum(pn)/n:.2f}%   difference {sum(pn)/n-sum(po)/n:+.2f} points of percentage")
print(f"  new better in {sum(x>0 for x in d)}, worse in {sum(x<0 for x in d)}, equal in {sum(x==0 for x in d)} games; sd of paired difference {math.sqrt(sum((x-m)**2 for x in d)/max(n-1,1)):.1f}")
