"""Independent brute force for the two-player margin game (raw boards, no symmetry, no canonicalisation).
Usage: python3 brute.py R C D   -> first-mover expected margin on an empty R x C board, digits 1..D."""
import sys
from functools import lru_cache
R, C, D = map(int, sys.argv[1:4])
N = R * C
nbrs = [[(i + di) * C + (j + dj) for di in (-1, 0, 1) for dj in (-1, 0, 1)
         if (di or dj) and 0 <= i + di < R and 0 <= j + dj < C] for i in range(R) for j in range(C)]

@lru_cache(maxsize=None)
def V(board, cur, nxt):
    """Mover's best (own future score - opponent's future score); nxt is the opponent's digit (0 if none)."""
    empties = [c for c in range(N) if board[c] == 0]
    best = None
    for c in empties:
        gain = cur * sum(1 for k in nbrs[c] if board[k] == cur)
        nb = board[:c] + (cur,) + board[c + 1:]
        left = len(empties) - 1
        if left == 0:
            val = gain
        else:
            # opponent now has digit nxt and will see a fresh digit x (only matters if they are not on the last cell)
            if left == 1:
                opp = V(nb, nxt, 0)
            else:
                opp = sum(V(nb, nxt, x) for x in range(1, D + 1)) / D
            val = gain - opp
        if best is None or val > best:
            best = val
    return best

root = sum(V((0,) * N, y, x) for y in range(1, D + 1) for x in range(1, D + 1)) / (D * D) if N > 1 else 0
print(f"{R}x{C} digits 1..{D}  first-mover expected margin {root:.12f}")
