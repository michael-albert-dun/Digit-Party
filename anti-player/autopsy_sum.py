#!/usr/bin/env python3
# Summary of results/autopsy_hind.tsv (made by autopsy.cpp): where do the failures come from?
import sys, math, collections
f = sys.argv[1] if len(sys.argv) > 1 else "results/autopsy_hind.tsv"
cols = "id t outcome H B blockedNext dead tight meanSafe minSafe adjEmpty empties".split()
G = collections.defaultdict(dict)
for l in open(f):
    p = l.split("\t"); r = dict(zip(cols, [float(x) for x in p])); G[int(r["id"])][int(r["t"])] = r
fail = {i: g for i, g in G.items() if g[0]["outcome"] < 25}; ok = {i: g for i, g in G.items() if g[0]["outcome"] == 25}
print(f"{len(G)} games, {len(fail)} failed ({100*len(fail)/len(G):.1f}%)")
print("\n1. When do games fail?  (move index of the first forced pair; the cell placed at that move is the pair)")
c = collections.Counter(int(g[0]["outcome"]) for g in fail.values()); cum = 0
for m in sorted(c): cum += c[m]; print(f"   move {m:2d}: {c[m]:3d} games  (cumulative {100*cum/len(fail):5.1f}%)")
print("\n2. Hindsight survival chance H after each move: mean over games that survived / over games that failed (aligned by move number)")
print("   t    survived   failed(still alive)")
for t in range(0, 24, 2):
    a = [g[t]["H"] for g in ok.values() if t in g]; b = [g[t]["H"] for g in fail.values() if t in g and g[0]["outcome"] > t]
    print(f"  {t:2d}    {sum(a)/len(a):.3f}      {sum(b)/len(b):.3f}   (n={len(b)})" if b else f"  {t:2d}    {sum(a)/len(a):.3f}")
print("\n3. Run-up to a failure at move m: mean H after move m-k (k moves before the pair), failures only")
for k in (1, 2, 3, 4, 6, 8):
    v = [g[int(g[0]["outcome"]) - k]["H"] for g in fail.values() if int(g[0]["outcome"]) - k >= 0]
    print(f"   k={k}: mean H {sum(v)/len(v):.3f}   share with H>=0.8: {100*sum(x>=0.8 for x in v)/len(v):.0f}%   share with H<0.5: {100*sum(x<0.5 for x in v)/len(v):.0f}%   (n={len(v)})")
print("\n4. Failure type (by H three moves before the pair, k=3): 'sudden' H>=0.8 (the last unseen digits did it), 'slow' H<0.5 (the position was already bad), else 'mixed'")
ty = collections.Counter()
for g in fail.values():
    m = int(g[0]["outcome"]); h = g[m - 3]["H"] if m >= 3 else None
    ty["early (m<3)" if h is None else "sudden" if h >= 0.8 else "slow" if h < 0.5 else "mixed"] += 1
for k, v in ty.items(): print(f"   {k:12s} {v:3d}  ({100*v/len(fail):.0f}%)")
print("\n5. Largest one-move drop of H before the pair: where is it?  (k = moves before the pair)")
dk = collections.Counter(); drops = []
for g in fail.values():
    m = int(g[0]["outcome"]); best = (0, None)
    for t in range(1, m):
        d = g[t - 1]["H"] - g[t]["H"]
        if d > best[0]: best = (d, m - t)
    if best[1] is not None: dk[best[1]] += 1; drops.append(best[0])
print("   largest-drop position counts (k):", sorted(dk.items())[:8], "  mean size of that drop %.2f" % (sum(drops) / max(1, len(drops))))
print("\n6. Can simple features at move t predict later failure beyond H?  (AUC, 0.5 = useless; features oriented so >0.5 means riskier)")
def auc(pos, neg):
    if not pos or not neg: return float("nan")
    s = 0
    for x in pos:
        for y in neg: s += (x > y) + 0.5 * (x == y)
    return s / (len(pos) * len(neg))
for t in (6, 10, 14, 17):
    fl = [g[t] for g in fail.values() if t in g and g[0]["outcome"] > t]; sv = [g[t] for g in ok.values() if t in g]
    out = [f"t={t} (n fail {len(fl)}, ok {len(sv)}):"]
    for nm, sg in (("1-H", -1), ("B", 1), ("dead", 1), ("tight", 1), ("meanSafe", -1), ("minSafe", -1), ("adjEmpty", 1)):
        key = "H" if nm == "1-H" else nm
        out.append(f"{nm} {auc([sg*r[key] for r in fl], [sg*r[key] for r in sv]):.3f}")
    print("   " + "  ".join(out))
