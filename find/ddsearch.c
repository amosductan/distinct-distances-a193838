/* Search for K points in an N x N grid with all K(K-1)/2 squared distances different.
 * mode tabu: min-conflict tabu search over K-point sets.
 * mode est : Knuth estimate of the exhaustive tree (exact candidate masks).
 * mode full: exhaustive count of ordered-by-index solutions (small cases; for testing).
 * mode beam: level-by-level beam search with exact masks (the one that works). cnt: estimate of legal k-set counts.
 * Usage: ddsearch mode N K seconds seed [stop_after_hits [width noise]]   (width and noise: beam only)
 * Memory: beam uses about 28 MB at width 2,000 and 37 MB at 5,000. N up to 26. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#define MC 676
#define W 6
static int N,K,C; static uint16_t D[MC][MC]; static int nd; /* D = distance id, 0 = same cell */
static uint64_t s[2];
static inline uint64_t rnd(void){uint64_t a=s[0],b=s[1];s[0]=b;a^=a<<23;s[1]=a^b^(a>>17)^(b>>26);return s[1]+b;}
static inline int ri(int n){return (int)(((rnd()>>32)*(uint64_t)n)>>32);}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void setup(void){int id[2*26*26+1];memset(id,0,sizeof id);nd=1;C=N*N;
  for(int i=0;i<C;i++)for(int j=0;j<C;j++){int x=i/N-j/N,y=i%N-j%N,d=x*x+y*y;if(d&&!id[d])id[d]=nd++;D[i][j]=d?id[d]:0;}}
static int legal(int*p){char u[2*26*26+1];memset(u,0,sizeof u);for(int i=0;i<K;i++)for(int j=0;j<i;j++){int x=p[i]/N-p[j]/N,y=p[i]%N-p[j]%N,d=x*x+y*y;if(!d||u[d])return 0;u[d]=1;}return 1;}
static void show(int*p,double t){printf("HIT N=%d K=%d t=%.2f",N,K,t);for(int i=0;i<K;i++)printf(" %d,%d",p[i]/N,p[i]%N);puts("");fflush(stdout);}

static void tabu(double secs,int want){
  int p[32],cnt[512],hits=0;long long it=0,rs=0,hist[8]={0};double t0=now(),last=t0;static long long tb[MC];
  for(;;){ /* restart */
    rs++;memset(cnt,0,sizeof cnt);memset(tb,0,sizeof tb);char in[MC]={0};
    for(int i=0;i<K;i++){do p[i]=ri(C);while(in[p[i]]);in[p[i]]=1;}
    int cost=0;for(int i=0;i<K;i++)for(int j=0;j<i;j++)cost+=cnt[D[p[i]][p[j]]]++;
    int best=cost;long long li=it;
    while(it-li<200000){
      it++;
      if(!(it&1023)){double t=now();if(t-t0>secs)goto end;}
      /* choose a point taking part in a conflict */
      int cf[32],n=0;for(int i=0;i<K;i++){int c=0;for(int j=0;j<K;j++)if(j!=i&&cnt[D[p[i]][p[j]]]>1){c=1;break;}if(c)cf[n++]=i;}
      int i=cf[ri(n)],o=p[i];const uint16_t*row[32];int m=0;
      for(int j=0;j<K;j++)if(j!=i){cost-=--cnt[D[o][p[j]]];row[m++]=D[p[j]];}
      in[o]=0;tb[o]=it+5+ri(15);
      static uint16_t sc[MC];memset(sc,0,sizeof(uint16_t)*C);
      for(int j=0;j<m;j++){const uint16_t*r=row[j];for(int c=0;c<C;c++)sc[c]+=cnt[r[c]];}
      int bc=-1,bv=1<<30,ties=0;
      for(int c=0;c<C;c++){if(in[c]||sc[c]>bv)continue;
        int v=sc[c];if(tb[c]>it&&cost+v>=best)continue;
        /* duplicates among the new point's own distances */
        uint64_t u[8]={0};for(int j=0;j<m;j++){int d=row[j][c];if(u[d>>6]>>(d&63)&1)v++;u[d>>6]|=1ull<<(d&63);}
        if(v<bv){bv=v;bc=c;ties=1;}else if(v==bv&&ri(++ties)==0)bc=c;}
      if(bc<0){do bc=ri(C);while(in[bc]);}
      p[i]=bc;in[bc]=1;for(int j=0;j<K;j++)if(j!=i)cost+=cnt[D[bc][p[j]]]++;
      if(cost<best){best=cost;li=it;}
      if(cost==0){double t=now()-t0;if(!legal(p)){puts("BUG");exit(2);}show(p,t);if(++hits>=want)goto end;break;}
    }
    hist[best>7?7:best]++;
    if(now()-last>60){last=now();printf("t=%.0f it=%lld restarts=%lld best-cost histogram",last-t0,it,rs);for(int i=0;i<8;i++)printf(" %d:%lld",i,hist[i]);puts("");fflush(stdout);}
  }
end:printf("END N=%d K=%d secs=%.1f it=%lld restarts=%lld hits=%d hist",N,K,now()-t0,it,rs,hits);for(int i=0;i<8;i++)printf(" %d:%lld",i,hist[i]);puts("");
}

/* exact masks */
typedef struct{uint64_t w[12];}B; static B (*ring)[512],(*bis)[MC]; static int NW;
static void masks(void){NW=(C+63)/64;ring=calloc(C,sizeof*ring);bis=calloc(C,sizeof*bis);
  for(int a=0;a<C;a++)for(int c=0;c<C;c++){ring[a][D[a][c]].w[c>>6]|=1ull<<(c&63);for(int b=0;b<C;b++)if(D[a][c]==D[b][c])bis[a][b].w[c>>6]|=1ull<<(c&63);}}
static inline void addp(const B*in,B*out,int*p,int k,int*us,int nu){/* p[k] is new; us[0..nu) used before; appends k */
  int c=p[k];*out=*in;
  #define KILL(m) do{const B*_m=&(m);for(int _w=0;_w<NW;_w++)out->w[_w]&=~_m->w[_w];}while(0)
  for(int i=0;i<k;i++){int d=D[c][p[i]];us[nu+i]=d;for(int j=0;j<=k;j++)KILL(ring[p[j]][d]);KILL(bis[c][p[i]]);}
  for(int i=0;i<nu;i++)KILL(ring[c][us[i]]);
}
static int pc(const B*b){int n=0;for(int w=0;w<NW;w++)n+=__builtin_popcountll(b->w[w]);return n;}
static long long lv[32],sols;
static void full(const B*c0,int*p,int k,int*us,int nu){
  B c=*c0;int left=pc(&c);
  if(k==K-1){sols+=left;lv[K]+=left;return;}
  for(int w=0;w<NW;w++)while(c.w[w]){if(left<K-k)return;int x=w*64+__builtin_ctzll(c.w[w]);c.w[w]&=c.w[w]-1;left--;
    p[k]=x;B n;addp(&c,&n,p,k,us,nu);lv[k+1]++;if(pc(&n)>=K-k-1)full(&n,p,k+1,us,nu+k);}
}
static void est(double secs){double t0=now(),sum[32]={0};long long tr=0;
  while(now()-t0<secs){for(int r=0;r<200;r++,tr++){B c;memset(&c,0,sizeof c);for(int i=0;i<C;i++)c.w[i>>6]|=1ull<<(i&63);
      int p[32],us[512],nu=0;double w=1;
      for(int k=0;k<K;k++){int cell[MC],n=0;for(int q=0;q<NW;q++){uint64_t v=c.w[q];while(v){cell[n++]=q*64+__builtin_ctzll(v);v&=v-1;}}
        if(n<K-k)break; w*=(double)n/(k+1); /* unordered sets */ sum[k+1]+=w; if(k==K-1)break;
        p[k]=cell[ri(n)];B o;addp(&c,&o,p,k,us,nu);nu+=k;c=o;}
    }}
  printf("EST N=%d K=%d trials=%lld; expected number of legal k-sets that can still reach K by count:\n",N,K,tr);
  for(int k=1;k<=K;k++)printf("  %2d %.4g\n",k,sum[k]/tr);
}
/* beam: level-by-level, keep the WIDTH partial sets that leave the most legal cells (plus noise) */
typedef struct{B c;uint16_t p[32];uint64_t h;}S;
typedef struct{float sc;int par;uint16_t cell;uint64_t h;}Ch;
static int cmpc(const void*a,const void*b){float x=((const Ch*)a)->sc,y=((const Ch*)b)->sc;return x<y?1:x>y?-1:0;}
static void beam(double secs,int want,int WD,double noise){
  static uint64_t zob[MC];for(int i=0;i<C;i++)zob[i]=rnd();
  S*cur=malloc(sizeof(S)*WD),*nx=malloc(sizeof(S)*WD);int cap=WD*40;Ch*ch=malloc(sizeof(Ch)*cap);
  int hs=1;while(hs<cap*2)hs*=2;uint64_t*ht=malloc(8*hs);
  double t0=now();long long runs=0,hist[32]={0};int hits=0;
  while(now()-t0<secs){runs++;
    int n=0;for(;n<WD&&n<C;n++){B c;memset(&c,0,sizeof c);for(int i=0;i<C;i++)c.w[i>>6]|=1ull<<(i&63);
      int p[32];p[0]=ri(C);S*q=&cur[n];int us[4];addp(&c,&q->c,p,0,us,0);q->p[0]=p[0];q->h=zob[p[0]];}
    int k=1;
    for(;k<K;k++){int m=0;memset(ht,0,8*hs);double per=(double)cap/n;
      for(int i=0;i<n;i++){S*q=&cur[i];int p[33],us[512],nu=0;for(int a=0;a<k;a++){p[a]=q->p[a];for(int b=0;b<a;b++)us[nu++]=D[p[a]][p[b]];}
        int av=pc(&q->c);double pr=per/av;
        for(int w=0;w<NW;w++){uint64_t v=q->c.w[w];while(v){int x=w*64+__builtin_ctzll(v);v&=v-1;
          if(k==K-1){int z[32];memcpy(z,p,sizeof(int)*k);z[k]=x;if(!legal(z)){puts("BUG");exit(2);}show(z,now()-t0);hits++;if(hits>=want)goto end;continue;}
          if(pr<1&&(rnd()>>11)*0x1p-53>pr)continue;
          if(m>=cap)break;
          uint64_t h=q->h+zob[x];if(!h)h=1;int j=h&(hs-1);while(ht[j]&&ht[j]!=h)j=(j+1)&(hs-1);if(ht[j]==h)continue;ht[j]=h;
          p[k]=x;B o;addp(&q->c,&o,p,k,us,nu);int left=pc(&o);if(left<K-k-1)continue;
          double g=((rnd()>>11)*0x1p-53+(rnd()>>11)*0x1p-53-1.0)*noise;
          ch[m].sc=(float)(left*(1+g));ch[m].par=i;ch[m].cell=x;ch[m].h=h;m++;}}}
      if(!m)break;
      qsort(ch,m,sizeof(Ch),cmpc);int nn=m<WD?m:WD;
      for(int i=0;i<nn;i++){S*q=&cur[ch[i].par];int p[33],us[512],nu=0;for(int a=0;a<k;a++){p[a]=q->p[a];nx[i].p[a]=q->p[a];for(int b=0;b<a;b++)us[nu++]=D[p[a]][p[b]];}
        p[k]=ch[i].cell;nx[i].p[k]=p[k];nx[i].h=ch[i].h;addp(&q->c,&nx[i].c,p,k,us,nu);}
      S*t=cur;cur=nx;nx=t;n=nn;}
    hist[k]++;}
end:printf("END beam N=%d K=%d W=%d noise=%.2f secs=%.1f runs=%lld hits=%d stopped-at",N,K,WD,noise,now()-t0,runs,hits);for(int i=1;i<=K;i++)if(hist[i])printf(" %d:%lld",i,hist[i]);puts("");}
/* cnt: Knuth estimate of the number of legal k-sets, no pruning */
static void cntest(double secs){double t0=now(),sum[32]={0};long long tr=0;
  while(now()-t0<secs)for(int r=0;r<200;r++,tr++){B c;memset(&c,0,sizeof c);for(int i=0;i<C;i++)c.w[i>>6]|=1ull<<(i&63);int p[32],us[512],nu=0;double w=1;
    for(int k=0;k<20;k++){int n=pc(&c);if(!n)break;w*=(double)n/(k+1);sum[k+1]+=w;int t=ri(n),x=-1;for(int q=0;q<NW;q++){int z=__builtin_popcountll(c.w[q]);if(t<z){uint64_t v=c.w[q];while(t--)v&=v-1;x=q*64+__builtin_ctzll(v);break;}t-=z;}
      p[k]=x;B o;addp(&c,&o,p,k,us,nu);nu+=k;c=o;}}
  printf("CNT N=%d trials=%lld",N,tr);for(int k=7;k<=16;k++)printf(" %d:%.3g",k,sum[k]/tr);puts("");}
int main(int a,char**v){if(a<6)return 1;N=atoi(v[2]);K=atoi(v[3]);double secs=atof(v[4]);uint64_t sd=strtoull(v[5],0,10);
  s[0]=sd*0x9E3779B97F4A7C15ull+1;s[1]=(sd^0xD1B54A32D192ED03ull)*0xBF58476D1CE4E5B9ull+7;for(int i=0;i<20;i++)rnd();
  setup();
  if(v[1][0]=='t')tabu(secs,a>6?atoi(v[6]):1);
  else{masks();if(v[1][0]=='e')est(secs);else if(v[1][0]=='c')cntest(secs);else if(v[1][0]=='b')beam(secs,a>6?atoi(v[6]):1,a>7?atoi(v[7]):2000,a>8?atof(v[8]):0.1);else{B c;memset(&c,0,sizeof c);for(int i=0;i<C;i++)c.w[i>>6]|=1ull<<(i&63);int p[32],us[512];double t=now();full(&c,p,0,us,0);printf("FULL N=%d K=%d solutions=%lld secs=%.2f\n",N,K,sols,now()-t);}}
  return 0;}
