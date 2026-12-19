# 14 - large-budget advisor (does more search help?)
Whole-game paired test: the experiment-12 advisor (fitted round2 rule as rollout continuation) with 10x the per-move budget (up to 200,000 paired futures per move, same elimination rule)
versus the standard 20,000, on the same game ids (2000+).  Gain here is an upper-ish probe of what more rollouts alone can buy; it does not test better continuations.
Also logs every move where the two disagree (`results/disagree_big.txt`: `D id move empties cur nxt stdCell bigCell nEvaluated estDiff board`; estDiff = big search's own mean advantage of its cell over the standard cell on the futures the standard cell was evaluated on - optimistic).
Run: `caffeinate -i bash run_big.sh 3 1000 10 24` (3 workers, up to 1000 games, 10x, stop launching new games after 24 h).  Summary: `python3 big_sum.py 10`.
Standard-budget results come from experiment 12's pool_round2.txt (ids 2000-3999).

## Result (557 paired games)
10x budget: +0.007 +- 0.318 points per game vs the standard advisor; 8.5% of moves differ (853 of 10,026), mostly near-ties at 19-25 empties; the big search's own estimates sum to ~0.08 points/game. More sampling does not help this advisor.
