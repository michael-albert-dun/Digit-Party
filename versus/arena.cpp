// Arena for the two-player game on the real 5x5 board with digits 1..9.
// Usage: arena A B NGAMES BLOCK OUTDIR [EXACT_E=7]
//   A, B in {random, greedy, solo, paranoid, exact}.
// Every digit sequence (game id g) is played twice, once with A moving first and once with B moving first, so that
// seat effects cancel. Work is split into blocks of BLOCK game ids; a block is claimed with mkdir OUTDIR/claim_<b>
// and its results written to OUTDIR/<b>.txt, so any number of copies can run at once and a stopped run can resume.
// Each result line:  g  scoreA scoreB (A first)  scoreA scoreB (A second)
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#define main vs_main
#include "vs.cpp"
#undef main
namespace solo {
#define NOMAIN
#include "../src/sim.cpp"
}
#include <sys/stat.h>
#include <cstdio>
#include <string>

static uint64_t prs = 1;
static inline uint64_t prnd() { prs ^= prs << 13; prs ^= prs >> 7; prs ^= prs << 17; return prs; }
static solo::Params PH;
static int EXACT_E = 7;

enum { RANDOM, GREEDY, SOLO, PARANOID, EXACT };
static int kindOf(const string& s) {
  if (s == "random") return RANDOM; if (s == "greedy") return GREEDY; if (s == "solo") return SOLO;
  if (s == "paranoid") return PARANOID; if (s == "exact") return EXACT;
  fprintf(stderr, "unknown policy %s\n", s.c_str()); exit(1);
}

// Pick the best cell by a (primary, secondary) pair; the secondary key is the tuned solo heuristic's cell score.
static int choose(int kind, const int8_t* b, int cur, int nxt) {
  int e = emptyCount(b);
  if (kind == RANDOM) { int k = prnd() % e; for (int c = 0; c < NC; c++) if (!b[c] && k-- == 0) return c; }
  if (kind == SOLO) return solo::hpolicy(PH, b, cur, nxt);
  if (kind == EXACT && e <= EXACT_E) {
    int8_t bc[25]; memcpy(bc, b, NC); canon(bc);
    double Q[25]; V(bc, cur, e > 1 ? nxt : 0, Q);
    int best = -1; double bq = -1e18;
    for (int c = 0; c < NC; c++) if (!b[c] && Q[c] > bq + 1e-9) { bq = Q[c]; best = c; }
    return best;
  }
  int best = -1; double p1 = -1e18, p2 = -1e18;
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double a = gainAt(b, c, cur);
    if (kind != GREEDY && e > 1) {  // paranoid: subtract the opponent's best immediate gain (their digit is known)
      int8_t b2[25]; memcpy(b2, b, NC); b2[c] = cur;
      int ob = 0; for (int c2 = 0; c2 < NC; c2++) if (!b2[c2]) ob = max(ob, gainAt(b2, c2, nxt));
      a -= ob;
    }
    double s = solo::hscore(PH, b, c, cur, nxt);
    if (a > p1 + 1e-9 || (a > p1 - 1e-9 && s > p2 + 1e-9)) { p1 = a; p2 = s; best = c; }
  }
  return best;
}

// returns scores of the first and second mover
static void play(int kf, int ks, const int* seq, int* sf, int* ss) {
  int8_t b[25] = {0}; int sc[2] = {0, 0}; memo.clear();
  for (int t = 0; t < NC; t++) {
    int who = t & 1, cur = seq[t], nxt = t + 1 < NC ? seq[t + 1] : 0;
    int c = choose(who ? ks : kf, b, cur, nxt);
    sc[who] += gainAt(b, c, cur); b[c] = cur;
  }
  *sf = sc[0]; *ss = sc[1];
}

int main(int argc, char** argv) {
  if (argc < 6) { fprintf(stderr, "usage: arena A B NGAMES BLOCK OUTDIR [EXACT_E]\n"); return 1; }
  int ka = kindOf(argv[1]), kb = kindOf(argv[2]); int ngames = atoi(argv[3]), block = atoi(argv[4]);
  string out = argv[5]; if (argc > 6) EXACT_E = atoi(argv[6]);
  init(5, 5, 9); solo::init(); solo::initE();
  if (!solo::loadP(PH, getenv("DP_PARAMS") ? getenv("DP_PARAMS") : "../params/p1.txt")) { fprintf(stderr, "cannot load params (set DP_PARAMS)\n"); return 1; }
  mkdir(out.c_str(), 0755);
  for (int blk = 0; blk * block < ngames; blk++) {
    string claim = out + "/claim_" + to_string(blk), res = out + "/" + to_string(blk) + ".txt";
    if (mkdir(claim.c_str(), 0755) != 0) continue;
    string tmp = res + ".tmp"; FILE* f = fopen(tmp.c_str(), "w");
    for (int g = blk * block; g < min(ngames, (blk + 1) * block); g++) {
      uint64_t s0 = 7000000ULL + g;
      rs = s0 * 0x9E3779B97F4A7C15ULL + 12345; for (int i = 0; i < 10; i++) rnd();
      int seq[26]; for (int i = 0; i < 26; i++) seq[i] = rdig();
      int a1, b1, a2, b2;
      prs = s0 * 2654435761ULL + 17; play(ka, kb, seq, &a1, &b1);
      prs = s0 * 2654435761ULL + 17; play(kb, ka, seq, &b2, &a2);
      fprintf(f, "%d %d %d %d %d\n", g, a1, b1, a2, b2);
    }
    fclose(f); rename(tmp.c_str(), res.c_str());
  }
  return 0;
}
