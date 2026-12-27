"""python3 summarize.py OUTDIR  -> strength of A over B (seat-averaged margin) and the first-mover advantage."""
import sys, glob, math
rows = []
for fn in glob.glob(sys.argv[1] + "/*.txt"):
    for line in open(fn):
        p = line.split()
        if len(p) >= 5: rows.append(tuple(map(int, p[:5])))  # self-play lines carry two extra columns
n = len(rows)
if n == 0: sys.exit("no results")
def stats(xs):
    m = sum(xs) / len(xs); v = sum((x - m) ** 2 for x in xs) / max(1, len(xs) - 1); return m, math.sqrt(v / len(xs))
# per sequence: m1 = A-B margin with A first, m2 = A-B margin with A second
strength = [((a1 - b1) + (a2 - b2)) / 2 for _, a1, b1, a2, b2 in rows]
seat = [((a1 - b1) - (a2 - b2)) / 2 for _, a1, b1, a2, b2 in rows]   # first-mover margin, averaged over the two games
sa = [(a1 + a2) / 2 for _, a1, b1, a2, b2 in rows]; sb = [(b1 + b2) / 2 for _, a1, b1, a2, b2 in rows]
wins = sum(1 for x in strength if x > 0); losses = sum(1 for x in strength if x < 0)
ms, se1 = stats(strength); mf, se2 = stats(seat)
print(f"{n} sequences: A beats B by {ms:+.2f} +- {se1:.2f} points/game   (A {sum(sa)/n:.1f}, B {sum(sb)/n:.1f}; A ahead {wins}, behind {losses}, level {n-wins-losses})")
print(f"first-mover advantage {mf:+.2f} +- {se2:.2f} points/game")
