# Select positions (before the move) from experiment 10's advisor games: K per empties-count in 10..14, evenly spread, one position per game at most.
import sys
K = int(sys.argv[1]) if len(sys.argv) > 1 else 40
seen = {e: [] for e in range(10, 15)}
for l in open("../10-disagreement-catalogue/results/disagree_out.txt"):
    p = l.split()
    if p[0] == "A" and len(p) == 8: e, cur, nxt, bs = int(p[3]), int(p[4]), int(p[5]), p[7]
    elif p[0] == "D" and len(p) == 12: e, cur, nxt, bs = int(p[3]), int(p[4]), int(p[5]), p[11]
    else: continue
    if e in seen: seen[e].append((p[1], cur, nxt, bs))
out = []
for e in range(10, 15):
    L = seen[e]; step = max(1, len(L) // K)
    for x in L[::step][:K]: out.append((e,) + x[1:])
with open("results/positions.txt", "w") as f:
    for i, (e, cur, nxt, bs) in enumerate(out): f.write(f"{i} {e} {cur} {nxt} {bs}\n")
print(len(out), "positions")
