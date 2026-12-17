#define NOMAIN
#include "sim.cpp"
#include <unordered_map>
// reuse Vopt from endgame by including its source minus main: quick copy
static void canon(int8_t* b) { bool adj[25] = {0}; for (int c = 0; c < 25; c++) if (!b[c]) for (int k = 0; k < NN[c]; k++) adj[NB[c][k]] = true; for (int c = 0; c < 25; c++) if (b[c] && !adj[c]) b[c] = 10; }
static unordered_map<uint64_t, double> memo;
static uint64_t hkey(const int8_t* b, int cur, int nxt) { uint64_t h = 1469598103934665603ULL; for (int c = 0; c < 25; c++) { h ^= (uint64_t)(b[c] + 1); h *= 1099511628211ULL; } h ^= cur * 131 + nxt * 17 + 7; h *= 1099511628211ULL; h ^= h >> 29; h *= 0x9E3779B97F4A7C15ULL; return h ^ (h >> 32); }
static int emptyCount(const int8_t* b) { int e = 0; for (int c = 0; c < 25; c++) e += !b[c]; return e; }
double Vopt(const int8_t* b, int cur, int nxt, double* Q = nullptr) {
  int e = emptyCount(b); uint64_t key = 0;
  if (!Q) { key = hkey(b, cur, nxt); auto it = memo.find(key); if (it != memo.end()) return it->second; }
  double best = -1e18; if (Q) for (int c = 0; c < 25; c++) Q[c] = -1e9;
  for (int c = 0; c < 25; c++) if (!b[c]) { double v = gainAt(b, c, cur);
    if (e > 1) { int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; canon(b2);
      if (e == 2) v += Vopt(b2, nxt, 0); else { double s = 0; for (int x = 1; x <= 9; x++) s += Vopt(b2, nxt, x); v += s / 9; } }
    if (Q) Q[c] = v; best = max(best, v); }
  if (!Q) memo[key] = best; return best; }
int main() {
  init();
  int pat[7] = {1, 2, 3, 4, 5, 7, 8}; int8_t b[25];
  for (int c = 0; c < 25; c++) b[c] = pat[(c * 3 + c / 5) % 7];
  b[6]=6; b[7]=6; b[8]=9; b[11]=9; b[13]=9; b[12]=0; b[16]=b[17]=b[18]=0;
  for (int r = 0; r < 5; r++) { for (int c = 0; c < 5; c++) printf("%c ", b[r * 5 + c] ? '0' + b[r * 5 + c] : '.'); printf("\n"); }
  const char* nm[25]; int center = 12;
  for (int nxt = 1; nxt <= 9; nxt++) { double Q[25]; double V = Vopt(b, 6, nxt, Q);
    int bc = 0; for (int c = 0; c < 25; c++) if (Q[c] > Q[bc]) bc = c;
    printf("cur=6 next=%d: gain at centre %d | Q(centre)=%.2f  best cell (%d,%d) Q=%.2f  -> %s\n", nxt, gainAt(b, center, 6), Q[center], bc / 5, bc % 5, Q[bc], bc == center ? "USE centre" : "BLOCK/avoid centre"); }
}
