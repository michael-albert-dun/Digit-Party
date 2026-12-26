// check: new exact solver against the old one;  bench e n: time/states/memory of the new solver on n positions with e empties (old solver too with "old")
#include <chrono>
#define NOMAIN_SURV
#include "survival_exact.cpp"
static uint64_t TS = 4242; static uint64_t trand() { TS ^= TS << 13; TS ^= TS >> 7; TS ^= TS << 17; return TS; }
static void gamePos(int e, int8_t* b, int& cur, int& nxt) {
  for (;;) { int seq[25]; for (int i = 0; i < 25; i++) seq[i] = 1 + trand() % 9; memset(b, 0, 25); bool ok = true;
    for (int i = 0; i < 25 - e && ok; i++) { int d = seq[i], nx = seq[i + 1]; int c = antiMove(PAR, b, d, nx); if (gainAt(b, c, d) > 0) ok = false; b[c] = d; }
    if (ok) { cur = seq[25 - e]; nxt = e > 1 ? seq[26 - e] : 0; return; } } }
static double brute(const int8_t* b, int cur, int nxt) { int e = emptyCnt(b), idx = 25 - e; double best = -1e18;
  for (int c = 0; c < 25; c++) if (!b[c]) { double v; if (gainAt(b, c, cur) > 0) v = idx; else if (e == 1) v = 25; else { int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; if (e == 2) v = brute(b2, nxt, 0); else { double s = 0; for (int x = 1; x <= 9; x++) s += brute(b2, nxt, x); v = s / 9; } } best = max(best, v); }
  return best; }
static double now() { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); }
int main(int argc, char** argv) {
  setenv("ANTI_PARAMS", "best_zero.txt", 0); init(); initE(); initAdj(); initTR(); loadParams(); string mode = argv[1];
  int lg = getenv("SURV_MEMO_LOG2") ? atoi(getenv("SURV_MEMO_LOG2")) : 24;
  if (mode == "check") { tabInit(lg); double mx = 0; int n = 0, nb = 0;
    for (int e = 1; e <= 7; e++) for (int i = 0; i < (e <= 5 ? 40 : 10); i++) { int8_t b[25]; int cur, nxt; gamePos(e, b, cur, nxt); int8_t bc[25]; memcpy(bc, b, 25); canonB(bc);
      double v2 = Vsurv2(bc, cur, nxt); memoS.clear(); double v1 = Vsurv(bc, cur, nxt); if (e <= 5) { double bf = brute(b, cur, nxt); if (fabs(bf - v2) > 1e-9) { nb++; printf("BRUTE MISMATCH e=%d %.9f %.9f\n", e, bf, v2); } }
      // old solver includes 1e-4*gain tie-break terms, so compare with a tolerance
      mx = max(mx, fabs(v1 - v2)); n++; }
    printf("%d positions: max |old - new| = %.5f (old has a 1e-4*gain tie-break term; tolerance 0.01), brute-force mismatches %d\n", n, mx, nb); return mx > 0.01 || nb; }
  int e = atoi(argv[2]), n = atoi(argv[3]); bool old = argc > 4 && !strcmp(argv[4], "old"); double t2 = 0, t1 = 0; long long nodes = 0; size_t maxCount = 0;
  for (int i = 0; i < n; i++) { int8_t b[25]; int cur, nxt; gamePos(e, b, cur, nxt); int8_t bc[25]; memcpy(bc, b, 25); canonB(bc);
    tabInit(lg); NODES = 0; double t = now(); double v2 = Vsurv2(bc, cur, nxt); t2 += now() - t; nodes += NODES; maxCount = max(maxCount, TCOUNT);
    if (old) { memoS.clear(); t = now(); double v1 = Vsurv(bc, cur, nxt); t1 += now() - t; if (fabs(v1 - v2) > 0.01) printf("MISMATCH %.5f %.5f\n", v1, v2); }
    if (i == 0 && old) printf("   old solver memo entries (first position): %zu\n", memoS.size()); }
  printf("e=%d, %d positions: new solver %.2f s per position, %.0f expanded nodes, %zu memo entries (max; %.0f MB at 24 bytes)", e, n, t2 / n, (double)nodes / n, maxCount, maxCount * 24 / 1e6);
  if (old) printf("; old solver %.2f s per position", t1 / n); printf("\n"); }
