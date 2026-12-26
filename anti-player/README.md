# anti-player: learning to score as LOW as possible (just for fun)

Same game, same information (current and next digit only), same uniform i.i.d. boards (`src/sim.cpp` `mkseq`; not the site's hidden-digit boards), but the goal is the minimum score.

## Where things stand (26 Dec 2026)

Two objectives were explored: the lowest score (the original anti-player) and, more usefully, **misère survival**: place all 25 digits without ever putting two equal digits next to each other (score 0), or equivalently last as long as possible before a pair is forced.  Results on simulated uniform boards (ids 3000-3799, 800 games unless stated):

| Player | Zero-score games | Notes |
|---|---|---|
| tuned policy (`best_zero.txt`) | 60.3% | one feature-scored cell choice per move |
| plain hindsight-greedy | 66.5% | 400 games; cell with the highest chance that the rest can be finished if the future were known |
| search advisor (`survival_advisor`) | 75.8% | rollouts with the policy, exact from 7 empties; about 15 s per game |
| **corner-bonus hindsight-greedy** (`hindsight_player`, HWC=0.05, HBE=25) | **76.4%** | about 5 s per game; the player in the web page's Misère survival mode |
| hybrid: corner-bonus, then exact play from 8 empties | 74.0% | no gain (see below) |
| corner + edge bonus (HWE=0.02), 400 fresh boards | 75.5% vs 75.8% | no gain |

* The search advisor and the corner player are equal on zero-score games (75.8% vs 76.4%); on survival length the search advisor is slightly behind (-0.094 +- 0.037).
* **The exact endgame does not help.** The hybrid (exact optimal play from 8 empties) got 74.0% against 76.4% for the corner player on the same 800 boards (paired survival -0.062 +- 0.022).  The exact solver itself is right (`test_bin_exact.cpp`: brute-force recursion agrees exactly at 4-7 empties); an optimal endgame cannot lose on average, so the gap is luck (about 1.9 se), and it says the hindsight player's endgame was already near-optimal (mean loss 0.007 per move at 8 empties).
* **Autopsy of the corner player (800 games, 189 failures).** 75% of failures happen on the very last move, another 15% on move 23; the hindsight chance of failures and survivors is the same until about move 12 (0.949 vs 0.941) and separates only late (move 20: 0.844 vs 0.750; move 22: 0.795 vs 0.550).  Simple features (blocked digits, dead/tight cells, empty adjacent pairs, safe-digit counts) do not predict failure (AUC about 0.50).  Failure type: 49% sudden, 40% mixed, 11% slow.
* **Exact success probability at 8 empties** (all 800 games, optimal play from there): mean 0.737; actual 0.764 (calibrated within noise); deciles only 0.65-0.81, no position above 0.95; failed games averaged 0.711 and only 4% had V < 0.5.  So about a quarter of games fail even with a perfect finish, and most failures are a roughly 70/30 gamble lost in the last few moves.  The hindsight bound averages 0.888, a gap of about 15 points between playing fairly and knowing the digits.
* What is left is the quality of the position reached at 8 empties (mean V about 0.74), i.e. play from 9 to 16 empties, where the corner bonus was the one tuning that paid off (+0.05 in mean V).  `HPLY=2` (also choose the next digit's cell online) was tried with the tuner on ids 3000-3199 (mean V at 8 empties): 0.7457 with 200 futures vs 0.7398 for the same player with `HPLY=1` (+0.0059 +- 0.0039, +1.5 se), and still below the 1,000-future player's 0.7500; it is 10-15x slower, so it is not used.  Sampling noise matters: 200 futures instead of 1,000 costs 0.0101 +- 0.0044 (`tune_grid_p1n200.txt`, `tune_grid_p2n200.txt`; run with `HPLY=.. HN=.. bash run_tune.sh 3 200 3000 8 <grid>`); 4,000 futures (`tune_grid_p1n4000.txt`, run with `HPLY=1 HN=4000`): mean V 0.7529, +0.0030 +- 0.0037 over 1,000 futures (+0.8 se) and +0.0131 +- 0.0042 over 200 futures, so 1,000 futures is on the plateau.  More futures, `HPLY=2`, an edge bonus and an exact endgame each gave nothing measurable; tuning of this player stops here.
* The corner-bonus player on the two halves of the 800 boards: 77.0% (ids 3000-3399) and 75.8% (ids 3400-3799), against the policy's 63.2% and 58.8% on the same boards.
* **Web page:** `advisor-gui/Digit-Party-Advisor.html` has this player as the "Misère survival" mode (JavaScript port, see `advisor-gui/README.md`).

Other handy facts: the offline ceiling with perfect knowledge of the digits is P(zero achievable) = 0.998 (`zero/zero.cpp`); exact fair vs clairvoyant solutions for small boards are in `small-board/` (3x3 and 4x4 for small digit sets).

### Small boards: a stronger state key (small-board/grid.cpp, `GRID_KEY=cols`)
The value of a position depends on the filled cells only through F(c), the set of digits next to each empty cell, so the key can be (empty cells, for every digit the set of empty cells it forbids, flags for the current/next digit), sorted and minimised over the 8 board symmetries; this also merges positions that differ by exchanging two cells' values and drops redundant digits automatically (D <= 6 to fit 128 bits).  Same answers as the default key (3x3 D=4..6, 4x4 D=4), fewer states: 3x3 D=4/5/6 2748/10593/15439 -> 2057/5548/6846 (-25%/-48%/-56%); 4x4 D=4 787,440 -> 676,697 (-14%, no faster because the key costs more to compute).  4x4 D=5 does not finish in the sandbox (no `states stored` line after 140 s with a 2^25 table).  Run on the Mac: `GRID_KEY=cols bash small-board/run_grid.sh 4 5 5 27` (3.2 GB table; entries are now 24 bytes); results below.  Connected components do not factor (one digit stream is shared), so they are not used.

**4x4 results (exact, `GRID_KEY=cols`).**  The fair player's best chance of finishing with no pair, against the clairvoyant player's:

| D | fair (exact) | clairvoyant | ratio | states | time |
|---|---|---|---|---|---|
| 4 | 0.014683 | 0.014683 | 1.000 | 676,697 | 6 s |
| 5 | 0.122676 | 0.181159 | 0.677 | 29,318,100 | 920 s (2^27 table) |
| 6 | 0.289540 | 0.392782 | 0.737 | 100,897,971 | 6,964 s (2^28 table, 6.4 GB) |

D=6 needs `bash small-board/run_grid.sh 4 6 6 28` (an attempt with the 2^27 table reached its 75% load cap of 100.66M states just short of the end and was stopped; `results_grid_4x4.txt` has a stray header line from it).  `GRID_NOMEMO=k` (skip the memo for positions with k or fewer empty cells) was tried and does not help: the stored states peak at 8 empty cells (4x4, D=4: 152,292 at 8 empties, 130,766 at 7 and 9, only 2,151 at 3 or fewer), so k=5 saves 7% of the table for 2.4x the time.  The per-depth histogram is printed to stderr after each D.  The ratio fair/clairvoyant rises with D on both boards (3x3: 0.28 at D=5, 0.40 at D=6, 0.64 at D=9), but 4x4 is far above 3x3 at the same D, so matching the 5x5 board by clairvoyant value or by D is only a loose analogy.

**Boards with holes (`GRID_HOLES=0,3,12,15`, `GRID_TAG=_nocorners` for the results file name).**  Removed cells are permanent blocks that neighbour nothing; the hole set must be symmetric so the 8 board symmetries stay valid.  The 4x4 board without its four corners (12 cells) is solved for D=4..30 in about 10 s each (state count levels off at 1,450,877 from D=11): fair/clairvoyant ratio 0.34 at D=5, 0.55 at D=7, 0.70 at D=9, 0.79 at D=11; D=9 fair 0.649 vs clairvoyant 0.930 (3x3 at D=9: 0.613 vs 0.965).  Table in `small-board/results_grid_4x4_nocorners.txt`; code checked against the unchanged 3x3 values and a brute force on the 5-cell wheel (`small-board/test_holes_wheel.py`).

### Information-relaxation dual bound on 3x3 (small-board/dualbound.cpp, results_dualbound_3x3.txt)
An upper bound on the fair player's success probability by the Brown-Smith-Sun (2010) method: the player sees the whole digit sequence but pays the penalty z_t = vhat(x_{t+1}) - E[vhat(x_{t+1}) | x_t, a_t], with vhat the clairvoyant success probability from the position (0 on dead boards).  Bound = mean over sampled digit sequences of the best pathwise placement value; valid for any vhat.  `dualbound N D mode first last outdir`; mode 0: vhat = 0 (returns the clairvoyant value), 1: vhat = exact fair value (every sample equals the exact value: zero variance, a check of the code), 2: hindsight penalty.  Samples are files `outdir/i.txt` with seeds from (D, i), claimed by `mkdir`, so any number of workers share one pool and a rerun resumes.
Result: the bound closes about 84% of the gap between fair and clairvoyant at every D from 4 to 11; at D=9 fair 0.613, bound 0.670 (se 0.001), clairvoyant 0.965 (table in the results file).  Only practical when every placement order of a known sequence can be enumerated (3x3); a 5x5 version needs a pruned pathwise search or a relaxation limited to the last few moves.  Overview of the method: `Brown-Smith-Sun-overview.md`.

Environment notes added while doing this: `run_autopsy.sh` takes `LOG=` (game log) and `AT=` (output tag) so that a variant's logs can be analysed without touching the plain hindsight player's files; `run_hindsight.sh` takes `REF=` (file to compare with); the exact solver prints a warning when its memo table is full (a full table makes a solve about 10x slower: the 9-empty hybrid run was slow for that reason; use `HYB_E=8`, or `SURV_MEMO_LOG2=25` for 9); the VM sandbox has `g++` only, the Mac `clang++`.

**Policy.** For every empty cell compute a score and take the best (like the project's tuned heuristic). Terms: a learned weight on the pair gain (starts at -10), digit x cell-class (corner/edge/inner), empty-neighbour and differing-neighbour counts, next-digit match bonus (the old features), plus new "keep safe cells for the future" features: danger of the cell (distinct digits around it), new danger created for its empty neighbours, number of cells still safe for the next digit (and a flag for none), and whether the next digit would pair at this cell. The dynamic features have separate weights for 13 or more and for fewer than 13 empties. 89 parameters in all.

**Training.** Hill-climbing (random changes to 1-6 parameters, keep if the mean score on the training boards drops), several independent restarts with different training boards; the number of training boards grows (3,000 -> 10,000 -> 30,000) during the run. Checkpoints every 200 iterations; resumable.

**Run** (from this folder):
```
caffeinate -i bash run_anti.sh [workers=3] [restarts=6] [iterations=30000]
python3 anti_sum.py        # held-out results (100,000 boards, ids 5,000,000+) and the best parameters, any time
```
About 1.5 hours per restart per core. `bin/anti base` prints the baselines.

**Baselines (100,000 held-out boards):** random cell 39.8; greedy-minimum (least gain, first index on ties) 5.4, with 33% of games scoring 0; greedy-minimum with random ties 10.7. In a short test (600 iterations) the tuned policy already reached about 2.6 with 47% zero games.

## The anti-advisor (search on top of the trained policy)

`anti_advisor.cpp` is the anti-player's counterpart of the main advisor: for each move it looks at the free cells with paired random futures
(the same future digits for every candidate), continues each future with the trained anti-player policy (`best.txt`, or `ANTI_PARAMS=file`),
and picks the cell with the smallest mean final score. Candidates trailing the leader by more than 4 standard errors (and 0.25) after 300 futures are dropped;
cap 20,000 futures (`MAXFUT`); the first two unknown digits are stratified at 12 or fewer empties; with 7 or fewer empties the move is the exact expectimax minimum.

- `bash run_advisor.sh [workers=3] [games=200] [first id=2000]` plays whole games (policy vs advisor on the same uniform boards). About 25 s per game per core.
  Shared job pool, resumable (`results/adv_games.txt`). `python3 advisor_sum.py` summarises at any time (paired mean difference, zero-score games).
- `bash run_tests.sh [quick|full]` (quick about 2 min). T1 exact minimiser vs independent brute force; T2 exact minimum <= the policy's value; T3 invariance under the 8 board symmetries;
  T4 scoring, legality and determinism; T5 search vs exact answer at 6 empties (regret 0.02-0.05 points vs 0.15 for the policy); T6 (full or by name) more futures never hurts;
  T7 (full) 60 whole games, advisor not significantly worse than the policy (too few games to show the gain; use run_advisor.sh). One group: `bin/test_anti_advisor T5`.
- First look (3 games, 2000-2002): policy 9, 7, 2; advisor 0, 0, 1.

## A second anti-player: maximise the share of zero-score games

`bash run_zero.sh [workers=3] [restarts=6] [iterations=30000]` trains with the binary goal "score exactly 0" (objective: maximise the share of zero games, mean score only as a 0.001-weight tie-break; env `ANTI_OBJ=zero`).
Same features and 89 parameters; odd-numbered restarts start from the old policy (`best.txt`, via `ANTI_WARM`), even ones from scratch; training sets 4,000 -> 12,000 -> 40,000 boards. Results go to `results_zero/`; the old policy and `results/` are untouched (the default objective in `anti.cpp` is unchanged).
`python3 zero_sum.py` compares every checkpoint and the old policy on the same 200,000 held-out boards (zero share, mean score).

## The survival advisor (objective: moves made before an equal adjacent pair is forced)

`survival_advisor.cpp`: like the anti-advisor, but each future is scored by its *survival* = the index of the first move whose placement touches an equal digit (25 if the game scores 0), and the advisor maximises the mean.
Rollouts use an existing policy (default `best_zero.txt`, the zero-share-trained policy = a copy of `results_zero/ck_2.txt`; `ANTI_PARAMS=file` overrides) and stop at the first forced pair, so they are cheap (about 15 s per game).
Cells are dropped when they trail the leader by more than 4 se and 0.05 moves; with 7 or fewer empties the choice is the exact expectimax of expected survival. After the first forced pair the policy finishes the game (only to report the final score).
- `bash run_survival_advisor.sh [workers=3] [games=200] [first id=2000]`, then `python3 survival_advisor_sum.py`  (shared pool, resumable, `results/surv_games.txt`).
- `bash run_tests.sh survival` (S1 exact vs brute force, S2 bounds, S3 symmetry, S4 game consistency, S5 search vs exact at 6 empties).

### Faster exact solver for the survival objective (survival_exact.cpp) and survival_advisor_x

Survival depends only on which digits are equal, and future digits are uniform, so positions that differ by a relabelling of the digits (and by the 8 board symmetries) are one state, and the "next unseen digit" chance node collapses to
(labels in play, weight 1 each) + (one fresh label, weight 9 - labels in play).  Not applicable to the score objectives (a pair of 7s is worth more than a pair of 2s).
Measured (one core, 2^24-entry table): e=7 0.16 s (old solver 0.23 s), e=8 1.3 s (old 2.5 s, half the memo entries), e=9 5.4 s and 20 MB, e=10 about 70 s and 180 MB (one position); roughly x4-5 per extra empty.
`bash run_tests.sh exact` checks it against brute force (<= 5 empties) and against the old solver (<= 7 empties).
`bash run_survival_x.sh [workers] [games] [first id]` = the survival advisor with exact play from 9 empties (env `SURV_EXACT_MAX`), about 22 s per game, results in `results/surv_x_games.txt`;
`python3 survival_advisor_sum.py results/surv_x_games.txt results/surv_games.txt` adds a paired comparison with the 7-empty advisor on the same boards.

## Hindsight-greedy player (hindsight.h, hindsight_player.cpp, run_hindsight.sh)

`feasible()` answers "can the remaining digits, if known, be placed with no equal adjacent pair?" in a few microseconds (`bench_offline.cpp` measures it: 1.5-7 us per sampled future at 6-24 empties).
`hindsight_player` plays, for each move, the cell with the highest sampled probability of that (same futures for all cells, HN=1000; ties -> the policy's choice; HPLY=2 also chooses the next digit's cell online).
It is an optimistic evaluation (an upper bound on any online strategy), so it is a player to test, not a proven-best rule.  `bash run_hindsight.sh [workers] [games] [first id]`, about 5 s per game.
`python3 survival_advisor_sum.py results/hind_games.txt results/surv_games.txt` compares it with the search advisor on the same boards.

## Autopsy of the failures (autopsy.cpp, autopsy_exact.cpp, autopsy_sum.py, run_autopsy.sh)

Needs the game logs from `run_hindsight.sh` (`results/hind_moves.txt`).  `bash run_autopsy.sh [E=8] [workers=3]` writes `results/autopsy_hind.tsv` (hindsight survival chance H and board features after every move) and prints `autopsy_sum.py`'s summary
(when do games fail, H curves of survivors vs failures, run-up to a failure, AUCs of simple features), then computes the exact optimal-play success probability at the position with E empties for every game still alive, with features (`results/autopsy_exact_E<E>.tsv`).

### Structure bonus for the hindsight player

`hindsight_player` takes an optional bonus added to the hindsight chance of each candidate: `HWC` per empty corner after the move, minus `HWA` per pair of adjacent empty cells, minus `HWB` per digit with no safe cell, applied while empties <= `HBE` (default 25).  All default to 0 = plain.
Suggested start (the autopsy's linear fit): `HWC=0.03 HWA=0.03 HWB=0.3`.  `HTAG=_name` keeps a variant's results/logs separate; a tagged run's summary compares it with the plain run on the same boards.

### Fast tuning of the structure bonus (arrival_eval.cpp, run_tune.sh, tune_sum.py, tune_grid.txt)

Instead of playing whole games and counting wins (spread 0.47 per game), each job plays one game with a variant down to E empties (default 8) and computes the EXACT success probability V of the position reached (0 if the game already failed; spread about 0.1).
`bash run_tune.sh [workers=3] [games=200] [first id=3000] [E=8]` runs every variant of `tune_grid.txt` (tag WC WA WB HBE per line) on the same boards (shared job pool, game by game over all variants, resumable, results/tune/<tag>.txt, about 3 s per job);
`python3 tune_sum.py` ranks the variants by mean V with the paired difference to `plain`.  (Source files now start with `#pragma once` so that they can be combined.)

First tuning result (200 games, ids 3000-3199, E=8, mean exact success probability of the position reached; plain 0.6991): corner-only bonus WC=0.05 at <=12 empties +0.0087 +- 0.0019 (+4.6 se); the adjacent-pair penalty (WA) is harmful (-0.0098 +- 0.0038); the full bonus is a wash; blocked-digit alone changes nothing.
Next: `bash run_tune.sh 3 200 3000 8 tune_grid2.txt` scans the corner weight and threshold.

Second scan (200 games, E=8, plain 0.6991): the corner bonus helps more the earlier it applies: WC=0.05 at <=10 / 12 / 14 / 16 empties +0.004 / +0.009 / +0.011 / +0.015, applied all game (c05_25) +0.0509 +- 0.0044 (+11.6 se, mean V 0.750); the weight hardly matters at <=12 empties (0.03-0.20 all about +0.009).
`tune_grid3.txt` scans the all-game corner bonus (weights 0.02-0.5) and an edge-cell bonus (`HWE`, 6th column of the grid).  Full-game check of a variant: `HWC=0.05 HBE=25 HTAG=_c05 bash run_hindsight.sh 3 400 3000`.

### Hybrid player (hybrid_player.cpp, run_hybrid.sh)

Corner-bonus hindsight-greedy (WC=0.05, all game) while more than HYB_E (default 9) cells are empty, then exact optimal play (probability of zero, relabelling solver) for the rest.  `bash run_hybrid.sh [workers=3] [games=400] [first id=3000]`, results/hyb_games.txt; the summary compares it with the corner-bonus hindsight player (results/hind_games_c05*.txt) on the same boards.
Corner-bonus hindsight player alone: 77.0% zero-score games on ids 3000-3399 (policy 63.2%, plain hindsight 66.5%) and 75.8% on ids 3400-3799 (policy 58.8%).

Result (800 games, ids 3000-3799, `HYB_E=8`, `HTAG=_e8`): hybrid 74.0% zero-score games vs 76.4% for the corner-bonus player on the same boards (paired survival -0.062 +- 0.022; 40 games where the hybrid succeeded and the corner player failed, 54 the other way).  The exact solver was verified separately (`test_bin_exact.cpp`, brute force at 4-7 empties: exact agreement), so this is noise plus an endgame that was already near-optimal, not a bug.  At 9 empties the run was far too slow because the memo table filled up (see the warning added to `survival_exact.cpp`).

### Edge bonus, full-game check
`HTAG=_c05e02 HWC=0.05 HWE=0.02 HBE=25 REF=results/hind_games_c05b.txt bash run_hindsight.sh 3 400 3400` (fresh boards, ids 3400-3799): 75.5% vs 75.8% for the corner-only player (paired survival -0.060 +- 0.050; 50 vs 51 discordant games).  The +0.007 seen in the tuner did not carry over; the edge term is not used.

### Exact check of the corner player's positions at 8 empties
`LOG=results/hind_moves_c05all.txt AT=_c05 bash run_autopsy.sh 8 2 3000 3799` (results/autopsy_hind_c05.tsv, results/autopsy_exact_E8_c05.tsv).  Numbers in "Where things stand" above.

### Tests added
`test_bin_exact.cpp` (BIN mode of `survival_exact.cpp` against brute force), `test_feas_dump.cpp` (random cases for checking the JavaScript feasibility code), `advisor-gui/tests/tsurv_*.js`.
