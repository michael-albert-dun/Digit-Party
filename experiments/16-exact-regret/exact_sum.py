import re, math
rows = []
for l in open("results/out.txt"):
    m = re.match(r"(\d+) e=(\d+) cur=(\d+) nxt=(\d+) adv=(\d+) fit=(\d+) old=(\d+) best=(\d+) regret_adv=([\d.]+) regret_fit=([\d.]+) regret_old=([\d.]+) Q=.*\| (\S+)", l)
    if m: rows.append(dict(i=int(m[1]), e=int(m[2]), cur=int(m[3]), nxt=int(m[4]), adv=float(m[9]), fit=float(m[10]), old=float(m[11]), bs=m[12]))
def stats(rs, key):
    x = sorted(r[key] for r in rs); n = len(x); mean = sum(x) / n; se = math.sqrt(sum((v - mean) ** 2 for v in x) / max(1, n - 1) / n)
    return f"mean {mean:.3f}+-{se:.3f}  wrong {sum(v > 1e-6 for v in x)/n:.0%}  >0.5: {sum(v > .5 for v in x)/n:.1%}  >1: {sum(v > 1 for v in x)/n:.1%}  p95 {x[int(.95*(n-1))]:.2f}  max {x[-1]:.2f}  share of total from worst 10%: {sum(x[int(.9*n):])/max(sum(x),1e-9):.0%}"
for e in (8, 9, None):
    rs = [r for r in rows if e is None or r["e"] == e]
    if not rs: continue
    print(f"--- {'all' if e is None else str(e)+' empties'}: {len(rs)} positions")
    for key, nm in (("adv", "advisor"), ("fit", "fitted rule"), ("old", "old rules")): print(f"   {nm:12s}", stats(rs, key))
print("\nworst advisor regrets (empties cur nxt regret board):")
for r in sorted(rows, key=lambda r: -r["adv"])[:12]: print("  ", r["e"], r["cur"], r["nxt"], f'{r["adv"]:.2f}', r["bs"])
