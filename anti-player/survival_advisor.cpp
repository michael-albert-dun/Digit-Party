#pragma once
// The SURVIVAL advisor: chooses each cell to MAXIMISE the expected number of moves made before an equal adjacent pair is forced (25 if it never happens).
// "Survival" of a game = index (0-based) of the first move whose placement touches an equal digit, i.e. the number of safe moves made; 25 for a zero-score game.
//   * 8 or more empties: rollout search with paired random futures; rollouts continue with an existing anti-player policy (default best_zero.txt, the zero-share-trained one; env ANTI_PARAMS overrides)
//     and stop at the first forced pair.  A cell is dropped when it trails the leader by more than 4 standard errors and more than 0.05 moves after >= 300 futures.  Cap MAXFUT (default 20000).
//   * 7 or fewer empties: exact expectimax of the expected survival.
//   * Once a pair has been made the survival is settled; the rest of the game is played by the policy (only to report the final score).
#define NOMAIN_AA
#include "anti_advisor.cpp"

static unordered_map<uint64_t, double> memoS;
// exact maximal expected survival from a position (no pair so far); idx = number of moves already made = 25 - empties.  If Q != null, per-cell values (-1e9 for filled cells).
// A cell that scores at once ends the survival at idx (minus a tiny multiple of its gain so that, when every cell scores, the cheapest is chosen).
double Vsurv(const int8_t* b, int cur, int nxt, double* Q = nullptr) {
  int e = emptyCnt(b), idx = 25 - e; uint64_t key = 0;
  if (!Q && e >= MEMO_MINE_AA) { key = hk(b, cur, nxt); auto it = memoS.find(key); if (it != memoS.end()) return it->second; }
  double best = -1e18; if (Q) for (int c = 0; c < 25; c++) Q[c] = -1e9;
  for (int c = 0; c < 25; c++) if (!b[c]) {
    int g = gainAt(b, c, cur); double v;
    if (g > 0) v = idx - 1e-4 * g;
    else if (e == 1) v = 25;
    else { int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; canonB(b2);
      if (e == 2) v = Vsurv(b2, nxt, 0); else { double s = 0; for (int x = 1; x <= 9; x++) s += Vsurv(b2, nxt, x); v = s / 9; } }
    if (Q) Q[c] = v; best = max(best, v); }
  if (!Q && e >= MEMO_MINE_AA) memoS[key] = best; return best;
}
static int exactSurvMove(const int8_t* b, int cur, int nxt, double* Qout = nullptr) {
  memoS.clear(); double Q[25]; int8_t bc[25]; memcpy(bc, b, 25); Vsurv(bc, cur, nxt, Q); int best = -1; double bq = -1e18;
  for (int c = 0; c < 25; c++) if (!b[c] && Q[c] > bq + 1e-12) { bq = Q[c]; best = c; }
  if (Qout) memcpy(Qout, Q, sizeof Q); return best;
}
// survival of one continuation: board bb after placing at move t (t+1 moves made), futures fut[t+1..24]; returns first scoring index (25 if none)
static int rollSurv(int8_t* bb, int t, const int* fut) {
  for (int tt = t + 1; tt < 25; tt++) { int d = fut[tt], nx = tt < 24 ? fut[tt + 1] : 0; int c = antiMove(PAR, bb, d, nx); if (gainAt(bb, c, d) > 0) return tt; bb[c] = d; }
  return 25;
}
static int survSearch(const int8_t* b, int t, int cur, int nxt) {
  int e = 25 - t; int cand[25], nc = 0; for (int c = 0; c < 25; c++) if (!b[c]) cand[nc++] = c;
  if (nc == 1) return cand[0];
  bool strat = e <= 12; int batch = strat ? 162 : 150; int maxN = max(batch, MAXFUT / batch * batch);
  vector<double> S(nc, 0.0); vector<int8_t> V((size_t)nc * maxN); vector<int> al(nc); for (int k = 0; k < nc; k++) al[k] = k;
  int fut[25]; int n = 0;
  while (n < maxN) { int lim = min(maxN, n + batch);
    for (; n < lim; n++) { for (int i = t + 2; i < 25; i++) fut[i] = rdig(); if (strat && t + 3 < 25) { int s = n % 81; fut[t + 2] = 1 + s % 9; fut[t + 3] = 1 + s / 9; } fut[t] = cur; fut[t + 1] = nxt;
      for (int k : al) { int8_t bb[25]; memcpy(bb, b, 25); int g = gainAt(bb, cand[k], cur); int sv; if (g > 0) sv = t; else { bb[cand[k]] = cur; sv = rollSurv(bb, t, fut); }
        V[(size_t)k * maxN + n] = (int8_t)sv; S[k] += sv; } }
    if (n >= 300 && al.size() > 1) { int L = al[0]; for (int k : al) if (S[k] > S[L]) L = k; vector<int> nx;
      for (int k : al) { if (k == L) { nx.push_back(k); continue; } double s1 = 0, s2 = 0; for (int i = 0; i < n; i++) { double d = V[(size_t)L * maxN + i] - V[(size_t)k * maxN + i]; s1 += d; s2 += d * d; }
        double m = s1 / n, se = sqrt(max(s2 / n - m * m, 1e-12) / n); if (m > 4 * se && m > 0.05) continue; nx.push_back(k); }   // k survives less than the leader: drop it
      al = nx; }
    if (al.size() == 1) break; }
  int L = al[0]; for (int k : al) if (S[k] > S[L]) L = k;
  // tie-break: among cells with equal sums prefer the one with the smaller immediate gain
  for (int k : al) if (S[k] == S[L] && gainAt(b, cand[k], cur) < gainAt(b, cand[L], cur)) L = k;
  return cand[L];
}
static int adviseSurv(const int8_t* b, int t, int cur, int nxt) { int e = 25 - t; if (e == 1) { for (int c = 0; c < 25; c++) if (!b[c]) return c; } if (e <= EXACT_MAX) return exactSurvMove(b, cur, nxt); return survSearch(b, t, cur, nxt); }
// plays a game: before the first forced pair with advisor (advisor=true) or policy; afterwards the policy.  Returns survival; *score = final score.
static int playSurv(const int* seq, bool advisor, int* score) {
  int8_t b[25] = {0}; int sc = 0, surv = 25;
  for (int i = 0; i < 25; i++) { int d = seq[i], nx = i < 24 ? seq[i + 1] : 0; int c = (advisor && surv == 25) ? adviseSurv(b, i, d, nx) : antiMove(PAR, b, d, nx); int g = gainAt(b, c, d); if (g > 0 && surv == 25) surv = i; sc += g; b[c] = d; }
  if (score) *score = sc; return surv;
}
#ifndef NOMAIN_SURV
int main(int argc, char** argv) {   // survival_advisor first last : for ids first..last print "id naive policySurv advisorSurv policyScore advisorScore"  (same boards as anti_advisor: uniform, seeds 5000000+id)
  if (!getenv("ANTI_PARAMS")) setenv("ANTI_PARAMS", "best_zero.txt", 1);
  init(); initE(); initAdj(); loadParams(); if (getenv("MAXFUT")) MAXFUT = atoi(getenv("MAXFUT"));
  int g0 = atoi(argv[1]), g1 = atoi(argv[2]); int seq[25];
  for (int g = g0; g <= g1; g++) { mkseq(5000000 + g, seq); rs = (uint64_t)(g + 77) * 0x9E3779B97F4A7C15ULL + 1; for (int i = 0; i < 10; i++) rnd();
    int ps, as; int p = playSurv(seq, false, &ps); int a = playSurv(seq, true, &as); printf("%d %d %d %d %d %d\n", g, naiveOpt(seq), p, a, ps, as); fflush(stdout); }
}
#endif
