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



static int SEQ[25];
static int exactMove(const int8_t* b,int cur,int nxt){ memo.clear(); int8_t bc[25]; memcpy(bc,b,25); double Q[25]; Vopt(bc,cur,nxt,Q); int best=-1; double bq=-1e18; for(int c=0;c<25;c++) if(!b[c]&&Q[c]>bq+1e-12){bq=Q[c];best=c;} return best; }
// all remaining digits known: exhaustive best placement
static int enumBestVal; 
static int enumRec(int8_t* b,int t){ if(t==25) return 0; int best=-1; for(int c=0;c<25;c++) if(!b[c]){ int g=gainAt(b,c,SEQ[t]); b[c]=SEQ[t]; int v=g+enumRec(b,t+1); b[c]=0; if(v>best) best=v; } return best; }
static int enumMove(int8_t* b,int t){ int bc=-1,bv=-1; for(int c=0;c<25;c++) if(!b[c]){ int g=gainAt(b,c,SEQ[t]); b[c]=SEQ[t]; int v=g+enumRec(b,t+1); b[c]=0; if(v>bv){bv=v;bc=c;} } return bc; }
// rollouts with the first k digits (from t) fixed to their true values
static int searchK(const int8_t* b,int t,int k){
  int e=25-t, cur=SEQ[t]; int cand[25],nc=0; for(int c=0;c<25;c++) if(!b[c]) cand[nc++]=c;
  int known=min(k,e); int firstUnknown=t+known; // indices >= firstUnknown are random
  bool det=(firstUnknown>=25);
  bool strat=e<=12 && (25-firstUnknown)>=2; int batch=det?1:(strat?162:150); int maxN=det?1:20000/batch*batch;
  vector<double> S(nc,0.0); vector<int16_t> V((size_t)nc*maxN); vector<char> alive(nc,1); vector<int> al(nc); for(int j=0;j<nc;j++) al[j]=j;
  int fut[26]; int n=0;
  while(n<maxN){ int lim=min(maxN,n+batch);
    for(;n<lim;n++){ for(int i=t;i<firstUnknown;i++) fut[i]=SEQ[i]; for(int i=firstUnknown;i<25;i++) fut[i]=rdig(); if(strat){ int s=n%81; fut[firstUnknown]=1+s%9; fut[firstUnknown+1]=1+s/9; } 
      for(int j:al){ int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,cand[j],cur); bb[cand[j]]=cur;
        for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=newMove(bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; }
        V[(size_t)j*maxN+n]=tot; S[j]+=tot; } }
    if(n>=300&&al.size()>1){ int L=al[0]; for(int j:al) if(S[j]>S[L]) L=j; vector<int> nx;
      for(int j:al){ if(j==L){nx.push_back(j);continue;} double s1=0,s2=0; for(int i=0;i<n;i++){ double d=V[(size_t)L*maxN+i]-V[(size_t)j*maxN+i]; s1+=d; s2+=d*d; }
        double m=s1/n, se=sqrt(max(s2/n-m*m,1e-12)/n); if(m>4*se&&m>0.25) alive[j]=0; else nx.push_back(j); }
      al=nx; }
    if(al.size()==1) break; }
  int L=al[0]; for(int j:al) if(S[j]>S[L]) L=j; return cand[L]; }
int main(int argc,char**argv){
  init(); initE(); loadP(PH,getenv("DP_PARAMS")?getenv("DP_PARAMS"):"p1.txt"); E0=7;E1=12;LO=9;HI=21;
  double w[8]={0.8922,-0.1050,-0.0508,-0.1727,-0.6620,-0.6982,-0.0481,-0.1213}; for(int i=0;i<8;i++) WN[i]=w[i];
  int k=atoi(argv[1]), g0=atoi(argv[2]), g1=atoi(argv[3]), st=argc>4?atoi(argv[4]):1;
  for(int g=g0;g<g1;g+=st){ mkseq(5000000+g,SEQ); int8_t b[25]={0}; int sc=0;
    for(int t=0;t<25;t++){ int e=25-t, d=SEQ[t], nx=t<24?SEQ[t+1]:0; int c;
      if(e==1) c=newMove(b,t,d,nx);
      else if(e<=k && e<=9) c=enumMove(b,t);
      else if(e<=7) c=exactMove(b,d,nx);
      else c=searchK(b,t,k);
      sc+=gainAt(b,c,d); b[c]=d; }
    printf("%d %d %d\n",k,g,sc); fflush(stdout); } }
