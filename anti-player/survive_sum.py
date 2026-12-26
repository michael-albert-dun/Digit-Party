#!/usr/bin/env python3
# Held-out evaluation of the survival-trained policies (results_survive/ck_*.txt) against the two earlier policies (best.txt, results_zero/ck_2.txt); the same 200,000 uniform boards for all.
import subprocess, glob, os, sys, re
os.chdir(os.path.dirname(os.path.abspath(__file__)))
n = sys.argv[1] if len(sys.argv) > 1 else "200000"
rows = []
for f in ["best.txt", "results_zero/ck_2.txt"] + sorted(glob.glob("results_survive/ck_*.txt")):
    out = subprocess.run(["bin/anti", "eval", f, n], capture_output=True, text=True).stdout.strip()
    m = re.search(r"iteration (\d+), held-out score ([\d.]+) \+- ([\d.]+).*score 0: ([\d.]+)%.*first equal pair ([\d.]+)", out)
    if m: rows.append((float(m.group(5)), float(m.group(4)), float(m.group(2)), f))
    print(out)
for r in rows[:2]: print("reference %-28s moves before first pair %.3f   zero games %.1f%%   mean score %.3f" % (r[3], r[0], r[1], r[2]))
new = [r for r in rows if r[3].startswith("results_survive")]
if new:
    b = max(new); print("best survival-trained: %s  moves before first pair %.3f, zero games %.1f%%, mean score %.3f" % (b[3], b[0], b[1], b[2])); print("show it with:  bin/anti show %s" % b[3])
