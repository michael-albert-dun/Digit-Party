# 08 — advisor vs rules at every decision along the advisor's own game

**What:** play the full advisor; at each move where the rules would choose a different (non-mirror) cell *on the same board*, value "advisor cell − rules cell" with 4000 paired rollouts (exact at ≤ 7 empties). 400 random games (`traj_games.txt`). Output `results/traj_out.txt`: `D id move empties cur next rulesCell advCell est se method` per disagreement, `G id nDisagreements score` per game.

**Result (400 games, 2890 disagreements, 7.2 per game):** value per move is small in moves 1–4 (≈0.03–0.10), then roughly flat at 0.13–0.20 per move through move ~22, then ~0. First 10 moves carry 39% of the total. The per-decision values sum to 3.13 per game (measured advantage 2.95, so roughly additive). 58% of games contain a decision worth ≥ 1 point, 18% ≥ 2, 6% ≥ 3; the 3 largest decisions carry 83% of a game's gain (58% if spread evenly). The advisor's choice is almost never rated worse (0–2%).

**Caveat:** the game scores here differ from other runs of the same ids (the rollouts share the random stream), and per-decision values are not additive in general.
