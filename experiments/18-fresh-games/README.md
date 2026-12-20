# 18 - fresh full-game check (has the advisor moved from 92.5%?)
Game ids 10000+ were never used for fitting or for earlier tests.
- `run_fresh.sh [workers=6] [ids=5000] [hours=24] [first=10000]`: for each id, the old advisor (adv3) and the current advisor (adv4, fitted round2 rule) play the same game; prints a one-line running summary to the terminal every 100 finished ids; `python3 fresh_sum.py` gives the full report (absolute percentages, paired gain, pooled with experiment 13's 3,418-game sample).
- `run_js.sh [workers=1] [games=60] [first=10000]`: whole games with the browser engine (`advisor-gui/engine.js` + experiment 17 book, 12 s cap, exact endgames), same ids, needs node; summary line pairs it with the C++ advisor. Catches only gross problems (error ~0.7 pp at 60 games).
Results go to `results/pool_{old,new,js}.txt` (columns: id naive rulesScore advisorScore; JS: id naive score). Percentages are means of per-game score/naive.

## Result (5,000 fresh ids + 60 JS games)
rules 90.40%, old advisor 92.54%, current advisor 92.68% (each +- 0.08); current - old +0.208 +- 0.123 points (+0.14 +- 0.08 pp); pooled with experiment 13's 3,418 games +0.274 +- 0.096 points (+0.17 +- 0.065 pp). JS engine: 92.85% on 60 games, JS - C++ -0.97 +- 1.03 points.
