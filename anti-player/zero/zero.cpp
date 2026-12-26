// Offline question: given the whole digit sequence in advance, can the 25 digits be placed with NO equal digits adjacent (8-neighbourhood), i.e. score 0?
// Only the group sizes (how many 1s, 2s, ...) matter.  Feasible iff the 25 cells can be partitioned into independent sets (of the king graph) of those sizes.
// Enumerates every multiset of group sizes (partitions of 25 into <=D parts), its exact probability under uniform i.i.d. digits 1..D, and feasibility by exact search.
#include <bits/stdc++.h>
using namespace std;
typedef unsigned int U;
static vector<U> indep[10]; static int D = 9, NC = 25;
static unordered_set<unsigned long long> failm; static vector<int> cs; static int K;
static bool rec(U rem, int i) {
  if (i == K) return true;
  if (cs[i] > 9) return false;
  if (cs[i] == 1) return true;                        // singletons fit anywhere (cells left == sum of the rest)
  unsigned long long key = ((unsigned long long)rem << 8) | i; if (failm.count(key)) return false;
  int c = cs[i];
  for (U s : indep[c]) {
    if ((s & rem) != s) continue;
    if (i > 0 && cs[i - 1] == c && false) {}
    if (rec(rem & ~s, i + 1)) return true;
  }
  failm.insert(key); return false;
}
static vector<int> cur; static double lf[40];
static double totP = 0, zeroP = 0; static long nPart = 0, nFeas = 0;
static map<int, pair<double, double>> byMax;   // largest group -> (prob, feasible prob)
static void gen(int left, int mx) {
  if (left == 0) {
    int k = cur.size(); if (k > D) return;
    // probability: 25!/prod c! * (D!/((D-k)! prod mult!)) / D^25
    double lp = lf[NC]; for (int c : cur) lp -= lf[c];
    map<int, int> mult; for (int c : cur) mult[c]++;
    lp += lf[D] - lf[D - k]; for (auto& m : mult) lp -= lf[m.second];
    lp -= NC * log((double)D); double p = exp(lp);
    cs = cur; K = k; failm.clear(); bool f = rec((1u << 25) - 1, 0);
    nPart++; totP += p; if (f) { zeroP += p; nFeas++; }
    byMax[cur[0]].first += p; if (f) byMax[cur[0]].second += p;
    return;
  }
  for (int c = min(left, mx); c >= 1; c--) { cur.push_back(c); gen(left - c, c); cur.pop_back(); }
}
int main(int argc, char** argv) {
  if (argc > 1) D = atoi(argv[1]);
  lf[0] = 0; for (int i = 1; i < 40; i++) lf[i] = lf[i - 1] + log((double)i);
  for (U m = 0; m < (1u << 25); m++) {   // all independent sets of the 5x5 king graph (adjacent = row/col differ by <=1)
    // cheap test: no two set cells adjacent
    U a = m & (m >> 1) & 0x0F7BDEFu;     // horizontal neighbours (not across rows)
    if (a) continue;
    if (m & (m >> 5)) continue;          // vertical
    if ((m & (m >> 4) & 0x0F7BDEFu & 0x1EF7BDE) || false) {}
    // diagonals checked explicitly below
    bool ok = true; for (int r = 0; r < 4 && ok; r++) for (int c = 0; c < 5 && ok; c++) {
      int i = r * 5 + c; if (!(m >> i & 1)) continue;
      if (c < 4 && (m >> (i + 6) & 1)) ok = false; if (c > 0 && (m >> (i + 4) & 1)) ok = false; }
    if (ok) { int pc = __builtin_popcount(m); if (pc <= 9) indep[pc].push_back(m); }
  }
  for (int s = 1; s <= 9; s++) fprintf(stderr, "independent sets of size %d: %zu\n", s, indep[s].size());
  gen(NC, NC);
  printf("digits 1..%d uniform; %ld group-size patterns (%ld feasible); total probability %.6f\n", D, nPart, nFeas, totP);
  printf("P(score 0 achievable with perfect knowledge of the sequence) = %.6f\n", zeroP);
  printf("by size of the largest group:  largest  P(pattern)  P(zero achievable and largest)  conditional\n");
  for (auto& b : byMax) printf("  %2d   %.6f   %.6f   %.4f\n", b.first, b.second.first, b.second.second, b.second.first > 0 ? b.second.second / b.second.first : 0);
}
