/* plain-C re-implementation of the pruned search, no SIMD, no shared code. Recomputes node counts of logged units.
   usage: re N K maxnodes maxunits < units-file */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int N,K,C;typedef struct{int r,mx,x,y;}P;P c[400];int cap(int s){switch(s){case 2:return 2;case 4:return 4;case 6:return 6;case 8:return 7;case 10:return 9;case 12:return 10;case 14:return 11;case 16:return 13;}abort();}
int cmp(const void*a,const void*b){const P*p=a,*q=b;if(p->r!=q->r)return p->r-q->r;if(p->mx!=q->mx)return q->mx-p->mx;if(p->x!=q->x)return p->x-q->x;return p->y-q->y;}
int mn(int a,int b){return a<b?a:b;}
int D[400][400];char used[2000];unsigned long long nodes,sols;int ch[32];char inreg[12][2000];
int allowed(int i,int m){return c[i].r==0||cap(N-2*c[i].r)>=m;}
/* list = cells after last chosen, compatible with chosen set */
int compat(int k,int v){static char t[2000];int i,ok=1;for(i=0;i<k;i++){int d=D[ch[i]][v];if(used[d]||t[d]){ok=0;break;}t[d]=1;}while(i--)t[D[ch[i]][v]]=0;return ok;}
void rec(int k,int*L,int n){int m=K-k;
 if(m==1){nodes+=n;sols+=n;return;}
 for(int j=0;j<=n-m;j++){int v=L[j];if(!allowed(v,m))break;nodes++;ch[k]=v;for(int i=0;i<k;i++)used[D[ch[i]][v]]=1;
  int M[400],q=0;for(int i=j+1;i<n;i++)if(compat(k+1,L[i]))M[q++]=L[i];
  int go=q>=m-1;
  if(go&&m-1>1){char a[2000];memcpy(a,inreg[c[M[0]].r],2000);for(int i=0;i<q;i++)for(int h=0;h<=k;h++)a[D[ch[h]][M[i]]]=1;int s=0;for(int d=1;d<2000;d++)s+=a[d]&&!used[d];if(s<(m-1)*(k+1)+(m-1)*(m-2)/2)go=0;}
  if(go)rec(k+1,M,q);
  for(int i=0;i<k;i++)used[D[ch[i]][v]]=0;}}
int main(int a,char**v){N=atoi(v[1]);K=atoi(v[2]);unsigned long long mx=atoll(v[3]);int want=atoi(v[4]);
 for(int x=0;x<N;x++)for(int y=0;y<N;y++){int p=mn(x,N-1-x),q=mn(y,N-1-y);c[C++]=(P){mn(p,q),p>q?p:q,x,y};}qsort(c,C,sizeof*c,cmp);
 for(int i=0;i<C;i++)for(int j=0;j<C;j++){int d=(c[i].x-c[j].x)*(c[i].x-c[j].x)+(c[i].y-c[j].y)*(c[i].y-c[j].y);D[i][j]=d;for(int r=0;r<=c[i].r&&r<=c[j].r;r++)inreg[r][d]=1;}
 static int U[400000][3];int n=0;
 for(int i=0;i<C&&allowed(i,K);i++){if(i&&c[i].r==c[i-1].r&&c[i].mx==c[i-1].mx)continue;for(int j=i+1;j<C&&allowed(j,K-1);j++)for(int k=j+1;k<C&&allowed(k,K-2);k++)if(D[i][j]!=D[i][k]&&D[i][j]!=D[j][k]&&D[i][k]!=D[j][k]){U[n][0]=i;U[n][1]=j;U[n++][2]=k;}}
 int u,good=0,bad=0;unsigned long long ln,ls,tot=0;while(scanf("%d %llu %llu end",&u,&ln,&ls)==3){if(ln>mx||good+bad>=want)continue;
  memset(used,0,sizeof used);for(int i=0;i<3;i++)ch[i]=U[u][i];used[D[ch[0]][ch[1]]]=used[D[ch[0]][ch[2]]]=used[D[ch[1]][ch[2]]]=1;
  int L[400],q=0;for(int i=ch[2]+1;i<C;i++)if(compat(3,i))L[q++]=i;nodes=1;sols=0;if(q>=K-3)rec(3,L,q);tot+=nodes;if(nodes==ln&&sols==ls)good++;else{bad++;if(bad<4)printf("unit %d log %llu mine %llu\n",u,ln,nodes);}}
 printf("N=%d K=%d units-total=%d rechecked: match=%d differ=%d nodes=%llu\n",N,K,n,good,bad,tot);}
