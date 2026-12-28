// Rollout advisor vs the rule, paired on fixed sequences.
//   advisor PARAMS|- NGAMES SEED0 ROLLOUTS EXACT_E
// Per move: every empty cell is scored by the mean over ROLLOUTS common random futures of (gain + rule play-out to the end);
// with <= EXACT_E empties after the move the exact value U() replaces the rollout. Prints "id rule advisor" per game.
#include "heur.h"
#include "bound.h"
using namespace dg;
static uint64_t rs;
static inline uint64_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static int ruleGame(const Par& P, const int8_t* seq) { int8_t b[25] = {0}; int tot = 0; for (int t = 0; t < NC; t++) { int v = seq[t], nx = t + 1 < NC ? seq[t + 1] : 0; int c = hchoose(P, b, v, nx); tot += gainAt(b, c, v); b[c] = v; } return tot; }
static int advise(const Par& P, const int8_t* b, int cur, int nxt, int R, int exactE) {
  int e = emptyCount(b);
  if (e == 1) { for (int c = 0; c < NC; c++) if (!b[c]) return c; }
  if (e <= exactE + 1 && e > 1) { int8_t bb[25]; memcpy(bb, b, NC); markDead(bb); double Q[25]; V(bb, cur, nxt, Q); int best = -1; for (int c = 0; c < NC; c++) if (!b[c] && (best < 0 || Q[c] > Q[best] + 1e-9)) best = c; return best; }
  // futures: digits after nxt, e-2 of them
  int L = e - 2; vector<int8_t> fut((size_t)R * max(L, 1));
  for (size_t i = 0; i < fut.size(); i++) fut[i] = (1 + rnd() % D);
  int best = -1; double bv = -1e18;
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double sum = 0;
    for (int r = 0; r < R; r++) {
      int8_t b2[25]; memcpy(b2, b, NC); int tot = gainAt(b2, c, cur); b2[c] = cur;
      int left = e - 1; int v = nxt; const int8_t* f = &fut[(size_t)r * max(L, 1)]; int fi = 0;
      while (left > 0) {
        int nx = left > 1 ? f[fi] : 0;
        int cc = hchoose(P, b2, v, nx); tot += gainAt(b2, cc, v); b2[cc] = v; v = nx; fi++; left--;
      }
      sum += tot;
    }
    double m = sum / R; if (m > bv + 1e-9) { bv = m; best = c; }
  }
  return best;
}
int main(int argc, char** argv) {
  if (argc < 6) { fprintf(stderr, "usage: advisor PARAMS NGAMES SEED0 ROLLOUTS EXACT_E\n"); return 1; }
  Par P; init(5, 5, defaultD()); heurInit(); memo.init(22); defaultP(P); if (string(argv[1]) != "-" && !loadP(P, argv[1])) { fprintf(stderr, "no params\n"); return 1; }
  int N = atoi(argv[2]); uint64_t s0 = strtoull(argv[3], 0, 10); int R = atoi(argv[4]), E = atoi(argv[5]);
  double sd = 0, ss = 0, sr = 0, sa = 0;
  for (int g = 0; g < N; g++) {
    uint64_t r = (s0 + g) * 0x9E3779B97F4A7C15ULL + 12345; rs = r; for (int i = 0; i < 10; i++) rnd();
    int8_t seq[25]; for (int i = 0; i < 25; i++) seq[i] = (1 + rnd() % D);
    int rule = ruleGame(P, seq);
    rs = (s0 + g) * 0xD1B54A32D192ED03ULL + 99; for (int i = 0; i < 5; i++) rnd();
    if (memo.cnt > memo.cap / 2) memo.clear();
    int8_t b[25] = {0}; int tot = 0;
    for (int t = 0; t < NC; t++) { int cur = seq[t], nxt = t + 1 < NC ? seq[t + 1] : 0; int c = advise(P, b, cur, nxt, R, E); tot += gainAt(b, c, cur); b[c] = cur; }
    printf("%d %d %d\n", (int)(s0 + g), rule, tot); fflush(stdout);
    double d = tot - rule; sd += d; ss += d * d; sr += rule; sa += tot;
  }
  double m = sd / N, sdv = sqrt(max(0.0, ss / N - m * m));
  fprintf(stderr, "rule %.3f advisor %.3f diff %.3f +- %.3f (%d games)\n", sr / N, sa / N, m, sdv / sqrt((double)N), N);
  return 0;
}
