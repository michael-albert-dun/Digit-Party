# How the Digit Party advisor works, and how we got here

This is a plain-language account of how the advisor was built and what its policies do. It says nothing about using the program. The aim is to give a reader the picture of why it plays the way it does.

---

## 1. The problem in one paragraph

You fill a 5×5 grid with 25 digits that arrive one at a time. Each digit is random from 1 to 9, and you see only the current digit and the next one. A placed digit never moves. You score a digit's value for every pair of equal digits that touch, diagonals included. So the game is a constant trade-off. Every digit uses up a cell, and a cell spent on a digit that scores nothing is a cell that a future digit can no longer score in. Good play is mostly about which cells to spend and when.

## 2. How we measure

Results are quoted as a percentage of the **naive optimum**. That is the score you would get if you knew all 25 digits in advance and could pack all the copies of each digit into one tight cluster. It is almost always reachable in hindsight, but no player can reach it live, so 100% is a ceiling, not a target. It averages about 146 points per game.

## 3. The ladder: from rules to search

Each step below was measured by playing a large number of simulated games on the same digit sequences, so the differences are not luck.

| Level | What it is | Roughly |
|---|---|---|
| Starting rules | One heuristic for the early game, plus simple rules for the endgame | 90% |
| Plus a midgame rule | A short rule for the middle of the game | 90.7% |
| Plus a rule for the late middle | A richer rule for when 7 to 12 cells remain | 91% |
| The advisor | The best rules, plus a search that tries out futures, plus exact solving at the end | about 92.5% |

The last step is worth about three points per game, which is more than all the rule improvements before it combined. That is why the advisor uses search and does not rely on rules alone.

## 4. How the rules were built

**First, a simulator.** We wrote a fast simulator that plays thousands of games with any policy and reports its average. Every claim in this guide rests on that. We never trusted a rule because it sounded good.

**Second, a heuristic for the early game.** Early placements have little to lose or gain, so the first policy was a heuristic whose weights were tuned by simulation. It scores each empty cell by what the digit gains there, how much room is left around it, how useful the cell is to other digits, and how well it fits the digit coming next.

**Third, separate rules for each stage.** The game turns out to have different problems at different stages, so one rule for the whole game was never going to be best.

- **Opening (moves 1 to 8).** The rules already do about as well as a one-step search can here. Few real mistakes are available this early.
- **Early middle (moves 9 to 13).** A short rule works better than the tuned heuristic. It is mainly about what a cell is worth to the digits that might come later. A cell beside big digits is valuable, so you shouldn't waste it on a digit that doesn't match. It also weighs how much room a growing cluster has, and it avoids taking the spot the next digit wants.
- **Late middle (moves 14 to 19, with 7 to 12 cells left).** This is where the most remaining points are. The rule here adds more care. It protects the best spot for the next digit even after this move, keeps every remaining empty cell useful, and avoids burying the neighbourhood of a big digit under a different one.
- **Endgame (the last six placements).** The same ideas apply, but the next digit matters more and more as fewer cells remain. With only two cells left the answer is exact. The last digit goes wherever the two known digits lose the least.

**Fourth, a judge.** To find out where rules were still going wrong, we built an "oracle". For a position, it tries each possible cell, plays out many random futures with the rules, and averages the score. The cell with the best average is the oracle's choice. The oracle isn't perfect play, because it still uses the rules after the first move, but it is a very good yardstick. Comparing the rules to the oracle, decision by decision, showed where the headroom is.

## 5. What the oracle showed

- In the first half of the game the rules are already close to the oracle, so there is little to gain.
- Most of the headroom is when 7 to 12 cells remain, and in the final six moves.
- The mistakes that remain are mostly "cliff" decisions, such as spending a cell next to three big digits to gain a couple of points. A rule built from local features doesn't see that a cell is much more valuable than its neighbours suggest.

## 6. What the advisor does on top of the rules

The advisor does not just apply the rules. For each empty cell it works as follows:

1. **Simulate many futures.** It places the current digit in that cell, draws the remaining digits at random, plays them out with the rules, and records the score. The same random futures are used for every cell, so cells are compared fairly.
2. **Drop clear losers early.** Once a cell is clearly behind the leader, it stops being simulated. The effort goes to the cells that are still in contention. This makes the search several times faster without changing the answer.
3. **Balance the futures.** In the late middle it makes sure each possible pair of the next two unknown digits appears equally often, which removes some random noise.
4. **Solve the endgame exactly.** With six or fewer cells left, it works out the best placement over every possible future, so the answer is exact, not an estimate. At seven cells it shows a quick estimate first, then the exact answer a little later.
5. **Use an opening book.** The first two moves are precomputed with far more effort than the live search could afford, so they come back instantly.

## 7. Things we tried that did not help

- **Value-function approach.** We tried scoring a move by the estimated worth of the board it leaves behind. It played worse than the rules, probably because small differences between candidate moves are exactly what such an estimate can't resolve.
- **More data and more flexible models.** More training positions did not reduce the remaining error. A more flexible model gained a little, about a fifth, but nothing a person could follow.
- **"Shared room to grow" features.** The idea that two big groups compete for the same empty cells is sensible. The versions we tried added almost nothing.
- **A neural network on the raw board.** It did worse than the rules in the time we gave it, and it gave no sign of hidden structure.

## 8. Limits and what is still open

- **The advisor is not perfect play.** Its simulations use rules after the first move, so it improves on the rules by one step at a time. Anything that depends on planning several moves ahead is only partly captured.
- **The true ceiling is unknown.** We know the advisor is at about 92.5% and that 100% is unreachable. We don't know the best any online player can do. One experiment under way measures how much extra lookahead would be worth, as a rough guide to that ceiling.
- **Estimates are noisy.** A single game varies by tens of points, so differences between policies are only visible in the averages over many games.
