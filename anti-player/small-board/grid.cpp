// Small boards (NxN, N<=4, king adjacency), D digit values, 'survival' game: score 1 if the whole game is played with no equal adjacent pair, else 0.  Same rules as the 5x5 game: the digits come one at a time uniformly from 1..D,
// the player sees the current and the next digit, placed digits never move.   Computes EXACTLY
//   online  = optimal success probability of a fair player (expectimax; states merged under digit relabelling and the 8 board symmetries; chance node = labels in play + one 'fresh' label with weight)
//   hind    = success probability of a clairvoyant player who knows all digits in advance (enumerates every digit-count pattern, exact feasibility = partition of the cells into non-adjacent groups)
// usage: grid N Dmin Dmax
#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long u64; typedef unsigned __int128 u128;
static int N, NC, D; static int NB[16][8], NN[16]; static int TR[8][16];
static void initGrid() { NC = N * N; for (int c = 0; c < NC; c++) { NN[c] = 0; int r = c / N, k = c % N; for (int rr = max(0, r - 1); rr <= min(N - 1, r + 1); rr++) for (int kk = max(0, k - 1); kk <= min(N - 1, k + 1); kk++) if (rr != r || kk != k) NB[c][NN[c]++] = rr * N + kk; }
  for (int s = 0; s < 8; s++) for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) { int rr = r, cc = c; if (s & 1) cc = N - 1 - cc; if (s & 2) rr = N - 1 - rr; if (s & 4) swap(rr, cc); TR[s][rr * N + cc] = r * N + c; } }
static const int FIN = 15;
struct KH { size_t operator()(const u128& k) const { u64 a = (u64)k, b = (u64)(k >> 64); u64 h = a * 0x9E3779B97F4A7C15ULL ^ (b + 0x7F4A7C15ULL) * 0xC2B2AE3D27D4EB4FULL; h ^= h >> 31; h *= 0x94D049BB133111EBULL; h ^= h >> 29; return h; } };
// compact open-addressing memo: 16 bytes per entry (cells 64 bit, current/next labels 8 bit, value float); stops inserting at 75% load (still exact, only slower)
struct Ent { u64 a; uint8_t b; float v; };
static vector<Ent> TAB; static size_t TM = 0, TC = 0;
static void tabInit(int lg) { TAB.assign((size_t)1 << lg, Ent{0, 255, 0}); TM = ((size_t)1 << lg) - 1; TC = 0; }
static inline size_t th(u64 a, uint8_t b) { u64 h = a * 0x9E3779B97F4A7C15ULL ^ (b + 0x7F4A7C15ULL) * 0xC2B2AE3D27D4EB4FULL; h ^= h >> 31; h *= 0x94D049BB133111EBULL; h ^= h >> 29; return (size_t)h & TM; }
static u128 canonKey(const int8_t* b, int cur, int nxt) {
  u128 best = ~(u128)0;
  for (int s = 0; s < 8; s++) { int lab[16] = {0}; int nl = 1; auto f = [&](int d) -> int { if (d == 0) return 0; if (d == FIN) return FIN; if (!lab[d]) lab[d] = nl++; return lab[d]; };
    int lc = f(cur), ln = f(nxt); u64 a = 0; for (int i = 0; i < NC; i++) a |= (u64)f(b[TR[s][i]]) << (4 * i); u128 k = ((u128)(lc | (ln << 4)) << 64) | a; if (k < best) best = k; }
  return best;
}
static void fin(int8_t* b) { bool adj[16] = {0}; for (int c = 0; c < NC; c++) if (!b[c]) for (int k = 0; k < NN[c]; k++) adj[NB[c][k]] = true; for (int c = 0; c < NC; c++) if (b[c] && b[c] != FIN && !adj[c]) b[c] = FIN; }
// can the empty cells be coloured with D digit values with no equal neighbours (ignoring the order and counts of the digits to come)?  Necessary for any success.
static bool csp(int* dom, int* col, int left) {
  if (!left) return true; int bc = -1, bn = 99;
  for (int c = 0; c < NC; c++) if (col[c] == 0 && dom[c] >= 0) { int n = __builtin_popcount(dom[c]); if (n < bn) { bn = n; bc = c; } }
  if (bc < 0) return true; if (bn == 0) return false;
  for (int v = 1; v <= D; v++) if (dom[bc] >> v & 1) { int sd[16]; memcpy(sd, dom, sizeof sd); col[bc] = v; bool ok = true; for (int k = 0; k < NN[bc]; k++) { int q = NB[bc][k]; if (col[q] == 0 && dom[q] >= 0) { dom[q] &= ~(1 << v); if (!dom[q]) ok = false; } }
    if (ok && csp(dom, col, left - 1)) { memcpy(dom, sd, sizeof sd); col[bc] = 0; return true; } memcpy(dom, sd, sizeof sd); col[bc] = 0; }
  return false; }
static bool completable(const int8_t* b) { int dom[16], col[16], left = 0; for (int c = 0; c < NC; c++) { col[c] = b[c] ? 1 : 0; if (b[c]) { dom[c] = -1; continue; } left++; int m = 0; for (int v = 1; v <= D; v++) m |= 1 << v; for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (v >= 1 && v < FIN) m &= ~(1 << v); } dom[c] = m; if (!m) return false; }
  for (int c = 0; c < NC; c++) if (b[c]) col[c] = 1; for (int c = 0; c < NC; c++) if (!b[c]) col[c] = 0; return csp(dom, col, left); }
static double Vo(const int8_t* b, int cur, int nxt) {
  int e = 0; for (int c = 0; c < NC; c++) e += !b[c];
  for (int c = 0; c < NC; c++) if (!b[c]) { int seen = 0; for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (v >= 1 && v < FIN) seen |= 1 << v; } if (__builtin_popcount(seen) >= D) return 0; }   // a cell that every digit value already touches can never be filled safely
  if (!completable(b)) return 0;
  u128 key = canonKey(b, cur, nxt); u64 ka = (u64)key; uint8_t kb = (uint8_t)(key >> 64); size_t h = th(ka, kb); for (size_t p = h;; p = (p + 1) & TM) { if (TAB[p].b == 255) break; if (TAB[p].a == ka && TAB[p].b == kb) return TAB[p].v; }
  double best = 0;
  for (int c = 0; c < NC && best < 1; c++) if (!b[c]) { bool bad = false; for (int k = 0; k < NN[c]; k++) if (b[NB[c][k]] == cur) bad = true; if (bad) continue;
    double v; if (e == 1) v = 1; else { int8_t b2[16]; memcpy(b2, b, 16); b2[c] = cur; fin(b2);
      if (e == 2) v = Vo(b2, nxt, 0); else { int used[16] = {0}; int nu = 0; used[nxt] = 1; for (int i = 0; i < NC; i++) if (b2[i] >= 1 && b2[i] < FIN) used[b2[i]] = 1; for (int x = 1; x < FIN; x++) nu += used[x];
        double s = 0; int fresh = 0; for (int x = 1; x <= D && x < FIN; x++) { if (used[x]) s += Vo(b2, nxt, x); else if (!fresh) fresh = x; } if (fresh && D > nu) s += (D - nu) * Vo(b2, nxt, fresh); v = s / D; } }
    best = max(best, v); }
  if ((TC + 1) * 4 < TAB.size() * 3) { size_t p = h; while (TAB[p].b != 255) p = (p + 1) & TM; TAB[p] = Ent{ka, kb, (float)best}; TC++; if ((TC & 16777215) == 0) fprintf(stderr, "   %zu million states stored\n", TC >> 20); } return best;
}
// ---- hindsight (clairvoyant) ----
static vector<int> indep[17]; static vector<int> cs; static unordered_set<u64> failm; static int K;
static bool rec(int M, int i) { if (i == K) return true; if (cs[i] > 16) return false; u64 key = ((u64)M << 8) | i; if (failm.count(key)) return false; int c = cs[i]; if (c == 1) return true;
  if ((int)indep[c].size() == 0) { failm.insert(key); return false; }
  for (int s : indep[c]) if ((s & M) == s && rec(M & ~s, i + 1)) return true; failm.insert(key); return false; }
static double lf[64]; static double totP, hindP; static vector<int> cur;
static void gen(int left, int mx) { if (left == 0) { int k = cur.size(); if (k > D) return; double lp = lf[NC]; for (int c : cur) lp -= lf[c]; map<int, int> mult; for (int c : cur) mult[c]++; lp += lf[D] - lf[D - k]; for (auto& m : mult) lp -= lf[m.second]; lp -= NC * log((double)D); double p = exp(lp);
    cs = cur; K = k; failm.clear(); totP += p; if (rec((1 << NC) - 1, 0)) hindP += p; return; }
  for (int c = min(left, mx); c >= 1; c--) { cur.push_back(c); gen(left - c, c); cur.pop_back(); } }
int main(int argc, char** argv) {
  N = atoi(argv[1]); int d0 = atoi(argv[2]), d1 = atoi(argv[3]); initGrid(); lf[0] = 0; for (int i = 1; i < 64; i++) lf[i] = lf[i - 1] + log((double)i);
  for (int m = 0; m < (1 << NC); m++) { bool ok = true; for (int c = 0; c < NC && ok; c++) if (m >> c & 1) for (int k = 0; k < NN[c]; k++) if (m >> NB[c][k] & 1) ok = false; if (ok) indep[__builtin_popcount(m)].push_back(m); }
  printf("%dx%d board, %d cells; largest set of mutually non-adjacent cells: ", N, N, NC); for (int s = 16; s >= 1; s--) if (indep[s].size()) { printf("%d\n", s); break; }
  fflush(stdout); printf("  D   online (fair) P(no pair)   clairvoyant P   gap    fair/clairvoyant   states   seconds\n");
  for (D = d0; D <= d1; D++) { totP = hindP = 0; cur.clear(); gen(NC, NC);
    auto t0 = chrono::steady_clock::now(); tabInit(getenv("GRID_LOG2") ? atoi(getenv("GRID_LOG2")) : 26); int8_t b[16] = {0}; double online = Vo(b, 1, 1) / D; if (D > 1) online += (double)(D - 1) / D * Vo(b, 1, 2);
    double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    printf(" %2d      %.6f              %.6f     %.4f     %.3f          %9zu  %6.1f\n", D, online, hindP, hindP - online, hindP > 0 ? online / hindP : 0.0, TC, sec); fflush(stdout); }
}
