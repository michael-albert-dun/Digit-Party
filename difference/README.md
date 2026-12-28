# Difference Digit Party

Solo Digit Party with digits 1-9 where a pair of adjacent digits (a, b) scores |a - b|. Placing a digit scores the sum over its
already-placed neighbours (8-adjacency, 5x5 board, 72 adjacent pairs). Digits are i.i.d. uniform; the current and next digit are visible.

## Reference numbers (4000 paired games, ids 1..4000, `play`)
| policy | mean | share of bound |
|---|---|---|
| random | 213.4 (exact expectation 72*240/81 = 213.3) | 69.7% |
| greedy (best immediate gain; tie-breaks 0/1/2) | 237.9 / 238.1 / 244.3 | 77.7-79.8% |
| rule, initial (gain + AVG[d] * empty neighbours) | 249.2 | 81.4% |
| depth-2 expectimax, exact at <= 5 empties (100 games) | 254.7 | 83.3% |
| tuned rule (150 s sandbox tune, 4 threads) | about 264-265 held-out | |
The bound (about 306) is the hindsight upper bound sum_k MC(n_k) (see `bound.h`); it is loose, so share of bound is only a rough scale.
Always quote the gain over random as well.

## Files
- `dg.h`, `dg.cpp` exact solver (symmetry group of 16: 8 board symmetries x complement d -> 10-d), checked against `brute.py`
  and (bound table) a brute force over 2^25 cell sets. Exact solves: 6 empties 0.4 s, 7 empties 2-5 s, 8 empties 25-40 s.
- `heur.h` the 55-number rule; `bound.h` the bound table; `play.cpp` baselines; `tune.cpp`/`run_tune.sh` resumable parallel tuner
- `advisor.cpp`/`run_adv.sh` rollout advisor against the rule; `labels.cpp`, `fit.cpp`, `run_loop.sh` refit loop (advisor labels -> rule)
- `advisor-gui/` the playable page (`build.py` embeds `engine.js` into `template.html`)

All long jobs take worker/thread counts as arguments and print a progress line about every 10 minutes.

## Running (on the Mac, from this directory)
1. `caffeinate -i bash run_tune.sh 6 900 2000 0.3 6`    -> params/p1.txt
2. `caffeinate -i bash run_adv.sh 6 2000 100 5`          -> results/adv_r100_e5.txt (paired, ids 100000+); `python3 summarize_adv.py results/adv_r100_e5.txt`
3. `caffeinate -i bash run_loop.sh 4 3000 200 6 900 6`   -> params/fit_r1..r4.txt
