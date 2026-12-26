// Two-player Digit Party ("versus"): one shared board, players alternate placing digits.
// A placement scores digit * (number of equal 8-neighbours already placed), for the player who places it.
// Digits are i.i.d. uniform on 1..D. The mover sees their own digit and the opponent's digit (the "next" digit).
// Objective: margin (mover's future score minus the opponent's). Because margin is zero-sum, the value for the
// mover is a negamax:  V(b,cur,nxt) = max_c [ gain(c,cur) - U(b+cur@c, nxt) ],  U(b,y) = mean_x V(b,y,x).
// Usage:  vs root R C D            exact first-mover margin on an empty R x C board with digits 1..D
//         vs brutecheck R C D      dump root value without canonicalisation or symmetry (for tests)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <chrono>
#include <string>
using namespace std;

static int R = 5, C = 5, NC = 25, D = 9, NSYM = 8;
static int NB[25][8], NN[25], SYM[8][25];
static bool USE_SYM = true, USE_CANON = true;

static void init(int r, int c, int d) {
  R = r; C = c; D = d; NC = r * c;
  for (int i = 0; i < r; i++) for (int j = 0; j < c; j++) {
    int k = i * c + j; NN[k] = 0;
    for (int di = -1; di <= 1; di++) for (int dj = -1; dj <= 1; dj++) {
      if (!di && !dj) continue; int ii = i + di, jj = j + dj;
      if (ii < 0 || ii >= r || jj < 0 || jj >= c) continue;
      NB[k][NN[k]++] = ii * c + jj;
    }
  }
  // symmetries of the rectangle (4) or square (8): SYM[s][cell] = image of cell
  NSYM = 0;
  for (int s = 0; s < 8; s++) {
    if (r != c && s >= 4) break;
    for (int i = 0; i < r; i++) for (int j = 0; j < c; j++) {
      int a = i, b = j, n = (s & 4) ? c : r, m = (s & 4) ? r : c;
      (void)n; (void)m;
      int ii, jj;
      // s bit0: flip rows, bit1: flip columns, bit2: transpose (square only)
      ii = (s & 4) ? j : i; jj = (s & 4) ? i : j;
      if (s & 1) ii = (r - 1) - ii;
      if (s & 2) jj = (c - 1) - jj;
      SYM[s][i * c + j] = ii * c + jj; (void)a; (void)b;
    }
    NSYM++;
  }
}

static inline int gainAt(const int8_t* b, int c, int d) {
  int n = 0; for (int k = 0; k < NN[c]; k++) n += (b[NB[c][k]] == d); return n * d;
}
static int emptyCount(const int8_t* b) { int e = 0; for (int c = 0; c < NC; c++) e += !b[c]; return e; }

// filled cells with no empty neighbour can never matter again: relabel them 10 (dead)
static void canon(int8_t* b) {
  bool adj[25] = {0};
  for (int c = 0; c < NC; c++) if (!b[c]) for (int k = 0; k < NN[c]; k++) adj[NB[c][k]] = true;
  for (int c = 0; c < NC; c++) if (b[c] && !adj[c]) b[c] = 10;
}

static uint64_t mix(uint64_t h) { h ^= h >> 33; h *= 0xff51afd7ed558ccdULL; h ^= h >> 33; h *= 0xc4ceb9fe1a85ec53ULL; h ^= h >> 33; return h; }
static uint64_t hashBoard(const int8_t* b, int y, int s) {
  uint64_t h = 1469598103934665603ULL;
  for (int c = 0; c < NC; c++) { h ^= (uint64_t)(b[SYM[s][c]] + 1); h *= 1099511628211ULL; }
  return mix(h ^ (uint64_t)(y * 0x9E3779B97F4A7C15ULL));
}
static uint64_t keyOf(const int8_t* b, int y) {
  if (!USE_SYM) return hashBoard(b, y, 0);
  uint64_t best = ~0ULL; for (int s = 0; s < NSYM; s++) best = min(best, hashBoard(b, y, s)); return best;
}

static unordered_map<uint64_t, double> memo;
static uint64_t nodes = 0;
double V(const int8_t* b, int cur, int nxt, double* Q = nullptr);

// U(b,y): value to the player about to move with digit y, averaged over the digit x that they will not yet see.
double U(const int8_t* b, int y) {
  int e = emptyCount(b);
  if (e == 0) return 0;
  uint64_t key = 0;
  if (USE_CANON) { key = keyOf(b, y); auto it = memo.find(key); if (it != memo.end()) return it->second; }
  double v;
  if (e == 1) v = V(b, y, 0);
  else { double s = 0; for (int x = 1; x <= D; x++) s += V(b, y, x); v = s / D; }
  if (USE_CANON) memo[key] = v;
  return v;
}

double V(const int8_t* b, int cur, int nxt, double* Q) {
  nodes++;
  int e = emptyCount(b);
  double best = -1e18;
  if (Q) for (int c = 0; c < NC; c++) Q[c] = -1e9;
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double v = gainAt(b, c, cur);
    if (e > 1) {
      int8_t b2[25]; memcpy(b2, b, NC); b2[c] = cur; if (USE_CANON) canon(b2);
      v -= U(b2, nxt);
    }
    if (Q) Q[c] = v;
    best = max(best, v);
  }
  return best;
}

static uint64_t rs;
static inline uint64_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static inline int rdig() { return (int)(rnd() % D) + 1; }

// endgame E N: N positions reached by both seats playing "greedy" (max immediate gain, random ties) until E cells
// remain; report the exact margin V*, the time, and the table size.
static int endgameMode(int e, int npos) {
  double sumV = 0, sumT = 0, maxT = 0; size_t maxStates = 0;
  for (int g = 0; g < npos; g++) {
    rs = (uint64_t)(g + 1) * 0x9E3779B97F4A7C15ULL + 99; for (int i = 0; i < 10; i++) rnd();
    int8_t b[25] = {0}; int seq[26];
    for (int i = 0; i < NC + 1; i++) seq[i] = rdig();
    int t = 0;
    for (; t < NC - e; t++) {
      int bestc = -1, bg = -1, ties = 0;
      for (int c = 0; c < NC; c++) if (!b[c]) { int gn = gainAt(b, c, seq[t]);
        if (gn > bg) { bg = gn; bestc = c; ties = 1; } else if (gn == bg && rnd() % (++ties) == 0) bestc = c; }
      b[bestc] = seq[t];
    }
    canon(b); memo.clear();
    auto t0 = chrono::steady_clock::now();
    double v = V(b, seq[t], e > 1 ? seq[t + 1] : 0);
    double secs = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    sumV += v; sumT += secs; maxT = max(maxT, secs); maxStates = max(maxStates, memo.size());
  }
  printf("%dx%d D=%d  %d empties: mean V* %.3f   mean %.2fs  max %.2fs   max states %zu\n", R, C, D, e, sumV / npos, sumT / npos, maxT, maxStates);
  return 0;
}

int main(int argc, char** argv) {
  if (argc >= 6 && string(argv[1]) == "endgame") { init(atoi(argv[2]), atoi(argv[3]), atoi(argv[4])); return endgameMode(atoi(argv[5]), argc > 6 ? atoi(argv[6]) : 5); }
  if (argc < 5) { fprintf(stderr, "usage: vs root|brutecheck R C D\n"); return 1; }
  string mode = argv[1];
  init(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]));
  if (mode == "brutecheck") { USE_SYM = false; USE_CANON = false; }
  int8_t b[25] = {0};
  auto t0 = chrono::steady_clock::now();
  double s = 0; for (int y = 1; y <= D; y++) s += U(b, y); s /= D;
  double secs = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
  printf("%dx%d digits 1..%d  first-mover expected margin %.12f   states %zu  nodes %llu  %.2fs\n", R, C, D, s, memo.size(), (unsigned long long)nodes, secs);
  return 0;
}
