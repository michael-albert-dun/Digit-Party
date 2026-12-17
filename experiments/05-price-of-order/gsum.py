import collections, math, statistics as st
rows=collections.defaultdict(list); seen=set()
for l in open('results/gap_out.txt'):
    p=l.split()
    if len(p)==8 and (p[0],p[1]) not in seen:          # count each position once
        seen.add((p[0],p[1])); rows[int(p[0])].append(tuple(map(float,p[2:7])))   # Vstar, meanS, meanH, meanR, sd(H-S)
print('empties positions | price of unknown order: E[hindsight] - V*   (+- se) | rules shortfall V* - rules | sd of the gap across futures | mean V*')
prev=None
for e in sorted(rows):
    r=rows[e]; n=len(r)
    gap=[x[2]-x[0] for x in r]; gp=[x[2]-x[1] for x in r]; rl=[x[0]-x[3] for x in r]; sdg=[x[4] for x in r]; V=[x[0] for x in r]
    se=lambda v: st.stdev(v)/math.sqrt(len(v)) if len(v)>1 else 0
    m=sum(gap)/n
    inc='' if prev is None else f'  (+{m-prev:.2f} for the extra cell)'
    print(f'{e:5d} {n:9d} | {m:6.2f} +- {se(gap):4.2f}  paired: {sum(gp)/n:6.2f} +- {se(gp):4.2f} | {sum(rl)/n:5.2f} +- {se(rl):4.2f} | {sum(sdg)/n:5.2f} | {sum(V)/n:6.1f}{inc}')
    prev=m
