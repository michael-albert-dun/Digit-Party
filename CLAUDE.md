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
- **Progress reports:** any long-running pool or loop script must print a short progress report (1-2 lines: done/total, current value, elapsed) roughly every 10 minutes, in addition to being resumable.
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

## Update 20 Dec 2026: budget, nested continuation, exact regret (experiments 14-16)
- 14-large-budget: advisor with 10x budget (maxN 200,000) vs standard (20,000), 557 paired games ids 2000+: +0.007 +- 0.318 pts/game. 8.5% of moves differ (9173 agree, 853 differ; 689/124/40 switches at 19-25/13-18/8-12 empties, mean optimistic est +0.052/+0.042/+0.033); sum of estimates ~0.08 pts/game. Sampling noise is not the limit. Log: results/disagree_big.txt. Run was stopped by the user.
- 15-nested-continuation: level-2 continuation (small search, NF1=162, at every later move with >=8 empties; fitted rule below) on 300 positions at 10-14 empties (60 each at 10-14), choose on FA=300, judge on FB=500 fresh futures: -0.028 +- 0.008 per move (noise from near-ties); follow-up (run_followup.sh, FA=3000, FB=1000) on the 55 first-pass switches: 19 still switch, +0.164 per switch (+0.057 per position in the 55; 3 of 19 > 2 se, none < -2 se); rule-continuation estimate of the same switches -0.085. About +0.01 pts/move overall, ~+0.05 pts/game for 10-14 empties; first pass undercounts missed switches. Cost ~1000x a normal rollout.
- 16-exact-regret (8 empties, 400 positions from experiment 10's advisor games): advisor mean regret 0.016 +- 0.004, wrong 8%, >0.5: 0.5% (2), >1: 0.2% (1), max 1.06; fitted rule alone 0.138 (>1: 5%, max 5.22); old rules 0.148 (max 6.01). 9 empties infeasible (solver memory; 8 empties needs ~1.6 GB with MEMO_MINE=3). `src/endgame.cpp` now has a compile-time `MEMO_MINE` (default 0 = unchanged): positions with fewer empties are not cached (47 vs 102 MB at 7 empties for +13% time; MEMO_MINE=4: 8 MB, 3.4x time). run_exact.sh uses 3.
- Ideas rejected after discussion: pre-pruning cells by the rule (burn-in before pruning is only ~10% of rollouts; the cost is in near-tied survivors); exact-tail rollouts (exact value at 4-5 empties: 40-1000x the cost for 2-5x variance reduction; solver cache hits are rare on rollout boards); MCTS (see Findings); playing the advisor's second choice as a gauge of headroom (not informative).
- Possible next: indifference-zone stopping (cheaper advisor, little loss); approximate stronger continuation for 10-14 empties; the same nested check at 15-24 empties; recompute opening book with the new rule; DAgger-style fit including 19-25 empties is not learnable so far.
- Operational lessons: on the 8 GB Mac each exact 8-empty solve needs ~2.5 GB (unordered_map memo), 3 workers thrashed (swap, compression) for an hour; use MEMO_MINE=3 and 2 workers. Do not run tests on the device VM while a Mac job is running (competes for memory and CPU).

## Update 21 Dec 2026: fresh full games (experiment 18) and the opening book (17)
- 18-fresh-games, ids 10000-14999 (never used before), paired: rules 90.40%, old advisor 92.54% +- 0.08, current advisor (round2 rule) 92.68% +- 0.08; current - old +0.208 +- 0.123 points (+0.140 +- 0.084 pp, 1.7 se). Fifths: +0.22 +0.26 +0.20 +0.67 -0.32. Pooled with exp 13's 3,418 games: +0.274 +- 0.096 points (+0.168 +- 0.065 pp, 2.6 se). Best estimate of the current advisor: about 92.7%. sd of paired difference 8.7 points; per-game % sd 5.4.
- JS engine (advisor-gui/engine.js + exp 17 book, 12 s cap) 60 games ids 10000-10059: 92.85%; JS - C++ -0.97 +- 1.03 points (consistent with equal; only catches gross problems).
- Opening book recomputed (exp 17): first move unchanged for 81/81 digit pairs; second move differs in 28% (near-ties). GUI and userscript rebuilt with it. Userscript runs the engine in a Web Worker (exact 7-empty calc ~30 s in JS froze the page before).

## Update 22 Dec 2026: the site's real boards (separate copy in ../dp-real)
- digit.party's generator (page JS, function zt): hidden digit E = first xorshift32 draw; 25 digits; reject and redraw if E appears more than once or the true maximum (page's Ft) is below 99. Daily seed = day number (E = 1 for all days tested, up to 1357 and a week beyond; 1 or 2 for days ~1200-3000 in earlier seeds). Random seed = Dt("#"+hash) (djb2-style, int32). Ported in dp-real/src/realgen.h, verified identical to the page on 3,000 daily seeds and 50 random hashes.
- Experiment 20 (dp-real): current advisor 92.55% of the site's maximum on 439 daily boards, 92.76% on 762 random boards; no separation of old vs current. Experiment 21: real-distribution futures give about +0.01 points per move (about +0.15 points a game, +0.1 pp) at 9-21 empties in random mode; stopped, not ported. The main project code is unchanged.

