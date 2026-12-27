import sys, math
rows = [tuple(map(int, l.split())) for l in open(sys.argv[1]) if len(l.split()) == 3]
n = len(rows); d = [a - r for _, r, a in rows]; m = sum(d) / n
sd = math.sqrt(sum((x - m) ** 2 for x in d) / (n - 1)) if n > 1 else 0
print("games %d  rule %.3f  advisor %.3f  diff %.3f +- %.3f" % (n, sum(r for _, r, _ in rows) / n, sum(a for _, _, a in rows) / n, m, sd / math.sqrt(n)))
