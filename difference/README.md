# Difference Digit Party

Solo Digit Party with digits 1-9 where a pair of adjacent digits (a, b) scores |a - b|. Placing a digit scores the sum over its
already-placed neighbours (8-adjacency, 5x5 board, 72 adjacent pairs). Digits are i.i.d. uniform; the current and next digit are visible.

## Results (4000 paired held-out games, seeds 1000000+, except where stated)
| policy | mean | share of mean hindsight optimum (295.6) |
|---|---|---|
| random | 213.4 (exact 72*240/81 = 213.3) | 72% |
| greedy (tie-breaks 0/1/2) | 237.9 / 238.1 / 244.3 (seeds 1-4000) | 80-83% |
| initial rule (gain + AVG[d] * empty neighbours) | 249.2 (seeds 1-4000) | 84% |
| depth-2 expectimax, exact at <= 5 empties | 254.7 (100 games) | 86% |
| tuned rule `params/p1.txt` (run_tune, 6 x 15 min) | 275.9 | 93.3% |
| refit rule `params/fit_r4.txt` (run_loop, 4 rounds; plateau after round 1) | 277.1 | 93.7% |
| advisor (100 rollouts, exact <= 5 empties) over `p1.txt`, 2000 games ids 100000+ | 284.4 vs rule 276.1: +8.22 +- 0.18 (better in 1661, equal 58, worse 281) | 96.2% |

Hindsight references (the final score depends only on which digit ends in which cell, not on the order, so the hindsight optimum is the
best arrangement of the 25 digits): threshold bound (`bound.h`) mean 305.7; simulated-annealing optimum mean 295.6 on 100 sequences
(12 restarts x 1.5M swaps gave 295.61, 4 x 0.4M gave 295.56, so it has converged; it is a lower bound on the true optimum, not a proof).
The bound is about 10 points too high on every sequence because the best cut for each of the 8 thresholds cannot be nested.
Ablations of the fit_r4 rule: without the H2 terms 263.5, without H1 275.6, without the next-digit term 276.5, without all three 256.6.
Best structure found: high/low stripes in alternate columns or rows (52 of the 72 pairs then cross between a high and a low digit;
a checkerboard gives only 40).

## Files
- `dg.h`, `dg.cpp` exact solver (symmetry group of 16: 8 board symmetries x complement d -> 10-d), checked against `brute.py`
  and (bound table) a brute force over 2^25 cell sets. Exact solves: 6 empties 0.4 s, 7 empties 2-5 s, 8 empties 25-40 s.
- `heur.h` the 55-number rule; `bound.h` the bound table; `play.cpp` baselines; `tune.cpp`/`run_tune.sh` resumable parallel tuner
- `advisor.cpp`/`run_adv.sh` rollout advisor against the rule; `labels.cpp`, `fit.cpp`, `run_loop.sh` refit loop (advisor labels -> rule)
- `advisor-gui/` the playable page (`build.py` embeds `engine.js` into `template.html`)

All long jobs take worker/thread counts as arguments and print a progress line about every 10 minutes.

## Running (on the Mac, from this directory)
1. `caffeinate -i bash run_tune.sh 6 900 2000 0.3 6`    -> params/p1.txt (done)
2. `caffeinate -i bash run_adv.sh 6 2000 100 5`          -> results/adv_r100_e5.txt (paired, ids 100000+); `python3 summarize_adv.py results/adv_r100_e5.txt`
3. `caffeinate -i bash run_loop.sh 4 3000 200 6 900 6`   -> params/fit_r1..r4.txt

## GUI
`advisor-gui/Difference-Digit-Party-Advisor.html` (built by `python3 build.py` from `engine.js` + `template.html`): the rule inside is `fit_r4`
(JS and C++ agree on all of 7500 test positions). Play-out button with speed slider; the end-of-game line shows the annealed best arrangement
and the threshold bound. Tests in `advisor-gui/tests/` (jsdom: `npm i jsdom`).
