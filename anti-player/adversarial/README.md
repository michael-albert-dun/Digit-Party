# adversarial: a two-player version of the colouring game

Both players know the pool of coloured digits.  Players alternate; the mover is dealt a random digit from the remaining pool and must place it on an empty cell with no equal-coloured (king-adjacent) neighbour.  A mover with no legal cell loses; if the board fills the game is a tie.

- `adv.cpp`: exact solver (expectimax/minimax over the board; the remaining pool is the pool minus the board).  Two objectives, both players using the same one: **A** maximise expected score (+1/0/-1), **B** maximise P(win) with P(tie) as the tie-break.  Memo key: empty cells + for each colour still in the pool (copies left, empty cells it forbids), sorted, minimised over the 8 board symmetries.  `GRID_HOLES` removes cells, `ADV_OPEN=1` prints the opening analysis.
- `adv_brute.py`: independent brute force on raw boards (no symmetry, no key).  The 3x3 root values of all 9 fillable pools agree with `adv.cpp` for both objectives (18 cases, differences < 2e-6).
- `fillable.py N maxcolours`: which colour-count patterns can fill the board at all (3x3: 9 patterns with up to 6 colours; pools that cannot fill it, e.g. 3,2,2,2, never tie).
- `run_adv.sh`: runner for the Mac.  `results_adv_3x3.txt`: root values and opening analyses for the nine fillable 3x3 pools.
