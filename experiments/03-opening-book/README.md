# 03 — opening book (first two moves)

**What:** exhaustive rollout search for the first two moves, so the advisor GUI answers instantly.

- First move: all 81 (d1,d2) positions at 200,000 futures each. Second move: 4,374 positions = 6 orbits of the first cell under the board's 8 symmetries × 729 digit triples, 30,000 futures each. The book works after any first placement, not just the recommended one.
- `book.cpp` computes regrets for every cell; `run_book.sh` runs all jobs on all cores (hours) and calls `merge.py`.
- Output `results/book_data.txt` (253,785 characters): regrets in hundredths of a point, two base-36 characters per cell, `zz` = cell filled; layout `"200000,30000;F<d1><d2>:...;S<o><d1><d2><d3>:..."`. `results/parts/` holds the per-job outputs.
- The book is embedded in the HTML advisor: see `../../advisor-gui/README.md` (the build replaces `/*BOOKDATA*/` in the engine with this file's contents).

Status: complete (81/81 and 4374/4374). Value: the book agrees with the live search within ~0.1 point.
