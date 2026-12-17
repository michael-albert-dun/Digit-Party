import math,collections
pol=collections.defaultdict(dict)
for l in open('results/pol_out.txt'):
    p=l.split()
    if len(p)==7: pol[int(p[0])][int(p[1])]=tuple(map(float,p[2:6]))+(int(p[6]),)   # R, P, H, sd(P-R), F
ex={}
try:
    for l in open('../05-price-of-order/results/gap_out.txt'):
        p=l.split()
        if len(p)==8: ex[(int(p[0]),int(p[1]))]=(float(p[2]),float(p[5]))                # V*, R
except FileNotFoundError: pass
print("e   n   rules  policy   hind   gain(P-R) ±se   price(H-R)   share(P-R)/(H-R)  | exact V*-R on same boards   share of exact")
for e in sorted(pol):
    d=pol[e]; n=len(d); gs=[v[1]-v[0] for v in d.values()]; hs=[v[2]-v[0] for v in d.values()]
    m=sum(gs)/n; se=math.sqrt(sum((x-m)**2 for x in gs)/max(n-1,1)/n) if n>1 else 0
    mh=sum(hs)/n; share=m/mh if mh else 0
    common=[g for g in d if (e,g) in ex]
    if common:
        xs=sum(ex[(e,g)][0]-ex[(e,g)][1] for g in common)/len(common)
        pg=sum(d[g][1]-d[g][0] for g in common)/len(common)
        ext=f"{xs:6.2f} (n={len(common)}, policy gain on these {pg:5.2f})   {pg/xs:5.0%}" if xs else ""
    else: ext=""
    print(f"{e:2d} {n:4d} {sum(v[0] for v in d.values())/n:7.2f} {sum(v[1] for v in d.values())/n:7.2f} {sum(v[2] for v in d.values())/n:7.2f}   {m:6.2f} ±{se:4.2f}   {mh:6.2f}        {share:5.0%}      | {ext}")
