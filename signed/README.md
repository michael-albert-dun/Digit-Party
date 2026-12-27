# Signed Digit Party

Single-player Digit Party in which each arriving digit has a magnitude 1..D (default D=5, set by the environment variable `SG_D`) and an independent fair sign (the arrival law is the array `PR` in `sg.h`, so it can be changed).
Adjacent pair (8-neighbourhood): 0 if the magnitudes differ, +d if magnitudes are equal and signs agree, -d if magnitudes are equal and signs differ. Placing a digit scores the sum of its newly created pairs. (`P=2` in `sg.h` would give +-d^2; not used.)
History: first built for D=9; with 18 signed values there was too little grouping, so the work restarted with D=5. The 1-9 rule parameters are kept in `params/d9/`.

## Files
- `sg.h` engine and exact endgame solver (positions canonicalised by the 8 board symmetries and a sign flip of each magnitude); `sg.cpp` (`sg root R C D P`, `sg endgame E N SEED [P]`); `brute.py` independent brute force (the solver agrees on small boards, p=1 and p=2).
- `play.cpp` baselines: random / greedy (tie-break `TB`) / depth-limited expectimax; prints the bound (sum over classes (magnitude, sign) of d*M(n), M = max-pairs table of the standard game, mean about 81).
- `heur.h`, `tune.cpp`, `run_tune.sh`: the 56-number rule (analogue of the standard game's 46-number rule; contacts split by sign, next-digit bonus split by sign) and its tuner (parallel hill climbing, resumable; `caffeinate -i bash run_tune.sh ROUNDS SECS NTRAIN STEP THREADS D`).
- `advisor.cpp`, `run_adv.sh`, `summarize_adv.py`: rollout advisor (the rule as continuation, common random futures, exact at <=5 empties) vs the rule, paired, as a resumable shared job pool (`caffeinate -i bash run_adv.sh WORKERS NGAMES ROLLOUTS EXACT_E PARAMS FIRST_ID D`).
- `params/p1.txt` tuned rule (D=5); `params/p1_snapshot.txt` frozen copy used for advisor runs.
- `advisor-gui/`: single-file HTML advisor (negatives red); see its README.

## Results so far (D=5, mean score per game; bound about 81)
| policy | score |
|---|---|
| greedy, best tie-break (prefer many empty neighbours) | 57.3 |
| depth-2 expectimax | 58.8 - 60.3 (seed sets differ) |
| tuned rule | 60.3 (held-out) |
| rollout advisor (100 futures) | +7.8 +- 0.75 over the rule (160 paired games, 59.0 -> 66.8) |

Next: log advisor/rule disagreements, refit the rule, add features; larger paired advisor run on the Mac.
