/* 1996/4/8 */
/* 解をまっとうに求めるプログラムに再び着手 */
/* 1996/4/11 */
/* プログラムに手を加えて, 最適解に対する勝率の高さを競うことにする */

#include "hit.h"


#define TABLESIZE 5040 	/*  10*9*8*7  */
#define TEMPTABLE 1440
#define SIZEOF_SECOND 19
#define SELECTIONS 14
#define MINUS_INFINITY -30000*5040
#define MAXLEVEL 15
#define QBOXSIZE 30000

typedef int Question2;
Question2 numbertable2[TABLESIZE];
char hittable[0x10000];
char blowtable[1024];

#if 0
int caseval2[5][5]={
  9, 13, 12, 8, 3,
 -1, 10, 11, 7, 2,
 -1,-1, 6,5,1,
 -1,-1,-1,4,-1,
 -1,-1,-1,-1,0};
#else
int caseval2[5][8]={
  9, 13, 12, 8, 3,-1,-1,-1,
 -1, 10, 11, 7, 2,-1,-1,-1,
 -1,-1, 6,5,1,-1,-1,-1,
 -1,-1,-1,4,-1,-1,-1,-1,
 -1,-1,-1,-1,0,-1,-1,-1,};
#endif
int case_reorder[14]={9,13,12,8,3,10,11,7,2,6,5,1,4,0};

char *casestr[14]={
  "4H","2H2B","1H3B","0H4B",
  "3H0B","2H1B","2H0B","1H2B","0H3B",
  "0H0B","1H0B","1H1B","0H2B","0H1B",
  };
int c_compute;

int c_long_compute;
int c_tablelen;
int c_selectlen;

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

int max_eval[11][11][TABLESIZE];
typedef struct qbox{
  Question2 query;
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
  init_evalval();
  for(k=0;k<11;k++)
    for(j=4;j<=10;j++)
      for(i=0;i<TABLESIZE;i++)
	max_eval[k][j][i]=init_max(j,i,k);
  for(i=0;i<QBOXSIZE-1;i++)
    qboxs[i].ptr[0]= &qboxs[i+1];
  qboxs[QBOXSIZE-1].ptr[0]=NULL;
  qboxtop= &qboxs[0];
}

int qbox_use;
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
#if 0
  qbox_use++;
#endif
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
#if 0
  qbox_use--;
#endif
}

question2str(Question2 q,char *str)
{
  sprintf(str,"%c%c%c%c",('0'+((q>>12)&15)),('0'+((q>>8)&15)),
	  ('0'+((q>>4)&15)),('0'+(q&15)));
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
    question2str(qptr->query,buf);
    if(count<2){fprintf(fp,"%s\n",buf);return;}
    fprintf(fp,"( %s\n",buf);
    for(i=0;i<SELECTIONS;i++){
#if 0
      j=case_reorder[i];
#else
      j=i;
#endif
      disp_qbox(qptr->ptr[j],level+1,fp);
    }
    for(j=0;j<level;j++)putc('\t',fp);
    fprintf(fp,")\n");
  }
}

int hist[16]={
  0,1,7,63,697,2424,
  1774,74,0,0,0,
  0,0,0,0,0
};

int evalval[16];

init_evalval()
{
  int sum0,sum,i;
  for(sum0=sum=i=0;i<16;i++){
    sum=sum+hist[i];
    evalval[i]=5040-sum-sum0;
    sum0=sum;
  }
}

int limit_table[11][3]={
  0,0,0,
  0,0,0,
  0,0,0,
  0,0,0,
  4,12,24,
  8,45,109,
  11,78,276,
  13,101,494,
  14,114,674, 
  14,122,783, /* not correct */
  14,127,864,
};

int init_max(n_exist,num,level)
int num;
{
  int l0,l1,l2;
  l0=limit_table[n_exist][0];
  l1=limit_table[n_exist][1];
  l2=limit_table[n_exist][2];
  if(num==0) return(0);
  else if(num<=l0) 
    return (num-1)*evalval[level+2]+evalval[level+1];
  else if(num<=l1)
    return (num-l0)*evalval[level+3]+(l0-1)*evalval[level+2]+evalval[level+1];
  else if(num<=l2)
    return (num-l1)*evalval[level+4]+(l1-l0)*evalval[level+3]+
      (l0-1)*evalval[level+2]+evalval[level+1];
  else
    return (num-l2)*evalval[level+5]+(l2-l1)*evalval[level+4]+
      (l1-l0)*evalval[level+3]+(l0-1)*evalval[level+2]+evalval[level+1];
}

int hit_blow(Question2 q1,Question2 q2)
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
count(ptr,len,src,dest,assumed_sub,level)
int len;
short *dest;
int *assumed_sub;
Question2 *ptr,src;
{
  int i,j,val,tmpval,nonzeros,sel_len;
  Question2 q,exist[SELECTIONS];

  for(i=0;i<SELECTIONS;i++){
    dest[i]=0;
    exist[i]=0;
  }
  for(i=0;i<len;i++){
    q=ptr[i];
    j=hit_blow(q,src);
    dest[j]++;
    exist[j]|=q;
  }
  for(nonzeros=val=0,i=1;i<SELECTIONS;i++){
    if(sel_len=dest[i]){
      assumed_sub[i]=tmpval=
	max_eval[level][blowtable[exist[i]>>16]][sel_len];
      nonzeros++;
      val+=tmpval;
    }
  }
  /* 4Hがある場合は1減らす */
  if(dest[0]){
    val+=evalval[level];
  }
  if(nonzeros>1)
    return(val);
  else /* 意味のない質問の排除 */
    return(MINUS_INFINITY);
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

downheap(assumed,index,tablesize,i)
int *assumed;
short *index;
int tablesize;
{
  int v,ind,j,k;
  
  v=assumed[ind=index[i]];
  for(j=i;j<=tablesize/2;j=k){
    k=j+j;
    if(k<tablesize && assumed[index[k]]<assumed[index[k+1]]) k++;
    if(v>=assumed[index[k]]) break;
    index[j]=index[k];
  }
  index[j]=ind;
}

make_heap(assumed,index,tablesize)
int *assumed;
short *index;
int tablesize;
{
  int i,j,k,v,ind;
  for(i=tablesize/2;i>=1;i--){
    v=assumed[ind=index[i]];
    for(j=i;j<=tablesize/2;j=k){
      k=j+j;
      if(k<tablesize && assumed[index[k]]<assumed[index[k+1]]) k++;
      if(v>=assumed[index[k]]) break;
      index[j]=index[k];
    }
    index[j]=ind;
  }
}

/* lenは必ず1以上で呼ばれる */

compute(ptr,len,level,used_in_q,permlen,qbox,maxval)
Question2 *ptr;
int len,level;
QBox *qbox;
{
  int i,j,k,k1,k2;
  int seltops[SELECTIONS],selptrs[SELECTIONS];
  Question2 to_child[TABLESIZE],src,*c_ptr;
  int assumed[TABLESIZE+1];
  int assumed_sub[TABLESIZE][SELECTIONS];
  int assumed_three[SELECTIONS];
  short index[TABLESIZE];
  short sel_order[SELECTIONS];
  int uniq[10],sort_i,uniq1[10];
  int tmpval,zerolen,map,zerolen1,used,newuse,newpermlen,tmpval1;
  QBox tmp_qbox,*c_qbox,*c_qbox1,*c_qbox2,*c_qbox3,*c_qbox4;
  int tablesize,updated=0,sel_j;
#if 0
  int l_qbox_use=qbox_use;
#endif

  c_compute++;
#if 0
  if(c_compute==3){
    fprintf(stderr,"c_compujte==3\n");
  }
#endif
  if(level>=8)
    return len*(-5040);
  for(i=0;i<SELECTIONS;i++)
    tmp_qbox.ptr[i]=NULL;
  used=used_numbers(ptr,len);
  zerolen=zeros(used,uniq);
  /* sentinel */
  assumed[TABLESIZE]=0;
  index[0]=TABLESIZE;
  if(zerolen>1 || used_in_q !=0x3ff || permlen>1){
    for(i=j=0;i<TABLESIZE;i++)
/*
 perm4, perm10, permlenで正規かどうかもチェック
*/
      if(check_uniq(numbertable2[i],uniq,used) &&
	   check_perms(numbertable2[i],level,permlen,used_in_q)){
	if((assumed[i]=count(ptr,len,numbertable2[i],check[level-1][i],assumed_sub[i],level+1))>MINUS_INFINITY)
	  index[++j]=i;
      }
  }
  else
    for(i=j=0;i<TABLESIZE;i++){
      if((assumed[i]=count(ptr,len,numbertable2[i],check[level-1][i],assumed_sub[i],level+1))>MINUS_INFINITY)
	index[j++]=i;
    }
  tablesize=j;
/* ヒープソート */
  make_heap(assumed,index,tablesize);
  c_long_compute++;
  c_tablelen+=tablesize;
  for(i=tablesize;i>=1;i--){
    sort_i=index[1];
    if((tmpval=assumed[sort_i])<=maxval) break;
    c_selectlen++;
   /* downheapは本来はループの最後に */
    index[1]=index[i];
    seltops[0]=selptrs[0]=0;
    src= numbertable2[sort_i];
    newuse=used_in_q|(src>>16);
/* 
 perm4, perm10, permlenを設定
*/
    newpermlen=set_perms(src,level,permlen,used_in_q);
    for(j=1;j<SELECTIONS;j++)
      seltops[j]=selptrs[j]=seltops[j-1]+check[level-1][sort_i][j-1];
    for(j=0;j<len;j++)
      to_child[selptrs[hit_blow(src,ptr[j])]++]=ptr[j];
    sort_by_order(check[level-1][sort_i],sel_order,SELECTIONS);
    for(j=0;j<SELECTIONS;j++){
      sel_j=sel_order[j];
      switch(check[level-1][sort_i][sel_j]){
      case 0:break;
      case 1:
	c_qbox=alloc_qbox();
	c_qbox->query=to_child[seltops[sel_j]];
	tmp_qbox.ptr[sel_j]=c_qbox;
	break;
      case 2:
	c_ptr= &to_child[seltops[sel_j]];
	c_qbox=alloc_qbox();
	c_qbox1=alloc_qbox();
	c_qbox2=alloc_qbox();
	tmp_qbox.ptr[sel_j]=c_qbox;
	c_qbox->query=c_ptr[0];
	c_qbox1->query=c_ptr[0];
	c_qbox2->query=c_ptr[1];
	c_qbox->ptr[0]=c_qbox1;
	c_qbox->ptr[hit_blow(c_ptr[1],c_ptr[0])]=c_qbox2;
	tmp_qbox.ptr[sel_j]=c_qbox;
	break;
      case 3:
	c_ptr=&to_child[seltops[sel_j]];
	for(k=0;k<3;k++){
	  if(count(c_ptr,3,c_ptr[k],check[level][i],assumed_three,level+2)==5){
	    c_qbox=alloc_qbox();
	    c_qbox1=alloc_qbox();
	    c_qbox2=alloc_qbox();
	    c_qbox3=alloc_qbox();
	    k1=(k+1)%3;
	    k2=(k+2)%3;
	    c_qbox->query=c_ptr[k];
	    c_qbox1->query=c_ptr[k];
	    c_qbox2->query=c_ptr[k1];
	    c_qbox3->query=c_ptr[k2];
	    c_qbox->ptr[0]=c_qbox1;
	    c_qbox->ptr[hit_blow(c_ptr[k],c_ptr[k1])]=c_qbox2;
	    c_qbox->ptr[hit_blow(c_ptr[k],c_ptr[k2])]=c_qbox3;
	    tmp_qbox.ptr[sel_j]=c_qbox;
	    break;
	  }
	}
/* 4 5 6 -> 5 5 5, 3 4 5 -> 4 4 4 */
#if 0
	if(k==3 ){
	  if(maxval-tmpval<=1)
	    goto giveup;
	  c_qbox=alloc_qbox();
	  c_qbox1=alloc_qbox();
	  c_qbox2=alloc_qbox();
	  c_qbox3=alloc_qbox();
	  c_qbox4=alloc_qbox();
	  c_qbox->query=c_ptr[0];
	  c_qbox1->query=c_ptr[0];
	  c_qbox2->query=c_ptr[1];
	  c_qbox3->query=c_ptr[1];
	  c_qbox4->query=c_ptr[2];
	  c_qbox->ptr[0]=c_qbox1;
	  c_qbox->ptr[hit_blow(c_ptr[0],c_ptr[1])]=c_qbox2;
	  c_qbox2->ptr[0]=c_qbox3;
	  c_qbox2->ptr[hit_blow(c_ptr[1],c_ptr[2])]=c_qbox4;
	  tmp_qbox.ptr[sel_j]=c_qbox;
	  tmpval++;
	}
	break;
#endif
      default:
	c_qbox=alloc_qbox();
	tmp_qbox.ptr[sel_j]=c_qbox;
	tmpval1=compute(&to_child[seltops[sel_j]],check[level-1][sort_i][sel_j],level+1,newuse,newpermlen,c_qbox,assumed_sub[sort_i][sel_j]+(maxval-tmpval));
#if 0
	if(tmpval1>assumed_sub[sort_i][sel_j]){
	  fprintf(stderr,"tmpval1>assumed_sub in compute\n");
	}
#endif
	if(tmpval1!=MINUS_INFINITY){
	  tmpval+=tmpval1-assumed_sub[sort_i][sel_j];
	}
	else
	  goto giveup;
      }
    }
    updated=1;
    for(k=0;k<SELECTIONS;k++)
      if(qbox->ptr[k]!=NULL){
	free_qbox(qbox->ptr[k]);
	qbox->ptr[k]=NULL;
      }
    qbox->query=src;
    for(k=0;k<SELECTIONS;k++){
      qbox->ptr[k]=tmp_qbox.ptr[k];
      tmp_qbox.ptr[k]=NULL;
    }
    maxval=tmpval;
    downheap(assumed,index,i-1,1);
    continue;
  giveup:
    for(k=0;k<SELECTIONS;k++)
      if(tmp_qbox.ptr[k]!=NULL){
	free_qbox(tmp_qbox.ptr[k]);
	tmp_qbox.ptr[k]=NULL;
      }
    downheap(assumed,index,i-1,1);
  }
#if 0
  if(maxval>5040*1000){
    fprintf(stderr,"maxval>5040*1000 in compute\n");
  }
#endif
  if(updated)
    return(maxval);
  else
    return MINUS_INFINITY;
}

compute2(ptr,len,qbox,maxval)
Question2 *ptr;
int len;
QBox *qbox;
{
  int i,j,k,k1,k2;
  int seltops[SELECTIONS],selptrs[SELECTIONS];
  Question2 to_child[TABLESIZE],src,*c_ptr;
  int assumed[TABLESIZE];
  int assumed_sub[TABLESIZE][SELECTIONS];
  int assumed_three[SELECTIONS];
  short index[TABLESIZE];
  short sel_order[SELECTIONS];
  short second_check[SIZEOF_SECOND][SELECTIONS];
  short second_check_three[SELECTIONS];
  int tmpval,use,permlen,updated=0,tmpval1,sel_j;
  QBox tmp_qbox,*c_qbox,*c_qbox1,*c_qbox2,*c_qbox3,*c_qbox4;

  if(len==1){
    qbox->query=ptr[0];
    return 1;
  }
  for(i=0;i<SIZEOF_SECOND;i++){
    assumed[i]=count(ptr,len,second_decision[i],second_check[i],assumed_sub[i],2);
  }
  for(i=0;i<SELECTIONS;i++)
    tmp_qbox.ptr[i]=NULL;
  for(i=0;i<SIZEOF_SECOND;i++){
    if((tmpval=assumed[i])<=maxval) continue;
    seltops[0]=selptrs[0]=0;
    src= second_decision[i];
    use=(src>>16)|0xf;
/*
    perm4, perm10, permlenを設定
*/
    permlen=set_perms(src,1,24,0xf);
    for(j=1;j<SELECTIONS;j++)
      seltops[j]=selptrs[j]=seltops[j-1]+second_check[i][j-1];
    for(j=0;j<len;j++)
      to_child[selptrs[hit_blow(src,ptr[j])]++]=ptr[j];
    sort_by_order(second_check[i],sel_order,SELECTIONS);
    for(j=0;j<SELECTIONS;j++){
      sel_j=sel_order[j];
      switch(second_check[i][sel_j]){
      case 0:break;
      case 1:
	c_qbox=alloc_qbox();
	c_qbox->query=to_child[seltops[sel_j]];
	tmp_qbox.ptr[sel_j]=c_qbox;
	break;
      case 2:
	c_ptr= &to_child[seltops[sel_j]];
	c_qbox=alloc_qbox();
	c_qbox1=alloc_qbox();
	c_qbox2=alloc_qbox();
	tmp_qbox.ptr[sel_j]=c_qbox;
	c_qbox->query=c_ptr[0];
	c_qbox1->query=c_ptr[0];
	c_qbox2->query=c_ptr[1];
	c_qbox->ptr[0]=c_qbox1;
	c_qbox->ptr[hit_blow(c_ptr[1],c_ptr[0])]=c_qbox2;
	tmp_qbox.ptr[sel_j]=c_qbox;
	break;
      case 3:
	c_ptr=&to_child[seltops[sel_j]];
	for(k=0;k<3;k++){
	  if(count(c_ptr,3,c_ptr[k],second_check_three,assumed_three,3)==5){
	    c_qbox=alloc_qbox();
	    c_qbox1=alloc_qbox();
	    c_qbox2=alloc_qbox();
	    c_qbox3=alloc_qbox();
	    k1=(k+1)%3;
	    k2=(k+2)%3;
	    c_qbox->query=c_ptr[k];
	    c_qbox1->query=c_ptr[k];
	    c_qbox2->query=c_ptr[k1];
	    c_qbox3->query=c_ptr[k2];
	    c_qbox->ptr[0]=c_qbox1;
	    c_qbox->ptr[hit_blow(c_ptr[k],c_ptr[k1])]=c_qbox2;
	    c_qbox->ptr[hit_blow(c_ptr[k],c_ptr[k2])]=c_qbox3;
	    tmp_qbox.ptr[sel_j]=c_qbox;
	    break;
	  }
	}
#if 0
	if(k==3){
/* 3 4 5 よりも 4 4 4 の方が有効 */
	  if(maxval-tmpval<=1)
	    goto giveup;
	  c_qbox=alloc_qbox();
	  c_qbox1=alloc_qbox();
	  c_qbox2=alloc_qbox();
	  c_qbox3=alloc_qbox();
	  c_qbox4=alloc_qbox();
	  c_qbox->query=c_ptr[0];
	  c_qbox1->query=c_ptr[0];
	  c_qbox2->query=c_ptr[1];
	  c_qbox3->query=c_ptr[1];
	  c_qbox4->query=c_ptr[2];
	  c_qbox->ptr[0]=c_qbox1;
	  c_qbox->ptr[hit_blow(c_ptr[0],c_ptr[1])]=c_qbox2;
	  c_qbox2->ptr[0]=c_qbox3;
	  c_qbox2->ptr[hit_blow(c_ptr[1],c_ptr[2])]=c_qbox4;
	  tmp_qbox.ptr[sel_j]=c_qbox;
	  tmpval++;
	}
	break;
#endif
      default:
	c_qbox=alloc_qbox();
	tmp_qbox.ptr[sel_j]=c_qbox;
	tmpval1=compute(&to_child[seltops[sel_j]],second_check[i][sel_j],2,use,permlen,c_qbox,assumed_sub[i][sel_j]+(maxval-tmpval));
#if 0
	if(tmpval1>assumed_sub[i][sel_j]){
	  fprintf(stderr,"tmpval1>assumed_sub in compute\n");
	}
#endif
	if(tmpval1!=MINUS_INFINITY){
	  tmpval+=tmpval1-assumed_sub[i][sel_j];
	}
	else{
	  goto giveup;
	}
      }
    }
    updated=1;
    for(k=0;k<SELECTIONS;k++)
      if(qbox->ptr[k]!=NULL){
	free_qbox(qbox->ptr[k]);
	qbox->ptr[k]=NULL;
      }
    qbox->query=src;
    for(k=0;k<SELECTIONS;k++){
      qbox->ptr[k]=tmp_qbox.ptr[k];
      tmp_qbox.ptr[k]=NULL;
    }
    maxval=tmpval;
    continue;
  giveup:
    for(k=0;k<SELECTIONS;k++)
      if(tmp_qbox.ptr[k]!=NULL){
	free_qbox(tmp_qbox.ptr[k]);
	tmp_qbox.ptr[k]=NULL;
      }
  }
#if 0
  if(maxval>5040*1000){
    fprintf(stderr,"maxval>5040*1000 in compute2\n");
  }
#endif
  if(updated)
    return(maxval);
  else
    return MINUS_INFINITY;
}

static inline iabs(x)
{
  if(x>=0) return x;
  else return -x;
}


sort_by_order(a,index,nel)
short a[],index[];
int nel;
{
  int i,j,tmp_i;

  for(i=0;i<nel;i++)index[i]=i;
  for(i=1;i<nel;i++){
    for(j=i;j>0;j--)
      if(iabs(a[index[j-1]])<iabs(a[index[j]])){
	tmp_i=index[j-1];
	index[j-1]=index[j];
	index[j]=tmp_i;
      }
  }
}

#if 0
/* 非最適解を元に, minvalのuppper limitをおさえる */
int minvals[14]={
  1, 15, 23, 23, 73, 241, 683, 830, 1036, 1454, 1927, 3017, 5621, 6564
};
#else
int maxvals[14]={
  5039,24435,32767,37798,88259,218124,363283,398172,413197,254643,
  414916,163784,-879097,-1535320
};
#endif

main(ac,ag)
char **ag;
{
  int i,j,tmpval,val;
  short check[SELECTIONS];
  int seltops[SELECTIONS],selptrs[SELECTIONS];
  Question2 to_child[TABLESIZE];
  int assumed_one[SELECTIONS];
  FILE *fp;
  char filename[256];
  int map[256];
  QBox *qbox,*c_qbox;
  int sel;

  if(ac>1){
    sel=atoi(ag[1]);
  }
  else
    exit(1);
  maxlevel=3;
  init_table();
  qbox=alloc_qbox();
  count(numbertable2,TABLESIZE,first_decision,check,assumed_one,1);
  seltops[0]=selptrs[0]=0;
  for(j=1;j<SELECTIONS;j++){
    seltops[j]=selptrs[j]=seltops[j-1]+check[j-1];
  }
  for(j=0;j<TABLESIZE;j++)
    to_child[selptrs[hit_blow(first_decision,numbertable2[j])]++]=
      numbertable2[j];
  j=sel;
  val=compute2(&to_child[seltops[j]],check[j],qbox,maxvals[j]-1);
  disp_qbox(qbox,0,stderr);
  fprintf(stderr,"%d: val=%d, type=%s, len=%d,c_compute=%d\n",j,val,casestr[j],check[j],c_compute);
  fprintf(stderr,"    c_long_compute=%d,c_tablelen=%d,c_selectlen=%d\n", c_long_compute,c_tablelen,c_selectlen);
  exit(0);
}
