# 04 — value of seeing k digits ahead (lower bounds)

**Question:** how much better can the advisor's search play if k future digits are visible (k = 2 is the real game)?

`kgame.cpp` fixes the first k digits in the rollouts (exact enumeration when the remaining cells ≤ k and ≤ 9). `run_k.sh [cores] [games]` runs k = 2,3,4,5,6,8,10 on identical sequences; `ksum.py` prints the paired table.

**Result (270 games, gain over k=2):** +2.13 (k=3), +3.10 (k=4), +3.96 (k=5), +4.96 (k=6), +6.49 (k=8), +6.55 (k=10).

**Caveats:** these are *lower bounds on the value of k-lookahead* — a one-step improvement over a rule-based continuation, not optimal k-lookahead play. They say nothing about an upper bound for honest (k=2) play. The k=8→10 plateau is partly an artefact of the 9-cell exact-enumeration cap. `ksum.py` percentages use mean naive optimum 146.45.
