// Baseline policies for Difference Digit Party, paired on fixed sequences.
//   play POLICY NGAMES SEED0 [PARAMS_FILE|-] [DEPTH=2] [EXACT_E=5] [TB=0]
// POLICY: random | greedy | rule | deep.  Prints "id score bound" per game on stdout; summary on stderr.
// greedy: best immediate gain, ties by TB (0 first cell, 1 fewest empty neighbours, 2 most empty neighbours).
// rule: the 55-number rule in PARAMS_FILE (default parameters if "-").   deep: depth-limited expectimax with the known next digit
// (leaves scored by the rule), exact solve below EXACT_E+1 empties.
#include "heur.h"
#include "bound.h"
using namespace dg;
static uint64_t rs;
static inline uint64_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static int TB = 0;
static int greedyChoice(const int8_t* b, int cur) {
  int best = -1, bg = -1 << 30, bt = -1 << 30;
  for (int c = 0; c < NC; c++) if (!b[c]) {
    int g = gainAt(b, c, cur), e = 0; for (int k = 0; k < NNB[c]; k++) e += !b[NBR[c][k]];
    int t = TB == 1 ? -e : TB == 2 ? e : 0;
    if (g > bg || (g == bg && t > bt)) { bg = g; bt = t; best = c; }
  }
  return best;
}
static Par P;
static int DEPTH = 2, EXE = 5;
static double W(int8_t* b, int cur, int nxt, int depth) {   // value of holding cur (nxt visible), searching `depth` more plies
  int e = emptyCount(b);
  if (e <= EXE) { int8_t bb[25]; memcpy(bb, b, NC); markDead(bb); return V(bb, cur, nxt, nullptr); }
  if (depth <= 1) { double best = -1e18; for (int c = 0; c < NC; c++) if (!b[c]) best = max(best, (double)gainAt(b, c, cur)); return best; }
  double best = -1e18;
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double v = gainAt(b, c, cur);
    if (e > 1) { b[c] = cur; double s = 0; for (int x = 1; x <= D; x++) s += W(b, nxt, x, depth - 1); b[c] = 0; v += s / D; }
    best = max(best, v);
  }
  return best;
}
static int deepChoice(int8_t* b, int cur, int nxt) {
  int e = emptyCount(b), best = -1; double bv = -1e18; Ctx X; buildCtx(b, X);
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double v = gainAt(b, c, cur);
    if (e > 1) {
      b[c] = cur;
      if (e - 1 <= EXE) { int8_t bb[25]; memcpy(bb, b, NC); markDead(bb); v += U(bb, nxt); }
      else if (DEPTH > 1) { double s = 0; for (int x = 1; x <= D; x++) s += W(b, nxt, x, DEPTH - 1); v += s / D; }
      b[c] = 0;
    }
    v += 1e-6 * hscore(P, b, X, c, cur, nxt);   // tie-break by the rule
    if (v > bv) { bv = v; best = c; }
  }
  return best;
}
int main(int argc, char** argv) {
  if (argc < 4) { fprintf(stderr, "usage: play random|greedy|rule|deep NGAMES SEED0 [PARAMS|-] [DEPTH EXACT_E TB]\n"); return 1; }
  string pol = argv[1]; int N = atoi(argv[2]); uint64_t s0 = strtoull(argv[3], 0, 10);
  init(5, 5, defaultD()); heurInit(); memo.init(23);
  defaultP(P); if (argc > 4 && string(argv[4]) != "-") if (!loadP(P, argv[4])) { fprintf(stderr, "cannot read params\n"); return 1; }
  DEPTH = argc > 5 ? atoi(argv[5]) : 2; EXE = argc > 6 ? atoi(argv[6]) : 5; TB = argc > 7 ? atoi(argv[7]) : 0;
  double ts = 0, tb = 0, tss = 0;
  for (int g = 0; g < N; g++) {
    uint64_t id = s0 + g; rs = id * 0x9E3779B97F4A7C15ULL + 12345; for (int i = 0; i < 10; i++) rnd();
    int seq[26] = {0}; for (int i = 0; i < 25; i++) seq[i] = 1 + rnd() % D;
    int bound = boundOfSeq(seq);
    int8_t b[25] = {0}; int score = 0;
    rs = id * 0xD1B54A32D192ED03ULL + 99; for (int i = 0; i < 5; i++) rnd();
    for (int t = 0; t < 25; t++) {
      int cur = seq[t], nxt = t < 24 ? seq[t + 1] : 0, c;
      if (pol == "random") { int k = rnd() % (25 - t), j = 0; for (c = 0; c < NC; c++) if (!b[c] && j++ == k) break; }
      else if (pol == "greedy") c = greedyChoice(b, cur);
      else if (pol == "rule") c = hchoose(P, b, cur, nxt);
      else c = deepChoice(b, cur, nxt);
      score += gainAt(b, c, cur); b[c] = cur;
    }
    ts += score; tb += bound; tss += (double)score * score;
    printf("%d %d %d\n", (int)id, score, bound);
  }
  double m = ts / N, sd = sqrt(max(0.0, tss / N - m * m));
  fprintf(stderr, "%s: mean %.3f (sd %.1f)  +%.2f over random (%.1f)  bound %.2f  share of bound %.1f%%\n", pol.c_str(), m, sd, m - RANDOM_MEAN, RANDOM_MEAN, tb / N, 100 * ts / tb);
  return 0;
}
