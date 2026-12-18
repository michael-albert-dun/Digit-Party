# 13 — closing the loop (overnight job)

**Question.** Experiment 12 found that putting the fitted rule (round 2) inside the advisor helps by +0.44 +- 0.20 points/game. Does repeating the loop —
better advisor -> better teacher -> better rule -> better advisor — keep paying, or has it flattened out?

**Part A (`run_loop.sh`).** Cycle k: the learner (previous fitted rule) plays fresh games; the teacher (full advisor whose rollouts use that same rule, `dagger2.cpp`) labels every
decision at 8-18 empties; pooled labelled data of cycles 1..k -> new rule `../11-better-rule/weights/loop<k>.txt` (needs numpy+scipy: `pip3 install numpy scipy`); tested against the old
rules and the previous rule on 500 000 paired rules-vs-rules games (`cmp_rules.py`, `results/loop_summary.txt`). Round 2 was +0.657 over the old rules; a loop cycle that does not beat it by > 0.03 means convergence.

**Part B (`run_threeway.sh`).** Paired full-advisor comparison on the same game ids (from 2000 up): old advisor, advisor with round 2 (already known for ids 2000-3999), advisor with the final loop rule.
Every id is run for all three, so any prefix of the run is a valid paired sample; no game is started after the hours limit. `python3 threeway_sum.py` gives the running comparison.

**Run all of it:** `caffeinate -i bash run_overnight.sh 6 7` (6 workers; part B stops starting new games 7 hours after part B begins, so about 9-10 hours in all). Resumable: rerun the same command.
Memory: about 300-500 MB per worker. Cost guide: part A about 2 hours; part B about 25 s per advisor game per worker (ids 2000-3999 need only the final advisor).
