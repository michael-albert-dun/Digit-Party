import math,os
def load(tag):
    r={}
    f=f'results/three/pool_{tag}.txt'
    if os.path.exists(f):
        for l in open(f):
            p=l.split()
            if len(p)==4: r[int(p[0])]=tuple(map(float,p[1:]))
    return r
old,r2,fin=load('old'),load('round2'),load('final')
fname=open('results/three/final_name.txt').read().strip() if os.path.exists('results/three/final_name.txt') else 'final'
def cmp(a,b,na,nb):
    ids=sorted(set(a)&set(b))
    if len(ids)<2: print(f"{na} vs {nb}: not enough paired games yet"); return
    d=[a[i][2]-b[i][2] for i in ids]; n=len(d); m=sum(d)/n; se=math.sqrt(sum((x-m)**2 for x in d)/(n-1)/n)
    pa=sum(100*a[i][2]/a[i][0] for i in ids)/n; pb=sum(100*b[i][2]/b[i][0] for i in ids)/n
    print(f"{na} minus {nb}: {m:+.2f} +- {se:.2f} points/game ({m/se:+.1f} se), {pa-pb:+.2f} pp of naive ({pa:.2f}% vs {pb:.2f}%), {n} paired games")
print(f"games finished: old {len(old)}, round2 {len(r2)}, {fname} {len(fin)}")
cmp(r2,old,'advisor(round2)','old advisor')
if fin: cmp(fin,old,f'advisor({fname})','old advisor'); cmp(fin,r2,f'advisor({fname})','advisor(round2)')
# the same restricted to ids that all three have
ids=sorted(set(old)&set(r2)&set(fin)) if fin else []
if ids:
    d=[fin[i][2]-r2[i][2] for i in ids]; n=len(d); m=sum(d)/n; se=math.sqrt(sum((x-m)**2 for x in d)/(n-1)/n)
    print(f"  (on the {n} ids that all three have, {fname} minus round2: {m:+.2f} +- {se:.2f})")
