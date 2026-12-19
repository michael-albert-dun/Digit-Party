#define NOMAIN
#include "sim.cpp"
#include <unordered_map>

// canonicalise: filled cells not adjacent to any empty become 10 (dead)
static void canon(int8_t* b) {
  bool adj[25] = {0};
  for (int c = 0; c < 25; c++) if (!b[c]) for (int k = 0; k < NN[c]; k++) adj[NB[c][k]] = true;
  for (int c = 0; c < 25; c++) if (b[c] && !adj[c]) b[c] = 10;
}
static unordered_map<uint64_t, double> memo;
#ifndef MEMO_MINE
#define MEMO_MINE 0   // do not cache positions with fewer than this many empties (saves memory; they are cheap to recompute)
#endif
static uint64_t hkey(const int8_t* b, int cur, int nxt) {
  uint64_t h = 1469598103934665603ULL;
  for (int c = 0; c < 25; c++) { h ^= (uint64_t)(b[c] + 1); h *= 1099511628211ULL; }
  h ^= cur * 131 + nxt * 17 + 7; h *= 1099511628211ULL; h ^= h >> 29; h *= 0x9E3779B97F4A7C15ULL; return h ^ (h >> 32);
}
static int emptyCount(const int8_t* b) { int e = 0; for (int c = 0; c < 25; c++) e += !b[c]; return e; }

// exact optimal value from position; if Q != null fill per-cell action values (-1e9 for filled)
double Vopt(const int8_t* b, int cur, int nxt, double* Q = nullptr) {
  int e = emptyCount(b);
  uint64_t key = 0;
  if (!Q && e >= MEMO_MINE) { key = hkey(b, cur, nxt); auto it = memo.find(key); if (it != memo.end()) return it->second; }
  double best = -1e18;
  if (Q) for (int c = 0; c < 25; c++) Q[c] = -1e9;
  for (int c = 0; c < 25; c++) if (!b[c]) {
    double v = gainAt(b, c, cur);
    if (e > 1) {
      int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; canon(b2);
      if (e == 2) v += Vopt(b2, nxt, 0);
      else { double s = 0; for (int x = 1; x <= 9; x++) s += Vopt(b2, nxt, x); v += s / 9; }
    }
    if (Q) Q[c] = v;
    best = max(best, v);
  }
  if (!Q && e >= MEMO_MINE) memo[key] = best;
  return best;
}

// policies: 0 = tuned heuristic p1, 1 = greedy (tie: lowest potential), 2..4 = gain - lam*pot/9
static Params PH;
static double LAM[5] = {0, 1e-3, 0.5, 1.0, 2.0};
static inline int pot(const int8_t* b, int c) { int s = 0; for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (v && v < 10) s += v; } return s; }
int policyMove(int kind, const int8_t* b, int cur, int nxt) {
  if (kind == 0) return hpolicy(PH, b, cur, nxt);
  if (kind == 5) {  // gain minus expected gain the cell would give later digits (known next + average unknowns)
    int e = emptyCount(b); int best = -1; double bs = -1e18;
    for (int c = 0; c < 25; c++) if (!b[c]) {
      double Pi = (e >= 2 ? gainAt(b, c, nxt) : 0) + (e >= 3 ? (e - 2) * pot(b, c) / 9.0 : 0);
      double sc = gainAt(b, c, cur) - Pi; if (sc > bs + 1e-12) { bs = sc; best = c; } }
    return best; }
  int best = -1; double bs = -1e18;
  for (int c = 0; c < 25; c++) if (!b[c]) { double s = gainAt(b, c, cur) - LAM[kind - 1] * pot(b, c) / 9.0; if (s > bs + 1e-12) { bs = s; best = c; } }
  return best;
}
// expected value of following policy from the position
double Vpol(int kind, const int8_t* b, int cur, int nxt) {
  int e = emptyCount(b); int c = policyMove(kind, b, cur, nxt);
  double v = gainAt(b, c, cur); if (e == 1) return v;
  int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur;
  if (e == 2) return v + Vpol(kind, b2, nxt, 0);
  double s = 0; for (int x = 1; x <= 9; x++) s += Vpol(kind, b2, nxt, x); return v + s / 9;
}

#ifndef NOMAIN2
int main(int argc, char** argv) {
  init(); initE(); loadP(PH,getenv("DP_PARAMS")?getenv("DP_PARAMS"):"p1.txt");
  int emin = atoi(argv[1]), emax = atoi(argv[2]), npos = atoi(argv[3]);
  const int K = 6; const char* names[K] = {"tuned-heur", "greedy+lowpot-tiebreak", "gain-0.5*pot/9", "gain-1.0*pot/9", "gain-2.0*pot/9", "gain-Pi(next known)"};
  for (int e = emin; e <= emax; e++) {
    double gapFull[2][K] = {{0}}, reg[2][K] = {{0}}, agree[2][K] = {{0}}, vstar = 0; int n = 0, nu = 0;
    for (int g = 0; n < npos; g++) {
      int seq[25]; mkseq(77000000ULL + g, seq); int8_t b[25] = {0};
      int t = 0; for (; t < 25 - e; t++) { int c = hpolicy(PH, b, seq[t], seq[t + 1]); b[c] = seq[t]; }
      int cur = seq[t], nxt = (t + 1 < 25) ? seq[t + 1] : 0; if (e == 1) nxt = 0;
      canon(b); memo.clear();
      double Q[25]; double V = Vopt(b, cur, nxt, Q);
      vstar += V; n++;
      int mg = 0; for (int c = 0; c < 25; c++) if (!b[c]) mg = max(mg, gainAt(b, c, cur));
      bool useless = (mg == 0); nu += useless;
      for (int k = 0; k < K; k++) {
        int c = policyMove(k, b, cur, nxt); double gf = V - Vpol(k, b, cur, nxt);
        for (int w = 0; w < 2; w++) if (w == 0 || useless) { reg[w][k] += V - Q[c]; agree[w][k] += (Q[c] > V - 1e-9); gapFull[w][k] += gf; }
      }
    }
    printf("e=%d  positions=%d (useless-digit positions %d = %.0f%%)  mean V*=%.2f\n", e, n, nu, 100.0 * nu / n, vstar / n);
    for (int w = 0; w < 2; w++) { int m = w ? nu : n; if (!m) continue; printf("  [%s]\n", w ? "useless digit (no cell gains)" : "all positions");
      for (int k = 0; k < K; k++) printf("   %-24s 1-step regret %.4f  agree %.1f%%  full-policy gap %.4f\n", names[k], reg[w][k] / m, 100 * agree[w][k] / m, gapFull[w][k] / m); }
    fflush(stdout);
  }
}
#endif
