import glob,math,sys
DIR=sys.argv[1] if len(sys.argv)>1 else 'results/play'
r=[]
for f in glob.glob(DIR+'/chunk_*.txt'):
    r+=[tuple(map(int,l.split())) for l in open(f) if l.strip()]
d=[b-a for g,a,b in r]; n=len(d); m=sum(d)/n; s=math.sqrt(sum((x-m)**2 for x in d)/(n-1)/n)
mo=sum(a for g,a,b in r)/n; mn=sum(b for g,a,b in r)/n
print(f"{n} paired games: old rules {mo:.3f}, fitted rule {mn:.3f}, difference {m:+.3f} +- {s:.3f} points per game (about {100*m/146.45:.2f}% of the naive optimum)")
print(f"new better in {sum(x>0 for x in d)}, worse in {sum(x<0 for x in d)}, tied in {sum(x==0 for x in d)} games")
