# 12 — the advisor with the fitted rule inside

`adv4.cpp` is `adv3.cpp` (the full advisor: rollout search, exact solve at <= 7 empties) with the fitted middle-game rule from experiment 11 used as the continuation of every rollout
(the old rules still decide outside 8-18 empties). `run_adv4.sh` plays it on game ids 2000.. and `adv4_sum.py` compares each game with the OLD advisor's score for the same id in
`../02-score-distribution/results/dist_all.csv` (paired by sequence; the rules score and naive optimum must match, otherwise the script warns).

Expected effect: small. A first test game already differed by 15 points between the two advisors (rollout noise), so the paired sd may be several points; 2000 games should resolve roughly 0.2-0.4 points.
