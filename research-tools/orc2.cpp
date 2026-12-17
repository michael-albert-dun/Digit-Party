#include <array>
#define NOMAIN4
#include "midplay.cpp"
static double W4b[NF] = {-0.120, 0.306, 0, 0, 0, -0.176, 0.791, 0, 0, 0};
static int NF_ROLL = 800; static int EX = 6;
// choose a move: policy kinds: 0 composite, 1 composite+mid rule, 2 exact endgame (<=7) else p1 composite, 3 full one-step oracle
static int exactMove(const int8_t* b,int cur,int nxt){ memo.clear(); int8_t bc[25]; memcpy(bc,b,25); double Q[25]; Vopt(bc,cur,nxt,Q); int best=-1; double bq=-1e18; for(int c=0;c<25;c++) if(!b[c]&&Q[c]>bq+1e-12){bq=Q[c];best=c;} return best; }
static int oracleMove(const int8_t* b,int t,int cur,int nxt){
  int cand[25],nc=0; for(int c=0;c<25;c++) if(!b[c]) cand[nc++]=c; vector<double> S(nc,0.0); int fut[25];
  for(int r=0;r<NF_ROLL;r++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); fut[t]=cur; fut[t+1]=nxt;
    for(int k=0;k<nc;k++){ int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,cand[k],cur); bb[cand[k]]=cur;
      for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=compMove(nullptr,bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; } S[k]+=tot; } }
  int best=0; for(int k=1;k<nc;k++) if(S[k]>S[best]) best=k; return cand[best]; }
static int M1=1,M2=0;
static int play(int kind,const int* seq){ int8_t b[25]={0}; int sc=0;
  for(int t=0;t<25;t++){ int d=seq[t],nx=t<24?seq[t+1]:0; int e=25-t; int c;
    if(kind==0) c=compMove(nullptr,b,t,d,nx);
    else if(kind==1) c=compMove(W4b,b,t,d,nx);
    else if(kind==4){ if(t+1>=M1&&t+1<=M2) c=oracleMove(b,t,d,nx); else c=compMove(W4b,b,t,d,nx); }
    else if(kind==2){ if(e<=EX) c=exactMove(b,d,nx); else c=hpolicy(PH,b,d,nx); }
    else { if(e<=EX) c=exactMove(b,d,nx); else c=oracleMove(b,t,d,nx); }
    sc+=gainAt(b,c,d); b[c]=d; } return sc; }
int main(int argc,char**argv){
  init(); initE(); loadP(PH,"p1.txt"); int g0=atoi(argv[1]), g1=atoi(argv[2]); NF_ROLL=atoi(argv[3]); M1=atoi(argv[4]); M2=atoi(argv[5]);
  double D=0,D2=0,S1=0,S4=0; int n=0; int seq[25];
  for(int g=g0;g<g1;g++){ mkseq(5000000+g,seq); uint64_t sv=rs; double a=play(1,seq); rs=sv; double b=play(4,seq); rs=sv; double df=b-a; D+=df; D2+=df*df; S1+=a; S4+=b; n++; }
  printf("%d %.6f %.6f %.6f %.6f\n",n,S1,S4,D,D2);
}
