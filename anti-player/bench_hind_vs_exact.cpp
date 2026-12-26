// How good is "play the cell with the highest hindsight survival probability"?  On positions with e empties (reached by the policy without a pair), compare for every candidate cell
//   v = EXACT probability of surviving to the end under optimal online play (relabelling solver, BIN mode),   h = hindsight probability (sampled futures, N each).
// Reports how often the hindsight-best cell is not an exact-best cell, and the mean loss in success probability.  usage: bench_hind_vs_exact e npos [N=20000] [seed]
#include <chrono>
#define NOMAIN_SURV
#include "survival_exact.cpp"
#include "hindsight.h"
int main(int argc, char** argv) {
  setenv("ANTI_PARAMS", "best_zero.txt", 0); init(); initE(); initAdj(); initTR(); initHind(); loadParams(); BIN = true; tabInit(24);
  int e = atoi(argv[1]), npos = atoi(argv[2]), N = argc > 3 ? atoi(argv[3]) : 20000; uint64_t T = argc > 4 ? atoll(argv[4]) : 99; auto rr = [&]() { T ^= T << 13; T ^= T >> 7; T ^= T << 17; return T; };
  int nlose = 0, ndiff = 0, ntot = 0; double regret = 0, maxr = 0, sumV = 0, sumH = 0, sumHbest = 0; int nHtopV = 0;
  for (int p = 0; p < npos; p++) { int8_t b[25]; int seq[25];
    for (;;) { for (int i = 0; i < 25; i++) seq[i] = 1 + rr() % 9; memset(b, 0, 25); bool ok = true; for (int i = 0; i < 25 - e && ok; i++) { int c = antiMove(PAR, b, seq[i], seq[i + 1]); if (gainAt(b, c, seq[i]) > 0) ok = false; b[c] = seq[i]; } if (ok) break; }
    int cur = seq[25 - e], nxt = seq[26 - e];
    int8_t bc[25]; memcpy(bc, b, 25); canonB(bc); for (auto& en : TAB) { en.a = ~0ULL; en.b = ~0ULL; } TCOUNT = 0; double Q[25]; Vsurv2(bc, cur, nxt, Q);
    double vstar = -1; for (int c = 0; c < 25; c++) if (!b[c]) vstar = max(vstar, Q[c]);
    // hindsight value of each safe cell, same futures
    vector<int> fut((size_t)N * 25); for (auto& x : fut) x = 1 + rr() % 9;
    double hb = -1, hv[25]; int hc = -1;
    for (int c = 0; c < 25; c++) if (!b[c]) { hv[c] = 0; if (gainAt(b, c, cur) > 0) continue; int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; int succ = 0, d[25];
      for (int s = 0; s < N; s++) { d[0] = nxt; for (int i = 0; i < e - 2; i++) d[1 + i] = fut[(size_t)s * 25 + i]; succ += feasible(b2, d, e - 1); } hv[c] = (double)succ / N; if (hv[c] > hb) { hb = hv[c]; hc = c; } }
    double loss = vstar - Q[hc]; ntot++; regret += loss; maxr = max(maxr, loss); sumV += vstar; sumHbest += hb; if (loss > 1e-9) nlose++;
    // is the hindsight value of the exact-best cell lower than that of another cell (i.e. do they rank differently)?
    int vc = -1; for (int c = 0; c < 25; c++) if (!b[c] && (vc < 0 || Q[c] > Q[vc])) vc = c; if (hc != vc && fabs(Q[hc] - Q[vc]) > 1e-9) ndiff++;
  }
  printf("e=%d, %d positions: exact best success prob (mean) %.4f; hindsight bound of its chosen cell %.4f (optimism %.4f)\n", e, ntot, sumV / ntot, sumHbest / ntot, (sumHbest - sumV) / ntot);
  printf("   hindsight-best cell is not an exact-best cell in %d of %d positions; mean loss %.4f (largest %.3f)\n", nlose, ntot, regret / ntot, maxr);
}
