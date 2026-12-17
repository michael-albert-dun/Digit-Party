# 10 — catalogue of advisor-vs-rules disagreements

**Question:** where, and in what kind of position, does the full advisor overrule the hand-written rules, and which of those overrulings are worth real points?
The aim is to find common features that could be turned into a better rule (cheap) instead of running the advisor (expensive).

**Method.** Play the full advisor on fresh games (ids from 100000, unused by earlier experiments). At every move compute the rules' choice on the same board and digits.
- If it differs (and is not just a mirror image): estimate "advisor's cell minus rules' cell" by 4000 paired rollouts in which both continue with the rules (exact at <= 7 empties). This is the one-step gain of the advisor over the rules, which is exactly what a patched rule would capture.
- If it agrees: log the position as a control, so we can ask "what makes a position one where the advisor disagrees?" and not only "what do the disagreements look like?".
- Every line carries the full board, so features can be computed offline without rerunning anything.

**Files.** `disagree.cpp` (logger), `run_disagree.sh` (pool runner, resumable, extendable), `disagree_sum.py` (first-pass tables by game stage plus the biggest cases drawn as boards), `results/disagree_out.txt` (data; lines `A`, `D`, `G` as described at the top of `disagree.cpp`).

**Caveats.**
- The advisor's own play determines which positions we see. A rule patched from this data would then visit slightly different positions (distribution shift), so test any patched rule by playing it, not just by agreement rate.
- Individual estimates are noisy (se about 0.3-0.6 points at 4000 rollouts). Look at averages over groups, or at estimates that are large relative to their error.
- Disagreements judged "clearly worse for the advisor" are rare (earlier data: 0-2%), so they mostly mark noise.
