# 02 — distribution of the full advisor's scores (percentage of naive optimum)

**Question:** what does the distribution of the advisor's per-game score look like, and how does it compare with the rules game by game?

- `adv2.cpp` / `adv3.cpp`: full advisor and best rules played side by side on seed `5000000+g`; prints `g naive rulesScore advisorScore`. **Use `adv3`**: it has the exact naive-optimum table (adv2's table was too low for several group sizes, so adv2's recorded naive column is wrong; `dist.py` ignores it and recomputes). `adv3 a b 1 naive` prints only `id naive`.
- `run_dist.sh [workers] [games]` — new games use ids 2000+. Shared pool, resumable. Takes ~20 s per game per core.
- `dist.py` merges these with the 1303 earlier games from `../01-advisor-vs-rules/results`, recomputes naive optima, prints the distribution and writes `results/dist_all.csv` (columns: game, naive_opt, rules_score, advisor_score, advisor_pct, advisor_diff).

**Result (3303 games):** advisor 92.47% of naive optimum per game (se 0.10, sd 5.5, median 93.3%, p5 81.8%, min 65.4%); rules 90.45%. Raw: advisor 135.33, naive 146.15 (long-run mean 146.45). Advisor − rules: +2.95 ± 0.19 points (sd 11.0; 5th/95th percentiles −14/+22). 6.5% of games score exactly 100%.

**Gotchas**
- *Naive optimum = ideal score* (Brignall & Vatter, Math Horizons 2026): each digit's group packed at its maximum pair count M(n), ignoring that groups compete for the same cells. Exact M(n) table for the 5×5 board: 0,0,1,3,6,8,11,14,17,20,23,26,30,33,36,39,43,46,49,53,56,60,63,66,69,72. The *true* maximum is slightly lower in about 5% of games (mean error about 2.5 points there, ≈0.12 points overall = 0.08% of naive), which is ignored throughout.
- Before 17 Dec the code used an inexact table; percentages quoted before then are ~0.3 points too high.
- Report "percentage" as the mean of per-game ratios (God's percentage convention), not the ratio of means (that gives ~92.1%).
