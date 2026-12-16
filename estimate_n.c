#include "hit.h"

#define TABLESIZE 5040 	/*  10*9*8*7  */
#define TEMPTABLE 1440
#define SIZEOF_SECOND 19
#define SELECTIONS 14
#define INFINITY 30000
#define MAXLEVEL 15
#define QBOXSIZE 30000

typedef int Question2;
Question2 numbertable2[TABLESIZE];
char hittable[0x10000];
char blowtable[1024];

/* caseval[4][0]= 4 hit 0 blow */
int caseval[5][5]={
  0, 1, 2, 3, 4,
  5, 6, 7, 8,-1,
  9,10,11,-1,-1,
  12,-1,-1,-1,-1,
  13,-1,-1,-1,-1};
int caseval2[5][5]={
  0, 1, 2, 3, 4,
 -1, 5, 6, 7, 8,
 -1,-1, 9,10,11,
 -1,-1,-1,12,-1,
 -1,-1,-1,-1,13};
char *casestr[14]={
  "0H0B","0H1B","0H2B","0H3B","0H4B",
  "1H0B","1H1B","1H2B","1H3B",
  "2H0B","2H1B","2H2B",
  "3H0B",
  "4H"};
int c_compute;

Question2 first_decision=0xf0123;
Question2 second_decision[SIZEOF_SECOND]={
  0x170124,0x0f0132,0x1b0134,0x330145,
  0x170214,0x0f0231,0x1d0234,0x350245,
  0x710456,0x0f1032,0x1b1034,0x331045,
  0x171204,0x0f1230,0x1e1234,0x361245,
  0x3a1435,0x721456,0xf04567,
};

short check[MAXLEVEL][TABLESIZE][SELECTIONS];
short perm4[MAXLEVEL][24][4];
short perm10[MAXLEVEL][24][10];

/* char numbertable[TABLESIZE][4]; */

int minimum_iteration[TABLESIZE];
typedef struct qbox{
  Question query;
  struct qbox *ptr[SELECTIONS];
} QBox;
QBox qboxs[30000];
QBox *qboxtop;

int maxlevel;

init_perms()
{
  int used[4];
  int j,k,l,m,rest,nth;

  for(j=0;j<24;j++){
    for(k=0;k<4;k++)
      used[k]=0;
    for(rest=j,k=4;k>0;k--){
      nth=rest%k;
      for(l=m=0;l<4;l++){
	if(!used[l] && m++ == nth)
	  break;
      }
      used[l]=1;
      perm4[1][j][4-k]=l;
      perm10[1][j][l]=4-k;
      rest=rest/k;
    }
    for(k=4;k<10;k++)
      perm10[2][j][k]= -1;
  }
}

init_numbertable2()
{
  int i,j,k,l,jj,kk,ll,index,r;
 
  for(i=0;i<10;i++)
    for(jj=j=0;j<9;j++,jj++)
      if(jj==i)
	j--;
      else{
	for(kk=k=0;k<8;k++,kk++)
	  if(kk==jj||kk==i)k--;
	  else{
	    for(ll=l=0;l<7;l++,ll++)
	      if(ll==kk||ll==jj||ll==i)l--;
	      else{
		index=l+7*(k+8*(j+9*i));
		numbertable2[index]=(((1<<i)|(1<<jj)|(1<<kk)|(1<<ll))<<16)|
		  (i<<12)|(jj<<8)|(kk<<4)|ll;
	      }
	  }
      }
  for(i=0;i<0x10000;i++){
    for(r=j=0;j<4;j++)
      if(((i>>(j*4))&15)==0) r++;
    hittable[i]=r;
  }
  for(i=0;i<1024;i++){
    for(r=j=0;j<10;j++)
      if((i>>j)&1) r++;
    blowtable[i]=r;
  }
}

init_table()
{
  int i,j,k,l,jj,kk,ll;
  char *pos;

  init_perms();
  init_numbertable2();
  for(i=0;i<TABLESIZE;i++)
    minimum_iteration[i]=init_minimum(i);
  for(i=0;i<QBOXSIZE-1;i++)
    qboxs[i].ptr[0]= &qboxs[i+1];
  qboxs[QBOXSIZE-1].ptr[0]=NULL;
  qboxtop= &qboxs[0];
}

QBox *alloc_qbox()
{
  struct qbox *tmp;
  int i;

  tmp=qboxtop;
  if((qboxtop=qboxtop->ptr[0])==NULL){
    fprintf(stderr,"qbox is exausted?\n");
    exit(1);
  }
  for(i=0;i<SELECTIONS;i++)
    tmp->ptr[i]=NULL;
  return(tmp);
}

free_qbox(ptr)
QBox *ptr;
{
  int i;

  for(i=0;i<SELECTIONS;i++)
    if(ptr->ptr[i]!=NULL){
      free_qbox(ptr->ptr[i]);
      ptr->ptr[i]=NULL;
    }
  ptr->ptr[0]=qboxtop;
  qboxtop=ptr;
}

disp_qbox(qptr,level,fp)
QBox *qptr;
int level;
FILE *fp;
{
  int i,j,count;
  char buf[5];

  for(j=0;j<level;j++)putc('\t',fp);
  if(qptr==NULL)fprintf(fp,"nil\n");
  else{
    for(count=i=0;i<SELECTIONS;i++)
      if(qptr->ptr[i]!=NULL)count++;
#if 0
    question2str(qptr->query,buf);
#endif
    if(count<2){fprintf(fp,"%s\n",buf);return;}
    fprintf(fp,"( %s\n",buf);
    for(i=0;i<SELECTIONS;i++)
      disp_qbox(qptr->ptr[i],level+1,fp);
    for(j=0;j<level;j++)putc('\t',fp);
    fprintf(fp,")\n");
  }
}

int init_minimum(num)
int num;
{
  if(num==0) return(0);
  else if(num<=14) return num*2-1;
  else if(num<=127) return num*3-15;
  else if(num<=864) return num*4-142;
  else return num*5-1006;
}

static inline int hit_blow(Question2 q1,Question2 q2)
{
  int hit,blow;

  hit=hittable[(q1^q2)&0xffff];
  blow=blowtable[(q1&q2)>>16];
  return(caseval2[hit][blow]);
}

/* ptrから始まるlen個のものについて0-9の出現頻度を求める */

int used_numbers(ptr,len)
Question2 *ptr;
int len;
{
  int i,r;

  for(r=i=0;i<len;i++)
    r|=ptr[i];
  return r>>16;
}

/* これはテーブルにできる */
int zeros(used,dest)
int *dest;
{
  int i,j;

  for(i=j=0;i<10;i++){
    if(!((used>>i)&1)){
      dest[j++]=i;
    }
  }
  return j;
}

check_uniq(q,zeros,map)
Question2 q;
int *zeros;
{
  int i,v;
	
  for(i=0;i<4;i++){
    v=COL(q,i);
    if(!((map>>v)&1)){
      if(*zeros++!=v)
	return(0);
    }
  }
  return(1);
}

/* return assumed minimun */
count(ptr,len,src,dest)
int len;
short *dest;
Question2 *ptr,src;
{
  int i,val,minval,nonzeros;

  for(i=0;i<SELECTIONS;i++)
    dest[i]=0;
  for(i=0;i<len;i++)
    dest[hit_blow(ptr[i],src)]++;
  for(nonzeros=val=i=0;i<SELECTIONS;i++){
    if((minval=minimum_iteration[dest[i]])!=0){
      nonzeros++;
      val+=minval;
    }
  }
  if(dest[SELECTIONS-1])val--;
  if(nonzeros>1)
    return(val+len);
  else /* 意味のない質問の排除 */
    return(INFINITY);
}

check_perms(q,level,permlen,used)
Question2 q;
{
  int i,j,next_n,c;
  Question2 min_q,tmp_q;

  min_q=q&0xffff;
  for(i=0;i<permlen;i++){
    next_n=blowtable[used];
    for(tmp_q=j=0;j<4;j++){
      c=(q>>(12-perm4[level][i][j]*4))&15;
      tmp_q<<=4;
      if((used>>c)&1)
	tmp_q|=perm10[level][i][c];
      else
	tmp_q|=next_n++;
    }
    if(tmp_q<min_q)
      return 0;
  }
  return 1;
}

set_perms(q,level,permlen,used)
Question2 q;
{
  int i,j,k,next_n,c;
  Question2 min_q,tmp_q;

  min_q=q&0xffff;
  for(i=k=0;i<permlen;i++){
    next_n=blowtable[used];
    for(tmp_q=j=0;j<4;j++){
      c=(q>>(12-perm4[level][i][j]*4))&15;
      tmp_q<<=4;
      if((used>>c)&1)
	tmp_q|=perm10[level][i][c];
      else
	tmp_q|=next_n++;
    }
    if(tmp_q==min_q){
      for(j=0;j<10;j++){
	perm10[level+1][k][j]=perm10[level][i][j];
      }
      next_n=blowtable[used];
      for(j=0;j<4;j++){
	perm4[level+1][k][j]=perm4[level][i][j];
	c=(q>>(12-perm4[level][i][j]*4))&15;
	if(!((used>>c)&1)){
	  perm10[level+1][k][c]=next_n++;
	}
      }
      k++;
    }
  }
  return k;
}

/* lenは必ず1以上で呼ばれる */

compute(ptr,len,level)
Question2 *ptr;
int len,level;
{
  int i,j,k;
  int seltops[SELECTIONS],selptrs[SELECTIONS];
  Question2 to_child[TABLESIZE],src;
  short assumed[TABLESIZE];
  short sorted_order[TABLESIZE];
  short sel_order[SELECTIONS];
  int uniq[10],sort_i,uniq1[10];
  int maxval=0,tmpval,zerolen,map,zerolen1,used,newuse,newpermlen;

  c_compute++;
  if(level>=maxlevel)
    return 1;
  if(len==1)
    return 1;
  if(len==2)
    return 2;
  used=used_numbers(ptr,len);
  zerolen=zeros(used,uniq);
  if(zerolen>1){
    for(i=0;i<TABLESIZE;i++)
/*
 perm4, perm10, permlenで正規かどうかもチェック
*/
      if(check_uniq(numbertable2[i],uniq,used)){
	assumed[i]=count(ptr,len,numbertable2[i],check[level-1][i]);
      }
      else
	assumed[i]=INFINITY;
  }
  else
    for(i=0;i<TABLESIZE;i++)
      assumed[i]=count(ptr,len,numbertable2[i],check[level-1][i]);
#if 0
  sort_by_order(assumed,sorted_order,TABLESIZE);
#endif
  for(i=0;i<TABLESIZE;i++){
#if 0
    sort_i=sorted_order[i];
#else
    sort_i=i;
#endif
    if(assumed[sort_i]>=INFINITY) continue;
    seltops[0]=selptrs[0]=0;
    src= numbertable2[sort_i];
    for(j=1;j<SELECTIONS;j++)
      seltops[j]=selptrs[j]=seltops[j-1]+check[level-1][sort_i][j-1];
    for(j=0;j<len;j++)
      to_child[selptrs[hit_blow(src,ptr[j])]++]=ptr[j];
    sort_by_order(check[level-1][sort_i],sel_order,SELECTIONS);
    for(tmpval=j=0;j<SELECTIONS;j++){
      switch(check[level-1][sort_i][sel_order[j]]){
      case 0:break;
      default:
	tmpval+=compute(&to_child[seltops[sel_order[j]]],check[level-1][sort_i][sel_order[j]],level+1);
      }
    }
    if(tmpval>maxval){
      maxval=tmpval;
    }
  }
/* this statement not reached */
  return(maxval);
}

struct pair{
  int assumed,rev;
};
sort_by_order(assumed,sorted_order,nel)
short assumed[],sorted_order[];
int nel;
{
  int i,paircomp();
  struct pair pairs[TABLESIZE];

  for(i=0;i<nel;i++){
    pairs[i].rev=i;
    pairs[i].assumed=assumed[i];
  }
  qsort(pairs,nel,sizeof(struct pair),paircomp);
  for(i=0;i<nel;i++)
    sorted_order[i]=pairs[i].rev;
}

int paircomp(pair0,pair1)
struct pair *pair0,*pair1;
{
  if(pair0->assumed<pair1->assumed)return(-1);
  else if(pair0->assumed>pair1->assumed)return(1);
  else if(pair0->assumed==pair1->assumed)return(0);
}

main(ac,ag)
char **ag;
{
  int i,j,jj,k,kk,l,ll,index;
  int tmpval,val;
  short check[SELECTIONS];
  int seltops[SELECTIONS],selptrs[SELECTIONS];
  short sel_order[SELECTIONS];
  Question2 ptr[TABLESIZE];
  Question2 to_child[TABLESIZE];
  Question2 src,first_decsisions[5];
  int n_first,len;
  FILE *fp;
  char filename[256];
  int map[256];
  int maxnum,tablesize,maxval=0;
  short first_check[5][SELECTIONS];

  if(ac>2){
    maxnum=atoi(ag[1]);
    maxlevel=atoi(ag[2]);
  }
  else
    exit(1);
  init_table();
  tablesize=maxnum*(maxnum-1)*(maxnum-2)*(maxnum-3);
  for(i=0;i<maxnum;i++)
    for(jj=j=0;j<maxnum-1;j++,jj++)
      if(jj==i)
	j--;
      else{
	for(kk=k=0;k<maxnum-2;k++,kk++)
	  if(kk==jj||kk==i)k--;
	  else{
	    for(ll=l=0;l<maxnum-3;l++,ll++)
	      if(ll==kk||ll==jj||ll==i)l--;
	      else{
		index=l+(maxnum-3)*(k+(maxnum-2)*(j+(maxnum-1)*i));
		ptr[index]=(((1<<i)|(1<<jj)|(1<<kk)|(1<<ll))<<16)|
		  (i<<12)|(jj<<8)|(kk<<4)|ll;
	      }
	  }
      }
  n_first=10-maxnum+1;
  if(n_first>5) n_first=5;
  for(i=0;i<n_first;i++){
    seltops[0]=selptrs[0]=0;
    for(src=0,j=0;j<4-i;j++)
      src|=(1<<(j+16))|(j<<(12-4*j));
    for(k=maxnum;j<4;j++,k++)
      src|=(1<<(k+16))|(k<<(12-4*j));
    count(ptr,tablesize,src,first_check[i]);
    for(j=1;j<SELECTIONS;j++)
      seltops[j]=selptrs[j]=seltops[j-1]+first_check[i][j-1];
    for(j=0;j<tablesize;j++)
      to_child[selptrs[hit_blow(src,ptr[j])]++]=ptr[j];
    sort_by_order(first_check[i],sel_order,SELECTIONS);
    for(tmpval=j=0;j<SELECTIONS;j++){
      switch(first_check[i][sel_order[j]]){
      case 0:break;
      default:
	tmpval+=compute(&to_child[seltops[sel_order[j]]],first_check[i][sel_order[j]],1);
      }
    }
    if(tmpval>maxval){
      maxval=tmpval;
    }
  }
  fprintf(stderr,"val=%d,c_compute=%d\n",maxval,c_compute);
}
