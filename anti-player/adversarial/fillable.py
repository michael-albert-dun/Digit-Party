# which colour-count patterns (pools) can fill an NxN king board with no equal neighbours?   usage: python3 fillable.py N maxcolours
import sys
N=int(sys.argv[1]); MC=int(sys.argv[2]); n=N*N
nb=[[j for j in range(n) if j!=i and abs(j//N-i//N)<=1 and abs(j%N-i%N)<=1] for i in range(n)]
found=set(); col=[-1]*n
def rec(i,used,cnt):
    if i==n: found.add(tuple(sorted(cnt[:used],reverse=True))); return
    for c in range(min(used+1,MC)):
        if any(col[j]==c for j in nb[i] if j<i): continue
        col[i]=c; cnt[c]+=1; rec(i+1,max(used,c+1),cnt); cnt[c]-=1
    col[i]=-1
rec(0,0,[0]*MC)
for p in sorted(found): print(','.join(map(str,p)))
