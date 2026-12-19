# Positions with 8 and 9 empties (before the move) from experiment 10's advisor games: K of each, evenly spread.
import sys
K8 = int(sys.argv[1]) if len(sys.argv) > 1 else 400; K9 = int(sys.argv[2]) if len(sys.argv) > 2 else 40
seen = {8: [], 9: []}
for l in open("../10-disagreement-catalogue/results/disagree_out.txt"):
    p = l.split()
    if p[0] == "A" and len(p) == 8: e, cur, nxt, bs = int(p[3]), int(p[4]), int(p[5]), p[7]
    elif p[0] == "D" and len(p) == 12: e, cur, nxt, bs = int(p[3]), int(p[4]), int(p[5]), p[11]
    else: continue
    if e in seen: seen[e].append((cur, nxt, bs))
lists = {}
for e, K in ((8, K8), (9, K9)):
    L = seen[e]; step = max(1, len(L) // K)
    lists[e] = [(e,) + x for x in L[::step][:K]]
# interleave so that stopping early leaves a mix of 8s and 9s
out = []; i8 = i9 = 0
while i8 < len(lists[8]) or i9 < len(lists[9]):
    if i9 < len(lists[9]) and (i8 >= len(lists[8]) or i9 * len(lists[8]) <= i8 * len(lists[9])): out.append(lists[9][i9]); i9 += 1
    else: out.append(lists[8][i8]); i8 += 1
with open("results/positions.txt", "w") as f:
    for i, (e, cur, nxt, bs) in enumerate(out): f.write(f"{i} {e} {cur} {nxt} {bs}\n")
print(len(out), "positions")
