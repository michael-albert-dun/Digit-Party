import itertools, sys
from functools import lru_cache
adj={0:{1,2,3,4},1:{0,2,4},2:{0,1,3},3:{0,2,4},4:{0,1,3}}
def solve(D):
    @lru_cache(None)
    def f(board,cur,nxt):   # board tuple of 5 (0=empty); cur,nxt digits (nxt None if last)
        e=[c for c in range(5) if board[c]==0]
        best=0.0
        for c in e:
            if any(board[n]==cur for n in adj[c]): continue
            b=list(board); b[c]=cur; b=tuple(b)
            if len(e)==1: v=1.0
            elif len(e)==2: v=f(b,nxt,None)
            else: v=sum(f(b,nxt,d) for d in range(1,D+1))/D
            best=max(best,v)
        return best
    tot=sum(f((0,)*5,a,b) for a in range(1,D+1) for b in range(1,D+1))/D/D
    # clairvoyant: exists proper colouring using the multiset
    ok=0
    for seq in itertools.product(range(1,D+1),repeat=5):
        for perm in set(itertools.permutations(seq)):
            if all(perm[a]!=perm[b] for a in adj for b in adj[a]): ok+=1;break
    return tot, ok/D**5
for D in (5,6): print(D, solve(D))
