# Summarise results/pol2_out.txt: line = e g sofR sofA  R P H (rule board)  R P H (advisor board)  F
import math,collections
D=collections.defaultdict(list)
for l in open('results/pol2_out.txt'):
    p=l.split()
    if len(p)!=11: continue
    e=int(p[0]); v=list(map(float,p[2:10])); D[e].append(v)
def ms(x):
    n=len(x); m=sum(x)/n; s=math.sqrt(max(sum((a-m)**2 for a in x)/max(n-1,1),0)/n); return m,s
print("empties   n | price proxy H-P: rule boards  advisor boards | paired (advisor-rule) +- se | as % of rule price | score so far (adv-rules) | policy gain P-R: rule  advisor")
for e in sorted(D):
    r=D[e]; n=len(r)
    pr=[x[4]-x[3] for x in r]; pa=[x[7]-x[6] for x in r]; d=[b-a for a,b in zip(pr,pa)]
    sf=[x[1]-x[0] for x in r]; gr=[x[3]-x[2] for x in r]; ga=[x[6]-x[5] for x in r]
    mr=ms(pr)[0]; md,sd=ms(d)
    print(f"{e:5d} {n:5d} |      {mr:6.2f}        {ms(pa)[0]:6.2f}      | {md:+.2f} +- {sd:.2f}        | {100*md/mr:+5.1f}%             | {ms(sf)[0]:+.2f}      | {ms(gr)[0]:.2f}  {ms(ga)[0]:.2f}")
print("\nCompare the 7-9 rows with the exact paired differences (gsum4.py): -0.17, -0.22, -0.34 (i.e. about -4%, -5%, -6% of the rule-board price).")
