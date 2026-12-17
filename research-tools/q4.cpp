#include <array>
#define NOMAIN4
#include "midplay.cpp"
static double W4b[NF] = {-0.120, 0.306, 0, 0, 0, -0.176, 0.791, 0, 0, 0};
int main(int argc,char**argv){
  init(); initE(); loadP(PH,"p1.txt"); rs=88172645463325252ULL ^ (strtoull(argv[5],0,10)*0x9E3779B97F4A7C15ULL);
  int8_t b[25]; for(int i=0;i<25;i++) b[i]=argv[1][i]=='.'?0:argv[1][i]-'0';
  int cur=atoi(argv[2]), nxt=atoi(argv[3]); long N=atol(argv[4]); int A=atoi(argv[6]), B=atoi(argv[7]); bool mid=getenv("MID");
  int t=0; for(int c=0;c<25;c++) t+=b[c]!=0; int fut[25];
  double s=0,s2=0,sa=0,sb=0;
  for(long r=0;r<N;r++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); fut[t]=cur; fut[t+1]=nxt; double v[2];
    for(int k=0;k<2;k++){ int8_t bb[25]; memcpy(bb,b,25); int c0=k?B:A; int tot=gainAt(bb,c0,cur); bb[c0]=cur;
      for(int tt=t+1;tt<25;tt++){ int d=fut[tt], nx=tt<24?fut[tt+1]:0; int c=compMove(mid?W4b:nullptr,bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; } v[k]=tot; }
    double df=v[0]-v[1]; s+=df; s2+=df*df; sa+=v[0]; sb+=v[1]; }
  double m=s/N, se=sqrt((s2/N-m*m)/N);
  printf("%s N=%ld  A=%.3f B=%.3f  A-B = %+.3f +- %.3f  (z=%.1f)\n", mid?"MID-cont":"p1-cont", N, sa/N, sb/N, m, se, m/se);
}
