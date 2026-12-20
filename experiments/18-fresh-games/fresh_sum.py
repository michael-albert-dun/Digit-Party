import math, os, sys
mode = sys.argv[1] if len(sys.argv) > 1 else ''
def load(fn, n=4):
    d = {}
    if os.path.exists(fn):
        for l in open(fn):
            p = l.split()
            if len(p) == n: d[int(p[0])] = tuple(int(x) for x in p[1:])
    return d
new = load("results/pool_new.txt"); old = load("results/pool_old.txt")
ids = sorted(set(new) & set(old)); n = len(ids)
if mode == 'count': print(n); raise SystemExit
def mean_se(x):
    m = sum(x) / len(x); s = math.sqrt(sum((v - m) ** 2 for v in x) / max(1, len(x) - 1)); return m, s / math.sqrt(len(x))
if n < 2: print("paired games so far:", n); raise SystemExit
nv = [new[g][0] for g in ids]
pn = [100 * new[g][2] / nv[i] for i, g in enumerate(ids)]; po = [100 * old[g][2] / nv[i] for i, g in enumerate(ids)]; pr = [100 * new[g][1] / nv[i] for i, g in enumerate(ids)]
d = [new[g][2] - old[g][2] for g in ids]; dp = [a - b for a, b in zip(pn, po)]
if mode == 'brief':
    m, se = mean_se(d); print(f"  {n} games: rules {mean_se(pr)[0]:.2f}%, old advisor {mean_se(po)[0]:.2f}%, current advisor {mean_se(pn)[0]:.2f}%; current - old {m:+.2f} +- {se:.2f} points ({mean_se(dp)[0]:+.2f} pp)"); raise SystemExit
print(f"FRESH ids {ids[0]}..{ids[-1]}: {n} paired games")
for nm, x in (("rules alone", pr), ("old advisor", po), ("current advisor", pn)): m, se = mean_se(x); print(f"   {nm:16s} {m:.2f}% +- {se:.2f}")
m, se = mean_se(d); mp, sep = mean_se(dp)
print(f"   current - old: {m:+.3f} +- {se:.3f} points per game  ({mp:+.3f} +- {sep:.3f} percentage points; {m/se:.1f} se)")
# pooled with the earlier paired sample (experiment 13, ids 2000-5417)
E = "../13-close-the-loop/results/three"
o2 = load(f"{E}/pool_old.txt"); r2 = load(f"{E}/pool_round2.txt")
ids2 = sorted(set(o2) & set(r2))
if ids2:
    d2 = [r2[g][2] - o2[g][2] for g in ids2]; nv2 = [r2[g][0] for g in ids2]
    dp2 = [100 * (r2[g][2] - o2[g][2]) / r2[g][0] for g in ids2]
    allp = dp + dp2; alld = d + d2; m, se = mean_se(alld); mp, sep = mean_se(allp)
    print(f"   earlier sample ({len(ids2)} games, ids 2000-5417): {mean_se(d2)[0]:+.3f} +- {mean_se(d2)[1]:.3f} points")
    print(f"   pooled ({len(alld)} games): {m:+.3f} +- {se:.3f} points  ({mp:+.3f} +- {sep:.3f} percentage points)")
# JavaScript engine check (run_js.sh), paired with the current C++ advisor on the same ids
js = load("results/pool_js.txt", 3)
jid = sorted(g for g in js if g in new)
if len(jid) >= 2:
    dj = [js[g][1] - new[g][2] for g in jid]; pj = [100 * js[g][1] / new[g][0] for g in jid]; pc = [100 * new[g][2] / new[g][0] for g in jid]
    m, se = mean_se(dj); a, sa = mean_se(pj); b, sb = mean_se([x - y for x, y in zip(pj, pc)])
    print(f"JS engine (userscript algorithm, with book): {len(jid)} games: {a:.2f}% ; JS - C++ advisor {m:+.2f} +- {se:.2f} points ({b:+.2f} +- {sb:.2f} percentage points)")
