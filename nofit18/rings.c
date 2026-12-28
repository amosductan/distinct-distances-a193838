/* Exhaustive search: can K points with all pairwise distances different be placed on an N x N grid?
 *
 * Cells are taken ring by ring from the edge of the grid inward. The cells in rings >= r form a centered square of side
 * N-2r, which holds at most CAP[N-2r] points, so while m points are still to be placed the next one must lie in a ring r
 * with CAP[N-2r] >= m. Each CAP value used is itself proved by an earlier run of this program (see chain.sh).
 * Symmetry: rings and orbits are preserved by the 8 symmetries of the square. Within a ring, cells are ordered by orbit, so
 * the first point (lowest index) can be moved to the first cell of its orbit.
 * Distance count: with k points chosen and m to place, m*k + m(m-1)/2 new distances are needed. Each is either from a
 * surviving candidate to a chosen point, or between two cells of the square holding all the candidates. If fewer unused
 * distances than that are left, the branch is dropped (switch off with NOCOUNT=1).
 * Each candidate cell carries the set of its distances to the chosen points (a 256-bit mask of distance ids).
 *
 * usage: rings N K mode threads [args]
 *   all                 no symmetry, no caps: count every solution and print the count (tests)
 *   sym                 symmetry and caps on: count, print each solution (tests)
 *   est  P SEED         time a random sample of P work units, extrapolate
 *   find x,y x,y ..     positive control: run only the unit(s) holding the first three cells of this set, or an image of it
 *   run  FILE           do every unit, append "unit nodes sols" to FILE; units already in FILE are skipped
 * build: gcc -O3 -march=native -fopenmp -o rings rings.c -lm
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <immintrin.h>
#include <omp.h>
#define MAXC 400
typedef struct{__m256i ds;int id;int pad[7];}Cand;
static int N,K,C,X[MAXC],Y[MAXC],R[MAXC],O[MAXC],lim[32],usesym=1,show=0;
static __m256i (*DB)[MAXC],REG[32];static int usecount=1;
/* most points with distinct distances on an s x s grid, sizes 0..17 (A271490) */
static const int CAP[18]={0,1,2,3,4,5,6,7,7,8,9,10,10,11,11,12,13,13};
typedef struct{unsigned long long nodes[32],sols;int p[32];Cand st[32][MAXC];}W;
typedef struct{short a,b,c;}Unit;

static int orbit(int x,int y){int a=x<N-1-x?x:N-1-x,b=y<N-1-y?y:N-1-y;return a<b?a*64+b:b*64+a;}
static int cmp(const void*a,const void*b){const int*p=a,*q=b;for(int i=0;i<4;i++)if(p[i]!=q[i])return p[i]-q[i];return 0;}
static void setup(void){
  static int t[MAXC][4];C=0;
  for(int x=0;x<N;x++)for(int y=0;y<N;y++){int o=orbit(x,y);t[C][0]=o/64;t[C][1]=getenv("CORNERFIRST")?o:o/64*64+63-o%64; /* middle of a side first: 26% fewer steps on 14x14 */t[C][2]=x;t[C][3]=y;C++;}
  qsort(t,C,sizeof t[0],cmp);
  for(int i=0;i<C;i++){R[i]=t[i][0];O[i]=t[i][1];X[i]=t[i][2];Y[i]=t[i][3];}
  static int id[2000];memset(id,-1,sizeof id);int nd=0;
  for(int a=0;a<N;a++)for(int b=a;b<N;b++)if(a+b&&id[a*a+b*b]<0)id[a*a+b*b]=nd++;
  if(nd>256){puts("too many distances");exit(2);}
  DB=aligned_alloc(32,sizeof(__m256i)*MAXC*MAXC);memset(DB,0,sizeof(__m256i)*MAXC*MAXC);
  for(int i=0;i<C;i++)for(int j=0;j<C;j++)if(i!=j){int dx=X[i]-X[j],dy=Y[i]-Y[j],d=id[dx*dx+dy*dy];((unsigned long long*)&DB[i][j])[d>>6]|=1ull<<(d&63);}
  /* REG[r]: all distances inside the square of rings >= r */
  memset(REG,0,sizeof REG);
  for(int i=0;i<C;i++)for(int j=0;j<C;j++)for(int r=0;r<=R[i]&&r<=R[j];r++)REG[r]=_mm256_or_si256(REG[r],DB[i][j]);
  usecount=usesym&&!getenv("NOCOUNT");
  /* lim[k]: last cell index allowed for point number k (0-based) */
  for(int k=0;k<K;k++){int m=K-k;lim[k]=-1;for(int i=0;i<C;i++){int s=N-2*R[i];if(!usesym||s==N||CAP[s]>=m)lim[k]=i;}}
}
/* candidates of the child after choosing c[j] */
static inline int pop(__m256i v){return __builtin_popcountll(_mm256_extract_epi64(v,0))+__builtin_popcountll(_mm256_extract_epi64(v,1))+__builtin_popcountll(_mm256_extract_epi64(v,2))+__builtin_popcountll(_mm256_extract_epi64(v,3));}
static inline int child(const Cand*c,int n,int j,__m256i used2,Cand*o,__m256i*un){
  __m256i un0=_mm256_setzero_si256(),z=un0;
  __m256i np=c[j].ds;const __m256i*row=DB[c[j].id];int m=0;
  for(int i=j+1;i<n;i++){__m256i d=c[i].ds,t=row[c[i].id];
    __m256i bad=_mm256_or_si256(_mm256_and_si256(t,_mm256_or_si256(used2,d)),_mm256_and_si256(d,np));
    __m256i nd=_mm256_or_si256(d,t);_mm256_store_si256(&o[m].ds,nd);
    int ok=_mm256_testz_si256(bad,bad);un0=_mm256_or_si256(un0,_mm256_and_si256(nd,_mm256_sub_epi64(z,_mm256_set1_epi64x(ok))));o[m].id=c[i].id;m+=ok;}
  *un=un0;return m;}
static void emit(W*w){w->sols++;if(show){
#pragma omp critical
  {printf("SOL");for(int i=0;i<K;i++)printf(" %d,%d",X[w->p[i]],Y[w->p[i]]);puts("");fflush(stdout);}}}
static void rec(W*w,int k,int n,__m256i used){
  Cand*c=w->st[k];int need=K-k;
  if(need==1){for(int j=0;j<n;j++){w->p[k]=c[j].id;w->nodes[k+1]++;emit(w);}return;}
  for(int j=0;j<=n-need;j++){if(c[j].id>lim[k])break;
    w->p[k]=c[j].id;w->nodes[k+1]++;
    __m256i u=_mm256_or_si256(used,c[j].ds);
    __m256i un;int m=child(c,n,j,u,w->st[k+1],&un),q=need-1;
    if(m<q)continue;
    if(usecount&&q>1){__m256i av=_mm256_andnot_si256(u,_mm256_or_si256(un,REG[R[w->st[k+1][0].id]]));
      if(pop(av)<q*(k+1)+q*(q-1)/2)continue;}
    rec(w,k+1,m,u);}
}
/* a unit fixes the first three points; returns 0 if they clash */
static int unit(W*w,Unit q){
  int pts[3]={q.a,q.b,q.c};Cand*c=w->st[0];int n=C;for(int i=0;i<C;i++){c[i].ds=_mm256_setzero_si256();c[i].id=i;}
  __m256i u=_mm256_setzero_si256();
  for(int k=0;k<3;k++){int j=0;while(j<n&&w->st[k][j].id!=pts[k])j++;if(j==n)return 0;
    w->p[k]=pts[k];u=_mm256_or_si256(u,w->st[k][j].ds);__m256i un;n=child(w->st[k],n,j,u,w->st[k+1],&un);}
  w->nodes[3]++;if(n>=K-3)rec(w,3,n,u);return 1;}
static int units(Unit**out){
  int cap=1<<20,n=0;Unit*u=malloc(cap*sizeof*u);
  for(int a=0;a<=lim[0];a++){if(usesym&&a&&O[a]==O[a-1])continue;
    for(int b=a+1;b<=lim[1];b++)for(int c=b+1;c<=lim[2];c++){
      __m256i ab=DB[a][b],ac=DB[a][c],bc=DB[b][c];
      if(!_mm256_testz_si256(ab,ac)||!_mm256_testz_si256(ab,bc)||!_mm256_testz_si256(ac,bc))continue;
      if(n==cap)u=realloc(u,(cap*=2)*sizeof*u);u[n++]=(Unit){a,b,c};}}
  *out=u;return n;}
int main(int ac,char**av){
  if(ac<5){puts("usage: rings N K all|sym|est|run threads [args]");return 2;}
  N=atoi(av[1]);K=atoi(av[2]);char m=av[3][0];omp_set_num_threads(atoi(av[4]));
  if(N>19||N<1||K<4||K>20){puts("bad N or K");return 2;}
  if(m=='a')usesym=0;if(m=='s'||m=='r')show=1;
  setup();Unit*U;int n=units(&U);double t0=omp_get_wtime();
  int todo=n;char*done=calloc(n+1,1);FILE*f=0;unsigned long long tot[32]={0},sols=0;
  if(m=='e'){if(ac<7)return 2;int P=atoi(av[5]);srand48(atoi(av[6]));if(P>n)P=n;
    for(int i=0;i<P;i++){int j=i+(int)(drand48()*(n-i));Unit t=U[i];U[i]=U[j];U[j]=t;}todo=P;}
  if(m=='r'){if(ac<6)return 2;f=fopen(av[5],"r");int u;unsigned long long a,b;char line[256];
    if(f){while(fgets(line,sizeof line,f))if(strchr(line,'\n')&&sscanf(line,"%d %llu %llu end",&u,&a,&b)==3&&strstr(line," end")&&u>=0&&u<n&&!done[u]){done[u]=1;tot[0]+=a;sols+=b;}fclose(f);}
    f=fopen(av[5],"a");if(!f){puts("cannot open log");return 2;}}
  if(m=='f'){show=1;int kk=ac-5,q[8][32];for(int i=0;i<kk;i++){int x,y;sscanf(av[5+i],"%d,%d",&x,&y);
      for(int g=0;g<8;g++){int a=g&1?N-1-x:x,b=g&2?N-1-y:y;if(g&4){int t=a;a=b;b=t;}for(int c=0;c<C;c++)if(X[c]==a&&Y[c]==b)q[g][i]=c;}}
    todo=0;for(int u=0;u<n;u++){int hit=0;for(int g=0;g<8;g++){int lo[3]={999,999,999};
        for(int i=0;i<kk;i++){int v=q[g][i];for(int j=0;j<3;j++)if(v<lo[j]){int t=lo[j];lo[j]=v;v=t;}}
        if(U[u].a==lo[0]&&U[u].b==lo[1]&&U[u].c==lo[2])hit=1;}
      if(hit)U[todo++]=U[u];}}
  /* fixed shuffle, so progress so far is a fair sample of the whole run */
  int*ord=malloc(sizeof(int)*(n+1));for(int i=0;i<n;i++)ord[i]=i;
  if(m=='r'){srand48(12345);for(int i=n-1;i>0;i--){int j=(int)(drand48()*(i+1)),t=ord[i];ord[i]=ord[j];ord[j]=t;}}
  double cpu=0,sq=0;
#pragma omp parallel
  {W*w=aligned_alloc(32,(sizeof(W)+31)/32*32);
#pragma omp for schedule(dynamic,1)
   for(int z=0;z<todo;z++){int i=ord[z];if(done[i])continue;
     memset(w->nodes,0,sizeof w->nodes);w->sols=0;double t=omp_get_wtime();
     int ok=unit(w,U[i]);t=omp_get_wtime()-t;unsigned long long s=0;for(int k=0;k<32;k++)s+=w->nodes[k];
#pragma omp critical
     {if(!ok){puts("ERROR unit clash");exit(3);}
      for(int k=1;k<32;k++)tot[k]+=w->nodes[k];tot[0]+=s;sols+=w->sols;cpu+=t;sq+=t*t;
      if(f){fprintf(f,"%d %llu %llu end\n",i,s,w->sols);fflush(f);}}}
  }
  double el=omp_get_wtime()-t0;
  printf("N=%d K=%d units=%d ran=%d nodes=%llu solutions=%llu wall=%.1fs cpu=%.1fs\n",N,K,n,todo,tot[0],sols,el,cpu);
  printf("levels");for(int k=3;k<=K;k++)printf(" %d:%llu",k,tot[k]);puts("");
  if(m=='e'){double mean=cpu/todo,sd=0;sd=sq/todo-mean*mean;sd=sd>0?__builtin_sqrt(sd/todo):0;
    printf("ESTIMATE nodes=%.3e thread-hours=%.2f +- %.2f\n",(double)tot[0]/todo*n,mean*n/3600,sd*n/3600);}
  return 0;}
