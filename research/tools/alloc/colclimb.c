// colclimb.c: build with gcc -O2 -o colclimb colclimb.c -lm; driven by blockreplay.py (CLIMB=, COLCLIMB=).
// stdin: n; per node: id ntgt tgt group deg nb...; args: seeds iters temp. group -1 = fixed. nodes given ascending id.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define N 1500
static int n,id[N],tg[N],gr[N],dg[N],pre[N];static int *ad[N];static int of[4000];
static unsigned rs=1;static unsigned rnd(){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
static int col[N];
static int ev(int*ord){ // ord: node by slot ascending
 static int deg[N],in[N],push[N];int r=n,np=0;for(int i=0;i<n;i++){deg[i]=dg[i];in[i]=1;}
 static int slot[N];for(int i=0;i<n;i++)slot[ord[i]]=i;
 static int cur[N];int m=n;memcpy(cur,ord,n*sizeof(int));
 while(r){int got=0,k=0;for(int q=0;q<m;q++){int v=cur[q];if(!in[v])continue;if(deg[v]<32){in[v]=0;r--;push[np++]=v;got=1;for(int*a=ad[v];*a>=0;a++)deg[*a]--;}else cur[k++]=v;}
  m=k;if(!got){int b=-1;for(int q=0;q<m;q++){int v=cur[q];if(b<0||deg[v]>deg[b])b=v;}in[b]=0;r--;push[np++]=b;for(int*a=ad[b];*a>=0;a++)deg[*a]--;}}
 unsigned obt=0;int lo=32;for(int i=0;i<n;i++)col[i]=-1;
 for(int i=n-1;i>=0;i--){int v=push[i];unsigned h=pre[v];for(int*a=ad[v];*a>=0;a++)if(col[*a]>=0)h|=1u<<col[*a];
  unsigned fr=~h&(0x3fff|obt);int c;if(fr)c=__builtin_ctz(fr);else{c=--lo;obt|=1u<<c;}col[v]=c;}
 int s=0;for(int i=0;i<n;i++)if(tg[i]>=0&&col[i]==tg[i])s++;return s;}
int main(int c,char**v){int seeds=atoi(v[1]);long it=atol(v[2]);double T0=atof(v[3]);scanf("%d",&n);static int raw[N][1500];static int rn[N];
 int nt=0,ng=0;for(int i=0;i<n;i++){int d;scanf("%d %d %d %d",&id[i],&tg[i],&gr[i],&d);of[id[i]]=i+1;rn[i]=d;for(int k=0;k<d;k++)scanf("%d",&raw[i][k]);if(tg[i]>=0)nt++;if(gr[i]>=ng)ng=gr[i]+1;}
 for(int i=0;i<n;i++){dg[i]=rn[i];ad[i]=malloc((rn[i]+1)*4);int k=0;for(int j=0;j<rn[i];j++){int x=raw[i][j];if(x<32)pre[i]|=1u<<x;else if(of[x])ad[i][k++]=of[x]-1;}ad[i][k]=-1;}
 static int sl[N][N],sn[N];int tot=0;static int all[N];for(int i=0;i<n;i++)if(gr[i]>=0){sl[gr[i]][sn[gr[i]]++]=i;all[tot++]=i;}
 for(int s=0;s<seeds;s++){rs=s*7919+12345+atoi(c>4?v[4]:"0");int o[N],b[N];for(int i=0;i<n;i++)o[i]=i;int e0=ev(o);if(s)for(int k=0;k<tot*20;k++){int x=all[rnd()%tot],g=gr[x];int y=sl[g][rnd()%sn[g]];int t=o[x];o[x]=o[y];o[y]=t;}
  int e=ev(o),be=e;memcpy(b,o,sizeof o);
  for(long q=0;q<it&&be<nt;q++){double T=T0*(1-(double)q/it)+1e-9;int p[N];memcpy(p,o,sizeof o);int g=gr[all[rnd()%tot]];int i=rnd()%sn[g],j=rnd()%sn[g];if(i==j)continue;
   if(rnd()&1){int t=p[sl[g][i]];p[sl[g][i]]=p[sl[g][j]];p[sl[g][j]]=t;}else{int t=p[sl[g][i]];if(i<j)for(int k=i;k<j;k++)p[sl[g][k]]=p[sl[g][k+1]];else for(int k=i;k>j;k--)p[sl[g][k]]=p[sl[g][k-1]];p[sl[g][j]]=t;}
   int x=ev(p);if(x>=e||exp((x-e)/T)*4294967295.0>rnd()){e=x;memcpy(o,p,sizeof o);if(e>be){be=e;memcpy(b,o,sizeof o);}}}
  printf("%d %d %d %d",s,e0,be,nt);for(int g=0;g<ng;g++){printf(" |");for(int k=sn[g]-1;k>=0;k--)printf(" %d",id[b[sl[g][k]]]);}
  ev(b);printf(" ; miss");for(int i=0;i<n;i++)if(tg[i]>=0&&tg[i]!=col[i])printf(" %d:%d/%d",id[i],col[i],tg[i]);printf("\n");fflush(stdout);}
}
