#pragma once
// The anti-advisor: chooses each cell to MINIMISE the expected final score.
//   * 8 or more empties: rollout search with paired random futures.  Each candidate cell is tried on the same futures; after each batch, a cell is dropped if it trails the current leader
//     (is worse = higher) by more than 4 standard errors and more than 0.25 points.  Rollouts continue with the tuned anti-player policy (best.txt, from anti.cpp).  Cap: MAXFUT futures (default 20000).
//   * 7 or fewer empties: exact expectation-minimisation over all digit sequences.
// Same design as the real advisor (experiments/12), with every maximisation turned into a minimisation.
#define NOMAIN_ANTI
#include "anti.cpp"
#include <unordered_map>

static AP PAR; static int MAXFUT = 20000, EXACT_MAX = 7;   // search budget; exact solving at EXACT_MAX or fewer empties (tests lower it to run faster)
static void canonB(int8_t* b) { bool adj[25] = {0}; for (int c = 0; c < 25; c++) if (!b[c]) for (int k = 0; k < NN[c]; k++) adj[NB[c][k]] = true; for (int c = 0; c < 25; c++) if (b[c] && !adj[c]) b[c] = 10; }   // finished cells can no longer matter
static unordered_map<uint64_t, double> memoMin;
#ifndef MEMO_MINE_AA
#define MEMO_MINE_AA 3   // do not cache positions with fewer empties than this (saves memory)
#endif
static uint64_t hk(const int8_t* b, int cur, int nxt) { uint64_t h = 1469598103934665603ULL; for (int c = 0; c < 25; c++) { h ^= (uint64_t)(b[c] + 1); h *= 1099511628211ULL; } h ^= cur * 131 + nxt * 17 + 7; h *= 1099511628211ULL; h ^= h >> 29; h *= 0x9E3779B97F4A7C15ULL; return h ^ (h >> 32); }
static int emptyCnt(const int8_t* b) { int e = 0; for (int c = 0; c < 25; c++) e += !b[c]; return e; }
// exact minimal expected remaining score; if Q != null, per-cell values (1e9 for filled cells)
double Vmin(const int8_t* b, int cur, int nxt, double* Q = nullptr) {
  int e = emptyCnt(b); uint64_t key = 0;
  if (!Q && e >= MEMO_MINE_AA) { key = hk(b, cur, nxt); auto it = memoMin.find(key); if (it != memoMin.end()) return it->second; }
  double best = 1e18; if (Q) for (int c = 0; c < 25; c++) Q[c] = 1e9;
  for (int c = 0; c < 25; c++) if (!b[c]) {
    double v = gainAt(b, c, cur);
    if (e > 1) { int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; canonB(b2);
      if (e == 2) v += Vmin(b2, nxt, 0); else { double s = 0; for (int x = 1; x <= 9; x++) s += Vmin(b2, nxt, x); v += s / 9; } }
    if (Q) Q[c] = v; best = min(best, v); }
  if (!Q && e >= MEMO_MINE_AA) memoMin[key] = best; return best;
}
static int exactMinMove(const int8_t* b, int cur, int nxt, double* Qout = nullptr) {
  memoMin.clear(); double Q[25]; int8_t bc[25]; memcpy(bc, b, 25); Vmin(bc, cur, nxt, Q); int best = -1; double bq = 1e18;
  for (int c = 0; c < 25; c++) if (!b[c] && Q[c] < bq - 1e-12) { bq = Q[c]; best = c; }
  if (Qout) memcpy(Qout, Q, sizeof Q); return best;
}
static long long RUNS = 0;   // rollouts performed (statistics)
static int antiSearch(const int8_t* b, int t, int cur, int nxt) {
  int e = 25 - t; int cand[25], nc = 0; for (int c = 0; c < 25; c++) if (!b[c]) cand[nc++] = c;
  if (nc == 1) return cand[0];
  bool strat = e <= 12; int batch = strat ? 162 : 150; int maxN = max(batch, MAXFUT / batch * batch);
  vector<double> S(nc, 0.0); vector<int16_t> V((size_t)nc * maxN); vector<int> al(nc); for (int k = 0; k < nc; k++) al[k] = k;
  int fut[25]; int n = 0;
  while (n < maxN) { int lim = min(maxN, n + batch);
    for (; n < lim; n++) { for (int i = t + 2; i < 25; i++) fut[i] = rdig(); if (strat && t + 3 < 25) { int s = n % 81; fut[t + 2] = 1 + s % 9; fut[t + 3] = 1 + s / 9; } fut[t] = cur; fut[t + 1] = nxt;
      for (int k : al) { int8_t bb[25]; memcpy(bb, b, 25); int tot = gainAt(bb, cand[k], cur); bb[cand[k]] = cur;
        for (int tt = t + 1; tt < 25; tt++) { int d = fut[tt], nx = tt < 24 ? fut[tt + 1] : 0; int c = antiMove(PAR, bb, d, nx); tot += gainAt(bb, c, d); bb[c] = d; }
        V[(size_t)k * maxN + n] = (int16_t)tot; S[k] += tot; RUNS++; } }
    if (n >= 300 && al.size() > 1) { int L = al[0]; for (int k : al) if (S[k] < S[L]) L = k; vector<int> nx;
      for (int k : al) { if (k == L) { nx.push_back(k); continue; } double s1 = 0, s2 = 0; for (int i = 0; i < n; i++) { double d = V[(size_t)k * maxN + i] - V[(size_t)L * maxN + i]; s1 += d; s2 += d * d; }
        double m = s1 / n, se = sqrt(max(s2 / n - m * m, 1e-12) / n); if (m > 4 * se && m > 0.25) continue; nx.push_back(k); }   // k is worse (higher) than the leader: drop it
      al = nx; }
    if (al.size() == 1) break; }
  int L = al[0]; for (int k : al) if (S[k] < S[L]) L = k; return cand[L];
}
static int adviseMove(const int8_t* b, int t, int cur, int nxt) { int e = 25 - t; if (e == 1) { for (int c = 0; c < 25; c++) if (!b[c]) return c; } if (e <= EXACT_MAX) return exactMinMove(b, cur, nxt); return antiSearch(b, t, cur, nxt); }
// play one game with the policy only and with the advisor; returns scores
static int playPolicy(const int* seq) { int8_t b[25] = {0}; int sc = 0; for (int i = 0; i < 25; i++) { int d = seq[i], nx = i < 24 ? seq[i + 1] : 0; int c = antiMove(PAR, b, d, nx); sc += gainAt(b, c, d); b[c] = d; } return sc; }
static int playAdvisor(const int* seq, int8_t* bout = nullptr) { int8_t b[25] = {0}; int sc = 0; for (int i = 0; i < 25; i++) { int d = seq[i], nx = i < 24 ? seq[i + 1] : 0; int c = adviseMove(b, i, d, nx); sc += gainAt(b, c, d); b[c] = d; } if (bout) memcpy(bout, b, 25); return sc; }
static void loadParams() { const char* f = getenv("ANTI_PARAMS") ? getenv("ANTI_PARAMS") : "best.txt"; long it; double sg; if (!loadAP(PAR, f, &it, &sg)) { fprintf(stderr, "cannot read anti-player parameters %s\n", f); exit(1); } }
#ifndef NOMAIN_AA
int main(int argc, char** argv) {   // anti_advisor first last  : for ids first..last print "id naive policyScore advisorScore"  (boards = uniform i.i.d., seeds 5000000+id)
  init(); initE(); initAdj(); loadParams(); if (getenv("MAXFUT")) MAXFUT = atoi(getenv("MAXFUT"));
  int g0 = atoi(argv[1]), g1 = atoi(argv[2]); int seq[25];
  for (int g = g0; g <= g1; g++) { mkseq(5000000 + g, seq); rs = (uint64_t)(g + 77) * 0x9E3779B97F4A7C15ULL + 1; for (int i = 0; i < 10; i++) rnd();
    int p = playPolicy(seq); int a = playAdvisor(seq); printf("%d %d %d %d\n", g, naiveOpt(seq), p, a); fflush(stdout); }
}
#endif
