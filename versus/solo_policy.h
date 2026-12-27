// The tuned solo heuristic (params/p1.txt), copied from src/sim.cpp so that arena.cpp does not need to include
// sim.cpp (which defines clashing globals). Keep in step with hscore/hpolicy/loadP there. 5x5 board, digits 1..9.
#pragma once
#include <cstdio>
#include <cstdint>
namespace solo {
static int NB[25][8], NN[25], CLS[25];  // CLS: 0 corner, 1 edge, 2 inner
inline void init() {
  for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++) {
    int i = r * 5 + c; NN[i] = 0;
    for (int dr = -1; dr <= 1; dr++) for (int dc = -1; dc <= 1; dc++) {
      if (!dr && !dc) continue; int rr = r + dr, cc = c + dc;
      if (rr < 0 || rr > 4 || cc < 0 || cc > 4) continue;
      NB[i][NN[i]++] = rr * 5 + cc;
    }
    int er = (r == 0 || r == 4), ec = (c == 0 || c == 4);
    CLS[i] = (er && ec) ? 0 : (er || ec) ? 1 : 2;
  }
}
static inline int gainAt(const int8_t* b, int c, int d) {
  int n = 0; for (int k = 0; k < NN[c]; k++) n += (b[NB[c][k]] == d); return n * d;
}
const int NP = 46;
struct Params { double p[NP]; };
inline bool loadP(Params& P, const char* f) {
  FILE* o = fopen(f, "r"); if (!o) return false;
  for (int i = 0; i < NP; i++) if (fscanf(o, "%lf", &P.p[i]) != 1) { fclose(o); return false; }
  fclose(o); return true;
}
static inline double hscore(const Params& P, const int8_t* b, int c, int d, int nxt) {
  int emp = 0, diff = 0;
  for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (!v) emp++; else if (v != d) diff++; }
  double s = gainAt(b, c, d);
  s += P.p[(d - 1) * 3 + CLS[c]] + P.p[27 + d - 1] * emp + P.p[36 + d - 1] * diff;
  if (nxt == d && emp > 0) s += P.p[45] * d;
  return s;
}
static inline int hpolicy(const Params& P, const int8_t* b, int d, int nxt) {
  int best = -1; double bs = -1e18;
  for (int c = 0; c < 25; c++) if (!b[c]) { double s = hscore(P, b, c, d, nxt); if (s > bs) { bs = s; best = c; } }
  return best;
}
}  // namespace solo
