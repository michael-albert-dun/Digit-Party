// Tests for the survival advisor.  Run:  bash run_tests.sh survival      (about 1-2 minutes)
#define NOMAIN_SURV
#include "survival_advisor.cpp"
static int FAILS = 0, CHECKS = 0;
#define CHECK(name, cond, ...) do { CHECKS++; bool ok_ = (cond); printf("  %s %s", ok_ ? "PASS" : "FAIL", name); printf("" __VA_ARGS__); printf("\n"); if (!ok_) FAILS++; } while (0)
static uint64_t TS = 4242;
static uint64_t trand() { TS ^= TS << 13; TS ^= TS >> 7; TS ^= TS << 17; return TS; }
// a position reached by the policy after 25-e safe moves (no pair made so far); cur and nxt are the next two digits
static void gamePos(int e, int8_t* b, int& cur, int& nxt) {
  for (;;) { int seq[25]; for (int i = 0; i < 25; i++) seq[i] = 1 + trand() % 9; memset(b, 0, 25); bool ok = true;
    for (int i = 0; i < 25 - e && ok; i++) { int d = seq[i], nx = seq[i + 1]; int c = antiMove(PAR, b, d, nx); if (gainAt(b, c, d) > 0) ok = false; b[c] = d; }
    if (ok) { cur = seq[25 - e]; nxt = e > 1 ? seq[26 - e] : 0; return; } }
}
// independent reference: plain recursion, no memo, no canonicalisation
static double brute(const int8_t* b, int cur, int nxt) { int e = emptyCnt(b), idx = 25 - e; double best = -1e18;
  for (int c = 0; c < 25; c++) if (!b[c]) { int g = gainAt(b, c, cur); double v;
    if (g > 0) v = idx - 1e-4 * g; else if (e == 1) v = 25; else { int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; if (e == 2) v = brute(b2, nxt, 0); else { double s = 0; for (int x = 1; x <= 9; x++) s += brute(b2, nxt, x); v = s / 9; } }
    best = max(best, v); }
  return best; }
// exact expected survival of following the policy
static double polSurv(const int8_t* b, int cur, int nxt) { int e = emptyCnt(b), idx = 25 - e; int c = antiMove(PAR, b, cur, nxt); if (gainAt(b, c, cur) > 0) return idx; if (e == 1) return 25;
  int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; if (e == 2) return polSurv(b2, nxt, 0); double s = 0; for (int x = 1; x <= 9; x++) s += polSurv(b2, nxt, x); return s / 9; }
static void transformBoard(const int8_t* b, int sym, int8_t* o) { for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++) { int rr = r, cc = c; if (sym & 1) cc = 4 - cc; if (sym & 2) rr = 4 - rr; if (sym & 4) swap(rr, cc); o[rr * 5 + cc] = b[r * 5 + c]; } }
int main(int argc, char** argv) {
  setenv("ANTI_PARAMS", "best_zero.txt", 0); init(); initE(); initAdj(); loadParams();
  printf("S1  exact survival value against an independent brute-force recursion (no memo, no canonicalisation)\n");
  { double mx = 0; int n = 0; for (int e = 1; e <= 5; e++) for (int i = 0; i < 25; i++) { int8_t b[25]; int cur, nxt; gamePos(e, b, cur, nxt); int8_t bc[25]; memcpy(bc, b, 25); memoS.clear(); double v = Vsurv(bc, cur, nxt); mx = max(mx, fabs(v - brute(b, cur, nxt))); n++; }
    CHECK("Vsurv == brute force", mx < 1e-9, " (%d positions with 1-5 empties, max difference %.2e)", n, mx); }
  printf("S2  bounds: exact survival >= the policy's expected survival; and idx <= value <= 25\n");
  { int n = 0, bad = 0, bad2 = 0; double ex = 0; for (int e = 3; e <= 6; e++) for (int i = 0; i < 15; i++) { int8_t b[25]; int cur, nxt; gamePos(e, b, cur, nxt); int8_t bc[25]; memcpy(bc, b, 25); memoS.clear(); double v = Vsurv(bc, cur, nxt), p = polSurv(b, cur, nxt); bad += (v < p - 0.01); bad2 += (v > 25 + 1e-9 || v < 25 - e - 1e-3); ex += v - p; n++; }
    CHECK("Vsurv >= policy value (up to the 1e-4*gain tie-break)", bad == 0, " (%d positions, mean gain over the policy %.3f moves)", n, ex / n); CHECK("25-e-0.001 <= Vsurv <= 25", bad2 == 0); }
  printf("S3  symmetry: the 8 rotations/reflections of a position have the same exact value\n");
  { double mx = 0; for (int i = 0; i < 8; i++) { int8_t b[25]; int cur, nxt; gamePos(5, b, cur, nxt); memoS.clear(); int8_t bc[25]; memcpy(bc, b, 25); double v0 = Vsurv(bc, cur, nxt);
      for (int s = 1; s < 8; s++) { int8_t t[25]; transformBoard(b, s, t); memoS.clear(); mx = max(mx, fabs(Vsurv(t, cur, nxt) - v0)); } }
    CHECK("value invariant under all 7 non-trivial symmetries", mx < 1e-9, " (max difference %.2e)", mx); }
  printf("S4  games: survival is the index of the first scoring move; zero score <=> survival 25; deterministic; advisor never below 0\n");
  { int bad = 0, bad2 = 0, badDet = 0, n = 0; int sM = MAXFUT, sE = EXACT_MAX; MAXFUT = 600; EXACT_MAX = 5;
    for (int g = 0; g < 8; g++) { int seq[25]; for (int i = 0; i < 25; i++) seq[i] = 1 + trand() % 9;
      for (int adv = 0; adv < 2; adv++) { rs = 777 + g; int sc, sc2; int sv = playSurv(seq, adv, &sc); rs = 777 + g; int sv2 = playSurv(seq, adv, &sc2); badDet += (sv != sv2 || sc != sc2); bad += ((sc == 0) != (sv == 25)); bad2 += (sv < 0 || sv > 25); n++; } }
    MAXFUT = sM; EXACT_MAX = sE; CHECK("zero score <=> survival 25", bad == 0, " (%d games)", n); CHECK("survival in range", bad2 == 0); CHECK("same seed -> same game", badDet == 0); }
  printf("S5  search quality against the exact answer (6 empties; the search is called directly)\n");
  { int n = 40; double rS = 0, rP = 0; int aS = 0, aP = 0; int sM = MAXFUT; MAXFUT = 6000;
    for (int i = 0; i < n; i++) { int8_t b[25]; int cur, nxt; gamePos(6, b, cur, nxt); double Q[25]; exactSurvMove(b, cur, nxt, Q); double V = -1e18; for (int c = 0; c < 25; c++) if (!b[c]) V = max(V, Q[c]);
      rs = 9000 + i; int cs = survSearch(b, 19, cur, nxt); int cp = antiMove(PAR, b, cur, nxt); rS += V - Q[cs]; rP += V - Q[cp]; aS += (Q[cs] >= V - 1e-3); aP += (Q[cp] >= V - 1e-3); }
    MAXFUT = sM; printf("      mean regret (moves): search %.4f   policy %.4f ; picks an exact-best cell: search %d/%d, policy %d/%d\n", rS / n, rP / n, aS, n, aP, n);
    CHECK("search regret <= policy regret", rS <= rP + 1e-9); CHECK("search regret small (< 0.05 moves)", rS / n < 0.05); }
  printf("\n%d checks, %d failed\n", CHECKS, FAILS); return FAILS != 0;
}
