# Digit Party advisor (single-file HTML)

`Digit-Party-Advisor.html` is the deliverable: Current/Next boxes, clickable grid, seedable board, proposed best move with close alternatives, random digit, undo, adaptive-sampling search and exact endgames, plus the two-move opening book.

**Sources:** `template.html` (UI, with the placeholder `/*ENGINE*/`) and `engine.js` (search; contains `BOOK_DATA = "/*BOOKDATA*/"`). **Build:** replace `/*ENGINE*/` in the template with the contents of `engine.js`, and `/*BOOKDATA*/` with the contents of `../experiments/03-opening-book/results/book_data.txt`. The JS algorithm mirrors `experiments/02-score-distribution/adv3.cpp` (same search; JS has a 12 s cap and a 20,000-future cap), but has not been run through whole games, only position tests.

`engine_prev.js` / `engine_prebook.js` / `template_prebook.html` are older versions kept for reference. `tests/` holds the ad-hoc node/playwright test scripts (`tbook.js` checks the book lookups; `t18.py` loads the built page in a browser and checks the first moves use the book). Screenshots `s1.png`, `s2.png` are in `tests/`.


**18 Dec 2026 change:** `engine.js` now plays out its simulated futures with the fitted middle-game rule (`fitMove`, 8-18 empties; weights = experiment 11 `weights/round2.txt`, folded into `FITW`). The earlier build is kept as `Digit-Party-Advisor_prefit.html` / `engine_prefit.js`. Tests: `tests/tfit.js` (JS rule vs Python fit on 300 positions: 0 differ; needs the test positions file `experiments/11-better-rule/weights/round2.testpos`, path inside the script), `tests/tagree.js` (agreement with logged C++ advisor choices), `tests/tspeed2.js` (speed). Opening book values still come from the old rule. The JS advisor itself has not been played through whole games; the C++ version of the same change (experiment 12) gained +0.44 +- 0.20 points per game.
