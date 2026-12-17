import glob,math
r=[]
for f in glob.glob('results/earlier_games/*.txt')+glob.glob('results/parts/*.txt'):
    r+=[tuple(map(int,l.split())) for l in open(f) if len(l.split())==3]
r=list({x[0]:x for x in r}.values()); n=len(r)
d=[x[2]-x[1] for x in r]; m=sum(d)/n; sd=math.sqrt(sum((x-m)**2 for x in d)/(n-1))
print(f"{n} games  rules {sum(x[1] for x in r)/n:.2f}  advisor {sum(x[2] for x in r)/n:.2f}  diff {m:+.2f} +- {sd/math.sqrt(n):.2f}")
