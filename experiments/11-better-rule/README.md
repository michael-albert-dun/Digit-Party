# 11 — a better rule from the advisor's choices

**Idea.** Fit a cell-scoring rule to the advisor's choices logged in experiment 10 (middle game only: 13-18 and 8-12 empties), then play it against the old rules.

**Files.** `fit_rule.py` (the fit; numpy+scipy; writes `newrule_weights.txt`), `newrule.cpp` (C++ port: 29 cell features, linear score on standardised features, `play` mode for rules-vs-rules games, `test` mode to check the port against Python), `run_newrule.sh`, `newrule_sum.py`.

**Result (17-18 Dec 2026, 500 000 fresh paired games):** old rules 132.50, fitted rule 132.96, **+0.458 +- 0.014 points per game** (about +0.31% of the naive optimum); better in 43% of games, worse in 39%. This is about 15% of the advisor-over-rules gain (~3 points).

**Caveats.** Fitted on advisor-played positions, tested on rules-played ones (a different distribution, which is the honest test of the rule). Not yet used inside the advisor (step 3): doing so changes the rollout continuation, so advisor-vs-advisor must be measured by playing.
Opening (19-25 empties) was not fitted: the features did not predict the advisor's choices there.
