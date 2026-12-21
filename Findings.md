# Findings so far

Status: 22 December 2026. This is a plain-language summary; the details and the code are in `experiments/`, and the working notes are in `CLAUDE.md`.

Each finding is tagged by how firmly we know it:

- **[Measured]** counted or computed directly, with the noise stated where it matters.
- **[Estimate]** built from measurements plus at least one assumption.
- **[Argued]** a reasoning, not a proof. Treat it as a good guess.

## The yardstick

A game's score is compared with the **naive optimum**: the best score you could get by packing the digits you were dealt into the 25 cells as well as possible, ignoring the order they arrive in. It averages about 146.5 points per game. **[Measured]** (We brute-forced the best packing for every group size, and it matches a published formula.)

In about 1 game in 20 the naive optimum can't actually be reached by any arrangement (a published result; the average shortfall is about 2.5 points in those games). Averaged over all games that is roughly 0.1 points, so we ignore it. **[Measured elsewhere, effect on us estimated]**

"Percentage" below always means the average of each game's own percentage.

All our experiments use digits that are independent and uniform on 1 to 9. The real site's boards are not quite that; see "The site's real boards" at the end. **[Measured]**

## How well do we play?

- Simple hand-written rules score about **90.4 to 90.5%** of the naive optimum. **[Measured]**
- The full advisor (it tries out each move by playing many random futures forward, and plays the last few moves exactly) scores about **92.5%**, give or take 0.1, over 3,300 games. **[Measured]**
- A rule fitted to the advisor's choices (next section) improves the advisor itself a little: on 3,400 paired games it scored about +0.37 points a game better (error about 0.15). A fresh check on 5,000 games never used before gave a smaller +0.21 points (error 0.12): 92.68% against 92.54% for the old advisor. Pooled over 8,400 games the gain is about **+0.27 points a game, or +0.17 percentage points (error about 0.07)**, so the current advisor sits at roughly **92.7%** against 92.5%. Probably real, but small. **[Measured]** The advisor in the GUI now uses it.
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

## Does more search, or a better continuation, help the advisor?

Three further checks (experiments 14, 15 and 16), each aimed at whether the advisor still leaves points on the table.

- **Ten times the search budget does nothing detectable.** With up to 200,000 simulated futures per move instead of 20,000, over 557 paired games, the score changed by +0.007 points a game (error 0.32). The two searches chose a different cell on 8.5% of moves, but most of those were near-ties (mostly with 19 to 25 empties), and even the bigger search's own optimistic estimates add up to only about 0.08 points a game. We can rule out a gain much above 0.6 points a game from sampling alone. **[Measured]** So the advisor's choices are already stable with respect to the budget; the limit is not sampling noise.
- **A stronger way of playing out the futures helps a little, at 10 to 14 empties.** We replaced the fixed rule in the simulations by a small search at every later move (about a thousand times more expensive), on 300 positions. A first pass with a modest choosing sample came out negative (-0.03 points a move), which is what noise in a choice between near-ties would produce. Re-running the 55 positions where it had switched, with ten times the choosing sample, gave +0.16 points per switch (about 3 times its error), with 35% of those positions still switching. **[Measured, modest evidence]** Spread over all positions that is about +0.01 points a move, so perhaps +0.05 points a game from this band. That is probably an underestimate, because switches missed by the first noisy pass are not counted. **[Estimate]** It is far too expensive to use in practice.
- **At 8 empties the advisor is very close to exact.** On 400 positions from advisor games we computed the exact best move. The advisor loses on average 0.016 points a move (error 0.004); it picks a suboptimal cell in 8% of positions, and loses more than half a point in just 2 of 400. The fitted rule on its own loses 0.14 a move and the old rules 0.15, so the search removes about 88% of the rule's regret, which agrees with our earlier 88 to 91%. **[Measured]** The advisor's worst single regret was 1.06 points. There is no sign of a pool of big mistakes at this stage. We could not do 9 empties: the exact solver needs more memory than the machine has.

What this adds up to: the advisor is already close to what rollouts of this kind can give, and where we can check (8 empties) it is nearly exact. We have no direct check at 15 to 24 empties. If the loss were about 0.02 to 0.1 points a move across the 17 moves that use search, that would be 0.3 to 1.7 points a game, roughly 0.2 to 1.2 percentage points. That is a guess, but it is consistent with the 93 to 94% bracket below and does not change it. **[Argued]**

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

- Is the 90% rollout-capture assumption right at 10 to 14 empties? (The stronger-continuation check above is a partial answer: small gains, consistent with it, but not a proof.)
- How much of the advisor-to-ceiling gap is real? We have no measurement at 15 to 24 empties.
- A cheap approximation of the stronger continuation might capture some of the +0.05 points a game seen at 10 to 14 empties; nothing built yet. The same check at 15 to 24 empties has not been done.
- A faster advisor looks possible: since ten times the search gains nothing, stopping early on near-ties should cost almost no strength.
- The opening book has been recomputed with the fitted rule (experiment 17: the best first move is unchanged for all 81 digit pairs, the second move differs in about 28% of positions, mostly near-ties). It is not tuned to the site's real boards.
- Can the opening be improved by a different kind of rule? Nothing we tried predicted the advisor's early choices.

## Browser advisor, whole games

The JavaScript engine behind the GUI and the digit.party userscript (with the new opening book, a 12 second cap per move and exact endgames) played 60 whole games: 92.85% on average, within noise of the C++ advisor on the same games (-0.97 points, error 1.03). That only rules out a gross problem. **[Measured, low power]**

## The site's real boards

Reading digit.party's own code (21 December 2026) showed its boards are not independent uniform digits. The generator first draws a hidden digit, then 25 digits, and throws the whole board away and redraws if that hidden digit appears more than once, or if the board's true maximum score is below 99. So one digit is always scarce (0 or 1 copies, instead of the usual 2.8), the other eight are slightly commoner, and the average maximum is higher (about 153 in random mode, against 146 for uniform boards). **[Measured]** In daily puzzles the seed is the day number, and for the day numbers in use so far (up to at least 1357) the hidden digit is always 1, so daily boards contain at most one 1 and average about 165. In random mode the hidden digit is effectively uniform over 1 to 9 and cannot be seen directly. **[Measured]** (We ported the generator and checked it against the page's own code: identical boards on 3,000 daily seeds and 50 random hashes. The separate copy of the project is in `../dp-real`; nothing here was changed.)

What it does to us:

- The current advisor, which still assumes uniform digits, scores about **92.6% of the site's own maximum on real boards**: 92.55% on 439 daily boards and 92.76% on 762 random boards, against about 92.7% on uniform boards. The comparison of old and current advisor is not separable at those sizes (+0.17 +- 0.29 and +0.03 +- 0.21 percentage points), consistent with the +0.17 measured on 8,400 uniform games. **[Measured]** The advisor is not sensitive to the board distribution.
- An advisor that models the real distribution (hidden digit inferred from the digits seen, random mode) chose better moves in a position-level test of 1,000 positions at 9 to 21 empties: +0.010 +- 0.003 points per move over a same-budget uniform-model control, roughly +0.15 +- 0.05 points a game (about +0.1 percentage points) over the 8 to 22 empties range; every empties group was positive. **[Estimate]** It does not cover the exact endgame, the opening, or a rule refitted on real boards, and a whole-game test cannot confirm an effect this small. We stopped there and did not put it into the GUI or the userscript.
- The site shows your score against its own maximum, which equals our naive optimum on about 95% of boards and is slightly lower on the rest, so the site's percentage is about 0.05 higher than ours on average. **[Measured]**

