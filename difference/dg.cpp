// Difference Digit Party command-line tool.   g++ -O3 -std=c++17 -o dg dg.cpp
//   dg root R C D          exact expected score of an empty R x C board with digits 1..D (small boards, for the brute-force check)
//   dg endgame E N SEED    exact solves of N positions with E empty cells (reached by greedy play on random digits), with timings
//   dg mc                  table MC(s) = most adjacent pairs of the 5x5 king graph cut by a set of s cells (row DP, then brute force 2^25)
#include "dg.h"
using namespace dg;

int main(int argc, char** argv) {
  string mode = argc > 1 ? argv[1] : "";
  int lg = getenv("DG_LOG2") ? atoi(getenv("DG_LOG2")) : 22;
  if (mode == "root" && argc >= 5) {
    init(atoi(argv[2]), atoi(argv[3]), atoi(argv[4])); memo.init(lg);
    int8_t b[25] = {0}; double tot = 0;
    for (int y = 1; y <= D; y++) tot += U(b, y) / D;
    printf("%.12f\n", tot); fprintf(stderr, "memo entries %zu\n", memo.cnt);
    return 0;
  }
  if (mode == "endgame" && argc >= 5) {
    int E = atoi(argv[2]), N = atoi(argv[3]); uint64_t seed = strtoull(argv[4], 0, 10);
    init(5, 5, defaultD()); memo.init(lg);
    uint64_t rs = seed * 0x9E3779B97F4A7C15ULL + 12345;
    auto rnd = [&]() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; };
    for (int it = 0; it < N; it++) {
      int8_t b[25] = {0}; int seq[27];
      for (int i = 0; i < 27; i++) seq[i] = 1 + rnd() % D;
      for (int t = 0; t < NC - E; t++) {
        int best = -1, bg = -1000000;
        for (int c = 0; c < NC; c++) if (!b[c]) { int g = gainAt(b, c, seq[t]); if (g > bg) { bg = g; best = c; } }
        b[best] = seq[t];
      }
      int cur = seq[NC - E], nxt = E > 1 ? seq[NC - E + 1] : 0;
      memo.clear(); auto t0 = chrono::steady_clock::now();
      int8_t bb[25]; memcpy(bb, b, NC); markDead(bb);
      double v = V(bb, cur, nxt, nullptr);
      double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
      printf("E=%d value %.4f  %.3fs  states %zu\n", E, v, sec, memo.cnt);
    }
    return 0;
  }
  if (mode == "mc") {
    // king graph on 5x5 as bit masks over cells r*5+c
    const uint32_t ALL = (1u << 25) - 1;
    uint32_t colLE3 = 0, colGE1 = 0, rowsLT4 = 0;
    for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++) { if (c <= 3) colLE3 |= 1u << (r * 5 + c); if (c >= 1) colGE1 |= 1u << (r * 5 + c); if (r <= 3) rowsLT4 |= 1u << (r * 5 + c); }
    vector<int> bf(26, 0);
    for (uint32_t m = 0; m <= ALL; m++) {
      int cut = __builtin_popcount((m ^ (m >> 1)) & colLE3) + __builtin_popcount((m ^ (m >> 5)) & rowsLT4)
              + __builtin_popcount((m ^ (m >> 6)) & rowsLT4 & colLE3) + __builtin_popcount((m ^ (m >> 4)) & rowsLT4 & colGE1);
      int s = __builtin_popcount(m); if (cut > bf[s]) bf[s] = cut;
    }
    printf("brute force 2^25:"); for (int s = 0; s <= 25; s++) printf(" %d", bf[s]); printf("\n");
    return 0;
  }
  fprintf(stderr, "usage: dg root R C D | dg endgame E N SEED | dg mc\n");
  return 1;
}
