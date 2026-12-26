#!/usr/bin/env python3
# Summary of results/surv_games.txt: lines "id naive policySurv advisorSurv policyScore advisorScore"; survival = moves made before the first equal pair (25 = never)
import math, os, sys
# usage: survival_advisor_sum.py [games file = results/surv_games.txt] [second games file: adds a paired comparison of the two advisors]
here = os.path.dirname(os.path.abspath(__file__))
def load(f):
    r = {}
    for l in open(f):
        p = l.split()
        if len(p) == 6: r[int(p[0])] = tuple(int(x) for x in p[1:])
    return r
rows = load(sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "results", "surv_games.txt"))
rows2 = load(sys.argv[2]) if len(sys.argv) > 2 else None
n = len(rows)
if n < 2: print("games so far:", n); raise SystemExit
def ms(v):
    m = sum(v) / len(v); s = math.sqrt(sum((x - m) ** 2 for x in v) / (len(v) - 1)); return m, s / math.sqrt(len(v))
ps = [r[1] for r in rows.values()]; as_ = [r[2] for r in rows.values()]; pc = [r[3] for r in rows.values()]; ac = [r[4] for r in rows.values()]
print(f"games: {n}")
for nm, sv, sc in (("policy", ps, pc), ("survival advisor", as_, ac)):
    m, se = ms(sv); m2, se2 = ms(sc)
    print(f"{nm:17s} survival {m:6.3f} +- {se:.3f}   zero-score (survival 25) {100*sum(x==25 for x in sv)/n:5.1f}%   final score {m2:6.3f} +- {se2:.3f}")
d = [a - p for a, p in zip(as_, ps)]; m, se = ms(d)
print(f"advisor - policy survival {m:+6.3f} +- {se:.3f} (paired); advisor longer in {sum(x>0 for x in d)}, shorter in {sum(x<0 for x in d)}, equal in {sum(x==0 for x in d)} games")
fail = [x for x in as_ if x < 25]; fp = [x for x in ps if x < 25]
if fail and fp: print(f"games that fail: advisor {len(fail)} (mean survival {sum(fail)/len(fail):.2f}), policy {len(fp)} (mean survival {sum(fp)/len(fp):.2f})")
if rows2:
    ids = sorted(set(rows) & set(rows2))
    if len(ids) > 1:
        d = [rows[i][2] - rows2[i][2] for i in ids]; m, se = ms(d)
        z1 = sum(rows[i][2] == 25 for i in ids); z2 = sum(rows2[i][2] == 25 for i in ids)
        print(f"first file minus second file, advisor survival on {len(ids)} common games: {m:+.3f} +- {se:.3f}; zero-score games {100*z1/len(ids):.1f}% vs {100*z2/len(ids):.1f}%")
