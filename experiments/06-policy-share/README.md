# 06 — how much of the hindsight gap does a strong online policy recover? (7–14 empties)

**Question:** where exact solving is impossible (10–14 empties), use the advisor-style policy (rollouts + exact endgame) as a stand-in for God and measure its gain over the rules relative to the hindsight gap H − R. At 7–9 empties the exact answer is known, which calibrates the stand-in.

`pol_gap.cpp` (embeds the lean solver), `run_pol.sh`, `gsum3.py` (also reads `../05-price-of-order/results/gap_out.txt` for the calibration). Output `results/pol_out.txt`, lines `e g R P H sd(P−R) F`.

**Result (150 positions per size):** policy gain over rules 0.89 (e=7) … 1.51 (e=14); share of the hindsight gap recovered 18% → 14%; at e = 7–9 the policy captures 88–91% of the exact gain.

**Use:** gives the argument for an upper bound on God's percentage: God's loss ≥ price at God's 14-empty boards ≈ 9.3 points (assumes the 90% capture and that rule-board prices are a fair proxy; see experiment 05/gap3).

## Paired price test without exact solves (pol_gap2)
`pol_gap2.cpp` / `run_pol2.sh` / `gsum5.py`: builds, for each sequence, the rule-played board and the advisor-played (rollout search) board at `e` empties, then
on identical random futures measures rules score R, rollout-policy score P and hindsight H on each board. Price proxy = H-P; the question is whether it is
lower on advisor boards than on rule boards (exact result at 7-9 empties: about 4-6% lower). Output `results/pol2_out.txt`, one line per position:
`e g sofR sofA R P H R P H F` (rule board then advisor board). Cost is dominated by building the advisor board (~15 s) plus ~0.2 s per future.
