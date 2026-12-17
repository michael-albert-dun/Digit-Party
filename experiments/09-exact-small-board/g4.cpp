// Exact solve of the NxN digit game (digits 1..D, 8-neighbour scoring, current+next digit visible).
// Compile-time: -DW=4 -DD=3 [-DLOOK0=1].  Run: ./g4 [table_slots]
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>
#include <algorithm>
#ifndef W
#define W 4
#endif
#ifndef D
#define D 3
#endif
#ifndef LOOK0
#define LOOK0 0
#endif
const int N=W*W; const int BITS=(D<=3)?2:3;
static_assert(N*BITS<=32,"board does not fit a 32-bit key");
struct Ent{ uint32_t key; float v[D];
#if LOOK0
  float w;
#endif
};
static Ent* T; static uint64_t SLOTS, used=0, calls=0; static time_t t0, tlast;
static int nbr[N][8], nn[N]; static uint32_t nbm[N]; static int perm[8][N];
static void init(){
  for(int i=0;i<N;i++){ nn[i]=0; nbm[i]=0; for(int j=0;j<N;j++) if(j!=i && abs(i/W-j/W)<=1 && abs(i%W-j%W)<=1){ nbr[i][nn[i]++]=j; nbm[i]|=1u<<j; } }
  for(int t=0;t<8;t++) for(int i=0;i<N;i++){ int r=i/W,c=i%W,rr,cc;
    int a=(t&4)?c:r, b=(t&4)?r:c; rr=(t&1)?W-1-a:a; cc=(t&2)?W-1-b:b; perm[t][i]=rr*W+cc; } }
static inline int gain(const int8_t* b,int c,int x){ int k=0; for(int q=0;q<nn[c];q++) if(b[nbr[c][q]]==x) k++; return k*x; }
static uint32_t canon(const int8_t* b){
  uint32_t em=0; for(int i=0;i<N;i++) if(!b[i]) em|=1u<<i;
  int8_t b2[N]; for(int i=0;i<N;i++) b2[i]= b[i] && !(nbm[i]&em) ? 1 : b[i];
  uint32_t best=0xFFFFFFFFu;
  for(int t=0;t<8;t++){ uint32_t k=0; for(int i=0;i<N;i++) k|=(uint32_t)b2[i]<<(BITS*perm[t][i]); if(k<best) best=k; }
  return best; }
static inline Ent* slot(uint32_t key){ uint64_t h=(uint64_t)key*0x9E3779B97F4A7C15ULL; uint64_t i=((h>>32)*SLOTS)>>32;
  while(T[i].key!=0xFFFFFFFFu && T[i].key!=key){ if(++i==SLOTS) i=0; } return &T[i]; }
static void getU(int8_t* b,int e,float* out,float* wout){
  if(e==1){ int c=0; while(b[c]) c++; float s=0; for(int x=1;x<=D;x++){ out[x-1]=(float)gain(b,c,x); s+=out[x-1]; } *wout=s/D; return; }
  uint32_t key=0; Ent* en=nullptr;
  if(e>=3){ key=canon(b); en=slot(key);
    if(en->key==key){ for(int x=0;x<D;x++) out[x]=en->v[x];
#if LOOK0
      *wout=en->w;
#endif
      return; } }
  float cu[N][D][D], cw[N][D]; int cells[N], nc=0; for(int c=0;c<N;c++) if(!b[c]) cells[nc++]=c;
  int g[N][D];
  for(int k=0;k<nc;k++){ int c=cells[k]; for(int x=1;x<=D;x++){ g[k][x-1]=gain(b,c,x); b[c]=x; getU(b,e-1,cu[k][x-1],&cw[k][x-1]); b[c]=0; } }
  float res[D]; for(int x=0;x<D;x++){ float s=0; for(int y=0;y<D;y++){ float best=-1e30f; for(int k=0;k<nc;k++){ float v=g[k][x]+cu[k][x][y]; if(v>best) best=v; } s+=best; } res[x]=s/D; }
  float ws=0; for(int d=0;d<D;d++){ float best=-1e30f; for(int k=0;k<nc;k++){ float v=g[k][d]+cw[k][d]; if(v>best) best=v; } ws+=best; } *wout=ws/D;
  for(int x=0;x<D;x++) out[x]=res[x];
  if(e>=3){ // table may have changed during recursion: re-find slot
    en=slot(key); if(en->key!=key){ en->key=key; used++; for(int x=0;x<D;x++) en->v[x]=res[x];
#if LOOK0
      en->w=*wout;
#endif
      if((used&0xFFFFF)==0){ time_t now=time(0); if(now-tlast>=60){ tlast=now; fprintf(stderr,"[%lds] stored %llu states (table %.1f%% full)\n",(long)(now-t0),(unsigned long long)used,100.0*used/SLOTS); } }
      if(used>SLOTS*0.93){ fprintf(stderr,"table too full (%llu of %llu): rerun with more slots\n",(unsigned long long)used,(unsigned long long)SLOTS); exit(3); } } } }
// hindsight: expected best packing of a random multiset of N digits
static int cnt[D+1]; static int8_t hb[N]; static int bestH;
static void dfs(int i,int sc){ if(i==N){ if(sc>bestH) bestH=sc; return; }
  for(int x=1;x<=D;x++) if(cnt[x]){ int add=0; for(int q=0;q<nn[i];q++){ int j=nbr[i][q]; if(j<i && hb[j]==x) add+=x; } cnt[x]--; hb[i]=x; dfs(i+1,sc+add); cnt[x]++; } hb[i]=0; }
static double lf[64];
static double hindsight(){ double tot=0; int c[D+1];
  std::vector<int> v(D,0);
  // enumerate count vectors
  std::vector<int> cc(D);
  struct R{ static void go(int k,int left,std::vector<int>& cc,double& tot){ if(k==D-1){ cc[k]=left; for(int x=0;x<D;x++) cnt[x+1]=cc[x];
          bestH=0; memset(hb,0,sizeof hb); dfs(0,0); double lw=lf[N]; for(int x=0;x<D;x++) lw-=lf[cc[x]]; double w=exp(lw-N*log((double)D)); tot+=w*bestH; return; }
        for(int a=0;a<=left;a++){ cc[k]=a; go(k+1,left-a,cc,tot); } } };
  (void)c; (void)v; R::go(0,N,cc,tot); return tot; }
#include <cmath>
int main(int argc,char**argv){
  init(); SLOTS= argc>1? strtoull(argv[1],0,10) : 240000000ULL; t0=tlast=time(0);
  lf[0]=0; for(int i=1;i<64;i++) lf[i]=lf[i-1]+log((double)i);
  fprintf(stderr,"W=%d D=%d LOOK0=%d slots=%llu (%.2f GB)\n",W,D,LOOK0,(unsigned long long)SLOTS,SLOTS*sizeof(Ent)/1e9);
  T=(Ent*)malloc(SLOTS*sizeof(Ent)); if(!T){ fprintf(stderr,"alloc failed\n"); return 1; } memset(T,0xFF,SLOTS*sizeof(Ent));
  int8_t b[N]; memset(b,0,N); float out[D],w; getU(b,N,out,&w);
  double look1=0; for(int x=0;x<D;x++) look1+=out[x]; look1/=D;
  printf("W=%d D=%d\nlookahead-1 exact: %.5f\n",W,D,look1);
#if LOOK0
  printf("lookahead-0 exact: %.5f\n",w);
#endif
  printf("states stored: %llu  (%lds)\n",(unsigned long long)used,(long)(time(0)-t0)); fflush(stdout);
  double H=hindsight(); printf("hindsight (perfect foresight): %.5f\nonline/hindsight: %.2f%%\ngap: %.4f\n",H,100*look1/H,H-look1); return 0; }
