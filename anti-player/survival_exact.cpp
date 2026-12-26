#pragma once
// Faster exact solver for the SURVIVAL objective.  The value of a position (expected number of safe moves before an equal adjacent pair is forced, 25 if never) depends only on which digits are EQUAL,
// never on their values, and the future digits are uniform over 1..9, so:
//   (1) positions that differ by a relabelling of the digits are the same state: labels are renamed by first appearance (current digit, next digit, then cells), and the minimum over the 8 board symmetries is the key;
//   (2) the chance node (next unseen digit, 9 values) collapses to: each label already in play (weight 1) + one "fresh" label (weight 9 - labels in play).
// Cells that can no longer matter (filled, no empty neighbour) are marked 10 as before.  Values are exact expectations; no tie-break term inside (the root breaks ties by the immediate score).
#define NOMAIN_SURV
#include "survival_advisor.cpp"

static int TR[8][25];   // TR[s][i] = source cell for destination cell i under symmetry s
static void initTR() { for (int s = 0; s < 8; s++) for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++) { int rr = r, cc = c; if (s & 1) cc = 4 - cc; if (s & 2) rr = 4 - rr; if (s & 4) swap(rr, cc); TR[s][rr * 5 + cc] = r * 5 + c; } }
struct Key { uint64_t a, b; };
static inline Key canonKey(const int8_t* bd, int cur, int nxt) {
  Key best = {~0ULL, ~0ULL};
  for (int s = 0; s < 8; s++) {
    int lab[11] = {0}; int nl = 1; auto f = [&](int d) -> int { if (d == 0) return 0; if (d == 10) return 10; if (!lab[d]) lab[d] = nl++; return lab[d]; };
    int lc = f(cur), ln = f(nxt); uint64_t a = 0, b = 0;
    for (int i = 0; i < 25; i++) { uint64_t v = f(bd[TR[s][i]]); if (i < 16) a |= v << (4 * i); else b |= v << (4 * (i - 16)); }
    b |= (uint64_t)lc << 36 | (uint64_t)ln << 40;
    if (a < best.a || (a == best.a && b < best.b)) best = {a, b};
  }
  return best;
}
// open-addressing memo (key 128 bit exact, value double); stops inserting when 70% full
struct Ent { uint64_t a, b; double v; };
static vector<Ent> TAB; static size_t TMASK = 0, TCOUNT = 0;
static void tabInit(int lg) { TAB.assign((size_t)1 << lg, Ent{~0ULL, ~0ULL, 0}); TMASK = ((size_t)1 << lg) - 1; TCOUNT = 0; }
static inline size_t hsh(const Key& k) { uint64_t h = k.a * 0x9E3779B97F4A7C15ULL ^ (k.b + 0x7F4A7C15ULL) * 0xC2B2AE3D27D4EB4FULL; h ^= h >> 31; h *= 0x94D049BB133111EBULL; h ^= h >> 29; return (size_t)h & TMASK; }
static bool BIN = false;   // true: the value is the probability of surviving to the end (fail = 0, success = 1) instead of the expected survival length
static int MEMO_MIN2 = 3; static long long NODES = 0;
// b must already be canonB'd (finished cells = 10)
double Vsurv2(const int8_t* b, int cur, int nxt, double* Q = nullptr) {
  int e = emptyCnt(b), idx = 25 - e; Key k = {0, 0}; size_t h = 0; bool use = !Q && e >= MEMO_MIN2;
  if (use) { k = canonKey(b, cur, nxt); h = hsh(k); for (size_t p = h;; p = (p + 1) & TMASK) { if (TAB[p].a == ~0ULL && TAB[p].b == ~0ULL) break; if (TAB[p].a == k.a && TAB[p].b == k.b) return TAB[p].v; } }
  NODES++; double best = -1e18; if (Q) for (int c = 0; c < 25; c++) Q[c] = -1e9;
  for (int c = 0; c < 25; c++) if (!b[c]) {
    double v;
    if (gainAt(b, c, cur) > 0) v = BIN ? 0 : idx;
    else if (e == 1) v = BIN ? 1 : 25;
    else { int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; canonB(b2);
      if (e == 2) v = Vsurv2(b2, nxt, 0);
      else { int used = 1 << nxt; for (int i = 0; i < 25; i++) if (b2[i] >= 1 && b2[i] <= 9) used |= 1 << b2[i]; int nu = __builtin_popcount(used >> 1 << 1); double s = 0; int fresh = 0;
        for (int x = 1; x <= 9; x++) { if (used >> x & 1) s += Vsurv2(b2, nxt, x); else if (!fresh) fresh = x; }
        if (fresh) s += (9 - nu) * Vsurv2(b2, nxt, fresh); v = s / 9; } }
    if (Q) Q[c] = v; best = max(best, v); }
  if (use && (TCOUNT + 1) * 10 >= TAB.size() * 7) { static bool warned = false; if (!warned) { warned = true; fprintf(stderr, "WARNING: survival memo table is full (%zu entries); the exact solve will be slow; raise SURV_MEMO_LOG2 or lower the exact depth\n", TCOUNT); } }
  if (use && (TCOUNT + 1) * 10 < TAB.size() * 7) { size_t p = h; while (!(TAB[p].a == ~0ULL && TAB[p].b == ~0ULL)) p = (p + 1) & TMASK; TAB[p] = Ent{k.a, k.b, best}; TCOUNT++; }
  return best;
}
// best cell and (optionally) per-cell values; ties (within 1e-9) are broken by the smaller immediate score gain
static int exactSurvMove2(const int8_t* b, int cur, int nxt, double* Qout = nullptr) {
  double Q[25]; int8_t bc[25]; memcpy(bc, b, 25); canonB(bc); if (TCOUNT) { for (auto& en : TAB) { en.a = ~0ULL; en.b = ~0ULL; } TCOUNT = 0; } Vsurv2(bc, cur, nxt, Q); int best = -1; double bq = -1e18; int bg = 1 << 30;
  for (int c = 0; c < 25; c++) if (!b[c]) { int g = gainAt(b, c, cur); if (Q[c] > bq + 1e-9 || (Q[c] > bq - 1e-9 && g < bg)) { bq = max(bq, Q[c]); best = c; bg = g; } }
  if (Qout) memcpy(Qout, Q, sizeof Q); return best;
}
