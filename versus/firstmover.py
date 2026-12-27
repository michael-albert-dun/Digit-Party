"""python3 firstmover.py OUTDIR -> first-mover advantage from a self-play run (arena A A ...), split by whether the
first two digits are equal. Margin = first mover's score minus second mover's, per game."""
import sys, glob, math
rows = []
for fn in glob.glob(sys.argv[1] + "/*.txt"):
    for line in open(fn):
        p = line.split()
        if len(p) == 7: rows.append(tuple(map(int, p)))
if not rows: sys.exit("no self-play results (need lines with 7 columns)")
def stats(xs):
    n = len(xs)
    if n == 0: return float("nan"), float("nan"), 0
    m = sum(xs) / n; v = sum((x - m) ** 2 for x in xs) / max(1, n - 1); return m, math.sqrt(v / n), n
def show(label, xs):
    m, se, n = stats(xs); print(f"{label:<34} n={n:5d}  first mover ahead by {m:+6.2f} +- {se:.2f}")
margin = lambda r: r[1] - r[2]
show("all sequences", [margin(r) for r in rows])
same = [r for r in rows if r[5] == r[6]]; diff = [r for r in rows if r[5] != r[6]]
show("first two digits equal", [margin(r) for r in same])
show("first two digits different", [margin(r) for r in diff])
show("  ... differing by 1 (adjacent values)", [margin(r) for r in diff if abs(r[5] - r[6]) == 1])
tot = [r[1] + r[2] for r in rows]; print(f"total points per game: {sum(tot)/len(tot):.1f}; first mover {sum(r[1] for r in rows)/len(rows):.1f}, second {sum(r[2] for r in rows)/len(rows):.1f}")
print("by the first digit placed:")
for d in range(1, 10): show(f"  first digit {d}", [margin(r) for r in rows if r[5] == d])
