// Label positions with the advisor's cell values, for refitting the rule.
//   labels PARAMS GAMEID ROLLOUTS EXACT_E [FOLLOW=rule|advisor|mix]
// Plays one game (sequence from GAMEID) and prints, for every move with >=2 empties, a line:
//   empties cur nxt board[25] Q[25]      (Q = advisor's expected points still to come for each empty cell, -999 if filled)
// FOLLOW: which policy chooses the move actually played (rule = states the rule visits; advisor; mix = coin flip per move).
#include "heur.h"
using namespace dg;
static uint64_t rs;
static inline uint64_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static void values(const Par& P, const int8_t* b, int cur, int nxt, int R, int exactE, double* Qv) {
  int e = emptyCount(b); for (int c = 0; c < NC; c++) Qv[c] = -999;
  if (e <= exactE + 1) { int8_t bb[25]; memcpy(bb, b, NC); markDead(bb); V(bb, cur, nxt, Qv); for (int c = 0; c < NC; c++) if (b[c]) Qv[c] = -999; return; }
  int L = e - 2; vector<int8_t> fut((size_t)R * L);
  for (size_t i = 0; i < fut.size(); i++) fut[i] = (1 + rnd() % D);
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double sum = 0;
    for (int r = 0; r < R; r++) {
      int8_t b2[25]; memcpy(b2, b, NC); int tot = gainAt(b2, c, cur); b2[c] = cur; int left = e - 1, v = nxt, fi = r * L;
      while (left > 0) { int nx = left > 1 ? fut[fi] : 0; int cc = hchoose(P, b2, v, nx); tot += gainAt(b2, cc, v); b2[cc] = v; v = nx; fi++; left--; }
      sum += tot;
    }
    Qv[c] = sum / R;
  }
}
int main(int argc, char** argv) {
  if (argc < 5) { fprintf(stderr, "usage: labels PARAMS GAMEID ROLLOUTS EXACT_E [rule|advisor|mix]\n"); return 1; }
  Par P; init(5, 5, defaultD()); heurInit(); memo.init(22); if (!loadP(P, argv[1])) return 1;
  uint64_t id = strtoull(argv[2], 0, 10); int R = atoi(argv[3]), E = atoi(argv[4]); string fol = argc > 5 ? argv[5] : "rule";
  rs = id * 0x9E3779B97F4A7C15ULL + 12345; for (int i = 0; i < 10; i++) rnd();
  int8_t seq[25]; for (int i = 0; i < 25; i++) seq[i] = (1 + rnd() % D);
  rs = id * 0xD1B54A32D192ED03ULL + 4242; for (int i = 0; i < 5; i++) rnd();
  int8_t b[25] = {0};
  for (int t = 0; t < NC; t++) {
    int cur = seq[t], nxt = t + 1 < NC ? seq[t + 1] : 0, e = NC - t, c;
    int rc = hchoose(P, b, cur, nxt);
    if (e >= 2) {
      double Qv[25]; values(P, b, cur, nxt, R, E, Qv);
      int ac = -1; for (int k = 0; k < NC; k++) if (!b[k] && (ac < 0 || Qv[k] > Qv[ac] + 1e-9)) ac = k;
      printf("%d %d %d", e, cur, nxt); for (int k = 0; k < NC; k++) printf(" %d", b[k]); for (int k = 0; k < NC; k++) printf(" %.3f", Qv[k]); printf("\n");
      c = fol == "advisor" ? ac : fol == "mix" ? ((rnd() & 1) ? ac : rc) : rc;
    } else c = rc;
    b[c] = cur;
  }
  return 0;
}
