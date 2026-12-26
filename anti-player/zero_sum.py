#!/usr/bin/env python3
# Held-out evaluation of the zero-share-trained policies (results_zero/ck_*.txt) and of the old minimise-the-score policy (best.txt); the same 200,000 uniform boards for all.
import subprocess, glob, os, sys, re
os.chdir(os.path.dirname(os.path.abspath(__file__)))
n = sys.argv[1] if len(sys.argv) > 1 else "200000"
rows = []
for f in ["best.txt"] + sorted(glob.glob("results_zero/ck_*.txt")):
    out = subprocess.run(["bin/anti", "eval", f, n], capture_output=True, text=True).stdout.strip()
    m = re.search(r"iteration (\d+), held-out score ([\d.]+) \+- ([\d.]+).*score 0: ([\d.]+)%", out)
    if m: rows.append((float(m.group(4)), float(m.group(2)), int(m.group(1)), f))
    print(out)
if rows:
    best = max(r for r in rows if r[3] != "best.txt") if any(r[3] != "best.txt" for r in rows) else None
    old = [r for r in rows if r[3] == "best.txt"]
    print("\nold (minimise-score) policy: zero games %.1f%%, mean score %.3f" % (old[0][0], old[0][1]) if old else "")
    if best: print("best zero-trained: %s  zero games %.1f%%, mean score %.3f  (se of the zero share about %.2f points)" % (best[3], best[0], best[1], 100 * (best[0]/100*(1-best[0]/100)/int(n))**0.5))
    if best: print("show it with:  bin/anti show %s" % best[3])
