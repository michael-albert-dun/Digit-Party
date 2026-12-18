# 11 — a better rule from the advisor's choices

**Idea.** Fit a cell-scoring rule to the advisor's choices logged in experiment 10 (middle game only: 13-18 and 8-12 empties), then play it against the old rules.

**Files.** `fit_rule.py` (the fit; numpy+scipy; writes `weights/roundK.txt`), `weights/` (fitted weights per round), `dagger.cpp` + `run_dagger.sh` (DAgger data generation), `newrule.cpp` (C++ port: 29 cell features, linear score on standardised features, `play` mode for rules-vs-rules games, `test` mode to check the port against Python), `run_newrule.sh`, `newrule_sum.py`.

**Result (17-18 Dec 2026, 500 000 fresh paired games):** old rules 132.50, fitted rule 132.96, **+0.458 +- 0.014 points per game** (about +0.31% of the naive optimum); better in 43% of games, worse in 39%. This is about 15% of the advisor-over-rules gain (~3 points).

**Caveats.** Fitted on advisor-played positions, tested on rules-played ones (a different distribution, which is the honest test of the rule). Not yet used inside the advisor (step 3): doing so changes the rollout continuation, so advisor-vs-advisor must be measured by playing.
Opening (19-25 empties) was not fitted: the features did not predict the advisor's choices there.

## Iterating (DAgger)
The first fit used advisor-played positions but the rule then plays its own positions. To close that gap: `bash run_dagger.sh 1` lets the current rule (`weights/round0.txt`) play fresh games while the full advisor labels every decision with 8-18 empties
(`dagger.cpp`, output `results/dagger_r1.txt`); then refit on all data pooled: `python3 fit_rule.py weights/round1.txt ../10-disagreement-catalogue/results/disagree_out.txt results/dagger_r1.txt`, and test with
`bash run_newrule.sh 6 500000 200000 weights/round1.txt`. Repeat with round 2 (ids 400000+, learner = round 1) and so on; stop when the rules-vs-rules gain stops growing.
The teacher is always the same advisor (old-rule rollouts), so labels stay comparable between rounds.

## Results by round (rules-vs-rules, 500 000 fresh paired games, ids 200000-699999, difference = fitted rule minus old rules)
| round | training data | gain over old rules |
|---|---|---|
| 0 | advisor-played positions (experiment 10, 1000 games) | +0.458 +- 0.014 |
| 1 | + 1000 DAgger games played by the round-0 rule (`results/dagger_r1.txt`) | +0.649 +- 0.014 |
| 2 | + 1000 more DAgger games played by the round-1 rule (`results/dagger_r2.txt`) | +0.657 +- 0.014 (converged: round 2 adds ~0.01) |
