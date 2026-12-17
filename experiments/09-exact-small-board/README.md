# 09 — exact solutions on small boards

`g4.cpp` solves the NxN game exactly (digits 1..D, 8-neighbour scoring, current+next digit visible) and compares it with perfect foresight (best packing for each digit-count vector, probability-weighted). Compile-time `-DW=<width> -DD=<digits> [-DLOOK0=1]` (`run_g4.sh` does it). Reductions: board symmetry (8), "dead" filled cells (no empty neighbour) collapsed to one value, memo only for ≥ 3 empties, 32-bit keys (needs W·W·bits ≤ 32, so W=4 with D ≤ 3).

- **3×3, digits 1–3 (verified, 12 s):** online 20.30646, current digit only 20.07946, foresight 20.67673 → 98.2%.
- **4×4, digits 1–3 (run 17 Dec 2026, 7 h 0 min on the Mac, 160,654,819 states):** online 53.35424, current digit only 53.00164, foresight 54.44241 → online/foresight 98.00%, price of unknown order 1.088. The next-digit lookahead is worth 0.353, i.e. 24.5% of the gap between current-digit-only and foresight (3×3: 0.227 of 0.597 = 38.0%). The run took about 7 h, far more than the 20–60 min guessed beforehand.
- **4×4, digits 1–4:** infeasible on the 8 GB Mac (~3×10⁹ states, ~60 GB).
Python reference for 3×3 is not kept; `run_g4.sh 1 100000 3` reproduces the numbers above in seconds.
