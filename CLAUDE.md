# Digit Party research (digit.party) — project notes for Claude

Michael's exploration of the single-player puzzle Digit Party: heuristics, a search advisor, and how good honest online play can get. He is interested in the problem in general now, not in learning to play better. **Read `README.md` (project map and experiment index) before doing anything; the Mac folder `~/claude/dp` is the source of truth** (the cloud sandbox copy is scratch and may be stale or gone — stage files from the Mac before editing/compiling there).

## The game
- 5×5 grid, starts empty. 25 digits arrive i.i.d. uniform on 1–9. The player sees the current and next digit only. Placed digits never move. No discard or skip.
- Score: for each pair of equal digits in adjacent cells (8-neighbourhood) add the digit's value. Goal: expected score.

## Terminology (agreed)
- **God's strategy** = perfect play using only the current + next digit and the board. **God's percentage** = its long-run percentage of the naive optimum, taken as the *mean of per-game ratios*. We want principled (convincingly argued, not necessarily proven) upper bounds on it.
- **Naive optimum / ideal score** = Σ_d d·M(n_d), M = max adjacent pairs for n cells, exact 5×5 table: 0,0,1,3,6,8,11,14,17,20,23,26,30,33,36,39,43,46,49,53,56,60,63,66,69,72 (matches Brignall & Vatter's formula 4n−⌈√(28n−12)⌉ for n ≤ 22). Mean 146.45 per game. It is a strict upper bound, but the *true* maximum is lower in ~5% of games (mean error ~2.5 points there, ≈0.08% overall; their Math Horizons paper, Aug 2026) — ignored everywhere. An older inexact table (mean 145.9) was used before 17 Dec: percentages quoted before then are ~0.3 points too high.
- Always compare policies on the same digit sequences (paired). Report percent of naive optimum, raw scores and differences.

## Policies
- Rules (~90.4%): phase-wise tuned heuristics. Full advisor (~92.5% mean of per-game ratios; ~92.1% as ratio of means): rollout search with elimination of clearly-behind cells, stratified first two unknown digits (≤12 empties), exact solve at ≤7 empties; opening book for the first two moves in the HTML advisor. Gain over rules +2.95 ± 0.19 (3303 paired games, sd 11).

## Results so far (measured unless marked)
- Price of unknown order (exact, last 3–9 moves): 0.66 (3 empties), 4.14 (7), 5.39 (9). Perfect play recovers ~15–20% of the rules' hindsight gap at 7–14 empties; policy captures ~90% of the exact gain at 7–9 empties.
- **Bound argument:** God's loss ≥ the price of unknown order at God's own boards at e empties (hindsight from empty ≥ any line + hindsight completion). Estimated price(14) ≈ 9.3 (assumes 90% capture and that rule-board prices ≈ God-board prices — being tested by experiment 05 gap3). Advisor's own loss is 10.8. So God's percentage ∈ ≈[92.5%, 93.6%]; my estimate 92.8–93.3%.
- Along-the-game value of the advisor over the rules is small in moves 1–4, roughly flat (0.13–0.20/move) through move ~22; 58% of games contain a decision worth ≥1 point, 6% ≥3 (experiment 08). The advisor's gain varies with *future* luck (e.g. very large late groups favour the rules), not with what it has already seen.
- Learned value functions, shared-room features and a neural net did not beat the rules; gradient-boosted trees only slightly better on regret at 8 empties.
- 3×3 digits 1–3 exact: online 20.31 vs foresight 20.68 (98.2%).

## Open threads
- Run experiment 05 `run_gap3.sh` (price on advisor boards vs rule boards) — tests the proxy assumption.
- Measure policy-vs-rules share at 15–24 empties; nested (advisor-as-continuation) rollouts to check the 90% capture at 10–14; information-relaxation (dual) bound.
- 4×4 digits 1–3 exact solve done (7 h): online 53.354, current-digit-only 53.002, foresight 54.442 (98.00%, price 1.088); 3×3 gives 98.2%, price 0.371. See experiments/09-exact-small-board.
- `docs/Digit-Party-Heuristics.md` is not updated with the newer findings.

## Layout
- `src/` shared C++ engine (sim, endgame, fit, midplay); `params/p1.txt` tuned parameters (read via env `DP_PARAMS`).
- `experiments/NN-name/`: code, `run_*.sh`, summary script, `README.md`; **data in `results/`, compiled programs in `bin/`**; `experiments/common.sh` provides `dp_build`.
- `advisor-gui/` HTML advisor sources; `docs/`; `research-tools/` early exploratory tools (not maintained); `archive/` pre-reorganisation files.

## How to run things (important)
- **Anything that needs real compute is written for his Mac to run, not the sandbox** (sandbox: 2 cores; background jobs die when a turn ends; the device VM kills processes when a call returns). Put files in the project folder via the device bridge and give him the one command to run.
- His machine: Mac mini, 8 cores, 8 GB RAM. 9-cell exact solves need ~1 GB per worker (5 workers swapped badly): keep memory-heavy jobs to 2 workers; light jobs 6–8.
- Make runs **resumable**, write results incrementally, summarise with a separate Python script, and **expose any worker/memory limit as an argument** (he dislikes hidden hardcoding).
- **Default to a true shared job pool** (job list → `xargs -P N`, one game/position per job; skip jobs already in the results file) rather than fixed stripes (changing the stripe count mid-run corrupted an earlier run).
- Start with `caffeinate -i bash run_X.sh [args]` from the experiment folder. Stopping a pool: kill the runner first (`pkill -f run_X.sh; pkill xargs`), then the program; check with `pgrep -fl`. Progress without stopping: `wc -l results/*.txt` or the summary script.
- Compile on the Mac with clang using the SDK libc++ headers (done by `common.sh`; Command Line Tools headers are missing); no `-march=native`. A Linux binary will not run on the Mac (and vice versa). The device VM (`device_bash`) is Linux with g++ (`CXX=g++`), no `rm` by default; use it for file operations and quick tests.

## Working with Michael
- Prefers plain prose with a table where it helps; wants the honest take (he spotted that the lookahead table was not an upper bound for honest play, and that the naive optimum table was wrong).
- State what is measured versus guessed; do not call a lower-bound policy estimate an upper bound.
- He checks progress mid-run; give commands that are safe while a run is going.


## Update 18 Dec 2026 (evening): fitted rule and new advisor
- Experiment 10 (catalogue of advisor-vs-rules disagreements, 1000 games, boards logged): total advisor-over-rules value 3.04 pts/game; most useful disagreements have equal immediate score (choice among equal cells); early advisor prefers more open space; late-game sacrifices (~4 pts now) carry the biggest single gains.
- Experiment 11 (`11-better-rule`): linear cell-scoring rule (29 features) for 8-18 empties, fitted to advisor choices, DAgger rounds. Rules-vs-rules gain over old rules (500k paired games): round 0 +0.458, round 1 +0.649, round 2 +0.657 (converged). Weights in `weights/round2.txt`. Opening (19-25 empties) not learnable with these features.
- Experiment 12 (`12-advisor-with-fitted-rule`): same advisor with the fitted rule as rollout continuation, 2000 paired games (ids 2000-3999): +0.44 +- 0.20 pts/game, +0.30 pp of naive (92.42% -> 92.72%). Interim 719 games had shown +0.74.
- God's percentage: lower bound now the advisor (~92.7-92.8%), ceiling ~94.0%, best guess 93.0-93.5%.
- GUI (`advisor-gui/Digit-Party-Advisor.html`) now uses the fitted rule in its rollouts (`fitMove` in `engine.js`, weights from round2, checked against Python on 300 positions). It is ~1.3-2x slower per future at 12-18 empties. The opening book still comes from the old rule. Pre-change versions kept as `*_prefit.*`.
- Open: repeat the loop with the new advisor as teacher; recompute the opening book with the new rule; more games for experiment 12 (resumable: `run_adv4.sh 6 4000 round2`).

## Update 19 Dec 2026: closing the loop (experiment 13, overnight)
- Rules-vs-rules gain over old rules (500k paired games): round2 +0.657, loop1 +0.751, loop2 +0.763, loop3 +0.762, loop4 +0.763 (converged at loop2). Weights in `experiments/11-better-rule/weights/loop*.txt`.
- Paired advisor test, 3418 ids (2000-5417): advisor(round2) - old advisor +0.37 +- 0.15 pts/game (+0.21 pp of naive; 92.67% vs 92.46%); advisor(loop2) - old +0.31 +- 0.15; advisor(loop2) - advisor(round2) -0.06 +- 0.14. So the loop gives no further gain for the advisor; GUI stays on round2.
- Best-known online strategy ~92.7%; ceiling ~94.0%; best guess for God 93.0-93.5% (Argued). Possible next: nested/short-search continuation inside rollouts; check 90% capture assumption at 10-14 empties; recompute opening book with the new rule.
