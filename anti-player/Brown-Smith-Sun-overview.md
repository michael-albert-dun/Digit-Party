# Information relaxations and duality: an overview of Brown, Smith and Sun (2010)

Dec 26, 2026 · @Michael

## Summary

Brown, Smith and Sun (2010) show how to compute an upper bound on the optimal value of a stochastic dynamic program by letting the decision-maker see the future, and then charging a penalty for doing so. The bound is valid for every admissible penalty, and for a suitable penalty it equals the optimal value exactly.

The idea in three steps:

1. In a dynamic program the decision at time t may depend only on what has been revealed by time t (non-anticipativity). Drop that constraint and let the decision-maker see the whole random future. The best value of this relaxed problem, averaged over the randomness, is an upper bound. On its own it is usually far too generous.
2. Subtract a penalty that is larger the more the clairvoyant’s choices exploit information it should not have. Any penalty that has zero expected value against every non-anticipating strategy keeps the bound valid (weak duality).
3. Choose the penalty well. The ideal penalty is built from the true optimal value function, and then the bound is tight (strong duality). In practice one plugs in an approximate value function; the bound stays valid however poor the approximation is, and it improves as the approximation does.

The method pairs with simulation of a heuristic policy, which gives a lower bound. The gap between the two brackets the unknown optimum.

## The setting

The paper’s model is a finite-horizon stochastic control problem written in a filtered-probability form, so that “information” is an object one can vary.

- **Uncertainty and information.** A probability space (Ω, F, P) and times t = 0, …, T, with a filtration (F\_t), F\_0 trivial. F\_t is what the decision-maker knows when choosing the action at time t.
- **Actions and rewards.** A feasible action sequence is a = (a\_0, …, a\_T), with a\_t chosen from a set that may depend on a\_0, …, a\_{t-1}. The reward r\_t(a, ω) is F\_t-measurable and depends on a\_0, …, a\_t only; the total is r(a, ω) = Σ r\_t. The feasible sets and the law of ω do not depend on the actions.
- **Policies.** A policy is a map ω ↦ a(ω). It is non-anticipative if (a\_0, …, a\_t) is F\_t-measurable for each t. Write N for the set of these.
- **The problem.** Maximise E\[r(a)\] over policies in N. The Bellman recursion is V\_{T+1} = 0 and

```latex
V_t(a_0,\dots,a_{t-1}) \;=\; \sup_{a_t}\Big\{\, r_t(a_0,\dots,a_t) + E\big[\,V_{t+1}(a_0,\dots,a_t)\,\big|\,\mathcal F_t\big]\Big\},
```

and V\_0 is the optimal value. Each V\_t is an F\_t-measurable random variable.

The usual Markov-decision-process picture (state, transition kernel) is a special case. The filtered form is used because it makes the relaxation below a one-line definition: replace (F\_t) by a larger filtration.

## Relaxation, penalties and duality

The three definitions below carry the whole theory.

- **Information relaxation.** A filtration (G\_t) with F\_t ⊆ G\_t for every t. Policies adapted to (G\_t) form a set N\_G, and N ⊆ N\_G. Perfect information is G\_t = F for all t: the decision-maker sees the entire future.
- **Penalty.** A function z(a, ω), measurable in the same way as the rewards. It is **dual feasible** if E\[z(a)\] ≤ 0 for every non-anticipative policy a in N.
- **Dual problem.** Minimise, over dual-feasible z, the relaxed value sup over G in N\_G of E\[r(G) − z(G)\].

**Weak duality.** For F in N, z dual feasible, and any relaxation:

```latex
E[r(F)] \;\le\; E[r(F)-z(F)] \;\le\; \sup_{G\in N_{\mathbb G}} E[\,r(G)-z(G)\,].
```

The first step uses E\[z(F)\] ≤ 0, the second uses F in N ⊆ N\_G. Taking the supremum over F gives V\_0 ≤ the relaxed value, for every dual-feasible penalty. With perfect information the right-hand side is a pathwise maximisation, E\[ max over action sequences a of (r(a, ω) − z(a, ω)) \], which one can estimate by sampling ω and solving a deterministic optimisation problem for each sample.

**Strong duality.** The two sides are equal: V\_0 = the infimum over dual-feasible z of the relaxed value, and (if V\_0 is finite) the infimum is attained. A short argument for the perfect-information case, using the penalty built from the true value function (details of measurability are in the paper):

```latex
z^*_t(a,\omega)\;=\;V_{t+1}(a_0,\dots,a_t)(\omega)\;-\;E\big[V_{t+1}(a_0,\dots,a_t)\,\big|\,\mathcal F_t\big].
```

First, z\* is dual feasible with equality: for a non-anticipative policy the action path (a₀, …, aₜ) is Fₜ-measurable, so the two terms have the same expectation and E\[z\*ₜ\] = 0. Second, fix any ω and any action path a. The Bellman recursion gives rₜ + E\[Vₜ₊₁ | Fₜ\] ≤ Vₜ(a₀, …, aₜ₋₁), so

```latex
r(a,\omega)-z^*(a,\omega)=\sum_{t=0}^{T}\Big(r_t+E[V_{t+1}\mid\mathcal F_t]-V_{t+1}\Big)\;\le\;\sum_{t=0}^{T}\big(V_t-V_{t+1}\big)=V_0 ,
```

by telescoping (V\_{T+1} = 0). So the clairvoyant’s penalised reward is at most V\_0 on every sample path, with equality along an optimal policy. The relaxed value is exactly V\_0: the penalty has taken away the whole advantage of foresight.

**Complementary slackness.** A non-anticipative policy F\* and a dual-feasible z\* are both optimal exactly when E\[z\*(F\*)\] = 0 and F\* attains the relaxed supremum for z\*. This is the analogue of the linear-programming statement.

## Choosing a penalty

The ideal penalty needs the unknown value function, so the practical question is which penalties are cheap, always valid, and close to ideal.

**A recipe that is always valid.** Take any functions wₜ(a), each depending on a₀, …, aₜ only. Define

```latex
z_t(a)\;=\;E[\,w_t(a)\mid\mathcal G_t\,]\;-\;E[\,w_t(a)\mid\mathcal F_t\,],\qquad z=\sum_t z_t .
```

This is a martingale-difference construction: for a non-anticipative policy the two conditional expectations coincide in expectation, so E\[zₜ\] = 0 and z is dual feasible whatever the wₜ are. With perfect information, Gₜ is everything and zₜ = wₜ − E\[wₜ | Fₜ\]. The bound is therefore valid for every choice, and the choice only affects how tight it is.

**Three regimes**

1. **No penalty (w = 0).** The bound is E\[max over a of r(a, ω)\], the perfect-hindsight value. Valid, easy, usually loose.
2. **Ideal penalty (wₜ = Vₜ₊₁).** Exactly tight, as shown above, but it needs the quantity we are trying to find.
3. **Approximate penalty (wₜ = v̂ₜ₊₁).** Use any approximation v̂ of the value function: a fitted function, a heuristic’s value, an exact solution of a simplified problem. This is the dual used by Haugh and Kogan for American options. The bound is valid for any v̂, and it tightens as v̂ approaches V. Andersen and Broadie use the continuation value of a heuristic policy for wₜ, estimated by nested simulation, which costs roughly T² simulations per sample.

**How loose can it be?** The paper’s error result says that two dual-feasible penalties give relaxed values that differ by at most the largest expected difference between the penalties over the relaxed policies. So a penalty close to the ideal one gives a bound close to the optimum. It does not give a sharp rate in terms of the error of v̂, and I would not trust a crude v̂ to give a useful bound: the penalty only helps where v̂ captures how much the value changes when information arrives.

**Partial information.** The relaxation need not be perfect. If the decision-maker is given only some of the future (say the next few random draws, or the volatility path but not the price path), the relaxed problem is a smaller dynamic program, the penalty uses conditional expectations given the larger filtration, and the bound is tighter than the perfect-information one for the same w. The paper uses this in its option-pricing example. Cost goes up, because the relaxed problem is no longer a deterministic optimisation per sample.

**Statistical validity.** For a fixed penalty, the pathwise value is a random variable whose mean is the relaxed value, so sample mean plus a multiple of the standard error is a valid upper confidence limit. If the penalty itself is estimated without bias (for instance by sampling inside the conditional expectation), the bound stays valid but looser.

## Computing the bound, with a toy example

**The algorithm** (perfect-information relaxation, penalty from a chosen v̂):

1. Simulate a complete scenario ω: every random draw of the whole horizon.
2. For that fixed ω, solve the deterministic problem: over all action sequences a, maximise the sum over t of ( rₜ − zₜ ), where zₜ = v̂ₜ₊₁(a₀, …, aₜ; ω) − E\[ v̂ₜ₊₁(a₀, …, aₜ) | Fₜ \]. The conditional expectation is over the single next step, so it is often a small exact sum or integral, not a nested simulation.
3. Average the optimal values over many scenarios. The mean is an unbiased estimate of the bound; add a multiple of the standard error for a confidence limit.

The cost sits in step 2. It is a deterministic dynamic program over action paths, and it is easy when the paths collapse onto few states, hard when they do not. A good v̂ is useless if the pathwise problem cannot be solved.

**A toy example.** A fair coin ξ will be tossed. At time 0 you guess H or T; the reward 1 arrives at time 1 if the guess equals ξ. The optimal value is V₀ = 1/2.

- With perfect hindsight and no penalty the clairvoyant always guesses right: the bound is 1.
- Take the ideal penalty. Here V₁(a₀) = 1 if a₀ = ξ and 0 otherwise, and E\[V₁(a₀) | F₀\] = 1/2, so z₀ = 1{a₀ = ξ} − 1/2.
- The penalised reward is 1{a₀ = ξ} − ( 1{a₀ = ξ} − 1/2 ) = 1/2 for every guess and every ξ. The clairvoyant gains nothing, and the bound is exactly 1/2.

A crude approximation v̂ gives something in between. If v̂ were 0.9 in place of 1{a₀ = ξ}, the penalty would be 0.9·1{a₀ = ξ} − 0.45, the penalised reward would be 0.1·1{a₀ = ξ} + 0.45, and the bound would be 0.55: still valid, only 0.05 loose.

**What the paper computes.** Two applications, both with bounds checked against good heuristic policies:

- **Adaptive inventory control** with unknown demand distribution (a model of Treharne and Sox, extended): 84 parameter combinations over 10 periods. Perfect-information and partial-information relaxations were compared; the partial-information bounds had much smaller sampling error, and a good heuristic came within about 2% of the bound.
- **American option pricing** with stochastic volatility and stochastic interest rates (Heston-type volatility): relaxing only volatility and rates, with a simple delta-based penalty, gave gaps of 0.2% to 0.8% of the option value, at lower cost than the Haugh–Kogan and Andersen–Broadie penalties.

These figures are taken from a machine-read copy of the paper and I have not rechecked them against the printed numbers; treat them as indicative.

## What it would mean for Digit Party survival

The survival game fits the framework directly, and the method would give a bound for a fair player that is valid from the empty board, with no assumption about which positions are reached. Whether the bound is tight enough to be useful is open.

| Paper | Digit Party survival game |
| --- | --- |
| Randomness ω | the 25 digits, i.i.d. uniform on 1..9 |
| Information Fₜ | the digits up to the next one: d₀, …, dₜ₊₁ |
| Action aₜ | the cell for digit dₜ |
| Reward | 1 at the end if no two equal digits are adjacent, else 0 |
| Value Vₜ | the exact success probability under optimal play: known for small boards and for the last 8 or 9 empties, unknown earlier |
| Perfect-information relaxation | the clairvoyant player: the hindsight value 0.998 from the empty board |
| Penalty term zₜ | v̂ of the board after the move, with the realised next digit, minus the average of v̂ over the 9 possible values of the digit after that |

A penalty term costs about ten evaluations of v̂, because the one-step conditional expectation is an average over nine digits. Candidates for v̂: the exact value where we have it, the hindsight probability H (a few microseconds per sampled future), or a fitted function of simple board features.

**The difficulty is the pathwise problem.** For each sampled digit sequence one must maximise reward minus penalties over all placement paths, including paths that make a pair (they score 0 but carry penalty terms). That is a deterministic dynamic program over boards. The number of distinct boards in the middle of a game is very large even for a fixed digit sequence, and the digits are no longer interchangeable (they are fixed by the sample), so the relabelling trick does not apply. Merging boards with the same empty cells and the same set of digits next to each empty cell helps, and pruning against the best value found so far may help more. I do not know whether it is tractable on 5×5.

**A cheap first test** is a 3×3 board, where the pathwise problem is tiny and the true fair value is known exactly (for example 0.613 at 9 digit values against a clairvoyant 0.965). Using v̂ = the hindsight probability, the question is how far below 0.965 the dual bound comes. If it lands near 0.65, the method is promising for 5×5; if it stays above 0.9, a crude v̂ does not help and the project is not worth the effort.

**Result of that test (26 Dec 2026).** On the 3×3 board the dual bound with v̂ = hindsight probability closes about 84% of the gap between the exact fair value and the clairvoyant value, at every D from 4 to 11. At D = 9 the bound is 0.670 ± 0.001, against a fair optimum of 0.613 and a clairvoyant value of 0.965. Two checks passed: v̂ = 0 reproduces the clairvoyant value, and v̂ = exact fair value gives the exact value on every sampled sequence (zero variance). The bounds are Monte Carlo estimates over 6000 digit sequences (1500 for D = 5 and 7).

| D | Fair optimum (exact) | Dual bound ± se | Clairvoyant |
| --- | --- | --- | --- |
| 5 | 0.196 | 0.274 ± 0.003 | 0.690 |
| 7 | 0.453 | 0.529 ± 0.003 | 0.906 |
| 9 | 0.613 | 0.670 ± 0.001 | 0.965 |
| 10 | 0.668 | 0.720 ± 0.001 | 0.977 |
| 11 | 0.712 | 0.756 ± 0.001 | 0.985 |

The pathwise problem here enumerates every placement order of a known digit sequence, which is feasible for 9 cells and out of reach for 25; a 5×5 version would need a pruned search or a relaxation restricted to the last few moves.

**Related, weaker relaxation.** Give the player L visible digits instead of 2. This is also a valid upper bound and decreases towards the true value as L falls to 2, but computing it is a stochastic dynamic program (no sampling shortcut), so it is no easier than the exact solve.

## References

**The paper.** D. B. Brown, J. E. Smith and P. Sun, [Information relaxations and duality in stochastic dynamic programs](https://doi.org/10.1287/opre.1090.0796), *Operations Research* 58(4, part 1), 2010, pp. 785–801. The authors’ own copy is [here](https://jimsmith.host.dartmouth.edu/wp-content/uploads/2022/04/Information_Relaxations_and_Duality_in_Stochastic_Dynamic_Programs.pdf); the details above were read from it, through a text extraction that garbled some symbols.

**Origins, as listed in the paper’s bibliography**

- L. C. G. Rogers, Monte Carlo valuation of American options, *Mathematical Finance* 12 (2002) 271–286. An early dual (upper-bound) method for optimal stopping.
- M. B. Haugh and L. Kogan, Pricing American options: a duality approach, *Operations Research* 52(2) (2004) 258–270.
- L. Andersen and M. Broadie, Primal-dual simulation algorithm for pricing multidimensional American options, *Management Science* 50(9) (2004) 1222–1234.
- L. C. G. Rogers, Pathwise stochastic optimal control, *SIAM Journal on Control and Optimization* 46(3) (2007) 1116–1132.
- R. T. Rockafellar and R. J.-B. Wets, Scenarios and policy aggregation in optimization under uncertainty, *Mathematics of Operations Research* 16(1) (1991) 119–147. The stochastic-programming view of non-anticipativity.
- A. Shapiro, D. Dentcheva and A. Ruszczyński, *Lectures on Stochastic Programming: Modeling and Theory*, SIAM, 2009.
- J. T. Treharne and C. R. Sox, Adaptive inventory control for nonstationary demand and partial information, *Management Science* 48(5) (2002) 607–624. The inventory model used in the paper’s example.
- S. L. Heston, A closed-form solution for options with stochastic volatility, *Review of Financial Studies* 6(2) (1993) 327–343. The option model used in the paper’s example.

**Later work (the first two I checked online; the last two are cited from memory, so check them before relying on them)**

- D. B. Brown and J. E. Smith, [Information relaxations, duality, and convex stochastic dynamic programs](https://doi.org/10.1287/opre.2014.1322), *Operations Research* 62(6) (2014) 1394–1415. Penalties built from gradients of an approximate value function.
- D. B. Brown and M. B. Haugh, [Information relaxation bounds for infinite horizon Markov decision processes](https://doi.org/10.1287/opre.2017.1631), *Operations Research* (2017). The infinite-horizon extension.
- D. B. Brown and J. E. Smith, Dynamic portfolio optimization with transaction costs: heuristics and dual bounds, *Management Science* 57(10) (2011) 1752–1770.
- V. V. Desai, V. F. Farias and C. C. Moallemi, Pathwise optimization for optimal stopping problems, *Management Science* 58(12) (2012) 2292–2308.

**Where to start reading.** Section 2 of the 2010 paper (the model, weak and strong duality, complementary slackness) contains the theory above. The Haugh–Kogan and Rogers papers are a good source for the optimal-stopping case, where the pathwise problem is easy.
