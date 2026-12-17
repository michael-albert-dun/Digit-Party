import math,collections
d=collections.defaultdict(dict)
for l in open('results/gap3_out.txt'):
    p=l.split()
    if len(p)==8: d[int(p[0])][int(p[1])]=tuple(map(float,p[2:]))
print("empties    n   price on RULE boards   price on ADVISOR boards   advisor-board minus rule-board (paired)   score-so-far advisor minus rules")
for e in sorted(d):
    v=list(d[e].values()); n=len(v)
    pr=sum(x[0] for x in v)/n; pa=sum(x[1] for x in v)/n; df=[x[1]-x[0] for x in v]; m=sum(df)/n
    se=math.sqrt(sum((x-m)**2 for x in df)/max(n-1,1)/n) if n>1 else 0
    so=sum(x[3]-x[2] for x in v)/n
    print(f"{e:5d} {n:6d}      {pr:6.2f}                 {pa:6.2f}                  {m:+6.2f} ± {se:4.2f}                          {so:+5.2f}")
print("\nIf the price on advisor boards matches the price on rule boards (difference near 0 relative to its error),")
print("the rule-board prices measured earlier are a fair stand-in for the price on boards a near-perfect player reaches.")
