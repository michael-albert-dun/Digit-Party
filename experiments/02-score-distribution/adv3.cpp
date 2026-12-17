#include <array>
#define NOMAIN4
#include "midplay.cpp"
static double W4b[NF] = {-0.120, 0.306, 0, 0, 0, -0.176, 0.791, 0, 0, 0};
static double WN[8]; static int E0 = 7, E1 = 8;   // weights: gain,gainN,pot_e,emp,diff,nextLoss,minPotAfter,lostOtherK
static int newRule(const int8_t* b, int cur, int nxt) {
  int e = emptyCount(b); int E[25], ne = 0; for (int c = 0; c < 25; c++) if (!b[c]) E[ne++] = c;
  int gN[25]; for (int c = 0; c < 25; c++) gN[c] = b[c] ? 0 : gainAt(b, c, nxt);
  int potc[25]; for (int c = 0; c < 25; c++) { int s = 0; for (int k = 0; k < NN[c]; k++) s += b[NB[c][k]]; potc[c] = s; }
  int gNall = 0; for (int i = 0; i < ne; i++) gNall = max(gNall, gN[E[i]]);
  double kk = 1 - pow(8.0 / 9.0, e - 1); int best = -1; double bs = -1e18;
  for (int i = 0; i < ne; i++) { int c = E[i]; int emp = 0, diff = 0, pot = 0, cnt[10] = {0};
    for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (!v) emp++; else { pot += v; cnt[v]++; if (v != cur) diff++; } }
    bool adj[25] = {0}; for (int k = 0; k < NN[c]; k++) adj[NB[c][k]] = 1;
    int gNa = 0, minp = 1000; bool any = false;
    for (int j = 0; j < ne; j++) { int c2 = E[j]; if (c2 == c) continue; any = true; gNa = max(gNa, gN[c2] + ((cur == nxt && adj[c2]) ? nxt : 0)); minp = min(minp, potc[c2] + (adj[c2] ? cur : 0)); }
    if (!any) { gNa = 0; minp = 0; }
    int lost = 0; for (int d = 1; d <= 9; d++) if (d != cur) lost = max(lost, d * cnt[d]);
    double s = WN[0] * gainAt(b, c, cur) + WN[1] * gainAt(b, c, nxt) + WN[2] * (e - 2) * pot / 9.0 + WN[3] * emp + WN[4] * diff + WN[5] * (gNall - gNa) + WN[6] * minp + WN[7] * lost * kk;
    if (s > bs + 1e-12) { bs = s; best = c; } }
  return best;
}
static int newMove(const int8_t* b, int t, int d, int nx) { int e = 25 - t; if (e >= E0 && e <= E1) return newRule(b, d, nx); return compMove(W4b, b, t, d, nx); }

static int exactMove(const int8_t* b,int cur,int nxt){ memo.clear(); int8_t bc[25]; memcpy(bc,b,25); double Q[25]; Vopt(bc,cur,nxt,Q); int best=-1; double bq=-1e18; for(int c=0;c<25;c++) if(!b[c]&&Q[c]>bq+1e-12){bq=Q[c];best=c;} return best; }
static long long TOTN=0, TOTR=0;
static int searchMove(const int8_t* b,int t,int cur,int nxt){
  int e=25-t; int cand[25],nc=0; for(int c=0;c<25;c++) if(!b[c]) cand[nc++]=c;
  bool strat=e<=12; int batch=strat?162:150; int maxN=20000/batch*batch;
  vector<double> S(nc,0.0); vector<int16_t> V((size_t)nc*maxN); vector<char> alive(nc,1); vector<int> al(nc); for(int k=0;k<nc;k++) al[k]=k;
  int fut[25]; int n=0;
  while(n<maxN){ int lim=min(maxN,n+batch);
    for(;n<lim;n++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); if(strat){ int s=n%81; fut[t+2]=1+s%9; fut[t+3]=1+s/9; } fut[t]=cur; fut[t+1]=nxt;
      for(int k:al){ int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,cand[k],cur); bb[cand[k]]=cur;
        for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=newMove(bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; }
        V[(size_t)k*maxN+n]=tot; S[k]+=tot; TOTR++; } }
    if(n>=300&&al.size()>1){ int L=al[0]; for(int k:al) if(S[k]>S[L]) L=k; vector<int> nx;
      for(int k:al){ if(k==L){nx.push_back(k);continue;} double s1=0,s2=0; for(int i=0;i<n;i++){ double d=V[(size_t)L*maxN+i]-V[(size_t)k*maxN+i]; s1+=d; s2+=d*d; }
        double m=s1/n, se=sqrt(max(s2/n-m*m,1e-12)/n); if(m>4*se&&m>0.25) alive[k]=0; else nx.push_back(k); }
      al=nx; }
    if(al.size()==1) break; }
  int L=al[0]; for(int k:al) if(S[k]>S[L]) L=k; TOTN++; return cand[L]; }
int main(int argc,char**argv){
  init(); initE(); { static const int X[26]={0,0,1,3,6,8,11,14,17,20,23,26,30,33,36,39,43,46,49,53,56,60,63,66,69,72}; for(int k=0;k<26;k++) EK[k]=X[k]; } loadP(PH,getenv("DP_PARAMS")?getenv("DP_PARAMS"):"p1.txt"); int g0=atoi(argv[1]), g1=atoi(argv[2]), st=argc>3?atoi(argv[3]):1; bool naiveOnly=argc>4; E0=7; E1=12; LO=9; HI=21;
  double w[8]={0.8922,-0.1050,-0.0508,-0.1727,-0.6620,-0.6982,-0.0481,-0.1213}; for(int i=0;i<8;i++) WN[i]=w[i];
  int seq[25];
  for(int g=g0;g<g1;g+=st){ mkseq(5000000+g,seq); if(naiveOnly){ printf("%d %d\n",g,naiveOpt(seq)); continue; } int8_t a[25]={0}, b[25]={0}; int sa=0, sb=0;
    for(int t=0;t<25;t++){ int d=seq[t], nx=t<24?seq[t+1]:0; int e=25-t;
      int m0=newMove(a,t,d,nx); sa+=gainAt(a,m0,d); a[m0]=d;
      int m1; if(e==1) m1=newMove(b,t,d,nx); else if(e<=7) m1=exactMove(b,d,nx); else m1=searchMove(b,t,d,nx);
      sb+=gainAt(b,m1,d); b[m1]=d; }
    printf("%d %d %d %d\n",g,naiveOpt(seq),sa,sb); fflush(stdout); } }
