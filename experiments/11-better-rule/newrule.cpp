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


// ---------------- fitted middle-game rule (experiment 11) ----------------
// For 8..18 empties: choose the empty cell maximising  sum_k th[k]*(x[k]-mu[k])/sd[k]  over 29 cell features (see fit_rule.py FN list).  Weights are read from newrule_weights.txt.
static const int NFT=29;
struct Stage { int lo,hi; double th[NFT],mu[NFT],sd[NFT]; }; static vector<Stage> STAGES;
static void loadStages(const char* fn){ FILE* f=fopen(fn,"r"); if(!f){ fprintf(stderr,"cannot open %s\n",fn); exit(1);} Stage s; while(fscanf(f,"%d %d",&s.lo,&s.hi)==2){ for(int k=0;k<NFT;k++) fscanf(f,"%lf",&s.th[k]); for(int k=0;k<NFT;k++) fscanf(f,"%lf",&s.mu[k]); for(int k=0;k<NFT;k++) fscanf(f,"%lf",&s.sd[k]); STAGES.push_back(s);} fclose(f); }
static int orbitOf(int c){ int r=c/5,k=c%5; r=min(r,4-r); k=min(k,4-k); int a=min(r,k),b=max(r,k); if(a==0) return b; if(a==1) return b==1?3:4; return 5; }   // (0,0)=0 (0,1)=1 (0,2)=2 (1,1)=3 (1,2)=4 (2,2)=5
static int fitMove(const int8_t* b,int cur,int nxt,const Stage& S,double* bestMargin=nullptr){
  int e=emptyCount(b); int E[25],ne=0; for(int c=0;c<25;c++) if(!b[c]) E[ne++]=c;
  int gN[25]; for(int c=0;c<25;c++) gN[c]=b[c]?0:nxt*[&]{int n=0; for(int k=0;k<NN[c];k++) if(b[NB[c][k]]==nxt) n++; return n;}();
  int potc[25]; for(int c=0;c<25;c++){ int s=0; for(int k=0;k<NN[c];k++) s+=b[NB[c][k]]; potc[c]=s; }
  int gNall=0; for(int i=0;i<ne;i++) gNall=max(gNall,gN[E[i]]);
  double kk=1-pow(8.0/9.0,e-1); int nbCur=0; for(int c=0;c<25;c++) if(b[c]==cur) nbCur++;
  int best=-1; double bs=-1e18, second=-1e18;
  for(int i=0;i<ne;i++){ int c=E[i]; int emp=0,diff=0,pot=0,same=0,sn=0,cnt[10]={0};
    for(int k=0;k<NN[c];k++){ int v=b[NB[c][k]]; if(!v) emp++; else { pot+=v; cnt[v]++; if(v!=cur) diff++; if(v==cur) same++; if(v==nxt) sn++; } }
    bool adj[25]={0}; for(int k=0;k<NN[c];k++) adj[NB[c][k]]=1;
    int gNa=0,minp=1000; bool any=false;
    for(int j=0;j<ne;j++){ int c2=E[j]; if(c2==c) continue; any=true; gNa=max(gNa,gN[c2]+((cur==nxt&&adj[c2])?nxt:0)); minp=min(minp,potc[c2]+(adj[c2]?cur:0)); }
    if(!any){ gNa=0; minp=0; }
    int lost=0; for(int d=1;d<=9;d++) if(d!=cur) lost=max(lost,d*cnt[d]);
    int kd=(c/5==0||c/5==4)+(c%5==0||c%5==4);   // 2 corner, 1 edge, 0 inner
    // clusters of equal-to-cur digits that this placement would join
    bool mem[25]={0}; int ncl=0,csz=0; for(int k=0;k<NN[c];k++){ int j=NB[c][k]; if(b[j]!=cur||mem[j]) continue; ncl++; int st[25],sp=0; st[sp++]=j; mem[j]=1; while(sp){ int u=st[--sp]; csz++; for(int q=0;q<NN[u];q++){ int v=NB[u][q]; if(b[v]==cur&&!mem[v]){ mem[v]=1; st[sp++]=v; } } } }
    bool libm[25]={0}; int lib=0; for(int u=0;u<25;u++) if(mem[u]||u==c) for(int q=0;q<NN[u];q++){ int v=NB[u][q]; if(!b[v]&&v!=c&&!libm[v]){ libm[v]=1; lib++; } }
    int o=orbitOf(c);
    double x[NFT]={ (double)cur*same,(double)nxt*sn,(double)emp,(double)diff,(double)(kd==2),(double)(kd==1),(e-2)*pot/9.0,(double)(gNall-gNa),(double)minp,lost*kk,(double)same,(double)sn,
      (double)(o==1),(double)(o==2),(double)(o==3),(double)(o==4),(double)(o==5),(double)cur*emp,(double)cur*(kd==2),(double)cur*(kd==1),(double)nbCur*emp,(double)e*emp,(double)e*(kd==2),(double)e*(kd==1),
      (double)ncl,(double)lib,(double)csz,(double)cur*lib,(double)cur*ncl };
    double sc=0; for(int k=0;k<NFT;k++) sc+=S.th[k]*(x[k]-S.mu[k])/S.sd[k];
    if(sc>bs){ second=bs; bs=sc; best=c; } else if(sc>second) second=sc; }
  if(bestMargin) *bestMargin=bs-second; return best; }
static bool NEWON=true;
static int newMove2(const int8_t* b,int t,int d,int nx){ int e=25-t; if(NEWON) for(auto& S:STAGES) if(e>=S.lo&&e<=S.hi) return fitMove(b,d,nx,S); return newMove(b,t,d,nx); }

static int playGame(const int* seq,bool useNew){ int8_t b[25]={0}; int sc=0; for(int t=0;t<25;t++){ int d=seq[t],nx=t<24?seq[t+1]:0; int c=useNew?newMove2(b,t,d,nx):newMove(b,t,d,nx); sc+=gainAt(b,c,d); b[c]=d; } return sc; }
// usage: newrule play g0 g1      -> per game: "g oldRulesScore newRuleScore"      (sequence seed 5000000+g)
//        newrule test file       -> reads lines "e cur nxt board pythonPick margin" and prints C++ pick next to them
int main(int argc,char**argv){
  init(); initE(); { static const int X[26]={0,0,1,3,6,8,11,14,17,20,23,26,30,33,36,39,43,46,49,53,56,60,63,66,69,72}; for(int k=0;k<26;k++) EK[k]=X[k]; }
  loadP(PH,getenv("DP_PARAMS")?getenv("DP_PARAMS"):"p1.txt"); E0=7; E1=12; LO=9; HI=21;
  double w[8]={0.8922,-0.1050,-0.0508,-0.1727,-0.6620,-0.6982,-0.0481,-0.1213}; for(int i=0;i<8;i++) WN[i]=w[i];
  loadStages(getenv("DP_NEWRULE")?getenv("DP_NEWRULE"):"newrule_weights.txt");
  if(argc>=4&&!strcmp(argv[1],"play")){ int g0=atoi(argv[2]),g1=atoi(argv[3]); int seq[25]; for(int g=g0;g<g1;g++){ mkseq(5000000+g,seq); int a=playGame(seq,false),b=playGame(seq,true); printf("%d %d %d\n",g,a,b); } fflush(stdout); return 0; }
  if(argc>=3&&!strcmp(argv[1],"test")){ FILE* f=fopen(argv[2],"r"); int e,cur,nxt,py; double mg; char bs[64]; int bad=0,n=0,badNear=0; while(fscanf(f,"%d %d %d %s %d %lf",&e,&cur,&nxt,bs,&py,&mg)==6){ int8_t b[25]; for(int i=0;i<25;i++) b[i]=bs[i]=='.'?0:bs[i]-'0';
      const Stage* S=nullptr; for(auto& s:STAGES) if(e>=s.lo&&e<=s.hi) S=&s; int c=fitMove(b,cur,nxt,*S); n++; if(c!=py){ bad++; if(mg<1e-4) badNear++; } }
    printf("%d positions, %d differ from Python (%d of those are near-ties, margin<1e-4)\n",n,bad,badNear); return 0; }
  return 1; }
