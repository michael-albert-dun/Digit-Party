// Arena for the two-player game on the real 5x5 board with digits 1..9.
// Usage: arena A B NGAMES BLOCK OUTDIR [EXACT_E=7]
//   A, B in {random, greedy, solo, paranoid, exact, rollout}.
//   deep: depth-limited expectimax of DEEP_D plies (env, default 3: my move, their reply with their known digit, my
//   own next digit averaged over 1..9), exact once <= DEEP_E (env, default 6) cells are empty. Depth 2 is paranoid.
//   rollout: scores each cell by ROLLOUT_N (env, default 100) random continuations played by paranoid on both sides
//   (the same continuations for every cell), and plays exactly once <= ROLLOUT_E (env, default 6) cells are empty.
// Every digit sequence (game id g) is played twice, once with A moving first and once with B moving first, so that
// seat effects cancel. Work is split into blocks of BLOCK game ids; a block is claimed with mkdir OUTDIR/claim_<b>
// and its results written to OUTDIR/<b>.txt, so any number of copies can run at once and a stopped run can resume.
// Each result line:  g  scoreA scoreB (A first)  scoreA scoreB (A second)
// Self-play (A == B) plays each sequence once and adds two columns, the first two digits (see firstmover.py).
#define main vs_main
#include "vs.cpp"
#undef main
#include "solo_policy.h"
#include <sys/stat.h>
#include <cstdio>
#include <string>

static uint64_t prs = 1;
static inline uint64_t prnd() { prs ^= prs << 13; prs ^= prs >> 7; prs ^= prs << 17; return prs; }
static solo::Params PH;
static int EXACT_E = 7;
static int ROLLOUT_N = 100, ROLLOUT_E = 6;
static int DEEP_D = 3, DEEP_E = 6;
static uint64_t rrs = 1;  // the rollouts' own random stream
static inline uint64_t rrnd() { rrs ^= rrs << 13; rrs ^= rrs >> 7; rrs ^= rrs << 17; return rrs; }

enum { RANDOM, GREEDY, SOLO, PARANOID, EXACT, ROLLOUT, DEEP };
static int kindOf(const string& s) {
  if (s == "random") return RANDOM; if (s == "greedy") return GREEDY; if (s == "solo") return SOLO;
  if (s == "paranoid") return PARANOID; if (s == "exact") return EXACT; if (s == "rollout") return ROLLOUT; if (s == "deep") return DEEP;
  fprintf(stderr, "unknown policy %s\n", s.c_str()); exit(1);
}

// Greedy or paranoid: the best cell by a (primary, secondary) pair; the secondary key is the tuned solo heuristic's
// cell score, computed only among cells tied on the primary key (the primary values are integers, so ties are exact).
static int greedyOrParanoid(bool paranoid, const int8_t* b, int cur, int nxt) {
  int e = emptyCount(b);
  int cells[25], n = 0; double val[25]; double top = -1e18;
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double a = gainAt(b, c, cur);
    if (paranoid && e > 1) {  // subtract the opponent's best immediate gain (their digit is known)
      int8_t b2[25]; memcpy(b2, b, NC); b2[c] = cur;
      int ob = 0; for (int c2 = 0; c2 < NC; c2++) if (!b2[c2]) ob = max(ob, gainAt(b2, c2, nxt));
      a -= ob;
    }
    cells[n] = c; val[n] = a; n++; if (a > top) top = a;
  }
  int best = -1; double p2 = -1e18;
  for (int i = 0; i < n; i++) if (val[i] > top - 1e-9) {
    double sc = solo::hscore(PH, b, cells[i], cur, nxt);
    if (sc > p2 + 1e-9) { p2 = sc; best = cells[i]; }
  }
  return best;
}

// Rollout: for each empty cell, my gain there plus the average (me - opponent) margin over ROLLOUT_N random
// continuations in which both sides play paranoid. The continuations (digits after the known two) are shared by all
// cells, so the comparison between cells is paired.
static int rolloutChoose(const int8_t* b, int cur, int nxt) {
  int e = emptyCount(b);
  int f[26];
  double tot[25]; int cells[25], n = 0;
  for (int c = 0; c < NC; c++) if (!b[c]) { cells[n] = c; tot[n] = 0; n++; }
  rrs = prnd() * 0x9E3779B97F4A7C15ULL + 99; if (!rrs) rrs = 1;
  for (int s = 0; s < ROLLOUT_N; s++) {
    f[0] = cur; f[1] = e > 1 ? nxt : 0;
    for (int k = 2; k < e; k++) f[k] = 1 + (int)(rrnd() % 9);
    for (int i = 0; i < n; i++) {
      int8_t bb[25]; memcpy(bb, b, NC);
      int diff = gainAt(bb, cells[i], cur); bb[cells[i]] = cur;
      for (int k = 1; k < e; k++) {
        int c = greedyOrParanoid(true, bb, f[k], k + 1 < e ? f[k + 1] : 0);
        int g = gainAt(bb, c, f[k]); bb[c] = f[k];
        diff += (k & 1) ? -g : g;
      }
      tot[i] += diff;
    }
  }
  int best = cells[0]; double bt = tot[0];
  for (int i = 1; i < n; i++) if (tot[i] > bt + 1e-9) { bt = tot[i]; best = cells[i]; }
  return best;
}

// Depth-limited version of the exact recursion V(b,cur,nxt) = max_c [gain(c,cur) - U(b',nxt)], U(b,y) = mean_x V(b,y,x),
// with value 0 beyond d plies. Depth 1 is greedy, depth 2 is the paranoid rule (without its tie-break).
static double deepU(int8_t* b, int y, int d);
static double deepV(int8_t* b, int cur, int nxt, int d, double* Q) {
  double best = -1e18;
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double v = gainAt(b, c, cur);
    if (d > 1) { b[c] = cur; v -= deepU(b, nxt, d - 1); b[c] = 0; }
    if (Q) Q[c] = v;
    if (v > best) best = v;
  }
  return best;
}
static double deepU(int8_t* b, int y, int d) {
  int e = emptyCount(b);
  if (e == 0 || d <= 0) return 0;
  if (e == 1) return deepV(b, y, 0, d, nullptr);
  double t = 0; for (int x = 1; x <= 9; x++) t += deepV(b, y, x, d, nullptr);
  return t / 9;
}
static int deepChoose(const int8_t* b0, int cur, int nxt) {
  int8_t b[25]; memcpy(b, b0, NC);
  double Q[25]; deepV(b, cur, emptyCount(b) > 1 ? nxt : 0, DEEP_D, Q);
  double top = -1e18; for (int c = 0; c < NC; c++) if (!b[c] && Q[c] > top) top = Q[c];
  int best = -1; double p2 = -1e18;
  for (int c = 0; c < NC; c++) if (!b[c] && Q[c] > top - 1e-9) {
    double sc = solo::hscore(PH, b, c, cur, nxt);
    if (sc > p2 + 1e-9) { p2 = sc; best = c; }
  }
  return best;
}

static int choose(int kind, const int8_t* b, int cur, int nxt) {
  int e = emptyCount(b);
  if (kind == RANDOM) { int k = prnd() % e; for (int c = 0; c < NC; c++) if (!b[c] && k-- == 0) return c; }
  if (kind == SOLO) return solo::hpolicy(PH, b, cur, nxt);
  if ((kind == EXACT && e <= EXACT_E) || (kind == ROLLOUT && e <= ROLLOUT_E) || (kind == DEEP && e <= DEEP_E)) {
    int8_t bc[25]; memcpy(bc, b, NC); canon(bc);
    double Q[25]; V(bc, cur, e > 1 ? nxt : 0, Q);
    int best = -1; double bq = -1e18;
    for (int c = 0; c < NC; c++) if (!b[c] && Q[c] > bq + 1e-9) { bq = Q[c]; best = c; }
    return best;
  }
  if (kind == ROLLOUT) return rolloutChoose(b, cur, nxt);
  if (kind == DEEP) return deepChoose(b, cur, nxt);
  return greedyOrParanoid(kind != GREEDY, b, cur, nxt);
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
  if (getenv("ROLLOUT_N")) ROLLOUT_N = atoi(getenv("ROLLOUT_N"));
  if (getenv("ROLLOUT_E")) ROLLOUT_E = atoi(getenv("ROLLOUT_E"));
  if (getenv("DEEP_D")) DEEP_D = atoi(getenv("DEEP_D"));
  if (getenv("DEEP_E")) DEEP_E = atoi(getenv("DEEP_E"));
  init(5, 5, 9); memo.init(getenv("VS_LOG2") ? atoi(getenv("VS_LOG2")) : 25); solo::init();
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
      if (ka == kb) {
        // self-play: both seats run the same deterministic policy, so the swapped game would repeat this one. Write the
        // same five columns (the swapped game as its mirror image) plus the first two digits, for firstmover.py.
        fprintf(f, "%d %d %d %d %d %d %d\n", g, a1, b1, b1, a1, seq[0], seq[1]); fflush(f);
        continue;
      }
      prs = s0 * 2654435761ULL + 17; play(kb, ka, seq, &b2, &a2);
      fprintf(f, "%d %d %d %d %d\n", g, a1, b1, a2, b2); fflush(f);  // so progress shows in the .tmp file
    }
    fclose(f); rename(tmp.c_str(), res.c_str());
  }
  return 0;
}
