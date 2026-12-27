// Baseline policies for signed Digit Party, paired fixed-seed comparison.
//   play POLICY NGAMES SEED0 [DEPTH=2] [EXACT_E=5] [TB=0]
// POLICY: random | greedy | deep.  Prints mean score, mean bound, mean-of-ratios and the per-game scores to stdout lines "g score bound".
// Bound: sum over classes (magnitude d, sign s) of d * M(n_ds), M = max adjacent pairs among n cells of the 5x5 board
// (cells shared between classes and negative contacts are ignored, so this is a strict upper bound).
#include "sg.h"
using namespace sg;
static const int MPAIRS[26] = {0,0,1,3,6,8,11,14,17,20,23,26,30,33,36,39,43,46,49,53,56,60,63,66,69,72};
static uint64_t rs;
static inline uint64_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static int TB = 0;
// tie-break: TB=0 none (first cell), 1 prefer cells with few empty neighbours (pack tightly), 2 prefer many empty neighbours
static inline int tbScore(const int8_t* b, int c) {
  int e = 0; for (int k = 0; k < NNB[c]; k++) e += !b[NBR[c][k]];
  return TB == 1 ? -e : TB == 2 ? e : 0;
}
static int greedyChoice(const int8_t* b, int cur) {
  int best = -1, bg = -1 << 30, bt = -1 << 30;
  for (int c = 0; c < NC; c++) if (!b[c]) { int g = gainAt(b, c, cur), t = tbScore(b, c); if (g > bg || (g == bg && t > bt)) { bg = g; bt = t; best = c; } }
  return best;
}
static double W(int8_t* b, int cur, int nxt, int depth, int exactE) {
  int e = emptyCount(b);
  if (e <= exactE) { int8_t bb[25]; memcpy(bb, b, NC); markDead(bb); return V(bb, cur, nxt, nullptr); }
  double best = -1e18;
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double v = gainAt(b, c, cur);
    if (depth > 1 && e > 1) {
      b[c] = cur; double s = 0;
      for (int i = 0; i < NSV; i++) s += PR[i] * W(b, nxt, SV[i], depth - 1, exactE);
      b[c] = 0; v += s;
    }
    if (v > best) best = v;
  }
  return best;
}
static int deepChoice(int8_t* b, int cur, int nxt, int depth, int exactE) {
  int e = emptyCount(b), best = -1; double bv = -1e18; int bt = -1 << 30;
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double v = gainAt(b, c, cur);
    if (e > 1) {
      b[c] = cur;
      if (e - 1 <= exactE) { int8_t bb[25]; memcpy(bb, b, NC); markDead(bb); v += U(bb, nxt); }
      else if (depth > 1) { double s = 0; for (int i = 0; i < NSV; i++) s += PR[i] * W(b, nxt, SV[i], depth - 1, exactE); v += s; }
      b[c] = 0;
    }
    int t = tbScore(b, c);
    if (v > bv + 1e-9 || (fabs(v - bv) <= 1e-9 && t > bt)) { bv = v; bt = t; best = c; }
  }
  return best;
}
int main(int argc, char** argv) {
  if (argc < 4) { fprintf(stderr, "usage: play random|greedy|deep NGAMES SEED0 [DEPTH EXACT_E TB]\n"); return 1; }
  string pol = argv[1]; int N = atoi(argv[2]); uint64_t s0 = strtoull(argv[3], 0, 10);
  int depth = argc > 4 ? atoi(argv[4]) : 2, exactE = argc > 5 ? atoi(argv[5]) : 5; TB = argc > 6 ? atoi(argv[6]) : 0;
  init(5, 5, defaultD(), 1); memo.init(23);
  double ts = 0, tb = 0, tr = 0, tss = 0;
  for (int g = 0; g < N; g++) {
    rs = (s0 + g) * 0x9E3779B97F4A7C15ULL + 12345; for (int i = 0; i < 10; i++) rnd();
    int seq[26] = {0}; int cnt[10][2] = {{0}};
    for (int i = 0; i < 25; i++) { int k = rnd() % NSV; seq[i] = SV[k]; cnt[abs(seq[i])][seq[i] < 0]++; }
    int bound = 0; for (int d = 1; d <= 9; d++) for (int s = 0; s < 2; s++) bound += d * MPAIRS[cnt[d][s]];
    int8_t b[25] = {0}; int score = 0;
    uint64_t save = rs;
    for (int t = 0; t < 25; t++) {
      int cur = seq[t], nxt = t < 24 ? seq[t + 1] : 0, c;
      if (pol == "random") { int k = rnd() % (25 - t), j = 0; for (c = 0; c < NC; c++) if (!b[c] && j++ == k) break; }
      else if (pol == "greedy") c = greedyChoice(b, cur);
      else c = deepChoice(b, cur, nxt, depth, exactE);
      score += gainAt(b, c, cur); b[c] = cur;
    }
    (void)save;
    ts += score; tb += bound; tr += bound > 0 ? (double)score / bound : 0; tss += (double)score * score;
    printf("%d %d %d\n", g, score, bound);
  }
  double m = ts / N, sd = sqrt(max(0.0, tss / N - m * m));
  fprintf(stderr, "%s depth %d: mean %.3f (sd %.1f)  bound %.3f  mean-of-ratios %.4f\n", pol.c_str(), depth, m, sd, tb / N, tr / N);
  return 0;
}
