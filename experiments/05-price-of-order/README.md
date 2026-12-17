# 05 — price of unknown order (exact, last 3–9 moves)

**Definition:** price(e) = E[hindsight best completion] − V*(position), for positions with e empty cells (current and next digit known), where V* is the exact value of optimal online play. It is how much a prophet (who sees the remaining digits) beats God over the last e moves, from that position. "Rules shortfall" = V* − rules' score.

- `gap.cpp` (e = 2..7, memory-hungry solver), `gap2.cpp` (e = 8, 9; lean solver, ~0.9 GB at e = 9), `run_gap.sh`, `run_gap2.sh`, `gsum.py`. Positions are built by playing the rules from seed `6000000+g`. Output `results/gap_out.txt`, lines `e g Vstar meanS meanH meanR sd(H−S) F`.
- `gap3.cpp` / `run_gap3.sh` / `gsum4.py` (new, **not yet run when this was written**): the same price on *advisor-built* boards vs rule-built boards, paired by sequence — tests whether rule-board prices are a fair proxy for God's boards. Output `results/gap3_out.txt`.

**Results (rule-built positions, 200 each; 70 at e=9):** price 0.66 (e=3), 1.47 (4), 2.33 (5), 3.33 (6), 4.14 (7), 4.84 (8), 5.39 (9). Rules' shortfall 0.12 → 1.23. Perfect play recovers ~15–20% of the rules' hindsight gap. Increments per extra cell fall 1.00 → 0.55.

**Memory:** 9-cell solves need ~1–1.2 GB each; on the 8 GB Mac use ≤ 2–3 workers (5 workers swapped badly; `pkill` the runner and `xargs` first, then the program). Lean solver: memoises U(b,x) only for boards with ≥ 3 empties; dead filled cells (no empty neighbours) are canonicalised to 10.
