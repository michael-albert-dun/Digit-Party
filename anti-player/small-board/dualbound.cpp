// Information-relaxation dual bound (Brown-Smith-Sun 2010) for the 3x3 'survival' game of grid.cpp.
//   bound(v) = E[ max over placements a of ( r(a) - sum_t z_t ) ],  z_t = vhat(x_{t+1}) - E[vhat(x_{t+1}) | x_t, a_t],
// the max being taken with the whole digit sequence known (perfect information), r = 1 if the board is filled with no equal adjacent pair.
// Valid upper bound on the fair optimal success probability for ANY function vhat (vhat = 0 on dead boards, 1 on a finished one).
// usage: dualbound N D mode first last outdir     mode 0: vhat=0 (gives the clairvoyant value)  1: vhat = exact fair value (ideal penalty: every sample must equal V(x0))
//                                                 2: vhat = hindsight (clairvoyant) success probability from the position
// sample i uses a seed derived from (D,i), so runs are reproducible and resumable: finished samples are files outdir/i.txt; a sample is claimed by mkdir outdir/claim_i (so any number of workers share one pool)
#define main grid_main
#include "grid.cpp"
#undef main
#include <string>
#include <unordered_map>
#include <sys/stat.h>
#include <unistd.h>
static unordered_map<u128, float, KH> HM, EM;
static int MODE;
static int NBM[16];
// ---- clairvoyant feasibility of the empty cells with digit counts t[] ----
static int forb[16], tcnt[16], ord[16], nord; static int fmStamp = 0; static int fm[512][10];
static bool feas(int mask, int idx);
static bool pick(int allowed, int k, int chosen, int mask, int idx) {
  if (k == 0) return feas(mask & ~chosen, idx + 1);
  while (__builtin_popcount(allowed) >= k) { int c = __builtin_ctz(allowed); allowed &= allowed - 1; if (pick(allowed & ~NBM[c], k - 1, chosen | (1 << c), mask, idx)) return true; }
  return false; }
static bool feas(int mask, int idx) {
  if (idx == nord) return mask == 0; int v = ord[idx], k = tcnt[v]; int allowed = mask & ~forb[v]; if (__builtin_popcount(allowed) < k) return false;
  if (fm[mask][idx] == fmStamp) return false; bool r = pick(allowed, k, 0, mask, idx); if (!r) fm[mask][idx] = fmStamp; return r; }
static double fact[32]; static double Hsum; static int hm_e, hm_empty; static int cntv[16];
static void enumCounts(int v, int left, int cur, int nxt, double wnum) {   // wnum = prod 1/c_i!
  if (v > D) { if (left) return; for (int i = 1; i <= D; i++) tcnt[i] = cntv[i] + (i == cur) + (i == nxt);
    nord = 0; for (int i = 1; i <= D; i++) if (tcnt[i]) ord[nord++] = i; sort(ord, ord + nord, [](int a, int b) { return tcnt[a] > tcnt[b] || (tcnt[a] == tcnt[b] && a < b); });
    fmStamp++; if (feas(hm_empty, 0)) Hsum += wnum; return; }
  for (int c = 0; c <= left; c++) { cntv[v] = c; enumCounts(v + 1, left - c, cur, nxt, wnum / fact[c]); } cntv[v] = 0; }
static double hindsight(const int8_t* bf, int cur, int nxt) {
  u128 key = canonKey(bf, cur, nxt); auto it = HM.find(key); if (it != HM.end()) return it->second;
  int e = 0, em = 0; for (int c = 0; c < NC; c++) if (!bf[c]) { e++; em |= 1 << c; }
  for (int v = 0; v <= D; v++) forb[v] = 0; for (int c = 0; c < NC; c++) if (!bf[c]) for (int k = 0; k < NN[c]; k++) { int v = bf[NB[c][k]]; if (v >= 1 && v < FIN) forb[v] |= 1 << c; }
  double r;
  if (e == 1) { r = (forb[cur] & em) ? 0 : 1; }
  else { hm_empty = em; Hsum = 0; int m = e - 2; for (int i = 0; i < 16; i++) cntv[i] = 0; enumCounts(1, m, cur, nxt, 1.0); r = Hsum * fact[m] / pow((double)D, m); }
  HM[key] = (float)r; return r; }
static double vhat(const int8_t* bf, int cur, int nxt) { return MODE == 1 ? Vo(bf, cur, nxt) : hindsight(bf, cur, nxt); }
static double ehat(const int8_t* bf, int nxt) {   // E over the fresh digit
  u128 key = canonKey(bf, nxt, 0); auto it = EM.find(key); if (it != EM.end()) return it->second;
  double s = 0; for (int d = 1; d <= D; d++) s += vhat(bf, nxt, d); s /= D; EM[key] = (float)s; return s; }
// ---- pathwise (deterministic) dynamic program for one digit sequence ----
static int dseq[12]; static unordered_map<u64, float> WM;
static u64 enc(const int8_t* b) { u64 best = ~0ULL; for (int s = 0; s < 8; s++) { u64 a = 0; for (int i = 0; i < NC; i++) a |= (u64)b[TR[s][i]] << (4 * i); if (a < best) best = a; } return best; }
static double W(int8_t* b, int t) {
  if (t == NC + 1) return 1;
  u64 key = enc(b); auto it = WM.find(key); if (it != WM.end()) return it->second;
  double best = -1e18; bool dead = false; int d = dseq[t];
  for (int c = 0; c < NC; c++) if (!b[c]) { bool bad = false; for (int k = 0; k < NN[c]; k++) if (b[NB[c][k]] == d) bad = true; if (bad) { dead = true; continue; }
    b[c] = d; double z = 0;
    if (MODE != 0 && t <= NC - 2) { int8_t bf[16]; memcpy(bf, b, 16); fin(bf); z = vhat(bf, dseq[t + 1], dseq[t + 2]) - ehat(bf, dseq[t + 1]); }
    double val = W(b, t + 1) - z; b[c] = 0; if (val > best) best = val; }
  if (dead && best < 0) best = 0; if (dead && 0 > best) best = 0; WM[key] = (float)best; return best; }
static u64 sm(u64& s) { u64 z = (s += 0x9E3779B97F4A7C15ULL); z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL; z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL; return z ^ (z >> 31); }
int main(int argc, char** argv) {
  if (argc < 7) { fprintf(stderr, "usage: dualbound N D mode first last outdir\n"); return 1; }
  N = atoi(argv[1]); D = atoi(argv[2]); MODE = atoi(argv[3]); int i0 = atoi(argv[4]), i1 = atoi(argv[5]); string od = argv[6]; initGrid(); KEYCOLS = false;
  fact[0] = 1; for (int i = 1; i < 32; i++) fact[i] = fact[i - 1] * i; for (int c = 0; c < NC; c++) { NBM[c] = 0; for (int k = 0; k < NN[c]; k++) NBM[c] |= 1 << NB[c][k]; }
  tabInit(22); mkdir(od.c_str(), 0777); int done = 0; auto t0 = chrono::steady_clock::now();
  for (int i = i0; i <= i1; i++) {
    char fn[512]; snprintf(fn, sizeof fn, "%s/%d.txt", od.c_str(), i); if (access(fn, F_OK) == 0) continue;
    char cl[512]; snprintf(cl, sizeof cl, "%s/claim_%d", od.c_str(), i); if (mkdir(cl, 0777) != 0) continue;
    u64 s = (u64)i * 1000003ULL + (u64)D * 7919ULL + 12345; for (int t = 1; t <= NC; t++) dseq[t] = 1 + (int)(sm(s) % D);
    WM.clear(); int8_t b[16] = {0}; double w = W(b, 1);
    double ref = MODE == 1 ? Vo(b, dseq[1], dseq[2]) : -1;
    char tmp[512]; snprintf(tmp, sizeof tmp, "%s.tmp", fn); FILE* f = fopen(tmp, "w"); fprintf(f, "%d %.9f %.9f %zu\n", i, w, ref, WM.size()); fclose(f); rename(tmp, fn); rmdir(cl); done++;
    if (done <= 3 || done % 20 == 0) fprintf(stderr, "sample %d: %.6f (ref %.6f) boards %zu  [%d done, %.1fs, hind states %zu]\n", i, w, ref, WM.size(), done, chrono::duration<double>(chrono::steady_clock::now() - t0).count(), HM.size()); }
  return 0; }
