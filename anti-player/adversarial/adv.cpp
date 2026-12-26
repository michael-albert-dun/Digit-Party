// Adversarial colouring game on small boards, solved exactly.
// Rules: a fixed pool of coloured digits (e.g. 3,3,3,3,2,2) is known to both players.  The board starts empty.  Players alternate; on his turn the mover is dealt a digit drawn uniformly at random
// from the digits still in the pool and must put it on an empty cell none of whose (king-adjacent) neighbours has the same colour.  A mover with no legal cell for the digit he was dealt LOSES.
// If the board fills (or the pool runs out) the game is a tie.  Perfect information apart from the future draws.
// Objectives (both players use the same one):
//   A: maximise expected score  (+1 win, 0 tie, -1 loss); among equal choices prefer the larger P(win)
//   B: maximise P(win); among equal choices prefer the larger P(tie)      [not zero-sum: a tie is a win for nobody]
// State = board only (the remaining pool is the pool minus what is on the board).  Memo key: the empty cells plus, for every colour still in the pool, (copies left, set of empty cells it forbids), sorted, minimised
// over the 8 board symmetries.  Colours with the same (copies left, forbidden cells) are interchangeable.
// usage: adv N pool [objectives=AB]       e.g.  adv 3 3,2,2,2      env: ADV_LOG2 (table size, default 22), GRID_HOLES=0,3,12,15 (removed cells), ADV_OPEN=1 (print the opening analysis)
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
using namespace std;
typedef unsigned long long u64; typedef unsigned __int128 u128;
static int N, NC, K; static int NB[16][8], NN[16], TR[8][16]; static bool HOLE[16]; static int pool[12], rem_[12], remBits = 2;
struct Ent { u64 a, b; float w, t; };
static vector<Ent> TAB[2]; static size_t TMk[2], TCn[2];
static void initGrid() { NC = N * N; for (int c = 0; c < NC; c++) { NN[c] = 0; int r = c / N, k = c % N; for (int rr = max(0, r - 1); rr <= min(N - 1, r + 1); rr++) for (int kk = max(0, k - 1); kk <= min(N - 1, k + 1); kk++) if ((rr != r || kk != k) && !HOLE[rr * N + kk]) NB[c][NN[c]++] = rr * N + kk; }
  for (int s = 0; s < 8; s++) for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) { int rr = r, cc = c; if (s & 1) cc = N - 1 - cc; if (s & 2) rr = N - 1 - rr; if (s & 4) swap(rr, cc); TR[s][rr * N + cc] = r * N + c; } }
static inline size_t th(u64 a, u64 b, size_t m) { u64 h = a * 0x9E3779B97F4A7C15ULL ^ (b + 0x7F4A7C15ULL) * 0xC2B2AE3D27D4EB4FULL; h ^= h >> 31; h *= 0x94D049BB133111EBULL; h ^= h >> 29; return (size_t)h & m; }
struct V { double w, t; };
static bool better(int obj, double mw, double mt, double ml, double bw, double bt, double bl) {
  const double eps = 1e-7;
  if (obj == 0) { double s = mw - ml, bs = bw - bl; if (s > bs + eps) return true; if (fabs(s - bs) <= eps && mw > bw + eps) return true; return false; }
  if (mw > bw + eps) return true; if (fabs(mw - bw) <= eps && mt > bt + eps) return true; return false; }
static V val(int8_t* b, int obj) {   // value for the player about to be dealt a digit: P(win), P(tie)
  int em = 0, e = 0; for (int c = 0; c < NC; c++) if (!HOLE[c] && !b[c]) { em |= 1 << c; e++; }
  int R = 0; for (int k = 1; k <= K; k++) R += rem_[k];
  if (e == 0 || R == 0) return V{0, 1};
  int col[12] = {0}; for (int c = 0; c < NC; c++) if (!HOLE[c] && !b[c]) for (int j = 0; j < NN[c]; j++) { int v = b[NB[c][j]]; if (v > 0) col[v] |= 1 << c; }
  u128 best = ~(u128)0;
  for (int s = 0; s < 8; s++) {
    auto mp = [&](int m) { int r = 0; for (int i = 0; i < NC; i++) if (m >> TR[s][i] & 1) r |= 1 << i; return r; };
    uint32_t ent[12]; int n = 0; for (int k = 1; k <= K; k++) if (rem_[k] > 0) ent[n++] = ((uint32_t)rem_[k] << NC) | (uint32_t)mp(col[k]);
    sort(ent, ent + n); u128 key = (u128)mp(em); int sh = NC; for (int i = 0; i < n; i++) { key |= (u128)ent[i] << sh; sh += NC + remBits; }
    if (key < best) best = key; }
  u64 ka = (u64)best, kb = (u64)(best >> 64); size_t h = th(ka, kb, TMk[obj]);
  for (size_t p = h;; p = (p + 1) & TMk[obj]) { if (TAB[obj][p].b == ~0ULL) break; if (TAB[obj][p].a == ka && TAB[obj][p].b == kb) return V{TAB[obj][p].w, TAB[obj][p].t}; }
  double W = 0, T = 0;
  for (int k = 1; k <= K; k++) if (rem_[k] > 0) {
    double p = (double)rem_[k] / R; bool any = false; double bw = 0, bt = 0, bl = 1;
    for (int c = 0; c < NC; c++) if (!HOLE[c] && !b[c]) { bool bad = false; for (int j = 0; j < NN[c]; j++) if (b[NB[c][j]] == k) bad = true; if (bad) continue;
      b[c] = k; rem_[k]--; V ch = val(b, obj); rem_[k]++; b[c] = 0;
      double mw = 1 - ch.w - ch.t, mt = ch.t, ml = ch.w;
      if (!any || better(obj, mw, mt, ml, bw, bt, bl)) { any = true; bw = mw; bt = mt; bl = ml; } }
    if (any) { W += p * bw; T += p * bt; } }   // no legal cell: the mover loses (contributes 0 to win and tie)
  if ((TCn[obj] + 1) * 4 < TAB[obj].size() * 3) { size_t p = h; while (TAB[obj][p].b != ~0ULL) p = (p + 1) & TMk[obj]; TAB[obj][p] = Ent{ka, kb, (float)W, (float)T}; TCn[obj]++; if ((TCn[obj] & 4194303) == 0) fprintf(stderr, "   obj %c: %zu million states stored\n", obj ? 'B' : 'A', TCn[obj] >> 20); }
  return V{W, T}; }

// ---- evaluating given strategies: policy kinds 0 = uniformly random legal cell, 1 = equilibrium play (uniformly random among the equilibrium-optimal cells), 2 = best response to the opponent's strategy ----
struct Pol { int kind, obj; }; static Pol POL[2];   // POL[0] = first player, POL[1] = second player
static vector<Ent> TABE; static size_t TEM, TEC;
static V ev(int8_t* b) {   // (P(win), P(tie)) for the player about to be dealt a digit, under POL
  int em = 0, e = 0; for (int c = 0; c < NC; c++) if (!HOLE[c] && !b[c]) { em |= 1 << c; e++; }
  int R = 0; for (int k = 1; k <= K; k++) R += rem_[k]; if (e == 0 || R == 0) return V{0, 1};
  int cells = 0; for (int c = 0; c < NC; c++) if (!HOLE[c]) cells++; Pol pl = POL[(cells - e) & 1];
  int col[12] = {0}; for (int c = 0; c < NC; c++) if (!HOLE[c] && !b[c]) for (int j = 0; j < NN[c]; j++) { int v = b[NB[c][j]]; if (v > 0) col[v] |= 1 << c; }
  u128 best = ~(u128)0;
  for (int s = 0; s < 8; s++) { auto mp = [&](int m) { int r = 0; for (int i = 0; i < NC; i++) if (m >> TR[s][i] & 1) r |= 1 << i; return r; };
    uint32_t ent[12]; int n = 0; for (int k = 1; k <= K; k++) if (rem_[k] > 0) ent[n++] = ((uint32_t)rem_[k] << NC) | (uint32_t)mp(col[k]);
    sort(ent, ent + n); u128 key = (u128)mp(em); int sh = NC; for (int i = 0; i < n; i++) { key |= (u128)ent[i] << sh; sh += NC + remBits; } if (key < best) best = key; }
  u64 ka = (u64)best, kb = (u64)(best >> 64); size_t h = th(ka, kb, TEM);
  for (size_t p = h;; p = (p + 1) & TEM) { if (TABE[p].b == ~0ULL) break; if (TABE[p].a == ka && TABE[p].b == kb) return V{TABE[p].w, TABE[p].t}; }
  double W = 0, T = 0;
  for (int k = 1; k <= K; k++) if (rem_[k] > 0) {
    double p = (double)rem_[k] / R; int cs[16], nc = 0;
    for (int c = 0; c < NC; c++) if (!HOLE[c] && !b[c]) { bool bad = false; for (int j = 0; j < NN[c]; j++) if (b[NB[c][j]] == k) bad = true; if (!bad) cs[nc++] = c; }
    if (!nc) continue;   // stuck: loss
    double cw[16], ct[16], ew[16], et[16];   // value after each cell under POL (mover's view), and the equilibrium value
    for (int i = 0; i < nc; i++) { b[cs[i]] = k; rem_[k]--; V ch = ev(b); V eq = pl.kind == 1 ? val(b, pl.obj) : V{0, 0}; rem_[k]++; b[cs[i]] = 0;
      cw[i] = 1 - ch.w - ch.t; ct[i] = ch.t; ew[i] = 1 - eq.w - eq.t; et[i] = eq.t; }
    double aw = 0, at = 0;
    if (pl.kind == 0) { for (int i = 0; i < nc; i++) { aw += cw[i]; at += ct[i]; } aw /= nc; at /= nc; }
    else if (pl.kind == 2) { int bi = 0; for (int i = 1; i < nc; i++) if (better(pl.obj, cw[i], ct[i], 1 - cw[i] - ct[i], cw[bi], ct[bi], 1 - cw[bi] - ct[bi])) bi = i; aw = cw[bi]; at = ct[bi]; }
    else { int bi = 0; for (int i = 1; i < nc; i++) if (better(pl.obj, ew[i], et[i], 1 - ew[i] - et[i], ew[bi], et[bi], 1 - ew[bi] - et[bi])) bi = i;
      int m = 0; for (int i = 0; i < nc; i++) if (!better(pl.obj, ew[bi], et[bi], 1 - ew[bi] - et[bi], ew[i], et[i], 1 - ew[i] - et[i]) && !better(pl.obj, ew[i], et[i], 1 - ew[i] - et[i], ew[bi], et[bi], 1 - ew[bi] - et[bi])) { aw += cw[i]; at += ct[i]; m++; } aw /= m; at /= m; }
    W += p * aw; T += p * at; }
  if ((TEC + 1) * 4 < TABE.size() * 3) { size_t p = h; while (TABE[p].b != ~0ULL) p = (p + 1) & TEM; TABE[p] = Ent{ka, kb, (float)W, (float)T}; TEC++; }
  return V{W, T}; }
static void versus(int obj, int lg) {   // first player's outcome for combinations of strategies
  struct Cfg { const char* name; Pol a, b; }; int o = obj;
  Cfg cf[] = { {"equilibrium vs equilibrium", {1, o}, {1, o}}, {"equilibrium (1st) vs random (2nd)", {1, o}, {0, o}}, {"best response (1st) vs random (2nd)", {2, o}, {0, o}},
               {"random (1st) vs random (2nd)", {0, o}, {0, o}}, {"random (1st) vs equilibrium (2nd)", {0, o}, {1, o}}, {"random (1st) vs best response (2nd)", {0, o}, {2, o}} };
  for (auto& c : cf) { POL[0] = c.a; POL[1] = c.b; TABE.assign((size_t)1 << lg, Ent{0, ~0ULL, 0, 0}); TEM = ((size_t)1 << lg) - 1; TEC = 0; for (int k = 1; k <= K; k++) rem_[k] = pool[k]; int8_t b[16] = {0}; V r = ev(b);
    printf("  VS obj=%c  %-40s first player: win %.6f  tie %.6f  loss %.6f   score %+.6f\n", obj ? 'B' : 'A', c.name, r.w, r.t, 1 - r.w - r.t, r.w - (1 - r.w - r.t)); } }
int main(int argc, char** argv) {
  if (argc < 3) { fprintf(stderr, "usage: adv N pool [AB]\n"); return 1; }
  N = atoi(argv[1]); K = 0; { const char* q = argv[2]; while (*q) { pool[++K] = atoi(q); while (*q && *q != ',') q++; if (*q == ',') q++; } }
  if (getenv("GRID_HOLES")) { const char* q = getenv("GRID_HOLES"); while (*q) { HOLE[atoi(q)] = true; while (*q && *q != ',') q++; if (*q == ',') q++; } }
  initGrid(); int cells = 0; for (int c = 0; c < NC; c++) if (!HOLE[c]) cells++; int mx = 0, tot = 0; for (int k = 1; k <= K; k++) { mx = max(mx, pool[k]); tot += pool[k]; } while ((1 << remBits) <= mx) remBits++;
  if (NC + (NC + remBits) * K > 128) { fprintf(stderr, "key does not fit in 128 bits (too many colours)\n"); return 1; }
  string objs = argc > 3 ? argv[3] : "AB"; int lg = getenv("ADV_LOG2") ? atoi(getenv("ADV_LOG2")) : 22;
  printf("%dx%d board (%d cells), pool", N, N, cells); for (int k = 1; k <= K; k++) printf("%c%d", k == 1 ? ' ' : ',', pool[k]); printf(" (%d digits)\n", tot);
  for (char oc : objs) { int obj = oc == 'A' ? 0 : 1; TAB[obj].assign((size_t)1 << lg, Ent{0, ~0ULL, 0, 0}); TMk[obj] = ((size_t)1 << lg) - 1; TCn[obj] = 0;
    for (int k = 1; k <= K; k++) rem_[k] = pool[k]; int8_t b[16] = {0}; auto t0 = chrono::steady_clock::now(); V r = val(b, obj); double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    printf("ROOT obj=%c  first player: win %.6f  tie %.6f  loss %.6f   score %+.6f   states %zu  %.1fs\n", oc, r.w, r.t, 1 - r.w - r.t, r.w - (1 - r.w - r.t), TCn[obj], sec); fflush(stdout);
    if (getenv("ADV_VS")) versus(obj, lg);
    if (getenv("ADV_OPEN")) {   // opening analysis: for each colour size, each cell up to symmetry: the first player's outcome after that move
      int orb[16]; for (int c = 0; c < NC; c++) { orb[c] = c; for (int s = 0; s < 8; s++) orb[c] = min(orb[c], TR[s][c]); }
      for (int k = 1; k <= K; k++) { bool first = true; for (int j = 1; j < k; j++) if (pool[j] == pool[k]) first = false; if (!first) continue;
        printf("  colour with %d copies, first player's outcome by cell (win/tie/loss):", pool[k]);
        for (int c = 0; c < NC; c++) if (!HOLE[c] && orb[c] == c) { b[c] = k; rem_[k]--; V ch = val(b, obj); rem_[k]++; b[c] = 0; printf("  (%d,%d): %.3f/%.3f/%.3f", c / N, c % N, 1 - ch.w - ch.t, ch.t, ch.w); }
        printf("\n"); } } }
  return 0; }
