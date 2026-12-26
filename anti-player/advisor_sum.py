#!/usr/bin/env python3
# Summary of results/adv_games.txt: lines "id naive policyScore advisorScore"
import math, os
f = os.path.join(os.path.dirname(os.path.abspath(__file__)), "results", "adv_games.txt")
rows = {}
for l in open(f):
    p = l.split()
    if len(p) == 4: rows[int(p[0])] = tuple(int(x) for x in p[1:])
n = len(rows)
if n < 2: print("games so far:", n); raise SystemExit
def ms(v):
    m = sum(v) / len(v); s = math.sqrt(sum((x - m) ** 2 for x in v) / (len(v) - 1)); return m, s / math.sqrt(len(v))
pol = [r[1] for r in rows.values()]; adv = [r[2] for r in rows.values()]
d = [a - p for a, p in zip(adv, pol)]
print(f"games: {n}")
m, se = ms(pol); print(f"anti-player policy   mean {m:6.3f} +- {se:.3f}   zero-score games {100*sum(x==0 for x in pol)/n:5.1f}%")
m, se = ms(adv); print(f"anti-advisor         mean {m:6.3f} +- {se:.3f}   zero-score games {100*sum(x==0 for x in adv)/n:5.1f}%")
m, se = ms(d);   print(f"advisor - policy     mean {m:+6.3f} +- {se:.3f}  (paired)")
print("advisor worse than policy in", sum(x > 0 for x in d), "games, better in", sum(x < 0 for x in d), ", equal in", sum(x == 0 for x in d))
print("worst advisor games:", sorted(adv)[-5:])
