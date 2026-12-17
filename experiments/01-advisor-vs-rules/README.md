# 01 — full advisor vs best rule-only policy (first paired comparison)

**Question:** how much does the full advisor (rollout search + exact endgame, `adv.cpp`) beat the best non-search rules on identical digit sequences?

- Game `g` uses the digit sequence from seed `5000000+g`. `adv` prints `g rulesScore advisorScore` per game.
- `run.sh` is the old fixed-stripe runner (keep the worker count constant when resuming). **Superseded by `02-score-distribution`**, which also records the naive optimum and uses a shared job pool.
- `summary.py` prints the paired summary of everything in `results/`.

**Data** (`results/`): `earlier_games/games_0_121.txt` (games 0–121, run earlier) and `parts/part*.txt` (the long Mac run, ids 122–1999; 1303 distinct games in total, with gaps because the worker count changed mid-run, and duplicated lines that are identical — dedupe by id).

**Result:** on the 1303 games the rules average 132.07 and the advisor 134.96: +2.88 ± 0.30, paired sd 10.9 (advisor won 732, tied 86, lost 485). Later data (02, 3303 games) gives +2.95 ± 0.19.
