# Digit Party research project

Exploration of the daily puzzle at https://digit.party (5×5 grid, 25 random digits 1–9, see only the current and next digit, equal neighbours score the digit's value). Goal: understand how good honest online play can be ("God's percentage") and build a strong advisor. See `Findings.md` for a plain-language summary of what we know, and `CLAUDE.md` for the rules, terminology, results so far and working conventions.

## Layout
| Folder | What |
|---|---|
| `src/` | shared C++ engine: `sim.cpp` (game, heuristics, naive optimum), `endgame.cpp` (exact endgame solver), `fit.cpp`, `midplay.cpp` (midgame rules; includes the others) |
| `params/p1.txt` | tuned heuristic parameters (loaded by `loadP`; programs find the file through the env var `DP_PARAMS`, set by `experiments/common.sh`) |
| `experiments/` | one folder per experiment; each has a README, code, run script, summary script, `results/` (data) and `bin/` (compiled programs, safe to delete) |
| `advisor-gui/` | sources of the single-file HTML advisor (score mode and a "Misère survival" mode) (engine, template, tests) and how to rebuild it |
| `anti-player/` | side project: playing for the LOWEST score / for score 0 ("misère survival"): policies, advisors, hindsight player, exact solvers, small-board solutions; start with its README ("Where things stand") |
| `docs/` | `Digit-Party-Heuristics.md` (rules write-up, needs updating), `Digit-Party-Advisor-Guide.md` (plain-language guide to the advisor) |
| `research-tools/` | early exploratory C++/Python tools from the tuning/analysis phase (sandbox-only until the reorganisation; not maintained, may not build) |
| `archive/` | the pre-reorganisation flat layout, moved intact; delete when happy |

## Experiments
| # | Folder | Question | Status |
|---|---|---|---|
| 01 | `01-advisor-vs-rules` | advisor vs best rules, first 1303 paired games | done (superseded by 02) |
| 02 | `02-score-distribution` | distribution of the advisor's % of naive optimum | done, 3303 games |
| 03 | `03-opening-book` | exhaustive search for the first two moves | done |
| 04 | `04-lookahead-k` | value of seeing k digits ahead (lower bounds) | done |
| 05 | `05-price-of-order` | exact price of unknown order, last 3–9 moves; advisor-board check (gap3) | gap/gap2 done; **gap3 to run** |
| 06 | `06-policy-share` | policy vs rules vs hindsight at 7–14 empties | done |
| 07 | `07-first-divergence` | first move where rules and advisor differ | done |
| 08 | `08-trajectory-disagreements` | advisor-vs-rules value at each decision | done |
| 09 | `09-exact-small-board` | exact solve of 3×3/4×4 boards | 3×3 and 4×4 (digits 1–3) done |
| 10 | `10-disagreement-catalogue` | log every advisor-vs-rules disagreement with its board (plus agreements as controls) | run (1000 games, 7094 disagreements) |
| 11 | `11-better-rule` | fit a middle-game rule to the advisor's choices, play it against the old rules | fitted; +0.46 pts/game vs old rules; not yet in the advisor |
| 12 | `12-advisor-with-fitted-rule` | full advisor using the fitted rule for rollouts, paired with the old advisor on the same game ids | run (2000 games): advisor +0.44 +- 0.20 pts/game with the fitted rule |
| 13 | `13-close-the-loop` | overnight job: loop cycles (new advisor teaches a new rule) then a big paired three-way advisor test | run overnight: loop converged (+0.76 rules-vs-rules), no further advisor gain |
| 14 | `14-large-budget` | whole-game paired test: advisor with 10x search budget vs standard, plus log of every disagreement | run: 10x budget gives no gain (+0.007 +- 0.32 over 557 games) |
| 15 | `15-nested-continuation` | for ~300 positions at 10-14 empties: does a stronger (search-based) rollout continuation change the choice, and by how much? | done: small gain (~+0.05 pts/game at 10-14 empties), first pass was noise |
| 16 | `16-exact-regret` | exact regret of advisor / fitted rule / old rules at 8-9 empties: few big mistakes or many small? | done: advisor regret 0.016/move at 8 empties; 9 empties infeasible on 8 GB |
| 17 | `17-new-opening-book` | opening book (first two moves) recomputed with the fitted rule as continuation | done: first move unchanged for 81/81, second move differs in 28% (near-ties); embedded in the GUI and userscript |
| 18 | `18-fresh-games` | fresh paired full games (ids 10000+): old vs current advisor, plus a JS-engine whole-game check | done: current advisor 92.68% vs old 92.54% on 5,000 fresh games (+0.14 pp); pooled +0.17 pp; JS engine consistent |

## Running something
```
cd experiments/05-price-of-order
caffeinate -i bash run_gap3.sh            # args are documented at the top of each run script
python3 gsum4.py                          # summary; safe to run while the job is running
```
Run scripts compile into `bin/`, write to `results/`, are resumable (rerun the same command) and use a shared job pool. On a Linux machine use `CXX=g++`.

## Conventions
- Compare policies on identical sequences (game `g` ↔ seed `5000000+g`; the position experiments use `6000000+g`).
- Percent of naive optimum = mean of per-game ratios; naive optimum uses the exact M(n) table (see CLAUDE.md).
- Keep data out of the code folders: raw results only in `results/`.
