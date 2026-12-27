// Signed Digit Party: engine and exact solver (header; sg.cpp is the command-line tool).
//
// Rules. R x C board (default 5x5). 25 values arrive one at a time, each a magnitude 1..D (uniform) with an independent
// fair sign (the arrival law is the array PR below, so other laws can be tried). The player sees the current and the next
// value. Placing value v on an empty cell scores, for every filled 8-neighbour w with |w| = |v|:  +|v|^P if v and w have
// the same sign, -|v|^P if the signs differ (P = 1, the intended rule: +-d, as in the original game; P = 2 would be the product v*w, +-d^2;
// not used). Neighbours of a different magnitude never interact. Goal: expected total score.
//
// Symmetries used by the exact solver. Only equal magnitudes interact, so flipping the sign of EVERY digit of one
// magnitude (board, current and next together) changes no score, and the arrival law is symmetric, so such positions
// have equal value. Together with the 8 symmetries of the square this gives a group of size 8 * 2^D; positions are
// stored under a canonical form (see canonKey).
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <vector>
#include <algorithm>
#include <string>
#include <chrono>
using namespace std;

namespace sg {

static int R = 5, C = 5, NC = 25, D = 9, P = 1;
// Number of magnitudes used by the tools: environment variable SG_D, default 5 (digits +-1..+-5).
static inline int defaultD() { const char* s = getenv("SG_D"); return s ? atoi(s) : 5; }
static int NBR[25][8], NNB[25];
static const int8_t DEAD = 100;  // a filled cell with no empty neighbour can never matter again
static double PR[20];            // probability of the k-th signed value: SV[k]
static int SV[20], NSV = 18;
static vector<array<int8_t, 25>> TR;  // geometric symmetries: TR[t][k] = source cell for position k

static void init(int r, int c, int d, int p) {
  R = r; C = c; NC = r * c; D = d; P = p; NSV = 2 * d;
  for (int i = 0; i < R; i++) for (int j = 0; j < C; j++) {
    int a = i * C + j; NNB[a] = 0;
    for (int di = -1; di <= 1; di++) for (int dj = -1; dj <= 1; dj++) {
      if (!di && !dj) continue; int ii = i + di, jj = j + dj;
      if (ii < 0 || ii >= R || jj < 0 || jj >= C) continue;
      NBR[a][NNB[a]++] = ii * C + jj;
    }
  }
  for (int m = 1; m <= D; m++) { SV[2 * (m - 1)] = m; SV[2 * (m - 1) + 1] = -m; }
  for (int k = 0; k < NSV; k++) PR[k] = 1.0 / NSV;
  TR.clear();
  for (int tp = 0; tp < (R == C ? 2 : 1); tp++) for (int fr = 0; fr < 2; fr++) for (int fc = 0; fc < 2; fc++) {
    array<int8_t, 25> t; t.fill(0);
    int RR = tp ? C : R, CC = tp ? R : C;  // dimensions after transposing (equal when square)
    (void)RR; (void)CC;
    for (int i = 0; i < R; i++) for (int j = 0; j < C; j++) {
      int si = i, sj = j;
      if (fr) si = R - 1 - si;
      if (fc) sj = C - 1 - sj;
      if (tp) swap(si, sj);
      t[i * C + j] = (int8_t)(si * C + sj);
    }
    TR.push_back(t);
  }
}

static inline int pw(int m) { return P == 1 ? m : m * m; }
// points scored by placing v on empty cell c
static inline int gainAt(const int8_t* b, int cell, int v) {
  int m = abs(v), s = 0;
  for (int k = 0; k < NNB[cell]; k++) { int w = b[NBR[cell][k]]; if (w && abs(w) == m) s += ((w > 0) == (v > 0)) ? 1 : -1; }
  return s * pw(m);
}
static inline int emptyCount(const int8_t* b) { int e = 0; for (int c = 0; c < NC; c++) e += !b[c]; return e; }

static void markDead(int8_t* b) {
  bool adj[25] = {0};
  for (int c = 0; c < NC; c++) if (!b[c]) for (int k = 0; k < NNB[c]; k++) adj[NBR[c][k]] = true;
  for (int c = 0; c < NC; c++) if (b[c] && !adj[c]) b[c] = DEAD;
}

struct Key { uint64_t a, b; };
// Canonical key of (board, y): dead cells merged, then the minimum over the geometric symmetries of the sequence of cell
// codes in which, for every magnitude, signs are measured relative to its first appearance (scanning the board, then y).
static Key canonKey(const int8_t* b, int y) {
  uint8_t best[26], cur[26]; bool have = false;
  for (size_t t = 0; t < TR.size(); t++) {
    int8_t ref[11] = {0};
    auto code = [&](int v) -> uint8_t {
      if (v == 0) return 0;
      if (v == DEAD) return 1;
      int m = abs(v), s = v > 0 ? 1 : -1;
      if (!ref[m]) ref[m] = s;
      return (uint8_t)(2 + 2 * (m - 1) + (s == ref[m] ? 0 : 1));
    };
    for (int k = 0; k < NC; k++) cur[k] = code(b[TR[t][k]]);
    cur[NC] = y ? code(y) : 0;
    if (!have || memcmp(cur, best, NC + 1) < 0) { memcpy(best, cur, NC + 1); have = true; }
  }
  uint64_t h1 = 1469598103934665603ULL, h2 = 0x9E3779B97F4A7C15ULL;
  for (int k = 0; k <= NC; k++) {
    h1 = (h1 ^ best[k]) * 1099511628211ULL;
    h2 = (h2 + best[k] + 1) * 0xBF58476D1CE4E5B9ULL; h2 ^= h2 >> 31;
  }
  return Key{h1 ? h1 : 1, h2};
}

// flat open-addressing table keyed by the 128-bit canonical key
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
// U(b, y): the player holds y and has not seen the digit after it (average over the arrival law); 0 if the board is full
static double U(int8_t* b, int y) {
  int e = emptyCount(b);
  if (e == 0) return 0;
  Key k = canonKey(b, y); double v;
  if (memo.get(k, v)) return v;
  if (e == 1) v = V(b, y, 0, nullptr);
  else { v = 0; for (int i = 0; i < NSV; i++) v += PR[i] * V(b, y, SV[i], nullptr); }
  memo.put(k, v);
  return v;
}
// V(b, cur, nxt): best expected remaining total for the player to move; Q (optional) gets the value of every empty cell
static double V(int8_t* b, int cur, int nxt, double* Q) {
  int e = emptyCount(b);
  double best = -1e18;
  if (Q) for (int c = 0; c < NC; c++) Q[c] = -1e9;
  for (int c = 0; c < NC; c++) if (!b[c]) {
    double v = gainAt(b, c, cur);
    if (e > 1) {
      int8_t b2[25]; memcpy(b2, b, NC); b2[c] = cur; markDead(b2);
      v += U(b2, nxt);
    }
    if (Q) Q[c] = v;
    if (v > best) best = v;
  }
  return best;
}

}  // namespace sg
