import re, math, collections, sys
fn = sys.argv[1] if len(sys.argv) > 1 else 'results/out.txt'
rows = []
for l in open(fn):
    m = re.match(r"(\d+) e=(\d+) std=(\d+) chosen=(\d+) rule_est_chosen_minus_std=(-?[\d.]+) lvl2_B_diff=(-?[\d.]+) se=([\d.]+)", l)
    if m: rows.append((int(m[2]), m[3] != m[4], float(m[5]), float(m[6]), float(m[7])))
n = len(rows)
if not n: print("no results yet"); raise SystemExit
def agg(rs, label):
    k = len(rs)
    if not k: return
    m = sum(r[3] for r in rs) / k; se = math.sqrt(sum(r[4] ** 2 for r in rs)) / k
    sw = [r for r in rs if r[1]]
    msw = sum(r[3] for r in sw) / max(1, len(sw)); rl = sum(r[2] for r in sw) / max(1, len(sw))
    print(f"{label:>10}: positions {k:3d}  level-2 prefers a different cell in {len(sw):3d} ({len(sw)/k:.0%});  value of following level-2 choice, per position {m:+.3f} +- {se:.3f};  among the switches {msw:+.3f} (rule-continuation estimate of the same switch {rl:+.3f})")
agg(rows, "all")
for lo, hi in ((10, 11), (12, 13), (14, 14)): agg([r for r in rows if lo <= r[0] <= hi], f"e={lo}-{hi}" if hi > lo else f"e={lo}")
