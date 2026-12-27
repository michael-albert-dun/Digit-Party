# versus: two-player Digit Party

One shared board; players alternate placing the next digit of a single i.i.d. uniform sequence (1..D). A placement
scores digit * (number of equal 8-neighbours already on the board) for whoever places it, so a pair is paid to
whoever places the second digit. The mover sees their own digit and the opponent's digit, not their own next digit.
Objective used for development: expected margin (mover's future score minus the opponent's).

Settled so far: margin as the objective (win probability is more interesting for real play, but margin trains better).
To look at once the arena exists: the first mover places 13 of 25 digits and the last one. Candidate fixes if the edge
is large: one random digit on the board at the start; a generator in which the first two digits are never equal; komi.

## Exact solver (`vs.cpp`)
Margin is zero-sum, so the value is a negamax: V(b,cur,nxt) = max over cells of gain - U(b',nxt), with
U(b,y) = mean over x of V(b,y,x). Memo on U, keyed by the board with dead cells relabelled and minimised over the
board symmetries. `vs root R C D`, `vs endgame R C D E N`.

`brute.py R C D` is an independent raw-board check (no memo tricks); it agrees with `vs.cpp` to 12 digits on six
boards. `vs brutecheck` switches off symmetry and canonicalisation inside the C++.

Results: `results_small.txt`. Notable: the parity effect is large. From greedy-played 5x5 positions the mover with
an odd number of empties (so they place last) is worth about +9 to +10 points, with an even number about -2.

## Arena (`arena.cpp`, `run_arena.sh`, `summarize.py`)
Real 5x5 board, digits 1..9. Every digit sequence is played twice with the seats swapped; `summarize.py` reports A's
seat-averaged margin over B and the first-mover advantage, with standard errors over sequences. Policies: `random`,
`greedy` (max gain, solo heuristic as tie-break), `solo` (the tuned solo rules, ignoring the opponent), `paranoid`
(gain minus the opponent's best immediate gain), `exact` (exact solve at <= EXACT_E empties, paranoid before).
Run on the Mac as a shared job pool: `caffeinate -i bash run_arena.sh exact paranoid 2000 8 50 8`
(args: A B games workers block exact_e; resumable). Sandbox results so far are in `results_small.txt`: paranoid beats
greedy by 8 points and total scores fall from about 125 to about 97 per game, so denial matters; the first-mover
advantage is not detectable yet.

## Rollout player

`arena` also knows a `rollout` policy: it scores each empty cell by the average margin over `ROLLOUT_N` random
continuations (default 100) in which both sides play paranoid, using the same continuations for every cell, and plays
exactly once `ROLLOUT_E` (default 6) cells are left. Example:
`ROLLOUT_N=300 VS_LOG2=22 bash run_arena.sh rollout paranoid 1000 4 10` (output in `results/arena_rollout_paranoid_n300_e6`).

## Depth-limited expectimax

`deep` is the exact recursion cut off after `DEEP_D` plies (default 3), averaging over the one digit nobody has seen,
and exact below `DEEP_E` empties (default 6). Depth 2 is the paranoid rule. Example:
`DEEP_D=4 VS_LOG2=22 bash run_arena.sh deep paranoid 400 4 10` (output in `results/arena_deep_paranoid_d4_e6`).
