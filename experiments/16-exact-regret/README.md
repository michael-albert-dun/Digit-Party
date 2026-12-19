# 16 - exact regret of the advisor at 8 and 9 empties
Is the advisor's remaining error a few big mistakes or many small ones?  At 8-9 empties the exact answer is computable, so for 400 positions at 8 empties and 40 at 9
(from experiment 10's advisor games) this computes the exact Q of every cell and the regret of the current advisor, the fitted rule alone and the old rules alone.
Run: `caffeinate -i bash run_exact.sh 3`; summary `python3 exact_sum.py` (regret distribution, share of the total from the worst 10%, list of the worst boards).
Cost ~1-2 min per 8-empty position, ~10-20 min per 9-empty position per worker (memory at 9 empties: keep workers modest).

## Result (400 positions at 8 empties)
Advisor mean regret 0.016 +- 0.004 (wrong in 8%, >0.5 in 2 positions, max 1.06); fitted rule alone 0.138 (max 5.22); old rules 0.148 (max 6.01). 9 empties not run: needs far more memory than the 8 GB machine. The solver now has `MEMO_MINE` (see src/endgame.cpp); run_exact.sh uses 3.
