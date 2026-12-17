#include <array>
#include <string>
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

// Rollout comparison of two candidate cells at the same position (paired futures): returns mean(adv)-mean(rules), se
static void evalPair(const int8_t* b,int t,int cur,int nxt,int cA,int cB,int F,double* mean,double* se,double* mA,double* mB){
  double s1=0,s2=0,sa=0,sb=0; int fut[25];
  for(int n=0;n<F;n++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); fut[t]=cur; fut[t+1]=nxt; int tot2[2];
    for(int w=0;w<2;w++){ int8_t bb[25]; memcpy(bb,b,25); int c0=w?cB:cA; int tot=gainAt(bb,c0,cur); bb[c0]=cur;
      for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=newMove(bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; } tot2[w]=tot; }
    double d=tot2[0]-tot2[1]; s1+=d; s2+=d*d; sa+=tot2[0]; sb+=tot2[1]; }
  double m=s1/F; *mean=m; *se=sqrt(max(s2/F-m*m,1e-12)/F); *mA=sa/F; *mB=sb/F; }
static void exactQ(const int8_t* b,int cur,int nxt,double* Q){ memo.clear(); int8_t bc[25]; memcpy(bc,b,25); Vopt(bc,cur,nxt,Q); }
static bool symEquiv(const int8_t* b,int d,int c1,int c2){ int8_t x[25],y[25]; memcpy(x,b,25); memcpy(y,b,25); x[c1]=d; y[c2]=d;
  for(int t=0;t<8;t++){ bool ok=true; for(int i=0;i<25&&ok;i++){ int r=i/5,c=i%5,a=(t&4)?c:r,bb=(t&4)?r:c; int rr=(t&1)?4-a:a, cc=(t&2)?4-bb:bb; if(x[i]!=y[rr*5+cc]) ok=false; } if(ok) return true; } return false; }
// usage: disagree id1 id2 ...   Plays the full advisor's game (sequence seed 5000000+id).  At EVERY move logs the position; where the rules (same board, same
// digits) would pick a different, non-mirror-image cell, it also evaluates advisor-cell minus rules-cell with paired rollouts (exact at <= 7 empties).
// Lines:  A id move empties cur nxt cell board          agreement (control)
//         D id move empties cur nxt rulesCell advCell est se method board      disagreement ; est = advisor-cell value minus rules-cell value, rules play on
//         G id numDisagreements finalScore
// board = 25 characters, row by row, '.' for empty, digit otherwise, BEFORE the move.
int main(int argc,char**argv){
  init(); initE(); { static const int X[26]={0,0,1,3,6,8,11,14,17,20,23,26,30,33,36,39,43,46,49,53,56,60,63,66,69,72}; for(int k=0;k<26;k++) EK[k]=X[k]; }
  loadP(PH,getenv("DP_PARAMS")?getenv("DP_PARAMS"):"p1.txt"); E0=7; E1=12; LO=9; HI=21;
  double w[8]={0.8922,-0.1050,-0.0508,-0.1727,-0.6620,-0.6982,-0.0481,-0.1213}; for(int i=0;i<8;i++) WN[i]=w[i];
  int F=4000; if(getenv("REPLAY_F")) F=atoi(getenv("REPLAY_F"));
  int seq[25];
  for(int ai=1;ai<argc;ai++){ int g=atoi(argv[ai]); mkseq(5000000+g,seq); int8_t b[25]={0}; int nd=0, score=0; std::string buf;
    for(int t=0;t<25;t++){ int d=seq[t], nx=t<24?seq[t+1]:0; int e=25-t;
      char bs[26]; for(int i=0;i<25;i++) bs[i]=b[i]?('0'+b[i]):'.'; bs[25]=0;
      int m0=newMove(b,t,d,nx); int m1; if(e==1) m1=m0; else if(e<=7) m1=exactMove(b,d,nx); else m1=searchMove(b,t,d,nx);
      if(m0!=m1 && !symEquiv(b,d,m0,m1)){ nd++; double mean=0,se=0,mA=0,mB=0; const char* how="rollout";
        if(e<=7){ double Q[25]; exactQ(b,d,nx,Q); mean=Q[m1]-Q[m0]; how="exact"; }
        else evalPair(b,t,d,nx,m1,m0,F,&mean,&se,&mA,&mB);
        char line[200]; snprintf(line,200,"D %d %d %d %d %d %d %d %.3f %.3f %s %s\n",g,t+1,e,d,nx,m0,m1,mean,se,how,bs); buf+=line; }
      else { char line[100]; snprintf(line,100,"A %d %d %d %d %d %d %s\n",g,t+1,e,d,nx,m1,bs); buf+=line; }
      score+=gainAt(b,m1,d); b[m1]=d; }
    printf("%sG %d %d %d\n",buf.c_str(),g,nd,score); fflush(stdout); } }
