# Compares the new opening book (results/book_data.txt) with experiment 03's (old rollout rule).  Regrets are in hundredths of a point behind the best cell; 'zz' = filled; 1294+ = capped.
import sys
def load(fn):
    parts = open(fn).read().split(';'); book = {}
    d = '0123456789abcdefghijklmnopqrstuvwxyz'
    for p in parts[1:]:
        k, v = p.split(':'); vals = []
        for i in range(0, len(v), 2):
            a = v[i:i+2]; vals.append(None if a == 'zz' else d.index(a[0]) * 36 + d.index(a[1]))
        book[k] = vals
    return book
old = load('../03-opening-book/results/book_data.txt'); new = load('results/book_data.txt')
for kind, name in (('F', 'first move'), ('S', 'second move')):
    ks = [k for k in new if k[0] == kind and k in old]
    same = diff = 0; loss_old = []; loss_new = []; absd = []; flips = 0
    for k in ks:
        o, n = old[k], new[k]
        cells = [c for c in range(25) if o[c] is not None and n[c] is not None]
        bo = min(cells, key=lambda c: o[c]); bn = min(cells, key=lambda c: n[c])
        if o[bn] <= 0 or bo == bn: same += 1
        else: diff += 1; loss_old.append(o[bn] / 100); loss_new.append(n[bo] / 100)
        for c in cells:
            if o[c] < 1294 and n[c] < 1294: absd.append(abs(o[c] - n[c]) / 100)
    tot = len(ks)
    if not tot: continue
    print(f"{name}: {tot} positions; same best cell (or tied in the old book) in {same} ({same/tot:.0%}); different in {diff}")
    if diff: print(f"   where different: the new best cell was on average {sum(loss_old)/diff:.2f} points behind in the old book; the old best was {sum(loss_new)/diff:.2f} behind in the new")
    print(f"   mean |change in a cell's regret| (cells under the cap): {sum(absd)/len(absd):.3f} points")
