#!/usr/bin/env python3
# Summary of results/tune/*.txt (lines "id V"): mean exact success probability at arrival, and the paired difference to the 'plain' variant.  usage: tune_sum.py [first last]
import glob, math, os, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
lo, hi = (int(sys.argv[1]), int(sys.argv[2])) if len(sys.argv) > 2 else (0, 10**9)
R = {}
for f in glob.glob("results/tune/*.txt"):
    d = {}
    for l in open(f):
        p = l.split()
        if len(p) == 2 and lo <= int(p[0]) <= hi: d[int(p[0])] = float(p[1])
    R[os.path.basename(f)[:-4]] = d
if "plain" not in R: print("no 'plain' results yet"); raise SystemExit
base = R["plain"]
print(f"{'variant':12s} {'games':>5s} {'mean V':>8s} {'paired diff vs plain':>24s}   (V = exact success probability of the position reached with E empties; 0 if the game had already failed)")
for tag, d in sorted(R.items(), key=lambda kv: -(sum(kv[1].values()) / max(1, len(kv[1])))):
    ids = sorted(set(d) & set(base)); n = len(ids)
    if n < 2: continue
    m = sum(d[i] for i in ids) / n; diff = [d[i] - base[i] for i in ids]; dm = sum(diff) / n; se = math.sqrt(sum((x - dm) ** 2 for x in diff) / (n - 1) / n)
    print(f"{tag:12s} {n:5d} {m:8.4f}   {dm:+.4f} +- {se:.4f} ({dm/se if se > 0 else 0:+.1f} se)")
