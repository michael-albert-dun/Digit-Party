# 17 - opening book recomputed with the fitted rule
Same search as experiment 03 (first move: 81 digit pairs at 200,000 futures; second move: 4,374 positions at 30,000 futures, all symmetric orbits), but the rollouts are
played out with the fitted round2 rule (as in the current advisor) instead of the old rule.  `book2.cpp` = `../12-advisor-with-fitted-rule/adv4.cpp` + experiment 03's book code.
Run `caffeinate -i bash run_book2.sh 3`; output `results/book_data.txt` (same format as 03's; the GUI build embeds it), then `compare_books.py` prints how far it moved from the old book.
Resumable (finished parts are skipped).  Rebuilding the GUI with this book: see `../../advisor-gui/README.md` (replace `/*BOOKDATA*/` with this file).

## Result
Complete (81/81, 4,374/4,374). Compared with experiment 03's book: same best first move for all 81 digit pairs; best second move differs in 1,229 of 4,374 positions (28%), but they are near-ties (the new best was 0.19 points behind in the old book on average, the old best 0.25 behind in the new). Mean absolute change in a cell's regret 0.36 (first move) / 0.47 (second move), partly sampling noise on eliminated cells.
