#include <array>
#define NOMAIN4
#include "midplay.cpp"
static double W4b[NF] = {-0.120, 0.306, 0, 0, 0, -0.176, 0.791, 0, 0, 0};
int main(int argc,char**argv){
  init(); initE(); loadP(PH,"p1.txt"); rs=88172645463325252ULL;
  int8_t b[25]; for(int i=0;i<25;i++) b[i]=argv[1][i]=='.'?0:argv[1][i]-'0';
  int cur=atoi(argv[2]), nxt=atoi(argv[3]); int A=atoi(argv[4]), B=atoi(argv[5]); int M=atoi(argv[6]);
  int t=0; for(int c=0;c<25;c++) t+=b[c]!=0; int e=25-t; int K=min(3,e-2); // number of unknown digits we can stratify
  int S=1; for(int i=0;i<K;i++) S*=9;
  vector<double> D(S*M); int fut[25];
  auto play=[&](int c0)->int{ int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,c0,cur); bb[c0]=cur; for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=compMove(W4b,bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; } return tot; };
  for(int s=0;s<S;s++){ int x=s; int dig[3]; for(int i=0;i<K;i++){ dig[i]=x%9+1; x/=9; }
    for(int m=0;m<M;m++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); fut[t]=cur; fut[t+1]=nxt; for(int i=0;i<K;i++) fut[t+2+i]=dig[i];
      D[s*M+m]=play(A)-play(B); } }
  double mean=0; for(double v:D) mean+=v; mean/=D.size(); double var=0; for(double v:D) var+=(v-mean)*(v-mean); var/=D.size();
  // strata index s = d0 + 9*d1 + 81*d2 (digits in order of arrival: d0 first)
  auto share=[&](int depth){ int G=1; for(int i=0;i<depth;i++) G*=9; vector<double> sm(G,0); vector<int> sc(G,0);
    for(int s=0;s<S;s++){ int g=s%G; for(int m=0;m<M;m++){ sm[g]+=D[s*M+m]; sc[g]++; } }
    double bv=0; for(int g=0;g<G;g++){ double mu=sm[g]/sc[g]; bv+=sc[g]*(mu-mean)*(mu-mean); } bv/=D.size(); return bv/var; };
  printf("e=%d K=%d  mean diff %+.3f  sd of per-future diff %.2f | variance share explained by first 1 digit %.1f%%, 2 digits %.1f%%, 3 digits %.1f%%\n", e,K,mean,sqrt(var),100*share(1),K>=2?100*share(2):0.0,K>=3?100*share(3):0.0);
}
