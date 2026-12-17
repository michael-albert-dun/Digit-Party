# Early research tools (not maintained)

One-off programs from the heuristic-tuning and analysis phase, rescued from the cloud sandbox. They may not compile against the current `src/` layout without small changes (they `#include "midplay.cpp"` etc.: add `-I../src` and put `p1.txt` next to the binary or set `DP_PARAMS`). `INDEX.txt` lists each file with its first comment line. `vf/` is the value-function experiment (linear V per number of empties, fit on 30,000 games; it played worse than the rules); its large labelled data sets were not kept.

Larger sandbox-only data that was *not* copied (regenerable): `d3/`, `d4/` (labelled positions at 7–10 empties, up to 56,000 at e=8), `vf/d0.txt d1.txt`.
