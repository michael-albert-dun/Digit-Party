#include <array>
#define NOMAIN4
#include "midplay.cpp"
int main(int argc,char**argv){
  init(); initE(); loadP(PH,"p1.txt"); rs=88172645463325252ULL;
  int8_t b[25]; for(int i=0;i<25;i++) b[i]=argv[1][i]=='.'?0:argv[1][i]-'0';
  int cur=atoi(argv[2]), nxt=atoi(argv[3]); int N=atoi(argv[4]);
  vector<int> cs; for(int i=5;i<argc;i++) cs.push_back(atoi(argv[i])); // cell indices
  int t=0; for(int c=0;c<25;c++) t+=b[c]!=0; int fut[25];
  int K=cs.size(); vector<array<double,10>> G(K); for(auto&g:G) g.fill(0); vector<double> late(K,0);
  vector<array<double,26>> byMove(K); for(auto&g:byMove) g.fill(0);
  for(int r=0;r<N;r++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); fut[t]=cur; fut[t+1]=nxt;
    for(int k=0;k<K;k++){ int8_t bb[25]; memcpy(bb,b,25); int c0=cs[k]; int s=gainAt(bb,c0,cur); bb[c0]=cur; G[k][cur]+=s; byMove[k][t]+=s;
      for(int tt=t+1;tt<25;tt++){ int d=fut[tt], nx=tt<24?fut[tt+1]:0; int c=compMove(nullptr,bb,tt,d,nx); int g=gainAt(bb,c,d); G[k][d]+=g; byMove[k][tt]+=g; bb[c]=d; } } }
  for(int k=0;k<K;k++){ double tot=0; for(int d=1;d<=9;d++) tot+=G[k][d]/N; printf("cell %d total %.3f | by digit:",cs[k],tot); for(int d=1;d<=9;d++) printf(" %d:%.2f",d,G[k][d]/N); 
    printf("\n   by move (from move %d):",t+1); for(int m=t;m<25;m+=1) printf(" %.2f",byMove[k][m]/N); printf("\n"); }
}
