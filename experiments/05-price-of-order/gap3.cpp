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






// ---------------- lean exact solver ----------------
// U(b,x): expected final score from board b (canonical) when x is the digit to be placed next and the digit after is still unseen.
// V(b,d,x) = max_c [ gain(c,d) + U(b+c=d, x) ]   (x = the visible next digit)
struct LeanTable { vector<uint64_t> K; vector<float> V; size_t n=0, mask=0;
  void init(int lg){ K.assign((size_t)1<<lg,0); V.assign((size_t)1<<lg,0); mask=((size_t)1<<lg)-1; n=0; }
  void clear(){ fill(K.begin(),K.end(),0); n=0; }
  static inline uint64_t mix(uint64_t z){ z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL; z=(z^(z>>27))*0x94d049bb133111ebULL; return z^(z>>31); }
  bool find(uint64_t k,float& v){ size_t i=(k*0x9E3779B97F4A7C15ULL>>20)&mask; while(K[i]){ if(K[i]==k){ v=V[i]; return true; } i=(i+1)&mask; } return false; }
  void put(uint64_t k,float v){ if(n*10>(mask+1)*7) grow(); size_t i=(k*0x9E3779B97F4A7C15ULL>>20)&mask; while(K[i]){ if(K[i]==k){ V[i]=v; return; } i=(i+1)&mask; } K[i]=k; V[i]=v; n++; }
  void grow(){ vector<uint64_t> k2; vector<float> v2; k2.swap(K); v2.swap(V); size_t m=(mask+1)*2; K.assign(m,0); V.assign(m,0); mask=m-1; n=0; for(size_t i=0;i<k2.size();i++) if(k2[i]){ size_t j=(k2[i]*0x9E3779B97F4A7C15ULL>>20)&mask; while(K[j]) j=(j+1)&mask; K[j]=k2[i]; V[j]=v2[i]; n++; } }
};
static LeanTable LT;
static int MEMO_MIN_E = 3;   // boards with fewer empties than this are recomputed, not stored
static inline void canonL(int8_t* b){ for(int c=0;c<25;c++) if(b[c]&&b[c]!=10){ bool a=false; for(int k=0;k<NN[c];k++) if(!b[NB[c][k]]){a=true;break;} if(!a) b[c]=10; } }
static inline uint64_t keyL(const int8_t* b,int x){ uint64_t lo=0,hi=0; for(int c=0;c<16;c++) lo=lo*11+b[c]; for(int c=16;c<25;c++) hi=hi*11+b[c]; return LeanTable::mix(lo*0x9E3779B97F4A7C15ULL ^ LeanTable::mix(hi*16+x)) | 1; }
static double Ul(const int8_t* b,int e,int x){
  if(e==1){ for(int c=0;c<25;c++) if(!b[c]) return gainAt(b,c,x); }
  uint64_t k=0; float v;
  if(e>=MEMO_MIN_E){ k=keyL(b,x); if(LT.find(k,v)) return v; }
  int8_t ch[25][25]; int cells[25],nc=0; int g[25];
  for(int c=0;c<25;c++) if(!b[c]){ cells[nc]=c; g[nc]=gainAt(b,c,x); memcpy(ch[nc],b,25); ch[nc][c]=x; canonL(ch[nc]); nc++; }
  double tot=0;
  for(int y=1;y<=9;y++){ double best=-1e18; for(int i=0;i<nc;i++){ double w=g[i]+Ul(ch[i],e-1,y); if(w>best) best=w; } tot+=best; }
  double r=tot/9; if(e>=MEMO_MIN_E) LT.put(k,(float)r); return r; }
// root: Q for each empty cell, given current digit d and visible next digit x
static void QL(const int8_t* b,int d,int x,double* Q){ int e=emptyCount(b); for(int c=0;c<25;c++) Q[c]=-1e9;
  for(int c=0;c<25;c++) if(!b[c]){ double v=gainAt(b,c,d); if(e>1){ int8_t b2[25]; memcpy(b2,b,25); b2[c]=d; canonL(b2); v+=Ul(b2,e-1,x); } Q[c]=v; } }

static int SEQ[25];
#include <chrono>
static int hindRec(int8_t* b,const int* f,int i,int e){ if(i==e) return 0; int best=-1; for(int c=0;c<25;c++) if(!b[c]){ int g=gainAt(b,c,f[i]); b[c]=f[i]; int v=g+hindRec(b,f,i+1,e); b[c]=0; if(v>best) best=v; } return best; }
#include <array>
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

static int SEQ2[25];
int main(int argc,char**argv){
  init(); initE(); loadP(PH,getenv("DP_PARAMS")?getenv("DP_PARAMS"):"p1.txt"); E0=7;E1=12;LO=9;HI=21;
  double w[8]={0.8922,-0.1050,-0.0508,-0.1727,-0.6620,-0.6982,-0.0481,-0.1213}; for(int i=0;i<8;i++) WN[i]=w[i];
  int e=atoi(argv[1]), g0=atoi(argv[2]), g1=atoi(argv[3]), F=atoi(argv[4]); LT.init(20);
  for(int g=g0;g<g1;g++){
    mkseq(6000000+g,SEQ2); int t0=25-e; int cur=SEQ2[t0], nxt=SEQ2[t0+1];
    rs=0x9E3779B97F4A7C15ULL*(g+1)+e*7919ULL+13; for(int i=0;i<6;i++) rnd();
    int8_t bR[25]={0}, bA[25]={0}; int sofR=0, sofA=0;
    for(int t=0;t<t0;t++){ int d=SEQ2[t],nx=SEQ2[t+1];
      int c=newMove(bR,t,d,nx); sofR+=gainAt(bR,c,d); bR[c]=d;
      int c2=searchMove(bA,t,d,nx); sofA+=gainAt(bA,c2,d); bA[c2]=d; }
    // identical futures for both boards
    vector<array<int,26>> FU(F); for(int r=0;r<F;r++){ FU[r][0]=cur; FU[r][1]=nxt; for(int i=2;i<e;i++) FU[r][i]=rdig(); FU[r][e]=0; }
    double price[2], Vst[2]; int8_t* bd[2]={bR,bA};
    for(int k=0;k<2;k++){
      LT.clear(); double Q0[25]; QL(bd[k],cur,nxt,Q0); double V=-1e18; for(int c=0;c<25;c++) if(!bd[k][c]) V=max(V,Q0[c]); Vst[k]=V;
      double sH=0; for(int r=0;r<F;r++){ int8_t b[25]; memcpy(b,bd[k],25); sH+=hindRec(b,FU[r].data(),0,e); }
      price[k]=sH/F-V; }
    printf("%d %d %.4f %.4f %d %d %.4f %.4f\n",e,g,price[0],price[1],sofR,sofA,Vst[0],Vst[1]); fflush(stdout); } }
