// Difference Digit Party: engine and exact solver (header; dg.cpp is the command-line tool).
//
// Rules. R x C board (default 5x5), digits 1..D (default 9) arrive i.i.d. uniform, the player sees the current and the next
// digit. Placing d on an empty cell scores sum over filled 8-neighbours w of PS[d][w]; for this game PS[a][b] = |a-b|.
// The engine only uses the matrix PS, so other pair-score rules can be tried by changing setScore().
//
// Symmetries used by the exact solver: the 8 symmetries of the square board and, when PS[a][b] == PS[D+1-a][D+1-b]
// (true for |a-b|), the complement map d -> D+1-d applied to every digit (board, current, next). Group size 16.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>
#include <string>
#include <chrono>
using namespace std;

namespace dg {

static int R = 5, C = 5, NC = 25, D = 9;
static bool COMP = true;                 // complement symmetry available
static int NBR[25][8], NNB[25];
static int PS[12][12];
static const int8_t DEAD = 100;          // a filled cell with no empty neighbour can never matter again
static vector<array<int8_t, 25>> TRN;    // geometric symmetries: TRN[t][k] = source cell for position k
static inline int defaultD() { const char* s = getenv("DG_D"); return s ? atoi(s) : 9; }

static void setDifference() { for (int a = 1; a <= D; a++) for (int b = 1; b <= D; b++) PS[a][b] = abs(a - b); }
static void init(int r, int c, int d) {
  R = r; C = c; NC = r * c; D = d;
  for (int i = 0; i < R; i++) for (int j = 0; j < C; j++) {
    int a = i * C + j; NNB[a] = 0;
    for (int di = -1; di <= 1; di++) for (int dj = -1; dj <= 1; dj++) {
      if (!di && !dj) continue; int ii = i + di, jj = j + dj;
      if (ii < 0 || ii >= R || jj < 0 || jj >= C) continue;
      NBR[a][NNB[a]++] = ii * C + jj;
    }
  }
  setDifference();
  COMP = true; for (int a = 1; a <= D; a++) for (int b = 1; b <= D; b++) if (PS[a][b] != PS[D + 1 - a][D + 1 - b]) COMP = false;
  TRN.clear();
  for (int tp = 0; tp < (R == C ? 2 : 1); tp++) for (int fr = 0; fr < 2; fr++) for (int fc = 0; fc < 2; fc++) {
    array<int8_t, 25> t; t.fill(0);
    for (int i = 0; i < R; i++) for (int j = 0; j < C; j++) {
      int si = i, sj = j;
      if (fr) si = R - 1 - si;
      if (fc) sj = C - 1 - sj;
      if (tp) swap(si, sj);
      t[i * C + j] = (int8_t)(si * C + sj);
    }
    TRN.push_back(t);
  }
}
static inline int gainAt(const int8_t* b, int cell, int v) {
  int s = 0; const int* n = NBR[cell];
  for (int k = 0; k < NNB[cell]; k++) { int w = b[n[k]]; if (w && w != DEAD) s += PS[v][w]; }
  return s;
}
static inline int emptyCount(const int8_t* b) { int e = 0; for (int c = 0; c < NC; c++) e += !b[c]; return e; }
static void markDead(int8_t* b) {
  bool adj[25] = {0};
  for (int c = 0; c < NC; c++) if (!b[c]) for (int k = 0; k < NNB[c]; k++) adj[NBR[c][k]] = true;
  for (int c = 0; c < NC; c++) if (b[c] && !adj[c]) b[c] = DEAD;
}

struct Key { uint64_t a, b; };
// canonical key of (board, y): minimum over the symmetries of the code sequence (cells, then the current digit y)
static Key canonKey(const int8_t* b, int y) {
  uint8_t best[26], cur[26]; bool have = false;
  int nflip = COMP ? 2 : 1;
  for (size_t t = 0; t < TRN.size(); t++) for (int f = 0; f < nflip; f++) {
    auto code = [&](int v) -> uint8_t { if (v == 0) return 0; if (v == DEAD) return 1; return (uint8_t)(1 + (f ? D + 1 - v : v)); };
    for (int k = 0; k < NC; k++) cur[k] = code(b[TRN[t][k]]);
    cur[NC] = y ? code(y) : 0;
    if (!have || memcmp(cur, best, NC + 1) < 0) { memcpy(best, cur, NC + 1); have = true; }
  }
  uint64_t h1 = 1469598103934665603ULL, h2 = 0x9E3779B97F4A7C15ULL;
  for (int k = 0; k <= NC; k++) { h1 = (h1 ^ best[k]) * 1099511628211ULL; h2 = (h2 + best[k] + 1) * 0xBF58476D1CE4E5B9ULL; h2 ^= h2 >> 31; }
  return Key{h1 ? h1 : 1, h2};
}
struct Memo {
  struct E { uint64_t a, b; double v; };
  vector<E> t; size_t mask = 0, cnt = 0, cap = 0;
  void init(int lg) { t.assign((size_t)1 << lg, E{0, 0, 0}); mask = ((size_t)1 << lg) - 1; cnt = 0; cap = ((size_t)1 << lg) / 4 * 3; }
  void clear() { fill(t.begin(), t.end(), E{0, 0, 0}); cnt = 0; }
  bool get(const Key& k, double& v) const {
    size_t i = (size_t)(k.a ^ (k.b >> 7)) & mask;
    while (t[i].a) { if (t[i].a == k.a && t[i].b == k.b) { v = t[i].v; return true; } i = (i + 1) & mask; }
    return false;
  }
  void put(const Key& k, double v) {
    if (cnt >= cap) return;
    size_t i = (size_t)(k.a ^ (k.b >> 7)) & mask;
    while (t[i].a) i = (i + 1) & mask;
    t[i] = E{k.a, k.b, v}; cnt++;
  }
};
static Memo memo;

static double V(int8_t* b, int cur, int nxt, double* Q);
// expected remaining total holding y with the digit after it unknown (0 if the board is full)
static double U(int8_t* b, int y) {
  int e = emptyCount(b);
  if (e == 0) return 0;
  Key k = canonKey(b, y); double v;
  if (memo.get(k, v)) return v;
  if (e == 1) v = V(b, y, 0, nullptr);
  else { v = 0; for (int x = 1; x <= D; x++) v += V(b, y, x, nullptr); v /= D; }
  memo.put(k, v);
  return v;
}
// best expected remaining total for the player to move; Q (optional) gets the value of every empty cell (-1e9 if filled)
static double V(int8_t* b, int cur, int nxt, double* Q) {
  int e = emptyCount(b); double best = -1e18;
  if (Q) for (int c = 0; c < NC; c++) Q[c] = -1e9;
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double v = gainAt(b, c, cur);
    if (e > 1) { int8_t b2[25]; memcpy(b2, b, NC); b2[c] = cur; markDead(b2); v += U(b2, nxt); }
    if (Q) Q[c] = v;
    if (v > best) best = v;
  }
  return best;
}
}  // namespace dg
