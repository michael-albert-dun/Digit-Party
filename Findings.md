# Findings so far

Status: 18 December 2026 (evening). This is a plain-language summary; the details and the code are in `experiments/`, and the working notes are in `CLAUDE.md`.

Each finding is tagged by how firmly we know it:

- **[Measured]** counted or computed directly, with the noise stated where it matters.
- **[Estimate]** built from measurements plus at least one assumption.
- **[Argued]** a reasoning, not a proof. Treat it as a good guess.

## The yardstick

A game's score is compared with the **naive optimum**: the best score you could get by packing the digits you were dealt into the 25 cells as well as possible, ignoring the order they arrive in. It averages about 146.5 points per game. **[Measured]** (We brute-forced the best packing for every group size, and it matches a published formula.)

In about 1 game in 20 the naive optimum can't actually be reached by any arrangement (a published result; the average shortfall is about 2.5 points in those games). Averaged over all games that is roughly 0.1 points, so we ignore it. **[Measured elsewhere, effect on us estimated]**

"Percentage" below always means the average of each game's own percentage.

## How well do we play?

- Simple hand-written rules score about **90.5%** of the naive optimum. **[Measured]**
- The full advisor (it tries out each move by playing many random futures forward, and plays the last few moves exactly) scores about **92.5%**, give or take 0.1, over 3,300 games. **[Measured]**
- A rule fitted to the advisor's choices (next section) improves the advisor itself a little: on 3,400 paired games it scores about **92.7%** instead of 92.5%, i.e. about +0.37 points a game with an error of about 0.15 (+0.2 percentage points). Probably real, but small. **[Measured]** The advisor in the GUI now uses it.
- The advisor beats the old rules by about 3 points a game on average, but any single game can swing by 50 points either way. Luck of the deal dominates. **[Measured]**
- Percentages quoted before 17 December in older notes are about 0.3 points too high, because of an inexact table we have since fixed. **[Measured]**

## Where the advisor's advantage comes from

- Almost none of it comes from the first four moves, and almost none from the last three. It is spread fairly evenly over moves 5 to 22. **[Measured]**
- A handful of moves matter a lot: in more than half of games there is one decision worth a point or more. **[Measured]** These values are estimated by simulation, so individual ones are noisy.
- The advisor and the rules usually agree in the opening. One systematic difference is a particular move 4 (after three corners are taken), where the advisor does better. Patching the rules for it might gain 0.1 to 0.2 points a game. **[Estimate]**
- Games with one very common digit seem to go worse for the advisor, but this is mostly a trap in the data: games where a digit later turns out common are the ones where the rest of the game went a certain way. It is not evidence about how the advisor plays. **[Argued, with a check]**
- Properties of the deal (how many distinct digits, when high digits arrive, and so on) explain only about 2% of how well either player does. **[Measured]**

## A better rule, learned from the advisor

We logged what the full advisor would play on 1,000 games and compared it with the hand-written rules. Most of the advisor's gain over the rules comes from choosing among cells that score the same right now, often keeping more open space early, and occasionally giving up a few points now for a better position later. **[Measured]**

We then fitted a new cell-scoring rule for the middle of the game (8 to 18 empty cells) to imitate the advisor, and improved it twice by letting it play and asking the advisor what it would have done on those boards. **[Measured]**

- Played against the old rules on 500,000 fresh games, the new rule gains about **0.66 points a game** (about 0.45% of the naive optimum) and stopped improving after the second round. That is roughly a fifth of the advisor's own edge over the rules. **[Measured]**
- It did not help in the opening (first 6 or 7 moves): nothing simple predicted the advisor's choices there. **[Measured]**
- Put inside the advisor as the way it plays out its simulated futures, it gave about +0.37 points a game (error about 0.15; 3,400 paired games). **[Measured, modest evidence]** Earlier looks at fewer games read higher (+0.74, then +0.44); that was partly luck.
- We then repeated the whole loop four more times (the improved advisor labelling fresh games, a new rule fitted, and so on). The rule alone improved a little more, to about +0.76 points a game over the old rules, and then stopped. But putting those rules inside the advisor made no measurable difference (-0.06, error 0.14). So this way of improving the advisor has probably hit its plateau. **[Measured]** That is a limit of this method, not evidence about how good perfect play can be.

## The price of not knowing the future

Compare a perfect player who sees only the current and next digit with someone who knows the whole future. Call the difference the **price of unknown order**.

- With few cells left we can solve the game exactly. With 3 empty cells the price is about 0.7 points; at 9 it is about 5.4. **[Measured]**
- Perfect play recovers only about a fifth of the gap to full foresight at 5 to 9 empties. Most of the gap is simply unavoidable. **[Measured]**
- The price is a little lower (about 4 to 6%) on boards built by the advisor than on boards built by the simple rules, at least out to 14 empties. Beyond 9 empties this rests on a cheaper stand-in for the exact answer, which agreed with the exact answer where we could compare. **[Measured to 9 empties, Estimate to 14]**

## How good could a perfect player be?

"God" here means the best possible play using only the current and next digit.

Our reasoning: whatever God does in the first 11 moves, a player who knew the future could do at least as well from the same position. So God can never do better than the full-foresight total minus the price of unknown order at that point.

That puts God's percentage somewhere between the best strategy we have (the advisor, about 92.5% to 92.8%) and about **94%**. Our best guess is **93.0% to 93.5%**. **[Argued]**

What this rests on, roughly from most to least worrying:

1. The price at 14 empties is extrapolated from smaller sizes and from a stand-in measurement. **[Estimate]**
2. We assume boards that God would reach look like the advisor's, not wildly different. The evidence is that rules boards and advisor boards give prices within a few percent, which is encouraging but not proof.
3. We assume the advisor's rollout search recovers about 90% of what exact play would gain at those sizes. This was checked only up to 9 empties.
4. The 94% ceiling ignores anything God might gain in the first 11 moves. That makes the ceiling safe on that count, but the true figure is probably well below it.

## Small boards (a side check)

On 3×3 and 4×4 boards with only digits 1 to 3, solved exactly, the best online player gets about 98% of what perfect foresight gets (98.2% and 98.0%). **[Measured]** Seeing the next digit closes a smaller share of the gap on the bigger board (38% against 24.5%). **[Measured]** These boards are too easy to say much about the real game, so we don't carry the 98% over to 5×5.

## Still open

- Is the 90% rollout-capture assumption right at 10 to 14 empties? (A stronger search would tell us.)
- How much of the advisor-to-ceiling gap is real? We have no measurement at 15 to 24 empties.
- A stronger continuation (for example a short search instead of a fixed rule) inside the advisor's simulations might lift the plateau; we have not tried it.
- The opening book was computed with the old rollout rule and has not been recomputed.
- Can the opening be improved by a different kind of rule? Nothing we tried predicted the advisor's early choices.
