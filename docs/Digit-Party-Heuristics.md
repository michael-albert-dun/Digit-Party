# Digit Party: playing rules for a human

This document describes the game and the placement heuristics found so far by simulation. The aim is rules a person can apply by eye, with enough explanation to see why each rule helps. All measurements are collected in the appendices; the main text avoids them.

---

## 1. The game

- A 5×5 grid starts empty. Twenty-five digits arrive one at a time, each drawn independently and uniformly from 1 to 9.
- You always see the **current** digit and the **next** digit. Nothing beyond that is known.
- You must place the current digit in any empty cell. Placed digits never move. There is no discarding or skipping, so the last digit goes in the last empty cell.
- **Score:** every pair of equal digits in adjacent cells scores the digit's value. Adjacency includes diagonals, so a cell touches up to 8 others (3 in a corner, 5 on an edge).
- A cluster of k equal digits scores the digit's value times the number of adjacent pairs inside it. A 2×2 block of 7s has 6 adjacent pairs (4 sides plus 2 diagonals), so it scores 42.

**Benchmark.** Results are quoted as a percentage of the *naive optimum*. For a given sequence it is the score you would get if you knew all 25 digits in advance and every digit's copies could be packed into one maximally compact cluster. It is almost always achievable in hindsight, but no online player can reach it. The average naive optimum is about 145.8 points, and the best policies found here reach about 91% of it.

---

## 2. The central idea: every placement spends a cell

A placement has an immediate gain, but it also uses up a cell that some future digit might have scored in. Good play is mostly about *which cells to spend on digits that don't score*, and *when to turn down a gain to keep a cell for something better*.

Three quantities capture almost everything:

1. **Gain** — what the digit scores where you put it.
2. **Neighbour mass** — the sum of the digits already sitting in the cell's neighbouring cells. This is a rough measure of how much the cell is worth to *other* digits. A cell next to a 9 and an 8 is valuable to future 9s and 8s, and a cell next to a 1 is worth little. Spending a high-mass cell on a digit that doesn't match its neighbours wastes it.
3. **The next digit's gain in that cell.** You know it, so you can plan around it. If the next digit would score big in a cell, don't spend that cell now unless you gain more.

A fourth quantity matters in the middle of the game: **room to grow**. If the digit joins a cluster, count the empty cells touching that cluster. More room means the cluster can keep growing.

---

## 3. Rules by stage

### 3.1 Opening (moves 1 to about 8)

The opening has the least to gain: the oracle's advantage over a simple rule is under 0.3 points per move. I haven't studied it separately, so use a simple rule:

> Score each empty cell as **gain + 2 if corner + 1 if edge − 1 for each neighbour that holds a different digit.** Take the highest.

This one-line rule does most of the work of the longer tuned versions. Two points to keep in mind:

- **The unlike-neighbour penalty is the important part.** The corner and edge bonuses are small.
- **Digit size didn't matter for corners and edges.** Letting big digits prefer corners and small digits prefer edges gave no measurable gain. Every digit benefits equally from the cells that have fewer neighbours to be "spoiled" by.

### 3.2 Midgame (moves 9 to about 19)

Here a short rule beats the tuned heuristic by roughly one point per game. Score each empty cell as:

> **gain**
> **− 0.12 × (sum of the digits in the cell's filled neighbours)**
> **+ 0.3 if the cell is on an edge**
> **− 0.18 × (the gain the next digit would get in this cell)**
> **+ 0.8 × (empty cells touching the cluster you would join)**
>
> Take the highest.

Reading the weights as points:
- A neighbouring 9 costs about 1.1, a neighbouring 5 about 0.6, a neighbouring 1 about 0.1.
- Each point the next digit would score in the cell costs about 0.2.
- Each free cell touching the cluster you join is worth about 0.8.

If the digit joins no cluster, the room-to-grow term is zero.

**How the midgame decisions split.** About three quarters of midgame decisions have at least one cell that scores (extend a cluster), and about a quarter have none (plant a seed). The seed decisions are harder, costing roughly twice as much per move.

1. **Extending a cluster.** The largest share of the lost points (about 46% of all midgame regret) comes from choosing *which* scoring cell to use, not from deciding to score. Prefer the scoring cell with the lowest neighbour mass, the most room to grow, and no appeal to the next digit. Occasionally (roughly one decision in fourteen) the right move is to turn down the biggest gain: do so when the cell is much more valuable to the next digit or to future large digits. Examples 2 and 3 show this.
2. **Planting a seed** (the digit scores nowhere and isn't on the board). Put it where it costs the least: low neighbour mass, a cell the next digit doesn't want, and open space around it so a later copy can land beside it. Example 1 shows this.
3. **Everything else.** The "spend a useless digit on the cheapest cell" idea is the same rule with gain = 0 everywhere.

Three caveats about the rule's inputs:
- **Neighbour mass is the term to keep.** Dropping it costs about half of the rule's gain. Dropping the next digit's gain costs a quarter or so.
- **Room to grow is useful but replaceable.** Larger fitted variants reach slightly higher scores without it, getting the same effect from other terms (a bonus for each like neighbour scaled by the digit, and a small penalty for empty neighbours). So treat room to grow as a convenient proxy, not a proven essential. The empty-neighbour count by itself had weights of inconsistent sign across fits, so don't lean on it.
- The weights above are fitted, not exact. Rounding them is fine; the sign and rough size of each term matter more than the decimals. Digit-dependent corner and edge preferences were not helpful.

### 3.3 Endgame (the last six placements)

With six or fewer empty cells the same ideas apply, with weights that shift as the board fills. The general score is:

> **gain − A × (next digit's gain here) − B × (neighbour digit sum) − C × (neighbouring cells holding a different digit) + D × (empty neighbours)**

with approximate weights:

| Empty cells left | A: next digit's gain | B: per unit of neighbour sum | C: per unlike neighbour | D: per empty neighbour |
|---|---|---|---|---|
| 6 | about 0.05 | about 0.08 | about 0.2 | about 0 |
| 5 | about 0.2 | about 0.13 | about 0.3 | about 0 |
| 4 | about 0.35 | about 0.05 | about 0.2 | about 0 |
| 3 | about 0.4 | about 0.06 | about 0.3 | about 0.6 |

The pattern: the neighbour-mass penalty stays around 0.05 to 0.13 per unit throughout, and the weight on the next digit grows as fewer cells remain (plausibly because there are fewer alternative cells for it). These weights come from fits to a few hundred positions each, so the exact values are noisy; the trend is the part to trust.

Two special cases:

- **Last two cells.** Both digits are known, so there is no uncertainty. Place the current digit in the cell where **gain(current) − gain(next)** is largest. This is exact: the two digits only interact when they are equal, and then the choice is symmetric.
- **Third-last placement with a useless digit.** Fill the cell with the least potential for the digits still to come, but count the *known next digit* as part of that potential. Ignoring it is a common mistake. Example 5 shows how it goes wrong.

### 3.4 Blocking: when to use a high-value cell on a small digit

This is the question of whether to spend a cell that a big digit could later score in. A simple comparison settles most cases:

> Use the cell if **its gain now** exceeds **(neighbour digit sum ÷ 9) × (number of unknown digits still to come)**, plus **the next digit's gain in that cell**.

The first expression is the expected gain a random future digit would get in the cell, multiplied by the number of random digits left. It is only a rough upper bound, because each future digit can use just one cell and has other cells to choose from. In practice the weights above (0.1 per unit of neighbour sum, which is about 1 in 9 per unit) are of the same order. Example 4 works one through.

---

## 4. Worked examples

Coordinates are (row, column), counted from 0 at the top left. "." marks an empty cell. "Regret" is how many points are lost, on average, by choosing a cell instead of the best one, estimated by simulating many futures with sensible play afterwards. Midgame regrets come from simulations; the endgame cases are computed exactly.

### Example 1: planting a seed, away from big digits (move 15)

```
4 . 3 1 1
8 . . 1 1
. . . . 1
7 . 6 . 5
7 . 6 . 5
```
Current digit **9**, next digit **9**. No 9 is on the board, so no cell scores.

| Cell | Neighbour sum | Rule score | Regret |
|---|---|---|---|
| (1,2) | 5 | −0.60 | 0.00 (best) |
| (2,2) | 7 | −0.84 | 1.42 |
| (2,0) | 15 | −1.49 | 5.28 |

The tuned heuristic put the 9 at (2,0), which touches the 8 and the 7s and so uses up a cell those digits could still grow into. The rule prefers (1,2): its neighbours add up to only 5, and it has open space around it, so the second 9 can land beside it and score 9.

### Example 2: leave the cell the next digit wants (move 15)

```
6 6 3 8 8
6 6 3 . .
. . . . 7
9 . . . 4
9 . 2 . 4
```
Current digit **3**, next digit **8**.

- (1,3) scores 6 for the 3 (it touches two 3s), but it also touches two 8s, so the **next 8 would score 16 there**.
- (2,2) scores only 3 for the 3 (it touches one 3).

| Cell | Gain | Next digit's gain | Rule score | Regret |
|---|---|---|---|---|
| (2,2) | 3 | 0 | 4.29 | 0.00 (best) |
| (2,3) | 3 | 0 | 3.69 | 3.05 |
| (1,3) | 6 | 16 | 2.08 | 6.52 |

Take the smaller gain and keep (1,3) for the 8. Because the next digit is known, this is a sure thing, not a gamble.

### Example 3: turning down a gain of 8 (move 12)

```
9 9 8 8 4
. . . . 4
2 2 . . .
. . . . .
3 3 . . 7
```
Current digit **4**, next digit **8**.

- (1,3) scores 8 for the 4 (it touches two 4s) and would score 16 for the next 8.
- (2,4) and (2,3) score 4 each.

| Cell | Gain | Next digit's gain | Rule score | Regret |
|---|---|---|---|---|
| (2,4) | 4 | 0 | 5.41 | 0.00 (best) |
| (2,3) | 4 | 0 | 5.10 | 1.99 |
| (1,3) | 8 | 16 | 3.89 | 6.41 |

Same lesson as Example 2, with a larger gain declined. The cell is worth more to the next digit than to this one.

### Example 4: when you should block (and when you shouldn't) (move 22)

```
1 4 8 3 7
3 6 6 9 1
5 9 . 9 3
8 . . . 5
2 5 1 4 8
```
Four empty cells: (2,2), (3,1), (3,2), (3,3). Current digit **6**, next digit **2**.

The centre cell (2,2) touches three 9s and two 6s. A 6 there scores 12, but a 9 would score 27, so should you save it?

- The neighbour digit sum is 39, so a random digit would average 39 ÷ 9 ≈ 4.3 there.
- Only two digits remain unknown, so the expected value of waiting is about 2 × 4.3 ≈ 8.7, which is less than 12.

The exact solver agrees, and it prefers the centre for every possible next digit from 1 to 9. The other cells lose between about 8.6 and 10.8 points. Blocking would only win if the cell were far richer, or if the other cells could absorb the digits you would otherwise place.

### Example 5: third-last placement with a useless digit (move 23)

```
9 9 8 3 3
9 9 8 3 2
4 4 . 6 6
4 4 . . 1
5 5 5 1 1
```
Current digit **2**, next digit **6**. No cell scores for the 2.

| Cell | Neighbour sum | Next 6's gain | Endgame rule score | Exact regret |
|---|---|---|---|---|
| (3,2) | 25 | 6 | −4.39 | 0.00 (best) |
| (2,2) | 34 | 6 | −4.94 | 1.00 |
| (3,3) | 20 | 12 | −6.42 | 4.78 |

(3,3) has the lowest neighbour sum, so "spend the cheapest cell" picks it, and it is the worst choice: the known 6 would score 12 there. Counting the next digit's gain, (3,2) wins. The tuned heuristic picked (2,2).

### Example 6: last two cells

Two cells A and B remain, with current 6 and next 9. A touches one 6 and one 9; B touches two 9s.

- Put the 6 at A: gain 6, then the 9 at B gains 18, total 24.
- Put the 6 at B: gain 0, then the 9 at A gains 9, total 9.

The rule gain(current) − gain(next) gives A: 6 − 9 = −3, B: 0 − 18 = −18. Take the larger value, A.

---

## 5. What the evidence does and doesn't support

**Supported**
- Don't spend a cell that touches large digits on a digit that doesn't match them.
- Use the known next digit: don't take a cell it would score in, unless your gain is bigger.
- Prefer extending clusters that still have room to grow (supported, but other terms can stand in for it; see section 3.2).
- In the last few moves, the exact comparison of gains matters more than any positional idea.

**Not supported, or weaker than expected**
- "Large digits to the corners." The data show a mild general preference for corners and edges that is the same for every digit size.
- "Keep free space around placed digits" as a stand-alone rule. A related effect shows up as room to grow and as the cost of touching big digits, but a raw count of empty neighbours had weights of inconsistent sign (the best larger variants even gave it a small penalty).
- A bonus for placing a digit where a *second* copy of it could follow (when the next digit matches the current one) added nothing beyond the rules above.

---

## 6. Limits

- Most of the numbers come from simulations with a few hundred to a few thousand samples per measurement. Weights are fitted, not derived, and neighbouring variants perform within noise of each other.
- The comparison point ("the oracle") is a simulation that improves one move over a fixed continuation. It underestimates the true optimum's advantage.
- The midgame rule was tuned for moves 9 to 21 on positions from one policy's play. The opening, and unusual positions such as very large early clusters, were not studied separately.
- Your own rule of thumb was encoded as a simple corner-and-edge policy for comparison. That encoding is mine, not a record of your actual play.

---

# Appendices (data)

## A. Overall performance

Mean score over large sets of random games, and the same as a percentage of the mean naive optimum (145.8). The last three rows are cumulative: each adds a stage rule to the one above.

| Policy | Mean score | % of naive optimum |
|---|---|---|
| Greedy (maximize immediate gain, first-cell tie-break) | 68.7 | 47.1% |
| Corner/edge rule as I encoded yours ("big digits to corners, small to edges") | 120.0 | 82.3% |
| Simple rule (gain + 2 corner + 1 edge − 1 per unlike neighbour) | 128.65 | 88.2% |
| Tuned 46-parameter heuristic | 129.0 | 88.5% |
| Tuned 8-parameter heuristic | 129.05 | 88.5% |
| Tuned heuristic + endgame rules (last six placements) | 131.28 | 90.0% |
| + four-feature midgame rule (moves 9 to 21) | 132.19 | 90.7% |
| + ten-feature midgame rule, best variant | 132.57 | 90.9% |

Your reported long-run average is about 89%.

## B. Effect of the objective

Tuning for percent of naive optimum instead of raw score gave almost the same policies (88.3% against 88.4%). A rollout policy (simulating 40 futures per candidate) reached about 88.7%, and the choice of objective changed it by about 0.05 percentage points, within noise.

## C. Endgame, exact solver (one-step regret per decision)

Regret is the points lost by one move when play is optimal afterwards. About 300 to 400 positions per row. Positions came from the tuned heuristic's games.

| Empty cells | Tuned heuristic | "Next digit and neighbour sum" rule with unit weights | Fitted rule (test set) |
|---|---|---|---|
| 2 | 1.41 | 0 (exact rule) | 0 (exact rule) |
| 3 | 0.55 | 0.43 | 0.07 |
| 4 | 0.67 | 0.63 | 0.20 |
| 5 | 0.40 | 1.02 | 0.17 |
| 6 | 0.45 | 1.03 | 0.29 |

For a useless digit at three empty cells, a rule that ignores the next digit loses about 1.2 points per decision and picks the best cell about 57% of the time, whereas including the next digit's gain loses 0.23 and picks it about 75% of the time.

Playing the tuned heuristic from six empty cells instead of exactly loses about 3.1 points per game on average. The fitted endgame rules recover most of it: adding them to the whole game raised the mean score from 129.0 to 131.28.

Fitted endgame weights (the rule is gain − a·gain(next) − b·(unknown digits left)·(neighbour sum)/9 − g·(empty neighbours) − d·(unlike neighbours)):

| Empty cells | a | b | g | d |
|---|---|---|---|---|
| 3 | 0.39 | 0.55 | −0.64 | 0.30 |
| 4 | 0.35 | 0.21 | −0.03 | 0.17 |
| 5 | 0.23 | 0.38 | −0.04 | 0.34 |
| 6 | 0.05 | 0.19 | −0.04 | 0.19 |

(A negative g is a bonus for empty neighbours.) The effective penalty per unit of neighbour sum is b × (unknown digits left) ÷ 9: 0.06, 0.05, 0.13 and 0.08 for 3, 4, 5 and 6 empty cells.

## D. Midgame regret profile

Regret of the tuned heuristic against an oracle (300 futures per candidate, scored on an independent set of 300), with 2,000 positions per move number. Standard errors are about ±0.02 to ±0.03.

| Move | Empty cells | Regret per decision |
|---|---|---|
| 3 | 23 | 0.06 |
| 4 | 22 | 0.14 |
| 5 | 21 | 0.20 |
| 6 | 20 | 0.20 |
| 7 | 19 | 0.22 |
| 8 | 18 | 0.29 |
| 9 | 17 | 0.37 |
| 10 | 16 | 0.41 |
| 11 | 15 | 0.43 |
| 12 | 14 | 0.45 |
| 13 | 13 | 0.40 |
| 14 | 12 | 0.39 |
| 15 | 11 | 0.45 |
| 16 | 10 | 0.46 |
| 17 | 9 | 0.41 |
| 18 | 8 | 0.41 |
| 19 | 7 | 0.38 |
| 20 | 6 | 0.40 |
| 21 | 5 | 0.42 |
| 22 | 4 | 0.48 |
| 23 | 3 | 0.49 |
| 24 | 2 | 1.24 |

These figures are for the tuned heuristic alone, before the endgame rules. The regret rises to about 0.4 by move 10 and stays between 0.4 and 0.5 until the final decision. The simple one-parameter rule trails the tuned heuristic by about 0.03 to 0.06 per move in the midgame.

## E. Midgame decision types (15,000 positions at moves 11 to 15)

| Type | Share of decisions | Regret per decision | Share of regret |
|---|---|---|---|
| Some cell scores (extend a cluster) | 75.3% | 0.34 | 60% |
| No cell scores, digit not on board (seed) | 24.7% | 0.69 | 40% |
| No cell scores, digit on board | 0.04% | n/a | negligible |

Within the first type: the oracle takes the biggest gain 92.8% of the time, and declines it 7.2% of the time. The heuristic declines it only 1.2% of the time. When the oracle declines and the heuristic doesn't, the heuristic loses 1.09 points on average (725 of 11,289 positions). When both take a maximum-gain cell (10,423 positions), the heuristic still loses 0.28 on average, from choosing among cells with equal or similar gain; these cases account for about 46% of all midgame regret.

Overall midgame regret was 0.43 for the tuned heuristic and 0.47 for the simple rule. The four-feature rule below reached 0.34 on the same positions.

## F. Midgame rule: whole-game results

Each variant was tuned on 20,000 games and scored on 200,000 separate games, paired against the baseline (tuned heuristic plus endgame rules, 131.28). Features: neighbour sum, edge, corner, digit × unlike neighbours, unlike neighbours, next digit's gain, room to grow, empty neighbours, digit × empty neighbours, digit × like neighbours.

| Variant | Mean score | Gain over baseline |
|---|---|---|
| All ten features | 132.49 | +1.21 |
| Without room to grow | 132.57 | +1.29 |
| Without neighbour sum | 131.85 | +0.57 |
| Without next digit's gain | 132.18 | +0.90 |
| Without the two unlike-neighbour terms | 132.43 | +1.15 |
| Four features only (neighbour sum, edge, next digit's gain, room to grow) | 132.19 | +0.91 |

The neighbour-sum penalty is the most important single feature. Differences between the top variants are within noise. The variant without room to grow keeps the other terms, including a bonus of about 0.2 × digit per like neighbour and a penalty of about 0.2 per empty neighbour, which is why it doesn't miss it. The four-feature weights are: neighbour sum −0.120, edge +0.306, next digit's gain −0.176, room to grow +0.791.

## G. Method notes

- **Simulator.** Sequences are drawn from a fixed-seed generator, so policies are compared on identical games.
- **Naive optimum.** For each digit with n copies, the best number of adjacent pairs among n cells is e(n) = 0, 0, 1, 3, 6, 8, 11, 13, 17, 20, 22, 26, 29, 31, 35, 39, 42, 44, 48, 52, 55, 57, 61, 65, 69, 72 for n = 0 to 25 (compact filling of the grid by rows). The optimum is the sum over digits of value × e(n).
- **Oracle.** For each candidate cell, simulate many random futures (the next digit is fixed) and continue with the tuned heuristic, switching to the fitted endgame rules for the last six placements. The choice is made on one set of futures and scored on an independent set, so the regret is not inflated by picking the maximum of noisy estimates.
- **Endgame solver.** Exact expectation over the unknown digits, with positions merged when only the cells adjacent to empty cells matter.
- **Fitting.** Weights were found by random search on simulated score, with linear models fitted to the oracle's cell values to identify which features matter.
