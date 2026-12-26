#pragma once
// Hindsight feasibility: can the remaining digits (known in advance) be placed in the empty cells with no equal adjacent pair (also against digits already on the board)?  Group-by-digit search with failure memo.
#include <unordered_set>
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
static void initHind() { for (int c = 0; c < 25; c++) { ADJM[c] = 0; for (int j = 0; j < NN[c]; j++) ADJM[c] |= 1ULL << NB[c][j]; ADJM[c] |= 1ULL << c; } }
