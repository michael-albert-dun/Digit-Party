// Signed Digit Party command-line tool.  g++ -O3 -std=c++17 -o sg sg.cpp
//   sg root R C D P         exact expected score of an empty R x C board, magnitudes 1..D, pair score d^P (small boards)
//   sg endgame E N SEED [P] exact solves of N positions with E empty cells (reached by greedy play), with timings
#include "sg.h"
using namespace sg;

int main(int argc, char** argv) {
  string mode = argc > 1 ? argv[1] : "";
  int lg = getenv("SG_LOG2") ? atoi(getenv("SG_LOG2")) : 22;
  if (mode == "root" && argc >= 6) {
    init(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5])); memo.init(lg);
    int8_t b[25] = {0}; double tot = 0;
    for (int i = 0; i < NSV; i++) tot += PR[i] * U(b, SV[i]);
    printf("%.12f\n", tot); fprintf(stderr, "memo entries %zu\n", memo.cnt);
    return 0;
  }
  if (mode == "endgame" && argc >= 5) {
    int E = atoi(argv[2]), N = atoi(argv[3]); uint64_t seed = strtoull(argv[4], 0, 10);
    init(5, 5, defaultD(), argc > 5 ? atoi(argv[5]) : 1); memo.init(lg);
    uint64_t rs = seed * 0x9E3779B97F4A7C15ULL + 12345;
    auto rnd = [&]() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; };
    for (int it = 0; it < N; it++) {
      int8_t b[25] = {0}; int seq[27];
      for (int i = 0; i < 27; i++) seq[i] = SV[rnd() % NSV];
      for (int t = 0; t < NC - E; t++) {  // greedy play to reach E empties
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
  fprintf(stderr, "usage: sg root R C D P | sg endgame E N SEED [P]\n");
  return 1;
}
