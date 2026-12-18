# usage: python3 cmp_rules.py TAG PREVTAG   -- paired rules-vs-rules comparison of two fitted rules using the per-game outputs of experiment 11's run_newrule.sh
import sys,glob,math,os
D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','11-better-rule','results')
def load(tag):
    r={}
    for f in glob.glob(f'{D}/play_{tag}/chunk_*.txt'):
        for l in open(f):
            p=l.split()
            if len(p)==3: r[int(p[0])]=(int(p[1]),int(p[2]))
    return r
a=load(sys.argv[1]); b=load(sys.argv[2]); ids=sorted(set(a)&set(b))
def ms(d): n=len(d); m=sum(d)/n; return m,math.sqrt(sum((x-m)**2 for x in d)/(n-1)/n)
g1=ms([a[i][1]-a[i][0] for i in ids]); g2=ms([a[i][1]-b[i][1] for i in ids])
print(f"{sys.argv[1]}: gain over the old rules {g1[0]:+.3f} +- {g1[1]:.3f};  over {sys.argv[2]} {g2[0]:+.3f} +- {g2[1]:.3f}  ({len(ids)} paired games)")
