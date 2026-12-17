# 07 — first divergence between rules and advisor

**What:** for 663 games (191 where the advisor lost ≥14 points to the rules, 172 where it won ≥22, 300 random others; `replay_groups.csv`), play both policies until the first move where their (non-mirror-image) choices differ, then judge that decision with 4000 paired rollouts (exact at ≤ 7 empties). Output `results/replay_out.txt`.

**Result:** the first divergence is early (mean move 2.8) in all groups; estimated advantage ≈ +0.15 in worst, middle and best groups alike — the first disagreement tells you nothing about how the game ends. Only 1 of 191 worst games had a first choice rated clearly worse for the advisor. A systematic move-4 case: with three corners taken the rules play the fourth corner (cell 24) and the advisor prefers the edge-middle (cell 22), worth +0.72 per occurrence.

**Caveat:** after the first divergence the boards differ, so nothing later is comparable — that is why experiment 08 exists. `replay_sum.py` reads `../02-score-distribution/results/dist_all.csv`.
