# adversarial: a two-player version of the colouring game

Both players know the pool of coloured digits.  Players alternate; the mover is dealt a random digit from the remaining pool and must place it on an empty cell with no equal-coloured (king-adjacent) neighbour.  A mover with no legal cell loses; if the board fills the game is a tie.

- `adv.cpp`: exact solver (expectimax/minimax over the board; the remaining pool is the pool minus the board).  Two objectives, both players using the same one: **A** maximise expected score (+1/0/-1), **B** maximise P(win) with P(tie) as the tie-break.  Memo key: empty cells + for each colour still in the pool (copies left, empty cells it forbids), sorted, minimised over the 8 board symmetries.  `GRID_HOLES` removes cells, `ADV_OPEN=1` prints the opening analysis.
- `adv_brute.py`: independent brute force on raw boards (no symmetry, no key).  The 3x3 root values of all 9 fillable pools agree with `adv.cpp` for both objectives (18 cases, differences < 2e-6).
- `fillable.py N maxcolours`: which colour-count patterns can fill the board at all (3x3: 9 patterns with up to 6 colours; pools that cannot fill it, e.g. 3,2,2,2, never tie).
- `run_adv.sh`: runner for the Mac.  `results_adv_3x3.txt`: root values and opening analyses for the nine fillable 3x3 pools.

## Strategies against a random second player (`ADV_VS=1`)
`ADV_VS=1 bin/adv 3 3,3,2,1 AB` also prints the first player's outcome for strategy pairs: equilibrium play (uniformly random among the equilibrium-optimal cells), a best response to the opponent's strategy, and uniformly random legal moves (the digits are dealt at random as always).  `adv_brute_vs.py` is the independent raw-board check (3 pools x 2 objectives x 6 pairs = 36 cases, 0 mismatches).  `results_adv_vs_3x3.txt` has all nine fillable 3x3 pools.

## 4x4 result (pool 3,3,3,3,2,2)

Exact solution, 24,614,632 states (about 15 minutes with `bash run_adv.sh 4 3,3,3,3,2,2 A 27`, and the same with `B`).
First player's outcome under optimal play by both sides:

| objective | win | tie | loss | score |
|---|---|---|---|---|
| A (maximise expected score) | 0.5179 | 0.0658 | 0.4162 | +0.1017 |
| B (maximise P(win), then P(tie)) | 0.5489 | 0.0082 | 0.4429 | +0.1060 |

The two objectives give nearly the same score, but B plays for wins and almost never ties. Best openings: a 2-copy
colour in an inner cell under both (A 0.514/0.095/0.391, B 0.560/0.011/0.429); the cell hardly matters for a 3-copy
colour. Full opening tables are in `results_adv_4x4.txt`. The playable version is `~/code/javascript/cold-shoulder`
(its clever opponent plays objective A).
