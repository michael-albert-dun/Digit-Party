// Tests for the anti-advisor.  Run:  bash run_tests.sh [quick|full]      (quick ~1 min; full adds T6, the budget check, and T7, a 60-game comparison, ~10-15 min)
#define NOMAIN_AA
#include "anti_advisor.cpp"
#include <functional>
static int FAILS = 0, CHECKS = 0;
#define CHECK(name, cond, ...) do { CHECKS++; bool ok_ = (cond); printf("  %s %s", ok_ ? "PASS" : "FAIL", name); printf("" __VA_ARGS__); printf("\n"); if (!ok_) FAILS++; } while (0)
static uint64_t TS = 99;
static uint64_t trand() { TS ^= TS << 13; TS ^= TS >> 7; TS ^= TS << 17; return TS; }
// random position with e empties: random digits in random cells (not a legal game history, which is fine for testing the solver)
static void randPos(int e, int8_t* b, int& cur, int& nxt) { memset(b, 0, 25); int cells[25]; for (int i = 0; i < 25; i++) cells[i] = i; for (int i = 24; i > 0; i--) swap(cells[i], cells[trand() % (i + 1)]);
  for (int i = 0; i < 25 - e; i++) b[cells[i]] = 1 + trand() % 9; cur = 1 + trand() % 9; nxt = e > 1 ? 1 + trand() % 9 : 0; }
// independent reference: plain recursion, no memo, no canonicalisation
static double brute(const int8_t* b, int cur, int nxt) { int e = emptyCnt(b); double best = 1e18;
  for (int c = 0; c < 25; c++) if (!b[c]) { double v = gainAt(b, c, cur);
    if (e > 1) { int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; if (e == 2) v += brute(b2, nxt, 0); else { double s = 0; for (int x = 1; x <= 9; x++) s += brute(b2, nxt, x); v += s / 9; } }
    best = min(best, v); }
  return best; }
// exact expected score of following the anti-player policy
static double polVal(const int8_t* b, int cur, int nxt) { int e = emptyCnt(b); int c = antiMove(PAR, b, cur, nxt); double v = gainAt(b, c, cur); if (e == 1) return v;
  int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; if (e == 2) return v + polVal(b2, nxt, 0); double s = 0; for (int x = 1; x <= 9; x++) s += polVal(b2, nxt, x); return v + s / 9; }
static int pairScore(const int8_t* b) { int s = 0; for (int c = 0; c < 25; c++) for (int k = 0; k < NN[c]; k++) { int d = NB[c][k]; if (d > c && b[c] == b[d]) s += b[c]; } return s; }
static void transformBoard(const int8_t* b, int sym, int8_t* o) { for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++) { int rr = r, cc = c; if (sym & 1) cc = 4 - cc; if (sym & 2) rr = 4 - rr; if (sym & 4) swap(rr, cc); o[rr * 5 + cc] = b[r * 5 + c]; } }

int main(int argc, char** argv) {
  init(); initE(); initAdj(); loadParams(); bool full = false; vector<string> only; for (int i = 1; i < argc; i++) { if (!strcmp(argv[i], "full")) full = true; else if (strcmp(argv[i], "quick")) only.push_back(argv[i]); }
  auto want = [&](const char* t) { if (only.empty()) return true; for (auto& o : only) if (o == t) return true; return false; };
  if (!want("T1")) goto skipT1; printf("T1  exact minimiser against an independent brute-force recursion (no memo, no canonicalisation)\n");
  { int bad = 0, n = 0; double maxd = 0; for (int e = 1; e <= 5; e++) for (int i = 0; i < 25; i++) { int8_t b[25]; int cur, nxt; randPos(e, b, cur, nxt); memoMin.clear(); double v = Vmin(b, cur, nxt), w = brute(b, cur, nxt); maxd = max(maxd, fabs(v - w)); bad += fabs(v - w) > 1e-9; n++; }
    CHECK("Vmin == brute force on 125 positions with 1-5 empties", bad == 0, " (max difference %.2e)", maxd); }
  skipT1:;
  if (!want("T2")) goto skipT2; printf("T2  bounds: exact minimum <= expected score of the anti-player policy; and >= 0\n");
  { int bad = 0, n = 0; double gap = 0, minv = 1e9; for (int e = 3; e <= 6; e++) for (int i = 0; i < 15; i++) { int8_t b[25]; int cur, nxt; randPos(e, b, cur, nxt); memoMin.clear(); double v = Vmin(b, cur, nxt), p = polVal(b, cur, nxt); bad += v > p + 1e-9; gap += p - v; minv = min(minv, v); n++; }
    CHECK("Vmin <= policy value on 60 positions", bad == 0, " (mean policy excess %.3f)", gap / n); CHECK("Vmin >= 0", minv >= -1e-12); }
  skipT2:;
  if (!want("T3")) goto skipT3; printf("T3  symmetry: the 8 rotations/reflections of a position have the same exact value\n");
  { int bad = 0; double maxd = 0; for (int i = 0; i < 12; i++) { int e = 4 + i % 3; int8_t b[25]; int cur, nxt; randPos(e, b, cur, nxt); memoMin.clear(); double v0 = Vmin(b, cur, nxt);
      for (int s = 1; s < 8; s++) { int8_t o[25]; transformBoard(b, s, o); memoMin.clear(); double v = Vmin(o, cur, nxt); maxd = max(maxd, fabs(v - v0)); bad += fabs(v - v0) > 1e-9; } }
    CHECK("value invariant under all 7 non-trivial symmetries (12 positions)", bad == 0, " (max difference %.2e)", maxd); }
  skipT3:;
  if (!want("T4")) goto skipT4; printf("T4  scoring and legality: incremental gains == pair count of the final board; every cell filled once; deterministic\n");
  { int bad = 0, bad2 = 0, badDet = 0; int saveMax = MAXFUT, saveEx = EXACT_MAX; MAXFUT = 600; EXACT_MAX = 5; for (int g = 0; g < 12; g++) { int seq[25]; mkseq(9000000 + g, seq); int8_t b[25];
      rs = 1000 + g; int s1 = playAdvisor(seq, b); int pcount = pairScore(b); bad += (s1 != pcount); int filled = 0; for (int c = 0; c < 25; c++) filled += (b[c] >= 1 && b[c] <= 9); bad2 += (filled != 25);
      int cnt[10] = {0}; for (int c = 0; c < 25; c++) cnt[b[c]]++; int cs[10] = {0}; for (int i = 0; i < 25; i++) cs[seq[i]]++; for (int d = 1; d <= 9; d++) bad2 += (cnt[d] != cs[d]);
      rs = 1000 + g; int s2 = playAdvisor(seq); badDet += (s1 != s2); } MAXFUT = saveMax; EXACT_MAX = saveEx;
    CHECK("incremental score == pair count of final board (12 games)", bad == 0); CHECK("final board is a permutation of the dealt digits", bad2 == 0); CHECK("same seed -> same game", badDet == 0); }
  skipT4:;
  if (!want("T5")) goto skipT5; printf("T5  search quality against the exact answer (6 empties; the search is called directly, not the exact solver)\n");
  { int n = 60; double rS = 0, rP = 0, rR = 0; int aS = 0, aP = 0; int saveMax = MAXFUT; MAXFUT = 6000;
    for (int i = 0; i < n; i++) { int8_t b[25]; int cur, nxt; randPos(6, b, cur, nxt); double Q[25]; exactMinMove(b, cur, nxt, Q); double V = 1e18; for (int c = 0; c < 25; c++) if (!b[c]) V = min(V, Q[c]);
      int t = 19; rs = 5000 + i; int cs = antiSearch(b, t, cur, nxt); int cp = antiMove(PAR, b, cur, nxt); int cr = -1; { int cand[25], nc = 0; for (int c = 0; c < 25; c++) if (!b[c]) cand[nc++] = c; cr = cand[trand() % nc]; }
      rS += Q[cs] - V; rP += Q[cp] - V; rR += Q[cr] - V; aS += (Q[cs] <= V + 1e-9); aP += (Q[cp] <= V + 1e-9); } MAXFUT = saveMax;
    printf("      mean regret (points): search %.3f   anti-player policy %.3f   random cell %.3f ; picks the exact best cell: search %d/%d, policy %d/%d\n", rS / n, rP / n, rR / n, aS, n, aP, n);
    CHECK("search regret < policy regret", rS < rP); CHECK("search regret < random-cell regret / 5", rS < rR / 5); CHECK("search picks an exact-best cell at least as often as the policy", aS >= aP); }
  skipT5:;
  if (!want("T6") || !(full || !only.empty())) goto skipT6; printf("T6  budget: more futures never makes the search clearly worse (7-8 empties, exact regret)\n");
  { int n = 12; double rLo = 0, rHi = 0; int saveMax = MAXFUT; for (int i = 0; i < n; i++) { int8_t b[25]; int cur, nxt; randPos(7, b, cur, nxt); double Q[25]; exactMinMove(b, cur, nxt, Q); double V = 1e18; for (int c = 0; c < 25; c++) if (!b[c]) V = min(V, Q[c]);
      MAXFUT = 450; rs = 11 + i; rLo += Q[antiSearch(b, 18, cur, nxt)] - V; MAXFUT = 12000; rs = 11 + i; rHi += Q[antiSearch(b, 18, cur, nxt)] - V; } MAXFUT = saveMax;
    printf("      mean regret with 450 futures %.3f, with 12000 futures %.3f\n", rLo / n, rHi / n); CHECK("regret(12000 futures) <= regret(450 futures) + 0.02", rHi <= rLo + 0.02 * n); }
  skipT6:;
  if (full) { printf("T7  whole games (60 games, paired; exact below 7 empties, 2000 futures): advisor vs the policy it uses for rollouts\n");
    { int n = 60; double sp = 0, sa = 0, d2 = 0; int saveMax = MAXFUT, saveEx = EXACT_MAX; MAXFUT = 2000; EXACT_MAX = 6; vector<double> d; for (int g = 0; g < n; g++) { int seq[25]; mkseq(5000000 + 3000 + g, seq); rs = 31 + g; int p = playPolicy(seq); int a = playAdvisor(seq); sp += p; sa += a; d.push_back(a - p); } MAXFUT = saveMax; EXACT_MAX = saveEx;
      double m = (sa - sp) / n; for (double x : d) d2 += (x - m) * (x - m); double se = sqrt(d2 / (n - 1) / n);
      printf("      mean score: policy %.3f   advisor %.3f   difference %+.3f +- %.3f\n", sp / n, sa / n, m, se); printf("      (60 games cannot resolve a gain of this size, the scores are small and half the games are 0; run_advisor.sh with 200+ games measures it)\n"); CHECK("advisor is not significantly worse than the policy (difference < +2 se)", m < 2 * se); } }
  printf("\n%d checks, %d failed\n", CHECKS, FAILS); return FAILS ? 1 : 0;
}
