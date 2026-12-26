// Cost of the "hindsight" survival probability of a position: P(random remaining digits can all be placed with no equal adjacent pair), by sampling futures and a feasibility search.
#include <chrono>
#include <unordered_set>
#define NOMAIN_SURV
#include "survival_advisor.cpp"
static uint64_t ADJM[25]; static uint32_t SAFE[10]; static long long NODEC; static long long CAP = 200000;
static unordered_set<unsigned long long> FAILS;
static int ordr[10], cntv[10], K;
static bool pick(uint32_t avail, int need, uint32_t chosen, int idx, uint32_t M, int i);
static bool rec(uint32_t M, int i) {
  if (i == K) return M == 0;
  unsigned long long key = ((unsigned long long)M << 5) | i; if (FAILS.count(key)) return false;
  if (++NODEC > CAP) return false;
  int d = ordr[i], c = cntv[d]; uint32_t avail = M & SAFE[d];
  if (__builtin_popcount(avail) < c) { FAILS.insert(key); return false; }
  bool ok = pick(avail, c, 0, 0, M, i); if (!ok && NODEC <= CAP) FAILS.insert(key); return ok;
}
// choose `need` mutually non-adjacent cells from avail (cells > idx), then recurse
static bool pick(uint32_t avail, int need, uint32_t chosen, int idx, uint32_t M, int i) {
  if (need == 0) return rec(M & ~chosen, i + 1);
  if (__builtin_popcount(avail >> idx) < need) return false;
  for (int c = idx; c < 25; c++) if (avail >> c & 1) { if (pick(avail & ~(uint32_t)ADJM[c], need - 1, chosen | (1u << c), c + 1, M, i)) return true; if (NODEC > CAP) return false; }
  return false;
}
static bool feasible(const int8_t* b, const int* digits, int k) {
  for (int d = 1; d <= 9; d++) { cntv[d] = 0; SAFE[d] = 0; } uint32_t M = 0;
  for (int c = 0; c < 25; c++) if (!b[c]) M |= 1u << c;
  for (int c = 0; c < 25; c++) if (!b[c]) for (int d = 1; d <= 9; d++) { bool ok = true; for (int j = 0; j < NN[c]; j++) if (b[NB[c][j]] == d) ok = false; if (ok) SAFE[d] |= 1u << c; }
  for (int i = 0; i < k; i++) cntv[digits[i]]++;
  K = 0; for (int d = 1; d <= 9; d++) if (cntv[d]) ordr[K++] = d;
  sort(ordr, ordr + K, [](int x, int y) { return cntv[x] != cntv[y] ? cntv[x] > cntv[y] : __builtin_popcount(SAFE[x]) < __builtin_popcount(SAFE[y]); });
  FAILS.clear(); NODEC = 0; return rec(M, 0);
}
static double now() { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); }
int main(int argc, char** argv) {
  setenv("ANTI_PARAMS", "best_zero.txt", 0); init(); initE(); initAdj(); loadParams();
  for (int c = 0; c < 25; c++) { ADJM[c] = 0; for (int j = 0; j < NN[c]; j++) ADJM[c] |= 1ULL << NB[c][j]; ADJM[c] |= 1ULL << c; }
  int npos = atoi(argv[1]), ns = atoi(argv[2]); uint64_t T = 99; auto rr = [&]() { T ^= T << 13; T ^= T >> 7; T ^= T << 17; return T; };
  printf("empties  mean P(hindsight survival)  us per sample  capped samples\n");
  for (int e : {24, 20, 16, 14, 12, 10, 8, 6}) { double tp = 0, tt = 0; long long capped = 0, tot = 0; int got = 0;
    for (int p = 0; p < npos; p++) { int8_t b[25]; int seq[25];
      for (;;) { for (int i = 0; i < 25; i++) seq[i] = 1 + rr() % 9; memset(b, 0, 25); bool ok = true; for (int i = 0; i < 25 - e && ok; i++) { int c = antiMove(PAR, b, seq[i], seq[i + 1]); if (gainAt(b, c, seq[i]) > 0) ok = false; b[c] = seq[i]; } if (ok) break; }
      int fd[25], succ = 0; double t0 = now();
      for (int s = 0; s < ns; s++) { for (int i = 0; i < e; i++) fd[i] = 1 + rr() % 9; succ += feasible(b, fd, e); capped += NODEC > CAP; tot++; }
      tt += now() - t0; tp += (double)succ / ns; got++; }
    printf("  %2d      %.4f                    %8.1f       %lld / %lld\n", e, tp / got, 1e6 * tt / (got * ns), capped, tot); fflush(stdout); }
}
