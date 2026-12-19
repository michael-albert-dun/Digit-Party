import sys, math, collections
mult = sys.argv[1] if len(sys.argv) > 1 else "10"
std = {}
for l in open("../12-advisor-with-fitted-rule/results/parts/pool_round2.txt"):
    p = l.split()
    if len(p) == 4: std[int(p[0])] = (int(p[1]), int(p[3]))
big = {}
for l in open(f"results/pool_big{mult}.txt"):
    p = l.split()
    if len(p) == 4: big[int(p[0])] = (int(p[1]), int(p[2]), int(p[3]))
ids = sorted(g for g in big if g in std)
n = len(ids)
if n < 2: print("games done:", n); sys.exit()
d = [big[g][2] - std[g][1] for g in ids]
m = sum(d) / n; sd = math.sqrt(sum((x - m) ** 2 for x in d) / (n - 1)); se = sd / math.sqrt(n)
nv = sum(big[g][0] for g in ids) / n
print(f"games {n}   standard {sum(std[g][1] for g in ids)/n:.2f}   big x{mult} {sum(big[g][2] for g in ids)/n:.2f}")
print(f"paired gain {m:+.3f} +- {se:.3f} points  ({100*m/nv:+.3f} percentage points; {m/se:.1f} se)   sd of paired difference {sd:.1f}")
q = n // 4
if q >= 20: print("by quarter:", " ".join(f"{sum(d[i*q:(i+1)*q])/q:+.2f}" for i in range(4)))
try:
    ag = dis = 0; by = collections.Counter(); gain = collections.defaultdict(float); cnt = collections.Counter()
    for l in open("results/err_big.txt"):
        p = l.split()
        if len(p) == 6 and p[0] == "g" and int(p[1]) in big: ag += int(p[3]); dis += int(p[5])
    for l in open("results/disagree_big.txt"):
        p = l.split()
        if len(p) == 11 and p[0] == "D" and int(p[1]) in big:
            e = int(p[3]); b = "8-12" if e <= 12 else "13-18" if e <= 18 else "19-25"
            cnt[b] += 1; gain[b] += float(p[9])
    print(f"standard-vs-big choices: agree {ag}, disagree {dis} ({dis/max(1,ag+dis):.1%}); big's own estimate of the value of each switch (points, optimistic):")
    for b in ("19-25", "13-18", "8-12"): print(f"   empties {b}: {cnt[b]} switches, mean est {gain[b]/max(1,cnt[b]):+.3f}")
except FileNotFoundError: pass
