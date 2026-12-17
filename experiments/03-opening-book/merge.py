import glob, sys
F={}; S={}
for fn in glob.glob('results/parts/*.txt'):
    for l in open(fn):
        p=l.split()
        if not p: continue
        if p[0]=='F' and len(p)==28: F[(p[1],p[2])]=p[3:]
        elif p[0]=='S' and len(p)==30: S[(p[1],p[2],p[3],p[4])]=p[5:]
def enc(v):
    v=int(v)
    if v<0: return 'zz'
    v=min(v,1294); d='0123456789abcdefghijklmnopqrstuvwxyz'; return d[v//36]+d[v%36]
out=['200000,30000']
for k,v in sorted(F.items()): out.append('F'+k[0]+k[1]+':'+''.join(enc(x) for x in v))
for k,v in sorted(S.items()): out.append('S'+''.join(k)+':'+''.join(enc(x) for x in v))
open('results/book_data.txt','w').write(';'.join(out))
print(f'first-move positions {len(F)}/81, second-move positions {len(S)}/4374 -> results/book_data.txt ({len(";".join(out))} chars)')
