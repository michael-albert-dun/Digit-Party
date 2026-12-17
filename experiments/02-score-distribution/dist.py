import glob,subprocess,os,statistics as st,math,collections
# Merges the earlier 1303 games (01-advisor-vs-rules) with the games collected here, recomputes every game's naive optimum with the
# EXACT table (adv3 in naive mode; the number recorded in the output files came from an older inexact table and is ignored), and prints the distribution.
here=os.path.dirname(os.path.abspath(__file__)); os.chdir(here)
OLD='../01-advisor-vs-rules/results'
old={}
for f in glob.glob(OLD+'/earlier_games/*.txt')+glob.glob(OLD+'/parts/*.txt'):
    for l in open(f):
        p=l.split()
        if len(p)==3: old[int(p[0])]=(int(p[1]),int(p[2]))     # id, rules score, advisor score
new={}
for f in glob.glob('results/parts/*.txt'):
    for l in open(f):
        p=l.split()
        if len(p)==4: new[int(p[0])]=(int(p[2]),int(p[3]))     # id, naive (ignored), rules score, advisor score  -> keep rules, advisor
allg={**old,**new}
if not allg: raise SystemExit("no games yet")
subprocess.run("source ../common.sh && dp_build adv3 adv3.cpp",shell=True,executable='/bin/bash',check=True)
env=dict(os.environ,DP_PARAMS=os.path.abspath('../../params/p1.txt'))
nv={}
for l in subprocess.run(f"bin/adv3 0 {max(allg)+1} 1 naive",shell=True,capture_output=True,text=True,env=env).stdout.split('\n'):
    p=l.split()
    if len(p)==2: nv[int(p[0])]=int(p[1])
rows={g:(nv[g],r,a) for g,(r,a) in allg.items()}
ids=sorted(rows); n=len(ids)
with open('results/dist_all.csv','w') as o:
    o.write('game,naive_opt,rules_score,advisor_score,advisor_pct,advisor_diff\n')
    for g in ids:
        nvv,r,a=rows[g]; o.write(f'{g},{nvv},{r},{a},{100*a/nvv:.3f},{nvv-a}\n')
def desc(name,x):
    x=sorted(x); m=st.mean(x); sd=st.stdev(x)
    q=lambda p:x[min(len(x)-1,int(p*len(x)))]
    print(f"{name:28s} mean {m:7.2f}  sd {sd:6.2f}  se {sd/math.sqrt(len(x)):5.2f}  min {x[0]:6.1f}  p5 {q(.05):6.1f}  p25 {q(.25):6.1f}  median {q(.5):6.1f}  p75 {q(.75):6.1f}  p95 {q(.95):6.1f}  max {x[-1]:6.1f}")
print(f"{n} games ({sum(1 for g in ids if g<2000)} earlier, {sum(1 for g in ids if g>=2000)} new)")
desc("advisor % of naive opt",[100*rows[g][2]/rows[g][0] for g in ids])
desc("rules   % of naive opt",[100*rows[g][1]/rows[g][0] for g in ids])
desc("advisor raw score",[rows[g][2] for g in ids])
desc("naive optimum",[rows[g][0] for g in ids])
desc("naive - advisor (shortfall)",[rows[g][0]-rows[g][2] for g in ids])
desc("advisor - rules (paired)",[rows[g][2]-rows[g][1] for g in ids])
print("\nadvisor % of naive optimum, histogram (2% bins):")
h=collections.Counter(int(100*rows[g][2]/rows[g][0]//2*2) for g in ids)
for k in sorted(h): print(f"{k:3d}-{k+2:3d}% {h[k]:5d} {'#'*max(1,round(60*h[k]/max(h.values())))}")
print("\nshortfall (naive - advisor) histogram (5-point bins):")
h=collections.Counter(int((rows[g][0]-rows[g][2])//5*5) for g in ids)
for k in sorted(h): print(f"{k:4d}..{k+4:<4d} {h[k]:5d} {'#'*max(1,round(60*h[k]/max(h.values())))}")
print("\nrows saved to results/dist_all.csv")
