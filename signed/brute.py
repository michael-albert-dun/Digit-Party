"""Independent check of the exact solver: plain recursion on the raw board, no symmetry, no dead-cell merging.
python3 brute.py R C D P  -> expected score of the empty board (same quantity as `sg root R C D P`)."""
import sys
from functools import lru_cache
R, C, D, P = map(int, sys.argv[1:5])
N = R * C
NB = [[(i + di) * C + (j + dj) for di in (-1, 0, 1) for dj in (-1, 0, 1) if (di or dj) and 0 <= i + di < R and 0 <= j + dj < C]
      for i in range(R) for j in range(C)]
VALS = [m * s for m in range(1, D + 1) for s in (1, -1)]
def gain(b, c, v):
    s = 0
    for n in NB[c]:
        w = b[n]
        if w and abs(w) == abs(v): s += 1 if (w > 0) == (v > 0) else -1
    return s * abs(v) ** P
@lru_cache(maxsize=None)
def U(b, y):
    e = b.count(0)
    if e == 0: return 0.0
    if e == 1: return V(b, y, 0)
    return sum(V(b, y, x) for x in VALS) / len(VALS)
@lru_cache(maxsize=None)
def V(b, cur, nxt):
    e = b.count(0); best = -1e18
    for c in range(N):
        if b[c]: continue
        v = gain(b, c, cur)
        if e > 1:
            b2 = list(b); b2[c] = cur; v += U(tuple(b2), nxt)
        best = max(best, v)
    return best
b0 = tuple([0] * N)
print("%.12f" % (sum(U(b0, y) for y in VALS) / len(VALS)))
