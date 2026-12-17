import collections, math, statistics as st
res=collections.defaultdict(dict)
for l in open('results/kout.txt'):
    p=l.split()
    if len(p)==3: res[int(p[0])][int(p[1])]=int(p[2])
if 2 not in res: print('no k=2 results yet'); raise SystemExit
NO=146.45   # mean naive optimum (exact table); percentages are approximate
base=res[2]
print(' k  games   mean   vs k=2 (paired, common games)   % of naive opt')
for k in sorted(res):
    ids=[g for g in res[k] if g in base]; n=len(ids)
    if n<3: continue
    m=sum(res[k][g] for g in ids)/n; d=[res[k][g]-base[g] for g in ids]; md=sum(d)/n; se=st.stdev(d)/math.sqrt(n) if k!=2 else 0
    print(f'{k:2d} {n:6d} {m:7.2f}   {md:+6.2f} +- {se:4.2f}                    {100*m/NO:5.1f}%')
